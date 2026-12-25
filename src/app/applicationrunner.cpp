#include "applicationrunner.h"

#include "applicationlogging.h"
#include "communicationlogcontroller.h"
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
#include <QTimer>
#include <QVariant>
#include <memory>

#ifdef Q_OS_WIN
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QScopeGuard>
#include <iterator>
#include <qt_windows.h>
#include <shobjidl.h>
#endif

#include <cstdio>
#include <cstdlib>

namespace {
constexpr int GuardGraceMs = 2000;

#ifdef Q_OS_WIN
// 7-Zip 只等待 RunProgram。主程序销毁 Qt 和协议对象后，再让解压目录存活到
// 最后一个独立窗口退出。进程 ID 可能复用，必须核对仍在运行的程序来自本次解压。
void waitForExtractedWindows(const QString &directory)
{
    if (directory.isEmpty())
        return;
    QFile children(QDir(directory).filePath(QStringLiteral("powercomm-detached.pids")));
    if (!children.open(QIODevice::ReadOnly))
        return;
    const QDir extracted(directory);
    while (!children.atEnd()) {
        const auto pid = children.readLine().trimmed().toUInt();
        if (!pid || pid == GetCurrentProcessId())
            continue;
        const auto process = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (!process)
            continue;
        wchar_t path[32768];
        DWORD length = DWORD(std::size(path));
        if (QueryFullProcessImageNameW(process, 0, path, &length)
            && QFileInfo(QString::fromWCharArray(path, length)).dir() == extracted)
            WaitForSingleObject(process, INFINITE);
        CloseHandle(process);
    }
}
#endif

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

bool applyWorkbenchLanguage(LanguageService &service, const QByteArray &payload)
{
    const auto fields = payload.split(' ');
    return fields.size() == 2 && service.applyWorkbenchLanguage(
        QString::fromLatin1(fields.at(0)), QString::fromLatin1(fields.at(1)));
}

} // namespace

void connectToWorkbench(QGuiApplication &app, QWindow *rootWindow,
                        const QByteArray &endpoint, const QByteArray &token, ThemeService *theme,
                        LanguageService *language)
{
    if (!rootWindow || endpoint.isEmpty() || token.size() != 32)
        return;
    auto *socket = new QLocalSocket(rootWindow);
    const QPointer<QWindow> window(rootWindow);
    // A disconnected or stalled launcher must not leave snapshot capture disabled.
    auto *guard = new QTimer(socket);
    guard->setSingleShot(true);
    guard->setTimerType(Qt::PreciseTimer);
    const auto release = [guard] {
        guard->stop();
        CommunicationLogController::setSnapshotCaptureBlocked(false);
    };
    QObject::connect(guard, &QTimer::timeout, guard, release);
    QObject::connect(socket, &QLocalSocket::disconnected, guard, release);
    QObject::connect(socket, &QObject::destroyed, &app, [] {
        CommunicationLogController::setSnapshotCaptureBlocked(false);
    });
    socket->setReadBufferSize(64);
    QObject::connect(socket, &QLocalSocket::connected, &app, [socket, token] {
        socket->write(token + '\n');
        socket->flush();
    });
    QObject::connect(socket, &QLocalSocket::readyRead, &app, [socket, window, guard, release,
                      generation = quint64(0), committed = false, theme = QPointer<ThemeService>(theme),
                      language = QPointer<LanguageService>(language), advertisedLanguage = false]() mutable {
        while (window && socket->canReadLine()) {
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
                // A theme message follows token authentication. Older launchers ignore this
                // capability and older children never receive an unrecognized command.
                if (language && language->workbenchManaged() && !advertisedLanguage) {
                    advertisedLanguage = true;
                    socket->write("language-v1\n");
                    socket->flush();
                }
            } else if (command.startsWith("language ")) {
                if (language && language->workbenchManaged())
                    applyWorkbenchLanguage(*language, command.mid(9));
            } else if (command.startsWith("prepare ")) {
                const auto id = command.mid(8);
                const quint64 next = id.toULongLong();
                if (!next || id != QByteArray::number(next) || next <= generation)
                    continue;
                generation = next;
                committed = false;
                QVariant ready;
                const bool queried = QMetaObject::invokeMethod(window.data(), "workbenchCanClose",
                                                               Q_RETURN_ARG(QVariant, ready));
                if (queried && ready.toBool()) {
                    CommunicationLogController::setSnapshotCaptureBlocked(true);
                    guard->start(WorkbenchController::CheckTimeoutMs + GuardGraceMs);
                    // Older launchers ignore the capability and still read ready.
                    socket->write("close-guard-v1\nready " + id + '\n');
                } else {
                    release();
                    socket->write("blocked " + id + '\n');
                }
                socket->flush();
            } else if (command.startsWith("cancel ")) {
                if (command.mid(7) == QByteArray::number(generation))
                    release();
            } else if (command == "close" || command.startsWith("close ")) {
                if (!guard->isActive() || committed
                    || (command != "close" && command.mid(6) != QByteArray::number(generation)))
                    continue;
                committed = true;
                guard->start(WorkbenchController::CloseTimeoutMs + GuardGraceMs);
                if (!dispatchOptionalWindowHook(window.data(), "workbenchRequestClose()"))
                    // Use the regular QML closing path, including asynchronous cleanup.
                    window->close();
            } else {
                socket->abort();
                return;
            }
        }
        if (window && socket->bytesAvailable() >= 64)
            socket->abort();
    });
    socket->connectToServer(QString::fromUtf8(endpoint));
}

