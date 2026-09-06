#include "networktoolcontroller.h"

#include "networkdiagnostichelpers.h"

#include <QDateTime>
#include <QFile>
#include <QAbstractSocket>
#include <QHostAddress>
#include <QNetworkAddressEntry>
#include <QNetworkInterface>
#include <QOperatingSystemVersion>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTimer>
#include <QUrl>

#include <utility>

#ifdef Q_OS_WIN
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <winsock2.h>
#  include <windows.h>
#  include <iphlpapi.h>
#endif

namespace {

QString addressText(quint32 networkAddress)
{
    const quint32 value = ((networkAddress & 0x000000ffU) << 24)
        | ((networkAddress & 0x0000ff00U) << 8)
        | ((networkAddress & 0x00ff0000U) >> 8)
        | ((networkAddress & 0xff000000U) >> 24);
    return QHostAddress(value).toString();
}

void appendTableRow(QVariantList &table, QVariantList row)
{
    // QList::append(QList) concatenates the values. Wrap the row explicitly so
    // QML receives a two-dimensional list instead of iterating cell strings.
    table.append(QVariant::fromValue(std::move(row)));
}

} // namespace

NetworkToolController::NetworkToolController(QObject *parent)
    : QObject(parent)
    , m_pingProcess(this)
{
    m_pingProcess.setProcessChannelMode(QProcess::MergedChannels);
    m_stopTimer.setSingleShot(true);
    connect(&m_stopTimer, &QTimer::timeout, this, [this] {
        if (m_stopRequested && m_pingProcess.state() != QProcess::NotRunning)
            m_pingProcess.kill();
    });
    m_tcpTimer.setSingleShot(true);
    connect(&m_tcpTimer, &QTimer::timeout, this, [this] {
        finishTcp(tr("连接超时"));
    });
    connect(&m_tcpSocket, &QTcpSocket::connected, this, [this] {
        finishTcp(tr("端口已开放，连接耗时 %1 ms").arg(m_tcpElapsed.elapsed()));
    });
    connect(&m_tcpSocket, &QTcpSocket::errorOccurred, this, [this] {
        finishTcp(tr("连接失败：%1").arg(m_tcpSocket.errorString()));
    });

    connect(&m_pingProcess, &QProcess::readyReadStandardOutput, this, [this] {
        appendPingOutput(QString::fromLocal8Bit(m_pingProcess.readAllStandardOutput()));
    });
    connect(&m_pingProcess, &QProcess::errorOccurred, this,
            [this](QProcess::ProcessError error) {
                if (error == QProcess::FailedToStart) {
                    appendPingOutput(tr("无法启动系统 Ping 程序。请确认 ping 命令可用。\n"));
                    setPingRunning(false);
                }
            });
    connect(&m_pingProcess,
            qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            &NetworkToolController::finishPing);

    refreshNetworkInformation();
}

NetworkToolController::~NetworkToolController()
{
    if (m_pingProcess.state() != QProcess::NotRunning) {
        m_pingProcess.kill();
        m_pingProcess.waitForFinished(100);
    }
}

bool NetworkToolController::pingRunning() const
{
    return m_pingRunning;
}

QString NetworkToolController::pingOutput() const
{
    return m_pingOutput;
}

QStringList NetworkToolController::interfaceChoices() const
{
    return m_interfaceChoices;
}

QVariantList NetworkToolController::adapterRows() const
{
    return m_adapterRows;
}

QVariantList NetworkToolController::routeRows() const
{
    return m_routeRows;
}

QVariantList NetworkToolController::pingHistory() const
{
    return m_pingHistory;
}

QString NetworkToolController::localAddress() const
{
    return m_localAddress;
}

QString NetworkToolController::systemDescription() const
{
    return QStringLiteral("%1 %2-bit")
        .arg(QOperatingSystemVersion::current().name())
        .arg(QSysInfo::WordSize);
}

QString NetworkToolController::lastRefreshTime() const
{
    return m_lastRefreshTime;
}

