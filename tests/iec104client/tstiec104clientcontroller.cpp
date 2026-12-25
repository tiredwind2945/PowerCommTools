#include "iec104clientcontroller.h"
#include "iec104datamodel.h"
#include "iec104triage.h"

#include <powercomm/iec104/iec104server.h>

#include <QCoreApplication>
#include <QEvent>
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
#include <QUrl>
#include <QtTest>

class Iec104ClientControllerTest : public QObject
{
    Q_OBJECT

private slots:
    void init() { QSettings().clear(); }
    void modelUpsertsAndDescribesQuality();
    void modelBoundsDistinctPoints();
    void filterMatchesTypeAndColumn();
    void formatsPartialTimestampWithoutInventingDate();
    void triageUsesOnlyCurrentCompleteTimestamp();
    void languageChangeRefreshesTranslatedColumns();
    void rejectsInvalidConnectionParameters();
    void validatesCommonAddressSize();
    void reportsProtocolActionsWithoutConnection();
    void savingConfigurationCancelsPendingReconnect();
    void connectPersistsLastUsedSettings();
    void restoresConnectionOptionsAndLastPointTable();
    void reconnectsAutomaticallyAfterServerRestart();
    void connectsAndReceivesGeneralInterrogationData();
    void oneByteCommonAddressInterrogation();
    void notifiesGeneralInterrogationCompletion();
    void separatesStationInterrogationFromSpontaneousAndCommands();
    void autoScrollIgnoresStationInterrogation();
    void autoScrollTracksFilteredPoint();
    void generalInterrogationResultsKeepRequestSession_data();
    void generalInterrogationResultsKeepRequestSession();
    void triageUsesStructuredStages_data();
    void triageUsesStructuredStages();
    void executesRemoteControlAndSetpoint();
    void setpointRejectsFloatOverflow();
    void cancelCommandRequiresSelectedStage();
    void disconnectDuringCommandFailsStateMachine();
    void loadsIec104Page();
    void triageViewMatchesSession();
    void failedImportKeepsAutoConnectDialogOpen();
    void successfulImportClosesDialog();
    void persistsColumnLayout();
};

namespace {

// The controller refuses to connect before a point table is loaded; tests that
// drive the live IEC 104 state machine therefore prime the controller with a
// minimal CSV before exercising connect/command flows. Each entry is an
// (ioa, type) pair where type is one of "YX" / "YC" / "YK" — matching the CSV
// parser's accepted kind tokens. Command prepare/send do not consult the table
// for whether the IOA exists, so a single dummy entry is enough to unlock
// connectToServer; data-driven tests pass the rows they expect to receive.
void primeClientPointTable(Iec104ClientController &controller,
                           const QVector<QPair<quint32, QString>> &points)
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("clientpoints.csv"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QString csv = QStringLiteral("ioa,name,type\n");
    int index = 1;
    for (const auto &entry : points) {
        csv += QStringLiteral("%1,point%2,%3\n")
                   .arg(entry.first).arg(index++).arg(entry.second);
    }
    const QByteArray bytes = csv.toUtf8();
    QCOMPARE(file.write(bytes), qint64(bytes.size()));
    file.close();
    QVERIFY(controller.importPointTable(QUrl::fromLocalFile(path)));
    QTRY_VERIFY(!controller.importing());
    QVERIFY(controller.pointDefinitionCount() >= int(points.size()));
}

} // namespace

void Iec104ClientControllerTest::modelUpsertsAndDescribesQuality()
{
    Iec104DataModel model;
    model.updateYx(1001, false, 0, {});
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.receivedDataCount(), 1);
    QCOMPARE(model.data(model.index(0, 0), Iec104DataModel::IoaRole).toUInt(),
             quint32(1001));
    QCOMPARE(model.data(model.index(0, 0), Iec104DataModel::IoaTextRole).toString(),
             QStringLiteral("0x0003E9"));
    QCOMPARE(model.data(model.index(0), Iec104DataModel::ValueRole).toString(),
             QStringLiteral("分"));
    QVERIFY(model.data(model.index(0), Iec104DataModel::QualityGoodRole).toBool());
    // 界面“序号”列按四遥类型各自从 1 编号；全局 sequence 保留为底层行标识。
    QCOMPARE(model.data(model.index(0), Iec104DataModel::TypeSequenceRole).toInt(), 1);
    QCOMPARE(model.data(model.index(0), Iec104DataModel::SequenceRole).toInt(), 1);

    QSignalSpy valueChanged(&model, &QAbstractItemModel::dataChanged);
    model.updateYx(1001, true, 0x80, {});
    QCOMPARE(valueChanged.count(), 1);
    const QList<int> valueRoles = valueChanged.first().at(2).value<QList<int>>();
    QVERIFY(valueRoles.contains(Iec104DataModel::ValueRole));
    QVERIFY(valueRoles.contains(Iec104DataModel::ValueOnRole));
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.data(model.index(0), Iec104DataModel::ValueRole).toString(),
             QStringLiteral("合"));
    QVERIFY(!model.data(model.index(0), Iec104DataModel::QualityGoodRole).toBool());
    QVERIFY(model.data(model.index(0), Iec104DataModel::QualityRole).toString()
                .contains(QStringLiteral("无效")));

    model.updateYc(1001, 12.5f, 0, {});
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(model.receivedDataCount(), 2);
    QCOMPARE(model.data(model.index(1), Iec104DataModel::TypeSequenceRole).toInt(), 1);
    QCOMPARE(model.data(model.index(1), Iec104DataModel::SequenceRole).toInt(), 2);

    model.updateYx(1002, true, 0, {});
    QCOMPARE(model.rowCount(), 3);
    QCOMPARE(model.data(model.index(2), Iec104DataModel::TypeSequenceRole).toInt(), 2);
    QCOMPARE(model.data(model.index(2), Iec104DataModel::SequenceRole).toInt(), 3);
    model.clear();
    QCOMPARE(model.rowCount(), 0);
    QCOMPARE(model.receivedDataCount(), 0);
}

void Iec104ClientControllerTest::modelBoundsDistinctPoints()
{
    Iec104DataModel model;
    for (quint32 ioa = 0; ioa <= 50000; ++ioa)
        model.updateYx(ioa, false, 0, {});

    QCOMPARE(model.rowCount(), 45001);
    QCOMPARE(model.receivedDataCount(), 45001);
    QCOMPARE(model.data(model.index(0), Iec104DataModel::IoaRole).toUInt(),
             quint32(5000));
    // 裁剪后类型内序号必须重编：首个存活行重新从 1 开始。
    QCOMPARE(model.data(model.index(0), Iec104DataModel::TypeSequenceRole).toInt(), 1);
    QCOMPARE(model.data(model.index(model.rowCount() - 1, 0),
                        Iec104DataModel::IoaRole).toUInt(),
             quint32(50000));
}

void Iec104ClientControllerTest::filterMatchesTypeAndColumn()
{
    Iec104DataModel source;
    source.updateYx(1001, true, 0, {});
    source.updateYc(2001, 12.5f, 0, {});
    source.setPointDefinitions({{1001, 1, 0, QStringLiteral("status"), {}, {}},
                                {2001, 2, 7, QStringLiteral("measurement"), {}, {}}});

    Iec104DataFilterModel filter;
    filter.setSourceModel(&source);
    QCOMPARE(filter.rowCount(), 2);
    filter.setTypeFilter(QStringLiteral("yc"));
    QCOMPARE(filter.rowCount(), 1);
    QCOMPARE(filter.data(filter.index(0, 0), Iec104DataModel::IoaRole).toUInt(),
             quint32(2001));
    filter.setTypeFilter(QString());
    filter.setColumnFilter(1, QStringLiteral("7"));
    QCOMPARE(filter.rowCount(), 1);
    QCOMPARE(filter.data(filter.index(0, 0), Iec104DataModel::PointNoRole).toInt(), 7);
    filter.setColumnFilter(1, QString());
    filter.setColumnFilter(2, QStringLiteral("1001"));
    QCOMPARE(filter.rowCount(), 1);
    filter.setColumnFilter(2, QStringLiteral("0x0007D1"));
    QCOMPARE(filter.rowCount(), 1);
    QCOMPARE(filter.data(filter.index(0, 0), Iec104DataModel::IoaRole).toUInt(),
             quint32(2001));
    filter.setColumnFilter(3, QStringLiteral("遥测"));
    QCOMPARE(filter.rowCount(), 1);
    filter.setColumnFilter(2, QString());
    QCOMPARE(filter.rowCount(), 1);
    filter.setColumnFilter(3, QString());
    filter.setColumnFilter(5, QStringLiteral("12.5"));
    QCOMPARE(filter.rowCount(), 1);
}

void Iec104ClientControllerTest::triageUsesOnlyCurrentCompleteTimestamp()
{
    Iec104ClientController controller;
    auto *client = controller.findChild<PowerComm::Iec104::Iec104Client *>();
    QVERIFY(client);
    PowerComm::Iec104::PointSample sample;
    sample.ioa = 1001;
    sample.typeId = 1;
    sample.timestamp.kind = PowerComm::Iec104::TimestampKind::Cp56Time2a;
    sample.timestamp.date = QDate(2020, 1, 1);
    sample.timestamp.time = QTime(12, 30);
    client->pointSampleReceived(sample);
    QVERIFY(controller.triageInput().timestampFromDevice);
    QVERIFY(controller.triageInput().lastTimestampAgeMs > 0);

    sample.timestamp.invalid = true;
    client->pointSampleReceived(sample);
    QVERIFY(!controller.triageInput().timestampFromDevice);
    QCOMPARE(controller.triageInput().lastTimestampAgeMs, qint64(-1));

    sample.timestamp.invalid = false;
    sample.timestamp.kind = PowerComm::Iec104::TimestampKind::Cp24Time2a;
    client->pointSampleReceived(sample);
    QVERIFY(!controller.triageInput().timestampFromDevice);
    QCOMPARE(controller.triageInput().lastTimestampAgeMs, qint64(-1));

    sample.timestamp.kind = PowerComm::Iec104::TimestampKind::None;
    client->pointSampleReceived(sample);
    QVERIFY(!controller.triageInput().timestampFromDevice);
    QCOMPARE(controller.triageInput().lastTimestampAgeMs, qint64(-1));
}

void Iec104ClientControllerTest::formatsPartialTimestampWithoutInventingDate()
{
    Iec104DataModel model;
    model.updateYx(1001, true, 0,
                   QDateTime(QDate(2000, 1, 1), QTime(0, 7, 12, 345)));
    const QString timestamp = model.index(0).data(Iec104DataModel::TimestampRole).toString();
    QVERIFY(timestamp.contains(QStringLiteral("CP24")));
    QVERIFY(timestamp.contains(QStringLiteral("07:12.345")));
    QVERIFY(!timestamp.contains(QStringLiteral("2000-01-01")));

    model.setPointDefinitions({{1001, 1, 7, QStringLiteral("switch"), {}, {}},
                               {2001, 2, -1, QStringLiteral("measurement"), {}, {}}});
    QCOMPARE(model.pointDefinitionCount(), 2);
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(model.receivedDataCount(), 1);
    QCOMPARE(model.index(0).data(Iec104DataModel::PointNoRole).toInt(), 7);
    QCOMPARE(model.index(1).data(Iec104DataModel::PointNoRole).toInt(), -1);
}

void Iec104ClientControllerTest::languageChangeRefreshesTranslatedColumns()
{
    // ValueRole carries translated text (合/分) for 遥信/遥控 rows: without it the
    // 值 column keeps the previous language even though the model is retranslated.
    Iec104DataModel model;
    model.updateYx(1001, true, 0, {});
    model.updateYc(2001, 12.5f, 0, {});
    QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
    Iec104ClientController controller;
    QSignalSpy commandChanged(&controller, &Iec104ClientController::commandStateChanged);
    QEvent languageChange(QEvent::LanguageChange);
    QCoreApplication::sendEvent(QCoreApplication::instance(), &languageChange);

    QCOMPARE(changed.count(), 1);
    const QList<int> roles = changed.first().at(2).value<QList<int>>();
    QVERIFY(roles.contains(Iec104DataModel::TypeRole));
    QVERIFY(roles.contains(Iec104DataModel::ValueRole));
    QVERIFY(roles.contains(Iec104DataModel::QualityRole));
    QVERIFY(roles.contains(Iec104DataModel::TimestampRole));
    QCOMPARE(commandChanged.count(), 1);
}

