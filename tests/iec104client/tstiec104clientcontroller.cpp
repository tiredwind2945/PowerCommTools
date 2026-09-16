#include "iec104clientcontroller.h"
#include "iec104datamodel.h"

#include <powercomm/iec104/iec104server.h>

#include <QFontDatabase>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTcpServer>
#include <QtTest>

class Iec104ClientControllerTest : public QObject
{
    Q_OBJECT

private slots:
    void modelUpsertsAndDescribesQuality();
    void modelBoundsDistinctPoints();
    void filterMatchesTypeAndText();
    void formatsPartialTimestampWithoutInventingDate();
    void rejectsInvalidConnectionParameters();
    void savingConfigurationCancelsPendingReconnect();
    void connectsAndReceivesGeneralInterrogationData();
    void executesRemoteControlAndSetpoint();
    void loadsIec104Page();
};

void Iec104ClientControllerTest::modelUpsertsAndDescribesQuality()
{
    Iec104DataModel model;
    model.updateYx(1001, false, 0, {});
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.data(model.index(0, 0), Iec104DataModel::IoaRole).toUInt(),
             quint32(1001));
    QCOMPARE(model.data(model.index(0), Iec104DataModel::ValueRole).toString(),
             QStringLiteral("分"));
    QVERIFY(model.data(model.index(0), Iec104DataModel::QualityGoodRole).toBool());

    model.updateYx(1001, true, 0x80, {});
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.data(model.index(0), Iec104DataModel::ValueRole).toString(),
             QStringLiteral("合"));
    QVERIFY(!model.data(model.index(0), Iec104DataModel::QualityGoodRole).toBool());
    QVERIFY(model.data(model.index(0), Iec104DataModel::QualityRole).toString()
                .contains(QStringLiteral("无效")));

    model.updateYc(1001, 12.5f, 0, {});
    QCOMPARE(model.rowCount(), 2);
    model.clear();
    QCOMPARE(model.rowCount(), 0);
}

void Iec104ClientControllerTest::modelBoundsDistinctPoints()
{
    Iec104DataModel model;
    for (quint32 ioa = 0; ioa <= 50000; ++ioa)
        model.updateYx(ioa, false, 0, {});

    QCOMPARE(model.rowCount(), 45001);
    QCOMPARE(model.data(model.index(0), Iec104DataModel::IoaRole).toUInt(),
             quint32(5000));
    QCOMPARE(model.data(model.index(model.rowCount() - 1, 0),
                        Iec104DataModel::IoaRole).toUInt(),
             quint32(50000));
}

void Iec104ClientControllerTest::filterMatchesTypeAndText()
{
    Iec104DataModel source;
    source.updateYx(1001, true, 0, {});
    source.updateYc(2001, 12.5f, 0, {});

    Iec104DataFilterModel filter;
    filter.setSourceModel(&source);
    QCOMPARE(filter.rowCount(), 2);
    filter.setTypeFilter(QStringLiteral("yc"));
    QCOMPARE(filter.rowCount(), 1);
    QCOMPARE(filter.data(filter.index(0, 0), Iec104DataModel::IoaRole).toUInt(),
             quint32(2001));
    filter.setTypeFilter(QString());
    filter.setSearchText(QStringLiteral("1001"));
    QCOMPARE(filter.rowCount(), 1);
    filter.setSearchText(QStringLiteral("not-found"));
    QCOMPARE(filter.rowCount(), 0);
    filter.setSearchText(QString());
    filter.setColumnFilter(1, QStringLiteral("1001"));
    QCOMPARE(filter.rowCount(), 1);
    filter.setColumnFilter(2, QStringLiteral("遥测"));
    QCOMPARE(filter.rowCount(), 0);
    filter.setColumnFilter(1, QString());
    QCOMPARE(filter.rowCount(), 1);
    filter.setColumnFilter(2, QString());
    filter.setColumnFilter(4, QStringLiteral("12.5"));
    QCOMPARE(filter.rowCount(), 1);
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

    model.setPointDefinitions({{1001, 1, QStringLiteral("switch"), {}, {}}});
    QCOMPARE(model.pointDefinitionCount(), 1);
}

