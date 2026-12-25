#include "iec104clientcontroller.h"
#include "iec104servercontroller.h"

#include <powercomm/iec104/iec104client.h>
#include <powercomm/iec104/iec104server.h>

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>

namespace {
template<typename Controller>
void importPoints(Controller &controller)
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("points.csv"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QVERIFY(file.write("ioa,name,type\n1001,point,YX\n") > 0);
    file.close();
    QVERIFY(controller.importPointTable(QUrl::fromLocalFile(path)));
    QTRY_VERIFY(!controller.importing());
}

quint16 freePort()
{
    QTcpServer probe;
    return probe.listen(QHostAddress::LocalHost) ? probe.serverPort() : 0;
}

/// 在主站侧套接字累积读取，直到出现目标 APDU（U 帧固定 6 字节）或超时。
/// 循环中处理事件，避免阻塞读取与日志批次刷新互相等待。
bool readUntil(QTcpSocket *peer, QByteArray &received, const QByteArray &expected,
               int timeoutMs = 5000)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs) {
        received.append(peer->readAll());
        if (received.contains(expected))
            return true;
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    }
    return false;
}
}

class Iec104LogDiagnosticsTest : public QObject
{
    Q_OBJECT
private slots:
    void init() { QSettings().clear(); }
    void clientSummaryTracksInterrogationResults();
    void clientSummaryResetsForEachConnectionAttempt();
    void serverSummaryDistinguishesTcpAndStartdt();
    void coreErrorsPreserveStructuredContext_data();
    void coreErrorsPreserveStructuredContext();
    void pointAssignmentFailurePreservesCoreContext();
    void heartbeatTestFrameConfirmationStaysOutOfEvents();
    void reconnectAttemptsShareGroupUntilManualConnection();
    void investigationExpansion_data();
    void investigationExpansion();
};

