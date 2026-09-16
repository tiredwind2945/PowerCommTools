#include "applicationrunner.h"

#include "applicationlogging.h"
#include "languageservice.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

#include <cstdio>
#include <cstdlib>

int runGuiApplication(int argc, char *argv[], const ApplicationLaunchConfig &config)
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerComm"));
    QCoreApplication::setApplicationName(QString::fromUtf8(config.applicationName));
    QCoreApplication::setApplicationVersion(QStringLiteral(POWERCOMMTOOLS_VERSION));
    QGuiApplication::setWindowIcon(
        QIcon(QStringLiteral(":/qt/qml/PowerComm/AppSupport/icons/app.png")));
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
        << config.applicationName << "started"
        << QCoreApplication::applicationVersion() << "with Qt" << qVersion();
    if (cleanupReport.removedFileCount > 0) {
        qCInfo(PowerCommTools::Logging::applicationCategory)
            << "Log retention removed" << cleanupReport.removedFileCount
            << "files and freed" << cleanupReport.removedBytes << "bytes";
    }
    for (const auto &error : cleanupReport.errors)
        qCWarning(PowerCommTools::Logging::applicationCategory).noquote() << error;

    QQmlApplicationEngine engine;
    engine.singletonInstance<LanguageService *>("PowerComm.Services", "LanguageService");
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule(QString::fromUtf8(config.qmlUri),
                          QString::fromUtf8(config.rootType));
    const int exitCode = app.exec();
    qCInfo(PowerCommTools::Logging::applicationCategory)
        << config.applicationName << "event loop exited with code" << exitCode;
    return exitCode;
}
