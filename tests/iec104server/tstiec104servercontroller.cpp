#include "iec104servercontroller.h"
#include "iec104corecontract.h"
#include <powercomm/iec104/iec104client.h>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QEvent>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QFontDatabase>
#include <QFile>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QElapsedTimer>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QTcpServer>
#include <QTcpSocket>
#include <QtTest>

using PowerComm::Iec104::Iec104Client;

namespace {
QByteArray protocolHex(const char *value)
{
    return QByteArray::fromHex(value);
}

// 规约服务没有对应的高层 Client API。测试对端只处理 APCI 握手、序号和确认，
// ASDU 请求与期望值保持为独立字节串，避免客户端与服务端共用编码器造成同错假阳性。
class Iec104ConformancePeer : public QObject
{
public:
    QTcpSocket socket;
    QList<QByteArray> received;
    bool active = false;

    Iec104ConformancePeer()
    {
        connect(&socket, &QTcpSocket::connected, this, [this] {
            socket.write(protocolHex("680407000000"));
        });
        connect(&socket, &QTcpSocket::readyRead, this, [this] {
            m_buffer += socket.readAll();
            while (m_buffer.size() >= 2
                   && m_buffer.size() >= quint8(m_buffer[1]) + 2) {
                const QByteArray frame = m_buffer.left(quint8(m_buffer[1]) + 2);
                m_buffer.remove(0, frame.size());
                if (frame.size() < 6) continue;
                if (frame[2] == char(0x0b)) active = true;
                if (frame[2] == char(0x43))
                    socket.write(protocolHex("680483000000"));
                if (!(quint8(frame[2]) & 1)) {
                    m_rx = quint16(((quint8(frame[2])
                        | quint16(quint8(frame[3])) << 8) >> 1) + 1);
                    received.append(frame.mid(6));
                    sendAck();
                }
            }
        });
    }

    void clear() { received.clear(); }

    void send(const QByteArray &asdu)
    {
        QByteArray frame = protocolHex("680000000000");
        frame[1] = char(asdu.size() + 4);
        frame[2] = char(m_tx << 1);
        frame[3] = char(m_tx >> 7);
        ++m_tx;
        frame[4] = char(m_rx << 1);
        frame[5] = char(m_rx >> 7);
        socket.write(frame + asdu);
    }

    int count(int type, int cause = -1) const
    {
        int result = 0;
        for (const QByteArray &asdu : received) {
            if (asdu.size() < 3 || quint8(asdu[0]) != type) continue;
            if (cause >= 0 && (quint8(asdu[2]) & 0x3f) != cause) continue;
            ++result;
        }
        return result;
    }

    QByteArray first(int type, int cause = -1) const
    {
        for (const QByteArray &asdu : received) {
            if (asdu.size() < 3 || quint8(asdu[0]) != type) continue;
            if (cause >= 0 && (quint8(asdu[2]) & 0x3f) != cause) continue;
            return asdu;
        }
        return {};
    }

private:
    void sendAck()
    {
        QByteArray frame = protocolHex("680401000000");
        frame[4] = char(m_rx << 1);
        frame[5] = char(m_rx >> 7);
        socket.write(frame);
    }

    QByteArray m_buffer;
    quint16 m_tx = 0;
    quint16 m_rx = 0;
};
}

class Iec104ServerControllerTest : public QObject
{
    Q_OBJECT
private slots:
    void init() { QSettings().clear(); }
    void validatesConfigurationAndPoints();
    void pointFiltersSelectionAndLimit();
    void tabAvailabilityFollowsPointTable();
    void mapsStructuredCommandStage();
    void setpointFeedbackKeepsControlType();
    void configuredFeedbackMapsCommandsAndRestores();
    void feedbackMappingRejectsInvalidTargetsAndChangedTable();
    void feedbackTargetTypeChangeDisablesMapping();
    void feedbackMappingWriteFailureKeepsPrevious();
    void commandTerminalStatesAndFrameCorrelation();
    void unrelatedFramesDoNotAcquireCommandIdentity();
    void logsStructuredConnectionDiagnostics();
    void sessionLifecycleLogsKeepPeerIdentity();
    void submissionLogsKeepRequestedPeerAfterClosure();
    void assignsPointValuesAndSendsTestFlag();
    void timestampsSpontaneousStatusWhenSoeEnabled();
    void preparesAndSubmitsManualTestPoint();
    void conformanceDataValidationAndCache();
    void conformanceControlAndSetpointCatalog();
    void conformanceSystemAndParameterCatalog();
    void conformanceFileCatalog();
    void conformanceLinkFaults();
    void malformedFrameDoesNotRewriteDisplayedCommand();
    void masterSentPointUsesNameAndValueText();
    void feedbackTypeMismatchRevokesControlMapping();
    void statisticsCountPerListeningSession();
    void languageChangeRefreshesQualityText();
    void loopbackInterrogationAndSubmission();
    void oneByteCommonAddressInterrogation();
    void rejectsOversizedSubmission();
    void reportsConfigurationWriteFailure();
    void startPersistsListenOptions();
    void restoresLastSelectedServerFromLegacyList();
    void ignoresInvalidLegacyServerSelection();
    void failureCancelRestartAndRelease();
    void reimportsPointTable();
    void restoresLastPointTable();
    void loadsAndOperatesPage();
    void compactWorkspaceAndSimulationDialog();
    void loadsAndOperatesConformancePage();
    void triageViewMatchesServerState();
    void triageBusinessEvidenceTracksActiveSessions();
    void runtimeErrorIsNotReportedAsStartFailure();
};

static QString freePort()
{
    QTcpServer probe;
    if (!probe.listen(QHostAddress::LocalHost)) return {};
    return QString::number(probe.serverPort());
}

// 控制器的点位只能通过导入建立；测试 fixture 统一用该助手写入临时点表。
static QString writePointTable(const QTemporaryDir &dir, const QByteArray &csv)
{
    const QString path = dir.filePath(QStringLiteral("points.csv"));
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return {};
    if (file.write(csv) != csv.size()) return {};
    file.close();
    return path;
}

// 监听 IP 与公共地址属于仅当前会话生效的高级配置：用例统一先应用高级
// 配置再启动监听，保持与页面“高级配置弹窗 + 启动监听”同一路径。
static bool startServer(Iec104ServerController &controller, const QString &address,
                        const QString &port, const QString &ca, const QString &maximum)
{
    bool caOk = false;
    const int commonAddress = ca.toInt(&caOk);
    if (!caOk || !controller.applyAdvancedSettings(address, commonAddress).isEmpty())
        return false;
    return controller.start(port, maximum);
}

// 导入是异步任务：fixture 必须等到点表真正落入模型后再继续。
static bool importPoints(Iec104ServerController &controller, const QString &path)
{
    if (path.isEmpty()) return false;
    if (!controller.importPointTable(QUrl::fromLocalFile(path))) return false;
    QElapsedTimer timer;
    timer.start();
    while (controller.importing() && timer.elapsed() < 5000)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    return !controller.importing();
}

void Iec104ServerControllerTest::unrelatedFramesDoNotAcquireCommandIdentity()
{
    Iec104ServerController controller;
    auto *core = controller.findChild<PowerComm::Iec104::Iec104Server *>();
    QVERIFY(core);
    const QByteArray raw = QByteArray::fromHex("680401020304");
    PowerComm::Iec104::FrameObservation observation;
    observation.rawBytes = raw;
    observation.description = PowerComm::Iec104::describeFrame(raw);
    observation.sessionId = 1;
    observation.endpoint = QStringLiteral("peer-1");
    core->frameObservedDetailed(observation);
    observation.sessionId = 2;
    observation.endpoint = QStringLiteral("peer-2");
    core->frameObservedDetailed(observation);
    PowerComm::Iec104::ServerCommand command;
    command.sessionId = 1;
    command.endpoint = QStringLiteral("peer-1");
    command.ioa = 6001;
    command.typeId = 45;
    command.stage = PowerComm::Iec104::CommandStage::Select;
    command.frame = raw;
    core->commandReceivedDetailed(command);
    const QString correlation = controller.commandCorrelationId();
    QVERIFY(!correlation.isEmpty());
    // 在命令完成之前插入同会话发送帧，不能用“下一帧”推断它是确认。
    observation.sessionId = 1;
    observation.endpoint = QStringLiteral("peer-1");
    observation.sent = true;
    core->frameObservedDetailed(observation);
    QTRY_COMPARE(controller.logController()->frameTotalCount(), 3);
    const auto frames = controller.logController()->frameModelObject()->visibleRecords();
    QCOMPARE(frames.at(0).correlationId, correlation);
    QVERIFY(frames.at(1).correlationId.isEmpty());
    QVERIFY(frames.at(2).correlationId.isEmpty());
}

void Iec104ServerControllerTest::logsStructuredConnectionDiagnostics()
{
    Iec104ServerController controller;
    auto *core = controller.findChild<PowerComm::Iec104::Iec104Server *>();
    QVERIFY(core);
    auto *log = controller.logController();
    log->setBufferingLimits(1000, 1000, 1);
    const QString endpoint = QStringLiteral("127.0.0.1:12345");
    const QString reason = QStringLiteral("connection limit reached");
    core->connectionRejected(endpoint, reason);
    core->iFrameAckTimeout(41, endpoint, 15, true);
    core->iFrameAckTimeout(42, endpoint, 1, false);
    // 缺失会话号/端点时保留缺失值，不能补成一个伪造的 0 号会话。
    core->iFrameAckTimeout(0, {}, 0, true);
    QTRY_COMPARE(log->eventTotalCount(), 4);
    const auto records = log->eventModelObject()->visibleRecords();
    for (const auto &record : records) {
        QCOMPARE(record.protocol, QStringLiteral("IEC104"));
        QCOMPARE(record.channelId, QStringLiteral("server"));
        QCOMPARE(record.severity, QStringLiteral("warning"));
        QCOMPARE(record.categoryKey, QStringLiteral("connection"));
        QVERIFY(!record.sourceText.isEmpty());
        QVERIFY(!record.detail.isEmpty());
        QVERIFY(record.localEndpoint.contains(QStringLiteral("0.0.0.0:2404")));
    }
    QVERIFY(records.at(0).sessionId.isEmpty());
    QCOMPARE(records.at(0).remoteEndpoint, endpoint);
    QCOMPARE(records.at(0).detail, reason);
    QCOMPARE(records.at(0).metadata.value(QStringLiteral("errorSource")).toString(), reason);
    QVERIFY(records.at(0).summary.contains(reason));
    QCOMPARE(records.at(1).sessionId, QStringLiteral("41"));
    QCOMPARE(records.at(1).remoteEndpoint, endpoint);
    QCOMPARE(records.at(1).metadata.value(QStringLiteral("t1Seconds")).toInt(), 15);
    QCOMPARE(records.at(1).metadata.value(QStringLiteral("connectionRetained")).toBool(), true);
    QCOMPARE(records.at(2).sessionId, QStringLiteral("42"));
    QCOMPARE(records.at(2).metadata.value(QStringLiteral("t1Seconds")).toInt(), 1);
    QCOMPARE(records.at(2).metadata.value(QStringLiteral("connectionRetained")).toBool(), false);
    QVERIFY(records.at(3).sessionId.isEmpty());
    QVERIFY(records.at(3).remoteEndpoint.isEmpty());
    QCOMPARE(records.at(3).metadata.value(QStringLiteral("t1Seconds")).toInt(), 0);
    log->setSessionFilter(QStringLiteral("41"));
    log->setEventSeverityFilter(QStringLiteral("warning"));
    QCOMPARE(log->eventCount(), 1);
    QCOMPARE(log->eventModelObject()->visibleRecords().first().sessionId, QStringLiteral("41"));
    QVERIFY(!controller.running());
    QCOMPARE(controller.clientCount(), 0);
}

void Iec104ServerControllerTest::sessionLifecycleLogsKeepPeerIdentity()
{
    Iec104ServerController controller;
    auto *core = controller.findChild<PowerComm::Iec104::Iec104Server *>();
    QVERIFY(core);
    auto *log = controller.logController();
    log->setBufferingLimits(1000, 1000, 1);
    const QString firstPeer = QStringLiteral("127.0.0.1:30001");
    const QString secondPeer = QStringLiteral("127.0.0.1:30002");
    core->sessionOpened(7, firstPeer);
    core->sessionOpened(9, secondPeer);
    core->sessionActiveChanged(7, true);
    core->sessionActiveChanged(9, true);
    core->sessionActiveChanged(7, false);
    core->sessionClosed(7);
    QCOMPARE(controller.clientCount(), 1);
    QCOMPARE(controller.activeClientCount(), 1);
    // 缺失端点的结构化通知不得借用另一个仍活动会话的端点。
    core->sessionClosed(99);
    QTRY_COMPARE(log->eventTotalCount(), 7);
    log->setSessionFilter(QStringLiteral("7"));
    const auto records = log->eventModelObject()->visibleRecords();
    QCOMPARE(records.size(), 4);
    const QStringList expectedStates{QStringLiteral("connected"), QStringLiteral("active"),
                                     QStringLiteral("inactive"), QStringLiteral("closed")};
    for (int i = 0; i < records.size(); ++i) {
        QCOMPARE(records.at(i).sessionId, QStringLiteral("7"));
        QCOMPARE(records.at(i).remoteEndpoint, firstPeer);
        QCOMPARE(records.at(i).channelId, QStringLiteral("server"));
        QCOMPARE(records.at(i).categoryKey, QStringLiteral("connection"));
        QCOMPARE(records.at(i).severity, QStringLiteral("info"));
        QCOMPARE(records.at(i).metadata.value(QStringLiteral("sessionState")).toString(), expectedStates.at(i));
        QVERIFY(!records.at(i).metadata.value(QStringLiteral("connectionState")).toString().isEmpty());
    }
    log->setSessionFilter(QStringLiteral("9"));
    QCOMPARE(log->eventCount(), 2);
    for (const auto &record : log->eventModelObject()->visibleRecords())
        QCOMPARE(record.remoteEndpoint, secondPeer);
    log->setSessionFilter(QStringLiteral("99"));
    QCOMPARE(log->eventCount(), 1);
    QVERIFY(log->eventModelObject()->visibleRecords().first().remoteEndpoint.isEmpty());
    QCOMPARE(controller.clientCount(), 1);
}

void Iec104ServerControllerTest::submissionLogsKeepRequestedPeerAfterClosure()
{
    Iec104ServerController controller;
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(importPoints(controller, writePointTable(
        dir, QByteArrayLiteral("ioa,name,type\n1001,breaker,YX\n"))));
    const QString port = freePort();
    QVERIFY(!port.isEmpty());
    QVERIFY(startServer(controller, "127.0.0.1", port, "1", "2"));
    QTRY_VERIFY(controller.running());
    auto *core = controller.findChild<PowerComm::Iec104::Iec104Server *>();
    QVERIFY(core);
    auto *log = controller.logController();
    log->setBufferingLimits(1000, 1000, 1);
    const QString firstPeer = QStringLiteral("127.0.0.1:30001");
    const QString secondPeer = QStringLiteral("127.0.0.1:30002");
    core->sessionOpened(7, firstPeer);
    core->sessionOpened(9, secondPeer);
    core->sessionActiveChanged(7, true);
    core->sessionActiveChanged(9, true);
    controller.selectPoint(1001, true);

    // 不处理事件循环，按公开 Core 信号注入确定性结果；后台迟到结果不得重复消费。
    QVERIFY(controller.sendSelected(QStringLiteral("7")));
    core->pointSubmitted(1001, 9, {});
    QVERIFY(controller.sending());
    core->pointSubmitted(1001, 7, {});
    QVERIFY(!controller.sending());
    QVERIFY(controller.sendSelected(QStringLiteral("9")));
    core->sessionClosed(9);
    const PowerComm::Error failure{PowerComm::ErrorDomain::Iec104,
        PowerComm::ErrorCode::ConnectionClosed, QStringLiteral("peer disconnected before submission"),
        {{QStringLiteral("sessionId"), 999}, {QStringLiteral("ioa"), 0},
         {QStringLiteral("targetScope"), QStringLiteral("context-only")}}};
    core->pointSubmitted(1001, 9, failure);
    QVERIFY(!controller.sending());
    QVERIFY(controller.errorText().contains(failure.message));
    core->pointSubmitted(1001, 9, failure);
    QVERIFY(controller.sendSelected(QStringLiteral("0")));
    core->pointSubmitted(1001, 0, {});
    QVERIFY(!controller.sending());
    log->setEventCategoryFilter(QStringLiteral("submission"));
    QTRY_COMPARE(log->eventCount(), 3);
    const auto records = log->eventModelObject()->visibleRecords();
    QCOMPARE(records.at(0).sessionId, QStringLiteral("7"));
    QCOMPARE(records.at(0).remoteEndpoint, firstPeer);
    QCOMPARE(records.at(0).severity, QStringLiteral("info"));
    QCOMPARE(records.at(0).metadata.value(QStringLiteral("ioa")).toInt(), 1001);
    QCOMPARE(records.at(0).metadata.value(QStringLiteral("targetScope")).toString(), QStringLiteral("session"));
    QVERIFY(!records.at(0).metadata.contains(QStringLiteral("errorCode")));
    QVERIFY(!records.at(0).metadata.contains(QStringLiteral("errorContext")));
    QCOMPARE(records.at(1).sessionId, QStringLiteral("9"));
    QCOMPARE(records.at(1).remoteEndpoint, secondPeer);
    QCOMPARE(records.at(1).severity, QStringLiteral("error"));
    QCOMPARE(records.at(1).detail, failure.message);
    QCOMPARE(records.at(1).metadata.value(QStringLiteral("errorSource")).toString(), failure.message);
    QCOMPARE(records.at(1).metadata.value(QStringLiteral("errorDomain")).toInt(), int(failure.domain));
    QCOMPARE(records.at(1).metadata.value(QStringLiteral("errorCode")).toInt(), int(failure.code));
    QCOMPARE(records.at(1).metadata.value(QStringLiteral("errorContext")).toMap(), failure.context);
    QCOMPARE(records.at(1).metadata.value(QStringLiteral("ioa")).toInt(), 1001);
    QCOMPARE(records.at(1).metadata.value(QStringLiteral("targetScope")).toString(), QStringLiteral("session"));
    QVERIFY(records.at(2).sessionId.isEmpty());
    QVERIFY(records.at(2).remoteEndpoint.isEmpty());
    QCOMPARE(records.at(2).metadata.value(QStringLiteral("targetScope")).toString(), QStringLiteral("allActiveSessions"));
    log->setSessionFilter(QStringLiteral("9"));
    log->setEventSeverityFilter(QStringLiteral("error"));
    QCOMPARE(log->eventCount(), 1);
    controller.stop();
    QTRY_VERIFY(!controller.busy());
}

void Iec104ServerControllerTest::validatesConfigurationAndPoints()
{
    Iec104ServerController c;
    // 高级配置校验：监听 IP 仅 IPv4，公共地址 0–65535；失败返回可展示的错误。
    QVERIFY(!c.applyAdvancedSettings(QStringLiteral("bad"), 1).isEmpty());
    QVERIFY(!c.applyAdvancedSettings(QStringLiteral("::1"), 1).isEmpty());
    QVERIFY(!c.applyAdvancedSettings(QStringLiteral("127.0.0.1"), -1).isEmpty());
    QVERIFY(!c.applyAdvancedSettings(QStringLiteral("127.0.0.1"), 65536).isEmpty());
    QVERIFY(!c.applyAdvancedSettings(QStringLiteral("127.0.0.1"), 255, 1).isEmpty());
    QVERIFY(!c.applyAdvancedSettings(QStringLiteral("127.0.0.1"), 1, 0).isEmpty());
    QVERIFY(c.applyAdvancedSettings(QStringLiteral("127.0.0.1"), 1, 1).isEmpty());
    QCOMPARE(c.commonAddressSize(), 1);
    QVERIFY(c.applyAdvancedSettings(QStringLiteral("0.0.0.0"), 1).isEmpty());
    QVERIFY(!startServer(c, "127.0.0.1", "", "1", "5"));
    QVERIFY(!startServer(c, "127.0.0.1", "65536", "1", "5"));
    QVERIFY(!startServer(c, "127.0.0.1", "2404", "1", "11"));
    QVERIFY(!startServer(c, "127.0.0.1", "2404", "1", "5"));
    QVERIFY(c.errorText().contains(QStringLiteral("点表")));
    QTRY_VERIFY(c.logController()->eventCount() > 0);
    const auto diagnosticEvent = c.logController()->eventModelObject()->visibleRecords().last();
    QVERIFY(diagnosticEvent.localEndpoint.contains(QStringLiteral("配置监听")));
    QVERIFY(diagnosticEvent.sessionId.isEmpty());
    QVERIFY(diagnosticEvent.remoteEndpoint.isEmpty());
    QVERIFY(!diagnosticEvent.metadata.value(QStringLiteral("connectionState")).toString().isEmpty());
    QVERIFY(c.saveConfiguration("1", "1"));
    QVERIFY(c.saveConfiguration("65535", "10"));
    Iec104ServerController restored;
    QCOMPARE(restored.listenPort(), 65535);
    QCOMPARE(restored.maximumClients(), 10);
    // 监听 IP 与公共地址不持久化：新实例回到默认值。
    QCOMPARE(restored.listenAddress(), QStringLiteral("0.0.0.0"));
    QCOMPARE(restored.commonAddress(), 1);
    QCOMPARE(Iec104ServerPointModel::MaximumPoints,
             PowerComm::Iec104::Iec104Server::MaximumPointCount);

    // 无可用目标客户端时上送被拒绝；导入点表后仍拒绝（没有传输中会话）。
    QVERIFY(!c.sendSelected("0"));
    QTemporaryDir dir; QVERIFY(dir.isValid());
    QVERIFY(importPoints(c, writePointTable(
        dir, QByteArrayLiteral("ioa,name,type\n1001,breaker,YX\n"))));
    QCOMPARE(c.pointCount(), 1);
    QVERIFY(!c.sendSelected("0"));
}

