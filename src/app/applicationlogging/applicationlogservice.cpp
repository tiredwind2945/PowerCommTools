#include "applicationlogservice.h"

#include "applicationlogging.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSysInfo>
#include <QtConcurrentRun>

#include <array>
#include <limits>
#include <utility>

namespace {

struct ZipEntry
{
    QByteArray name;
    QString sourcePath;
    QByteArray inlineData;
    QDateTime modified;
    quint32 crc = 0;
    quint32 size = 0;
    quint32 offset = 0;
};

bool writeBytes(QIODevice *device, const QByteArray &bytes)
{
    return device->write(bytes) == bytes.size();
}

bool write16(QIODevice *device, quint16 value)
{
    const char bytes[] = {char(value & 0xff), char((value >> 8) & 0xff)};
    return device->write(bytes, sizeof(bytes)) == sizeof(bytes);
}

bool write32(QIODevice *device, quint32 value)
{
    const char bytes[] = {
        char(value & 0xff), char((value >> 8) & 0xff),
        char((value >> 16) & 0xff), char((value >> 24) & 0xff),
    };
    return device->write(bytes, sizeof(bytes)) == sizeof(bytes);
}

quint32 updateCrc32(quint32 crc, const QByteArray &data)
{
    for (const unsigned char byte : data) {
        crc ^= byte;
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xedb88320U & quint32(-qint32(crc & 1U)));
    }
    return crc;
}

quint16 dosDate(const QDateTime &dateTime)
{
    QDate date = dateTime.date();
    if (!date.isValid() || date.year() < 1980)
        date = QDate(1980, 1, 1);
    return quint16(((date.year() - 1980) << 9) | (date.month() << 5) | date.day());
}

quint16 dosTime(const QDateTime &dateTime)
{
    const QTime time = dateTime.time().isValid() ? dateTime.time() : QTime(0, 0);
    return quint16((time.hour() << 11) | (time.minute() << 5) | (time.second() / 2));
}