void NetworkToolController::startPing(const QString &target, int packetCount,
                                      int timeoutMs, bool continuous,
                                      int interfaceChoiceIndex)
{
    if (m_pingRunning)
        return;

    if (!NetworkDiagnostic::isValidPingTarget(target)) {
        m_pingOutput = tr("请输入有效的 IP 地址或域名。\n");
        emit pingOutputChanged();
        return;
    }
    if (packetCount < 1 || packetCount > 100 || timeoutMs < 100
        || timeoutMs > 10000) {
        m_pingOutput = tr("Ping 参数超出允许范围。\n");
        emit pingOutputChanged();
        return;
    }

    const QString program = QStandardPaths::findExecutable(QStringLiteral("ping"));
    if (program.isEmpty()) {
        m_pingOutput = tr("未找到系统 Ping 程序。\n");
        emit pingOutputChanged();
        return;
    }

    m_currentTarget = target.trimmed();
    m_currentPacketCount = packetCount;
    m_continuous = continuous;
    m_stopTimer.stop();
    m_stopRequested = false;
    m_pingOutput.clear();
    emit pingOutputChanged();

    NetworkDiagnostic::PingOptions options;
    options.target = m_currentTarget;
    options.packetCount = packetCount;
    options.timeoutMs = timeoutMs;
    options.continuous = continuous;
    const QHostAddress targetAddress(m_currentTarget);
    options.ipv6 = targetAddress.protocol() == QAbstractSocket::IPv6Protocol;
    if (options.ipv6 && interfaceChoiceIndex > 0) {
        appendPingOutput(tr("当前网卡选择只支持 IPv4；测试 IPv6 时请选择自动路由。\n"));
        return;
    }
    options.source = options.ipv6 ? QString() : sourceForChoice(interfaceChoiceIndex);

    setPingRunning(true);
    m_pingProcess.start(program,
                        NetworkDiagnostic::pingArguments(options,
#ifdef Q_OS_WIN
                                                         true
#else
                                                         false
#endif
                                                         ));
}

void NetworkToolController::stopPing()
{
    if (!m_pingRunning || m_pingProcess.state() == QProcess::NotRunning)
        return;

    if (m_stopRequested)
        return;
    m_stopRequested = true;
    appendPingOutput(tr("\n正在停止 Ping…\n"));
    m_pingProcess.terminate();
    m_stopTimer.start(1500);
}

void NetworkToolController::clearPingOutput()
{
    if (m_pingOutput.isEmpty())
        return;
    m_pingOutput.clear();
    emit pingOutputChanged();
}

void NetworkToolController::clearPingHistory()
{
    if (m_pingHistory.isEmpty())
        return;
    m_pingHistory.clear();
    emit pingHistoryChanged();
}

bool NetworkToolController::savePingOutput(const QUrl &fileUrl)
{
    const QString fileName = fileUrl.toLocalFile();
    if (fileName.isEmpty() || m_pingOutput.isEmpty())
        return false;

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        appendPingOutput(tr("\n保存失败：%1\n").arg(file.errorString()));
        return false;
    }
    const QByteArray contents = m_pingOutput.toUtf8();
    const qint64 bytesWritten = file.write(contents);
    if (bytesWritten != contents.size()) {
        appendPingOutput(tr("\n保存失败：未能写入完整结果。\n"));
        return false;
    }
    return true;
}