void Iec104ClientControllerTest::rejectsInvalidConnectionParameters()
{
    Iec104ClientController controller;
    QVERIFY(!controller.connectToServer(QStringLiteral("bad address"), 2404));
    QVERIFY(controller.errorText().contains(QStringLiteral("服务器 IP")));
    QVERIFY(!controller.connectToServer(QStringLiteral("127.0.0.1"), 0));
    QVERIFY(controller.errorText().contains(QStringLiteral("1–65535")));
    // 公共地址与本地 IP 走高级设置入口校验，连接本身不再接受这两个参数。
    QVERIFY(!controller.applyAdvancedSettings(65536, QString()).isEmpty());
    QVERIFY(controller.errorText().contains(QStringLiteral("0–65535")));
    QVERIFY(!controller.applyAdvancedSettings(1, QStringLiteral("invalid")).isEmpty());
    QVERIFY(controller.errorText().contains(QStringLiteral("本地 IP")));
    QTRY_COMPARE(controller.logController()->eventModelObject()->rowCount(), 4);
    QCOMPARE(controller.logController()->frameModelObject()->rowCount(), 0);
    for (const auto &record : controller.logController()->eventModelObject()->visibleRecords()) {
        QCOMPARE(record.severity, QStringLiteral("error"));
        QVERIFY(record.sessionId.isEmpty());
    }
}

void Iec104ClientControllerTest::validatesCommonAddressSize()
{
    Iec104ClientController controller;
    QCOMPARE(controller.commonAddressSize(), 2);
    QVERIFY(controller.applyConnectionOptions(1, {}, false, 3000, 1).isEmpty());
    QCOMPARE(controller.commonAddress(), 1);
    QCOMPARE(controller.commonAddressSize(), 1);
    QVERIFY(controller.applyConnectionOptions(254, {}, false, 3000, 1).isEmpty());
    for (const int invalidAddress : {0, 255, 65535}) {
        QVERIFY(!controller.applyConnectionOptions(invalidAddress, {}, false, 3000, 1).isEmpty());
        QCOMPARE(controller.commonAddress(), 254);
        QCOMPARE(controller.commonAddressSize(), 1);
    }
    for (const int invalidSize : {0, 3}) {
        QVERIFY(!controller.applyConnectionOptions(1, {}, false, 3000, invalidSize).isEmpty());
        QCOMPARE(controller.commonAddress(), 254);
        QCOMPARE(controller.commonAddressSize(), 1);
    }
    QVERIFY(controller.applyConnectionOptions(65535, {}, false, 3000, 2).isEmpty());
    QCOMPARE(controller.commonAddressSize(), 2);
    QCOMPARE(controller.commonAddress(), 65535);

    QSettings settings;
    settings.setValue(QStringLiteral("protocols/iec104/client/commonAddressSize"), 1);
    settings.sync();
    Iec104ClientController invalidCombination;
    QCOMPARE(invalidCombination.commonAddress(), 65535);
    QCOMPARE(invalidCombination.commonAddressSize(), 2);
    settings.setValue(QStringLiteral("protocols/iec104/client/commonAddressSize"), 3);
    settings.sync();
    Iec104ClientController invalidLength;
    QCOMPARE(invalidLength.commonAddressSize(), 2);
}

void Iec104ClientControllerTest::reportsProtocolActionsWithoutConnection()
{
    // 总召与链路测试在没有连接时必须给出可见失败反馈，而不是静默调用 Core。
    Iec104ClientController controller;
    QVERIFY(!controller.requestGeneralInterrogation());
    QVERIFY(controller.errorText().contains(QStringLiteral("总召")));
    QVERIFY(!controller.sendTestFrame());
    QVERIFY(controller.errorText().contains(QStringLiteral("测试链路")));

    // 提示同时写入通信日志，且通道标识必须保留：这是 LogEndpoint 工厂的职责，
    // 一旦被误构造成空通道，记录会被通信日志丢弃。
    QTRY_COMPARE(controller.logController()->eventModelObject()->rowCount(), 2);
    for (const auto &record : controller.logController()->eventModelObject()->visibleRecords()) {
        QCOMPARE(record.severity, QStringLiteral("error"));
        QCOMPARE(record.channelId, QStringLiteral("client"));
        QVERIFY(record.sessionId.isEmpty());
        QVERIFY(!record.sourceText.isEmpty());
        QVERIFY(!record.metadata.value(QStringLiteral("connectionState")).toString().isEmpty());
    }
}

void Iec104ClientControllerTest::savingConfigurationCancelsPendingReconnect()
{
    QTcpServer portProbe;
    QVERIFY(portProbe.listen(QHostAddress::LocalHost, 0));
    const quint16 unavailablePort = portProbe.serverPort();
    portProbe.close();

    Iec104ClientController controller;
    const QString originalAddress = controller.serverAddress();
    const int originalPort = controller.serverPort();
    // connectToServer now refuses to start without a loaded point table;
    // supply a dummy YK row so the retry-queueing branch can run.
    primeClientPointTable(controller, {{9999, QStringLiteral("YK")}});
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), unavailablePort));
    QTRY_VERIFY_WITH_TIMEOUT(controller.retryPending(), 5000);

    const int originalCommonAddress = controller.commonAddress();
    const QString originalLocalAddress = controller.localAddress();
    QVERIFY(!controller.applyAdvancedSettings(7, QStringLiteral("127.0.0.1")).isEmpty());
    QVERIFY(controller.errorText().contains(QStringLiteral("重连")));
    QCOMPARE(controller.commonAddress(), originalCommonAddress);
    QCOMPARE(controller.localAddress(), originalLocalAddress);

    const int previousEvents = controller.logController()->eventModelObject()->rowCount();
    QVERIFY(!controller.connectToServer(QStringLiteral("bad address"), 2404));
    QTRY_VERIFY(controller.logController()->eventModelObject()->rowCount() > previousEvents);
    const auto validationRecord = controller.logController()->eventModelObject()
                                      ->visibleRecords().constLast();
    QVERIFY(validationRecord.sessionId.isEmpty());
    QVERIFY(validationRecord.remoteEndpoint.isEmpty());

    QVERIFY(controller.saveConfiguration(QStringLiteral("127.0.0.2"), 2404));
    QVERIFY(!controller.retryPending());
    QCOMPARE(controller.serverAddress(), QStringLiteral("127.0.0.2"));
    QTest::qWait(5200);
    QVERIFY(!controller.connecting());
    QVERIFY(!controller.retryPending());
    QVERIFY(controller.saveConfiguration(originalAddress, originalPort));
}

void Iec104ClientControllerTest::connectsAndReceivesGeneralInterrogationData()
{
    QTcpServer portProbe;
    QVERIFY(portProbe.listen(QHostAddress::LocalHost, 0));
    const quint16 port = portProbe.serverPort();
    portProbe.close();

    PowerComm::Iec104::Iec104Server server;
    server.setPointValue(1001, 1, true, 0.0f);
    server.setPointValue(2001, 2, false, 12.5f);
    server.start(QStringLiteral("127.0.0.1"), port, 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);

    Iec104ClientController controller;
    // Match server's published YX/YC rows so the client subscribes to both
    // and receives the spontaneous + interrogation values back.
    primeClientPointTable(controller, {{1001, QStringLiteral("YX")},
                                       {2001, QStringLiteral("YC")}});
    // 本地绑定与公共地址属会话级高级设置：显式绑定回环地址验证链路仍生效。
    QVERIFY(controller.applyAdvancedSettings(1, QStringLiteral("127.0.0.1")).isEmpty());
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(controller.totalDataCount(), 2, 5000);
    QTRY_COMPARE_WITH_TIMEOUT(controller.receivedDataCount(), 2, 5000);
    QVERIFY(controller.receiveCount() > 0);
    QVERIFY(controller.sendCount() > 0);

    auto *log = controller.logController();
    QTRY_VERIFY(log->eventModelObject()->rowCount() > 0);
    QTRY_VERIFY(log->frameModelObject()->rowCount() > 0);
    log->setFrameDirectionFilter(QStringLiteral("TX"));
    QTRY_VERIFY(log->frameModelObject()->rowCount() > 0);
    log->setFrameDirectionFilter(QStringLiteral("RX"));
    QTRY_VERIFY(log->frameModelObject()->rowCount() > 0);
    log->setFrameDirectionFilter({});
    for (const auto &frame : log->frameModelObject()->visibleRecords()) {
        QCOMPARE(frame.protocol, QStringLiteral("IEC104"));
        QCOMPARE(frame.channelId, QStringLiteral("client"));
        QCOMPARE(frame.sessionId, QStringLiteral("1"));
        QCOMPARE(frame.remoteEndpoint, QStringLiteral("127.0.0.1:%1").arg(port));
        QVERIFY(!frame.rawBytes.isEmpty());
        QCOMPARE(frame.originalByteCount, frame.rawBytes.size());
    }

    auto *model = controller.realTimeDataModel();
    QCOMPARE(model->rowCount(), 2);
    controller.setTypeFilter(QStringLiteral("yc"));
    QCOMPARE(controller.visibleDataCount(), 1);
    QCOMPARE(model->data(model->index(0, 0), Iec104DataModel::IoaRole).toUInt(),
             quint32(2001));
    controller.clearData();
    // clearData() keeps the loaded point-table definitions (no real-data rows
    // remain), so the row count equals the number of definitions we primed.
    QCOMPARE(controller.totalDataCount(), 2);
    QCOMPARE(controller.receivedDataCount(), 0);

    controller.disconnectFromServer();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connected(), 3000);
    // 主动断开是正常结束：排查结论必须是"已手动断开"，不能是"连接无响应/STARTDT 未确认"。
    QCOMPARE(controller.triageSceneKey(), QStringLiteral("manual-disconnect"));
    const int previousFrames = log->frameModelObject()->rowCount();
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);
    QTRY_VERIFY(log->frameModelObject()->rowCount() > previousFrames);
    log->setSessionFilter(QStringLiteral("2"));
    QTRY_VERIFY(log->frameModelObject()->rowCount() > 0);
    for (const auto &frame : log->frameModelObject()->visibleRecords())
        QCOMPARE(frame.sessionId, QStringLiteral("2"));
    controller.disconnectFromServer();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connected(), 3000);

    // 排查结论的证据入口放在最后：定位会改动日志筛选，避免影响前面的计数断言。
    const QVariantList evidence = controller.triageEvidence();
    QVERIFY(!evidence.isEmpty());
    QCOMPARE(evidence.first().toMap().value(QStringLiteral("kind")).toString(),
             QStringLiteral("correlation"));
    QVERIFY(controller.locateTriageEvidence(0));

    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 3000);
}

void Iec104ClientControllerTest::oneByteCommonAddressInterrogation()
{
    QTcpServer portProbe;
    QVERIFY(portProbe.listen(QHostAddress::LocalHost, 0));
    const quint16 port = portProbe.serverPort();
    portProbe.close();

    PowerComm::Iec104::Iec104Server server;
    QVERIFY(server.setCommonAddressSize(1));
    server.setPointValue(1001, 1, true, 0.0f);
    server.start(QStringLiteral("127.0.0.1"), port, 254);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);

    Iec104ClientController controller;
    primeClientPointTable(controller, {{1001, QStringLiteral("YX")}});
    QVERIFY(controller.applyConnectionOptions(254, {}, false, 3000, 1).isEmpty());
    QSignalSpy completed(&controller, &Iec104ClientController::generalInterrogationCompleted);
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(completed.count(), 1, 5000);
    QCOMPARE(completed.first().at(0).toInt(), 1);
    QVERIFY(controller.requestGeneralInterrogation());
    QTRY_COMPARE_WITH_TIMEOUT(completed.count(), 2, 5000);
    QCOMPARE(completed.at(1).at(0).toInt(), 1);

    controller.disconnectFromServer();
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 3000);
}