void Iec104ServerControllerTest::pointFiltersSelectionAndLimit()
{
    Iec104ServerPointModel qualityModel;
    Iec104ServerPoint qualityPoint;
    qualityPoint.ioa = 1;
    qualityPoint.pointNo = 0;
    qualityPoint.quality = 0xc0;
    QVERIFY(qualityModel.upsert(qualityPoint));
    QCOMPARE(qualityModel.index(0).data(Iec104ServerPointModel::QualityTextRole).toString(),
             QStringLiteral("无效、非当前值"));
    QCOMPARE(qualityModel.index(0).data(Iec104ServerPointModel::PointNoRole).toInt(), 0);
    QCOMPARE(qualityModel.index(0).data(Iec104ServerPointModel::IoaTextRole).toString(),
             QStringLiteral("0x000001"));
    QVERIFY(!qualityModel.index(0).data(Iec104ServerPointModel::QualityGoodRole).toBool());

    Iec104ServerPointModel selectionModel;
    for (int ioa = 1; ioa <= 4; ++ioa) {
        Iec104ServerPoint selectionPoint;
        selectionPoint.ioa = ioa;
        QVERIFY(selectionModel.upsert(selectionPoint));
    }
    QSignalSpy selectionChanges(&selectionModel, &QAbstractItemModel::dataChanged);
    QCOMPARE(selectionModel.selectMany({1, 2, 3, 4}, true), 4);
    QCOMPARE(selectionModel.selectedCount(), 4);
    QCOMPARE(selectionChanges.count(), 1); // 连续行合并为一次模型通知。
    QCOMPARE(selectionModel.selectMany({1, 2, 3, 4}, true), 0);
    QCOMPARE(selectionChanges.count(), 1);
    QVERIFY(selectionModel.select(2, false));
    QCOMPARE(selectionModel.selectedCount(), 3);
    QVERIFY(!selectionModel.select(2, false));
    selectionModel.clear();
    QCOMPARE(selectionModel.selectedCount(), 0);

    Iec104ServerController c;
    QTemporaryDir dir; QVERIFY(dir.isValid());
    QVERIFY(importPoints(c, writePointTable(
        dir, QByteArrayLiteral("ioa,name,type,unit\n1001,breaker,YX,\n4001,voltage,YC,kV\n"))));
    QCOMPARE(c.pointCount(), 2);
    c.filterPoints(1); QCOMPARE(c.visiblePointCount(), 1);
    c.selectVisible(true); QCOMPARE(c.selectedCount(), 1);
    c.filterPoints(0);
    c.setPointColumnFilter(5, QStringLiteral("voltage"));
    QCOMPARE(c.visiblePointCount(), 1);
    c.selectVisible(true); QCOMPARE(c.selectedCount(), 2);
    c.setPointColumnFilter(5, QStringLiteral("no match"));
    QCOMPARE(c.visiblePointCount(), 0);
    c.setPointColumnFilter(5, "");
    c.filterPoints(2);
    c.setPointColumnFilter(6, QStringLiteral("kV")); QCOMPARE(c.visiblePointCount(), 1);
    c.filterPoints(0);
    c.setPointColumnFilter(6, "");
    c.setPointColumnFilter(3, "1001"); QCOMPARE(c.visiblePointCount(), 1);
    c.setPointColumnFilter(3, "0x0003E9"); QCOMPARE(c.visiblePointCount(), 1);
    c.setPointColumnFilter(4, QStringLiteral("遥测")); QCOMPARE(c.visiblePointCount(), 0);
    c.setPointColumnFilter(3, ""); QCOMPARE(c.visiblePointCount(), 1);
    c.setPointColumnFilter(4, "");
    c.setPointColumnFilter(6, QStringLiteral("kV")); QCOMPARE(c.visiblePointCount(), 1);
    c.setPointColumnFilter(6, "");
    // 导入点初值质量为有效；叠加类型筛选后只剩遥信点。
    c.filterPoints(1);
    c.setPointColumnFilter(7, QStringLiteral("有效")); QCOMPARE(c.visiblePointCount(), 1);
    c.setPointColumnFilter(7, "");
    c.filterPoints(0);
    c.selectVisible(false); QCOMPARE(c.selectedCount(), 0);
    Iec104ServerPointModel model;
    Iec104ServerPoint point;
    for (int i = 1; i <= Iec104ServerPointModel::MaximumPoints; ++i) {
        point.ioa = i; QVERIFY(model.upsert(point));
    }
    point.ioa++; QVERIFY(!model.upsert(point));
    point.ioa = 1; point.value = 42; QVERIFY(model.upsert(point));
    QCOMPARE(model.point(1)->value, 42.0);

    // “当前值”列文本同时用于显示、过滤与整行复制：遥信/遥控为合/分，
    // 其它类型保留数值，避免出现显示“合”却只能按 0/1 过滤。
    Iec104ServerPointModel valueModel;
    Iec104ServerPoint yxPoint;
    yxPoint.ioa = 1; yxPoint.type = 1; yxPoint.value = 1;
    QVERIFY(valueModel.upsert(yxPoint));
    Iec104ServerPoint ycPoint;
    ycPoint.ioa = 2; ycPoint.type = 2; ycPoint.value = 12.5;
    QVERIFY(valueModel.upsert(ycPoint));
    Iec104ServerPoint ykPoint;
    ykPoint.ioa = 3; ykPoint.type = 3; ykPoint.value = 0;
    QVERIFY(valueModel.upsert(ykPoint));
    QCOMPARE(valueModel.index(0).data(Iec104ServerPointModel::ValueRole).toString(),
             QStringLiteral("合"));
    QCOMPARE(valueModel.index(1).data(Iec104ServerPointModel::ValueRole).toString(),
             QStringLiteral("12.5"));
    QCOMPARE(valueModel.index(2).data(Iec104ServerPointModel::ValueRole).toString(),
             QStringLiteral("分"));

    QVERIFY(valueModel.select(2, true));
    QCOMPARE(valueModel.selectedCount(), 1);
    QVERIFY(valueModel.remove(2));
    QCOMPARE(valueModel.rowCount(), 2);
    QCOMPARE(valueModel.selectedCount(), 0);
    QVERIFY(!valueModel.point(2));
    QCOMPARE(valueModel.point(3)->ioa, 3);
    QVERIFY(!valueModel.remove(999));
}

void Iec104ServerControllerTest::languageChangeRefreshesQualityText()
{
    Iec104ServerController c;
    QTemporaryDir dir; QVERIFY(dir.isValid());
    // 导入点初值质量为有效；赋值时显式选 IV，足以覆盖“需要重新翻译的质量文本”路径。
    QVERIFY(importPoints(c, writePointTable(
        dir, QByteArrayLiteral("ioa,name,type\n1001,breaker,YX\n"))));
    auto *model = c.pointModel();
    QCOMPARE(model->rowCount(), 1);
    QVERIFY(c.assignStatusValue(1001, false, 0x80, false, false));
    QVERIFY(model->index(0, 0).data(Iec104ServerPointModel::QualityTextRole).toString()
                .contains(QStringLiteral("无效")));

    // QualityTextRole is produced by tr(); the table must be told to re-read it when
    // the application switches language.
    QSignalSpy changed(model, &QAbstractItemModel::dataChanged);
    QSignalSpy commandChanged(&c, &Iec104ServerController::commandStateChanged);
    QEvent languageChange(QEvent::LanguageChange);
    QCoreApplication::sendEvent(QCoreApplication::instance(), &languageChange);

    QCOMPARE(changed.count(), 1);
    const QList<int> roles = changed.first().at(2).value<QList<int>>();
    QVERIFY(roles.contains(Iec104ServerPointModel::TypeRole));
    QVERIFY(roles.contains(Iec104ServerPointModel::NameRole));
    QVERIFY(roles.contains(Iec104ServerPointModel::ValueRole));
    QVERIFY(roles.contains(Iec104ServerPointModel::QualityTextRole));
    QCOMPARE(commandChanged.count(), 1);
}

void Iec104ServerControllerTest::mapsStructuredCommandStage()
{
    Iec104ServerController c;
    QTemporaryDir pointDir;
    QVERIFY(pointDir.isValid());
    const QString pointPath = pointDir.filePath(QStringLiteral("serverpoints.csv"));
    QFile pointFile(pointPath);
    QVERIFY(pointFile.open(QIODevice::WriteOnly));
    const QByteArray pointCsv("ioa,name,type\n6001,breaker command,YK\n");
    QCOMPARE(pointFile.write(pointCsv), qint64(pointCsv.size()));
    pointFile.close();
    QVERIFY(c.importPointTable(QUrl::fromLocalFile(pointPath)));
    QTRY_VERIFY_WITH_TIMEOUT(!c.importing(), 5000);

    const QString port = freePort(); QVERIFY(!port.isEmpty());
    QVERIFY(startServer(c, "127.0.0.1", port, "1", "2"));
    QTRY_VERIFY(c.running());

    // 抽屉文案按 Core 的结构化协议阶段切换，不依赖 Core 描述字符串。
    QString states;
    connect(&c, &Iec104ServerController::commandStateChanged, &c,
            [&c, &states] { states += c.commandStateText() + QLatin1Char('\n'); });

    Iec104Client client;
    client.connectTo(QStringLiteral("127.0.0.1"), port.toInt());
    QTRY_VERIFY(client.isConnected());

    QVERIFY(client.sendRemoteSelect(6001, true));
    QTRY_VERIFY_WITH_TIMEOUT(states.contains(QStringLiteral("预置")), 5000);
    QVERIFY(client.sendRemoteExecute(6001, true));
    QTRY_VERIFY_WITH_TIMEOUT(states.contains(QStringLiteral("执行")), 5000);
    QTRY_VERIFY(c.commandApplied());
    QVERIFY(client.sendRemoteCancel(
        6001, PowerComm::Iec104::toValue(PowerComm::Iec104::TypeId::SingleCommand)));
    QTRY_VERIFY_WITH_TIMEOUT(states.contains(QStringLiteral("撤销")), 5000);

    c.stop(); QTRY_VERIFY(!c.busy());
}

void Iec104ServerControllerTest::setpointFeedbackKeepsControlType()
{
    Iec104ServerController c;
    QTemporaryDir pointDir;
    QVERIFY(pointDir.isValid());
    // 用 RCD 覆盖遥调导入及反馈类型保持行为；点号 1 按 1 基映射到遥调段基址。
    const QString pointPath = pointDir.filePath(QStringLiteral("points.rcd"));
    QFile pointFile(pointPath);
    QVERIFY(pointFile.open(QIODevice::WriteOnly));
    const QByteArray rcd = QByteArrayLiteral(
        "<!Entity=RCD>\n"
        "<遥信转发信息>\n"
        "@ sn yxNo reference des alias type negative timeTag priv\n"
        "# 1 1 IED1LD0/GGIO1$ST$Ind1$stVal 开关位置 SW1 YX N true p\n"
        "</遥信转发信息>\n"
        "<遥调转发信息>\n"
        "@ sn ytNo reference des type factor offset overtime controlMode associatedPoint priv\n"
        "# 1 1 IED1LD0/ATCC1$CO$TapChg 分接头设定 YT 1 0 5000 SBO none p\n"
        "</遥调转发信息>\n");
    QCOMPARE(pointFile.write(rcd), qint64(rcd.size()));
    pointFile.close();
    QVERIFY(c.importPointTable(QUrl::fromLocalFile(pointPath)));
    QTRY_VERIFY_WITH_TIMEOUT(!c.importing(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(c.pointCount() == 2, 5000);

    const QString port = freePort(); QVERIFY(!port.isEmpty());
    QVERIFY2(startServer(c, "127.0.0.1", port, "1", "2"), qPrintable(c.errorText()));
    QTRY_VERIFY(c.running());

    auto *model = c.pointModel();
    const auto ytRow = [model]() -> QModelIndex {
        for (int row = 0; row < model->rowCount(); ++row) {
            const QModelIndex index = model->index(row, 0);
            if (index.data(Iec104ServerPointModel::IoaRole).toInt() == 0x6201)
                return index;
        }
        return {};
    }();
    QVERIFY(ytRow.isValid());
    QCOMPARE(ytRow.data(Iec104ServerPointModel::TypeRole).toInt(), 4);
    QCOMPARE(ytRow.data(Iec104ServerPointModel::PointNoRole).toInt(), 1);

    Iec104Client client;
    client.connectTo(QStringLiteral("127.0.0.1"), port.toInt());
    QTRY_VERIFY(client.isConnected());

    // 第一次遥调执行：反馈值更新，行类型必须保持遥调（此前被硬编码翻成遥控）。
    QVERIFY(client.sendSetpoint(0x6201, 112.5f));
    QTRY_VERIFY_WITH_TIMEOUT(c.commandApplied(), 5000);
    QCOMPARE(model->index(ytRow.row(), 0).data(Iec104ServerPointModel::TypeRole).toInt(), 4);
    QCOMPARE(model->index(ytRow.row(), 0).data(Iec104ServerPointModel::ValueRole).toString(),
             QStringLiteral("112.5"));

    // 第二次遥调执行：类型翻转后反馈将不再被识别（旧行为还把行改成遥测），
    // 因此重复执行并验证反馈值继续更新、类型保持不变。
    QVERIFY(client.sendSetpoint(0x6201, 113.5f));
    QTRY_VERIFY_WITH_TIMEOUT(
        model->index(ytRow.row(), 0).data(Iec104ServerPointModel::ValueRole).toString()
            == QStringLiteral("113.5"), 5000);
    QVERIFY(c.commandApplied());
    QCOMPARE(model->index(ytRow.row(), 0).data(Iec104ServerPointModel::TypeRole).toInt(), 4);

    client.disconnect();
    c.stop(); QTRY_VERIFY(!c.busy());
}

void Iec104ServerControllerTest::configuredFeedbackMapsCommandsAndRestores()
{
    QTemporaryDir dir; QVERIFY(dir.isValid());
    const QString path = writePointTable(dir, QByteArrayLiteral(
        "ioa,name,type\n69,breaker,YX\n250,power,YC\n24577,control,YK\n25089,setpoint,YT\n"));
    {
        Iec104ServerController c;
        QVERIFY(importPoints(c, path));
        QCOMPARE(c.pointCount(), 4);
        QVERIFY(c.setFeedbackMapping(24577, 69));
        QVERIFY(c.setFeedbackMapping(25089, 250));
        c.searchFeedbackPoints(24577, QStringLiteral("breaker"));
        QCOMPARE(c.feedbackPointModel()->rowCount(), 1);
        QCOMPARE(c.feedbackPointModel()->index(0, 0).data(Iec104ServerPointModel::IoaRole).toInt(), 69);
        c.searchFeedbackPoints(24577, QStringLiteral("0x000045"));
        QCOMPARE(c.feedbackPointModel()->rowCount(), 1);
        c.searchFeedbackPoints(24577, QStringLiteral("not found"));
        QCOMPARE(c.feedbackPointModel()->rowCount(), 0);
        c.searchFeedbackPoints(25089, QStringLiteral("250"));
        QCOMPARE(c.feedbackPointModel()->rowCount(), 1);
        const QString port = freePort(); QVERIFY(!port.isEmpty());
        QVERIFY(startServer(c, "127.0.0.1", port, "1", "2"));
        QTRY_VERIFY(c.running());
        Iec104Client client;
        QSignalSpy yx(&client, &Iec104Client::yxDataReceived);
        QSignalSpy yc(&client, &Iec104Client::ycDataReceived);
        client.connectTo(QStringLiteral("127.0.0.1"), port.toInt());
        QTRY_VERIFY(client.isConnected());
        QVERIFY(client.sendRemoteControl(24577, true));
        QTRY_VERIFY_WITH_TIMEOUT(!yx.isEmpty(), 5000);
        QCOMPARE(yx.last().at(0).toUInt(), quint32(69));
        QCOMPARE(yx.last().at(1).toBool(), true);
        QTRY_VERIFY(!client.isCommandBusy());
        QVERIFY(client.sendSetpoint(25089, 37.25f));
        QTRY_VERIFY_WITH_TIMEOUT(!yc.isEmpty(), 5000);
        QCOMPARE(yc.last().at(0).toUInt(), quint32(250));
        QCOMPARE(yc.last().at(1).toFloat(), 37.25f);
        QVERIFY(c.assignStatusValue(24577, false, 0, false, false));
        QCOMPARE(c.feedbackMapping(24577).value(QStringLiteral("value")).toDouble(), 0.0);
        client.disconnect(); c.stop(); QTRY_VERIFY(!c.busy());
    }
    Iec104ServerController restored;
    QVERIFY(importPoints(restored, path));
    QCOMPARE(restored.feedbackMapping(24577).value(QStringLiteral("ioa")).toInt(), 69);
    QCOMPARE(restored.feedbackMapping(25089).value(QStringLiteral("ioa")).toInt(), 250);
    QVERIFY(restored.setFeedbackMapping(24577, 0));
    QVERIFY(!restored.feedbackMapping(24577).value(QStringLiteral("configured")).toBool());
}

void Iec104ServerControllerTest::feedbackMappingRejectsInvalidTargetsAndChangedTable()
{
    QTemporaryDir dir; QVERIFY(dir.isValid());
    const QByteArray original("ioa,name,type\n69,breaker,YX\n250,power,YC\n24577,control,YK\n");
    const QString path = writePointTable(dir, original);
    Iec104ServerController c;
    QVERIFY(importPoints(c, path));
    QVERIFY(!c.setFeedbackMapping(24577, 250));
    QVERIFY(!c.setFeedbackMapping(24577, 999));
    QVERIFY(!c.setFeedbackMapping(69, 250));
    QVERIFY(c.setFeedbackMapping(24577, 69));
    QVERIFY(!c.setFeedbackMapping(24577, 250));
    QCOMPARE(c.feedbackMapping(24577).value(QStringLiteral("ioa")).toInt(), 69);
    QVERIFY(!writePointTable(dir, QByteArrayLiteral(
        "ioa,name,type\n69,different breaker,YX\n250,power,YC\n24577,control,YK\n")).isEmpty());
    QVERIFY(importPoints(c, path));
    QVERIFY(!c.feedbackMapping(24577).value(QStringLiteral("configured")).toBool());
    QCOMPARE(c.feedbackMapping(24577).value(QStringLiteral("ioa")).toInt(), 24577);
    QVERIFY(c.importMessage().contains(QStringLiteral("旧反馈关联未应用")));
}

void Iec104ServerControllerTest::feedbackTargetTypeChangeDisablesMapping()
{
    QTemporaryDir dir; QVERIFY(dir.isValid());
    Iec104ServerController c;
    QVERIFY(importPoints(c, writePointTable(dir, QByteArrayLiteral(
        "ioa,name,type\n69,breaker,YX\n24577,control,YK\n"))));
    QVERIFY(c.setFeedbackMapping(24577, 69));
    const QString port = freePort(); QVERIFY(!port.isEmpty());
    QVERIFY(startServer(c, "127.0.0.1", port, "1", "2"));
    QTRY_VERIFY(c.running());
    Iec104Client client;
    client.connectTo(QStringLiteral("127.0.0.1"), port.toInt());
    QTRY_VERIFY(client.isConnected());
    client.sendYC(69, 12.5f);
    QTRY_VERIFY(!c.feedbackMapping(24577).value(QStringLiteral("valid")).toBool());
    QVERIFY(!c.assignStatusValue(24577, true, 0, false, false));
    QVERIFY(client.sendRemoteSelect(24577, true));
    QTRY_VERIFY(c.commandRejected());
    QVERIFY(c.setFeedbackMapping(24577, 0));
    QVERIFY(c.feedbackMapping(24577).value(QStringLiteral("valid")).toBool());
    client.disconnect(); c.stop(); QTRY_VERIFY(!c.busy());
}

void Iec104ServerControllerTest::feedbackMappingWriteFailureKeepsPrevious()
{
    QTemporaryDir dir; QVERIFY(dir.isValid());
    Iec104ServerController c;
    QVERIFY(importPoints(c, writePointTable(dir, QByteArrayLiteral(
        "ioa,name,type\n69,breaker,YX\n70,other,YX\n24577,control,YK\n"))));
    QVERIFY(c.setFeedbackMapping(24577, 69));
    const QString blockingPath = dir.filePath(QStringLiteral("not-a-directory"));
    QFile blockingFile(blockingPath);
    QVERIFY(blockingFile.open(QIODevice::WriteOnly));
    blockingFile.write("x"); blockingFile.close();
    const auto originalFormat = QSettings::defaultFormat();
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, blockingPath);
    const bool saved = c.setFeedbackMapping(24577, 70);
    const QString error = c.errorText();
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, QString());
    QSettings::setDefaultFormat(originalFormat);
    QVERIFY(!saved);
    QVERIFY(error.contains(QStringLiteral("保存失败")));
    QCOMPARE(c.feedbackMapping(24577).value(QStringLiteral("ioa")).toInt(), 69);
}