bool writeZip(const QString &path, QVector<ZipEntry> entries, QString *error)
{
    if (entries.size() > std::numeric_limits<quint16>::max()) {
        *error = ApplicationLogService::tr("Too many files for the diagnostic bundle.");
        return false;
    }
    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly)) {
        *error = output.errorString();
        return false;
    }

    constexpr quint16 utf8Flag = 0x0800;
    for (auto &entry : entries) {
        QFile source;
        qint64 sourceSize = entry.inlineData.size();
        if (!entry.sourcePath.isEmpty()) {
            source.setFileName(entry.sourcePath);
            if (!source.open(QIODevice::ReadOnly)) {
                *error = ApplicationLogService::tr("Could not read %1: %2")
                    .arg(QFileInfo(entry.sourcePath).fileName(), source.errorString());
                output.cancelWriting();
                return false;
            }
            sourceSize = source.size();
        }
        if (entry.name.size() > std::numeric_limits<quint16>::max()
            || sourceSize < 0 || sourceSize > std::numeric_limits<quint32>::max()
            || output.pos() > std::numeric_limits<quint32>::max()) {
            *error = ApplicationLogService::tr("The diagnostic bundle exceeds the ZIP format limits.");
            output.cancelWriting();
            return false;
        }
        quint32 crc = 0xffffffffU;
        if (source.isOpen()) {
            qint64 remaining = sourceSize;
            while (remaining > 0) {
                const QByteArray chunk = source.read(qMin<qint64>(remaining, 1024 * 1024));
                if (chunk.isEmpty()) {
                    *error = ApplicationLogService::tr("Could not read %1: %2")
                        .arg(QFileInfo(entry.sourcePath).fileName(), source.errorString());
                    output.cancelWriting();
                    return false;
                }
                crc = updateCrc32(crc, chunk);
                remaining -= chunk.size();
            }
            if (!source.seek(0)) {
                *error = source.errorString();
                output.cancelWriting();
                return false;
            }
        } else {
            crc = updateCrc32(crc, entry.inlineData);
        }
        entry.crc = crc ^ 0xffffffffU;
        entry.size = quint32(sourceSize);
        entry.offset = quint32(output.pos());
        if (!write32(&output, 0x04034b50) || !write16(&output, 20)
            || !write16(&output, utf8Flag) || !write16(&output, 0)
            || !write16(&output, dosTime(entry.modified))
            || !write16(&output, dosDate(entry.modified))
            || !write32(&output, entry.crc) || !write32(&output, entry.size)
            || !write32(&output, entry.size)
            || !write16(&output, quint16(entry.name.size()))
            || !write16(&output, 0) || !writeBytes(&output, entry.name)) {
            *error = output.errorString();
            output.cancelWriting();
            return false;
        }
        if (source.isOpen()) {
            qint64 remaining = sourceSize;
            while (remaining > 0) {
                const QByteArray chunk = source.read(qMin<qint64>(remaining, 1024 * 1024));
                if (chunk.isEmpty() || !writeBytes(&output, chunk)) {
                    *error = source.errorString().isEmpty()
                        ? output.errorString() : source.errorString();
                    output.cancelWriting();
                    return false;
                }
                remaining -= chunk.size();
            }
        } else if (!writeBytes(&output, entry.inlineData)) {
            *error = output.errorString();
            output.cancelWriting();
            return false;
        }
    }

    if (output.pos() > std::numeric_limits<quint32>::max()) {
        *error = ApplicationLogService::tr("The diagnostic bundle exceeds the ZIP format limits.");
        output.cancelWriting();
        return false;
    }
    const quint32 centralOffset = quint32(output.pos());
    for (const auto &entry : entries) {
        if (!write32(&output, 0x02014b50) || !write16(&output, 20)
            || !write16(&output, 20) || !write16(&output, utf8Flag)
            || !write16(&output, 0) || !write16(&output, dosTime(entry.modified))
            || !write16(&output, dosDate(entry.modified))
            || !write32(&output, entry.crc) || !write32(&output, entry.size)
            || !write32(&output, entry.size)
            || !write16(&output, quint16(entry.name.size()))
            || !write16(&output, 0) || !write16(&output, 0) || !write16(&output, 0)
            || !write16(&output, 0) || !write32(&output, 0)
            || !write32(&output, entry.offset) || !writeBytes(&output, entry.name)) {
            *error = output.errorString();
            output.cancelWriting();
            return false;
        }
    }
    const qint64 centralSize64 = output.pos() - centralOffset;
    if (centralSize64 > std::numeric_limits<quint32>::max()
        || !write32(&output, 0x06054b50) || !write16(&output, 0)
        || !write16(&output, 0) || !write16(&output, quint16(entries.size()))
        || !write16(&output, quint16(entries.size()))
        || !write32(&output, quint32(centralSize64))
        || !write32(&output, centralOffset) || !write16(&output, 0)) {
        *error = output.errorString().isEmpty()
            ? ApplicationLogService::tr("Could not finish the diagnostic bundle.")
            : output.errorString();
        output.cancelWriting();
        return false;
    }
    if (!output.commit()) {
        *error = output.errorString();
        return false;
    }
    return true;
}

QByteArray diagnosticManifest()
{
    QByteArray manifest;
    manifest += "PowerCommTools diagnostic bundle\n";
    manifest += "Generated (UTC): "
        + QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs).toUtf8() + '\n';
    manifest += "Application version: "
        + QCoreApplication::applicationVersion().toUtf8() + '\n';
    manifest += "Qt version: " + QByteArray(qVersion()) + '\n';
    manifest += "Operating system: " + QSysInfo::prettyProductName().toUtf8() + '\n';
    manifest += "\nThis bundle contains process log files only. It does not contain application "
                "settings or source documents. The newest log may omit entries still queued "
                "when the bundle was created.\n";
    return manifest;
}