void Iec104LogDiagnosticsTest::clientSummaryTracksInterrogationResults()
{
    const quint16 port = freePort();
    QVERIFY(port);
    PowerComm::Iec104::Iec104Server server;
    server.setPointValue(1001, 1, true, 0.0f);
    server.start(QStringLiteral("127.0.0.1"), port, 1);
    QTRY_VERIFY(server.isRunning());
    Iec104ClientController controller;
    importPoints(controller);
    QVERIFY(controller.pointDefinitionCount() > 0);
    QVERIFY(controller.connectionSummary().contains(QStringLiteral("尚未连接")));
    QVERIFY(controller.emptyFrameHint().contains(QStringLiteral("尚未发起连接")));
    QVERIFY(!controller.connectToServer(QStringLiteral("invalid"), port));
    QVERIFY(controller.connectionSummary().contains(QStringLiteral("尚未连接")));
    QVERIFY(!controller.connectionSummaryDetail().contains(QStringLiteral("最近异常")));

    QSignalSpy changes(&controller, &Iec104ClientController::connectionSummaryChanged);
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QVERIFY(controller.connectionSummary().contains(QStringLiteral("TCP / 等待 STARTDT")));
    QVERIFY(controller.emptyFrameHint().contains(QStringLiteral("TCP / 等待 STARTDT")));
    QTRY_VERIFY(controller.connectionSummary().contains(QStringLiteral("总召已完成")));
    auto *log = controller.logController();
    log->setEventCategoryFilter(QStringLiteral("interrogation"));
    QTRY_COMPARE(log->eventCount(), 2); // 已提交与确定性完成各一条。
    log->selectEventRow(1);
    QVERIFY(log->selectedEventHasRelatedFrames());
    log->showRelatedFrames();
    QTRY_COMPARE(log->frameCount(), 4); // 请求、确认、一个点、结束。
    const QString giCorrelation = log->selectedEventData().value("correlationId").toString();
    QVERIFY(!giCorrelation.isEmpty());
    for (const auto &frame : log->frameModelObject()->visibleRecords()) {
        QCOMPARE(frame.correlationId, giCorrelation);
        QVERIFY(frame.metadata.value("requestId").toULongLong() != 0);
    }
    log->resetFilters();
    QVERIFY(controller.connectionSummaryDetail().contains(QStringLiteral("最近成功：总召完成")));
    QVERIFY(controller.emptyFrameHint().contains(QStringLiteral("STARTDT 已确认")));
    QVERIFY(changes.count() > 0);
    auto *core = controller.findChild<PowerComm::Iec104::Iec104Client *>();
    QVERIFY(core);

    QVERIFY(controller.requestGeneralInterrogation());
    QVERIFY(controller.connectionSummary().contains(QStringLiteral("总召进行中")));
    QVERIFY(!controller.requestGeneralInterrogation());
    QVERIFY(controller.connectionSummary().contains(QStringLiteral("总召进行中")));
    QVERIFY(QMetaObject::invokeMethod(core, "onGITimeout", Qt::DirectConnection));
    QVERIFY(controller.connectionSummary().contains(QStringLiteral("总召失败，链路仍已连接")));
    QVERIFY(controller.connectionSummaryDetail().contains(QStringLiteral("最近异常")));
    // 未知/重复请求结果不能改写当前连接摘要。
    const QString previousSummary = controller.connectionSummary();
    const QString previousDetail = controller.connectionSummaryDetail();
    core->generalInterrogationFinished(0, {});
    QCOMPARE(controller.connectionSummary(), previousSummary);
    QCOMPARE(controller.connectionSummaryDetail(), previousDetail);
    QTest::qWait(100);
    QVERIFY(controller.requestGeneralInterrogation());
    QTRY_VERIFY(controller.connectionSummary().contains(QStringLiteral("总召已完成")));
    QVERIFY(!controller.connectionSummaryDetail().contains(QStringLiteral("最近异常")));

    const QString currentSummary = controller.connectionSummary();
    controller.logController()->setSessionFilter(QStringLiteral("historical-session"));
    QCOMPARE(controller.connectionSummary(), currentSummary);
    QVERIFY(controller.emptyFrameHint().isEmpty());
    controller.logController()->setSessionFilter({});
    controller.disconnectFromServer();
    QTRY_VERIFY(!controller.connected());
    QVERIFY(controller.connectionSummary().contains(QStringLiteral("已断开")));
    QVERIFY(controller.emptyFrameHint().contains(QStringLiteral("已断开")));
    QVERIFY(controller.connectionSummaryDetail().contains(QStringLiteral("最近成功：总召完成")));
    server.stop();
    QTRY_VERIFY(!server.isRunning());
}

void Iec104LogDiagnosticsTest::clientSummaryResetsForEachConnectionAttempt()
{
    const quint16 port = freePort();
    QVERIFY(port);
    Iec104ClientController controller;
    importPoints(controller);
    QVERIFY(controller.pointDefinitionCount() > 0);
    auto *core = controller.findChild<PowerComm::Iec104::Iec104Client *>();
    QVERIFY(core);
    core->setReconnectIntervalMs(200);
    QSignalSpy failures(core, &PowerComm::Iec104::Iec104Client::errorOccurred);
    QStringList attempts;
    connect(&controller, &Iec104ClientController::connectionSummaryChanged, &controller, [&] {
        if (controller.connecting()) {
            attempts.append(controller.connectionSummary());
            QVERIFY(!controller.connectionSummaryDetail().contains(QStringLiteral("最近异常")));
            QVERIFY(controller.connectionSummaryDetail().contains(QStringLiteral("尚无已确认阶段")));
        }
    });
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY(controller.retryPending());
    QVERIFY(controller.connectionSummary().contains(QStringLiteral("等待自动重连")));
    QVERIFY(controller.emptyFrameHint().contains(QStringLiteral("等待自动重连")));
    QVERIFY(controller.connectionSummaryDetail().contains(QStringLiteral("最近异常")));
    QVERIFY(!failures.isEmpty());
    auto *log = controller.logController();
    log->setEventCategoryFilter(QStringLiteral("error"));
    QTRY_VERIFY(log->eventCount() > 0);
    const auto failure = failures.first().first().value<PowerComm::Error>();
    const auto record = *log->eventModelObject()->recordAt(0);
    QCOMPARE(record.metadata.value("errorCode").toInt(), int(failure.code));
    QCOMPARE(record.metadata.value("errorContext").toMap(), failure.context);
    QCOMPARE(record.metadata.value("errorContext").toMap().value("ip").toString(), QStringLiteral("127.0.0.1"));
    QCOMPARE(record.metadata.value("errorContext").toMap().value("port").toInt(), int(port));
    log->setEventCategoryFilter({});
    QTRY_VERIFY(attempts.join(QLatin1Char('\n')).contains(QStringLiteral("会话 2")));
    controller.disconnectFromServer();
    QVERIFY(!controller.retryPending());
    QVERIFY(controller.connectionSummary().contains(QStringLiteral("已断开")));
    const QString detail = controller.connectionSummaryDetail();
    QVERIFY(!controller.sendTestFrame());
    QCOMPARE(controller.connectionSummaryDetail(), detail);
}

