#include "applicationlogging.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>

#include <algorithm>

namespace PowerCommTools::Logging {

namespace {

struct ManagedLogFile
{
    QString path;
    QString name;
    QDate date;
    QDateTime modified;
    qint64 size = 0;
};

bool managedLogFile(const QFileInfo &info, ManagedLogFile *file)
{
    static const QRegularExpression pattern(
        QStringLiteral("^(\\d{8}).*\\.log(?:\\.\\d+)?$"));
    if (!info.isFile() || info.isSymbolicLink())
        return false;
    const auto match = pattern.match(info.fileName());
    if (!match.hasMatch())
        return false;
    const QDate date = QDate::fromString(match.captured(1), QStringLiteral("yyyyMMdd"));
    if (!date.isValid() || date.toString(QStringLiteral("yyyyMMdd")) != match.captured(1))
        return false;
    if (file) {
        file->path = info.absoluteFilePath();
        file->name = info.fileName();
        file->date = date;
        file->modified = info.lastModified();
        file->size = info.size();
    }
    return true;
}

bool isLinkLike(const QFileInfo &info)
{
    if (info.isSymbolicLink())
        return true;
#ifdef Q_OS_WIN
    return info.isJunction();
#else
    return false;
#endif
}

bool removeLogFile(const ManagedLogFile &file, LogCleanupReport *report)
{
    if (!QFile::remove(file.path)) {
        report->errors.append(QStringLiteral("Could not remove log file: %1").arg(file.path));
        return false;
    }
    ++report->removedFileCount;
    report->removedBytes += file.size;
    return true;
}

} // namespace

Q_LOGGING_CATEGORY(applicationCategory, "powercommtools.app")

QStringList defaultFilterRules()
{
    return {
        QStringLiteral("powercomm.comm.packet.*=false"),
        QStringLiteral("powercomm.performance.*=false"),
        QStringLiteral("powercommtools.performance.*=false"),
    };
}

PowerComm::Logging::LogManagerConfig createLogManagerConfig()
{
    PowerComm::Logging::LogManagerConfig config;
    config.baseDirectory = applicationLogDirectory();
    config.contextCategoryPrefixes = {
        QStringLiteral("powercomm.import"),
        QStringLiteral("powercomm.validate"),
        QStringLiteral("powercomm.comm"),
        QStringLiteral("powercomm.sim"),
        QStringLiteral("powercomm.file"),
        QStringLiteral("powercommtools"),
    };
    config.packetCategorySuffixes = {
        {QStringLiteral("powercomm.comm.packet.104"), QStringLiteral("104")},
        {QStringLiteral("powercomm.comm.packet.103"), QStringLiteral("103")},
        {QStringLiteral("powercomm.comm.packet.mms"), QStringLiteral("mms")},
    };
    config.performanceCategoryPrefixes = {
        QStringLiteral("powercomm.performance"),
        QStringLiteral("powercommtools.performance"),
    };
    config.globalOnlyPerformanceCategoryPrefixes = {
        QStringLiteral("powercomm.performance.runtime.summary"),
        QStringLiteral("powercommtools.performance.runtime.summary"),
    };
    config.releaseFilterRules = defaultFilterRules();
    config.releaseFilterRules.prepend(QStringLiteral("*.debug=false"));
    return config;
}

QString applicationLogDirectory()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation))
        .filePath(QStringLiteral("logs"));
}

QVector<LogRetentionPolicy> applicationLogRetentionPolicies()
{
    return {
        {QStringLiteral("system"), 30, 200LL * 1024 * 1024},
        {QStringLiteral("communication"), 7, 500LL * 1024 * 1024},
        {QStringLiteral("performance"), 7, 200LL * 1024 * 1024},
    };
}

LogCleanupReport pruneApplicationLogs(const QString &baseDirectory,
                                      const QVector<LogRetentionPolicy> &policies,
                                      const QDate &today)
{
    LogCleanupReport report;
    if (baseDirectory.isEmpty() || !today.isValid())
        return report;

    const QDir root(baseDirectory);
    for (const auto &policy : policies) {
        const QString cleanSubdirectory = QDir::cleanPath(policy.subdirectory);
        if (cleanSubdirectory.isEmpty() || cleanSubdirectory == QStringLiteral(".")
            || QDir::isAbsolutePath(cleanSubdirectory)
            || cleanSubdirectory == QStringLiteral("..")
            || cleanSubdirectory.startsWith(QStringLiteral("../"))) {
            report.errors.append(QStringLiteral("Invalid log subdirectory: %1")
                                     .arg(policy.subdirectory));
            continue;
        }
        const QString directoryPath = root.filePath(cleanSubdirectory);
        const QFileInfo directoryInfo(directoryPath);
        if (directoryInfo.exists() && isLinkLike(directoryInfo)) {
            report.errors.append(QStringLiteral("Refusing to prune linked log directory: %1")
                                     .arg(directoryPath));
            continue;
        }
        const QDir directory(directoryPath);
        if (!directory.exists())
            continue;

        QVector<ManagedLogFile> retained;
        const QFileInfoList entries = directory.entryInfoList(
            QDir::Files | QDir::NoDotAndDotDot, QDir::Name);
        for (const auto &entry : entries) {
            ManagedLogFile file;
            if (!managedLogFile(entry, &file))
                continue;
            if (policy.maxAgeDays > 0 && file.date.daysTo(today) >= policy.maxAgeDays) {
                removeLogFile(file, &report);
                continue;
            }
            retained.append(std::move(file));
        }

        if (policy.maxBytes <= 0)
            continue;
        qint64 totalBytes = 0;
        for (const auto &file : retained)
            totalBytes += file.size;
        std::sort(retained.begin(), retained.end(),
                  [](const ManagedLogFile &left, const ManagedLogFile &right) {
            if (left.date != right.date)
                return left.date < right.date;
            if (left.modified != right.modified)
                return left.modified < right.modified;
            return left.name < right.name;
        });
        for (const auto &file : retained) {
            if (totalBytes <= policy.maxBytes)
                break;
            if (removeLogFile(file, &report))
                totalBytes -= file.size;
        }
    }
    return report;
}

void applyStartupFilterRules()
{
    // Keep high-volume streams opt-in even when the environment only adjusts an
    // unrelated category. Appending the environment preserves it as the explicit
    // operator/developer override because later Qt rules take precedence.
    QString rules = defaultFilterRules().join(QLatin1Char('\n'));
    const QString environmentRules = qEnvironmentVariable("QT_LOGGING_RULES");
    if (!environmentRules.isEmpty())
        rules += QLatin1Char('\n') + environmentRules;
    QLoggingCategory::setFilterRules(rules);
}

} // namespace PowerCommTools::Logging