void Iec104ClientControllerTest::notifiesGeneralInterrogationCompletion()
{
    QTcpServer portProbe;
    QVERIFY(portProbe.listen(QHostAddress::LocalHost, 0));
    const quint16 port = portProbe.serverPort();
    portProbe.close();

    PowerComm::Iec104::Iec104Server server;
    server.setPointValue(1001, 1, true, 0.0f);
    server.start(QStringLiteral("127.0.0.1"), port, 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);

    Iec104ClientController controller;
    primeClientPointTable(controller, {{1001, QStringLiteral("YX")},
                                       {24577, QStringLiteral("YK")},
                                       {25089, QStringLiteral("YT")}});
    QVERIFY(controller.applyAdvancedSettings(1, QStringLiteral("127.0.0.1")).isEmpty());
    QSignalSpy completed(&controller, &Iec104ClientController::generalInterrogationCompleted);
    QSignalSpy scrollRequests(&controller, &Iec104ClientController::dataAutoScrollRequested);
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);

    // 连接后的自动总召与随后的手动总召都必须各上报一次完成，并带上已接收点数；
    // 界面靠该信号给出可见提示，不能只更新左侧状态行。
    QTRY_COMPARE_WITH_TIMEOUT(completed.count(), 1, 5000);
    QCOMPARE(completed.first().at(0).toInt(), 1);
    QCOMPARE(controller.triageDetails().value(QStringLiteral("definedCount")).toInt(), 1);
    QCOMPARE(controller.triageDetails().value(QStringLiteral("matchedCount")).toInt(), 1);
    QCOMPARE(controller.triageDetails().value(QStringLiteral("missingCount")).toInt(), 0);
    QVERIFY(!controller.copyTriageMissingList());

    QVERIFY(controller.requestGeneralInterrogation());
    QTRY_COMPARE_WITH_TIMEOUT(completed.count(), 2, 5000);
    QCOMPARE(completed.at(1).at(0).toInt(), 1);
    QVERIFY(scrollRequests.isEmpty());

    controller.disconnectFromServer();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connected(), 3000);
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 3000);
}

void Iec104ClientControllerTest::separatesStationInterrogationFromSpontaneousAndCommands()
{
    using namespace PowerComm::Iec104;
    QTcpServer listener;
    QVERIFY(listener.listen(QHostAddress::LocalHost));
    Iec104ClientController controller;
    // YX and YC may share an IOA but are separate point definitions.
    primeClientPointTable(controller, {{1001, QStringLiteral("YX")},
                                       {1001, QStringLiteral("YC")},
                                       {1002, QStringLiteral("YX")},
                                       {1003, QStringLiteral("YC")},
                                       {24577, QStringLiteral("YK")},
                                       {25089, QStringLiteral("YT")}});
    controller.setTypeFilter(QStringLiteral("yx"));
    QSignalSpy scrollRequests(&controller, &Iec104ClientController::dataAutoScrollRequested);
    QVERIFY(controller.applyConnectionOptions(1, {}, false, 3000, 2).isEmpty());
    auto *core = controller.findChild<Iec104Client *>();
    QVERIFY(core);
    QSignalSpy frames(core, &Iec104Client::frameObservedDetailed);
    QSignalSpy completed(&controller, &Iec104ClientController::generalInterrogationCompleted);
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), listener.serverPort()));
    QTRY_VERIFY_WITH_TIMEOUT(listener.hasPendingConnections(), 5000);
    QTcpSocket *peer = listener.nextPendingConnection();
    QVERIFY(peer);
    const QByteArray start = QByteArray::fromHex("68040b000000");
    QCOMPARE(peer->write(start), qint64(start.size()));
    const auto sentStationRequest = [&frames] {
        for (const auto &args : frames) {
            const auto frame = args.at(0).value<FrameObservation>();
            if (frame.sent && frame.requestId != 0
                && frame.exchangeKind == ExchangeKind::GeneralInterrogation)
                return true;
        }
        return false;
    };
    QTRY_VERIFY_WITH_TIMEOUT(sentStationRequest(), 5000);

    // A compliant, benign peer returns one YX and one YC at the same IOA.
    // Spontaneous, test and different-station samples cannot fill gaps.
    quint8 send = 0;
    const auto sendAsdu = [&](const char *hex) {
        const QByteArray asdu = QByteArray::fromHex(hex);
        QByteArray apdu = QByteArray::fromHex("680000000200");
        apdu[1] = char(asdu.size() + 4);
        apdu[2] = char(send++ * 2);
        apdu += asdu;
        QCOMPARE(peer->write(apdu), qint64(apdu.size()));
    };
    sendAsdu("64010700010000000014");         // activation confirmation
    sendAsdu("010114000100e9030001");         // YX 1001, station interrogation
    sendAsdu("0d0114000100e903000000484100"); // YC 1001, station interrogation
    sendAsdu("010114000100e9030001");         // duplicate YX, still one point
    sendAsdu("010103000100ea030001");         // YX 1002, spontaneous
    sendAsdu("010194000100ea030001");         // YX 1002, test
    sendAsdu("010114000200ea030001");         // YX 1002, other station
    sendAsdu("010114000100eb030001");         // YX 1003, not the expected YC
    sendAsdu("64010a00010000000014");         // activation termination

    QTRY_COMPARE_WITH_TIMEOUT(completed.size(), 1, 5000);
    QCOMPARE(completed.first().at(0).toInt(), 3);
    const QVariantMap details = controller.triageDetails();
    QVERIFY(details.value(QStringLiteral("interrogationCompleted")).toBool());
    QCOMPARE(details.value(QStringLiteral("definedCount")).toInt(), 4);
    QCOMPARE(details.value(QStringLiteral("receivedCount")).toInt(), 3);
    QCOMPARE(details.value(QStringLiteral("matchedCount")).toInt(), 2);
    QCOMPARE(details.value(QStringLiteral("missingCount")).toInt(), 2);
    QCOMPARE(details.value(QStringLiteral("windowSpontaneousCount")).toInt(), 1);
    QCOMPARE(details.value(QStringLiteral("qualityValid")).toInt(), 4);
    QCOMPARE(controller.triageSceneKey(), QStringLiteral("gi-partial"));
    QCOMPARE(scrollRequests.count(), 1);
    const auto target = scrollRequests.first().first().value<QPersistentModelIndex>();
    QCOMPARE(target.model(), controller.realTimeDataModel());
    QCOMPARE(target.data(Iec104DataModel::IoaRole).toUInt(), 1002u);

    controller.disconnectFromServer();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connected(), 3000);
}

void Iec104ClientControllerTest::autoScrollIgnoresStationInterrogation()
{
    using namespace PowerComm::Iec104;
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl("qrc:/qt/qml/PowerComm/IEC104/Iec104Page.qml"));
    QQuickWindow window;
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(page.data());
    auto *controller = page->findChild<Iec104ClientController *>();
    auto *view = page->findChild<QQuickItem *>("lsv_104_realtime_data");
    QVERIFY(item && controller && view);
    auto *client = controller->findChild<Iec104Client *>();
    QVERIFY(client);
    window.resize(1200, 720);
    item->setParentItem(window.contentItem());
    item->setSize(window.size());
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QVERIFY(!page->property("autoScroll").toBool());
    QVERIFY(page->setProperty("autoScroll", true));
    QTRY_VERIFY(view->isVisible() && view->height() > 0);

    const auto receive = [client](quint32 ioa, CauseOfTransmission cause, bool on) {
        PointSample sample;
        sample.typeId = 1;
        sample.commonAddress = 1;
        sample.ioa = ioa;
        sample.singlePoint = on;
        sample.causeOfTransmission = toValue(cause);
        client->pointSampleReceived(sample);
    };
    // 首次总召动态发现整屏以外的点，等待自动滚动定时器有机会触发。
    for (quint32 ioa = 1; ioa <= 80; ++ioa)
        receive(ioa, CauseOfTransmission::InterrogatedByStation, false);
    QTRY_COMPARE(view->property("count").toInt(), 80);
    QTRY_VERIFY(view->property("contentHeight").toReal() > view->height());
    QTest::qWait(120);
    QVERIFY(view->property("atYBeginning").toBool());

    // 同一轮定时器内，后续总召应答不能覆盖自发上送的定位目标。
    receive(80, CauseOfTransmission::Spontaneous, true);
    receive(1, CauseOfTransmission::InterrogatedByStation, true);
    QTRY_VERIFY(view->property("atYEnd").toBool());
    const auto first = controller->realTimeDataModel()->index(0, 0);
    QVERIFY(first.data(Iec104DataModel::ValueOnRole).toBool());

    // 再次总召更新已有行和历史，保留当前浏览位置。
    receive(1, CauseOfTransmission::InterrogatedByStation, false);
    QTest::qWait(120);
    QVERIFY(view->property("atYEnd").toBool());
    QCOMPARE(controller->eventHistoryCount(), 83);
    QVERIFY(!first.data(Iec104DataModel::ValueOnRole).toBool());

    QVERIFY(page->setProperty("autoScroll", false));
    receive(1, CauseOfTransmission::Spontaneous, true);
    QTest::qWait(120);
    QVERIFY(view->property("atYEnd").toBool());
}

void Iec104ClientControllerTest::autoScrollTracksFilteredPoint()
{
    using namespace PowerComm::Iec104;
    Iec104ClientController controller;
    auto *client = controller.findChild<Iec104Client *>();
    QVERIFY(client);
    controller.setTypeFilter(QStringLiteral("yc"));
    controller.setDataColumnFilter(5, QStringLiteral("12.5"));
    QSignalSpy requests(&controller, &Iec104ClientController::dataAutoScrollRequested);
    const auto receive = [client](quint32 ioa, double value, CauseOfTransmission cause) {
        PointSample sample;
        sample.typeId = 13;
        sample.ioa = ioa;
        sample.measurement = value;
        sample.causeOfTransmission = toValue(cause);
        client->pointSampleReceived(sample);
    };
    receive(1, 0, CauseOfTransmission::Spontaneous);
    QVERIFY(requests.isEmpty());
    receive(2, 12.5, CauseOfTransmission::Spontaneous);
    QCOMPARE(requests.count(), 1);
    const auto target = requests.first().first().value<QPersistentModelIndex>();
    QCOMPARE(target.row(), 0);

    // 总召使前一行通过筛选，原定位目标仍是同一个点。目标移出筛选时取消定位。
    receive(1, 12.5, CauseOfTransmission::InterrogatedByStation);
    QCOMPARE(target.row(), 1);
    QCOMPARE(target.data(Iec104DataModel::IoaRole).toUInt(), 2u);
    receive(2, 0, CauseOfTransmission::InterrogatedByStation);
    QVERIFY(!target.isValid());
    controller.setTypeFilter(QStringLiteral("yx"));
    receive(1, 12.5, CauseOfTransmission::Spontaneous);
    QCOMPARE(requests.count(), 1);
}

void Iec104ClientControllerTest::triageUsesStructuredStages_data()
{
    QTest::addColumn<bool>("negative");
    QTest::newRow("positive-and-ambiguous-retry") << false;
    QTest::newRow("negative") << true;
}