void Iec104ServerControllerTest::commandTerminalStatesAndFrameCorrelation()
{
    Iec104ServerController c;
    QTemporaryDir pointDir;
    QVERIFY(pointDir.isValid());
    const QString pointPath = pointDir.filePath(QStringLiteral("serverpoints.csv"));
    QFile pointFile(pointPath);
    QVERIFY(pointFile.open(QIODevice::WriteOnly));
    const QByteArray pointCsv("ioa,name,type\n6001,breaker command,YK\n");
    QCOMPARE(pointFile.write(pointCsv), qint64(pointCsv.size()));
    pointFile.close();
    QVERIFY(c.importPointTable(QUrl::fromLocalFile(pointPath)));
    QTRY_VERIFY_WITH_TIMEOUT(!c.importing(), 5000);

    const QString port = freePort(); QVERIFY(!port.isEmpty());
    QVERIFY(startServer(c, "127.0.0.1", port, "1", "2"));
    QTRY_VERIFY(c.running());

    Iec104Client client;
    client.connectTo(QStringLiteral("127.0.0.1"), port.toInt());
    QTRY_VERIFY(client.isConnected());

    // 未配置地址：必须进入拒绝终态，而不是停留在“正在返回确认”。
    QVERIFY(client.sendRemoteSelect(9999, true));
    QTRY_VERIFY_WITH_TIMEOUT(c.commandRejected(), 5000);
    QVERIFY(c.commandStateText().contains(QStringLiteral("已拒绝")));
    QVERIFY(c.commandStateText().contains(QStringLiteral("控制地址未配置")));
    QVERIFY(!c.commandApplied());

    // 已配置命令：预置确认进入等待执行终态；命令接收帧（RX）必须带关联号。
    QVERIFY(client.sendRemoteSelect(6001, true));
    QTRY_VERIFY_WITH_TIMEOUT(
        c.commandStateText().contains(QStringLiteral("预置确认已返回")), 5000);
    QVERIFY(!c.commandRejected());
    const QString correlation = c.commandCorrelationId();
    QVERIFY(!correlation.isEmpty());
    QVERIFY(!c.commandSessionKey().isEmpty());
    QVERIFY(!c.commandEndpoint().isEmpty());
    // 帧记录按批次刷新到模型，用 QTRY 等待刷新后再断言。
    const auto commandFrameCorrelated = [&c, &correlation]() {
        const auto frames = c.logController()->frameModelObject()->visibleRecords();
        for (const auto &frame : frames) {
            if (frame.direction == QStringLiteral("RX")
                && frame.correlationId == correlation)
                return true;
        }
        return false;
    };
    QTRY_VERIFY_WITH_TIMEOUT(commandFrameCorrelated(), 5000);
    const auto commandEventHasSource = [&c, &correlation]() {
        const auto events = c.logController()->eventModelObject()->visibleRecords();
        for (const auto &event : events) {
            if (event.correlationId == correlation && !event.sessionId.isEmpty()
                && !event.remoteEndpoint.isEmpty())
                return true;
        }
        return false;
    };
    QTRY_VERIFY_WITH_TIMEOUT(commandEventHasSource(), 5000);

    // Core 交换身份只关联命令请求与匹配确认：同一时间窗内的
    // 总召请求与应答不属于该命令，不能带上命令关联号。
    const int framesBeforeInterrogation = c.logController()->frameCount();
    client.sendGeneralInterrogation();
    QTRY_VERIFY_WITH_TIMEOUT(
        c.logController()->frameCount() >= framesBeforeInterrogation + 3, 5000);
    QTest::qWait(300);
    int taggedFrames = 0;
    int taggedTxFrames = 0;
    for (const auto &frame : c.logController()->frameModelObject()->visibleRecords()) {
        if (frame.correlationId != correlation) continue;
        ++taggedFrames;
        if (frame.direction == QStringLiteral("TX")) ++taggedTxFrames;
    }
    QCOMPARE(taggedFrames, 2);
    QCOMPARE(taggedTxFrames, 1);

    // 执行确认后的反馈才计为命令已应用。
    QVERIFY(client.sendRemoteExecute(6001, true));
    QTRY_VERIFY_WITH_TIMEOUT(c.commandApplied(), 5000);

    // 执行成功启动自动收起后立即收到下一条命令，旧计时器不得关闭新命令。
    const QString appliedCorrelation = c.commandCorrelationId();
    QVERIFY(client.sendRemoteSelect(6001, false));
    QTRY_VERIFY_WITH_TIMEOUT(c.commandCorrelationId() != appliedCorrelation, 5000);
    QTest::qWait(1700);
    QVERIFY(c.commandVisible());
    QVERIFY(!c.commandApplied());

    client.disconnect();
    c.stop(); QTRY_VERIFY(!c.busy());
}

void Iec104ServerControllerTest::assignsPointValuesAndSendsTestFlag()
{
    Iec104ServerController c;
    QTemporaryDir dir; QVERIFY(dir.isValid());
    QVERIFY(importPoints(c, writePointTable(
        dir, QByteArrayLiteral("ioa,name,type,unit\n1001,breaker,YX,\n4001,voltage,YC,kV\n"
                               "6001,breaker command,YK,\n"))));
    QCOMPARE(c.pointCount(), 3);

    // 未监听时只能更新总召数据源：不产生报文，也不接受“立即上送”。
    QVERIFY(c.assignStatusValue(1001, true, 0, false, false));
    QVERIFY(!c.assignStatusValue(1001, true, 0, true, false));
    QVERIFY(c.errorText().contains(QStringLiteral("启动监听")));

    const QString port = freePort(); QVERIFY(!port.isEmpty());
    QVERIFY2(startServer(c, "127.0.0.1", port, "1", "2"), qPrintable(c.errorText()));
    QTRY_VERIFY(c.running());

    Iec104Client client;
    QSignalSpy samples(&client, &Iec104Client::pointSampleReceived);
    client.connectTo(QStringLiteral("127.0.0.1"), port.toInt());
    QTRY_VERIFY(client.isConnected());
    QTRY_COMPARE(c.activeClientCount(), 1);

    auto *points = c.pointModel();
    const auto rowFor = [points](int ioa) -> QModelIndex {
        for (int row = 0; row < points->rowCount(); ++row) {
            const QModelIndex index = points->index(row, 0);
            if (index.data(Iec104ServerPointModel::IoaRole).toInt() == ioa)
                return index;
        }
        return {};
    };
    // 最近一条该 IOA 的结构化样本：TEST 位只在结构化信号中保留。
    const auto sampleFor = [&samples](quint32 ioa) {
        for (int row = samples.size() - 1; row >= 0; --row) {
            const auto sample = qvariant_cast<PowerComm::Iec104::PointSample>(
                samples.at(row).at(0));
            if (sample.ioa == ioa)
                return sample;
        }
        return PowerComm::Iec104::PointSample{};
    };

    // 遥测赋值并立即变位上送：主站收到 COT=3 自发帧，未置测试位。
    QVERIFY(c.assignMeasurementValue(4001, 112.5, 0, true, false));
    QTRY_COMPARE(sampleFor(4001).measurement, 112.5);
    QCOMPARE(sampleFor(4001).causeOfTransmission,
             PowerComm::Iec104::toValue(PowerComm::Iec104::CauseOfTransmission::Spontaneous));
    QVERIFY(!sampleFor(4001).test);
    QCOMPARE(rowFor(4001).data(Iec104ServerPointModel::ValueRole).toString(),
             QStringLiteral("112.5"));
    QTRY_VERIFY(!c.sending());

    // 测试位赋值：帧带 T=1，点值照常更新。
    QVERIFY(c.assignMeasurementValue(4001, 113.5, 0, true, true));
    QTRY_COMPARE(sampleFor(4001).measurement, 113.5);
    QVERIFY(sampleFor(4001).test);

    // 遥控行赋值写的是同 IOA 的遥信反馈点，遥控行类型不得改写。
    QVERIFY(c.assignStatusValue(6001, true, 0, true, false));
    QTRY_VERIFY(sampleFor(6001).value.toBool());
    QCOMPARE(rowFor(6001).data(Iec104ServerPointModel::TypeRole).toInt(), 3);
    QCOMPARE(rowFor(6001).data(Iec104ServerPointModel::ValueRole).toString(),
             QStringLiteral("合"));

    // 质量随赋值写入，并在总召应答中读回。
    QVERIFY(c.assignStatusValue(1001, false, 0x80, false, false));
    QCOMPARE(rowFor(1001).data(Iec104ServerPointModel::ValueRole).toString(),
             QStringLiteral("分"));
    QCOMPARE(rowFor(1001).data(Iec104ServerPointModel::QualityTextRole).toString(),
             QStringLiteral("无效"));
    client.sendGeneralInterrogation();
    QTRY_COMPARE(sampleFor(1001).ioa, quint32(1001));
    QVERIFY(!sampleFor(1001).value.toBool());
    QCOMPARE(sampleFor(1001).quality, quint8(0x80));

    // 上送选中沿用同一测试位开关。
    c.setTestSubmission(true);
    c.selectPoint(1001, true);
    const QString key = c.sendTargets()[1].toMap()["key"].toString();
    QVERIFY(c.sendSelected(key));
    QTRY_VERIFY(!c.sending());
    QTRY_VERIFY(sampleFor(1001).test);

    // 校验：类型不符、点值越界、点不存在、质量码越界都必须拒绝并留下提示。
    QVERIFY(!c.assignStatusValue(4001, true, 0, false, false));
    QVERIFY(c.errorText().contains(QStringLiteral("不是遥信或遥控点")));
    QVERIFY(!c.assignMeasurementValue(4001, 1e39, 0, false, false));
    QVERIFY(c.errorText().contains(QStringLiteral("短浮点")));
    QVERIFY(!c.assignStatusValue(9999, true, 0, false, false));
    QVERIFY(c.errorText().contains(QStringLiteral("不在点表")));
    QVERIFY(!c.assignStatusValue(1001, true, 300, false, false));
    QVERIFY(c.errorText().contains(QStringLiteral("质量码")));
    // 被拒绝的赋值不得改动点值。
    QCOMPARE(rowFor(4001).data(Iec104ServerPointModel::ValueRole).toString(),
             QStringLiteral("113.5"));

    client.disconnect();
    c.stop(); QTRY_VERIFY(!c.busy());
}

void Iec104ServerControllerTest::timestampsSpontaneousStatusWhenSoeEnabled()
{
    using PowerComm::Iec104::PointSample;
    using PowerComm::Iec104::TimestampKind;
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Iec104ServerController controller;
    QVERIFY(importPoints(controller, writePointTable(dir, QByteArrayLiteral(
        "ioa,name,type\n1001,status,YX\n6001,command,YK\n"))));
    QVERIFY(controller.setFeedbackMapping(6001, 1001));
    QVERIFY(!controller.soeEnabled());
    const QString address = QStringLiteral("127.0.0.1");
    QVERIFY(controller.applyAdvancedSettings(address, 1, 2, true).isEmpty());
    QVERIFY(!controller.applyAdvancedSettings(address, 255, 1, false).isEmpty());
    QVERIFY(controller.soeEnabled());
    const QString port = freePort();
    QVERIFY(!port.isEmpty());
    QVERIFY(startServer(controller, address, port, "1", "2"));
    QTRY_VERIFY(controller.running());
    QVERIFY(!controller.applyAdvancedSettings(address, 1, 2, false).isEmpty());
    Iec104Client client;
    QSignalSpy samples(&client, &Iec104Client::pointSampleReceived);
    client.connectTo(address, port.toInt());
    QTRY_COMPARE(controller.activeClientCount(), 1);

    QVERIFY(controller.assignStatusValue(1001, true, 0x80, true, true));
    QTRY_COMPARE(samples.size(), 1);
    auto sample = samples.takeFirst().at(0).value<PointSample>();
    QCOMPARE(sample.ioa, quint32(1001));
    QCOMPARE(sample.typeId, quint8(30));
    QCOMPARE(sample.causeOfTransmission, quint8(3));
    QCOMPARE(sample.timestamp.kind, TimestampKind::Cp56Time2a);
    QVERIFY(sample.timestamp.date.isValid());
    QVERIFY(sample.timestamp.time.isValid());
    QCOMPARE(sample.quality, quint8(0x80));
    QVERIFY(sample.test);

    QVERIFY(client.sendRemoteControl(6001, false));
    QTRY_COMPARE(samples.size(), 1);
    sample = samples.takeFirst().at(0).value<PointSample>();
    QCOMPARE(sample.ioa, quint32(1001));
    QCOMPARE(sample.typeId, quint8(30));
    QCOMPARE(sample.causeOfTransmission, quint8(3));
    QCOMPARE(sample.timestamp.kind, TimestampKind::Cp56Time2a);
    QVERIFY(!sample.value.toBool());

    client.sendGeneralInterrogation();
    QTRY_VERIFY(!samples.isEmpty());
    const auto snapshot = samples.first().at(0).value<PointSample>();
    QCOMPARE(snapshot.typeId, quint8(1));
    QCOMPARE(snapshot.causeOfTransmission, quint8(20));
    QCOMPARE(snapshot.timestamp.kind, TimestampKind::None);
    client.disconnect();
    controller.stop();
    QTRY_VERIFY(!controller.busy());
}

void Iec104ServerControllerTest::preparesAndSubmitsManualTestPoint()
{
    Iec104ServerController controller;
    QVERIFY(!controller.prepareManualTestPoint(99, 1001));
    QVERIFY(controller.errorText().contains(QStringLiteral("不支持")));
    QVERIFY(!controller.prepareManualTestPoint(1, 0));
    QVERIFY(controller.errorText().contains(QStringLiteral("IOA")));

    QVERIFY(controller.prepareManualTestPoint(1, 1001, QStringLiteral("single test")));
    QCOMPARE(controller.pointCount(), 1);
    QCOMPARE(controller.selectedCount(), 1);
    auto *model = controller.pointModel();
    QCOMPARE(model->index(0, 0).data(Iec104ServerPointModel::IoaRole).toInt(), 1001);
    QCOMPARE(model->index(0, 0).data(Iec104ServerPointModel::TypeRole).toInt(), 1);

    // 修改测试 IOA 时替换上一个手工点，避免总召中夹带旧配置。
    QVERIFY(controller.prepareManualTestPoint(13, 4001, QStringLiteral("float test")));
    QCOMPARE(controller.pointCount(), 1);
    QCOMPARE(model->index(0, 0).data(Iec104ServerPointModel::IoaRole).toInt(), 4001);
    QCOMPARE(model->index(0, 0).data(Iec104ServerPointModel::TypeRole).toInt(), 2);
    QVERIFY(!controller.submitManualTestPoint(13, 4001, 12.5,
                                              false, false, false, false, false));
    QVERIFY(controller.errorText().contains(QStringLiteral("实验室主站")));

    const QString port = freePort();
    QVERIFY(!port.isEmpty());
    QVERIFY2(startServer(controller, "127.0.0.1", port, "1", "1"),
             qPrintable(controller.errorText()));
    QTRY_VERIFY(controller.running());

    Iec104Client client;
    QSignalSpy samples(&client, &Iec104Client::pointSampleReceived);
    client.connectTo(QStringLiteral("127.0.0.1"), port.toInt());
    QTRY_VERIFY(client.isConnected());
    QTRY_COMPARE(controller.activeClientCount(), 1);

    // 手工点在首次主动上送前已是总召数据源，且 TypeId 必须是 13。
    client.sendGeneralInterrogation();
    const auto sampleFor = [&samples](quint32 ioa) {
        for (int row = samples.size() - 1; row >= 0; --row) {
            const auto sample = qvariant_cast<PowerComm::Iec104::PointSample>(
                samples.at(row).at(0));
            if (sample.ioa == ioa)
                return sample;
        }
        return PowerComm::Iec104::PointSample{};
    };
    QTRY_COMPARE(sampleFor(4001).typeId,
                 PowerComm::Iec104::toValue(
                     PowerComm::Iec104::TypeId::ShortFloatMeasured));

    QVERIFY(controller.submitManualTestPoint(13, 4001, 112.5,
                                              true, true, true, true, true));
    QTRY_COMPARE(sampleFor(4001).measurement, 112.5);
    QTRY_VERIFY(controller.statusText().contains(
        QStringLiteral("已提交协议发送队列")));
    QCOMPARE(sampleFor(4001).quality, quint8(0xf0));
    QVERIFY(sampleFor(4001).test);
    QCOMPARE(sampleFor(4001).causeOfTransmission,
             PowerComm::Iec104::toValue(
                 PowerComm::Iec104::CauseOfTransmission::Spontaneous));

    QVERIFY(controller.submitManualTestPoint(1, 1002, 1.0,
                                              false, false, false, false, false));
    QTRY_VERIFY(sampleFor(1002).value.toBool());
    QCOMPARE(controller.pointCount(), 1);
    QCOMPARE(model->index(0, 0).data(Iec104ServerPointModel::IoaRole).toInt(), 1002);

    QVERIFY(controller.submitManualTestPoint(3, 1003, 2.0,
                                              false, false, false, false, false));
    QTRY_COMPARE(sampleFor(1003).typeId,
                 PowerComm::Iec104::toValue(PowerComm::Iec104::TypeId::DoublePoint));
    QCOMPARE(sampleFor(1003).doublePoint, quint8(2));

    QVERIFY(controller.submitManualTestPoint(9, 0x4001, 0.5,
                                              false, false, false, false, false));
    QTRY_COMPARE(sampleFor(0x4001).typeId,
                 PowerComm::Iec104::toValue(PowerComm::Iec104::TypeId::NormalizedMeasured));
    QCOMPARE(sampleFor(0x4001).measurement, 0.5);

    QVERIFY(controller.submitManualTestPoint(11, 0x4002, -123.0,
                                              false, false, false, false, false));
    QTRY_COMPARE(sampleFor(0x4002).typeId,
                 PowerComm::Iec104::toValue(PowerComm::Iec104::TypeId::ScaledMeasured));
    QCOMPARE(sampleFor(0x4002).measurement, -123.0);

    QVERIFY(controller.submitManualTestPoint(30, 1004, 1.0,
                                              false, false, false, false, false));
    QTRY_COMPARE(sampleFor(1004).typeId,
                 PowerComm::Iec104::toValue(PowerComm::Iec104::TypeId::SinglePointWithCp56));
    QVERIFY(sampleFor(1004).timestamp.date.isValid());
    QVERIFY(sampleFor(1004).timestamp.time.isValid());

    client.disconnect();
    controller.stop();
    QTRY_VERIFY(!controller.busy());
}

void Iec104ServerControllerTest::malformedFrameDoesNotRewriteDisplayedCommand()
{
    Iec104ServerController c;
    QTemporaryDir pointDir;
    QVERIFY(pointDir.isValid());
    // 用 RCD 覆盖遥调命令；点号 1 按 1 基映射到遥调段基址。
    const QString pointPath = pointDir.filePath(QStringLiteral("points.rcd"));
    QFile pointFile(pointPath);
    QVERIFY(pointFile.open(QIODevice::WriteOnly));
    const QByteArray rcd = QByteArrayLiteral(
        "<!Entity=RCD>\n"
        "<遥信转发信息>\n"
        "@ sn yxNo reference des alias type negative timeTag priv\n"
        "# 1 1 IED1LD0/GGIO1$ST$Ind1$stVal 开关位置 SW1 YX N true p\n"
        "</遥信转发信息>\n"
        "<遥调转发信息>\n"
        "@ sn ytNo reference des type factor offset overtime controlMode associatedPoint priv\n"
        "# 1 1 IED1LD0/ATCC1$CO$TapChg 分接头设定 YT 1 0 5000 SBO none p\n"
        "</遥调转发信息>\n");
    QCOMPARE(pointFile.write(rcd), qint64(rcd.size()));
    pointFile.close();
    QVERIFY(c.importPointTable(QUrl::fromLocalFile(pointPath)));
    QTRY_VERIFY_WITH_TIMEOUT(!c.importing(), 5000);
    QCOMPARE(c.pointCount(), 2);

    const QString port = freePort(); QVERIFY(!port.isEmpty());
    QVERIFY2(startServer(c, "127.0.0.1", port, "1", "2"), qPrintable(c.errorText()));
    QTRY_VERIFY(c.running());

    Iec104Client client;
    client.connectTo(QStringLiteral("127.0.0.1"), port.toInt());
    QTRY_VERIFY(client.isConnected());

    // 先用合法预置让抽屉进入“预置确认已返回”。
    QVERIFY(client.sendSetpointCommand(0x6201, 112.5f, true));
    QTRY_VERIFY_WITH_TIMEOUT(
        c.commandStateText().contains(QStringLiteral("预置确认已返回")), 5000);

    // 同一会话改用旧私有布局下发执行：服务端按长度判为载荷非法，不产生
    // “收到命令”事件，其 IOA 只是载荷前缀的猜测，不能改写抽屉中其它命令的状态。
    client.setCommandFormat(Iec104Client::CmdFormatLegacy);
    QVERIFY(client.sendSetpointCommand(0x6201, 112.5f, false));
    const auto malformedRecorded = [&c]() {
        const auto events = c.logController()->eventModelObject()->visibleRecords();
        for (const auto &event : events) {
            if (event.summary.contains(QStringLiteral("命令长度")))
                return true;
        }
        return false;
    };
    QTRY_VERIFY_WITH_TIMEOUT(malformedRecorded(), 5000);
    QVERIFY(!c.commandRejected());
    QVERIFY(!c.commandApplied());
    QVERIFY(c.commandStateText().contains(QStringLiteral("预置确认已返回")));
    // 该帧不属于抽屉中的命令，日志事件也不能冒用其关联号。
    for (const auto &event : c.logController()->eventModelObject()->visibleRecords()) {
        if (event.summary.contains(QStringLiteral("命令长度")))
            QVERIFY(event.correlationId.isEmpty());
    }

    client.disconnect();
    c.stop(); QTRY_VERIFY(!c.busy());
}