int runGuiApplication(int argc, char *argv[], const ApplicationLaunchConfig &config)
{
    const QByteArray workbenchEndpoint = qgetenv("POWERCOMM_WORKBENCH_SOCKET");
    const QByteArray workbenchToken = qgetenv("POWERCOMM_WORKBENCH_TOKEN");
    const QString workbenchTheme = QString::fromUtf8(qgetenv("POWERCOMM_WORKBENCH_THEME"));
    const QByteArray workbenchLanguage = qgetenv("POWERCOMM_WORKBENCH_LANGUAGE");
    qunsetenv("POWERCOMM_WORKBENCH_LANGUAGE");
    qunsetenv("POWERCOMM_WORKBENCH_THEME");
    qunsetenv("POWERCOMM_WORKBENCH_SOCKET");
    qunsetenv("POWERCOMM_WORKBENCH_TOKEN");
#ifdef Q_OS_WIN
    // Separate taskbar grouping for the launcher and each standalone tool.
    const std::wstring appId = (QStringLiteral("PowerComm.") + QString::fromUtf8(config.applicationName))
                                   .toStdWString();
    SetCurrentProcessExplicitAppUserModelID(appId.c_str());
    QString extractionDirectory;
    const auto retainPackage = qScopeGuard([&] { waitForExtractedWindows(extractionDirectory); });
#endif
    QGuiApplication app(argc, argv);
#ifdef Q_OS_WIN
    if (app.arguments().contains(QStringLiteral("--self-extracting"))) {
        extractionDirectory = QCoreApplication::applicationDirPath();
        QFile children(QDir(extractionDirectory).filePath(QStringLiteral("powercomm-detached.pids")));
        if (!children.open(QIODevice::WriteOnly | QIODevice::NewOnly))
            extractionDirectory.clear();
    }
#endif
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

    // Keep controller alive until after the engine destroys QML context users.
    std::unique_ptr<WorkbenchController> workbench;
    QQmlApplicationEngine engine;
    auto *language = engine.singletonInstance<LanguageService *>("PowerComm.Services", "LanguageService");
    const bool managed = !config.workbench && !workbenchEndpoint.isEmpty() && workbenchToken.size() == 32;
    if (language && config.workbench) {
        language->useWorkbenchPreference();
    } else if (language && managed && !applyWorkbenchLanguage(*language, workbenchLanguage)) {
        // A legacy launcher supplies no language. Keep the existing application language
        // without exposing a child setting or writing its standalone preference.
        language->applyWorkbenchLanguage(language->language(), language->effectiveLanguage());
    }
    if (config.workbench) {
        workbench = std::make_unique<WorkbenchController>();
        engine.rootContext()->setContextProperty(QStringLiteral("workbench"), workbench.get());
    }
    if (language && workbench) {
        const auto synchronize = [controller = workbench.get(), language] {
            controller->setLanguage(language->language(), language->effectiveLanguage());
        };
        synchronize();
        QObject::connect(language, &LanguageService::languageChanged, workbench.get(), synchronize);
    }
    auto *theme = engine.singletonInstance<ThemeService *>("PowerComm.Services", "ThemeService");
    if (theme && workbench) {
        workbench->setThemeMode(theme->mode());
        QObject::connect(theme, &ThemeService::modeChanged, workbench.get(),
                         [controller = workbench.get(), theme] { controller->setThemeMode(theme->mode()); });
    } else if (theme && managed) {
        // Apply before creating QML windows so the launch stays on the selected palette.
        theme->applyWorkbenchMode(ThemeService::isValidMode(workbenchTheme)
                                      ? workbenchTheme : QStringLiteral("light"));
    }
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule(QString::fromUtf8(config.qmlUri),
                          QString::fromUtf8(config.rootType));
    if (managed && !engine.rootObjects().isEmpty())
        connectToWorkbench(app, qobject_cast<QWindow *>(engine.rootObjects().constFirst()),
                           workbenchEndpoint, workbenchToken, theme, language);
    const int exitCode = app.exec();
    qCInfo(PowerCommTools::Logging::applicationCategory)
        << config.applicationName << "event loop exited with code" << exitCode;
    return exitCode;
}