void NetworkToolController::refreshNetworkInformation()
{
    m_interfaces.clear();
    m_adapterRows.clear();
    m_interfaceChoices = {tr("自动选择（默认路由）")};
    m_localAddress = QStringLiteral("-");

    const QList<QNetworkInterface> interfaces = QNetworkInterface::allInterfaces();
    for (const QNetworkInterface &networkInterface : interfaces) {
        InterfaceEntry entry;
        entry.name = networkInterface.humanReadableName();
        if (entry.name.isEmpty())
            entry.name = networkInterface.name();
        entry.index = networkInterface.index();
        entry.enabled = networkInterface.flags().testFlag(QNetworkInterface::IsUp);
        entry.running = networkInterface.flags().testFlag(QNetworkInterface::IsRunning);

        for (const QNetworkAddressEntry &addressEntry : networkInterface.addressEntries()) {
            if (addressEntry.ip().protocol() != QAbstractSocket::IPv4Protocol)
                continue;
            entry.address = addressEntry.ip().toString();
            entry.netmask = addressEntry.netmask().toString();
            m_interfaces.append(entry);
        }

        if (entry.address.isEmpty()) {
            entry.address = QStringLiteral("-");
            entry.netmask = QStringLiteral("-");
        }
        if (entry.enabled && m_localAddress == QStringLiteral("-")
            && !networkInterface.flags().testFlag(QNetworkInterface::IsLoopBack)
            && entry.address != QStringLiteral("-")) {
            m_localAddress = entry.address;
        }

        if (entry.address == QStringLiteral("-"))
            m_interfaces.append(entry);
    }

    refreshRoutes();

    for (const QVariant &rowValue : std::as_const(m_routeRows)) {
        const QVariantList row = rowValue.toList();
        if (row.size() >= 6 && row.at(0).toString() == QStringLiteral("0.0.0.0")) {
            for (const auto &entry : std::as_const(m_interfaces)) {
                if (entry.index == row.at(5).toInt() && entry.address != QStringLiteral("-")) {
                    m_localAddress = entry.address;
                    break;
                }
            }
            break;
        }
    }

    for (const InterfaceEntry &entry : std::as_const(m_interfaces)) {
        QString gateway = QStringLiteral("-");
        for (const QVariant &rowValue : std::as_const(m_routeRows)) {
            const QVariantList row = rowValue.toList();
            if (row.size() >= 6 && row.at(0).toString() == QStringLiteral("0.0.0.0")
                && row.at(5).toInt() == entry.index) {
                gateway = row.at(2).toString();
                break;
            }
        }
        appendTableRow(m_adapterRows,
                       QVariantList{entry.name,
                                    !entry.enabled ? tr("已禁用") : entry.running ? tr("已启用") : tr("未连接"),
                                    entry.address, entry.netmask, gateway});
        if (entry.enabled && entry.address != QStringLiteral("-"))
            m_interfaceChoices.append(QStringLiteral("%1 (%2)").arg(entry.name, entry.address));
    }

    // The sixth route value is an internal interface index used to associate a
    // default gateway with its adapter. Do not expose it to the QML table.
    for (QVariant &rowValue : m_routeRows) {
        QVariantList row = rowValue.toList();
        if (row.size() > 5)
            row.removeLast();
        rowValue = row;
    }

    m_lastRefreshTime = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    emit networkInformationChanged();
}

void NetworkToolController::appendPingOutput(const QString &text)
{
    if (text.isEmpty())
        return;
    m_pingOutput.append(text);
    // Keep the visible session buffer bounded during continuous diagnostics.
    constexpr qsizetype maximumCharacters = 128 * 1024;
    if (m_pingOutput.size() > maximumCharacters)
        m_pingOutput = m_pingOutput.right(maximumCharacters);
    emit pingOutputChanged();
}

void NetworkToolController::setPingRunning(bool running)
{
    if (m_pingRunning == running)
        return;
    m_pingRunning = running;
    emit pingRunningChanged();
}

void NetworkToolController::finishPing(int exitCode, QProcess::ExitStatus exitStatus)
{
    m_stopTimer.stop();
    appendPingOutput(QString::fromLocal8Bit(m_pingProcess.readAllStandardOutput()));
    const bool successful = !m_stopRequested && exitStatus == QProcess::NormalExit
        && exitCode == 0;
    if (m_stopRequested)
        appendPingOutput(tr("Ping 已停止。\n"));
    else if (successful)
        appendPingOutput(tr("\nPing 测试完成。\n"));
    else
        appendPingOutput(tr("\nPing 测试未通过（退出码 %1）。\n").arg(exitCode));

    setPingRunning(false);
    addHistoryEntry(successful, exitCode);
}

void NetworkToolController::addHistoryEntry(bool successful, int exitCode)
{
    QVariantMap entry;
    entry.insert(QStringLiteral("address"), m_currentTarget);
    entry.insert(QStringLiteral("testName"), tr("Ping 测试"));
    entry.insert(QStringLiteral("stateText"), m_stopRequested ? tr("状态：已停止")
                                                               : successful ? tr("状态：连通")
                                                                            : tr("状态：测试失败，请查看输出"));
    entry.insert(QStringLiteral("successful"), successful);
    entry.insert(QStringLiteral("detailText"),
                 tr("配置：%1\n退出码：%2\n测试时间：%3\n实际统计见测试输出")
                     .arg(m_continuous ? tr("持续 Ping") : tr("%1 次").arg(m_currentPacketCount))
                     .arg(exitCode)
                     .arg(QDateTime::currentDateTime().toString(
                         QStringLiteral("yyyy-MM-dd HH:mm:ss"))));
    m_pingHistory.prepend(entry);
    while (m_pingHistory.size() > 3)
        m_pingHistory.removeLast();
    emit pingHistoryChanged();
}

