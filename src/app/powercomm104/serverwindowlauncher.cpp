#include "serverwindowlauncher.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QProcess>

bool ServerWindowLauncher::open(int currentPort)
{
    // 只建议端口，不提前占用。是否可用由新窗口实际启动监听时判断。
    const auto nextPort = [](int port) { return port < 65535 ? port + 1 : 2404; };
    int port = nextPort(m_lastSuggestedPort ? m_lastSuggestedPort : currentPort);
    if (port == currentPort)
        port = nextPort(port);
    // 只有自解压包提供此文件。主窗口退出后，解压器还需保留临时窗口的插件和 QML。
    QFile children(QDir(QCoreApplication::applicationDirPath()).filePath(
        QStringLiteral("powercomm-detached.pids")));
    if (children.exists() && !children.open(QIODevice::Append | QIODevice::ExistingOnly))
        return false;

    qint64 pid = 0;
    if (!QProcess::startDetached(QCoreApplication::applicationFilePath(),
                                 {QStringLiteral("--temporary-server"), QString::number(port)},
                                 {}, &pid))
        return false;
    if (children.isOpen()) {
        const auto entry = QByteArray::number(pid) + '\n';
        if (children.write(entry) != entry.size() || !children.flush())
            qWarning("Failed to register temporary server with the self-extracting package");
    }
    m_lastSuggestedPort = port;
    return true;
}
