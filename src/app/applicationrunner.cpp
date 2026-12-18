#include "applicationrunner.h"

#include "applicationlogging.h"
#include "languageservice.h"
#include "themeservice.h"
#include "workbench/workbenchcontroller.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QMetaMethod>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QLocalSocket>
#include <QQmlContext>
#include <QWindow>
#include <QPointer>
#include <QVariant>
#include <memory>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <shobjidl.h>
#endif

#include <cstdio>
#include <cstdlib>

namespace {

bool dispatchOptionalWindowHook(QWindow *window, const char *signature)
{
    const auto *meta = window->metaObject();
    const int index = meta->indexOfMethod(signature);
    if (index < 0)
        return false;

    // A recognized hook owns the operation; do not raise or close the wrong window
    // if its invocation fails.
    if (!meta->method(index).invoke(window, Qt::DirectConnection))
        qWarning("Could not invoke workbench window hook %s", signature);
    return true;
}

void connectToWorkbench(QGuiApplication &app, QWindow *rootWindow,
                        const QByteArray &endpoint, const QByteArray &token, ThemeService *theme)
{
    if (!rootWindow || endpoint.isEmpty() || token.size() != 32)
        return;
    auto *socket = new QLocalSocket(&app);
    const QPointer<QWindow> window(rootWindow);
    socket->setReadBufferSize(64);
    QObject::connect(socket, &QLocalSocket::connected, &app, [socket, token] {
        socket->write(token + '\n');
        socket->flush();
    });
    QObject::connect(socket, &QLocalSocket::readyRead, &app, [socket, window, theme = QPointer<ThemeService>(theme)] {
        while (socket->canReadLine() && window) {
            const QByteArray command = socket->readLine(64).trimmed();
            if (command == "raise") {
                if (dispatchOptionalWindowHook(window.data(), "workbenchRaise()"))
                    continue;
                // Clearing minimized preserves an underlying maximized state.
                if (window->windowStates().testFlag(Qt::WindowMinimized))
                    window->setWindowStates(window->windowStates() & ~Qt::WindowMinimized);
                window->show();
                window->raise();
                window->requestActivate();
            } else if (command.startsWith("theme ")) {
                if (theme && theme->workbenchManaged())
                    theme->applyWorkbenchMode(QString::fromLatin1(command.mid(6)));
            } else if (command.startsWith("prepare ")) {
                QVariant ready;
                const bool queried = QMetaObject::invokeMethod(window.data(), "workbenchCanClose",
                                                               Q_RETURN_ARG(QVariant, ready));
                socket->write((queried && ready.toBool() ? "ready " : "blocked ")
                              + command.mid(8) + '\n');
                socket->flush();
            } else if (command == "close") {
                if (!dispatchOptionalWindowHook(window.data(), "workbenchRequestClose()"))
                    // Use the regular QML closing path, including asynchronous cleanup.
                    window->close();
            } else {
                socket->abort();
                return;
            }
        }
        if (socket->bytesAvailable() >= 64)
            socket->abort();
    });
    socket->connectToServer(QString::fromUtf8(endpoint));
}

} // namespace

int runGuiApplication(int argc, char *argv[], const ApplicationLaunchConfig &config)
{
    const QByteArray workbenchEndpoint = qgetenv("POWERCOMM_WORKBENCH_SOCKET");
    const QByteArray workbenchToken = qgetenv("POWERCOMM_WORKBENCH_TOKEN");
    const QString workbenchTheme = QString::fromUtf8(qgetenv("POWERCOMM_WORKBENCH_THEME"));
    qunsetenv("POWERCOMM_WORKBENCH_THEME");
    qunsetenv("POWERCOMM_WORKBENCH_SOCKET");
    qunsetenv("POWERCOMM_WORKBENCH_TOKEN");
#ifdef Q_OS_WIN
    // Separate taskbar grouping for the launcher and each standalone tool.
    const std::wstring appId = (QStringLiteral("PowerComm.") + QString::fromUtf8(config.applicationName))
                                   .toStdWString();
    SetCurrentProcessExplicitAppUserModelID(appId.c_str());
#endif
    QGuiApplication app(argc, argv);
    app.setDesktopFileName(QString::fromUtf8(config.applicationName));
    QCoreApplication::setOrganizationName(QStringLiteral("PowerComm"));
    QCoreApplication::setApplicationName(QString::fromUtf8(config.applicationName));
    QCoreApplication::setApplicationVersion(QStringLiteral(POWERCOMMTOOLS_VERSION));
    QGuiApplication::setWindowIcon(
        QIcon(QString::fromUtf8(config.iconResource)));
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

    auto workbench = config.workbench ? std::make_unique<WorkbenchController>() : nullptr;
    QQmlApplicationEngine engine;
    if (workbench)
        engine.rootContext()->setContextProperty(QStringLiteral("workbench"), workbench.get());
    engine.singletonInstance<LanguageService *>("PowerComm.Services", "LanguageService");
    auto *theme = engine.singletonInstance<ThemeService *>("PowerComm.Services", "ThemeService");
    if (theme && workbench) {
        workbench->setThemeMode(theme->mode());
        QObject::connect(theme, &ThemeService::modeChanged, workbench.get(),
                         [controller = workbench.get(), theme] { controller->setThemeMode(theme->mode()); });
    } else if (theme && !workbenchEndpoint.isEmpty() && workbenchToken.size() == 32) {
        // Apply before creating QML windows so the launch stays on the selected palette.
        theme->applyWorkbenchMode(ThemeService::isValidMode(workbenchTheme)
                                      ? workbenchTheme : QStringLiteral("light"));
    }
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule(QString::fromUtf8(config.qmlUri),
                          QString::fromUtf8(config.rootType));
    if (!engine.rootObjects().isEmpty())
        connectToWorkbench(app, qobject_cast<QWindow *>(engine.rootObjects().constFirst()),
                           workbenchEndpoint, workbenchToken, theme);
    const int exitCode = app.exec();
    qCInfo(PowerCommTools::Logging::applicationCategory)
        << config.applicationName << "event loop exited with code" << exitCode;
    return exitCode;
}