void Iec104LogDiagnosticsTest::serverSummaryDistinguishesTcpAndStartdt()
{
    QTcpServer occupied;
    QVERIFY(occupied.listen(QHostAddress::LocalHost));
    const quint16 port = occupied.serverPort();
    Iec104ServerController controller;
    importPoints(controller);
    QVERIFY(controller.pointCount() > 0);
    QVERIFY(controller.applyAdvancedSettings(QStringLiteral("127.0.0.1"), 1).isEmpty());
    QVERIFY(controller.start(QString::number(port), QStringLiteral("5")));
    QTRY_VERIFY(!controller.busy());
    QVERIFY(!controller.running());
    QVERIFY(controller.connectionSummaryDetail().contains(QStringLiteral("监听失败")));
    QVERIFY(controller.emptyFrameHint().contains(QStringLiteral("当前未监听")));
    auto *log = controller.logController();
    log->setEventSearchText(QStringLiteral("errorCode"));
    QTRY_COMPARE(log->eventCount(), 1);
    const auto failedStart = *log->eventModelObject()->recordAt(0);
    QCOMPARE(failedStart.metadata.value("errorDomain").toInt(), int(PowerComm::ErrorDomain::Iec104));
    QCOMPARE(failedStart.metadata.value("errorCode").toInt(), int(PowerComm::ErrorCode::ConnectionFailed));
    QVERIFY(failedStart.metadata.contains("errorContext"));
    QVERIFY(failedStart.metadata.value("errorContext").toMap().isEmpty());
    log->setEventSearchText({});
    occupied.close();
    QVERIFY(controller.start(QString::number(port), QStringLiteral("5")));
    QTRY_VERIFY(controller.running());
    QVERIFY(controller.connectionSummaryDetail().contains(QStringLiteral("等待客户端 TCP 连接")));
    QVERIFY(controller.emptyFrameHint().contains(QStringLiteral("等待客户端 TCP 连接")));
    QVERIFY(!controller.connectionSummaryDetail().contains(QStringLiteral("监听失败")));
    QTcpSocket peer;
    peer.connectToHost(QHostAddress::LocalHost, port);
    QTRY_COMPARE(controller.clientCount(), 1);
    QCOMPARE(controller.activeClientCount(), 0);
    QVERIFY(controller.connectionSummary().contains(QStringLiteral("TCP 连接 1")));
    QVERIFY(controller.connectionSummary().contains(QStringLiteral("STARTDT 已激活 0")));
    QVERIFY(controller.connectionSummaryDetail().contains(QStringLiteral("1 个连接尚未激活 STARTDT")));
    QVERIFY(controller.emptyFrameHint().contains(QStringLiteral("尚无已激活的 STARTDT")));
    QCOMPARE(peer.write(QByteArray::fromHex("680407000000")), qint64(6));
    QTRY_COMPARE(controller.activeClientCount(), 1);
    QVERIFY(controller.connectionSummary().contains(QStringLiteral("STARTDT 已激活 1")));
    QVERIFY(!controller.connectionSummaryDetail().contains(QStringLiteral("尚未激活")));
    QVERIFY(controller.emptyFrameHint().contains(QStringLiteral("已有 STARTDT 会话")));
    controller.logController()->setSessionFilter(QStringLiteral("historical-session"));
    QVERIFY(controller.emptyFrameHint().isEmpty());
    controller.logController()->setSessionFilter({});
    peer.disconnectFromHost();
    QTRY_COMPARE(controller.clientCount(), 0);
    controller.stop();
    QTRY_VERIFY(!controller.busy());
    QVERIFY(controller.connectionSummary().contains(QStringLiteral("已停止")));
    QVERIFY(controller.connectionSummary().contains(QStringLiteral("TCP 连接 0")));
}