void Iec104ClientControllerTest::triageUsesStructuredStages()
{
    using namespace PowerComm::Iec104;
    using Confirmation = Iec104Triage::InterrogationConfirmation;
    QFETCH(bool, negative);
    QTcpServer listener;
    QVERIFY(listener.listen(QHostAddress::LocalHost));
    Iec104ClientController controller;
    primeClientPointTable(controller, {{1001, QStringLiteral("YX")}});
    auto *core = controller.findChild<Iec104Client *>();
    QVERIFY(core);
    core->setAutoReconnect(false);
    QSignalSpy frames(core, &Iec104Client::frameObservedDetailed);
    const auto sentGi = [&frames](quint64 after) {
        for (const auto &args : frames) {
            const auto frame = args.at(0).value<FrameObservation>();
            if (frame.sent && frame.requestId != 0 && frame.requestId != after
                && frame.exchangeKind == ExchangeKind::GeneralInterrogation)
                return frame;
        }
        return FrameObservation{};
    };
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), listener.serverPort()));
    QTRY_VERIFY_WITH_TIMEOUT(listener.hasPendingConnections(), 5000);
    QTcpSocket *peer = listener.nextPendingConnection();
    QVERIFY(peer);
    QTRY_VERIFY_WITH_TIMEOUT(controller.triageInput().tcpOpened, 5000);
    QVERIFY(!controller.connected()); // TCP 已建立，尚未发送 STARTDT_CON。
    QCOMPARE(controller.triage().value(QStringLiteral("sceneKey")).toString(), QStringLiteral("connecting"));
    QCOMPARE(peer->write(QByteArray::fromHex("68040b000000")), qint64(6));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(sentGi(0).requestId != 0, 5000);
    const auto first = sentGi(0);
    QCOMPARE(controller.triageInput().interrogationConfirmation, Confirmation::Unknown);

    // 未关联、错误代次、错误请求以及测试帧都不能作为当前请求的确认。
    FrameObservation candidate;
    candidate.description = describeFrame(QByteArray::fromHex("680e0000020064010700010000000014"));
    candidate.exchangeKind = ExchangeKind::GeneralInterrogation;
    candidate.sessionId = first.sessionId;
    candidate.requestId = 0;
    core->frameObservedDetailed(candidate);
    candidate.requestId = first.requestId;
    candidate.sessionId = first.sessionId + 1;
    core->frameObservedDetailed(candidate);
    candidate.sessionId = first.sessionId;
    candidate.requestId = first.requestId + 1;
    core->frameObservedDetailed(candidate);
    candidate.requestId = first.requestId;
    candidate.description.test = true;
    core->frameObservedDetailed(candidate);
    QCOMPARE(controller.triageInput().interrogationConfirmation, Confirmation::Unknown);

    const QByteArray confirmation = negative
        ? QByteArray::fromHex("680e0000020064014700010000000014")
        : QByteArray::fromHex("680e0000020064010700010000000014");
    QCOMPARE(peer->write(confirmation), qint64(confirmation.size()));
    QTRY_VERIFY_WITH_TIMEOUT(controller.triageInput().interrogationConfirmation
        == (negative ? Confirmation::Negative : Confirmation::Positive), 5000);
    if (negative) {
        QTRY_COMPARE_WITH_TIMEOUT(controller.triageSceneKey(), QStringLiteral("gi-none"), 5000);
        QVERIFY(controller.triage().value(QStringLiteral("headline")).toString().contains(QStringLiteral("否定确认")));
    } else {
        QCOMPARE(peer->write(QByteArray::fromHex("680e0200020064010a00010000000014")), qint64(16));
        QTRY_VERIFY_WITH_TIMEOUT(!controller.triageInput().interrogationPending, 5000);
        QVERIFY(controller.requestGeneralInterrogation());
        QCOMPARE(controller.triageInput().interrogationConfirmation, Confirmation::Unknown);
        QTRY_VERIFY_WITH_TIMEOUT(sentGi(first.requestId).requestId != 0, 5000);
        // 同连接重复相同总召时 Core 无法排除迟到应答，requestId 为 0。
        QCOMPARE(peer->write(QByteArray::fromHex("680e0400040064010700010000000014")), qint64(16));
        QTRY_VERIFY_WITH_TIMEOUT([&frames] {
            for (const auto &args : frames) {
                const auto frame = args.at(0).value<FrameObservation>();
                if (!frame.sent && frame.description.typeId == 100
                    && frame.description.cause == 7 && frame.description.sendSequence == 2)
                    return frame.requestId == 0;
            }
            return false;
        }(), 5000);
        QCOMPARE(controller.triageInput().interrogationConfirmation, Confirmation::Unknown);

        // 以确定性结果模拟当前请求超时；稍后上报的独立异常不能覆盖这次总召证据。
        const auto second = sentGi(first.requestId);
        const QString giError = QStringLiteral("Current request timeout");
        const QString laterError = QStringLiteral("Separate connection error");
        core->generalInterrogationFinished(second.requestId, {PowerComm::ErrorDomain::Iec104,
            PowerComm::ErrorCode::Timeout, giError, {}});
        core->errorOccurred({PowerComm::ErrorDomain::Iec104,
            PowerComm::ErrorCode::ConnectionFailed, laterError, {}});
        QCOMPARE(controller.triageSceneKey(), QStringLiteral("gi-aborted"));
        const QString reason = controller.triage().value(QStringLiteral("reason")).toString();
        QVERIFY(reason.contains(giError));
        QVERIFY(!reason.contains(laterError));
        QVERIFY(controller.connectionSummaryDetail().contains(laterError));
    }

    controller.disconnectFromServer();
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), listener.serverPort()));
    QVERIFY(controller.connecting());
    QCOMPARE(controller.triageInput().interrogationConfirmation, Confirmation::Unknown);
    QVERIFY(controller.triageInput().interrogationError.isEmpty());
    ProtocolDiagnostic stale;
    stale.reason = DiagnosticReason::ClientTcpOpened;
    stale.sessionId = first.sessionId;
    core->diagnosticOccurred(stale);
    QVERIFY(!controller.triageInput().tcpOpened);
    QTRY_VERIFY_WITH_TIMEOUT(listener.hasPendingConnections(), 5000);
    QTcpSocket *next = listener.nextPendingConnection();
    QVERIFY(next);
    QTRY_VERIFY_WITH_TIMEOUT(controller.triageInput().tcpOpened, 5000);
    core->frameObservedDetailed(candidate); // 旧连接确认不能污染新连接。
    QCOMPARE(controller.triageInput().interrogationConfirmation, Confirmation::Unknown);
    next->disconnectFromHost(); // TCP 已建立，但对端未确认 STARTDT 就断开。
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connecting() && !controller.connected(), 5000);
    QCOMPARE(controller.triageSceneKey(), QStringLiteral("startdt"));
    QVERIFY(controller.triage().value(QStringLiteral("headline")).toString()
                .contains(QStringLiteral("未观察到 STARTDT 确认")));
    controller.disconnectFromServer();
}

void Iec104ClientControllerTest::generalInterrogationResultsKeepRequestSession_data()
{
    QTest::addColumn<QString>("result");
    QTest::newRow("success") << QStringLiteral("success");
    QTest::newRow("timeout-after-duplicate-request") << QStringLiteral("timeout");
    QTest::newRow("negative-confirmation") << QStringLiteral("negative");
    QTest::newRow("disconnect") << QStringLiteral("disconnect");
    QTest::newRow("reconnect-before-old-completion") << QStringLiteral("reconnect");
}

void Iec104ClientControllerTest::generalInterrogationResultsKeepRequestSession()
{
    QFETCH(QString, result);
    QTcpServer portProbe;
    QVERIFY(portProbe.listen(QHostAddress::LocalHost));
    const quint16 port = portProbe.serverPort();
    portProbe.close();
    PowerComm::Iec104::Iec104Server server;
    server.setPointValue(1001, 1, true, 0.0f);
    server.setResponseOptions(result != QStringLiteral("negative"), true);
    server.start(QStringLiteral("127.0.0.1"), port, 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);

    Iec104ClientController controller;
    primeClientPointTable(controller, {{1001, QStringLiteral("YX")}});
    QVERIFY(controller.applyAdvancedSettings(1, QStringLiteral("127.0.0.1")).isEmpty());
    auto *core = controller.findChild<PowerComm::Iec104::Iec104Client *>();
    QVERIFY(core);
    core->setAutoReconnect(false);
    QSignalSpy completed(core, &PowerComm::Iec104::Iec104Client::generalInterrogationFinished);
    auto *log = controller.logController();
    log->setBufferingLimits(1000, 1000, 1);
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(completed.count(), 1, 5000);
    const auto automaticResult = completed.first().at(1).value<PowerComm::Error>();
    QCOMPARE(automaticResult.isError(), result == QStringLiteral("negative"));
    if (automaticResult.isError()) {
        log->setSessionFilter(QStringLiteral("1"));
        log->setEventSeverityFilter(QStringLiteral("error"));
        QTRY_COMPARE(log->eventCount(), 1);
        QCOMPARE(log->eventModelObject()->visibleRecords().first().remoteEndpoint,
                 QStringLiteral("127.0.0.1:%1").arg(port));
    }
    log->clearEvents();
    completed.clear();
    QVERIFY(controller.requestGeneralInterrogation());

    QTcpServer nextEndpoint;
    bool reconnected = false;
    if (result == QStringLiteral("timeout")) {
        // 拒绝重复提交不能覆盖原请求的日志上下文。直接触发定时器槽，避免等待 30 秒。
        QVERIFY(!controller.requestGeneralInterrogation());
        QVERIFY(QMetaObject::invokeMethod(core, "onGITimeout", Qt::DirectConnection));
    } else if (result == QStringLiteral("disconnect")) {
        controller.disconnectFromServer();
    } else if (result == QStringLiteral("reconnect")) {
        QVERIFY(nextEndpoint.listen(QHostAddress::LocalHost));
        connect(&controller, &Iec104ClientController::connectionStateChanged, &controller, [&] {
            if (reconnected || controller.connected() || controller.connecting())
                return;
            reconnected = true;
            QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), nextEndpoint.serverPort()));
        });
        // Core 先同步发断线状态，再发旧请求结果；回调里换端点重连覆盖这一边界。
        controller.disconnectFromServer();
        QVERIFY(reconnected);
        QCOMPARE(controller.serverPort(), int(nextEndpoint.serverPort()));
        QVERIFY(controller.errorText().isEmpty());
    }
    QTRY_COMPARE_WITH_TIMEOUT(completed.count(), 1, 5000);
    const quint64 requestId = completed.first().at(0).toULongLong();
    const auto error = completed.first().at(1).value<PowerComm::Error>();
    QCOMPARE(error.isError(), result != QStringLiteral("success"));
    log->setSessionFilter(QStringLiteral("1"));
    log->setEventSeverityFilter(QStringLiteral("error"));
    QTRY_COMPARE(log->pendingEventCount(), 0);
    QCOMPARE(log->eventCount(), error.isError() ? 1 : 0);
    if (error.isError()) {
        const auto record = log->eventModelObject()->visibleRecords().first();
        QCOMPARE(record.channelId, QStringLiteral("client"));
        QCOMPARE(record.sessionId, QStringLiteral("1"));
        QCOMPARE(record.remoteEndpoint, QStringLiteral("127.0.0.1:%1").arg(port));
        QCOMPARE(record.localEndpoint, QStringLiteral("127.0.0.1"));
        QCOMPARE(record.detail, error.message);
        QCOMPARE(record.metadata.value(QStringLiteral("requestId")).toString(), QString::number(requestId));
        QCOMPARE(record.metadata.value(QStringLiteral("errorDomain")).toInt(), int(error.domain));
        QCOMPARE(record.metadata.value(QStringLiteral("errorCode")).toInt(), int(error.code));
        QCOMPARE(record.metadata.value(QStringLiteral("errorContext")).toMap(), error.context);
        QCOMPARE(record.metadata.value(QStringLiteral("sessionGroupId")).toString(), QStringLiteral("iec104-client-1"));
        QCOMPARE(record.metadata.value(QStringLiteral("connectionAttempt")).toULongLong(), quint64(1));
        QVERIFY(!record.correlationId.isEmpty());
        QVERIFY(!record.sourceText.isEmpty());
    }
    if (reconnected) {
        log->setSessionFilter(QStringLiteral("2"));
        QCOMPARE(log->eventCount(), 0);
        QVERIFY(controller.errorText().isEmpty());
        QVERIFY(controller.connectionSummary().contains(QStringLiteral("会话 2")));
        QVERIFY(!controller.connectionSummaryDetail().contains(QStringLiteral("最近异常")));
    }
    // Core 保证单次结果；重复或未知结果不能再产生记录或覆盖当前状态。
    const int count = log->eventTotalCount();
    const QString previousError = controller.errorText();
    const QString previousConnectionSummary = controller.connectionSummary();
    const QString previousConnectionDetail = controller.connectionSummaryDetail();
    core->generalInterrogationFinished(requestId,
        {PowerComm::ErrorDomain::Iec104, PowerComm::ErrorCode::Timeout,
         QStringLiteral("duplicate result"), {}});
    QCOMPARE(log->pendingEventCount(), 0);
    QCOMPARE(log->eventTotalCount(), count);
    QCOMPARE(controller.errorText(), previousError);
    QCOMPARE(controller.connectionSummary(), previousConnectionSummary);
    QCOMPARE(controller.connectionSummaryDetail(), previousConnectionDetail);

    controller.disconnectFromServer();
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 3000);
}

void Iec104ClientControllerTest::connectPersistsLastUsedSettings()
{
    QTcpServer portProbe;
    QVERIFY(portProbe.listen(QHostAddress::LocalHost, 0));
    const quint16 port = portProbe.serverPort();
    portProbe.close();

    Iec104ClientController controller;
    primeClientPointTable(controller, {{1, QStringLiteral("YX")}});
    // 无需真实对端：点击连接即应把完整连接配置写入设置，包括高级参数。
    QVERIFY(controller.applyAdvancedSettings(7, QString()).isEmpty());
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QCOMPARE(controller.commonAddress(), 7);
    controller.disconnectFromServer();

    Iec104ClientController reloaded;
    QCOMPARE(reloaded.serverAddress(), QStringLiteral("127.0.0.1"));
    QCOMPARE(reloaded.serverPort(), int(port));
    // 公共地址随连接配置保存：现场通常固定连接同一装置，重启后不必重填。
    QCOMPARE(reloaded.commonAddress(), 7);
}

