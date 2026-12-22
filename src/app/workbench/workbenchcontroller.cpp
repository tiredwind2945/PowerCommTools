#include "workbenchcontroller.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QLocalServer>
#include <QLocalSocket>
#include <QProcess>
#include <QTimer>
#include <QUuid>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace {
constexpr const char *ToolNames[] = {
    "PowerComm104", "PowerComm61850", "PowerCommFiles", "PowerCommNetwork", "PowerCommModbus", "PowerComm103"
};
constexpr int Iec103ToolIndex = 5;
constexpr int SocketBufferLimit = 160;
}

WorkbenchController::WorkbenchController(QObject *parent)
    : QObject(parent), m_server(new QLocalServer(this))
{
    m_server->setSocketOptions(QLocalServer::UserAccessOption);
    const QString name = QStringLiteral("powercomm-workbench-%1")
                             .arg(QUuid::createUuid().toString(QUuid::Id128));
    if (!m_server->listen(name))
        m_notice = tr("工作台无法建立本机通信：%1").arg(m_server->errorString());
    connect(m_server, &QLocalServer::newConnection,
            this, &WorkbenchController::acceptConnections);

    for (auto &tool : m_tools) {
        auto *entry = &tool;
        auto *process = tool.process = new QProcess(this);
        process->setStandardOutputFile(QProcess::nullDevice());
        process->setStandardErrorFile(QProcess::nullDevice());
        connect(process, &QProcess::started, this, [this] { changed(); });
        connect(process, &QProcess::errorOccurred, this, [this, entry](QProcess::ProcessError error) {
            if (error != QProcess::FailedToStart)
                return;
            entry->state = State::Failed;
            entry->token.clear();
            m_notice = tr("启动失败：%1").arg(entry->process->errorString());
            changed();
            finishShutdownIfIdle();
        });
        connect(process, &QProcess::finished, this, [this, entry](int code, QProcess::ExitStatus exit) {
            entry->token.clear();
            if (auto *socket = entry->socket) {
                entry->socket = nullptr;
                socket->abort();
            }
            entry->state = (exit == QProcess::NormalExit && code == 0) ? State::Idle : State::Failed;
            if (entry->state == State::Failed)
                m_notice = tr("工具异常退出。可双击应用重新打开。");
            changed();
            if (m_checking)
                advanceShutdown();
            else
                finishShutdownIfIdle();
        });
    }
}

void WorkbenchController::setThemeMode(const QString &mode)
{
    const auto value = mode.toLatin1();
    if (value == m_themeMode)
        return;
    m_themeMode = value;
    for (const auto &tool : m_tools) {
        if (tool.socket) {
            tool.socket->write("theme " + m_themeMode + '\n');
            tool.socket->flush();
        }
    }
}

void WorkbenchController::setLanguage(const QString &selection, const QString &effective)
{
    const auto value = selection.toLatin1() + ' ' + effective.toLatin1();
    if (value == m_language)
        return;
    m_language = value;
    for (const auto &tool : m_tools) {
        if (tool.socket && tool.supportsLanguage) {
            tool.socket->write("language " + m_language + '\n');
            tool.socket->flush();
        }
    }
}

bool WorkbenchController::iec103Enabled() const
{
    return POWERCOMMTOOLS_HAS_IEC103_APP;
}

QString WorkbenchController::executable(int index) const
{
    QString name = QString::fromLatin1(ToolNames[index]);
#ifdef Q_OS_WIN
    name += QStringLiteral(".exe");
#endif
    const QDir directory(QCoreApplication::applicationDirPath());
#ifdef Q_OS_MACOS
    // A suite install places its separate application bundles beside this bundle.
    const QString bundled = directory.absoluteFilePath(
        QStringLiteral("../../../%1.app/Contents/MacOS/%1").arg(name));
    if (QFileInfo(bundled).isExecutable())
        return bundled;
#endif
    return directory.absoluteFilePath(name);
}

bool WorkbenchController::isActive(const Tool &tool) const
{
    return tool.process->state() != QProcess::NotRunning;
}

bool WorkbenchController::hasActiveTools() const
{
    for (const auto &tool : m_tools)
        if (isActive(tool))
            return true;
    return false;
}

QStringList WorkbenchController::activeToolNames() const
{
    QStringList names;
    for (int i = 0; i < int(m_tools.size()); ++i) {
        if (!isActive(m_tools[i]))
            continue;
        names << (i == 2 ? tr("文件浏览") : i == 3 ? tr("网络调试") : QString::fromLatin1(ToolNames[i]));
    }
    return names;
}

