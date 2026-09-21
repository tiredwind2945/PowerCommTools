// IEC104 模块健壮性自动化流程回归。
//
// 该目标按固定顺序覆盖产品层可观察的业务契约：
//   连接 → 断线 → 自动重连 → 重连 1000 次 → 对端异常关闭 → 半连接 → 确认超时
//   → 高并发收发 → 服务停止 → 服务再次启动 → 内存长期运行 → PointValue 输出契约。
//
// 断言只针对产品层/协议层对外可观察的结果（连接状态、重连待命、命令终态、
// 数据模型中的值与品质、统计与会话计数），不复制协议解析实现；对端异常场景使用
// 仅识别 6 字节 U 帧的最小 TCP 对端桩制造，不对报文做业务解释。
// 迭代次数与长稳时长可用环境变量调整，默认值即本流程的验收值。

#include "iec104clientcontroller.h"
#include "iec104datamodel.h"
#include "iec104servercontroller.h"

#include <powercomm/iec104/iec104client.h>
#include <powercomm/iec104/iec104server.h>

#include <QAbstractItemModel>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QSettings>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QVector>

#include <functional>

using PowerComm::Iec104::Iec104Client;
using PowerComm::Iec104::Iec104Server;

#ifdef Q_OS_WIN
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#  include <psapi.h>
#else
#  include <unistd.h>
#endif

namespace {

// ================= 通用助手 =================

QString freePort()
{
    QTcpServer probe;
    if (!probe.listen(QHostAddress::LocalHost)) return {};
    return QString::number(probe.serverPort());
}

/// 等待条件成立；事件循环持续转动，超时返回最后一次判定结果。
bool waitFor(const std::function<bool()> &predicate, int timeoutMs)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs) {
        if (predicate()) return true;
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    }
    return predicate();
}

QString writePointTable(const QTemporaryDir &dir, const QByteArray &csv,
                        const QString &name = QStringLiteral("points.csv"))
{
    const QString path = dir.filePath(name);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return {};
    if (file.write(csv) != csv.size()) return {};
    file.close();
    return path;
}

/// 两类控制器的点表导入契约一致（异步、按 importing() 收敛），用同一助手驱动。
template <typename Controller>
bool importPoints(Controller &controller, const QString &path)
{
    if (path.isEmpty()) return false;
    if (!controller.importPointTable(QUrl::fromLocalFile(path))) return false;
    QElapsedTimer timer;
    timer.start();
    while (controller.importing() && timer.elapsed() < 5000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    return !controller.importing();
}

QModelIndex rowFor(QAbstractItemModel *model, int ioa, const QString &kind)
{
    for (int row = 0; row < model->rowCount(); ++row) {
        const QModelIndex index = model->index(row, 0);
        if (index.data(Iec104DataModel::IoaRole).toInt() == ioa
            && index.data(Iec104DataModel::PointKindRole).toString() == kind)
            return index;
    }
    return {};
}

/// 进程工作集/常驻内存，用于长稳采样（Windows 用 PSAPI，其他平台读 /proc）。
quint64 processWorkingSetBytes()
{
#ifdef Q_OS_WIN
    PROCESS_MEMORY_COUNTERS counters;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters)))
        return quint64(counters.WorkingSetSize);
    return 0;
#else
    QFile file(QStringLiteral("/proc/self/statm"));
    if (!file.open(QIODevice::ReadOnly)) return 0;
    const QList<QByteArray> fields = file.readAll().simplified().split(' ');
    if (fields.size() < 2) return 0;
    return quint64(fields.at(1).toULongLong()) * quint64(sysconf(_SC_PAGESIZE));
#endif
}

/// 最小 IEC104 对端桩：仅用于制造异常链路，不实现任何协议业务。
/// 只识别 6 字节 U 帧 STARTDT_ACT（0x68 0x04 0x07）并按需回 STARTDT_CON。
class RawIec104Peer : public QObject
{
    Q_OBJECT
public:
    enum Behavior {
        Silent,              ///< 接受 TCP 后不回任何帧：制造半连接
        HandshakeIdle,       ///< 完成 STARTDT 握手后不再应答：制造确认超时
        HandshakeAbort,      ///< 完成 STARTDT 握手后暴力中断 TCP：制造对端异常关闭
    };

