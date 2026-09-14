#pragma once

#include <powercomm/logging/LogManager.h>

#include <QLoggingCategory>
#include <QDate>
#include <QStringList>
#include <QVector>

namespace PowerCommTools::Logging {

Q_DECLARE_LOGGING_CATEGORY(applicationCategory)

struct LogRetentionPolicy
{
    QString subdirectory;
    int maxAgeDays = 0;
    qint64 maxBytes = 0;
};

struct LogCleanupReport
{
    int removedFileCount = 0;
    qint64 removedBytes = 0;
    QStringList errors;
};

PowerComm::Logging::LogManagerConfig createLogManagerConfig();
QString applicationLogDirectory();
QVector<LogRetentionPolicy> applicationLogRetentionPolicies();
LogCleanupReport pruneApplicationLogs(
    const QString &baseDirectory,
    const QVector<LogRetentionPolicy> &policies = applicationLogRetentionPolicies(),
    const QDate &today = QDate::currentDate());
QStringList defaultFilterRules();
void applyStartupFilterRules();

} // namespace PowerCommTools::Logging