QString WorkbenchController::state(int index) const
{
    if (index < 0 || index >= int(m_tools.size()))
        return {};
    if (index == Iec103ToolIndex && !iec103Enabled())
        return QStringLiteral("planned");
    const auto &tool = m_tools[index];
    switch (tool.state) {
    case State::Starting: return QStringLiteral("starting");
    case State::Running: return m_closing ? QStringLiteral("closing") : QStringLiteral("running");
    case State::Unresponsive: return QStringLiteral("unresponsive");
    case State::Failed: return QStringLiteral("failed");
    case State::Idle: return QFileInfo(executable(index)).isExecutable()
                                ? QStringLiteral("idle") : QStringLiteral("missing");
    }
    return {};
}

void WorkbenchController::openTool(int index)
{
    if (m_closing || index < 0 || index >= int(m_tools.size())
        || (index == Iec103ToolIndex && !iec103Enabled()))
        return;
    auto &tool = m_tools[index];
    m_notice.clear();
    if (isActive(tool)) {
        if (tool.socket) {
#ifdef Q_OS_WIN
            // The foreground launcher grants its managed child the right to activate.
            AllowSetForegroundWindow(static_cast<DWORD>(tool.process->processId()));
#endif
            tool.socket->write("raise\n");
            tool.socket->flush();
        } else if (tool.state == State::Unresponsive) {
            m_notice = tr("工具窗口未响应工作台，请从系统任务栏查看。不会重复启动。");
        }
        changed();
        return;
    }

    const QString path = executable(index);
    if (!m_server->isListening() || !QFileInfo(path).isExecutable()) {
        m_notice = !m_server->isListening() ? tr("工作台本机通信不可用。")
                                           : tr("未找到 %1，请检查安装。").arg(QFileInfo(path).fileName());
        changed();
        return;
    }
    tool.supportsLanguage = false;
    tool.token = QUuid::createUuid().toByteArray(QUuid::Id128);
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("POWERCOMM_WORKBENCH_SOCKET"), m_server->fullServerName());
    env.insert(QStringLiteral("POWERCOMM_WORKBENCH_TOKEN"), QString::fromLatin1(tool.token));
    env.insert(QStringLiteral("POWERCOMM_WORKBENCH_THEME"), QString::fromLatin1(m_themeMode));
    env.insert(QStringLiteral("POWERCOMM_WORKBENCH_LANGUAGE"), QString::fromLatin1(m_language));
    tool.process->setProcessEnvironment(env);
    tool.process->setProgram(path);
    tool.state = State::Starting;
    tool.process->start();
    changed();

    QTimer::singleShot(8000, this, [this, index, token = tool.token] {
        auto &current = m_tools[index];
        if (current.token != token || current.state != State::Starting)
            return;
        current.state = State::Unresponsive;
        m_notice = tr("工具尚未响应工作台，可从系统任务栏查看。");
        changed();
    });
}

void WorkbenchController::acceptConnections()
{
    while (auto *socket = m_server->nextPendingConnection()) {
        socket->setReadBufferSize(SocketBufferLimit);
        connect(socket, &QLocalSocket::disconnected, this, [this, socket] {
            for (auto &tool : m_tools)
                if (tool.socket == socket) {
                    tool.socket = nullptr;
                    if (isActive(tool))
                        tool.state = State::Unresponsive;
                    if (m_checking && isActive(tool))
                        cancelShutdown(tr("有工具在退出检查期间失去连接，未关闭其他工具。"));
                    else
                        changed();
                    break;
                }
            socket->deleteLater();
        });
        const auto authenticate = [this, socket] {
            if (socket->property("managed").toBool()) {
                while (socket->canReadLine()) {
                    const auto answer = socket->readLine(SocketBufferLimit).trimmed();
                    for (auto &tool : m_tools) {
                        if (tool.socket == socket) {
                            if (answer == "language-v1") {
                                if (!tool.supportsLanguage) {
                                    tool.supportsLanguage = true;
                                    socket->write("language " + m_language + '\n');
                                    socket->flush();
                                }
                            } else {
                                receiveCloseAnswer(tool, answer);
                            }
                            break;
                        }
                    }
                }
                if (socket->bytesAvailable() >= SocketBufferLimit)
                    socket->abort();
                return;
            }
            if (!socket->canReadLine()) {
                if (socket->bytesAvailable() >= SocketBufferLimit)
                    socket->abort();
                return;
            }
            const auto token = socket->readLine(SocketBufferLimit).trimmed();
            for (auto &tool : m_tools) {
                if (token.isEmpty() || tool.token != token || tool.socket || !isActive(tool))
                    continue;
                socket->setProperty("managed", true);
                tool.socket = socket;
                tool.supportsLanguage = false;
                tool.supportsCloseGuard = false;
                // Reconcile changes made while the child was starting.
                socket->write("theme " + m_themeMode + '\n');
                socket->flush();
                tool.state = State::Running;
                m_notice.clear();
                changed();
                return;
            }
            socket->abort();
        };
        connect(socket, &QLocalSocket::readyRead, this, authenticate);
        authenticate();
        QTimer::singleShot(2500, socket, [socket] {
            if (!socket->property("managed").toBool())
                socket->abort();
        });
    }
}