    explicit RawIec104Peer(Behavior behavior, QObject *parent = nullptr)
        : QObject(parent)
        , m_behavior(behavior)
    {
        connect(&m_server, &QTcpServer::newConnection,
                this, &RawIec104Peer::onNewConnection);
    }

    bool listen() { return m_server.listen(QHostAddress::LocalHost, 0); }
    int port() const { return m_server.serverPort(); }
    int connectionCount() const { return m_connectionCount; }
    bool handshakeCompleted() const { return m_handshakeCompleted; }
    void setAbortDelayMs(int ms) { m_abortDelayMs = ms; }

    void close()
    {
        // abort() 会同步触发 disconnected，回调里已把 m_socket 置空并安排销毁，
        // 因此必须先取出本地指针，避免重复解引用已置空的成员。
        QTcpSocket *socket = m_socket;
        m_socket = nullptr;
        if (socket) {
            socket->abort();
            socket->deleteLater();
        }
        m_server.close();
    }

private:
    void onNewConnection()
    {
        QTcpSocket *socket = m_server.nextPendingConnection();
        if (!socket) return;
        ++m_connectionCount;
        m_socket = socket;
        m_handshakeCompleted = false;
        m_buffer.clear();

        if (m_behavior == Silent) {
            // 半连接档位：只接受连接，连 STARTDT 也不解析、不回帧。
            connect(socket, &QTcpSocket::readyRead, this, [socket] { socket->readAll(); });
        } else {
            connect(socket, &QTcpSocket::readyRead,
                    this, [this, socket] { onReadyRead(socket); });
        }
        connect(socket, &QTcpSocket::disconnected, this, [this, socket] {
            if (m_socket == socket) m_socket = nullptr;
            socket->deleteLater();
        });
    }

    void onReadyRead(QTcpSocket *socket)
    {
        m_buffer += socket->readAll();
        while (m_buffer.size() >= 6) {
            if (static_cast<quint8>(m_buffer.at(0)) != 0x68) {
                m_buffer.remove(0, 1);
                continue;
            }
            const int length = static_cast<quint8>(m_buffer.at(1));
            if (length < 4 || m_buffer.size() < 2 + length) break;
            const quint8 control = static_cast<quint8>(m_buffer.at(2));
            m_buffer.remove(0, 2 + length);
            if (control != 0x07) continue;   // 只回应 STARTDT_ACT
            socket->write(QByteArray::fromHex("68040b000000"));
            socket->flush();
            m_handshakeCompleted = true;
            if (m_behavior == HandshakeAbort) {
                QTimer::singleShot(m_abortDelayMs, socket, [socket] { socket->abort(); });
            }
        }
    }

    Behavior m_behavior;
    QTcpServer m_server;
    QTcpSocket *m_socket = nullptr;
    QByteArray m_buffer;
    int m_connectionCount = 0;
    int m_abortDelayMs = 400;
    bool m_handshakeCompleted = false;
};

} // namespace

class Iec104RobustnessTest : public QObject
{
    Q_OBJECT
private slots:
    void init() { QSettings().clear(); }

    void connectsDisconnectsAndReconnects();
    void performsThousandReconnects();
    void recoversFromPeerAbort();
    void halfOpenConnectionTimesOut();
    void commandConfirmationTimeout();
    void handlesConcurrentSessionsAndTraffic();
    void restartsServiceAndResumesTraffic();
    void keepsMemoryStableDuringLongRun();
    void honoursPointValueOutputContract();
};