void Iec104ClientControllerTest::restoresConnectionOptionsAndLastPointTable()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("restored-points.csv"));
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        const QByteArray csv("ioa,name,type\n1001,point1,YX\n");
        QCOMPARE(file.write(csv), qint64(csv.size()));
    }

    {
        Iec104ClientController controller;
        QVERIFY(controller.importPointTable(QUrl::fromLocalFile(path)));
        QTRY_VERIFY(!controller.importing());
        QCOMPARE(controller.pointDefinitionCount(), 1);
        // 高级选项在“确定”时立即持久化，不依赖随后是否点击连接。
        QVERIFY(controller.applyConnectionOptions(
            9, QStringLiteral("127.0.0.1"), false, 3000, 1).isEmpty());
        QVERIFY(controller.saveConfiguration(QStringLiteral("10.0.0.9"), 2405));
    }

    Iec104ClientController restored;
    // 启动后自动恢复上次点表，无需重新导入即可直接连接。
    QTRY_COMPARE(restored.pointDefinitionCount(), 1);
    QCOMPARE(restored.pointTableName(), QStringLiteral("restored-points.csv"));
    QCOMPARE(restored.serverAddress(), QStringLiteral("10.0.0.9"));
    QCOMPARE(restored.serverPort(), 2405);
    QCOMPARE(restored.commonAddress(), 9);
    QCOMPARE(restored.commonAddressSize(), 1);
    QCOMPARE(restored.localAddress(), QStringLiteral("127.0.0.1"));
    QCOMPARE(restored.autoReconnect(), false);
    QCOMPARE(restored.reconnectIntervalMs(), 3000);

    // 点表被移动或删除时保持空点表，且不产生错误事件：这不是用户本次操作的失败。
    QVERIFY(QFile::remove(path));
    Iec104ClientController missing;
    QTest::qWait(200);
    QCOMPARE(missing.pointDefinitionCount(), 0);
    QVERIFY(missing.errorText().isEmpty());
    QCOMPARE(missing.logController()->eventTotalCount(), 0);
}

void Iec104ClientControllerTest::reconnectsAutomaticallyAfterServerRestart()
{
    // Core 负责自动重连（间隔 5s）：服务端重启后链路必须自行恢复，
    // 而不是停在“等待自动重连”状态。
    QTcpServer portProbe;
    QVERIFY(portProbe.listen(QHostAddress::LocalHost, 0));
    const quint16 port = portProbe.serverPort();
    portProbe.close();

    PowerComm::Iec104::Iec104Server server;
    server.setPointValue(3001, 1, true, 0.0f);
    server.start(QStringLiteral("127.0.0.1"), port, 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);

    Iec104ClientController controller;
    primeClientPointTable(controller, {{3001, QStringLiteral("YX")}});
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);

    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connected(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(controller.retryPending(), 10000);

    server.start(QStringLiteral("127.0.0.1"), port, 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 30000);
    QVERIFY(!controller.retryPending());

    controller.disconnectFromServer();
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 3000);
}

void Iec104ClientControllerTest::executesRemoteControlAndSetpoint()
{
    QTcpServer portProbe;
    QVERIFY(portProbe.listen(QHostAddress::LocalHost, 0));
    const quint16 port = portProbe.serverPort();
    portProbe.close();

    PowerComm::Iec104::Iec104Server server;
    server.setPointValue(6001, PointType::YX, false, 0.0f);
    server.setCommandMapping(6001, PointType::YK, 6001);
    server.setPointValue(6101, PointType::YC, false, 110.0f);
    server.setCommandMapping(6101, PointType::YT, 6101);
    server.start(QStringLiteral("127.0.0.1"), port, 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);

    Iec104ClientController controller;
    QSignalSpy autoDismiss(&controller,
                           &Iec104ClientController::commandAutoDismissRequested);
    // The CSV parser only recognises YX/YC/YK; commands themselves don't consult
    // the table — a dummy row for each IOA is enough to unlock connect.
    primeClientPointTable(controller, {{6001, QStringLiteral("YK")},
                                       {6101, QStringLiteral("YK")}});
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);

    QVERIFY(controller.prepareCommand(6001, PointType::YK));
    QMap<QString, QString> operations;
    const auto assertCommandAssociation = [&](int expectedFrames) {
        auto *log = controller.logController();
        const QString correlation = controller.commandCorrelationId();
        QVERIFY(!correlation.isEmpty());
        log->setEventCategoryFilter(QStringLiteral("command"));
        log->setEventSearchText(correlation);
        QTRY_COMPARE(log->eventCount(), 2);
        const auto events = log->eventModelObject()->visibleRecords();
        const quint64 requestId = events.last().metadata.value("requestId").toULongLong();
        QVERIFY(requestId != 0);
        QCOMPARE(events.first().metadata.value("requestId").toULongLong(), requestId);
        QVERIFY(!events.last().metadata.value("operationId").toString().isEmpty());
        operations.insert(correlation, events.last().metadata.value("operationId").toString());
        log->selectEventRow(1);
        log->showRelatedFrames();
        QTRY_COMPARE(log->frameCount(), expectedFrames);
        int tx = 0;
        int rx = 0;
        for (const auto &frame : log->frameModelObject()->visibleRecords()) {
            QCOMPARE(frame.correlationId, correlation);
            QCOMPARE(frame.metadata.value("requestId").toULongLong(), requestId);
            if (frame.direction == QStringLiteral("TX")) ++tx;
            if (frame.direction == QStringLiteral("RX")) ++rx;
        }
        QCOMPARE(tx, 1);
        QCOMPARE(rx, expectedFrames - 1);
        log->resetFilters();
    };
    QVERIFY(controller.sendRemoteSelect(true));
    QVERIFY(controller.commandBusy());
    auto *coreClient = controller.findChild<PowerComm::Iec104::Iec104Client *>();
    QVERIFY(coreClient);
    const QByteArray unrelatedFrame = QByteArray::fromHex("680443000000");
    PowerComm::Iec104::FrameObservation unrelatedObservation;
    unrelatedObservation.rawBytes = unrelatedFrame;
    unrelatedObservation.description = PowerComm::Iec104::describeFrame(unrelatedFrame);
    coreClient->frameObservedDetailed(unrelatedObservation);
    unrelatedObservation.sent = true;
    coreClient->frameObservedDetailed(unrelatedObservation);
    const auto unrelatedFramesAreUnlinked = [&controller, &unrelatedFrame]() {
        int found = 0;
        for (const auto &frame : controller.logController()->frameModelObject()->visibleRecords()) {
            if (frame.rawBytes != unrelatedFrame) continue;
            if (!frame.correlationId.isEmpty()) return false;
            ++found;
        }
        return found >= 2;
    };
    QTRY_VERIFY(unrelatedFramesAreUnlinked());
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSelected(), 5000);
    const QString selectCorrelation = controller.commandCorrelationId();
    assertCommandAssociation(2);
    QVERIFY(controller.sendRemoteExecute(true));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSucceeded(), 5000);
    QVERIFY(controller.commandCorrelationId() != selectCorrelation);
    assertCommandAssociation(2);
    QCOMPARE(operations.value(selectCorrelation), operations.value(controller.commandCorrelationId()));
    QCOMPARE(autoDismiss.size(), 1);
    QVERIFY(controller.commandResultText().contains(QStringLiteral("等待遥信或遥测回读")));
    const QString remoteCorrelation = controller.commandCorrelationId();
    QVERIFY(!remoteCorrelation.isEmpty());
    QVERIFY(controller.resetCommand());

    QVERIFY(controller.prepareCommand(6101, PointType::YT));
    QVERIFY(controller.sendSetpointSelect(112.5));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSelected(), 5000);
    assertCommandAssociation(2);
    QVERIFY(controller.sendSetpointExecute(112.5));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSucceeded(), 5000);
    assertCommandAssociation(2);
    QCOMPARE(autoDismiss.size(), 2);
    QVERIFY(controller.commandCorrelationId() != remoteCorrelation);

    QTRY_VERIFY(controller.logController()->eventModelObject()->rowCount() > 0);
    bool foundCorrelatedCommand = false;
    for (const auto &event : controller.logController()->eventModelObject()->visibleRecords()) {
        if (event.categoryKey == QStringLiteral("command")
            && !event.correlationId.isEmpty()) {
            foundCorrelatedCommand = true;
            QVERIFY(!event.metadata.value(QStringLiteral("requestParameters")).toString().isEmpty());
            QVERIFY(!event.metadata.value(QStringLiteral("requestState")).toString().isEmpty());
            break;
        }
    }
    QVERIFY(foundCorrelatedCommand);

    // 重复完全相同的请求：业务编号独立，RX 保留为无法证明归属，不能吸入迟到应答。
    QVERIFY(controller.resetCommand());
    QVERIFY(controller.prepareCommand(6001, PointType::YK));
    QVERIFY(controller.sendRemoteSelect(true));
    QTRY_VERIFY(controller.commandSelected());
    assertCommandAssociation(1);

    controller.disconnectFromServer();
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 3000);
}

void Iec104ClientControllerTest::setpointRejectsFloatOverflow()
{
    QTcpServer portProbe;
    QVERIFY(portProbe.listen(QHostAddress::LocalHost, 0));
    const quint16 port = portProbe.serverPort();
    portProbe.close();

    PowerComm::Iec104::Iec104Server server;
    server.setPointValue(6101, PointType::YC, false, 110.0f);
    server.setCommandMapping(6101, PointType::YT, 6101);
    server.start(QStringLiteral("127.0.0.1"), port, 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);

    Iec104ClientController controller;
    primeClientPointTable(controller, {{6101, QStringLiteral("YK")}});
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);

    QVERIFY(controller.prepareCommand(6101, PointType::YT));
    // double 有限但超出短浮点量程的值必须被拦截，不得装入 C_SE_NC_1 发上链路。
    QVERIFY(!controller.sendSetpointSelect(1e39));
    QVERIFY(controller.errorText().contains(QStringLiteral("短浮点")));
    QVERIFY(!controller.commandBusy() && !controller.commandSelected()
            && !controller.commandFailed());
    // 拦截不得污染状态机：正常设定值的预置→执行仍可用。
    QVERIFY(controller.sendSetpointSelect(112.5));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSelected(), 5000);
    QVERIFY(controller.sendSetpointExecute(112.5));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSucceeded(), 5000);
    QVERIFY(controller.resetCommand());

    controller.disconnectFromServer();
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 3000);
}

void Iec104ClientControllerTest::cancelCommandRequiresSelectedStage()
{
    QTcpServer portProbe;
    QVERIFY(portProbe.listen(QHostAddress::LocalHost, 0));
    const quint16 port = portProbe.serverPort();
    portProbe.close();

    PowerComm::Iec104::Iec104Server server;
    server.setPointValue(6001, PointType::YX, false, 0.0f);
    server.setCommandMapping(6001, PointType::YK, 6001);
    server.start(QStringLiteral("127.0.0.1"), port, 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);

    Iec104ClientController controller;
    QSignalSpy autoDismiss(&controller,
                           &Iec104ClientController::commandAutoDismissRequested);
    primeClientPointTable(controller, {{6001, QStringLiteral("YK")}});
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);

    // 未预置时不得发送撤销。
    QVERIFY(controller.prepareCommand(6001, PointType::YK));
    QVERIFY(!controller.cancelCommand());
    QVERIFY(!controller.commandBusy());

    // 预置确认后可撤销：装置回撤销确认，命令以成功态收尾并自动收起。
    QVERIFY(controller.sendRemoteSelect(true));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSelected(), 5000);
    QVERIFY(controller.cancelCommand());
    QVERIFY(controller.commandBusy());
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSucceeded(), 5000);
    QCOMPARE(autoDismiss.size(), 1);
    QVERIFY(controller.commandStateText().contains(QStringLiteral("撤销")));
    QVERIFY(controller.commandResultText().contains(QStringLiteral("撤销")));

    // 撤销成功后不允许对同一命令重复撤销。
    QVERIFY(!controller.cancelCommand());
    QVERIFY(controller.resetCommand());

    controller.disconnectFromServer();
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 3000);
}