void WorkbenchController::closeTools()
{
    if (m_closing)
        return;
    // Check every process before sending any close. An unavailable window is
    // never force-terminated, nor do we start a partial shutdown in this case.
    for (const auto &tool : m_tools) {
        if (isActive(tool) && !tool.socket) {
            m_notice = tr("有工具正在启动或未回应。请稍候，或从任务栏关闭该工具后再退出。");
            changed();
            return;
        }
    }
    if (!hasActiveTools()) {
        emit toolsClosed();
        return;
    }
    m_closing = true;
    m_checking = true;
    const quint64 generation = ++m_closeGeneration;
    m_checkDeadline = QDeadlineTimer(CheckTimeoutMs, Qt::PreciseTimer);
    m_notice = tr("正在检查各工具是否有未保存内容…");
    changed();
    for (auto &tool : m_tools) {
        tool.readyToClose = false;
        if (tool.socket) {
            tool.socket->write("prepare " + QByteArray::number(generation) + '\n');
            tool.socket->flush();
        }
    }
    QTimer::singleShot(CheckTimeoutMs, Qt::PreciseTimer, this, [this, generation] {
        if (m_checking && generation == m_closeGeneration)
            advanceShutdown();
    });
}

void WorkbenchController::receiveCloseAnswer(Tool &tool, const QByteArray &answer)
{
    if (answer == "close-guard-v1") {
        tool.supportsCloseGuard = true;
        return;
    }
    const auto parts = answer.split(' ');
    if (parts.size() != 2 || parts[1] != QByteArray::number(m_closeGeneration))
        return;
    if (!m_checking) {
        // A veto may arrive before this child reports that it holds a guard.
        if (!m_closing && tool.supportsCloseGuard && parts[0] == "ready") {
            tool.socket->write("cancel " + parts[1] + '\n');
            tool.socket->flush();
        }
        return;
    }
    if (parts[0] == "blocked") {
        const auto index = int(&tool - m_tools.data());
        const QString name = index == 2 ? tr("文件浏览")
                           : index == 3 ? tr("网络调试") : QString::fromLatin1(ToolNames[index]);
        cancelShutdown(tr("%1 有未保存的内容。请切回处理，未关闭任何工具。").arg(name));
        return;
    }
    if (parts[0] == "ready") {
        tool.readyToClose = true;
        advanceShutdown();
    }
}

void WorkbenchController::advanceShutdown()
{
    // The timer event can run after a queued ready reply on a busy GUI thread.
    if (m_checkDeadline.hasExpired()) {
        cancelShutdown(tr("未能确认所有工具可以安全退出，未关闭任何工具。"));
        return;
    }
    for (const auto &tool : m_tools)
        if (isActive(tool) && !tool.readyToClose)
            return;
    m_checking = false;
    if (!hasActiveTools()) {
        emit toolsClosed();
        return;
    }
    m_notice = tr("正在等待各工具正常退出…");
    changed();
    for (const auto &tool : m_tools) {
        if (tool.socket) {
            tool.socket->write(tool.supportsCloseGuard
                                   ? "close " + QByteArray::number(m_closeGeneration) + '\n'
                                   : QByteArray("close\n"));
            tool.socket->flush();
        }
    }
    const quint64 generation = m_closeGeneration;
    QTimer::singleShot(CloseTimeoutMs, this, [this, generation] {
        if (m_closing && generation == m_closeGeneration)
            cancelShutdown(tr("仍有工具未退出。请在对应窗口处理提示，工作台不会强制结束程序。"));
    });
}

void WorkbenchController::cancelShutdown(const QString &notice)
{
    m_closing = false;
    m_checking = false;
    for (const auto &tool : m_tools) {
        if (tool.socket && tool.supportsCloseGuard) {
            tool.socket->write("cancel " + QByteArray::number(m_closeGeneration) + '\n');
            tool.socket->flush();
        }
    }
    m_notice = notice;
    changed();
}

void WorkbenchController::finishShutdownIfIdle()
{
    if (m_closing && !hasActiveTools())
        emit toolsClosed();
}

void WorkbenchController::changed()
{
    ++m_revision;
    emit toolsChanged();
}