// 连接 → 断线 → 自动重连：主动断开不得重连，异常断线必须自动恢复。
void Iec104RobustnessTest::connectsDisconnectsAndReconnects()
{
    const QString port = freePort();
    QVERIFY(!port.isEmpty());

    Iec104Server server;
    server.setPointValue(1001, PointType::YX, true, 0.0f);
    server.start(QStringLiteral("127.0.0.1"), port.toInt(), 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Iec104ClientController controller;
    QVERIFY(importPoints(controller, writePointTable(
        dir, QByteArrayLiteral("ioa,name,type\n1001,breaker,YX\n"))));

    QVERIFY(controller.applyAdvancedSettings(1, QString()).isEmpty());
    QVERIFY2(controller.connectToServer(QStringLiteral("127.0.0.1"), port.toInt()),
             qPrintable(controller.errorText()));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(controller.receiveCount() > 0, 5000);
    QCOMPARE(controller.stateText(), QStringLiteral("已连接"));

    // 主动断线：不进入自动重连，状态回到未连接。
    controller.disconnectFromServer();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connected(), 3000);
    QVERIFY(!controller.connecting());
    QVERIFY(!controller.retryPending());
    QCOMPARE(controller.stateText(), QStringLiteral("未连接"));

    // 服务端停止属于异常断线：客户端必须进入等待自动重连，而不是停在未连接。
    QVERIFY(controller.applyAdvancedSettings(1, QString()).isEmpty());
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port.toInt()));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 3000);
    QTRY_VERIFY_WITH_TIMEOUT(controller.retryPending(), 10000);
    QVERIFY(!controller.connected());
    QCOMPARE(controller.stateText(), QStringLiteral("等待自动重连"));

    // 服务端恢复后自动重连成功（Core 重连间隔 5s）。
    server.start(QStringLiteral("127.0.0.1"), port.toInt(), 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 30000);
    QVERIFY(!controller.retryPending());

    controller.disconnectFromServer();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connected(), 3000);
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 3000);
}

// 重连 1000 次：逐次建立与释放链路，且服务端会话必须逐次回收。
void Iec104RobustnessTest::performsThousandReconnects()
{
    int iterations = 1000;
    bool parsed = false;
    const int overrideValue = qEnvironmentVariableIntValue("IEC104_ROBUSTNESS_RECONNECTS",
                                                            &parsed);
    if (parsed && overrideValue > 0) iterations = overrideValue;

    const QString port = freePort();
    QVERIFY(!port.isEmpty());
    Iec104Server server;
    server.setServerOptions(10, true);   // Core 限定客户端数 1–10
    server.setPointValue(1001, PointType::YX, true, 0.0f);
    server.start(QStringLiteral("127.0.0.1"), port.toInt(), 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);

    Iec104Client client;
    client.setAutoReconnect(false);   // 本用例逐次显式重连，排除库侧重连计时器干扰

    QElapsedTimer clock;
    clock.start();
    for (int i = 0; i < iterations; ++i) {
        client.connectTo(QStringLiteral("127.0.0.1"), port.toInt());
        QVERIFY2(waitFor([&client] { return client.isConnected(); }, 5000),
                 qPrintable(QStringLiteral("第 %1 次连接未建立").arg(i + 1)));
        client.disconnect();
        QVERIFY2(waitFor([&client] { return !client.isConnected(); }, 5000),
                 qPrintable(QStringLiteral("第 %1 次断开未完成").arg(i + 1)));
        // 等待服务端会话回收：既保证下一轮不与残留会话重叠，也验证重连不泄漏会话。
        QVERIFY2(waitFor([&server] { return server.clientCount() == 0; }, 5000),
                 qPrintable(QStringLiteral("第 %1 次重连后服务端会话未回收（当前 %2 个）")
                                .arg(i + 1).arg(server.clientCount())));
    }

    const qint64 elapsed = clock.elapsed();
    // 统计行保持 ASCII：QTest 文本日志对非 ASCII 的编码依赖终端，报告需在任何环境可读。
    qInfo("iec104 reconnect stress: cycles=%d elapsed=%lldms serverRx=%u serverTx=%u",
          iterations, elapsed, server.rxCount(), server.txCount());
    // 每次连接至少有一个 STARTDT_ACT 到达服务端，据此确认 1000 次都真的走了握手。
    // Core 客户端的收发计数是会话级、断开即清零，不能用来做跨会话累计。
    QVERIFY(server.rxCount() >= quint32(iterations));
    QCOMPARE(server.clientCount(), 0);

    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 5000);
}