void Iec104ServerControllerTest::masterSentPointUsesNameAndValueText()
{
    // 主站上送的新点没有点名：由模型按当前语言给出“未命名点”，
    // 不把翻译文本固化进点数据。
    Iec104ServerPointModel model;
    Iec104ServerPoint unnamed;
    unnamed.ioa = 1;
    unnamed.type = 1;
    QVERIFY(model.upsert(unnamed));
    QCOMPARE(model.index(0).data(Iec104ServerPointModel::NameRole).toString(),
             QStringLiteral("未命名点"));

    Iec104ServerController c;
    QTemporaryDir dir; QVERIFY(dir.isValid());
    QVERIFY(importPoints(c, writePointTable(
        dir, QByteArrayLiteral("ioa,name,type,unit\n1001,breaker,YX,\n4001,voltage,YC,kV\n"))));
    QCOMPARE(c.pointCount(), 2);

    const QString port = freePort(); QVERIFY(!port.isEmpty());
    QVERIFY(startServer(c, "127.0.0.1", port, "1", "2"));
    QTRY_VERIFY(c.running());
    Iec104Client client;
    client.connectTo(QStringLiteral("127.0.0.1"), port.toInt());
    QTRY_VERIFY(client.isConnected());
    QTRY_COMPARE(c.activeClientCount(), 1);

    client.sendYX(7777, true);
    auto *points = c.pointModel();
    const auto rowFor = [points](int ioa) -> QModelIndex {
        for (int row = 0; row < points->rowCount(); ++row) {
            const QModelIndex index = points->index(row, 0);
            if (index.data(Iec104ServerPointModel::IoaRole).toInt() == ioa)
                return index;
        }
        return {};
    };
    QTRY_VERIFY(rowFor(7777).isValid());
    QCOMPARE(rowFor(7777).data(Iec104ServerPointModel::NameRole).toString(),
             QStringLiteral("未命名点"));
    // 遥信合在“当前值”列显示“合”，同一份文本也必须能作为过滤条件命中。
    QCOMPARE(rowFor(7777).data(Iec104ServerPointModel::ValueRole).toString(),
             QStringLiteral("合"));
    c.setPointColumnFilter(6, QStringLiteral("合"));
    QCOMPARE(c.visiblePointCount(), 1);
    c.setPointColumnFilter(6, QStringLiteral("分"));
    QCOMPARE(c.visiblePointCount(), 1);
    c.setPointColumnFilter(6, QString());
    QCOMPARE(c.visiblePointCount(), 3);

    client.disconnect();
    c.stop(); QTRY_VERIFY(!c.busy());
}

void Iec104ServerControllerTest::feedbackTypeMismatchRevokesControlMapping()
{
    Iec104ServerController c;
    QTemporaryDir dir; QVERIFY(dir.isValid());
    QVERIFY(importPoints(c, writePointTable(
        dir, QByteArrayLiteral("ioa,name,type\n6001,breaker command,YK\n"))));

    const QString port = freePort(); QVERIFY(!port.isEmpty());
    QVERIFY2(startServer(c, "127.0.0.1", port, "1", "2"), qPrintable(c.errorText()));
    QTRY_VERIFY(c.running());
    Iec104Client client;
    client.connectTo(QStringLiteral("127.0.0.1"), port.toInt());
    QTRY_VERIFY(client.isConnected());

    // 主站把同一地址当遥测上送：反馈点类型不再符合遥控要求，控制允许项
    // 必须撤销并留下事件，而不是静默失效。
    client.sendYC(6001, 12.5f);
    QTRY_VERIFY(c.statusText().contains(QStringLiteral("已撤销该控制允许项")));
    auto *points = c.pointModel();
    QTRY_COMPARE(points->index(0, 0).data(Iec104ServerPointModel::TypeRole).toInt(), 2);

    // 撤销后同一地址按未配置处理，服务端返回否定确认。
    QVERIFY(client.sendRemoteSelect(6001, true));
    QTRY_VERIFY(c.commandRejected());
    QVERIFY(c.commandStateText().contains(QStringLiteral("控制地址未配置")));

    client.disconnect();
    c.stop(); QTRY_VERIFY(!c.busy());
}

void Iec104ServerControllerTest::statisticsCountPerListeningSession()
{
    Iec104ServerController c;
    QTemporaryDir dir; QVERIFY(dir.isValid());
    QVERIFY(importPoints(c, writePointTable(
        dir, QByteArrayLiteral("ioa,name,type\n1001,breaker,YX\n"))));

    const QString firstPort = freePort(); QVERIFY(!firstPort.isEmpty());
    QVERIFY(startServer(c, "127.0.0.1", firstPort, "1", "2"));
    QTRY_VERIFY(c.running());
    {
        Iec104Client client;
        client.connectTo(QStringLiteral("127.0.0.1"), firstPort.toInt());
        QTRY_VERIFY(client.isConnected());
        QTRY_COMPARE(c.activeClientCount(), 1);
        client.sendGeneralInterrogation();
        QTRY_VERIFY(c.receiveCount() > 0);
        c.selectPoint(1001, true);
        const QString key = c.sendTargets()[1].toMap()["key"].toString();
        QVERIFY(c.sendSelected(key));
        QTRY_VERIFY(c.sendCount() > 0);
        QTRY_VERIFY(!c.sending());
        client.disconnect();
    }
    c.stop(); QTRY_VERIFY(!c.busy());
    // 停止后仍显示本次监听的收发量。
    QVERIFY(c.receiveCount() > 0);

    // 重新监听：计数从 0 起算，不沿用上一次会话的累计值。
    const QString secondPort = freePort(); QVERIFY(!secondPort.isEmpty());
    QVERIFY(startServer(c, "127.0.0.1", secondPort, "1", "2"));
    QTRY_VERIFY(c.running());
    QCOMPARE(c.receiveCount(), quint32(0));
    QCOMPARE(c.sendCount(), quint32(0));
    {
        Iec104Client client;
        client.connectTo(QStringLiteral("127.0.0.1"), secondPort.toInt());
        QTRY_VERIFY(client.isConnected());
        client.sendGeneralInterrogation();
        QTRY_VERIFY(c.receiveCount() > 0);
        client.disconnect();
    }
    c.stop(); QTRY_VERIFY(!c.busy());
}

void Iec104ServerControllerTest::oneByteCommonAddressInterrogation()
{
    Iec104ServerController c;
    QTemporaryDir dir; QVERIFY(dir.isValid());
    const QString path = writePointTable(dir, "ioa,name,type\n1,breaker,YX\n");
    QVERIFY(importPoints(c, path));
    QVERIFY(c.applyAdvancedSettings(QStringLiteral("127.0.0.1"), 1, 1).isEmpty());
    const QString port = freePort(); QVERIFY(!port.isEmpty());
    QVERIFY(c.start(port, QStringLiteral("2")));
    QTRY_VERIFY(c.running());
    Iec104ConformancePeer peer;
    peer.socket.connectToHost("127.0.0.1", port.toInt());
    QTRY_VERIFY(peer.active);
    peer.send(protocolHex("64010600ff00000014"));
    QTRY_COMPARE(peer.count(100, 10), 1);
    QCOMPARE(peer.first(100, 7), protocolHex("640107000100000014"));
    QCOMPARE(peer.first(1, 20), protocolHex("010114000101000000"));
    const auto parsedRequest = [&c] {
        for (const auto &frame : c.logController()->frameModelObject()->visibleRecords())
            if (frame.rawBytes == protocolHex("680d0000000064010600ff00000014"))
                return frame.parseState == QStringLiteral("parsed");
        return false;
    };
    QTRY_VERIFY(parsedRequest());
    c.stop();
}

void Iec104ServerControllerTest::loopbackInterrogationAndSubmission()
{
    Iec104ServerController c;
    QTemporaryDir pointDir;
    QVERIFY(pointDir.isValid());
    const QString pointPath = pointDir.filePath(QStringLiteral("serverpoints.csv"));
    QFile pointFile(pointPath);
    QVERIFY(pointFile.open(QIODevice::WriteOnly));
    const QByteArray pointCsv("ioa,name,type\n1001,breaker,YX\n6001,breaker command,YK\n");
    QCOMPARE(pointFile.write(pointCsv), qint64(pointCsv.size()));
    pointFile.close();
    QVERIFY(c.importPointTable(QUrl::fromLocalFile(pointPath)));
    QTRY_VERIFY_WITH_TIMEOUT(!c.importing(), 5000);
    QCOMPARE(c.pointCount(), 2);
    QCOMPARE(c.pointModel()->index(1, 0).data(Iec104ServerPointModel::TypeRole).toInt(), 3);
    c.filterPoints(3);
    QCOMPARE(c.visiblePointCount(), 1);
    c.setPointColumnFilter(4, QStringLiteral("遥控"));
    QCOMPARE(c.visiblePointCount(), 1);
    c.setPointColumnFilter(4, "");
    c.filterPoints(0);
    const QString port = freePort(); QVERIFY(!port.isEmpty());
    QVERIFY(startServer(c, "127.0.0.1", port, "1", "2"));
    QVERIFY(!startServer(c, "127.0.0.1", port, "1", "2"));
    QTRY_VERIFY(c.running());
    QVERIFY(!c.saveConfiguration("2404", "2"));
    Iec104Client client;
    QSignalSpy received(&client, &Iec104Client::yxDataReceived);
    QSignalSpy commands(&client, &Iec104Client::commandFinished);
    client.connectTo("127.0.0.1", port.toInt());
    QTRY_VERIFY(client.isConnected()); QTRY_COMPARE(c.activeClientCount(), 1);
    client.sendGeneralInterrogation(); QTRY_VERIFY(!received.isEmpty());
    QVERIFY(client.sendRemoteControl(6001, false));
    QTRY_COMPARE(commands.size(), 2);
    QVERIFY(commands.last()[2].toBool());
    QTRY_VERIFY(c.commandVisible());
    QTRY_VERIFY(c.commandApplied());
    QCOMPARE(c.commandIoa(), 6001);
    QVERIFY(!c.commandCorrelationId().isEmpty());
    QTRY_VERIFY(received.last()[0].toUInt() == quint32(6001)
                && !received.last()[1].toBool());
    QVERIFY(client.sendRemoteControl(6002, true));
    QTRY_COMPARE(commands.size(), 3);
    QVERIFY(!commands.last()[2].toBool());
    c.selectPoint(6001, true);
    QVERIFY(!c.sendSelected("9999"));
    const QString key = c.sendTargets()[1].toMap()["key"].toString();
    const int before = received.size();
    QVERIFY(c.sendSelected(key));
    QVERIFY(!c.sendSelected(key));
    QTRY_VERIFY(!c.sending()); QTRY_VERIFY(received.size() > before);
    QCOMPARE(received.last()[1].toBool(), false);
    QCOMPARE(received.last()[2].toUInt(), quint32(0));
    QVERIFY(c.receiveCount() > 0); QVERIFY(c.sendCount() > 0);
    QTRY_VERIFY(c.logController()->frameCount() > 0);
    QTRY_VERIFY(c.logController()->eventCount() > 0);
    const auto completedGiRow = [&c]() {
        const auto records = c.logController()->eventModelObject()->visibleRecords();
        for (int row = 0; row < records.size(); ++row) {
            if (records.at(row).categoryKey == QStringLiteral("interrogation")
                && records.at(row).summary.contains(QStringLiteral("已全部提交"))) return row;
        }
        return -1;
    };
    QTRY_VERIFY(completedGiRow() >= 0);
    c.logController()->selectEventRow(completedGiRow());
    const auto gi = c.logController()->selectedEventData();
    QVERIFY(!gi.value("session").toString().isEmpty());
    QVERIFY(!gi.value("remoteEndpoint").toString().isEmpty());
    const QString giCorrelation = gi.value("correlationId").toString();
    QVERIFY(!giCorrelation.isEmpty());
    const auto correlationForAsdu = [&c, &gi](const QByteArray &asdu, const QString &direction) {
        for (const auto &frame : c.logController()->frameModelObject()->visibleRecords()) {
            if (frame.sessionId == gi.value("session").toString()
                && frame.remoteEndpoint == gi.value("remoteEndpoint").toString()
                && frame.direction == direction && frame.rawBytes.mid(6) == asdu)
                return frame.correlationId;
        }
        return QString();
    };
    // 独立指定请求、激活确认及结束 ASDU，验证真实捕获两向共用 Core 交换身份，
    // 不能只对生成的关联号做前缀断言。
    QTRY_COMPARE(correlationForAsdu(QByteArray::fromHex("64010600010000000014"), QStringLiteral("RX")), giCorrelation);
    QTRY_COMPARE(correlationForAsdu(QByteArray::fromHex("64010700010000000014"), QStringLiteral("TX")), giCorrelation);
    QTRY_COMPARE(correlationForAsdu(QByteArray::fromHex("64010a00010000000014"), QStringLiteral("TX")), giCorrelation);
    const auto metadata = gi.value("metadata").toMap();
    QVERIFY(metadata.value("requestParameters").toString().contains(QStringLiteral("QOI 20")));
    QVERIFY(metadata.value("submissionProgress").toString().contains(QStringLiteral("ASDU")));
    QCOMPARE(metadata.value("pointCount").toInt(), 2);
    QVERIFY(metadata.value("elapsedMs").toLongLong() >= 0);
    QCOMPARE(c.logController()->selectedEventEvidence().value("associatedRx").toInt(), 1);
    QCOMPARE(c.logController()->selectedEventEvidence().value("associatedTx").toInt(), 3);
    c.disconnectClient(key); QTRY_COMPARE(c.clientCount(), 0);
    QVERIFY(c.running());
    c.stop(); QTRY_VERIFY(!c.busy()); QVERIFY(!c.running());
    QCOMPARE(c.pointCount(), 2);
}

void Iec104ServerControllerTest::rejectsOversizedSubmission()
{
    // 每次上送限制 1–100 点：超限必须整体拒绝，且不改动待上送标记。
    QTemporaryDir dir; QVERIFY(dir.isValid());
    QByteArray csv = QByteArrayLiteral("ioa,name,type\n");
    for (int ioa = 1; ioa <= 101; ++ioa) {
        csv += QByteArray::number(ioa) + QByteArrayLiteral(",point")
            + QByteArray::number(ioa) + QByteArrayLiteral(",YX\n");
    }
    Iec104ServerController c;
    QVERIFY(importPoints(c, writePointTable(dir, csv)));
    QCOMPARE(c.pointCount(), 101);

    const QString port = freePort(); QVERIFY(!port.isEmpty());
    QVERIFY(startServer(c, "127.0.0.1", port, "1", "2"));
    QTRY_VERIFY(c.running());

    Iec104Client client;
    client.connectTo("127.0.0.1", port.toInt());
    QTRY_VERIFY(client.isConnected());
    QTRY_COMPARE(c.activeClientCount(), 1);
    const QString key = c.sendTargets()[1].toMap()["key"].toString();
    QVERIFY(!key.isEmpty());

    c.selectVisible(true);
    QCOMPARE(c.selectedCount(), 101);
    QVERIFY(!c.sendSelected(key));
    QVERIFY(c.errorText().contains(QStringLiteral("1–100")));
    QVERIFY(!c.sending());

    // 减少到上限内即可正常提交。
    c.selectPoint(101, false);
    QCOMPARE(c.selectedCount(), 100);
    QVERIFY(c.sendSelected(key));
    QTRY_VERIFY(!c.sending());

    c.stop(); QTRY_VERIFY(!c.busy());
}

void Iec104ServerControllerTest::reportsConfigurationWriteFailure()
{
    // 统一设置写入不可用时，保存配置必须返回失败并给出可读提示。
    const QSettings::Format originalFormat = QSettings::defaultFormat();
    const QString freePortValue = freePort(); QVERIFY(!freePortValue.isEmpty());
    QTemporaryDir dir; QVERIFY(dir.isValid());
    const QString blockingPath = dir.filePath(QStringLiteral("not-a-directory"));
    QFile blockingFile(blockingPath);
    QVERIFY(blockingFile.open(QIODevice::WriteOnly));
    QCOMPARE(blockingFile.write(QByteArrayLiteral("x")), qint64(1));
    blockingFile.close();

    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, blockingPath);
    {
        // 手动保存失败必须给出可读提示。
        Iec104ServerController c;
        QVERIFY(!c.saveConfiguration("2404", "5"));
        QVERIFY(c.errorText().contains(QStringLiteral("配置保存失败")));
    }
    {
        // 启动监听时的自动保存失败不得阻断启动，仅提示。
        Iec104ServerController c;
        QVERIFY(importPoints(c, writePointTable(
            dir, QByteArrayLiteral("ioa,name,type\n1,first,YX\n"))));
        QVERIFY(c.importMessage().contains(QStringLiteral("保存失败")));
        QVERIFY(startServer(c, "127.0.0.1", freePortValue, "1", "5"));
        QTRY_VERIFY(c.running());
        QVERIFY(c.errorText().contains(QStringLiteral("自动保存失败")));
        c.stop(); QTRY_VERIFY(!c.busy());
    }
    {
        // 运行时响应开关立即持久化；写失败时仍应用本次值并给出可见提示。
        Iec104ServerController c;
        c.setAutomaticInterrogation(false);
        QVERIFY(!c.automaticInterrogation());
        QVERIFY(c.errorText().contains(QStringLiteral("响应设置保存失败")));
    }
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, QString());
    QSettings::setDefaultFormat(originalFormat);
}

void Iec104ServerControllerTest::startPersistsListenOptions()
{
    const QString port = freePort(); QVERIFY(!port.isEmpty());
    QTemporaryDir dir; QVERIFY(dir.isValid());
    Iec104ServerController controller;
    QVERIFY(importPoints(controller, writePointTable(
        dir, QByteArrayLiteral("ioa,name,type\n1,first,YX\n"))));
    QVERIFY(startServer(controller, "127.0.0.1", port, "3", "4"));
    controller.stop(); QTRY_VERIFY(!controller.busy());

    // 端口/客户端数恢复为“最后使用”的值；监听 IP 与公共地址仅当前会话生效。
    Iec104ServerController reloaded;
    QCOMPARE(reloaded.listenPort(), port.toInt());
    QCOMPARE(reloaded.maximumClients(), 4);
    QCOMPARE(reloaded.listenAddress(), QStringLiteral("0.0.0.0"));
    QCOMPARE(reloaded.commonAddress(), 1);
    controller.setAutomaticInterrogation(false);
    controller.setClockSyncResponse(false);
    Iec104ServerController responseReloaded;
    QVERIFY(!responseReloaded.automaticInterrogation());
    QVERIFY(!responseReloaded.clockSyncResponse());
}