void Iec104ClientControllerTest::disconnectDuringCommandFailsStateMachine()
{
    QTcpServer portProbe;
    QVERIFY(portProbe.listen(QHostAddress::LocalHost, 0));
    const quint16 port = portProbe.serverPort();
    portProbe.close();

    PowerComm::Iec104::Iec104Server server;
    server.setPointValue(6001, PointType::YX, false, 0.0f);
    server.setCommandMapping(6001, PointType::YK, 6001);
    server.start(QStringLiteral("127.0.0.1"), port, 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);

    Iec104ClientController controller;
    primeClientPointTable(controller, {{6001, QStringLiteral("YK")}});
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);
    QVERIFY(controller.prepareCommand(6001, PointType::YK));
    QVERIFY(controller.sendRemoteSelect(true));
    // Wait for ACT_CON and the command to settle in CommandSelected.
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSelected(), 5000);
    const QString selectedRequest = controller.commandCorrelationId();
    QVERIFY(!selectedRequest.isEmpty());
    QTRY_VERIFY(!controller.triageEvidence().isEmpty());
    const QString giRequest = controller.triageEvidence().first().toMap()
                                  .value(QStringLiteral("anchor")).toString();
    QVERIFY(giRequest != selectedRequest);
    QVERIFY(controller.triageCommandEvidence().isEmpty());

    controller.disconnectFromServer();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connected(), 3000);
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandFailed(), 3000);
    QVERIFY(controller.commandResultText().contains(QStringLiteral("断开")));
    QCOMPARE(controller.triageCommandEvidence().size(), 1);
    QCOMPARE(controller.triageCommandEvidence().first().toMap()
                 .value(QStringLiteral("anchor")).toString(), selectedRequest);
    QTRY_VERIFY(controller.locateTriageCommandEvidence(0));
    QVERIFY(!controller.locateTriageCommandEvidence(1));
    controller.logController()->clearFrames();
    QVERIFY(!controller.locateTriageCommandEvidence(0));
    QCOMPARE(controller.triageEvidence().first().toMap()
                 .value(QStringLiteral("anchor")).toString(), giRequest);
    // 排查联动：命令失败成为会话事实；自动判定给主动断开，手动查看命令场景成立。
    QCOMPARE(controller.triageSceneKey(), QStringLiteral("manual-disconnect"));
    QCOMPARE(controller.triageScene(QStringLiteral("command-failed")).value(QStringLiteral("applicability")).toString(),
             QStringLiteral("holds"));
    // After disconnecting the stage is idle; a new command can be prepared without restart.
    QVERIFY(controller.resetCommand());
    QCOMPARE(controller.triageCommandEvidence().first().toMap()
                 .value(QStringLiteral("anchor")).toString(), selectedRequest);

    // 新会话不可沿用旧命令；未发出请求的失败也不能借用旧证据。
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);
    QCOMPARE(controller.triageScene(QStringLiteral("command-failed")).value(QStringLiteral("applicability")).toString(),
             QStringLiteral("doesNotHold"));
    QVERIFY(controller.triageCommandEvidence().isEmpty());
    QVERIFY(controller.prepareCommand(6001, PointType::YK));
    controller.disconnectFromServer();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connected(), 3000);
    QVERIFY(!controller.sendRemoteSelect(true));
    QVERIFY(controller.commandFailed());
    QVERIFY(controller.triageCommandEvidence().isEmpty());
    QVERIFY(!controller.locateTriageCommandEvidence(0));
    QVERIFY(controller.resetCommand());

    // Exercise the WaitingExecute branch: dropping the connection while waiting
    // for an execute acknowledgement must not leave the state machine stuck.
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);
    QVERIFY(controller.prepareCommand(6001, PointType::YK));
    QVERIFY(controller.sendRemoteSelect(true));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSelected(), 5000);
    QVERIFY(controller.sendRemoteExecute(true));
    QVERIFY(controller.commandBusy());
    controller.disconnectFromServer();
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandFailed(), 3000);

    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 3000);
}

