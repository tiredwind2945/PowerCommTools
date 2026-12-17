#include "networkprobeadapter.h"
#include "networkdiagnostichelpers.h"
#include <QStandardPaths>
#include <QRegularExpression>
#include <QProcessEnvironment>
#include <QNetworkProxy>
#include <memory>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

NetworkProbeAdapter::NetworkProbeAdapter(QObject *parent) : QObject(parent)
{
    m_socket.setProxy(QNetworkProxy::NoProxy);
    m_deadline.setSingleShot(true);
    connect(&m_deadline, &QTimer::timeout, this, [this] {
        if (m_lookup >= 0)
            finish("Failed", -1, tr("域名解析超时"), "dns");
        else if (!m_transportStarted)
            finish("Failed", -1, tr("本机检测准备超时"), "localEnvironment");
        else
            finish("Failed", -1, m_tcp ? tr("连接超时") : tr("请求超时"), "timeout");
    });
    connect(&m_socket, &QTcpSocket::connected, this, [this] {
        if (m_active)
            emit connectedSource(m_socket.localAddress());
        finish("Success", m_elapsed.elapsed(), {});
    });
    connect(&m_socket, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError error) {
        const bool refused = error == QAbstractSocket::ConnectionRefusedError;
        const QString category = !m_transportStarted ? "sourceBinding"
            : refused ? "tcpRefused"
            : error == QAbstractSocket::SocketTimeoutError ? "timeout"
            : "transportUnclassified";
        finish("Failed", -1, refused ? tr("连接被拒绝") : m_socket.errorString(), category);
    });
    m_process.setProcessChannelMode(QProcess::MergedChannels);
    connect(&m_process, &QProcess::started, this, [this] { m_transportStarted = true; });
    connect(&m_process, &QProcess::readyReadStandardOutput, this, [this] { m_output += m_process.readAllStandardOutput(); });
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) finish("Failed", -1, tr("无法启动系统 ping"), "localEnvironment");
    });
    connect(&m_process, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this, [this](int code, QProcess::ExitStatus exitStatus) {
        if (!m_active) return;
        m_output += m_process.readAllStandardOutput();
        QString output;
#ifdef Q_OS_WIN
        const int count = MultiByteToWideChar(CP_OEMCP, 0, m_output.constData(), m_output.size(), nullptr, 0);
        output.resize(count);
        MultiByteToWideChar(CP_OEMCP, 0, m_output.constData(), m_output.size(), reinterpret_cast<wchar_t *>(output.data()), count);
#else
        output = QString::fromUtf8(m_output);
#endif
        emit log(output.trimmed());
        // TTL identifies an IPv4 echo reply and avoids treating an ICMP
        // destination-unreachable message as a successful Windows ping.
        const auto time = QRegularExpression(QStringLiteral("([=<])\\s*([0-9]+(?:[.,][0-9]+)?)\\s*(?:ms|毫秒)"),
            QRegularExpression::CaseInsensitiveOption).match(output);
        const bool reply = output.contains("TTL=", Qt::CaseInsensitive) || (m_ipv6 && time.hasMatch());
        if (exitStatus == QProcess::NormalExit && code == 0 && reply) {
            finish("Success", time.hasMatch() ? (time.captured(1) == "<" ? 0 : time.captured(2).replace(',', '.').toDouble()) : -1, {});
        } else {
            QString reason = tr("未收到 Echo 回复；详见日志");
            QString category = QStringLiteral("pingUnclassified");
            if (output.contains("permitted", Qt::CaseInsensitive) || output.contains("Permission", Qt::CaseInsensitive)
                || output.contains(QStringLiteral("权限"))) {
                reason = tr("权限不足");
                category = QStringLiteral("localEnvironment");
            } else if (output.contains("unreachable", Qt::CaseInsensitive) || output.contains(QStringLiteral("无法访问"))
                       || output.contains(QStringLiteral("不可达"))) {
                reason = tr("目标或网络不可达");
                category = QStringLiteral("echoUnavailable");
            } else if (output.contains("timed out", Qt::CaseInsensitive) || output.contains("100% packet loss")
                       || output.contains(QStringLiteral("请求超时"))) {
                reason = tr("请求超时");
                category = QStringLiteral("timeout");
            }
            finish("Failed", -1, reason, category);
        }
    });
}
NetworkProbeAdapter::~NetworkProbeAdapter()
{
    m_active = false;
    if (m_lookup >= 0) QHostInfo::abortHostLookup(m_lookup);
    if (m_process.state() != QProcess::NotRunning) { m_process.kill(); m_process.waitForFinished(100); }
}
void NetworkProbeAdapter::start(bool tcp, const QString &target, int port, int timeout, const QString &source, bool ipv6)
{
    if (m_active) return;
    m_active = true; m_tcp = tcp; m_port = port; m_timeout = timeout; m_source = source; m_ipv6 = ipv6;
    m_transportStarted = false;
    m_output.clear(); m_elapsed.start();
    const auto generation = ++m_generation;
    m_deadline.start(timeout);
    QHostAddress literal;
    if (literal.setAddress(target)) {
        QTimer::singleShot(0, this, [this, literal, generation] { if (m_active && generation == m_generation) resolved(literal); });
        return;
    }
    emit log(tr("解析域名：%1").arg(target));
    m_lookup = QHostInfo::lookupHost(target, this, [this, generation](const QHostInfo &info) {
        if (!m_active || generation != m_generation) return;
        m_lookup = -1;
        for (const auto &address : info.addresses()) {
            if (address.protocol() == (m_ipv6 ? QAbstractSocket::IPv6Protocol : QAbstractSocket::IPv4Protocol)) {
                resolved(address); return;
            }
        }
        finish("Failed", -1, tr("域名解析失败或无对应地址族：%1").arg(info.errorString()), "dns");
    });
}
void NetworkProbeAdapter::resolved(const QHostAddress &address)
{
    if (address.protocol() != (m_ipv6 ? QAbstractSocket::IPv6Protocol : QAbstractSocket::IPv4Protocol)) {
        finish("Failed", -1, tr("目标与所选 IPv4 / IPv6 地址族不匹配"), "input"); return;
    }
    emit resolvedAddress(address);
    emit log(tr("解析地址：%1；源地址：%2").arg(address.toString(), m_source.isEmpty() ? tr("自动路由") : m_source));
    m_elapsed.restart();
    m_deadline.start(m_timeout);
    if (m_tcp) {
        if (!m_source.isEmpty() && !m_socket.bind(QHostAddress(m_source))) {
            finish("Failed", -1, tr("源地址绑定失败：%1").arg(m_socket.errorString()), "sourceBinding"); return;
        }
        m_transportStarted = true;
        m_socket.connectToHost(address, m_port);
    } else {
        const QString program = QStandardPaths::findExecutable("ping");
        if (program.isEmpty()) { finish("Failed", -1, tr("未找到系统 ping"), "localEnvironment"); return; }
        NetworkDiagnostic::PingOptions options;
        options.target = address.toString(); options.packetCount = 1; options.timeoutMs = m_timeout;
        options.source = m_source; options.ipv6 = m_ipv6;
#ifdef Q_OS_WIN
        const auto args = NetworkDiagnostic::pingArguments(options, true);
#else
        const auto args = NetworkDiagnostic::pingArguments(options, false);
        auto environment = QProcessEnvironment::systemEnvironment();
        environment.insert("LC_ALL", "C"); m_process.setProcessEnvironment(environment);
#endif
        // Permit process startup/teardown overhead; ping itself enforces its timeout.
        m_deadline.start(m_timeout + 1000);
        m_process.start(program, args);
    }
}
void NetworkProbeAdapter::finish(const QString &status, double latency, const QString &reason,
                                 const QString &failureCategory)
{
    if (!m_active) return;
    m_active = false; m_deadline.stop();
    if (m_lookup >= 0) { QHostInfo::abortHostLookup(m_lookup); m_lookup = -1; }
    m_socket.abort();
    if (m_process.state() != QProcess::NotRunning) {
        // Deliver completion only after the old child exits; a new probe must
        // never reuse this QProcess while its previous child is still alive.
        auto connection = std::make_shared<QMetaObject::Connection>();
        *connection = connect(&m_process, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [this, connection, status, latency, reason, failureCategory] {
                disconnect(*connection); emit finished(status, latency, reason, failureCategory);
            });
        m_process.kill();
    } else emit finished(status, latency, reason, failureCategory);
}
void NetworkProbeAdapter::cancel() { finish("Cancelled", -1, tr("已取消")); }