void Iec104ServerControllerTest::restoresLastSelectedServerFromLegacyList()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const auto path = writePointTable(dir, QByteArrayLiteral(
        "ioa,name,type\n69,breaker,YX\n24577,control,YK\n"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const auto digest = QCryptographicHash::hash(file.readAll(), QCryptographicHash::Sha256).toHex();
    const QString id = QStringLiteral("211e7938-94fe-4fb7-9085-020973f3526a");
    const QString group = QStringLiteral("protocols/iec104/serverInstances/");
    const QString station = group + id + '/';
    QSettings settings;
    settings.setValue("protocols/iec104/server/port", 2404);
    settings.setValue(group + "schemaVersion", 1);
    settings.setValue(group + "instances", QVariantList{
        QVariantMap{{"id", "default"}, {"name", "A"}}, QVariantMap{{"id", id}, {"name", "B"}}});
    settings.setValue(group + "activeId", id);
    settings.setValue(station + "schemaVersion", 1);
    settings.setValue(station + "port", 2500);
    settings.setValue(station + "maximum", 7);
    settings.setValue(station + "interrogation", false);
    settings.setValue(station + "pointTablePath", path);
    settings.setValue(station + "pointTableDigest", digest);
    settings.setValue(station + "simulation/schemaVersion", 3);
    settings.setValue(station + "simulation/maximum", 125);
    settings.setValue(station + "feedback/" + QString::fromLatin1(digest),
                      QVariantList{QVariantMap{{"commandIoa", 24577}, {"feedbackIoa", 69}}});
    settings.sync();

    Iec104ServerController server;
    QCOMPARE(server.listenPort(), 2500);
    QCOMPARE(server.maximumClients(), 7);
    QVERIFY(!server.automaticInterrogation());
    QCOMPARE(server.simulationOptions().value("maximum").toInt(), 125);
    QTRY_VERIFY(server.pointCount() == 2 && !server.importing());
    QCOMPARE(server.feedbackMapping(24577).value("ioa").toInt(), 69);
    QVERIFY(!server.running());
    QVERIFY(server.saveConfiguration("2510", "4"));
    QVERIFY(server.saveSimulationOptions({{"maximum", 150}}));
    QVERIFY(server.setFeedbackMapping(24577, 0));
    settings.sync();
    QCOMPARE(settings.value(station + "port").toInt(), 2510);
    QCOMPARE(settings.value(station + "simulation/maximum").toInt(), 150);
    QCOMPARE(settings.value(station + "pointTableDigest").toByteArray(), digest);
    QVERIFY(settings.value(station + "feedback/" + QString::fromLatin1(digest)).toList().isEmpty());
    QCOMPARE(settings.value("protocols/iec104/server/port").toInt(), 2404);
    QCOMPARE(settings.value(group + "instances").toList().size(), 2);
}

void Iec104ServerControllerTest::ignoresInvalidLegacyServerSelection()
{
    // default 已从旧列表移除，配置仍在；悬空的 activeId 也有残留子组。
    const QString group = QStringLiteral("protocols/iec104/serverInstances/");
    const QString first = QStringLiteral("25a342af-dff0-420a-90fa-b199d88942ad");
    const QString removed = QStringLiteral("2aec349b-3c51-4737-9714-a619948941bc");
    QSettings settings;
    settings.setValue("protocols/iec104/server/port", 3000);
    settings.setValue(group + "activeId", removed);
    settings.setValue(group + removed + "/port", 3001);
    settings.setValue(group + first + "/port", 3002);
    const QVariantMap invalid{{"id", "bad/subgroup"}, {"name", "bad"}};
    settings.setValue(group + "instances", QVariantList{invalid, QVariantMap{{"id", first}, {"name", "A"}}});
    settings.sync();
    Iec104ServerController fallback;
    QCOMPARE(fallback.listenPort(), 3002);
    settings.setValue(group + "instances", QVariantList{invalid});
    settings.sync();
    Iec104ServerController original;
    QCOMPARE(original.listenPort(), 3000);
}

void Iec104ServerControllerTest::failureCancelRestartAndRelease()
{
    const QString port = freePort(); QVERIFY(!port.isEmpty());
    QTemporaryDir dir; QVERIFY(dir.isValid());
    const QString path = writePointTable(
        dir, QByteArrayLiteral("ioa,name,type\n1,first,YX\n"));
    {
        Iec104ServerController first, second;
        QVERIFY(importPoints(first, path));
        QVERIFY(importPoints(second, path));
        QVERIFY(startServer(first, "127.0.0.1", port, "1", "2")); QTRY_VERIFY(first.running());
        QVERIFY(startServer(second, "127.0.0.1", port, "1", "2"));
        QTRY_VERIFY(!second.busy()); QVERIFY(!second.running()); QVERIFY(!second.errorText().isEmpty());
        first.stop(); first.stop(); QTRY_VERIFY(!first.busy());
        QVERIFY(startServer(second, "127.0.0.1", port, "1", "2"));
        second.stop(); QTRY_VERIFY(!second.busy()); QVERIFY(!second.running());
        QVERIFY(startServer(second, "127.0.0.1", port, "1", "2")); QTRY_VERIFY(second.running());
    }
    QTcpServer probe; QVERIFY(probe.listen(QHostAddress::LocalHost, port.toUShort()));
}

void Iec104ServerControllerTest::reimportsPointTable()
{
    QTemporaryDir pointDir;
    QVERIFY(pointDir.isValid());
    const QString firstPath = pointDir.filePath(QStringLiteral("serverpoints.csv"));
    QFile firstFile(firstPath);
    QVERIFY(firstFile.open(QIODevice::WriteOnly));
    const QByteArray firstCsv("ioa,name,type\n1001,breaker,YX\n");
    QCOMPARE(firstFile.write(firstCsv), qint64(firstCsv.size()));
    firstFile.close();

    const QString secondPath = pointDir.filePath(QStringLiteral("serverpoints2.csv"));
    QFile secondFile(secondPath);
    QVERIFY(secondFile.open(QIODevice::WriteOnly));
    const QByteArray secondCsv("ioa,name,type\n2002,voltage,YC\n");
    QCOMPARE(secondFile.write(secondCsv), qint64(secondCsv.size()));
    secondFile.close();

    // 未监听时再次导入即整体替换点表，界面无需额外的“清空”入口。
    Iec104ServerController c;
    QVERIFY(importPoints(c, firstPath));
    QCOMPARE(c.pointCount(), 1);
    QCOMPARE(c.pointTableName(), QStringLiteral("serverpoints.csv"));

    QVERIFY(importPoints(c, secondPath));
    QCOMPARE(c.pointCount(), 1);
    QCOMPARE(c.pointTableName(), QStringLiteral("serverpoints2.csv"));
}

void Iec104ServerControllerTest::restoresLastPointTable()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = writePointTable(
        dir, QByteArrayLiteral("ioa,name,type\n1001,breaker,YX\n4001,voltage,YC\n"));
    QVERIFY(!path.isEmpty());

    {
        Iec104ServerController controller;
        QVERIFY(importPoints(controller, path));
        QCOMPARE(controller.pointCount(), 2);
    }

    // 重启后按上次成功导入的文件重建模拟点表：无需重新导入即可启动监听。
    Iec104ServerController restored;
    QTRY_COMPARE(restored.pointCount(), 2);
    QCOMPARE(restored.pointTableName(), QStringLiteral("points.csv"));
    const QString port = freePort();
    QVERIFY(!port.isEmpty());
    QVERIFY2(startServer(restored, "127.0.0.1", port, "1", "2"),
             qPrintable(restored.errorText()));
    QTRY_VERIFY(restored.running());
    restored.stop();
    QTRY_VERIFY(!restored.busy());

    // 点表被移动或删除时保持空点表，且不产生错误事件：这不是用户本次操作的失败。
    QVERIFY(QFile::remove(path));
    Iec104ServerController missing;
    QSignalSpy changes(&missing, &Iec104ServerController::importChanged);
    QTRY_VERIFY(!changes.isEmpty() && !missing.importing());
    QCOMPARE(missing.pointCount(), 0);
    QVERIFY(missing.importMessage().isEmpty());
    QVERIFY(missing.errorText().isEmpty());
    QCOMPARE(missing.logController()->eventTotalCount(), 0);

    QSignalSpy finished(&missing, &Iec104ServerController::importFinished);
    QVERIFY(missing.importPointTable(QUrl::fromLocalFile(path)));
    QTRY_VERIFY(!missing.importing());
    QCOMPARE(finished.count(), 1);
    QVERIFY(!finished.first().first().toBool());
    QVERIFY(!missing.importMessage().isEmpty());
    QCOMPARE(missing.errorText(), missing.importMessage());
    QTRY_VERIFY(missing.logController()->eventTotalCount() > 0);
}

void Iec104ServerControllerTest::compactWorkspaceAndSimulationDialog()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl("qrc:/qt/qml/PowerComm/IEC104/Iec104ServerPage.qml"));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(page.get());
    auto *controller = page->findChild<Iec104ServerController *>();
    QVERIFY(item && controller);

    QQuickWindow window;
    window.resize(640, 355);
    item->setParentItem(window.contentItem());
    item->setSize(window.size());
    window.show();
    auto *viewport = page->findChild<QQuickItem *>("scv_104srv_workspace");
    auto *tabs = page->findChild<QQuickItem *>("tab_104srv_data_type");
    auto *log = page->findChild<QQuickItem *>("btn_communicationlog_maximize");
    QVERIFY(viewport && tabs && log);
    const auto bounds = [](QQuickItem *control) {
        return control->mapRectToScene(QRectF(QPointF(), control->size()));
    };
    const QRectF screen(QPointF(), window.size());
    QVERIFY(viewport->setProperty("contentX", viewport->property("contentWidth").toReal() - viewport->width()));
    QTRY_VERIFY(screen.contains(bounds(tabs)));
    QVERIFY(viewport->setProperty("contentX", 0));
    QVERIFY(viewport->setProperty("contentY", viewport->property("contentHeight").toReal() - viewport->height()));
    QTRY_VERIFY(screen.contains(bounds(log)));
    QVERIFY(viewport->setProperty("contentY", 0));

    auto *dialog = page->findChild<QObject *>("dlg_104srv_simulation");
    auto *confirm = page->findChild<QQuickItem *>("btn_104srv_simulation_save");
    auto *cancel = page->findChild<QQuickItem *>("btn_104srv_simulation_cancel");
    auto *form = page->findChild<QQuickItem *>("scv_104srv_simulation_form");
    auto *minimum = page->findChild<QObject *>("le_104srv_simulation_minimum");
    QVERIFY(dialog && confirm && cancel && form && minimum);
    QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
    QTRY_VERIFY(dialog->property("visible").toBool());
    QTRY_VERIFY(form->property("contentHeight").toReal() > form->height());
    QTRY_VERIFY(screen.contains(bounds(confirm)) && screen.contains(bounds(cancel)));
    QVERIFY(minimum->setProperty("text", QStringLiteral("200")));
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, bounds(confirm).center().toPoint());
    QTRY_VERIFY(!dialog->property("applyError").toString().isEmpty());
    QTRY_VERIFY(screen.contains(bounds(confirm)) && screen.contains(bounds(cancel)));
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, bounds(cancel).center().toPoint());
    QTRY_VERIFY(!dialog->property("visible").toBool());

    QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
    QTRY_VERIFY(dialog->property("visible").toBool());
    QVERIFY(minimum->setProperty("text", QStringLiteral("10")));
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, bounds(confirm).center().toPoint());
    QTRY_VERIFY(!dialog->property("visible").toBool());
    QCOMPARE(controller->simulationOptions().value("minimum").toDouble(), 10.0);
    QVERIFY(!controller->running() && !controller->simulationActive());
    item->setParentItem(nullptr);
}

void Iec104ServerControllerTest::loadsAndOperatesPage()
{
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(&engine, QUrl("qrc:/qt/qml/PowerComm/IEC104/Iec104ServerPage.qml"));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    QQuickWindow window;
    window.setColor(QColor(QStringLiteral("#f3f8ff")));
    window.resize(1260, 780);
    auto *item = qobject_cast<QQuickItem *>(page.get()); QVERIFY(item);
    item->setParentItem(window.contentItem()); item->setSize(QSizeF(1260, 780));
    window.show();
    auto *importDialog = page->findChild<QObject *>("dlg_104_point_import");
    auto *quickDialog = page->findChild<QObject *>("dlg_104_quick_point_table");
    auto *manualImport = page->findChild<QObject *>("btn_104_quick_point_table_import");
    QVERIFY(importDialog);
    QVERIFY(quickDialog && manualImport);
    // 点表字段与客户端同款：展示当前表、监听中禁用更换入口。
    auto *pointTableField = page->findChild<QObject *>("lbl_104srv_point_table");
    QVERIFY(pointTableField);
    auto *pointTableAction = page->findChild<QObject *>("btn_104srv_import_point_table");
    QVERIFY(pointTableAction);
    QCOMPARE(pointTableField->property("text").toString(), QString());
    QCOMPARE(pointTableField->property("placeholderText").toString(), QStringLiteral("未导入"));
    auto *pointHeader = page->findChild<QObject *>("header_104srv_points");
    QVERIFY(pointHeader);
    const QVariantList pointLabels = pointHeader->property("labels").toList();
    QCOMPARE(pointLabels.size(), 9);
    QCOMPARE(pointLabels.at(1).toString(), QStringLiteral("序号"));
    QCOMPARE(pointLabels.at(2).toString(), QStringLiteral("点号"));
    QCOMPARE(pointLabels.at(3).toString(), QStringLiteral("IOA（HEX）"));
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto *c = page->findChild<Iec104ServerController *>(); QVERIFY(c);
    auto *listen = page->findChild<QObject *>("btn_104srv_listen"); QVERIFY(listen);
    auto *connectionPanel = page->findChild<QQuickItem *>("pnl_104srv_connection");
    QVERIFY(connectionPanel);
    QVERIFY(!page->property("connectionPanelCollapsed").toBool());
    const qreal expandedPanelWidth = connectionPanel->width();
    auto *send = page->findChild<QObject *>("btn_104srv_send"); QVERIFY(send);
    QVERIFY(!page->findChild<QObject *>("le_104srv_search"));
    const auto findItem = [item](const QString &objectName) -> QQuickItem * {
        QList<QQuickItem *> pending = item->childItems();
        while (!pending.isEmpty()) {
            QQuickItem *candidate = pending.takeFirst();
            if (candidate->objectName() == objectName)
                return candidate;
            pending.append(candidate->childItems());
        }
        return nullptr;
    };
    QTRY_VERIFY(findItem(QStringLiteral("le_104srv_pointfilter_1")));
    QTRY_VERIFY(findItem(QStringLiteral("le_104srv_pointfilter_6")));
    QVERIFY(!send->property("enabled").toBool());
    auto *port = page->findChild<QObject *>("le_104srv_port"); QVERIFY(port);
    auto *advancedButton = page->findChild<QObject *>("btn_104srv_advanced"); QVERIFY(advancedButton);
    auto *advancedDialog = page->findChild<QObject *>("dlg_104srv_advanced"); QVERIFY(advancedDialog);
    // 端口等可编辑字段晚于高级配置再写：applyAdvancedSettings 会发出
    // configurationChanged，此时端口字段的文本绑定会把尚未应用的输入改回。
    const QString testPort = freePort();
    QVERIFY(!testPort.isEmpty());
    // 监听 IP/CA 经高级配置弹窗设置：footer 按钮必须真实可见，确定后写入当前会话。
    QVERIFY(QMetaObject::invokeMethod(advancedButton, "clicked"));
    QTRY_VERIFY(advancedDialog->property("visible").toBool());
    auto *advancedApply = page->findChild<QObject *>("btn_104srv_advanced_apply");
    auto *advancedCancel = page->findChild<QObject *>("btn_104srv_advanced_cancel");
    QVERIFY(advancedApply);
    QVERIFY(advancedCancel);
    QVERIFY(advancedApply->property("visible").toBool());
    QVERIFY(advancedCancel->property("visible").toBool());
    auto *advancedIp = page->findChild<QObject *>("le_104srv_advanced_address"); QVERIFY(advancedIp);
    auto *advancedCa = page->findChild<QObject *>("le_104srv_advanced_ca"); QVERIFY(advancedCa);
    auto *advancedCaSize = page->findChild<QObject *>("cmb_104srv_advanced_ca_size"); QVERIFY(advancedCaSize);
    auto *advancedSoe = page->findChild<QObject *>("chk_104srv_advanced_soe"); QVERIFY(advancedSoe);
    QVERIFY(!advancedSoe->property("checked").toBool());
    QVERIFY(advancedSoe->setProperty("checked", true));
    QVERIFY(QMetaObject::invokeMethod(advancedCancel, "clicked"));
    QTRY_VERIFY(!advancedDialog->property("visible").toBool());
    QVERIFY(!c->soeEnabled());
    QVERIFY(QMetaObject::invokeMethod(advancedButton, "clicked"));
    QTRY_VERIFY(advancedDialog->property("visible").toBool());
    QVERIFY(!advancedSoe->property("checked").toBool());
    QVERIFY(advancedSoe->setProperty("checked", true));
    QCOMPARE(advancedCaSize->property("currentIndex").toInt(), 0);
    QVERIFY(advancedCaSize->setProperty("currentIndex", 1));
    advancedIp->setProperty("text", "127.0.0.1");
    advancedCa->setProperty("text", "1");
    QVERIFY(QMetaObject::invokeMethod(advancedApply, "clicked"));
    QTRY_VERIFY(!advancedDialog->property("visible").toBool());
    QCOMPARE(c->listenAddress(), QStringLiteral("127.0.0.1"));
    QCOMPARE(c->commonAddressSize(), 1);
    QVERIFY(c->soeEnabled());
    QVERIFY(c->applyAdvancedSettings(QStringLiteral("127.0.0.1"), 1, 2, false).isEmpty());
    port->setProperty("text", testPort);
    // 当前生效的监听地址与 CA 常驻展示在启动按钮下方。
    auto *effective = page->findChild<QObject *>("lbl_104srv_effective"); QVERIFY(effective);
    QVERIFY(effective->property("text").toString().contains(QStringLiteral("127.0.0.1")));
    QVERIFY(effective->property("text").toString().contains(QStringLiteral("CA 1")));
    QVERIFY(QMetaObject::invokeMethod(listen, "clicked"));
    QTRY_VERIFY(quickDialog->property("opened").toBool());
    QVERIFY(QMetaObject::invokeMethod(manualImport, "clicked"));
    QTRY_VERIFY(importDialog->property("visible").toBool());
    QVERIFY(!c->running());
    QTemporaryDir pointDir;
    QVERIFY(pointDir.isValid());
    const QString pointPath = pointDir.filePath(QStringLiteral("serverpoints.csv"));
    QFile pointFile(pointPath);
    QVERIFY(pointFile.open(QIODevice::WriteOnly));
    const QByteArray pointCsv(
        "ioa,name,type\n900,imported point,YX\n901,imported command,YK\n");
    QCOMPARE(pointFile.write(pointCsv), qint64(pointCsv.size()));
    pointFile.close();
    QVERIFY(c->importPointTable(QUrl::fromLocalFile(pointPath)));
    QTRY_COMPARE(c->pointCount(), 2);
    QTRY_VERIFY(c->running());
    QTRY_VERIFY(!importDialog->property("visible").toBool());
    // 导入后字段显示当前表名；监听中更换入口必须禁用（导入要求先停止监听）。
    QTRY_VERIFY(pointTableField->property("text").toString().endsWith(
        QStringLiteral("serverpoints.csv")));
    QVERIFY(!pointTableAction->property("enabled").toBool());
    QVERIFY(!page->property("connectionPanelCollapsed").toBool());
    QVERIFY(!port->property("enabled").toBool());

    // 行勾选框与模型选中状态必须双向一致：真实点击要写入模型，
    // 模型侧的“全选/取消选择”也要回写到勾选框。
    auto *rowCheck = findItem(QStringLiteral("chk_104srv_pointselect"));
    QVERIFY(rowCheck);
    QTRY_VERIFY(rowCheck->isVisible());
    const QPointF checkCenter = rowCheck->mapToItem(
        window.contentItem(), QPointF(rowCheck->width() / 2, rowCheck->height() / 2));
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, checkCenter.toPoint());
    QTRY_COMPARE(c->selectedCount(), 1);
    QTRY_VERIFY(rowCheck->property("checked").toBool());
    c->selectVisible(false);
    QCOMPARE(c->selectedCount(), 0);
    QTRY_VERIFY(!rowCheck->property("checked").toBool());
    c->selectVisible(true);
    QTRY_COMPARE(c->selectedCount(), 1);
    QTRY_VERIFY(rowCheck->property("checked").toBool());
    c->selectVisible(false);
    QCOMPARE(c->selectedCount(), 0);

    // 上送的测试位开关是会话级选项：控制器属性驱动勾选框，真实点击回写控制器。
    auto *testFlag = page->findChild<QObject *>("chk_104srv_testflag"); QVERIFY(testFlag);
    auto *testFlagItem = qobject_cast<QQuickItem *>(testFlag); QVERIFY(testFlagItem);
    QVERIFY(!c->testSubmission());
    QVERIFY(!testFlag->property("checked").toBool());
    c->setTestSubmission(true);
    QTRY_VERIFY(testFlag->property("checked").toBool());
    const QPointF flagCenter = testFlagItem->mapToItem(
        window.contentItem(), QPointF(testFlagItem->width() / 2, testFlagItem->height() / 2));
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, flagCenter.toPoint());
    QTRY_VERIFY(!c->testSubmission());
    QTRY_VERIFY(!testFlag->property("checked").toBool());

    // 双击/右键进入赋值弹窗：上下文取自命中行；不勾选“立即上送”时只更新总召数据源。
    auto *assignDialog = page->findChild<QObject *>("dlg_104srv_assign"); QVERIFY(assignDialog);
    auto *rowDelegate = rowCheck->parentItem()->parentItem(); QVERIFY(rowDelegate);
    const int rowIoa = rowDelegate->property("ioa").toInt();
    QVERIFY(rowIoa > 0);
    QVariant assigned;
    QVERIFY(QMetaObject::invokeMethod(assignDialog, "openForPoint",
                                      Q_RETURN_ARG(QVariant, assigned),
                                      Q_ARG(QVariant, QVariant::fromValue(rowDelegate))));
    QVERIFY(assigned.toBool());
    QTRY_VERIFY(assignDialog->property("visible").toBool());
    QCOMPARE(assignDialog->property("pointIoa").toInt(), rowIoa);
    auto *assignValue = page->findChild<QObject *>("cbb_104srv_assign_value"); QVERIFY(assignValue);
    auto *assignSpontaneous = page->findChild<QObject *>("chk_104srv_assign_spontaneous");
    QVERIFY(assignSpontaneous);
    auto *assignApply = page->findChild<QObject *>("btn_104srv_assign_apply"); QVERIFY(assignApply);
    assignValue->setProperty("currentIndex", 1);        // 合
    assignSpontaneous->setProperty("checked", false);   // 只更新总召数据源
    QVERIFY(QMetaObject::invokeMethod(assignApply, "clicked"));
    QTRY_VERIFY(!assignDialog->property("visible").toBool());
    auto *points = c->pointModel();
    QModelIndex assignedRow;
    for (int row = 0; row < points->rowCount(); ++row) {
        const QModelIndex index = points->index(row, 0);
        if (index.data(Iec104ServerPointModel::IoaRole).toInt() == rowIoa)
            assignedRow = index;
    }
    QVERIFY(assignedRow.isValid());
    QTRY_COMPARE(assignedRow.data(Iec104ServerPointModel::ValueRole).toString(),
                 QStringLiteral("合"));

    c->filterPoints(3);
    QTRY_VERIFY(findItem(QStringLiteral("chk_104srv_pointselect"))
        && findItem(QStringLiteral("chk_104srv_pointselect"))->parentItem()->parentItem()
               ->property("ioa").toInt() == 901);
    auto *controlCheck = findItem(QStringLiteral("chk_104srv_pointselect"));
    auto *controlRow = controlCheck->parentItem()->parentItem();
    QVERIFY(QMetaObject::invokeMethod(assignDialog, "openForPoint",
                                      Q_RETURN_ARG(QVariant, assigned),
                                      Q_ARG(QVariant, QVariant::fromValue(controlRow))));
    QVERIFY(assigned.toBool());
    auto *chooseFeedback = page->findChild<QObject *>("btn_104srv_feedback_choose");
    auto *searchFeedback = page->findChild<QObject *>("le_104srv_feedback_search");
    auto *saveFeedback = page->findChild<QObject *>("btn_104srv_feedback_save");
    QVERIFY(chooseFeedback && searchFeedback && saveFeedback);
    QVERIFY(QMetaObject::invokeMethod(chooseFeedback, "clicked"));
    QVERIFY(searchFeedback->setProperty("text", QStringLiteral("900")));
    QTRY_COMPARE(c->feedbackPointModel()->rowCount(), 1);
    auto *feedbackList = page->findChild<QQuickItem *>("lsv_104srv_feedback_points");
    QVERIFY(feedbackList);
    const auto findFeedbackCandidate = [feedbackList]() -> QQuickItem * {
        QList<QQuickItem *> pending = feedbackList->childItems();
        while (!pending.isEmpty()) {
            auto *child = pending.takeFirst();
            if (child->objectName() == QStringLiteral("btn_104srv_feedback_candidate"))
                return child;
            pending.append(child->childItems());
        }
        return nullptr;
    };
    QQuickItem *candidate = nullptr;
    QTRY_VERIFY((candidate = findFeedbackCandidate()));
    QVERIFY(QMetaObject::invokeMethod(candidate, "clicked"));
    QVERIFY(QMetaObject::invokeMethod(saveFeedback, "clicked"));
    QCOMPARE(c->feedbackMapping(901).value(QStringLiteral("ioa")).toInt(), 900);
    auto *cancelAssign = page->findChild<QObject *>("btn_104srv_assign_cancel");
    QVERIFY(cancelAssign);
    QVERIFY(QMetaObject::invokeMethod(cancelAssign, "clicked"));
    c->filterPoints(0);

    QVERIFY(!page->findChild<QObject *>("btn_104srv_add"));
    QVERIFY(!page->findChild<QObject *>("btn_104srv_edit"));
    QVERIFY(!page->findChild<QObject *>("btn_104srv_control_add"));
    QVERIFY(!page->findChild<QObject *>("btn_104srv_control_edit"));
    QVERIFY(!page->findChild<QObject *>("tab_104srv_data"));
    QVERIFY(!page->findChild<QObject *>("lsv_104srv_controls"));
    QVERIFY(!page->findChild<QObject *>("le_104srv_point_ioa"));
    auto *commandDrawer = page->findChild<QObject *>("drawer_104_server_command");
    QVERIFY(commandDrawer);
    Iec104Client commandClient;
    commandClient.connectTo(QStringLiteral("127.0.0.1"), port->property("text").toString().toInt());
    QTRY_VERIFY(commandClient.isConnected());
    QTRY_VERIFY(c->activeClientCount() > 0);
    QTRY_VERIFY(page->property("connectionPanelCollapsed").toBool());
    QTRY_VERIFY(connectionPanel->width() < expandedPanelWidth);
    auto *compactStop = page->findChild<QObject *>("btn_104srv_connection_compact_action");
    auto *expandButton = page->findChild<QObject *>("btn_104srv_connection_expand");
    auto *collapseButton = page->findChild<QObject *>("btn_104srv_connection_collapse");
    QVERIFY(compactStop);
    QVERIFY(expandButton);
    QVERIFY(collapseButton);
    QCOMPARE(expandButton->property("text").toString(), QString());
    QCOMPARE(collapseButton->property("text").toString(), QString());
    QVERIFY(compactStop->property("visible").toBool());
    QCOMPARE(compactStop->property("text").toString(), QStringLiteral("停止监听"));
    auto *stopDialog = page->findChild<QObject *>("dlg_104srv_stop");
    QVERIFY(stopDialog);
    QVERIFY(QMetaObject::invokeMethod(compactStop, "clicked"));
    QTRY_VERIFY(stopDialog->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(stopDialog, "close"));
    QVERIFY(c->running());
    QVERIFY(QMetaObject::invokeMethod(expandButton, "clicked"));
    QTRY_VERIFY(!page->property("connectionPanelCollapsed").toBool());
    QTRY_VERIFY(connectionPanel->width() >= expandedPanelWidth);
    Iec104Client secondClient;
    secondClient.connectTo(QStringLiteral("127.0.0.1"), port->property("text").toString().toInt());
    QTRY_VERIFY(secondClient.isConnected());
    QTRY_VERIFY(c->activeClientCount() > 1);
    QVERIFY(!page->property("connectionPanelCollapsed").toBool());
    secondClient.disconnect();
    QTRY_COMPARE(c->activeClientCount(), 1);
    QVERIFY(commandClient.sendRemoteSelect(901, true));
    QTRY_VERIFY(c->commandVisible());
    QTRY_VERIFY(commandDrawer->property("shown").toBool());
    QTRY_VERIFY_WITH_TIMEOUT(!commandClient.isCommandBusy(), 5000);
    QVERIFY(commandClient.sendRemoteExecute(901, true));
    QTRY_VERIFY_WITH_TIMEOUT(c->commandApplied(), 5000);
    const QString completedCorrelation = c->commandCorrelationId();
    // 上一条执行命令的确认可能仍在回到客户端的路上：等待命令通道空闲再发新命令。
    QTRY_VERIFY(!commandClient.isCommandBusy());
    QVERIFY(commandClient.sendRemoteSelect(901, false));
    QTRY_VERIFY_WITH_TIMEOUT(c->commandCorrelationId() != completedCorrelation, 5000);
    QTest::qWait(1700);
    QVERIFY(commandDrawer->property("shown").toBool());
    QVERIFY(!page->property("connectionPanelCollapsed").toBool());
    const QString screenshot = qEnvironmentVariable("POWERCOMMTOOLS_TEST_SCREENSHOT");
    if (!screenshot.isEmpty()) {
        QTest::qWait(250);
        QVERIFY(window.grabWindow().save(screenshot));
    }
    QVERIFY(QMetaObject::invokeMethod(collapseButton, "clicked"));
    QTRY_VERIFY(page->property("connectionPanelCollapsed").toBool());
    c->stop(); QTRY_VERIFY(!c->busy());
    QTRY_VERIFY(!page->property("connectionPanelCollapsed").toBool());
    commandClient.disconnect();
    QCoreApplication::processEvents();
    QVERIFY2(warnings.isEmpty(), "QML emitted warnings while loading or operating the server page");
}