// 对端异常关闭：握手成功后 TCP 被暴力中断，客户端必须识别为异常断线并可恢复。
void Iec104RobustnessTest::recoversFromPeerAbort()
{
    RawIec104Peer peer(RawIec104Peer::HandshakeAbort);
    QVERIFY(peer.listen());
    peer.setAbortDelayMs(400);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Iec104ClientController controller;
    QVERIFY(importPoints(controller, writePointTable(
        dir, QByteArrayLiteral("ioa,name,type\n1001,breaker,YX\n"))));
    QVERIFY(controller.applyAdvancedSettings(1, QString()).isEmpty());
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), int(peer.port())));

    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);
    QVERIFY(peer.handshakeCompleted());

    // 对端异常关闭必须被识别为断线，并留下可见的通信日志记录。
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connected(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(controller.retryPending(), 10000);
    const auto closeRecorded = [&controller] {
        for (const auto &record : controller.logController()->eventModelObject()
                                      ->visibleRecords()) {
            if (record.summary.contains(QStringLiteral("断开")))
                return true;
        }
        return false;
    };
    QTRY_VERIFY_WITH_TIMEOUT(closeRecorded(), 5000);

    // 异常关闭后仍可立即连回正常服务端：状态机与命令通道未残留。
    controller.disconnectFromServer();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connected(), 3000);

    const QString port = freePort();
    QVERIFY(!port.isEmpty());
    Iec104Server server;
    server.setPointValue(1001, PointType::YX, true, 0.0f);
    server.start(QStringLiteral("127.0.0.1"), port.toInt(), 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);

    QVERIFY(controller.applyAdvancedSettings(1, QString()).isEmpty());
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port.toInt()));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(controller.receiveCount() > 0, 5000);

    controller.disconnectFromServer();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connected(), 3000);
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 3000);
    peer.close();
}

// 半连接：TCP 已建立但对端不回 STARTDT，客户端不得误判为已连接，超时后必须收敛。
void Iec104RobustnessTest::halfOpenConnectionTimesOut()
{
    RawIec104Peer peer(RawIec104Peer::Silent);
    QVERIFY(peer.listen());

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Iec104ClientController controller;
    QVERIFY(importPoints(controller, writePointTable(
        dir, QByteArrayLiteral("ioa,name,type\n1001,breaker,YX\n"))));
    QVERIFY(controller.applyAdvancedSettings(1, QString()).isEmpty());
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), int(peer.port())));

    QTRY_VERIFY_WITH_TIMEOUT(controller.connecting(), 5000);
    QVERIFY(!controller.connected());
    // 观察窗内不得越过握手直接判定连接成功。
    QTest::qWait(2000);
    QVERIFY(!controller.connected());
    QVERIFY(peer.connectionCount() > 0);

    // 库侧 T1（默认 15s）超时后关闭链路，客户端转入等待自动重连。
    QTRY_VERIFY_WITH_TIMEOUT(controller.retryPending(), 40000);
    QVERIFY(!controller.connected());

    controller.disconnectFromServer();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connecting(), 3000);
    QVERIFY(!controller.retryPending());
    peer.close();
}

// 确认超时：链路正常但对端不回激活确认，命令必须在超时后收敛并释放命令通道。
void Iec104RobustnessTest::commandConfirmationTimeout()
{
    RawIec104Peer peer(RawIec104Peer::HandshakeIdle);
    QVERIFY(peer.listen());

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Iec104ClientController controller;
    QVERIFY(importPoints(controller, writePointTable(
        dir, QByteArrayLiteral("ioa,name,type\n6001,breaker command,YK\n"))));
    QVERIFY(controller.applyAdvancedSettings(1, QString()).isEmpty());
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), int(peer.port())));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);
    QVERIFY(peer.handshakeCompleted());

    QVERIFY(controller.prepareCommand(6001, 3));
    QVERIFY(controller.sendRemoteSelect(true));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandBusy(), 1000);
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandFailed(), 15000);
    QCOMPARE(controller.commandStateText(), QStringLiteral("命令未完成"));
    QVERIFY2(controller.commandResultText().contains(QStringLiteral("命令确认超时")),
             qPrintable(controller.commandResultText()));

    // 超时后命令通道恢复可用。
    QVERIFY(controller.resetCommand());
    QVERIFY(controller.prepareCommand(6001, 3));
    QVERIFY(!controller.commandBusy());

    controller.disconnectFromServer();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connected(), 3000);
    peer.close();
}