void Iec104ClientControllerTest::loadsIec104Page()
{
    QTcpServer portProbe;
    QVERIFY(portProbe.listen(QHostAddress::LocalHost, 0));
    const quint16 port = portProbe.serverPort();
    portProbe.close();
    PowerComm::Iec104::Iec104Server server;
    server.setPointValue(3001, 1, true, 0.0f);
    // 遥调反馈点：让抽屉的设定值流程能在真实链路上走完预置与执行。
    server.setPointValue(6101, PointType::YC, false, 110.0f);
    server.setCommandMapping(6101, PointType::YT, 6101);
    // 造出超过视口的点表：手动滚动后 contentY 不为 0，右键菜单的位置换算
    // 才真正被验证（只有一两行时内容坐标与视口坐标恰好重合，问题被掩盖）。
    for (int ioa = 1001; ioa <= 1200; ++ioa)
        server.setPointValue(ioa, PointType::YX, true, 0.0f);
    server.start(QStringLiteral("127.0.0.1"), port, 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);

    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(
        &engine,
        QUrl(QStringLiteral(
            "qrc:/qt/qml/PowerComm/IEC104/Iec104Page.qml")));
    QScopedPointer<QObject> page(component.create());

    QVERIFY2(page, qPrintable(component.errorString()));
    auto *controller = page->findChild<Iec104ClientController *>();
    QVERIFY(controller);
    auto *panel = page->findChild<QObject *>(QStringLiteral("pnl_104_client_log"));
    QVERIFY(panel);
    QCOMPARE(panel->property("logController").value<CommunicationLogController *>(), controller->logController());
    QVERIFY(page->findChild<QObject *>(QStringLiteral("le_104_server_address")));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("le_104_server_port")));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("le_104_common_address")));
    QVERIFY(!page->findChild<QObject *>(QStringLiteral("le_104_local_address")));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("btn_104_connect")));
    // 点表入口在连接卡片中；独立点表行已移除。
    QVERIFY(!page->findChild<QObject *>(QStringLiteral("lbl_104_point_table")));
    auto *autoReconnectOption = page->findChild<QObject *>(QStringLiteral("chk_104_auto_reconnect"));
    auto *reconnectIntervalField = page->findChild<QObject *>(QStringLiteral("le_104_reconnect_interval"));
    auto *caSizeOption = page->findChild<QObject *>(QStringLiteral("cmb_104_advanced_ca_size"));
    QVERIFY(autoReconnectOption);
    QVERIFY(reconnectIntervalField);
    QVERIFY(caSizeOption);
    auto *advancedOpenButton = page->findChild<QObject *>(QStringLiteral("btn_104_advanced"));
    auto *advancedApplyEarly = page->findChild<QObject *>(QStringLiteral("btn_104_advanced_apply"));
    QVERIFY(advancedOpenButton);
    QVERIFY(advancedApplyEarly);
    QVERIFY(QMetaObject::invokeMethod(advancedOpenButton, "clicked"));
    autoReconnectOption->setProperty("checked", false);
    reconnectIntervalField->setProperty("text", QStringLiteral("12"));
    caSizeOption->setProperty("currentIndex", 1);
    QVERIFY(QMetaObject::invokeMethod(advancedApplyEarly, "clicked"));
    QVERIFY(!controller->autoReconnect());
    QCOMPARE(controller->reconnectIntervalMs(), 12000);
    QCOMPARE(controller->commonAddressSize(), 1);
    QVERIFY(QMetaObject::invokeMethod(advancedOpenButton, "clicked"));
    QCOMPARE(caSizeOption->property("currentIndex").toInt(), 1);
    caSizeOption->setProperty("currentIndex", 0);
    QVERIFY(QMetaObject::invokeMethod(advancedApplyEarly, "clicked"));
    QCOMPARE(controller->commonAddressSize(), 2);
    QVERIFY(!page->findChild<QObject *>(QStringLiteral("le_104_data_filter")));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("tab_104_data_type")));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("lsv_104_realtime_data")));
    auto *commandDrawer = page->findChild<QObject *>(QStringLiteral("drawer_104_client_command"));
    QVERIFY(commandDrawer);

    QQuickWindow window;
    window.resize(1200, 720);
    auto *item = qobject_cast<QQuickItem *>(page.data());
    QVERIFY(item);
    item->setParentItem(window.contentItem());
    item->setSize(QSizeF(1200, 720));
    window.show();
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
    QTRY_VERIFY(findItem(QStringLiteral("le_104_data_column_filter_0")));
    QTRY_VERIFY(findItem(QStringLiteral("le_104_data_column_filter_6")));
    QTRY_VERIFY(findItem(QStringLiteral("btn_104_import_point_table_0")));
    auto *importDialog = page->findChild<QObject *>("dlg_104_point_import");
    auto *quickDialog = page->findChild<QObject *>("dlg_104_quick_point_table");
    auto *manualImport = page->findChild<QObject *>("btn_104_quick_point_table_import");
    QVERIFY(importDialog);
    QVERIFY(quickDialog && manualImport);
    QVERIFY(!page->findChild<QObject *>("btn_104_import"));
    // 破坏性操作（断开连接、清空实时数据）都要先经确认弹窗。
    QVERIFY(page->findChild<QObject *>("dlg_104_disconnect"));
    QVERIFY(page->findChild<QObject *>("dlg_104_clear_data"));

    auto *connectButton = page->findChild<QObject *>("btn_104_connect");
    auto *connectionPanel = page->findChild<QQuickItem *>("pnl_104_connection");
    QVERIFY(connectButton);
    QVERIFY(connectionPanel);
    auto *connectionList = page->findChild<QQuickItem *>("lsv_104_connections");
    QVERIFY(connectionList);
    QVERIFY(connectionList->isVisible());
    const qreal expandedPanelWidth = connectionPanel->width();
    QVERIFY(QMetaObject::invokeMethod(connectButton, "clicked"));
    QTRY_VERIFY(quickDialog->property("opened").toBool());
    QVERIFY(QMetaObject::invokeMethod(manualImport, "clicked"));
    QTRY_VERIFY(importDialog->property("visible").toBool());
    const QString importCapture = qEnvironmentVariable("IEC104_IMPORT_QA_CAPTURE");
    if (!importCapture.isEmpty()) {
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTest::qWait(80);
        QVERIFY(window.grabWindow().save(importCapture));
    }
    QVERIFY(QMetaObject::invokeMethod(importDialog, "close"));
    QTRY_VERIFY(!importDialog->property("visible").toBool());

    primeClientPointTable(*controller, {{3001, QStringLiteral("YX")}});
    QVERIFY(controller->connectToServer(QStringLiteral("127.0.0.1"), port));
    // totalDataCount becomes non-zero as soon as the definition row is
    // appended; wait on the actual link state so the command drawer can
    // succeed in prepareCommand (which refuses to act unless connected).
    QTRY_VERIFY_WITH_TIMEOUT(controller->connected(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(controller->eventHistoryCount() > 0, 5000);
    auto *dataTabs = page->findChild<QObject *>(QStringLiteral("tab_104_data_type"));
    auto *historyPanel = page->findChild<QQuickItem *>(QStringLiteral("pnl_104_event_history"));
    auto *historySearch = page->findChild<QObject *>(QStringLiteral("le_104_event_search"));
    QVERIFY(dataTabs);
    QVERIFY(historyPanel);
    QVERIFY(historySearch);
    QVERIFY(dataTabs->setProperty("currentIndex", 5));
    QTRY_COMPARE(controller->typeFilter(), QStringLiteral("events"));
    QTRY_VERIFY(historyPanel->isVisible());
    QVERIFY(historySearch->setProperty("text", QStringLiteral("no-such-event")));
    QVERIFY(QMetaObject::invokeMethod(historySearch, "textEdited"));
    QTRY_COMPARE(controller->visibleEventHistoryCount(), 0);
    QVERIFY(historySearch->setProperty("text", QString()));
    QVERIFY(QMetaObject::invokeMethod(historySearch, "textEdited"));
    QTRY_VERIFY(controller->visibleEventHistoryCount() > 0);
    // 点表中没有遥脉点：页签置灰，选择会自动回退到遥信锚点页签。
    QVERIFY(dataTabs->setProperty("currentIndex", 4));
    QTRY_COMPARE(controller->typeFilter(), QStringLiteral("yx"));
    QCOMPARE(dataTabs->property("currentIndex").toInt(), 0);
    QVERIFY(dataTabs->setProperty("currentIndex", 0));
    QTRY_COMPARE(controller->typeFilter(), QStringLiteral("yx"));
    // 多连接列表在连接成功后仍然可见，不再自动收起；断开仍需确认。
    QTRY_VERIFY(connectionList->isVisible());
    QCOMPARE(connectionPanel->width(), expandedPanelWidth);
    auto *disconnectDialog = page->findChild<QObject *>("dlg_104_disconnect");
    QVERIFY(QMetaObject::invokeMethod(connectButton, "clicked"));
    QTRY_VERIFY(disconnectDialog->property("visible").toBool());
    QVERIFY(controller->connected());
    QVERIFY(QMetaObject::invokeMethod(disconnectDialog, "close"));
    QTRY_VERIFY(!disconnectDialog->property("visible").toBool());
    QVERIFY(controller->connected());

    // 高级设置弹窗：已连接时即使绕过禁用按钮直接调用，Controller 也必须拒绝，
    // 并保留弹窗就地提示。
    auto *advancedDialog = page->findChild<QObject *>("dlg_104_advanced");
    QVERIFY(advancedDialog);
    QVERIFY(QMetaObject::invokeMethod(advancedDialog, "open"));
    QTRY_VERIFY(advancedDialog->property("visible").toBool());
    auto *advancedCa = page->findChild<QObject *>("le_104_common_address");
    QVERIFY(advancedCa);
    QCOMPARE(advancedCa->property("text").toString(), QStringLiteral("1"));
    advancedCa->setProperty("text", QStringLiteral("2"));
    auto *advancedApply = page->findChild<QObject *>("btn_104_advanced_apply");
    QVERIFY(advancedApply);
    // footer 按钮必须真实可见：AppDialog 的 footerActions 曾因未建立按钮盒
    // 父子关系导致 count=0、footer 整体隐藏，按钮双不可见。
    QVERIFY(advancedApply->property("visible").toBool());
    auto *advancedCancel = page->findChild<QObject *>("btn_104_advanced_cancel");
    QVERIFY(advancedCancel);
    QVERIFY(advancedCancel->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(advancedApply, "clicked"));
    QVERIFY2(controller->errorText().contains(QStringLiteral("连接")),
             qPrintable(controller->errorText()));
    QCOMPARE(controller->commonAddress(), 1);
    QVERIFY(advancedDialog->property("visible").toBool());
    QVERIFY(advancedApply->property("visible").toBool());
    const QString advancedCapture = qEnvironmentVariable("IEC104_ADVANCED_QA_CAPTURE");
    if (!advancedCapture.isEmpty())
        QVERIFY(window.grabWindow().save(advancedCapture));
    QVERIFY(QMetaObject::invokeMethod(advancedDialog, "close"));
    QTRY_VERIFY(!advancedDialog->property("visible").toBool());
    QVariant drawerOpened;
    QVERIFY(QMetaObject::invokeMethod(commandDrawer, "openForPoint",
                                     Q_RETURN_ARG(QVariant, drawerOpened),
                                     Q_ARG(QVariant, 6001), Q_ARG(QVariant, 3),
                                     Q_ARG(QVariant, QStringLiteral("1号主变分接头升降")),
                                     Q_ARG(QVariant, QString()),
                                     Q_ARG(QVariant, QStringLiteral("分")),
                                     Q_ARG(QVariant, QStringLiteral("有效")),
                                     Q_ARG(QVariant, false),
                                     Q_ARG(QVariant, true)));
    QVERIFY(drawerOpened.toBool());
    QTRY_VERIFY(commandDrawer->property("shown").toBool());

    // 遥调抽屉的设定值路径：输入框里的数值必须经控制器走完预置与执行，
    // 而不是只停留在界面上。
    QVariant setpointOpened;
    QVERIFY(QMetaObject::invokeMethod(commandDrawer, "openForPoint",
                                     Q_RETURN_ARG(QVariant, setpointOpened),
                                     Q_ARG(QVariant, 6101), Q_ARG(QVariant, 4),
                                     Q_ARG(QVariant, QStringLiteral("setpoint")),
                                     Q_ARG(QVariant, QStringLiteral("kV")),
                                     Q_ARG(QVariant, QStringLiteral("110.0")),
                                     Q_ARG(QVariant, QStringLiteral("有效")),
                                     Q_ARG(QVariant, false),
                                     Q_ARG(QVariant, true)));
    QVERIFY(setpointOpened.toBool());
    auto *setpointField = findItem(QStringLiteral("le_104_setpoint_value"));
    QVERIFY(setpointField);
    setpointField->setProperty("text", QStringLiteral("112.5"));
    auto *commandButton = page->findChild<QObject *>("btn_104_command_primary");
    QVERIFY(commandButton);
    QVERIFY(QMetaObject::invokeMethod(commandButton, "clicked"));
    QTRY_VERIFY_WITH_TIMEOUT(controller->commandSelected(), 5000);
    QVERIFY(QMetaObject::invokeMethod(commandButton, "clicked"));
    QTRY_VERIFY_WITH_TIMEOUT(controller->commandSucceeded(), 5000);

    // 旧命令的自动收起计时尚未触发时打开新命令，新命令不得被旧计时器关闭。
    const QString completedCorrelation = controller->commandCorrelationId();
    QVariant reopened;
    QVERIFY(QMetaObject::invokeMethod(commandDrawer, "openForPoint",
                                     Q_RETURN_ARG(QVariant, reopened),
                                     Q_ARG(QVariant, 6001), Q_ARG(QVariant, 3),
                                     Q_ARG(QVariant, QStringLiteral("next command")),
                                     Q_ARG(QVariant, QString()),
                                     Q_ARG(QVariant, QStringLiteral("分")),
                                     Q_ARG(QVariant, QStringLiteral("有效")),
                                     Q_ARG(QVariant, false),
                                     Q_ARG(QVariant, true)));
    QVERIFY(reopened.toBool());
    QVERIFY(controller->commandCorrelationId() != completedCorrelation);
    QTest::qWait(1700);
    QVERIFY(commandDrawer->property("shown").toBool());

    // 表格右键菜单必须出现在鼠标处。上面切换了历史与遥信页签，现有行为会恢复原滚动位置，
    // 所以先主动滚动，确保本用例验证的是非零偏移下的菜单坐标，而非自动滚动时机。
    auto *tableMenu = page->findChild<QObject *>(QStringLiteral("menu_104_client_table"));
    QVERIFY(tableMenu);
    auto *menuPopup = tableMenu->property("menu").value<QObject *>();
    QVERIFY(menuPopup);
    auto *dataView = page->findChild<QQuickItem *>(QStringLiteral("lsv_104_realtime_data"));
    QVERIFY(dataView);
    QTRY_VERIFY_WITH_TIMEOUT(dataView->property("contentHeight").toDouble() > dataView->height(), 5000);
    QVERIFY(QMetaObject::invokeMethod(dataView, "positionViewAtEnd"));
    QTRY_VERIFY_WITH_TIMEOUT(dataView->property("contentY").toDouble() > 0, 5000);
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const QPoint clickInList(140, 20);
    QTest::mouseClick(&window, Qt::RightButton, Qt::NoModifier,
                      dataView->mapToScene(clickInList).toPoint());
    QTRY_VERIFY(menuPopup->property("visible").toBool());
    QVERIFY(tableMenu->property("rightClickedItem").value<QObject *>());
    const qreal offsetX = qAbs(menuPopup->property("x").toDouble() - clickInList.x());
    const qreal offsetY = qAbs(menuPopup->property("y").toDouble() - clickInList.y());
    QVERIFY2(offsetX <= 4 && offsetY <= 4,
             qPrintable(QStringLiteral("右键菜单偏移 x=%1 y=%2")
                            .arg(offsetX).arg(offsetY)));
    const QString menuCapture = qEnvironmentVariable("IEC104_MENU_QA_CAPTURE");
    if (!menuCapture.isEmpty())
        QVERIFY(window.grabWindow().save(menuCapture));

    // 表头右键的列可见性菜单同样要出现在鼠标处：它与表格菜单的弹窗父项不同，
    // 坐标系必须显式对齐，否则会整体偏移。
    auto *dataHeader = page->findChild<QQuickItem *>(QStringLiteral("header_104_client_data"));
    QVERIFY(dataHeader);
    const QVariantList dataLabels = dataHeader->property("labels").toList();
    QCOMPARE(dataLabels.size(), 8);
    QCOMPARE(dataLabels.at(0).toString(), QStringLiteral("序号"));
    QCOMPARE(dataLabels.at(1).toString(), QStringLiteral("点号"));
    QCOMPARE(dataLabels.at(2).toString(), QStringLiteral("IOA（HEX）"));
    auto *columnMenu = dataHeader->property("columnVisibilityMenu").value<QObject *>();
    QVERIFY(columnMenu);
    const QPoint headerClick(200, 10);
    const QPointF headerScene = dataHeader->mapToScene(headerClick);
    QTest::mouseClick(&window, Qt::RightButton, Qt::NoModifier, headerScene.toPoint());
    QTRY_VERIFY(columnMenu->property("visible").toBool());
    auto *columnMenuParent = columnMenu->property("parent").value<QQuickItem *>();
    QVERIFY(columnMenuParent);
    const QPointF columnMenuScene = columnMenuParent->mapToScene(
        QPointF(columnMenu->property("x").toDouble(),
                columnMenu->property("y").toDouble()));
    QVERIFY2(qAbs(columnMenuScene.x() - headerScene.x()) <= 4
                 && qAbs(columnMenuScene.y() - headerScene.y()) <= 4,
             qPrintable(QStringLiteral("列菜单偏移 menu=%1,%2 click=%3,%4")
                            .arg(columnMenuScene.x()).arg(columnMenuScene.y())
                            .arg(headerScene.x()).arg(headerScene.y())));
    QVERIFY(QMetaObject::invokeMethod(columnMenu, "close"));

    // “查看点详情”弹窗：内容层必须是布局并量到尺寸，复制按钮必须落在 footer，
    // 否则字段行会叠在原点、按钮压住正文（截图里的破相）。
    auto *detailDialog = page->findChild<QObject *>(QStringLiteral("dlg_104_point_detail"));
    auto *rightClickedRow = tableMenu->property("rightClickedItem").value<QObject *>();
    QVERIFY(detailDialog);
    QVERIFY(rightClickedRow);
    QVERIFY(QMetaObject::invokeMethod(detailDialog, "fill",
                                      Q_ARG(QVariant, QVariant::fromValue(rightClickedRow))));
    QVERIFY(QMetaObject::invokeMethod(detailDialog, "open"));
    QTRY_VERIFY(detailDialog->property("visible").toBool());
    auto *detailContent = detailDialog->property("contentItem").value<QQuickItem *>();
    auto *copyButton = detailDialog->findChild<QQuickItem *>(
        QStringLiteral("btn_104_point_detail_copy"));
    QVERIFY(detailContent);
    QVERIFY(copyButton);
    QTRY_VERIFY(detailContent->height() > 120);
    const qreal contentBottom = detailContent->mapToScene(
        QPointF(0, detailContent->height())).y();
    // addButton 复制按钮移入按钮盒后需要一个布局周期定位，用 QTRY 等待。
    QTRY_VERIFY2(copyButton->mapToScene(QPointF()).y() >= contentBottom - 1,
                 qPrintable(QStringLiteral("复制按钮落在正文区域：contentBottom=%1 copyTop=%2")
                                .arg(contentBottom)
                                .arg(copyButton->mapToScene(QPointF()).y())));
    const QString detailCapture = qEnvironmentVariable("IEC104_DETAIL_QA_CAPTURE");
    if (!detailCapture.isEmpty())
        QVERIFY(window.grabWindow().save(detailCapture));
    QVERIFY(QMetaObject::invokeMethod(detailDialog, "close"));
    QTRY_VERIFY(!detailDialog->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(menuPopup, "close"));

    QTest::qWait(250);
    QCOMPARE(warnings.count(), 0);
    const QString capture = qEnvironmentVariable("IEC104_QA_CAPTURE");
    if (!capture.isEmpty())
        QVERIFY(window.grabWindow().save(capture));
    controller->disconnectFromServer();
    QTRY_VERIFY(connectionList->isVisible());
    item->setParentItem(nullptr);
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 3000);
}