void Iec104ServerControllerTest::triageBusinessEvidenceTracksActiveSessions()
{
    Iec104ServerController controller;
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(importPoints(controller, writePointTable(
        dir, QByteArrayLiteral("ioa,name,type\n1001,breaker,YX\n"))));
    const QString port = freePort();
    QVERIFY(!port.isEmpty());
    QVERIFY(startServer(controller, "127.0.0.1", port, "1", "2"));
    QTRY_VERIFY(controller.running());
    auto *core = controller.findChild<PowerComm::Iec104::Iec104Server *>();
    QVERIFY(core);
    core->sessionOpened(7, QStringLiteral("peer-7"));
    core->sessionOpened(9, QStringLiteral("peer-9"));
    core->sessionActiveChanged(7, true);
    core->sessionActiveChanged(9, true);
    auto evidence = controller.triage().value(QStringLiteral("sessionEvidence")).toList();
    QCOMPARE(evidence.size(), 2);
    QCOMPARE(evidence.at(0).toMap().value(QStringLiteral("endpoint")).toString(), QStringLiteral("peer-7"));
    QVERIFY(evidence.at(0).toMap().value(QStringLiteral("active")).toBool());
    QVERIFY(!evidence.at(0).toMap().value(QStringLiteral("businessDataObserved")).toBool());

    PowerComm::Iec104::FrameObservation observation;
    observation.sent = true;
    observation.sessionId = 7;
    observation.rawBytes = QByteArray::fromHex("68040b000000"); // STARTDT 确认
    observation.description = PowerComm::Iec104::describeFrame(observation.rawBytes);
    core->frameObservedDetailed(observation);
    QCOMPARE(controller.triageSceneKey(), QStringLiteral("no-upload"));

    observation.rawBytes = QByteArray::fromHex("680e00000000010103000100e9030001");
    observation.description = PowerComm::Iec104::describeFrame(observation.rawBytes);
    QCOMPARE(observation.description.parseState, PowerComm::Iec104::FrameParseState::Parsed);
    observation.sessionId = 99; // 未知会话不能影响活动会话结论。
    core->frameObservedDetailed(observation);
    QCOMPARE(controller.triageSceneKey(), QStringLiteral("no-upload"));
    observation.sessionId = 7;
    observation.sent = false; // 接收帧不是本端业务数据发送。
    core->frameObservedDetailed(observation);
    QCOMPARE(controller.triageSceneKey(), QStringLiteral("no-upload"));
    observation.sent = true;
    core->frameObservedDetailed(observation);
    QCOMPARE(controller.triageSceneKey(), QStringLiteral("healthy"));
    evidence = controller.triage().value(QStringLiteral("sessionEvidence")).toList();
    QVERIFY(evidence.at(0).toMap().value(QStringLiteral("businessDataObserved")).toBool());
    QVERIFY(!evidence.at(1).toMap().value(QStringLiteral("businessDataObserved")).toBool());
    QVERIFY(controller.triage().value(QStringLiteral("reason")).toString().contains(QStringLiteral("1")));
    core->sessionClosed(7);
    QCOMPARE(controller.triageSceneKey(), QStringLiteral("no-upload"));
    core->sessionOpened(7, QStringLiteral("new-peer"));
    core->sessionActiveChanged(7, true);
    QCOMPARE(controller.triageSceneKey(), QStringLiteral("no-upload"));
    core->frameObservedDetailed(observation);
    QCOMPARE(controller.triageSceneKey(), QStringLiteral("healthy"));
    core->sessionActiveChanged(7, false);
    evidence = controller.triage().value(QStringLiteral("sessionEvidence")).toList();
    QVERIFY(!evidence.at(1).toMap().value(QStringLiteral("active")).toBool());
    QVERIFY(!evidence.at(1).toMap().value(QStringLiteral("businessDataObserved")).toBool());
    core->sessionActiveChanged(7, true);
    QCOMPARE(controller.triageSceneKey(), QStringLiteral("no-upload"));
}

void Iec104ServerControllerTest::triageViewMatchesServerState()
{
    // 服务端排查浮层同样"先给结论、日志保持可见"，且手动查看必须改口。
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(&engine, QUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/IEC104/Iec104ServerPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));

    auto *controller = page->findChild<Iec104ServerController *>();
    QVERIFY(controller);
    auto *logPanel = page->findChild<QObject *>(QStringLiteral("pnl_104srv_log"));
    auto *workspace = page->findChild<QObject *>(QStringLiteral("pnl_104srv_workspace"));
    auto *triage = page->findChild<QObject *>(QStringLiteral("pnl_104_triage"));
    auto *triagePopup = page->findChild<QObject *>(QStringLiteral("dlg_104_triage"));
    auto *expandButton = page->findChild<QObject *>(QStringLiteral("btn_communicationlog_maximize"));
    auto *triageButton = page->findChild<QObject *>(QStringLiteral("btn_communicationlog_triage"));
    auto *modeLabel = page->findChild<QObject *>(QStringLiteral("lbl_104_triage_mode"));
    auto *headlineLabel = page->findChild<QObject *>(QStringLiteral("lbl_104_triage_headline"));
    QVERIFY(logPanel);
    QVERIFY(workspace);
    QVERIFY(triage);
    QVERIFY(triagePopup);
    QVERIFY(expandButton);
    QVERIFY(triageButton);
    QVERIFY(modeLabel);
    QVERIFY(headlineLabel);

    QQuickWindow window;
    window.resize(1200, 720);
    auto *item = qobject_cast<QQuickItem *>(page.data());
    QVERIFY(item);
    item->setParentItem(window.contentItem());
    item->setSize(QSizeF(1200, 720));
    window.show();

    QVERIFY(logPanel->property("visible").toBool());
    QVERIFY(!triagePopup->property("visible").toBool());

    // 全屏日志先打开，再点问题排查：必须强制退出全屏，日志留在底部供对照。
    QVERIFY(QMetaObject::invokeMethod(expandButton, "clicked"));
    QTRY_VERIFY(logPanel->property("expanded").toBool());
    QVERIFY(QMetaObject::invokeMethod(triageButton, "clicked"));
    QTRY_VERIFY(triagePopup->property("visible").toBool());
    QTRY_VERIFY(!logPanel->property("expanded").toBool());
    QVERIFY(logPanel->property("visible").toBool());
    QVERIFY(workspace->property("visible").toBool());
    // 未启动监听时必须落到"未启动"结论，而不是"未发现异常"。
    QCOMPARE(controller->triageSceneKey(), QStringLiteral("idle"));
    QCOMPARE(headlineLabel->property("text").toString(),
             controller->triage().value(QStringLiteral("headline")).toString());

    auto *core = controller->findChild<PowerComm::Iec104::Iec104Server *>();
    QVERIFY(core);
    // Repeater 委托的可视父项由 Qt Quick 管理，并不保证出现在 QObject 子树中。
    const auto findTriageItem = [triage](const QString &name) -> QQuickItem * {
        QList<QQuickItem *> pending{qobject_cast<QQuickItem *>(triage)};
        while (!pending.isEmpty()) {
            QQuickItem *candidate = pending.takeFirst();
            if (!candidate)
                continue;
            if (candidate->objectName() == name)
                return candidate;
            pending.append(candidate->childItems());
        }
        return nullptr;
    };
    core->sessionOpened(77, QStringLiteral("192.0.2.1:2404"));
    core->sessionActiveChanged(77, true);
    QTRY_VERIFY(findTriageItem(QStringLiteral("lbl_104_triage_session_77")));
    const auto *sessionLabel = findTriageItem(QStringLiteral("lbl_104_triage_session_77"));
    QVERIFY(sessionLabel->isVisible());
    QVERIFY(sessionLabel->property("text").toString().contains(QStringLiteral("192.0.2.1:2404")));
    core->sessionClosed(77);
    QTRY_VERIFY(!findTriageItem(QStringLiteral("lbl_104_triage_session_77")));

    triage->setProperty("manualKey", QStringLiteral("no-session"));
    QTRY_COMPARE(modeLabel->property("text").toString(), QStringLiteral("手动查看"));
    triage->setProperty("manualVerdict", QVariantMap{
        {QStringLiteral("applicability"), QStringLiteral("insufficient")},
        {QStringLiteral("severity"), QStringLiteral("ok")}});
    QTRY_VERIFY(triage->property("verdictCaution").toBool());
    triage->setProperty("manualKey", QString());
    QTRY_COMPARE(modeLabel->property("text").toString(), QStringLiteral("自动判定"));

    QCOMPARE(warnings.count(), 0);
    item->setParentItem(nullptr);
}