// 高并发收发：4 个会话并存，服务端持续自发上送，客户端同时总召、链路测试与上送。
void Iec104RobustnessTest::handlesConcurrentSessionsAndTraffic()
{
    constexpr int PointCount = 200;
    const QString port = freePort();
    QVERIFY(!port.isEmpty());

    QByteArray csv = QByteArrayLiteral("ioa,name,type\n");
    for (int i = 1; i <= PointCount; ++i) {
        csv += QByteArray::number(1000 + i) + QByteArrayLiteral(",point")
            + QByteArray::number(i) + QByteArrayLiteral(",YX\n");
    }
    csv += QByteArrayLiteral("5001,measure,YC\n");

    Iec104Server server;
    server.setServerOptions(10, true);
    for (int i = 1; i <= PointCount; ++i)
        server.setPointValue(1000 + i, PointType::YX, (i % 2) == 0, 0.0f);
    server.setPointValue(5001, PointType::YC, false, 1.5f);
    server.start(QStringLiteral("127.0.0.1"), port.toInt(), 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Iec104ClientController controller;
    QVERIFY(importPoints(controller, writePointTable(dir, csv)));
    QVERIFY(controller.applyAdvancedSettings(1, QString()).isEmpty());
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port.toInt()));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);

    QObject extraHolder;
    QVector<Iec104Client *> others;
    for (int i = 0; i < 3; ++i) {
        auto *client = new Iec104Client(&extraHolder);
        client->setAutoReconnect(false);
        others.append(client);
        client->connectTo(QStringLiteral("127.0.0.1"), port.toInt());
    }
    for (auto *client : others)
        QTRY_VERIFY_WITH_TIMEOUT(client->isConnected(), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(server.clientCount(), 4, 5000);

    const int rounds = 10;
    for (int round = 0; round < rounds; ++round) {
        for (int i = 1; i <= PointCount; ++i) {
            server.setPointValue(1000 + i, PointType::YX, ((i + round) % 2) == 0,
                                 0.0f, 0, true);
        }
        for (auto *client : others)
            client->sendGeneralInterrogation();
        controller.requestGeneralInterrogation();
        controller.sendTestFrame();
        for (int index = 0; index < others.size(); ++index)
            others.at(index)->sendYX(quint32(9000 + index), (round % 2) == 0);
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    }

    // 并发风暴后：主客户端仍在传输、数据量有界、4 个会话都还在线。
    QTRY_VERIFY_WITH_TIMEOUT(controller.receiveCount() > 100, 20000);
    QVERIFY(controller.sendCount() > 0);
    QVERIFY(controller.totalDataCount() <= 10000);
    QVERIFY(controller.connected());
    QTRY_COMPARE_WITH_TIMEOUT(server.clientCount(), 4, 5000);
    QVERIFY(server.rxCount() > 0);
    for (auto *client : others)
        QVERIFY(client->isConnected());

    for (auto *client : others)
        client->disconnect();
    for (auto *client : others)
        QTRY_VERIFY_WITH_TIMEOUT(!client->isConnected(), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(server.clientCount(), 1, 5000);
    controller.disconnectFromServer();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connected(), 3000);
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 5000);
}