bool isManagedLogName(const QString &name)
{
    static const QRegularExpression pattern(
        QStringLiteral("^\\d{8}.*\\.log(?:\\.\\d+)?$"));
    return pattern.match(name).hasMatch();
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

} // namespace

ApplicationLogService::ApplicationLogService(QObject *parent)
    : ApplicationLogService(PowerCommTools::Logging::applicationLogDirectory(), parent)
{
}

ApplicationLogService::ApplicationLogService(QString logDirectory, QObject *parent)
    : QObject(parent), m_logDirectory(QDir::cleanPath(std::move(logDirectory)))
{
    connect(&m_exportWatcher, &QFutureWatcher<QString>::finished, this, [this] {
        m_busy = false;
        emit busyChanged();
        const QString error = m_exportWatcher.result();
        setErrorString(error);
        emit diagnosticBundleFinished(error.isEmpty(), error);
    });
}

QString ApplicationLogService::qtVersion() const
{
    return QString::fromLatin1(qVersion());
}

void ApplicationLogService::setErrorString(const QString &error)
{
    if (m_errorString == error)
        return;
    m_errorString = error;
    emit errorStringChanged();
}

bool ApplicationLogService::openLogDirectory()
{
    QDir directory;
    if (!directory.mkpath(m_logDirectory)) {
        setErrorString(tr("Could not create the log directory."));
        return false;
    }
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(m_logDirectory))) {
        setErrorString(tr("The operating system could not open the log directory."));
        return false;
    }
    setErrorString({});
    return true;
}

bool ApplicationLogService::exportDiagnosticBundle(const QUrl &target)
{
    if (m_busy) {
        setErrorString(tr("A diagnostic bundle export is already running."));
        return false;
    }
    if (!target.isLocalFile() || target.toLocalFile().isEmpty()) {
        setErrorString(tr("Select a local ZIP file."));
        return false;
    }

    QVector<ZipEntry> entries;
    const QDateTime generated = QDateTime::currentDateTime();
    entries.append({QByteArrayLiteral("diagnostics.txt"), {}, diagnosticManifest(), generated});
    const QDir root(m_logDirectory);
    const std::array<QString, 3> subdirectories = {
        QStringLiteral("system"), QStringLiteral("communication"),
        QStringLiteral("performance"),
    };
    for (const auto &subdirectory : subdirectories) {
        const QString directoryPath = root.filePath(subdirectory);
        const QFileInfo directoryInfo(directoryPath);
        if (directoryInfo.exists() && isLinkLike(directoryInfo))
            continue;
        const QDir directory(directoryPath);
        const QFileInfoList files = directory.entryInfoList(
            QDir::Files | QDir::NoDotAndDotDot, QDir::Name);
        for (const auto &info : files) {
            if (info.isSymbolicLink() || !isManagedLogName(info.fileName()))
                continue;
            if (info.size() > std::numeric_limits<quint32>::max()) {
                setErrorString(tr("Log file is too large to export: %1")
                                   .arg(info.fileName()));
                return false;
            }
            entries.append({QStringLiteral("logs/%1/%2")
                                .arg(subdirectory, info.fileName()).toUtf8(),
                            info.absoluteFilePath(), {}, info.lastModified()});
        }
    }

    QString path = target.toLocalFile();
    if (!path.endsWith(QStringLiteral(".zip"), Qt::CaseInsensitive))
        path += QStringLiteral(".zip");
    // 目录枚举在 GUI 线程完成（只读元数据）；打包与读盘可能有数百 MiB，
    // 放到后台线程执行，界面在此期间保持可用（busy 属性用于禁用重复导出）。
    m_busy = true;
    emit busyChanged();
    setErrorString({});
    m_exportWatcher.setFuture(QtConcurrent::run([path, entries] {
        QString error;
        writeZip(path, entries, &error);
        return error;
    }));
    return true;
}