void Iec104LogDiagnosticsTest::coreErrorsPreserveStructuredContext_data()
{
    QTest::addColumn<bool>("serverSide");
    QTest::addColumn<bool>("emptyMessage");
    QTest::newRow("client") << false << false;
    QTest::newRow("client-empty-message") << false << true;
    QTest::newRow("server") << true << false;
    QTest::newRow("server-empty-message") << true << true;
}

void Iec104LogDiagnosticsTest::coreErrorsPreserveStructuredContext()
{
    QFETCH(bool, serverSide);
    QFETCH(bool, emptyMessage);
    Iec104ClientController client;
    Iec104ServerController server;
    auto *clientCore = client.findChild<PowerComm::Iec104::Iec104Client *>();
    auto *serverCore = server.findChild<PowerComm::Iec104::Iec104Server *>();
    QVERIFY(clientCore && serverCore);
    auto *log = serverSide ? server.logController() : client.logController();
    log->setBufferingLimits(20, 20, 1);
    log->clearEvents();
    // 空 Error 表示成功，不能制造“错误码 0”的异常记录。
    if (serverSide)
        serverCore->startFailed({});
    else
        clientCore->errorOccurred({});
    QCOMPARE(log->pendingEventCount(), 0);
    QCOMPARE(log->eventTotalCount(), 0);
    QVERIFY((serverSide ? server.errorText() : client.errorText()).isEmpty());

    const PowerComm::Error error{PowerComm::ErrorDomain::Iec104, PowerComm::ErrorCode::ConnectionFailed,
        emptyMessage ? QString() : QStringLiteral("Core connection failed"),
        {{QStringLiteral("host"), QStringLiteral("192.0.2.17")}, {QStringLiteral("port"), 2404},
         {QStringLiteral("connectionState"), QStringLiteral("context-only-state")},
         {QStringLiteral("errorCode"), 999}, {QStringLiteral("requestId"), QStringLiteral("context-only-request")},
         {QStringLiteral("details"), QVariantMap{{QStringLiteral("bufferBytes"), 0},
             {QStringLiteral("retryable"), false}, {QStringLiteral("history"), QVariantList{QStringLiteral("tcp"), 7}}}}}};
    if (serverSide)
        serverCore->startFailed(error);
    else
        clientCore->errorOccurred(error);
    QTRY_COMPARE(log->eventCount(), 1);
    const auto record = *log->eventModelObject()->recordAt(0);
    QCOMPARE(record.severity, QStringLiteral("error"));
    QVERIFY(!record.summary.isEmpty());
    QCOMPARE(record.detail, error.message);
    QCOMPARE(record.sourceText, QStringLiteral("IEC104 Core"));
    QCOMPARE(record.metadata.value("errorDomain").toInt(), int(error.domain));
    QCOMPARE(record.metadata.value("errorCode").toInt(), int(error.code));
    QCOMPARE(record.metadata.value("errorSource").toString(), error.message);
    QCOMPARE(record.metadata.value("errorContext").toMap(), error.context);
    QVERIFY(record.metadata.value("connectionState").toString() != QStringLiteral("context-only-state"));
    QVERIFY(!record.metadata.contains("requestId"));
    QCOMPARE(serverSide ? server.errorText() : client.errorText(), record.summary);
    QVERIFY((serverSide ? server.connectionSummaryDetail() : client.connectionSummaryDetail()).contains(record.summary));
    log->setEventSearchText(QStringLiteral("192.0.2.17"));
    QCOMPARE(log->eventCount(), 1);
    log->setEventSearchText(QStringLiteral("context-only-request"));
    QCOMPARE(log->eventCount(), 1);
}