// 服务停止 → 服务再次启动：监听端口回收、会话清零，重启后客户端自动恢复传输。
void Iec104RobustnessTest::restartsServiceAndResumesTraffic()
{
    const QString port = freePort();
    QVERIFY(!port.isEmpty());
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Iec104ServerController server;
    QVERIFY(importPoints(server, writePointTable(
        dir, QByteArrayLiteral("ioa,name,type\n1001,breaker,YX\n"))));
    // 监听 IP 属于仅当前会话生效的高级配置，先应用再启动监听。
    QVERIFY(server.applyAdvancedSettings(QStringLiteral("127.0.0.1"), 1).isEmpty());
    QVERIFY2(server.start(port, QStringLiteral("4")), qPrintable(server.errorText()));
    QTRY_VERIFY_WITH_TIMEOUT(server.running(), 5000);

    Iec104Client client;
    client.setReconnectIntervalMs(100);   // 缩短重连间隔，避免长等待
    client.connectTo(QStringLiteral("127.0.0.1"), port.toInt());
    QTRY_VERIFY_WITH_TIMEOUT(client.isConnected(), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(server.activeClientCount(), 1, 5000);

    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.busy(), 10000);
    QVERIFY(!server.running());
    QCOMPARE(server.clientCount(), 0);
    QTRY_VERIFY_WITH_TIMEOUT(!client.isConnected(), 5000);

    QVERIFY2(server.start(port, QStringLiteral("4")), qPrintable(server.errorText()));
    QTRY_VERIFY_WITH_TIMEOUT(server.running(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(client.isConnected(), 15000);
    QTRY_COMPARE_WITH_TIMEOUT(server.activeClientCount(), 1, 10000);
    QVERIFY(server.receiveCount() > 0);

    client.disconnect();
    QTRY_VERIFY_WITH_TIMEOUT(!client.isConnected(), 5000);
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.busy(), 10000);
}

// 内存长期运行：反复连接、收发与异常中断，工作集不得持续增长。
void Iec104RobustnessTest::keepsMemoryStableDuringLongRun()
{
    qint64 durationMs = 60000;
    bool parsed = false;
    const qint64 overrideValue =
        qEnvironmentVariable("IEC104_ROBUSTNESS_LONG_RUN_MS").toLongLong(&parsed);
    if (parsed && overrideValue > 0) durationMs = overrideValue;

    const QString port = freePort();
    QVERIFY(!port.isEmpty());
    Iec104Server server;
    server.setServerOptions(10, true);   // Core 限定客户端数 1–10
    server.setPointValue(1001, PointType::YX, true, 0.0f);
    server.start(QStringLiteral("127.0.0.1"), port.toInt(), 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);

    RawIec104Peer peer(RawIec104Peer::HandshakeAbort);
    QVERIFY(peer.listen());
    peer.setAbortDelayMs(100);

    Iec104Client client;
    client.setAutoReconnect(false);
    quint64 receivedFrames = 0;
    connect(&client, &Iec104Client::frameReceived, &client,
            [&receivedFrames](const QByteArray &) { ++receivedFrames; });

    QElapsedTimer clock;
    clock.start();
    QElapsedTimer sampleClock;
    sampleClock.start();
    QVector<quint64> samples;
    int rounds = 0;
    while (clock.elapsed() < durationMs) {
        if (rounds % 2 == 0) {
            const quint64 before = receivedFrames;
            client.connectTo(QStringLiteral("127.0.0.1"), port.toInt());
            QVERIFY2(waitFor([&client] { return client.isConnected(); }, 5000),
                     qPrintable(QStringLiteral("长稳第 %1 轮连接未建立").arg(rounds + 1)));
            client.sendGeneralInterrogation();
            QVERIFY2(waitFor([&receivedFrames, before] { return receivedFrames > before; },
                             2000),
                     qPrintable(QStringLiteral("长稳第 %1 轮未收到数据").arg(rounds + 1)));
        } else {
            client.connectTo(QStringLiteral("127.0.0.1"), peer.port());
            QVERIFY2(waitFor([&client] { return client.isConnected(); }, 5000),
                     qPrintable(QStringLiteral("长稳第 %1 轮握手失败").arg(rounds + 1)));
            QVERIFY2(waitFor([&client] { return !client.isConnected(); }, 5000),
                     qPrintable(QStringLiteral("长稳第 %1 轮未识别对端异常关闭")
                                    .arg(rounds + 1)));
        }
        client.disconnect();
        QVERIFY(waitFor([&client] { return !client.isConnected(); }, 5000));
        ++rounds;
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        if (sampleClock.elapsed() >= 1000) {
            sampleClock.restart();
            samples.append(processWorkingSetBytes());
        }
    }
    samples.append(processWorkingSetBytes());

    const qsizetype warmupIndex = samples.size() / 4;
    const quint64 baseline = samples.at(qMin(warmupIndex, samples.size() - 1));
    quint64 peak = 0;
    for (quint64 value : samples) peak = qMax(peak, value);
    const quint64 last = samples.last();
    qInfo("iec104 long run: rounds=%d elapsed=%lldms samples=%lld workingSet baseline=%.1fMB peak=%.1fMB end=%.1fMB",
          rounds, clock.elapsed(), qint64(samples.size()),
          double(baseline) / 1048576.0, double(peak) / 1048576.0,
          double(last) / 1048576.0);

    QVERIFY(rounds > 0);
    QVERIFY(baseline > 0);
    QVERIFY2(last <= baseline + (64ull << 20),
             qPrintable(QStringLiteral("工作集增长过大：基线 %1 字节，结束 %2 字节")
                            .arg(baseline).arg(last)));
    QVERIFY2(peak <= baseline + (96ull << 20),
             qPrintable(QStringLiteral("工作集峰值过高：基线 %1 字节，峰值 %2 字节")
                            .arg(baseline).arg(peak)));

    client.disconnect();
    peer.close();
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 5000);
}

