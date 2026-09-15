#include <QGuiApplication>
#include <QCoreApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QUrl>
#include "applicationlogging.h"
#include "languageservice.h"
#include "iec61850networkhelper.h"
#include "powercommappruntimeservice.h"

#include <cstdio>
#include <cstdlib>

int main(int argc, char *argv[])
{
    if (isIec61850NetworkHelperInvocation(argc, argv)) {
        QCoreApplication helper(argc, argv);
        QCoreApplication::setOrganizationName(QStringLiteral("PowerComm"));
        QCoreApplication::setApplicationName(QStringLiteral("PowerCommTools"));
        return runIec61850NetworkHelper(argc, argv);
    }
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerComm"));
    QCoreApplication::setApplicationName(QStringLiteral("PowerCommTools"));
    QCoreApplication::setApplicationVersion(QStringLiteral(POWERCOMMTOOLS_VERSION));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    PowerCommTools::Logging::applyStartupFilterRules();
    const auto logConfig = PowerCommTools::Logging::createLogManagerConfig();
    const auto cleanupReport = PowerCommTools::Logging::pruneApplicationLogs(
        logConfig.baseDirectory);
    PowerComm::Logging::LogManager logManager(logConfig);
    QString loggingError;
    if (!logManager.install(&loggingError)) {
        std::fprintf(stderr, "Failed to install application logging: %s\n",
                     qUtf8Printable(loggingError));
    }
    qCInfo(PowerCommTools::Logging::applicationCategory).noquote()
        << "PowerCommTools started" << QCoreApplication::applicationVersion()
        << "with Qt" << qVersion();
    if (cleanupReport.removedFileCount > 0) {
        qCInfo(PowerCommTools::Logging::applicationCategory)
            << "Log retention removed" << cleanupReport.removedFileCount
            << "files and freed" << cleanupReport.removedBytes << "bytes";
    }
    for (const auto &error : cleanupReport.errors)
        qCWarning(PowerCommTools::Logging::applicationCategory).noquote() << error;

    QQmlApplicationEngine engine;
    // Install the saved language before creating any page or controller.
    engine.singletonInstance<LanguageService *>("PowerCommTools", "LanguageService");
    // Own the unified IEC104/IEC61850 project runtime for the full UI lifetime.
    engine.singletonInstance<PowerCommAppRuntimeService *>(
        "PowerCommTools", "PowerCommAppRuntime");
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule(QStringLiteral("PowerCommTools"), QStringLiteral("Main"));
    const int exitCode = app.exec();
    qCInfo(PowerCommTools::Logging::applicationCategory)
        << "PowerCommTools event loop exited with code" << exitCode;
    return exitCode;
}