void Iec104ClientControllerTest::rejectsInvalidConnectionParameters()
{
    Iec104ClientController controller;
    QVERIFY(!controller.connectToServer(QStringLiteral("bad address"), 2404,
                                        QString(), 1));
    QVERIFY(controller.errorText().contains(QStringLiteral("服务器 IP")));
    QVERIFY(!controller.connectToServer(QStringLiteral("127.0.0.1"), 0,
                                        QString(), 1));
    QVERIFY(controller.errorText().contains(QStringLiteral("1–65535")));
    QVERIFY(!controller.connectToServer(QStringLiteral("127.0.0.1"), 2404,
                                        QStringLiteral("invalid"), 1));
    QVERIFY(controller.errorText().contains(QStringLiteral("本地 IP")));
    QVERIFY(!controller.connectToServer(QStringLiteral("127.0.0.1"), 2404,
                                        QString(), 65536));
    QVERIFY(controller.errorText().contains(QStringLiteral("0–65535")));
    QTRY_COMPARE(controller.logController()->eventModelObject()->rowCount(), 4);
    QCOMPARE(controller.logController()->frameModelObject()->rowCount(), 0);
    for (const auto &record : controller.logController()->eventModelObject()->visibleRecords()) {
        QCOMPARE(record.severity, QStringLiteral("error"));
        QVERIFY(record.sessionId.isEmpty());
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
    const QString originalLocalAddress = controller.localAddress();
    const int originalCommonAddress = controller.commonAddress();
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), unavailablePort,
                                       {}, 1));
    QTRY_VERIFY_WITH_TIMEOUT(controller.retryPending(), 5000);

    const int previousEvents = controller.logController()->eventModelObject()->rowCount();
    QVERIFY(!controller.connectToServer(QStringLiteral("bad address"), 2404, {}, 1));
    QTRY_VERIFY(controller.logController()->eventModelObject()->rowCount() > previousEvents);
    const auto validationRecord = controller.logController()->eventModelObject()
                                      ->visibleRecords().constLast();
    QVERIFY(validationRecord.sessionId.isEmpty());
    QVERIFY(validationRecord.remoteEndpoint.isEmpty());

    QVERIFY(controller.saveConfiguration(QStringLiteral("127.0.0.2"), 2404, {}, 2));
    QVERIFY(!controller.retryPending());
    QCOMPARE(controller.serverAddress(), QStringLiteral("127.0.0.2"));
    QCOMPARE(controller.commonAddress(), 2);
    QTest::qWait(5200);
    QVERIFY(!controller.connecting());
    QVERIFY(!controller.retryPending());
    QVERIFY(controller.saveConfiguration(originalAddress, originalPort,
                                         originalLocalAddress, originalCommonAddress));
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
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port,
                                       QStringLiteral("127.0.0.1"), 1));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(controller.totalDataCount(), 2, 5000);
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
    QCOMPARE(controller.totalDataCount(), 0);

    controller.disconnectFromServer();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connected(), 3000);
    const int previousFrames = log->frameModelObject()->rowCount();
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port, {}, 1));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);
    QTRY_VERIFY(log->frameModelObject()->rowCount() > previousFrames);
    log->setSessionFilter(QStringLiteral("2"));
    QTRY_VERIFY(log->frameModelObject()->rowCount() > 0);
    for (const auto &frame : log->frameModelObject()->visibleRecords())
        QCOMPARE(frame.sessionId, QStringLiteral("2"));
    controller.disconnectFromServer();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connected(), 3000);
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
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port, {}, 1));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);

    QVERIFY(controller.prepareCommand(6001, PointType::YK));
    QVERIFY(controller.sendRemoteSelect(true));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSelected(), 5000);
    QVERIFY(controller.sendRemoteExecute(true));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSucceeded(), 5000);
    QCOMPARE(autoDismiss.size(), 1);
    QVERIFY(controller.commandResultText().contains(QStringLiteral("等待遥信或遥测回读")));
    const QString remoteCorrelation = controller.commandCorrelationId();
    QVERIFY(!remoteCorrelation.isEmpty());
    QVERIFY(controller.resetCommand());

    QVERIFY(controller.prepareCommand(6101, PointType::YT));
    QVERIFY(controller.sendSetpointSelect(112.5));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSelected(), 5000);
    QVERIFY(controller.sendSetpointExecute(112.5));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSucceeded(), 5000);
    QCOMPARE(autoDismiss.size(), 2);
    QVERIFY(controller.commandCorrelationId() != remoteCorrelation);

    QTRY_VERIFY(controller.logController()->eventModelObject()->rowCount() > 0);
    bool foundCorrelatedCommand = false;
    for (const auto &event : controller.logController()->eventModelObject()->visibleRecords()) {
        if (event.categoryKey == QStringLiteral("command")
            && !event.correlationId.isEmpty()) {
            foundCorrelatedCommand = true;
            break;
        }
    }
    QVERIFY(foundCorrelatedCommand);

    controller.disconnectFromServer();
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
    QVERIFY(page->findChild<QObject *>(QStringLiteral("le_104_local_address")));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("btn_104_connect")));
    QVERIFY(!page->findChild<QObject *>(QStringLiteral("le_104_data_filter")));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("cmb_104_data_type")));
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
    auto *importButton = page->findChild<QObject *>("btn_104_import");
    QVERIFY(importButton);
    auto *importDialog = page->findChild<QObject *>("dlg_104_point_import");
    QVERIFY(importDialog);
    for (int attempt = 0; attempt < 2; ++attempt) {
        QVERIFY(QMetaObject::invokeMethod(importButton, "clicked"));
        QTRY_VERIFY(importDialog->property("visible").toBool());
        const QString importCapture = qEnvironmentVariable("IEC104_IMPORT_QA_CAPTURE");
        if (attempt == 0 && !importCapture.isEmpty()) {
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QTest::qWait(80);
            QVERIFY(window.grabWindow().save(importCapture));
        }
        QVERIFY(QMetaObject::invokeMethod(importDialog, "close"));
        QTRY_VERIFY(!importDialog->property("visible").toBool());
    }
    QVERIFY(controller->connectToServer(QStringLiteral("127.0.0.1"), port,
                                        QString(), 1));
    QTRY_COMPARE_WITH_TIMEOUT(controller->totalDataCount(), 1, 5000);
    QVariant drawerOpened;
    QVERIFY(QMetaObject::invokeMethod(commandDrawer, "openForPoint",
                                     Q_RETURN_ARG(QVariant, drawerOpened),
                                     Q_ARG(QVariant, 6001), Q_ARG(QVariant, 3),
                                     Q_ARG(QVariant, QStringLiteral("1号主变分接头升降")),
                                     Q_ARG(QVariant, QString()),
                                     Q_ARG(QVariant, QStringLiteral("分")),
                                     Q_ARG(QVariant, QStringLiteral("有效"))));
    QVERIFY(drawerOpened.toBool());
    QTRY_VERIFY(commandDrawer->property("shown").toBool());
    QTest::qWait(250);
    QCOMPARE(warnings.count(), 0);
    const QString capture = qEnvironmentVariable("IEC104_QA_CAPTURE");
    if (!capture.isEmpty())
        QVERIFY(window.grabWindow().save(capture));
    controller->disconnectFromServer();
    item->setParentItem(nullptr);
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 3000);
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