QString NetworkToolController::sourceForChoice(int choiceIndex) const
{
    if (choiceIndex <= 0)
        return {};

    int enabledChoice = 0;
    for (const InterfaceEntry &entry : m_interfaces) {
        if (!entry.enabled || entry.address == QStringLiteral("-"))
            continue;
        ++enabledChoice;
        if (enabledChoice == choiceIndex)
            return entry.address;
    }
    return {};
}

void NetworkToolController::startTcp(const QString &target, int port, int timeoutMs)
{
    if (m_tcpRunning)
        return;
    if (!NetworkDiagnostic::isValidPingTarget(target) || port < 1 || port > 65535
        || timeoutMs < 100 || timeoutMs > 60000) {
        m_tcpResult = tr("请输入有效的目标、端口（1–65535）和超时。");
        emit tcpChanged();
        return;
    }
    m_tcpRunning = true;
    m_tcpResult = tr("正在连接 %1:%2…").arg(target.trimmed()).arg(port);
    emit tcpChanged();
    m_tcpElapsed.start();
    m_tcpTimer.start(timeoutMs);
    m_tcpSocket.connectToHost(target.trimmed(), static_cast<quint16>(port));
}

void NetworkToolController::finishTcp(const QString &result)
{
    if (!m_tcpRunning)
        return;
    m_tcpRunning = false;
    m_tcpTimer.stop();
    m_tcpResult = result;
    m_tcpSocket.abort();
    emit tcpChanged();
}

void NetworkToolController::stopTcp()
{
    finishTcp(tr("检测已取消"));
}

void NetworkToolController::refreshRoutes()
{
    m_routeRows.clear();

#ifdef Q_OS_WIN
    ULONG tableSize = 0;
    if (GetIpForwardTable(nullptr, &tableSize, TRUE) != ERROR_INSUFFICIENT_BUFFER
        || tableSize == 0) {
        return;
    }

    QByteArray tableStorage(static_cast<qsizetype>(tableSize), Qt::Uninitialized);
    auto *table = reinterpret_cast<PMIB_IPFORWARDTABLE>(tableStorage.data());
    if (GetIpForwardTable(table, &tableSize, TRUE) != NO_ERROR)
        return;

    for (DWORD index = 0; index < table->dwNumEntries; ++index) {
        const MIB_IPFORWARDROW &route = table->table[index];
        const QString destination = addressText(route.dwForwardDest);
        const QString gateway = addressText(route.dwForwardNextHop);
        const QNetworkInterface networkInterface =
            QNetworkInterface::interfaceFromIndex(route.dwForwardIfIndex);
        QString interfaceAddress = QStringLiteral("-");
        for (const QNetworkAddressEntry &entry : networkInterface.addressEntries()) {
            if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol) {
                interfaceAddress = networkInterface.humanReadableName();
                break;
            }
        }
        appendTableRow(m_routeRows, QVariantList{
            destination,
            addressText(route.dwForwardMask),
            gateway == QStringLiteral("0.0.0.0") ? tr("在链路上") : gateway,
            interfaceAddress,
            QString::number(route.dwForwardMetric1),
            static_cast<int>(route.dwForwardIfIndex)});
    }
#elif defined(Q_OS_LINUX)
    QFile routeFile(QStringLiteral("/proc/net/route"));
    if (!routeFile.open(QIODevice::ReadOnly | QIODevice::Text))
        return;
    routeFile.readLine();
    while (!routeFile.atEnd()) {
        const QList<QByteArray> fields = routeFile.readLine().simplified().split(' ');
        if (fields.size() < 8)
            continue;
        const QNetworkInterface networkInterface =
            QNetworkInterface::interfaceFromName(QString::fromLocal8Bit(fields.at(0)));
        QString interfaceAddress = QStringLiteral("-");
        for (const QNetworkAddressEntry &entry : networkInterface.addressEntries()) {
            if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol) {
                interfaceAddress = networkInterface.humanReadableName();
                break;
            }
        }
        const QString gateway = NetworkDiagnostic::ipv4FromLittleEndianHex(
            QString::fromLatin1(fields.at(2)));
        appendTableRow(m_routeRows, QVariantList{
            NetworkDiagnostic::ipv4FromLittleEndianHex(QString::fromLatin1(fields.at(1))),
            NetworkDiagnostic::ipv4FromLittleEndianHex(QString::fromLatin1(fields.at(7))),
            gateway == QStringLiteral("0.0.0.0") ? tr("在链路上") : gateway,
            interfaceAddress,
            QString::fromLatin1(fields.at(6)),
            networkInterface.index()});
    }
#endif
}