void Iec104LogDiagnosticsTest::pointAssignmentFailurePreservesCoreContext()
{
    Iec104ServerController controller;
    importPoints(controller);
    const quint16 port = freePort();
    QVERIFY(port);
    QVERIFY(controller.applyAdvancedSettings(QStringLiteral("127.0.0.1"), 1).isEmpty());
    QVERIFY(controller.start(QString::number(port), QStringLiteral("5")));
    QTRY_VERIFY(controller.running());
    auto *core = controller.findChild<PowerComm::Iec104::Iec104Server *>();
    QVERIFY(core);
    QSignalSpy completed(core, &PowerComm::Iec104::Iec104Server::pointUpdateFinished);
    auto *log = controller.logController();
    log->clearEvents();
    // 没有已激活会话时，Core 接受异步请求并通过完成结果报告上送失败。
    QVERIFY(controller.assignStatusValue(1001, true, 0, true, false));
    QTRY_COMPARE(completed.count(), 1);
    const auto error = completed.first().at(1).value<PowerComm::Error>();
    QVERIFY(error.isError());
    log->setEventSearchText(QStringLiteral("errorCode"));
    QTRY_COMPARE(log->eventCount(), 1);
    const auto record = *log->eventModelObject()->recordAt(0);
    QCOMPARE(record.metadata.value("errorDomain").toInt(), int(error.domain));
    QCOMPARE(record.metadata.value("errorCode").toInt(), int(error.code));
    QCOMPARE(record.metadata.value("errorContext").toMap(), error.context);
    QCOMPARE(record.detail, error.message);
    QVERIFY(controller.errorText().contains(error.message));
    controller.stop();
    QTRY_VERIFY(!controller.busy());
}

void Iec104LogDiagnosticsTest::heartbeatTestFrameConfirmationStaysOutOfEvents()
{
    QTcpServer master;
    QVERIFY(master.listen(QHostAddress::LocalHost));
    Iec104ClientController controller;
    importPoints(controller);
    auto *log = controller.logController();
    log->setBufferingLimits(200, 200, 1);
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), master.serverPort()));
    QTRY_VERIFY(master.hasPendingConnections());
    QTcpSocket *peer = master.nextPendingConnection();
    QVERIFY(peer);
    QByteArray fromClient;
    QVERIFY(readUntil(peer, fromClient, QByteArray::fromHex("680407000000")));
    QCOMPARE(peer->write(QByteArray::fromHex("68040B000000")), qint64(6));
    QVERIFY(peer->waitForBytesWritten(1000));
    QTRY_VERIFY(controller.connected());

    const auto confirmations = [log] {
        int count = 0;
        for (const auto &record : log->eventModelObject()->visibleRecords()) {
            if (record.summary == QStringLiteral("收到测试帧确认"))
                ++count;
        }
        return count;
    };

    // 库按 t3 自行发送的空闲心跳同样会收到 TESTFR_CON：那不是链路测试，
    // 只保留在报文记录中，不能写进通信事件。
    QCOMPARE(peer->write(QByteArray::fromHex("680483000000")), qint64(6));
    QVERIFY(peer->waitForBytesWritten(1000));
    QTest::qWait(300);
    QTRY_COMPARE(log->pendingEventCount(), 0);
    QCOMPARE(confirmations(), 0);

    // 用户主动“测试链路”的确认仍需写入事件，便于确认主站有回复。
    QVERIFY(controller.sendTestFrame());
    QVERIFY(readUntil(peer, fromClient, QByteArray::fromHex("680443000000")));
    QCOMPARE(peer->write(QByteArray::fromHex("680483000000")), qint64(6));
    QVERIFY(peer->waitForBytesWritten(1000));
    QTRY_COMPARE(confirmations(), 1);

    controller.disconnectFromServer();
    QTRY_VERIFY(!controller.connected());
}