// PointValue 输出契约：YX 输出合/分、YC 输出短浮点、品质原样保留，
// 总召始终使用当前值，命令联动的反馈点同样按该契约输出。
void Iec104RobustnessTest::honoursPointValueOutputContract()
{
    const QString port = freePort();
    QVERIFY(!port.isEmpty());

    Iec104Server server;
    server.setPointValue(1001, PointType::YX, true, 0.0f, 0x00);
    server.setPointValue(1002, PointType::YX, false, 0.0f, 0x80);   // IV
    server.setPointValue(2001, PointType::YC, false, 12.5f, 0x00);
    server.setPointValue(2002, PointType::YC, false, -3.25f, 0x40); // NT
    server.setCommandMapping(6001, PointType::YK, 1001);
    server.start(QStringLiteral("127.0.0.1"), port.toInt(), 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Iec104ClientController controller;
    QVERIFY(importPoints(controller, writePointTable(dir, QByteArrayLiteral(
        "ioa,name,type,unit\n"
        "1001,breaker,YX,\n"
        "1002,breaker2,YX,\n"
        "2001,voltage,YC,kV\n"
        "2002,current,YC,A\n"
        "6001,breaker command,YK,\n"))));
    QVERIFY(controller.applyAdvancedSettings(1, QString()).isEmpty());
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port.toInt()));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);

    QAbstractItemModel *model = controller.realTimeDataModel();
    // 点表定义先于数据建立行，未回读的行显示"—"；必须等到真实值到达再比对契约。
    const auto valueIs = [model](int ioa, const QString &kind, const QString &expected) {
        return rowFor(model, ioa, kind).data(Iec104DataModel::ValueRole).toString() == expected;
    };
    QTRY_VERIFY_WITH_TIMEOUT(valueIs(1001, QStringLiteral("yx"), QStringLiteral("合")), 10000);
    QTRY_VERIFY_WITH_TIMEOUT(valueIs(1002, QStringLiteral("yx"), QStringLiteral("分")), 10000);
    QTRY_VERIFY_WITH_TIMEOUT(valueIs(2001, QStringLiteral("yc"), QStringLiteral("12.5")), 10000);
    QTRY_VERIFY_WITH_TIMEOUT(valueIs(2002, QStringLiteral("yc"), QStringLiteral("-3.25")), 10000);

    const QModelIndex yxOn = rowFor(model, 1001, QStringLiteral("yx"));
    const QModelIndex yxInvalid = rowFor(model, 1002, QStringLiteral("yx"));
    const QModelIndex yc = rowFor(model, 2001, QStringLiteral("yc"));
    const QModelIndex ycStale = rowFor(model, 2002, QStringLiteral("yc"));

    QCOMPARE(yxOn.data(Iec104DataModel::TypeRole).toString(), QStringLiteral("遥信"));
    QCOMPARE(yxOn.data(Iec104DataModel::ValueRole).toString(), QStringLiteral("合"));
    QVERIFY(yxOn.data(Iec104DataModel::ValueOnRole).toBool());
    QCOMPARE(yxOn.data(Iec104DataModel::QualityRawRole).toInt(), 0);
    QCOMPARE(yxOn.data(Iec104DataModel::QualityRole).toString(), QStringLiteral("有效"));
    QVERIFY(yxOn.data(Iec104DataModel::QualityGoodRole).toBool());

    // 品质按原值输出：0x80 必须显示为无效且不计为良好。
    QCOMPARE(yxInvalid.data(Iec104DataModel::ValueRole).toString(), QStringLiteral("分"));
    QCOMPARE(yxInvalid.data(Iec104DataModel::QualityRawRole).toInt(), 0x80);
    QVERIFY(yxInvalid.data(Iec104DataModel::QualityRole).toString()
                .contains(QStringLiteral("无效")));
    QVERIFY(!yxInvalid.data(Iec104DataModel::QualityGoodRole).toBool());

    QCOMPARE(yc.data(Iec104DataModel::TypeRole).toString(), QStringLiteral("遥测"));
    QCOMPARE(yc.data(Iec104DataModel::ValueRole).toString(), QStringLiteral("12.5"));
    QCOMPARE(yc.data(Iec104DataModel::QualityRawRole).toInt(), 0);
    QVERIFY(yc.data(Iec104DataModel::QualityGoodRole).toBool());
    QCOMPARE(ycStale.data(Iec104DataModel::ValueRole).toString(), QStringLiteral("-3.25"));
    QCOMPARE(ycStale.data(Iec104DataModel::QualityRawRole).toInt(), 0x40);
    QVERIFY(!ycStale.data(Iec104DataModel::QualityGoodRole).toBool());

    // 总召输出使用当前值：更新点值后再次总召必须反映新值。
    server.setPointValue(2001, PointType::YC, false, 99.5f);
    bool accepted = false;
    for (int attempt = 0; attempt < 50 && !accepted; ++attempt) {
        accepted = controller.requestGeneralInterrogation();
        if (!accepted) QTest::qWait(100);
    }
    QVERIFY(accepted);
    QTRY_COMPARE_WITH_TIMEOUT(rowFor(model, 2001, QStringLiteral("yc"))
                                  .data(Iec104DataModel::ValueRole).toString(),
                              QStringLiteral("99.5"), 10000);

    // 命令联动反馈点沿用同一输出契约（遥控控分 → 反馈遥信为分、品质清零）。
    QVERIFY(controller.prepareCommand(6001, 3));
    QVERIFY(controller.sendRemoteSelect(false));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSelected(), 5000);
    QVERIFY(controller.sendRemoteExecute(false));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSucceeded(), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(rowFor(model, 1001, QStringLiteral("yx"))
                                  .data(Iec104DataModel::ValueRole).toString(),
                              QStringLiteral("分"), 10000);
    QCOMPARE(rowFor(model, 1001, QStringLiteral("yx"))
                 .data(Iec104DataModel::QualityRawRole).toInt(), 0);

    controller.disconnectFromServer();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connected(), 3000);
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 5000);
}

int main(int argc, char **argv)
{
    // 压力用例会收发热点表，逐帧日志会让报告无法阅读；统计与断言才是本目标的证据。
    QLoggingCategory::setFilterRules(QStringLiteral("powercomm.comm.packet.*=false"));
    QStandardPaths::setTestModeEnabled(true);
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTests"));
    QCoreApplication::setApplicationName(QStringLiteral("Iec104Robustness"));
#ifdef Q_OS_WIN
    QFontDatabase::addApplicationFont(QStringLiteral("C:/Windows/Fonts/msyh.ttc"));
    QFontDatabase::addApplicationFont(QStringLiteral("C:/Windows/Fonts/SegoeIcons.ttf"));
    app.setFont(QFont(QStringLiteral("Microsoft YaHei")));
#endif
    Iec104RobustnessTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstiec104robustness.moc"