void Iec104ServerControllerTest::loadsAndOperatesConformancePage()
{
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(
        &engine,
        QUrl("qrc:/qt/qml/PowerComm/IEC104/Iec104ServerConformancePage.qml"));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));

    QQuickWindow window;
    window.resize(1360, 860);
    auto *item = qobject_cast<QQuickItem *>(page.get());
    QVERIFY(item);
    item->setParentItem(window.contentItem());
    item->setSize(QSizeF(1360, 860));
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const auto findVisualItem = [](QQuickItem *rootItem, const QString &objectName) {
        QList<QQuickItem *> pending{rootItem};
        while (!pending.isEmpty()) {
            QQuickItem *candidate = pending.takeLast();
            if (candidate->objectName() == objectName) return candidate;
            pending.append(candidate->childItems());
        }
        return static_cast<QQuickItem *>(nullptr);
    };

    auto *controller = page->findChild<Iec104ServerController *>();
    QVERIFY(controller);
    auto *address = page->findChild<QObject *>("le_104test_address");
    auto *port = page->findChild<QObject *>("le_104test_port");
    auto *listen = page->findChild<QObject *>("btn_104test_listen");
    auto *submit = page->findChild<QObject *>("btn_104test_submit");
    auto *dataEditor = page->findChild<QObject *>("ctl_104test_data_editor");
    auto *ioa = page->findChild<QObject *>("le_104test_ioa");
    auto *feedbackIoa = page->findChild<QObject *>("le_104test_feedback_ioa");
    auto *ioaHex = page->findChild<QObject *>("btn_104test_ioa_hex");
    auto *ioaDecimal = page->findChild<QObject *>("btn_104test_ioa_decimal");
    auto *ioaRestore = page->findChild<QObject *>("btn_104test_ioa_restore");
    auto *sequence = page->findChild<QObject *>("cmb_104test_sq");
    auto *sequenceHelp = page->findChild<QObject *>("lbl_104test_sq_help");
    auto *statusValue = page->findChild<QObject *>("cmb_104test_status_value");
    auto *measurementValue = page->findChild<QObject *>("le_104test_measurement_value");
    auto *objectCount = page->findChild<QObject *>("spb_104test_count");
    auto *commandMode = page->findChild<QObject *>("cmb_104test_command_mode");
    auto *commandQualifier = page->findChild<QObject *>("spb_104test_command_qualifier");
    auto *capabilitySearch = page->findChild<QObject *>("le_104test_capability_search");
    auto *overflow = page->findChild<QObject *>("chk_104test_overflow");
    auto *log = page->findChild<QObject *>("pnl_104test_communicationlog");
    auto *commandDrawer = page->findChild<QObject *>("drawer_104_server_command");
    auto *feedbackPanel = page->findChild<QObject *>("pnl_104test_feedback");
    auto *feedbackValue = page->findChild<QObject *>("lbl_104test_feedback_value");
    auto *relatedFramesButton = page->findChild<QObject *>("btn_104test_related_frames");
    auto *matrixButton = page->findChild<QObject *>("btn_104test_matrix");
    auto *verdictLabel = page->findChild<QObject *>("lbl_104test_verdict");
    auto *exportButton = page->findChild<QObject *>("btn_104test_export_evidence");
    auto *linkFaultPanel = page->findChild<QObject *>("pnl_104test_link_fault");
    auto *beforeStartButton = page->findChild<QObject *>("btn_104test_link_before_start");
    auto *reconnectButton = page->findChild<QObject *>("btn_104test_link_reconnect");
    auto *linkTimeout = page->findChild<QObject *>("spb_104test_link_timeout");
    QVERIFY(address);
    QVERIFY(port);
    QVERIFY(listen);
    QVERIFY(submit);
    QVERIFY(dataEditor);
    QVERIFY(ioa);
    QVERIFY(feedbackIoa);
    QVERIFY(ioaHex);
    QVERIFY(ioaDecimal);
    QVERIFY(ioaRestore);
    QVERIFY(sequence);
    QVERIFY(sequenceHelp);
    QVERIFY(statusValue);
    QVERIFY(measurementValue);
    QVERIFY(objectCount);
    QVERIFY(commandMode);
    QVERIFY(commandQualifier);
    QVERIFY(capabilitySearch);
    QVERIFY(overflow);
    QVERIFY(log);
    QVERIFY(commandDrawer);
    QVERIFY(feedbackPanel);
    QVERIFY(feedbackValue);
    QVERIFY(relatedFramesButton);
    QVERIFY(matrixButton);
    QVERIFY(verdictLabel);
    QVERIFY(exportButton);
    QVERIFY(linkFaultPanel);
    QVERIFY(beforeStartButton);
    QVERIFY(reconnectButton);
    QVERIFY(linkTimeout);
    QCOMPARE(linkTimeout->property("value").toInt(), 10);
    QVERIFY(!beforeStartButton->property("enabled").toBool());
    QVERIFY(!reconnectButton->property("enabled").toBool());
    QCOMPARE(controller->conformanceMatrix()->cases().size(), 47);
    QVERIFY(verdictLabel->property("text").toString().contains(QStringLiteral("未运行")));
    QVERIFY(!exportButton->property("enabled").toBool());
    QCOMPARE(ioa->property("text").toString(), QStringLiteral("000001"));
    QCOMPARE(dataEditor->property("ioaValue").toInt(), 1);
    QVERIFY(dataEditor->property("ioaValid").toBool());
    QTRY_VERIFY(sequence->property("width").toReal() <= 180.0);
    QTRY_VERIFY(statusValue->property("width").toReal() <= 180.0);
    QTRY_VERIFY(objectCount->property("width").toReal() <= 180.0);
    QVERIFY(sequence->property("height").toReal() <= 31.0);
    QVERIFY(statusValue->property("height").toReal() <= 31.0);
    QVERIFY(objectCount->property("height").toReal() <= 31.0);
    QCOMPARE(ioaRestore->property("text").toString(), QStringLiteral("恢复默认"));
    QCOMPARE(sequence->property("currentText").toString(),
             QStringLiteral("0 · 每个对象携带 IOA"));
    QVERIFY(sequenceHelp->property("text").toString().contains(
        QStringLiteral("单对象时")));
    sequence->setProperty("currentIndex", 1);
    QCOMPARE(sequence->property("currentText").toString(),
             QStringLiteral("1 · 后续地址连续递增"));
    objectCount->setProperty("value", 2);
    QTRY_VERIFY(sequenceHelp->property("text").toString().contains(
        QStringLiteral("仅首个对象携带 IOA")));
    sequence->setProperty("currentIndex", 0);
    QTRY_VERIFY(sequenceHelp->property("text").toString().contains(
        QStringLiteral("每个对象携带完整 IOA")));
    objectCount->setProperty("value", 1);
    const QString normalScreenshot = qEnvironmentVariable(
        "POWERCOMMTOOLS_TEST_CONFORMANCE_NORMAL_SCREENSHOT");
    if (!normalScreenshot.isEmpty()) {
        QTest::qWait(250);
        QVERIFY(window.grabWindow().save(normalScreenshot));
    }

    // IOA 编辑器切换进制时必须保持数值不变，并在连续地址越过 24 位
    // 上限时阻止监听；恢复默认地址后回到当前类型推荐的十六进制值。
    QVERIFY(QMetaObject::invokeMethod(ioaDecimal, "click"));
    QTRY_VERIFY(!dataEditor->property("ioaHex").toBool());
    QCOMPARE(ioa->property("text").toString(), QStringLiteral("1"));
    ioa->setProperty("text", QStringLiteral("1001"));
    QCOMPARE(dataEditor->property("ioaValue").toInt(), 1001);
    QVERIFY(QMetaObject::invokeMethod(ioaHex, "click"));
    QTRY_VERIFY(dataEditor->property("ioaHex").toBool());
    QCOMPARE(ioa->property("text").toString(), QStringLiteral("0003E9"));
    QVERIFY(QMetaObject::invokeMethod(ioaDecimal, "click"));
    ioa->setProperty("text", QStringLiteral("16777215"));
    objectCount->setProperty("value", 2);
    QVERIFY(!dataEditor->property("ioaValid").toBool());
    QVERIFY(!listen->property("enabled").toBool());
    objectCount->setProperty("value", 1);
    QVERIFY(QMetaObject::invokeMethod(ioaRestore, "click"));
    QTRY_VERIFY(dataEditor->property("ioaHex").toBool());
    QCOMPARE(ioa->property("text").toString(), QStringLiteral("000001"));
    QVERIFY(dataEditor->property("ioaValid").toBool());

    // 45 项目录按现场语义分组，默认展开当前选择所在分组；搜索必须保留
    // 匹配项的父分组并自动展开，避免折叠状态隐藏搜索结果。
    for (const QString &group : {QStringLiteral("signalling"),
                                 QStringLiteral("measurement"),
                                 QStringLiteral("state"),
                                 QStringLiteral("counter"),
                                 QStringLiteral("control"),
                                 QStringLiteral("system"),
                                 QStringLiteral("parameter"),
                                 QStringLiteral("file")}) {
        QTRY_VERIFY2(findVisualItem(
                         item, QStringLiteral("btn_104test_group_") + group),
                     qPrintable(group));
    }
    QTRY_VERIFY(findVisualItem(item, QStringLiteral("btn_104test_type_1")));
    QVERIFY(!findVisualItem(item, QStringLiteral("btn_104test_type_9")));
    page->setProperty("selectedTypeId", 9);
    QTRY_VERIFY(findVisualItem(item, QStringLiteral("btn_104test_type_9")));
    capabilitySearch->setProperty("text", QStringLiteral("遥信"));
    QTRY_VERIFY(findVisualItem(item, QStringLiteral("btn_104test_type_1")));
    capabilitySearch->setProperty("text", QStringLiteral("文件目录"));
    QTRY_VERIFY(findVisualItem(item, QStringLiteral("btn_104test_type_126")));
    capabilitySearch->setProperty("text", QString());

    page->setProperty("selectedTypeId", 45);
    QTRY_VERIFY(findVisualItem(item, QStringLiteral("btn_104test_type_45")));
    QTRY_VERIFY(findVisualItem(item, QStringLiteral("btn_104test_type_46")));
    QTRY_VERIFY(findVisualItem(item, QStringLiteral("btn_104test_type_64")));
    QTRY_COMPARE(ioa->property("text").toString(), QStringLiteral("006001"));
    QTRY_COMPARE(feedbackIoa->property("text").toString(), QStringLiteral("000001"));
    QVERIFY(dataEditor->property("command").toBool());
    QVERIFY(dataEditor->property("feedbackIoaValid").toBool());
    QVERIFY(feedbackPanel->property("visible").toBool());
    QCOMPARE(feedbackValue->property("text").toString(), QStringLiteral("分"));
    QVERIFY(!sequence->property("visible").toBool());
    QVERIFY(!objectCount->property("visible").toBool());
    QVERIFY(commandMode->property("visible").toBool());
    QVERIFY(commandQualifier->property("visible").toBool());
    QCOMPARE(ioaRestore->property("text").toString(), QStringLiteral("恢复默认"));
    QVERIFY(QMetaObject::invokeMethod(ioaDecimal, "click"));
    ioa->setProperty("text", QStringLiteral("24580"));
    feedbackIoa->setProperty("text", QStringLiteral("000002"));
    statusValue->setProperty("currentIndex", 1);
    QVERIFY(QMetaObject::invokeMethod(ioaRestore, "click"));
    QTRY_VERIFY(dataEditor->property("ioaHex").toBool());
    QCOMPARE(ioa->property("text").toString(), QStringLiteral("006001"));
    QCOMPARE(feedbackIoa->property("text").toString(), QStringLiteral("000001"));
    QCOMPARE(statusValue->property("currentIndex").toInt(), 0);
    feedbackIoa->setProperty("text", QStringLiteral("006001"));
    QVERIFY(!dataEditor->property("feedbackIoaValid").toBool());
    QVERIFY(!listen->property("enabled").toBool());
    feedbackIoa->setProperty("text", QStringLiteral("000001"));
    QVERIFY(dataEditor->property("feedbackIoaValid").toBool());
    page->setProperty("selectedTypeId", 50);
    QTRY_VERIFY(findVisualItem(item, QStringLiteral("btn_104test_type_50")));
    QTRY_COMPARE(ioa->property("text").toString(), QStringLiteral("006201"));
    QTRY_COMPARE(feedbackIoa->property("text").toString(), QStringLiteral("004001"));
    QVERIFY(dataEditor->property("command").toBool());
    ioa->setProperty("text", QStringLiteral("006202"));
    feedbackIoa->setProperty("text", QStringLiteral("004002"));
    measurementValue->setProperty("text", QStringLiteral("12.5"));
    QVERIFY(QMetaObject::invokeMethod(ioaRestore, "click"));
    QCOMPARE(ioa->property("text").toString(), QStringLiteral("006201"));
    QCOMPARE(feedbackIoa->property("text").toString(), QStringLiteral("004001"));
    QCOMPARE(measurementValue->property("text").toString(), QStringLiteral("0"));
    page->setProperty("selectedTypeId", 1);

    const QString testPort = freePort();
    QVERIFY(!testPort.isEmpty());
    address->setProperty("text", QStringLiteral("127.0.0.1"));
    port->setProperty("text", testPort);
    QVERIFY(QMetaObject::invokeMethod(page.get(), "startListening"));
    QTRY_VERIFY(controller->running());
    QCOMPARE(controller->pointCount(), 1);
    QVERIFY(page->property("listenExpanded").toBool());

    Iec104Client client;
    QSignalSpy samples(&client, &Iec104Client::pointSampleReceived);
    QSignalSpy frames(&client, &Iec104Client::frameReceived);
    client.connectTo(QStringLiteral("127.0.0.1"), testPort.toInt());
    QTRY_VERIFY(client.isConnected());
    QTRY_COMPARE(controller->activeClientCount(), 1);
    QTRY_VERIFY(!page->property("listenExpanded").toBool());

    QVERIFY(submit->property("enabled").toBool());
    QVERIFY(QMetaObject::invokeMethod(page.get(), "submitTestData"));
    QTRY_VERIFY(!samples.isEmpty());
    const auto sample = qvariant_cast<PowerComm::Iec104::PointSample>(
        samples.constLast().at(0));
    QCOMPARE(sample.ioa, quint32(1));
    QCOMPARE(sample.typeId,
             PowerComm::Iec104::toValue(PowerComm::Iec104::TypeId::SinglePoint));
    QVERIFY(sample.value.toBool());
    QVERIFY(page->property("submitted").toBool());
    QTRY_COMPARE(controller->conformanceMatrix()->caseFor(1).value(QStringLiteral("status")).toString(),
                 QStringLiteral("local_pass"));

    // 规约测试页沿用 PowerComm104 的十六进制 IOA 表示。短浮点默认地址
    // 0x004001 必须按十六进制解析为 16385，不能误发到十进制 4001。
    page->setProperty("selectedTypeId", 13);
    QTRY_COMPARE(ioa->property("text").toString(), QStringLiteral("004001"));
    const int singlePointSampleCount = samples.size();
    QVERIFY(QMetaObject::invokeMethod(page.get(), "submitTestData"));
    QTRY_VERIFY(samples.size() > singlePointSampleCount);
    const auto measurementSample = qvariant_cast<PowerComm::Iec104::PointSample>(
        samples.constLast().at(0));
    QCOMPARE(measurementSample.ioa, quint32(0x4001));
    QCOMPARE(measurementSample.typeId,
             PowerComm::Iec104::toValue(
                 PowerComm::Iec104::TypeId::ShortFloatMeasured));
    QCOMPARE(measurementSample.value.toFloat(), 112.5f);

    const QList<quint8> remainingTypes{3, 9, 11, 30, 31};
    for (quint8 typeId : remainingTypes) {
        page->setProperty("selectedTypeId", typeId);
        const int previousSampleCount = samples.size();
        QVERIFY(QMetaObject::invokeMethod(page.get(), "submitTestData"));
        QTRY_VERIFY(samples.size() > previousSampleCount);
        const auto submittedSample = qvariant_cast<PowerComm::Iec104::PointSample>(
            samples.constLast().at(0));
        QCOMPARE(submittedSample.typeId, typeId);
        if (typeId == 3 || typeId == 31)
            QCOMPARE(submittedSample.doublePoint, quint8(2));
        if (typeId == 9)
            QCOMPARE(submittedSample.measurement, 0.5);
        if (typeId == 11)
            QCOMPARE(submittedSample.measurement, 100.0);
        if (typeId == 30 || typeId == 31)
            QVERIFY(submittedSample.timestamp.date.isValid());
    }

    // OV 只适用于编辑器明确支持的类型；切换到隐藏 OV 的 Type 20 后，
    // 之前勾选的状态不得继续污染协议品质码。
    page->setProperty("selectedTypeId", 13);
    QTRY_VERIFY(overflow->property("visible").toBool());
    overflow->setProperty("checked", true);
    page->setProperty("selectedTypeId", 20);
    QTRY_VERIFY(!overflow->property("visible").toBool());
    frames.clear();
    QVERIFY(QMetaObject::invokeMethod(page.get(), "submitTestData"));
    const auto packedStatusQuality = [&]() -> int {
        for (const auto &args : frames) {
            const QByteArray frame = args[0].toByteArray();
            if (frame.size() > 19 && quint8(frame[6])
                    == PowerComm::Iec104::toValue(PowerComm::Iec104::TypeId::PackedStatus))
                return quint8(frame[19]);
        }
        return -1;
    };
    QTRY_COMPARE(packedStatusQuality(), 0);

    page->setProperty("listenExpanded", true);
    QTRY_VERIFY(page->property("listenExpanded").toBool());
    client.disconnect();
    controller->stop();
    QTRY_VERIFY(!controller->busy());

    // 遥控目录必须走测试页自己的受检点配置，而不是依赖普通服务端导入点表。
    page->setProperty("selectedTypeId", 45);
    QTRY_COMPARE(ioa->property("text").toString(), QStringLiteral("006001"));
    QTRY_COMPARE(feedbackIoa->property("text").toString(), QStringLiteral("000001"));
    const QString screenshot = qEnvironmentVariable(
        "POWERCOMMTOOLS_TEST_CONFORMANCE_SCREENSHOT");
    if (!screenshot.isEmpty()) {
        QTest::qWait(250);
        QVERIFY(window.grabWindow().save(screenshot));
    }
    const QString commandPort = freePort();
    QVERIFY(!commandPort.isEmpty());
    port->setProperty("text", commandPort);
    QVERIFY(QMetaObject::invokeMethod(page.get(), "startListening"));
    QTRY_VERIFY_WITH_TIMEOUT(controller->running()
                                 || !controller->errorText().isEmpty(), 5000);
    QVERIFY2(controller->running(), qPrintable(controller->errorText()));
    Iec104Client commandClient;
    commandClient.connectTo(QStringLiteral("127.0.0.1"), commandPort.toInt());
    QTRY_VERIFY(commandClient.isConnected());
    QVERIFY(commandClient.sendRemoteControl(0x6001, false));
    QTRY_VERIFY_WITH_TIMEOUT(commandDrawer->property("shown").toBool(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(controller->commandApplied(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(controller->conformanceFeedbackSubmitted(), 5000);
    QTRY_VERIFY(relatedFramesButton->property("visible").toBool());
    QTRY_VERIFY(controller->logController()->eventTotalCount() > 0
                && controller->logController()->frameTotalCount() > 0);
    QVERIFY(QMetaObject::invokeMethod(relatedFramesButton, "clicked"));
    QVERIFY(log->property("eventFollowSuspended").toBool());
    QVERIFY(log->property("frameFollowSuspended").toBool());
    QCOMPARE(controller->logController()->frameViewScope(), QStringLiteral("related"));
    QCOMPARE(controller->logController()->selectedEventCorrelationId(),
             controller->commandCorrelationId());
    QVERIFY(controller->logController()->frameCount() > 0);
    QTRY_COMPARE(controller->conformanceMatrix()->caseFor(45).value(QStringLiteral("status")).toString(),
                 QStringLiteral("local_pass"));
    QCOMPARE(feedbackValue->property("text").toString(), QStringLiteral("分"));
    commandClient.disconnect();
    controller->stop();
    QTRY_VERIFY(!controller->busy());

    // Starting from a system-command page must preserve a configured counter source.
    QVERIFY(controller->applyManualTestData({{"typeId", 15}, {"ioa", 99}, {"value", 42}}, false));
    page->setProperty("selectedTypeId", 101);
    QVERIFY(QMetaObject::invokeMethod(page.get(), "startListening"));
    QTRY_VERIFY(controller->running());
    QCOMPARE(controller->pointModel()->index(0, 0).data(Iec104ServerPointModel::IoaRole).toInt(), 99);
    QCOMPARE(controller->pointCount(), 1);
    controller->stop(); QTRY_VERIFY(!controller->busy());
    QCoreApplication::processEvents();
    QVERIFY2(warnings.isEmpty(),
             "QML emitted warnings while loading or operating the conformance page");
}

void Iec104ServerControllerTest::conformanceLinkFaults()
{
    Iec104ServerController controller;
    QVERIFY(controller.configureConformance());
    const QString port = freePort();
    QVERIFY(!port.isEmpty());
    QVERIFY(startServer(controller, QStringLiteral("127.0.0.1"), port,
                        QStringLiteral("1"), QStringLiteral("1")));
    QTRY_VERIFY(controller.running());
    QVERIFY(!controller.triggerConformanceLinkFault(Iec104ConformanceMatrix::LinkReconnect, 5));

    QTcpSocket beforeStart;
    beforeStart.connectToHost(QHostAddress::LocalHost, port.toUShort());
    QTRY_COMPARE(controller.clientCount(), 1);
    QCOMPARE(controller.activeClientCount(), 0);
    QVERIFY(!controller.triggerConformanceLinkFault(Iec104ConformanceMatrix::LinkBeforeStart, 0));
    QVERIFY(!controller.triggerConformanceLinkFault(Iec104ConformanceMatrix::LinkBeforeStart, 61));
    QVERIFY(controller.triggerConformanceLinkFault(Iec104ConformanceMatrix::LinkBeforeStart, 5));
    QTRY_COMPARE(beforeStart.state(), QAbstractSocket::UnconnectedState);
    QTRY_COMPARE(controller.conformanceMatrix()->caseFor(Iec104ConformanceMatrix::LinkBeforeStart)
                     .value(QStringLiteral("status")).toString(), QStringLiteral("local_pass"));
    QVERIFY(controller.running());

    Iec104ConformancePeer peer;
    peer.socket.connectToHost(QHostAddress::LocalHost, port.toUShort());
    QTRY_VERIFY(peer.active);
    QTRY_COMPARE(controller.activeClientCount(), 1);
    QVERIFY(!controller.triggerConformanceLinkFault(Iec104ConformanceMatrix::LinkBeforeStart, 5));
    QVERIFY(controller.triggerConformanceLinkFault(Iec104ConformanceMatrix::LinkReconnect, 5));
    QTRY_COMPARE(peer.socket.state(), QAbstractSocket::UnconnectedState);
    QTRY_COMPARE(controller.clientCount(), 0);
    Iec104ConformancePeer recovered;
    recovered.socket.connectToHost(QHostAddress::LocalHost, port.toUShort());
    QTRY_VERIFY(recovered.active);
    QTRY_COMPARE(controller.conformanceMatrix()->caseFor(Iec104ConformanceMatrix::LinkReconnect)
                     .value(QStringLiteral("status")).toString(), QStringLiteral("local_pass"));
    QVERIFY(controller.running());

    QTemporaryDir evidence;
    QVERIFY(evidence.isValid());
    QVERIFY(controller.conformanceMatrix()->exportEvidence(QUrl::fromLocalFile(evidence.path())));
    const QStringList folders = QDir(evidence.path()).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    QCOMPARE(folders.size(), 1);
    QFile manifest(QDir(evidence.filePath(folders.first())).filePath(QStringLiteral("manifest.json")));
    QVERIFY(manifest.open(QIODevice::ReadOnly));
    QCOMPARE(QJsonDocument::fromJson(manifest.readAll()).object()
                 .value(QStringLiteral("case")).toObject()
                 .value(QStringLiteral("caseId")).toString(), QStringLiteral("LINK-02"));
    QVERIFY(controller.triggerConformanceLinkFault(Iec104ConformanceMatrix::LinkReconnect, 5));
    controller.stop();
    QTRY_VERIFY(!controller.busy());
    QCOMPARE(controller.conformanceMatrix()->caseFor(Iec104ConformanceMatrix::LinkReconnect)
                 .value(QStringLiteral("status")).toString(), QStringLiteral("incomplete"));
}

void Iec104ServerControllerTest::conformanceDataValidationAndCache()
{
    Iec104ServerController c;
    QVERIFY(!c.configureConformance({}, "1.5", 1));
    QVERIFY(!c.configureConformance({}, "0x1000000", 1));
    QVERIFY(c.configureConformance({}, "0x000001", 1));
    const QString emptyPort = freePort(); QVERIFY(!emptyPort.isEmpty());
    // powercomm104test 是独立规约流程；系统、参数和文件服务不应继承
    // powercomm104 普通服务端“点表非空才可监听”的产品约束。
    QVERIFY(startServer(c, "127.0.0.1", emptyPort, "1", "1"));
    QTRY_VERIFY(c.running());
    QCOMPARE(c.pointCount(), 0);
    c.stop(); QTRY_VERIFY(!c.busy());

    QVariantMap options{{"typeId", 31}, {"ioa", 17}, {"value", 2}, {"quality", 0x10},
                        {"timestamp", "2026-09-21T12:30:01.234"}};
    QVERIFY(c.cacheManualTestEvent(options));
    QCOMPARE(c.cachedTestEventCount(), 1);
    QVERIFY(!c.sendCachedTestEvents());
    QCOMPARE(c.cachedTestEventCount(), 1);
    for (const auto &bad : {QVariantMap{{"ioa", 0}}, QVariantMap{{"ioa", 1.5}},
         QVariantMap{{"count", 128}}, QVariantMap{{"quality", 256}}, QVariantMap{{"value", 4}},
         QVariantMap{{"timestamp", "invalid"}}}) {
        auto invalid = options;
        for (auto it = bad.cbegin(); it != bad.cend(); ++it) invalid[it.key()] = it.value();
        QVERIFY(!c.applyManualTestData(invalid, false));
    }
    QVERIFY(c.configureConformance());
    const QString port = freePort(); QVERIFY(!port.isEmpty());
    QVERIFY(startServer(c, "127.0.0.1", port, "1", "1")); QTRY_VERIFY(c.running());
    Iec104Client client;
    QSignalSpy samples(&client, &Iec104Client::pointSampleReceived);
    QSignalSpy frames(&client, &Iec104Client::frameReceived);
    QSignalSpy submitted(&c, &Iec104ServerController::manualTestSubmissionFinished);
    client.connectTo("127.0.0.1", port.toInt()); QTRY_COMPARE(c.activeClientCount(), 1);
    QVERIFY(c.sendCachedTestEvents());
    QTRY_COMPARE(c.cachedTestEventCount(), 0);
    QTRY_VERIFY(!samples.isEmpty());
    const auto cached = samples.last()[0].value<PowerComm::Iec104::PointSample>();
    QCOMPARE(cached.typeId, quint8(31)); QCOMPARE(cached.doublePoint, quint8(2));
    QCOMPARE(cached.quality, quint8(0x50));
    QCOMPARE(cached.timestamp.time, QTime(12, 30, 1, 234));
    QVERIFY(submitted.last()[0].toBool());
    for (int type : {5, 7, 15, 20, 21, 31}) {
        options["typeId"] = type; options["value"] = type == 21 ? 0.5 : 2.0;
        options["count"] = 2; options["sequence"] = true;
        frames.clear(); const int completions = submitted.size();
        QVERIFY(c.applyManualTestData(options, true));
        QTRY_COMPARE(submitted.size(), completions + 1);
        QVERIFY(submitted.last()[0].toBool());
        const auto matching = [&] {
            for (const auto &args : frames) {
                const QByteArray frame = args[0].toByteArray();
                if (frame.size() > 7 && !(quint8(frame[2]) & 1) && quint8(frame[6]) == type
                    && quint8(frame[7]) == 0x82) return true;
            }
            return false;
        };
        QTRY_VERIFY(matching());
    }
    c.stop(); QTRY_VERIFY(!c.busy());
    options["typeId"] = 30; options["value"] = 1; options["count"] = 1;
    for (int i = 0; i < 1000; ++i) QVERIFY(c.cacheManualTestEvent(options));
    QCOMPARE(c.cachedTestEventCount(), 1000);
    QVERIFY(!c.cacheManualTestEvent(options));
    c.clearCachedTestEvents(); QCOMPARE(c.cachedTestEventCount(), 0);
}

void Iec104ServerControllerTest::conformanceControlAndSetpointCatalog()
{
    using PowerComm::Iec104::PointSample;
    using PowerComm::Iec104::TypeId;

    Iec104ServerController controlController;
    QVERIFY(!controlController.configureConformanceCommand(45, 0x6001, 1, 0));
    QVERIFY(controlController.configureConformance());
    QVERIFY(!controlController.configureConformanceCommand(44, 0x6001, 1, 0));
    QVERIFY(!controlController.configureConformanceCommand(45, 0, 1, 0));
    QVERIFY(!controlController.configureConformanceCommand(45, 0x6001, 0, 0));
    QVERIFY(!controlController.configureConformanceCommand(45, 0x6001, 0x6001, 0));
    QVERIFY(!controlController.configureConformanceCommand(45, 0x6001, 1, 2));

    const QList<QVariantMap> commandFamilies{
        {{"typeId", 45}, {"feedbackTypeId", 1}, {"value", 0.0}, {"qualifier", 31}},
        {{"typeId", 46}, {"feedbackTypeId", 3}, {"value", 2.0}, {"qualifier", 31}},
        {{"typeId", 47}, {"feedbackTypeId", 5}, {"value", -12.0}, {"qualifier", 31}},
        {{"typeId", 48}, {"feedbackTypeId", 9}, {"value", 0.5}, {"qualifier", 127}},
        {{"typeId", 49}, {"feedbackTypeId", 11}, {"value", -123.0}, {"qualifier", 127}},
        {{"typeId", 50}, {"feedbackTypeId", 13}, {"value", 37.25}, {"qualifier", 127}},
        {{"typeId", 51}, {"feedbackTypeId", 7}, {"value", 4294967295.0}, {"qualifier", 0}},
        {{"typeId", 58}, {"feedbackTypeId", 1}, {"value", 1.0}, {"qualifier", 7}},
        {{"typeId", 59}, {"feedbackTypeId", 3}, {"value", 1.0}, {"qualifier", 7}},
        {{"typeId", 60}, {"feedbackTypeId", 5}, {"value", 12.0}, {"qualifier", 7}},
        {{"typeId", 61}, {"feedbackTypeId", 9}, {"value", -0.5}, {"qualifier", 64}},
        {{"typeId", 62}, {"feedbackTypeId", 11}, {"value", 123.0}, {"qualifier", 64}},
        {{"typeId", 63}, {"feedbackTypeId", 13}, {"value", -12.5}, {"qualifier", 64}},
        {{"typeId", 64}, {"feedbackTypeId", 7}, {"value", 305419896.0}, {"qualifier", 0}}
    };
    for (const QVariantMap &family : commandFamilies) {
        QVariantMap commandOptions = family;
        commandOptions.insert(QStringLiteral("ioa"), 0x6000 + family.value("typeId").toInt());
        commandOptions.insert(QStringLiteral("feedbackIoa"), 0x1000 + family.value("typeId").toInt());
        commandOptions.insert(QStringLiteral("requireSelect"), family.value("typeId").toInt() != 51
                              && family.value("typeId").toInt() != 64);
        QVERIFY2(controlController.configureConformanceCommandOptions(commandOptions),
                 qPrintable(controlController.errorText()));
        QCOMPARE(controlController.conformanceFeedbackTypeId(),
                 family.value("feedbackTypeId").toInt());
        QCOMPARE(controlController.conformanceFeedbackValue(), family.value("value").toDouble());
    }
    QVERIFY(controlController.configureConformanceCommand(45, 0x6001, 1, 0));
    QCOMPARE(controlController.pointCount(), 2);
    QVERIFY(controlController.conformanceFeedbackConfigured());
    QVERIFY(!controlController.conformanceFeedbackSubmitted());
    QCOMPARE(controlController.conformanceFeedbackIoa(), 1);
    QCOMPARE(controlController.conformanceFeedbackValue(), 0.0);
    QCOMPARE(controlController.conformanceFeedbackQuality(), 0x80);
    QVERIFY(controlController.conformanceFeedbackUpdatedAt().isEmpty());
    QCOMPARE(controlController.pointModel()->index(0, 0)
                 .data(Iec104ServerPointModel::TypeRole).toInt(),
             Iec104Shared::toValue(Iec104Shared::PointType::Yk));
    QCOMPARE(controlController.pointModel()->index(1, 0)
                 .data(Iec104ServerPointModel::TypeRole).toInt(),
             Iec104Shared::toValue(Iec104Shared::PointType::Yx));

    const QString controlPort = freePort();
    QVERIFY(!controlPort.isEmpty());
    QVERIFY(startServer(controlController, "127.0.0.1", controlPort, "1", "1"));
    QTRY_VERIFY(controlController.running());
    Iec104Client controlClient;
    QSignalSpy controlSamples(&controlClient, &Iec104Client::pointSampleReceived);
    controlClient.connectTo(QStringLiteral("127.0.0.1"), controlPort.toInt());
    QTRY_VERIFY(controlClient.isConnected());
    QVERIFY(controlClient.sendRemoteControl(0x6001, true));
    QTRY_VERIFY_WITH_TIMEOUT(controlController.commandApplied(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(controlController.conformanceFeedbackSubmitted(), 5000);
    QCOMPARE(controlController.conformanceFeedbackValue(), 1.0);
    QCOMPARE(controlController.conformanceFeedbackQuality(), 0);
    QVERIFY(!controlController.conformanceFeedbackUpdatedAt().isEmpty());
    QTRY_VERIFY_WITH_TIMEOUT(!controlSamples.isEmpty(), 5000);
    const auto controlFeedback = qvariant_cast<PointSample>(controlSamples.constLast().at(0));
    QCOMPARE(controlFeedback.typeId, PowerComm::Iec104::toValue(TypeId::SinglePoint));
    QCOMPARE(controlFeedback.ioa, quint32(1));
    QVERIFY(controlFeedback.value.toBool());
    controlClient.disconnect();
    controlController.stop();
    QTRY_VERIFY(!controlController.busy());

    Iec104ServerController setpointController;
    QVERIFY(setpointController.configureConformance());
    QVERIFY(setpointController.configureConformanceCommand(50, 0x6201, 0x4001, -12.5));
    QCOMPARE(setpointController.pointCount(), 2);
    QCOMPARE(setpointController.conformanceFeedbackIoa(), 0x4001);
    QCOMPARE(setpointController.conformanceFeedbackValue(), -12.5);
    QCOMPARE(setpointController.conformanceFeedbackQuality(), 0x80);
    QCOMPARE(setpointController.pointModel()->index(0, 0)
                 .data(Iec104ServerPointModel::TypeRole).toInt(),
             Iec104Shared::toValue(Iec104Shared::PointType::Yt));
    QCOMPARE(setpointController.pointModel()->index(1, 0)
                 .data(Iec104ServerPointModel::TypeRole).toInt(),
             Iec104Shared::toValue(Iec104Shared::PointType::Yc));

    const QString setpointPort = freePort();
    QVERIFY(!setpointPort.isEmpty());
    QVERIFY(startServer(setpointController, "127.0.0.1", setpointPort, "1", "1"));
    QTRY_VERIFY(setpointController.running());
    Iec104Client setpointClient;
    QSignalSpy setpointSamples(&setpointClient, &Iec104Client::pointSampleReceived);
    setpointClient.connectTo(QStringLiteral("127.0.0.1"), setpointPort.toInt());
    QTRY_VERIFY(setpointClient.isConnected());
    QVERIFY(setpointClient.sendSetpoint(0x6201, 37.25f));
    QTRY_VERIFY_WITH_TIMEOUT(setpointController.commandApplied(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(setpointController.conformanceFeedbackSubmitted(), 5000);
    QCOMPARE(setpointController.conformanceFeedbackValue(), 37.25);
    QCOMPARE(setpointController.conformanceFeedbackQuality(), 0);
    QTRY_VERIFY_WITH_TIMEOUT(!setpointSamples.isEmpty(), 5000);
    const auto setpointFeedback = qvariant_cast<PointSample>(setpointSamples.constLast().at(0));
    QCOMPARE(setpointFeedback.typeId,
             PowerComm::Iec104::toValue(TypeId::ShortFloatMeasured));
    QCOMPARE(setpointFeedback.ioa, quint32(0x4001));
    QCOMPARE(setpointFeedback.value.toFloat(), 37.25f);
    setpointClient.disconnect();
    setpointController.stop();
    QTRY_VERIFY(!setpointController.busy());
}

void Iec104ServerControllerTest::conformanceSystemAndParameterCatalog()
{
    Iec104ServerController controller;
    QVERIFY(controller.configureConformance());
    QVERIFY(controller.applyManualTestData(
        {{"typeId", 1}, {"ioa", 1}, {"value", 1}}, false));
    const QString port = freePort();
    QVERIFY(!port.isEmpty());
    QVERIFY(startServer(controller, "127.0.0.1", port, "1", "1"));
    QTRY_VERIFY(controller.running());

    Iec104ConformancePeer peer;
    peer.socket.connectToHost("127.0.0.1", port.toInt());
    QTRY_VERIFY(peer.active);
    QTRY_COMPARE(peer.count(70, 4), 1); // M_EI_NA_1 初始化结束

    // C_IC_NA_1：激活确认、已配置点、激活终止必须形成完整总召闭环。
    peer.clear();
    peer.send(protocolHex("64010600010000000014"));
    QTRY_VERIFY(peer.count(100, 7) == 1 && peer.count(1, 20) == 1
                && peer.count(100, 10) == 1);

    const auto exchange = [&peer](const QByteArray &request, const QByteArray &expected) {
        peer.clear();
        peer.send(request);
        QTRY_COMPARE(peer.received.size(), 1);
        QCOMPARE(peer.received.first(), expected);
    };

    // C_RD_NA_1 读取当前点值。
    exchange(protocolHex("660105000100010000"),
             protocolHex("01010500010001000001"));
    // C_CS_NA_1 只确认有效时标，不修改系统时间。
    exchange(protocolHex("6701060001000000000000000001011a"),
             protocolHex("6701070001000000000000000001011a"));
    // C_TS_TA_1 回显带时标测试命令。
    exchange(protocolHex("6b010600010000000001003930070efe081a"),
             protocolHex("6b010700010000000001003930070efe081a"));

    // P_ME_NA_1 / P_ME_NB_1 / P_ME_NC_1 与 P_AC_NA_1 激活、撤销。
    for (const QByteArray &request : {
             protocolHex("6e0106000100070000004001"),
             protocolHex("6f010600010007000085ff01"),
             protocolHex("7001060001000700000000a03f01"),
             protocolHex("71010600010007000001"),
             protocolHex("71010800010007000001")}) {
        QByteArray expected = request;
        expected[2] = request[2] == 8 ? char(9) : char(7);
        exchange(request, expected);
    }

    // C_RP_NA_1：确认、终止并重新发送初始化结束，点配置保持不变。
    peer.clear();
    peer.send(protocolHex("69010600010000000001"));
    QTRY_VERIFY(peer.count(105, 7) == 1 && peer.count(105, 10) == 1
                && peer.count(70, 4) == 1);
    QCOMPARE(controller.pointCount(), 1);

    peer.socket.disconnectFromHost();
    QTRY_COMPARE(controller.activeClientCount(), 0);
    controller.stop();
    QTRY_VERIFY(!controller.busy());

    // C_CI_NA_1 单独使用累计量数据源，验证冻结并复位的确认、数据和终止。
    Iec104ServerController counterController;
    QVERIFY(counterController.configureConformance());
    QVERIFY(counterController.applyManualTestData(
        {{"typeId", 15}, {"ioa", 1}, {"value", 123}, {"counterGroup", 1}}, false));
    const QString counterPort = freePort();
    QVERIFY(!counterPort.isEmpty());
    QVERIFY(startServer(counterController, "127.0.0.1", counterPort, "1", "1"));
    QTRY_VERIFY(counterController.running());
    Iec104ConformancePeer counterPeer;
    counterPeer.socket.connectToHost("127.0.0.1", counterPort.toInt());
    QTRY_VERIFY(counterPeer.active);
    QTRY_COMPARE(counterPeer.count(70, 4), 1);
    counterPeer.clear();
    counterPeer.send(protocolHex("65010600010000000085"));
    QTRY_VERIFY(counterPeer.count(101, 7) == 1 && counterPeer.count(15, 37) == 1
                && counterPeer.count(101, 10) == 1);
    QCOMPARE(counterPeer.first(15, 37).mid(9, 4), protocolHex("7b000000"));
    counterController.stop();
    QTRY_VERIFY(!counterController.busy());
}

void Iec104ServerControllerTest::conformanceFileCatalog()
{
    QTemporaryFile file;
    QVERIFY(file.open());
    const QByteArray contents = protocolHex("010203");
    QCOMPARE(file.write(contents), qint64(contents.size()));
    QVERIFY(file.flush());

    Iec104ServerController controller;
    QVERIFY(controller.configureConformance(
        QUrl::fromLocalFile(file.fileName()), QStringLiteral("0x000001"), 1));
    const QString port = freePort();
    QVERIFY(!port.isEmpty());
    QVERIFY(startServer(controller, "127.0.0.1", port, "1", "1"));
    QTRY_VERIFY(controller.running());

    Iec104ConformancePeer peer;
    peer.socket.connectToHost("127.0.0.1", port.toInt());
    QTRY_VERIFY(peer.active);
    QTRY_COMPARE(peer.count(70, 4), 1);

    // F_SC_NA_1 目录召唤 -> F_DR_TA_1 文件目录。
    peer.clear();
    peer.send(protocolHex("7a010500010000000000000000"));
    QTRY_COMPARE(peer.count(126, 5), 1);
    QByteArray expectedDirectory = protocolHex("7e0105000100010000010000000020");
    expectedDirectory[11] = char(contents.size());
    QCOMPARE(peer.first(126, 5).left(15), expectedDirectory);

    // F_SC_NA_1 选择文件 -> F_FR_NA_1 文件准备就绪。
    peer.clear();
    peer.send(protocolHex("7a010d00010001000001000001"));
    QTRY_COMPARE(peer.count(120, 13), 1);
    QByteArray expectedReady = protocolHex("78010d000100010000010000000000");
    expectedReady[11] = char(contents.size());
    QCOMPARE(peer.first(120, 13), expectedReady);

    // F_SC_NA_1 召唤节 -> F_SR_NA_1 节准备就绪。
    peer.clear();
    peer.send(protocolHex("7a010d00010001000001000002"));
    QTRY_COMPARE(peer.count(121, 13), 1);

    // 召唤第一节后必须发送 F_SG_NA_1 数据段和 F_LS_NA_1 节结束。
    peer.clear();
    peer.send(protocolHex("7a010d00010001000001000106"));
    QTRY_VERIFY(peer.count(125, 13) >= 1 && peer.count(123, 13) == 1);
    QCOMPARE(peer.first(125, 13).mid(13), contents);
    QCOMPARE(quint8(peer.first(123, 13).back()), quint8(6));

    // F_AF_NA_1 节确认后，服务端以 F_LS_NA_1 宣告文件结束。
    peer.clear();
    peer.send(protocolHex("7c010d00010001000001000103"));
    QTRY_COMPARE(peer.count(123, 13), 1);
    QCOMPARE(quint8(peer.first(123, 13).back()), quint8(6));
    peer.send(protocolHex("7c010d00010001000001000001"));

    // F_SC_NB_1 日志文件请求按时间范围重新选中同一文件并返回 F_FR_NA_1。
    peer.clear();
    peer.send(protocolHex("7f0105000100010000010000000000210100000000003f0c63"));
    QTRY_COMPARE(peer.count(120, 13), 1);

    controller.stop();
    QTRY_VERIFY(!controller.busy());
}

void Iec104ServerControllerTest::runtimeErrorIsNotReportedAsStartFailure()
{
    // 运行期错误（未启动监听就立即上送）写入的是通用错误位：
    // 排查结论必须是"未启动监听"，不能误报"监听没有启动成功"。
    Iec104ServerController controller;
    QVERIFY(!controller.assignStatusValue(1, true, 0, true, false));
    QVERIFY(!controller.errorText().isEmpty());
    QCOMPARE(controller.triageSceneKey(), QStringLiteral("idle"));

    // 真正的启动失败（端口非法）仍要给出第 1 步失败结论。
    Iec104ServerController failing;
    QVERIFY(!failing.start(QStringLiteral("0"), QStringLiteral("1")));
    QCOMPARE(failing.triageSceneKey(), QStringLiteral("start-failed"));
}

void Iec104ServerControllerTest::tabAvailabilityFollowsPointTable()
{
    Iec104ServerController controller;
    QTemporaryDir dir; QVERIFY(dir.isValid());
    // 只含遥信/遥测：遥控、遥调页签置灰。
    QVERIFY(importPoints(controller, writePointTable(dir,
        QByteArrayLiteral("ioa,name,type\n1001,breaker,YX\n4001,voltage,YC\n"))));
    QTRY_COMPARE(controller.pointCount(), 2);
    const QVariantList yxAndYc{true, true, false, false, false};
    QCOMPARE(controller.tabAvailability(), yxAndYc);

    // 新点表没有当前筛选类别的点时，回退到第一个非空类别。
    controller.filterPoints(2);
    QCOMPARE(controller.pointFilterType(), 2);
    QVERIFY(importPoints(controller, writePointTable(dir,
        QByteArrayLiteral("ioa,name,type\n1002,breaker,YX\n"))));
    QTRY_COMPARE(controller.pointCount(), 1);
    QCOMPARE(controller.pointFilterType(), 1);
    const QVariantList yxOnly{true, false, false, false, false};
    QCOMPARE(controller.tabAvailability(), yxOnly);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName("PowerCommToolsTests");
    QCoreApplication::setApplicationName("Iec104Server");
    QQuickStyle::setStyle("Basic");
#ifdef Q_OS_WIN
    QFontDatabase::addApplicationFont(QStringLiteral("C:/Windows/Fonts/msyh.ttc"));
    QFontDatabase::addApplicationFont(QStringLiteral("C:/Windows/Fonts/SegoeIcons.ttf"));
    app.setFont(QFont(QStringLiteral("Microsoft YaHei")));
#endif
    Iec104ServerControllerTest test;
    return QTest::qExec(&test, argc, argv);
}
#include "tstiec104servercontroller.moc"