void Iec104LogDiagnosticsTest::reconnectAttemptsShareGroupUntilManualConnection()
{
    const quint16 port = freePort();
    QVERIFY(port);
    Iec104ClientController controller;
    importPoints(controller);
    auto *core = controller.findChild<PowerComm::Iec104::Iec104Client *>();
    QVERIFY(core);
    core->setReconnectIntervalMs(150);
    auto *log = controller.logController();
    log->setBufferingLimits(1000, 1000, 1);
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY(controller.connectionSummary().contains(QStringLiteral("会话 2")));
    QTRY_VERIFY(log->sessionOptions().size() >= 2);
    QCOMPARE(log->sessionGroupOptions(), QStringList{QStringLiteral("iec104-client-1")});

    PowerComm::Iec104::Iec104Server server;
    server.setPointValue(1001, 1, true, 0.0f);
    server.start(QStringLiteral("127.0.0.1"), port, 1);
    QTRY_VERIFY(server.isRunning());
    QTRY_VERIFY(controller.connectionSummary().contains(QStringLiteral("总召已完成")));
    QTRY_VERIFY(log->frameTotalCount() > 0);
    const auto firstFrames = log->frameModelObject()->visibleRecords();
    for (const auto &frame : firstFrames) {
        QCOMPARE(frame.metadata.value("sessionGroupId").toString(), QStringLiteral("iec104-client-1"));
        QVERIFY(frame.metadata.value("connectionAttempt").toULongLong() >= 2);
    }
    for (const auto &event : log->eventModelObject()->visibleRecords()) {
        if (event.sessionId.isEmpty()) continue;
        QCOMPARE(event.metadata.value("sessionGroupId").toString(), QStringLiteral("iec104-client-1"));
        QVERIFY(event.metadata.value("connectionAttempt").toULongLong() > 0);
    }
    controller.disconnectFromServer();
    const auto previousSessions = log->sessionOptions();
    QVERIFY(!controller.connectToServer(QStringLiteral("invalid"), port));
    QCOMPARE(log->sessionGroupOptions().size(), 1);
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY(controller.connectionSummary().contains(QStringLiteral("总召已完成")));
    QTRY_COMPARE(log->sessionGroupOptions().size(), 2);
    log->setSessionGroupFilter(QStringLiteral("iec104-client-2"));
    QTRY_COMPARE(log->sessionOptions().size(), 1);
    QVERIFY(!previousSessions.contains(log->sessionOptions().first()));
    QVERIFY(controller.connectionSummary().contains(QStringLiteral("第 1 次尝试")));
    QVERIFY(!controller.emptyFrameHint().isEmpty());
    log->setSessionGroupFilter(QStringLiteral("iec104-client-1"));
    QVERIFY(controller.emptyFrameHint().isEmpty());
    QVERIFY(log->sessionOptions().size() >= 2);
    controller.disconnectFromServer();
    server.stop();
    QTRY_VERIFY(!server.isRunning());
}

void Iec104LogDiagnosticsTest::investigationExpansion_data()
{
    QTest::addColumn<bool>("serverSide");
    QTest::addColumn<QSize>("size");
    QTest::newRow("client-wide") << false << QSize(1280, 720);
    QTest::newRow("client-narrow") << false << QSize(800, 600);
    QTest::newRow("server-wide") << true << QSize(1280, 720);
    QTest::newRow("server-narrow") << true << QSize(800, 600);
}