void Iec104ClientControllerTest::failedImportKeepsAutoConnectDialogOpen()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QTcpServer portProbe;
    QVERIFY(portProbe.listen(QHostAddress::LocalHost, 0));

    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/IEC104/Iec104Page.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *controller = page->findChild<Iec104ClientController *>();
    auto *connectButton = page->findChild<QObject *>(QStringLiteral("btn_104_connect"));
    auto *importDialog = page->findChild<QObject *>(QStringLiteral("dlg_104_point_import"));
    auto *quickDialog = page->findChild<QObject *>("dlg_104_quick_point_table");
    auto *manualImport = page->findChild<QObject *>("btn_104_quick_point_table_import");
    QVERIFY(controller);
    QVERIFY(connectButton);
    QVERIFY(importDialog);
    QVERIFY(quickDialog && manualImport);
    QVERIFY(controller->saveConfiguration(QStringLiteral("127.0.0.1"), portProbe.serverPort()));

    QQuickWindow window;
    auto *item = qobject_cast<QQuickItem *>(page.data());
    QVERIFY(item);
    item->setParentItem(window.contentItem());
    item->setSize(QSizeF(1200, 720));
    window.resize(1200, 720);
    window.show();

    QVERIFY(QMetaObject::invokeMethod(connectButton, "clicked"));
    QTRY_VERIFY(quickDialog->property("opened").toBool());
    QVERIFY(QMetaObject::invokeMethod(manualImport, "clicked"));
    QTRY_VERIFY(importDialog->property("visible").toBool());
    QVERIFY(importDialog->property("startAfterImport").toBool());

    // 导入失败必须留在弹窗中展示原始解析错误，并允许用户改选文件重试。
    QVERIFY(controller->importPointTable(QUrl::fromLocalFile(
        dir.filePath(QStringLiteral("missing.csv")))));
    QTRY_VERIFY(!controller->importing());
    QVERIFY2(controller->importMessage().contains(QStringLiteral("文件不存在")),
             qPrintable(controller->importMessage()));
    QVERIFY(importDialog->property("visible").toBool());
    QVERIFY(importDialog->property("startAfterImport").toBool());
    QCOMPARE(controller->pointDefinitionCount(), 0);
    QVERIFY(!controller->connecting());

    const QString validPath = dir.filePath(QStringLiteral("points.csv"));
    QFile validFile(validPath);
    QVERIFY(validFile.open(QIODevice::WriteOnly));
    const QByteArray validCsv("ioa,name,type\n1001,status,YX\n");
    QCOMPARE(validFile.write(validCsv), qint64(validCsv.size()));
    validFile.close();
    QVERIFY(controller->importPointTable(QUrl::fromLocalFile(validPath)));
    QTRY_VERIFY(!controller->importing());
    QTRY_VERIFY(!importDialog->property("visible").toBool());
    QCOMPARE(controller->pointDefinitionCount(), 1);
    QVERIFY(controller->connecting());
    controller->disconnectFromServer();
    item->setParentItem(nullptr);
    portProbe.close();
}

void Iec104ClientControllerTest::triageViewMatchesSession()
{
    // 排查结论在右上浮层给出，底部日志保持可见可筛；全屏与浮层互斥；
    // 手动选择必须改口，不能继续挂着"自动判定"标签。
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(&engine, QUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/IEC104/Iec104Page.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));

    auto *controller = page->findChild<Iec104ClientController *>();
    QVERIFY(controller);
    auto *logPanel = page->findChild<QObject *>(QStringLiteral("pnl_104_client_log"));
    auto *workspace = page->findChild<QObject *>(QStringLiteral("pnl_104_client_workspace"));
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

    // 核对数据与结论同源：未总召时计数为 0，但仍需提供完整字段供界面绑定。
    const QVariantMap details = controller->triageDetails();
    QCOMPARE(details.value(QStringLiteral("missingCount")).toInt(), 0);
    QCOMPARE(details.value(QStringLiteral("receivedCount")).toInt(), 0);
    QVERIFY(details.contains(QStringLiteral("missingExamples")));
    QVERIFY(!controller->copyTriageMissingList());
    // 没有总召关联号时不给证据入口，避免出现点了没反应的链接。
    QVERIFY(controller->triageEvidence().isEmpty());
    QVERIFY(!controller->locateTriageEvidence(0));

    // 默认不开浮层：底部仍是实时日志，日志面板可全屏。
    QVERIFY(logPanel->property("visible").toBool());
    QVERIFY(!triagePopup->property("visible").toBool());
    QCOMPARE(modeLabel->property("text").toString(), QStringLiteral("自动判定"));

    // 全屏先打开，再点问题排查：必须强制退出全屏，否则浮层会盖住唯一可对照的日志。
    QVERIFY(QMetaObject::invokeMethod(expandButton, "clicked"));
    QTRY_VERIFY(logPanel->property("expanded").toBool());
    QVERIFY(QMetaObject::invokeMethod(triageButton, "clicked"));
    QTRY_VERIFY(triagePopup->property("visible").toBool());
    QTRY_VERIFY(!logPanel->property("expanded").toBool());
    QVERIFY(logPanel->property("visible").toBool());
    QVERIFY(workspace->property("visible").toBool());
    // 结论必须与控制器判定同源，界面不自行推断。
    QCOMPARE(headlineLabel->property("text").toString(),
             controller->triage().value(QStringLiteral("headline")).toString());

    // 手动查看：标签立刻改口，并给出"不是自动判定结果"的提示。
    triage->setProperty("manualKey", QStringLiteral("gi-none"));
    QTRY_COMPARE(modeLabel->property("text").toString(), QStringLiteral("手动查看"));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("btn_104_triage_auto")));

    // 手动查看一个本次不成立的场景：核对数据必须收起，不能把假设的点数当成本次会话的证据。
    auto *detailCount = page->findChild<QObject *>(QStringLiteral("lbl_104_triage_detail_count"));
    QVERIFY(detailCount);
    auto *detailCountItem = qobject_cast<QQuickItem *>(detailCount);
    QVERIFY(detailCountItem);
    // 同一窗口里的可见控件必须报告可见，否则下面的"收起"断言会变成空验证。
    auto *modeItem = qobject_cast<QQuickItem *>(modeLabel);
    QVERIFY(modeItem);
    QTRY_VERIFY(modeItem->isVisible());
    triage->setProperty("manualKey", QStringLiteral("gi-partial"));
    QTRY_VERIFY(!detailCountItem->isVisible());

    triage->setProperty("manualKey", QString());
    QTRY_COMPARE(modeLabel->property("text").toString(), QStringLiteral("自动判定"));

    // 全屏与浮层互斥：全屏时浮层让位，恢复后工作区回来。
    QVERIFY(QMetaObject::invokeMethod(expandButton, "clicked"));
    QTRY_VERIFY(logPanel->property("expanded").toBool());
    QTRY_VERIFY(!triagePopup->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(expandButton, "clicked"));
    QTRY_VERIFY(workspace->property("visible").toBool());

    // 关闭窗口后日志照旧可用：标题栏由系统提供，这里直接收起窗口验证生命周期。
    QVERIFY(QMetaObject::invokeMethod(triageButton, "clicked"));
    QTRY_VERIFY(triagePopup->property("visible").toBool());
    triagePopup->setProperty("visible", false);
    QTRY_VERIFY(!triagePopup->property("visible").toBool());
    QVERIFY(logPanel->property("visible").toBool());

    QCOMPARE(warnings.count(), 0);
    item->setParentItem(nullptr);
}

void Iec104ClientControllerTest::successfulImportClosesDialog()
{
    // 直接导入成功后对话框没有后续动作，必须自动关闭；摘要改由页面轻提示呈现，
    // 否则每次都要求用户再点一次“关闭”。
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/IEC104/Iec104Page.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *controller = page->findChild<Iec104ClientController *>();
    auto *importDialog = page->findChild<QObject *>(QStringLiteral("dlg_104_point_import"));
    auto *startButton = page->findChild<QObject *>(QStringLiteral("btn_104_point_import_start"));
    auto *toast = page->findChild<QObject *>(QStringLiteral("toast_104_command_result"));
    QVERIFY(controller);
    QVERIFY(importDialog);
    QVERIFY(startButton);
    QVERIFY(toast);

    QQuickWindow window;
    auto *item = qobject_cast<QQuickItem *>(page.data());
    QVERIFY(item);
    item->setParentItem(window.contentItem());
    item->setSize(QSizeF(1200, 720));
    window.show();

    QVERIFY(QMetaObject::invokeMethod(importDialog, "open"));
    QTRY_VERIFY(importDialog->property("visible").toBool());
    QVERIFY(!importDialog->property("startAfterImport").toBool());

    const QString path = dir.filePath(QStringLiteral("points.csv"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    const QByteArray csv("ioa,name,type\n1001,status,YX\n1101,measure,YC\n");
    QCOMPARE(file.write(csv), qint64(csv.size()));
    file.close();

    // 走真实按钮入口，才覆盖“本次导入由对话框发起”的判定。
    importDialog->setProperty("sourceFile", QUrl::fromLocalFile(path));
    QTRY_VERIFY(startButton->property("enabled").toBool());
    QVERIFY(QMetaObject::invokeMethod(startButton, "clicked"));
    QTRY_VERIFY(!controller->importing());
    QTRY_VERIFY(!importDialog->property("visible").toBool());
    QCOMPARE(controller->pointDefinitionCount(), 2);
    QVERIFY(!controller->connecting());
    // 关闭后摘要不能让用户彻底看不到：轻提示接管摘要展示。
    QTRY_VERIFY(toast->property("visible").toBool());

    item->setParentItem(nullptr);
}

void Iec104ClientControllerTest::persistsColumnLayout()
{
    // 列宽与隐藏列按表存入统一设置；重启后必须恢复，而不是回到默认布局。
    QSettings settings;
    settings.remove(QStringLiteral("protocols/iec104/ui"));
    settings.sync();

    QQmlEngine engine;
    const QUrl pageUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/IEC104/Iec104Page.qml"));
    const auto createPage = [&engine, &pageUrl]() -> QObject * {
        QQmlComponent component(&engine, pageUrl);
        return component.create();
    };

    QScopedPointer<QObject> first(createPage());
    QVERIFY2(first, "Iec104Page failed to load");
    auto *firstHeader = first->findChild<QObject *>(
        QStringLiteral("header_104_client_data"));
    QVERIFY(firstHeader);
    QVERIFY(QMetaObject::invokeMethod(firstHeader, "hideColumn",
                                      Q_ARG(QVariant, 2)));

    // 表头对持久化写入做防抖，轮询设置直到其落盘。
    bool persisted = false;
    for (int attempt = 0; attempt < 30 && !persisted; ++attempt) {
        QTest::qWait(100);
        settings.sync();
        persisted = settings.value(
            QStringLiteral("protocols/iec104/ui/client-data-v2/hidden"))
                        .toList().contains(2);
    }
    QVERIFY(persisted);
    const QVariantList storedFractions =
        settings.value(QStringLiteral("protocols/iec104/ui/client-data-v2/fractions")).toList();
    QCOMPARE(storedFractions.size(), 8);

    QScopedPointer<QObject> second(createPage());
    QVERIFY2(second, "Iec104Page failed to load");
    auto *secondHeader = second->findChild<QObject *>(
        QStringLiteral("header_104_client_data"));
    QVERIFY(secondHeader);
    QVERIFY(secondHeader->property("hiddenColumns").toList().contains(2));
    const QVariantList restoredFractions =
        secondHeader->property("currentFractions").toList();
    QCOMPARE(restoredFractions.size(), storedFractions.size());
    for (int index = 0; index < restoredFractions.size(); ++index)
        QVERIFY(qAbs(restoredFractions.at(index).toDouble()
                     - storedFractions.at(index).toDouble()) < 1e-9);

    settings.remove(QStringLiteral("protocols/iec104/ui"));
    settings.sync();
}

int main(int argc, char **argv)
{
    QStandardPaths::setTestModeEnabled(true);
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommTests"));
    QCoreApplication::setApplicationName(QStringLiteral("Iec104ClientControllerTest"));
#ifdef Q_OS_WIN
    QFontDatabase::addApplicationFont(QStringLiteral("C:/Windows/Fonts/msyh.ttc"));
    QFontDatabase::addApplicationFont(QStringLiteral("C:/Windows/Fonts/SegoeIcons.ttf"));
    app.setFont(QFont(QStringLiteral("Microsoft YaHei")));
#endif
    Iec104ClientControllerTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstiec104clientcontroller.moc"