void Iec104LogDiagnosticsTest::investigationExpansion()
{
    QFETCH(bool, serverSide);
    QFETCH(QSize, size);
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(&engine, QUrl(serverSide
        ? QStringLiteral("qrc:/qt/qml/PowerComm/IEC104/Iec104ServerPage.qml")
        : QStringLiteral("qrc:/qt/qml/PowerComm/IEC104/Iec104Page.qml")));
    QQuickWindow window;
    QScopedPointer<QObject> object(component.create());
    QVERIFY2(object, qPrintable(component.errorString()));
    auto *page = qobject_cast<QQuickItem *>(object.data());
    QVERIFY(page);
    window.resize(size);
    page->setParentItem(window.contentItem());
    page->setSize(size);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto *panel = page->findChild<QQuickItem *>(serverSide ? "pnl_104srv_log" : "pnl_104_client_log");
    auto *workspace = page->findChild<QQuickItem *>(serverSide ? "pnl_104srv_workspace" : "pnl_104_client_workspace");
    auto *expand = page->findChild<QQuickItem *>("btn_communicationlog_maximize");
    auto *summary = page->findChild<QQuickItem *>("txb_communicationlog_connectionstatus");
    QVERIFY(panel && workspace && expand && summary);
    QVERIFY(!panel->property("emptyFrameHint").toString().isEmpty());
    QTRY_VERIFY(expand->isVisible() && workspace->isVisible());
    QVERIFY(!summary->isVisible());
    QVERIFY(!summary->property("text").toString().isEmpty());
    auto *log = panel->property("logController").value<CommunicationLogController *>();
    QVERIFY(log);
    // 使用真实本机链路，验证隐藏工作区只改变布局，不会停止通信。
    PowerComm::Iec104::Iec104Server remoteServer;
    QTcpSocket peer;
    auto *client = page->findChild<Iec104ClientController *>();
    auto *server = page->findChild<Iec104ServerController *>();
    const quint16 port = freePort();
    QVERIFY(port);
    if (serverSide) {
        QVERIFY(server);
        importPoints(*server);
        QVERIFY(server->pointCount() > 0);
        QVERIFY(server->applyAdvancedSettings(QStringLiteral("127.0.0.1"), 1).isEmpty());
        QVERIFY(server->start(QString::number(port), QStringLiteral("5")));
        QTRY_VERIFY(server->running());
        peer.connectToHost(QHostAddress::LocalHost, port);
        QTRY_COMPARE(server->clientCount(), 1);
        QCOMPARE(peer.write(QByteArray::fromHex("680407000000")), qint64(6));
        QTRY_COMPARE(server->activeClientCount(), 1);
    } else {
        QVERIFY(client);
        remoteServer.setPointValue(1001, 1, true, 0.0f);
        remoteServer.start(QStringLiteral("127.0.0.1"), port, 1);
        QTRY_VERIFY(remoteServer.isRunning());
        importPoints(*client);
        QVERIFY(client->pointDefinitionCount() > 0);
        QVERIFY(!panel->property("collapsed").toBool());
        QVERIFY(client->connectToServer(QStringLiteral("127.0.0.1"), port));
        QTRY_VERIFY(client->connectionSummary().contains(QStringLiteral("总召已完成")));
        QTRY_VERIFY(panel->property("collapsed").toBool());
        // 定位本次总召报文应展开底部日志，后续全屏/恢复以正常面板高度为基准。
        QVERIFY(client->locateTriageEvidence(0));
        QTRY_VERIFY(!panel->property("collapsed").toBool());
        QTRY_VERIFY(panel->height() >= panel->property("expandedMinimumHeight").toReal());
        log->resetFilters();
    }
    log->setBufferingLimits(20, 20, 1);
    log->setEventSearchText(QStringLiteral("diagnostic-event"));
    CommunicationEventRecord event;
    event.protocol = QStringLiteral("IEC104");
    event.channelId = serverSide ? QStringLiteral("server") : QStringLiteral("client");
    event.sessionId = QStringLiteral("historical-session");
    event.summary = QStringLiteral("diagnostic-event");
    event.severity = QStringLiteral("error");
    event.categoryKey = QStringLiteral("connection");
    event.categoryLabel = QStringLiteral("Connection");
    QVERIFY(log->enqueueEvent(event));
    QTRY_COMPARE(log->eventCount(), 1);
    log->setEventSearchText(QStringLiteral("diagnostic-event"));
    log->selectEventRow(0);
    log->setPaused(true);
    const QVariantMap selected = log->selectedEventData();
    const qreal compactHeight = panel->height();
    const auto clickExpand = [&] {
        // 异步总召和模式切换可能已更新几何属性，但尚未提交可交互的一帧。
        QSignalSpy frames(&window, &QQuickWindow::frameSwapped);
        window.update();
        QTRY_VERIFY(frames.count() > 0);
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
            expand->mapToScene(QPointF(expand->width() / 2, expand->height() / 2)).toPoint());
    };
    for (int repeat = 0; repeat < 3; ++repeat) {
        clickExpand();
        QTRY_VERIFY(panel->property("expanded").toBool());
        QTRY_VERIFY(!workspace->isVisible());
        QTRY_VERIFY(panel->height() > compactHeight);
        QVERIFY(expand->isVisible());
        // 图标按钮没有可见文字，状态必须靠可读名称/悬浮说明体现。
        QCOMPARE(expand->property("hint").toString(), QStringLiteral("恢复面板大小"));
        QCOMPARE(panel->property("logController").value<CommunicationLogController *>(), log);
        QCOMPARE(log->eventSearchText(), QStringLiteral("diagnostic-event"));
        QCOMPARE(log->selectedEventData(), selected);
        QVERIFY(log->paused());
        if (repeat == 0) {
            if (serverSide) {
                const quint32 received = server->receiveCount();
                QCOMPARE(peer.write(QByteArray::fromHex("680443000000")), qint64(6));
                QTRY_VERIFY(server->receiveCount() > received);
                QCOMPARE(server->activeClientCount(), 1);
            } else {
                const quint32 received = client->receiveCount();
                QVERIFY(client->sendTestFrame());
                QTRY_VERIFY(client->receiveCount() > received);
                QVERIFY(client->connected());
            }
        }
        clickExpand();
        QTRY_VERIFY(!panel->property("expanded").toBool());
        QTRY_VERIFY(workspace->isVisible());
        QTRY_VERIFY(qAbs(panel->height() - compactHeight) < 1);
    }
    // 全屏期间切换页面、调整窗口后仍可恢复，关闭时不残留回调。
    clickExpand();
    QTRY_VERIFY(panel->property("expanded").toBool());
    page->setVisible(false);
    QVERIFY(!panel->property("active").toBool());
    page->setSize(size + QSize(40, 40));
    window.resize(size + QSize(40, 40));
    page->setVisible(true);
    QTRY_VERIFY(expand->isVisible());
    clickExpand();
    QTRY_VERIFY(workspace->isVisible());
    QCOMPARE(log->eventSearchText(), QStringLiteral("diagnostic-event"));
    QCOMPARE(warnings.count(), 0);
    window.close();
    page->setParentItem(nullptr);
}

int main(int argc, char **argv)
{
    QStandardPaths::setTestModeEnabled(true);
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommTests"));
    QCoreApplication::setApplicationName(QStringLiteral("Iec104LogDiagnosticsTest"));
#ifdef Q_OS_WIN
    QFontDatabase::addApplicationFont(QStringLiteral("C:/Windows/Fonts/msyh.ttc"));
    app.setFont(QFont(QStringLiteral("Microsoft YaHei")));
#endif
    Iec104LogDiagnosticsTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstiec104logdiagnostics.moc"
