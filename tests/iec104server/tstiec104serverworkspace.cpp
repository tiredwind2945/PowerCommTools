#include "iec104servercontroller.h"
#include "communicationlogreader.h"
#include <powercomm/iec104/iec104client.h>
#include <QFile>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QTemporaryDir>
#include <QTcpServer>
#include <QtTest>

using PowerComm::Iec104::Iec104Client;

namespace {
QUrl writeTable(const QTemporaryDir &dir, const QByteArray &csv)
{
    QFile file(dir.filePath(QStringLiteral("points.csv")));
    if (!file.open(QIODevice::WriteOnly) || file.write(csv) != csv.size())
        return {};
    return QUrl::fromLocalFile(file.fileName());
}
}

class Iec104ServerWorkspaceTest : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase()
    {
        QVERIFY(m_settings.isValid());
        QQuickStyle::setStyle("Basic");
        QCoreApplication::setOrganizationName("PowerCommTests");
        QCoreApplication::setApplicationName("Iec104ServerWorkspaceTest");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_settings.path());
    }
    void init() { QSettings().clear(); }
    void commandAndRecordingLifecycle();
    void disconnectRequiresExplicitSendTarget();

private:
    QTemporaryDir m_settings;
};

void Iec104ServerWorkspaceTest::commandAndRecordingLifecycle()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Iec104ServerController server;
    QVERIFY(server.applyAdvancedSettings("127.0.0.1", 1).isEmpty());
    QVERIFY(server.importPointTable(writeTable(dir, "ioa,name,type\n1,breaker,YX\n6001,command,YK\n")));
    QTRY_VERIFY(!server.importing());
    QTcpServer probe;
    QVERIFY(probe.listen(QHostAddress::LocalHost));
    const auto port = probe.serverPort();
    probe.close();
    QVERIFY(server.start(QString::number(port), "2"));
    QTRY_VERIFY(server.running());
    auto *log = server.logController();
    log->setExportDirectory(QUrl::fromLocalFile(dir.path()));
    QCOMPARE(log->startRecording(), QString());
    const auto recording = log->recordingDirectory();

    Iec104Client client;
    client.setAutoReconnect(false);
    client.connectTo("127.0.0.1", port);
    QTRY_VERIFY(client.isConnected());
    QTRY_COMPARE(server.activeClientCount(), 1);
    QSignalSpy confirmed(&client, &Iec104Client::commandFinished);
    QVERIFY(client.sendRemoteSelect(6001, true));
    QTRY_VERIFY(server.commandVisible() && server.commandKnown());
    QTRY_COMPARE(confirmed.count(), 1);
    QCOMPARE(confirmed.first().at(1).toUInt(), 6001u);
    QVERIFY(confirmed.first().at(2).toBool());
    QVERIFY(client.sendRemoteExecute(6001, true));
    QTRY_VERIFY(server.commandApplied());
    QCOMPARE(server.commandIoa(), 6001);
    QTRY_VERIFY(!server.commandVisible());

    server.stop();
    QTRY_VERIFY(!server.busy() && !server.running() && !client.isConnected());
    log->stopRecording();
    const auto result = CommunicationLogReader::read(recording);
    QVERIFY2(result.success, qPrintable(result.error));
    QVERIFY(!result.snapshot.frames.isEmpty());
    for (const auto &frame : result.snapshot.frames)
        QCOMPARE(frame.localEndpoint, "127.0.0.1:" + QString::number(port));
}

void Iec104ServerWorkspaceTest::disconnectRequiresExplicitSendTarget()
{
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(&engine, QUrl("qrc:/qt/qml/PowerComm/IEC104/Iec104ServerPage.qml"));
    QQuickWindow window;
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(page.data());
    auto *server = page->findChild<Iec104ServerController *>();
    auto *target = page->findChild<QQuickItem *>("cmb_104srv_target");
    auto *send = page->findChild<QQuickItem *>("btn_104srv_send");
    auto *portField = page->findChild<QQuickItem *>("le_104srv_port");
    auto *maximumField = page->findChild<QQuickItem *>("le_104srv_maximum");
    auto *listen = page->findChild<QQuickItem *>("btn_104srv_listen");
    QVERIFY(item && server && target && send && portField && maximumField && listen);
    QCOMPARE(page->findChildren<Iec104ServerController *>().size(), 1);
    QVERIFY(!page->findChild<QObject *>("lsv_104srv_instances"));
    window.resize(1260, 780);
    item->setParentItem(window.contentItem());
    item->setSize(window.size());
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QVERIFY(portField->isVisible() && maximumField->isVisible());

    QVERIFY(server->applyAdvancedSettings("127.0.0.1", 1).isEmpty());
    QVERIFY(server->loadExamplePointTable());
    QTRY_VERIFY(!server->importing());
    QCOMPARE(server->pointCount(), 640);
    QVERIFY(server->examplePointTable());
    QVERIFY(!server->running() && !server->busy() && !server->simulationActive());
    QTcpServer probe;
    QVERIFY(probe.listen(QHostAddress::LocalHost));
    const auto port = probe.serverPort();
    probe.close();
    QVERIFY(portField->setProperty("text", QString::number(port)));
    QVERIFY(maximumField->setProperty("text", "2"));
    QVERIFY(QMetaObject::invokeMethod(listen, "clicked"));
    QTRY_VERIFY(server->running());
    QCOMPARE(server->listenPort(), int(port));
    QCOMPARE(server->maximumClients(), 2);
    server->selectPoint(1, true);
    Iec104Client client1, client2;
    client1.setAutoReconnect(false);
    client2.setAutoReconnect(false);
    QSignalSpy values1(&client1, &Iec104Client::yxDataReceived);
    QSignalSpy values2(&client2, &Iec104Client::yxDataReceived);
    client1.connectTo("127.0.0.1", port);
    QTRY_COMPARE(server->activeClientCount(), 1);
    client2.connectTo("127.0.0.1", port);
    QTRY_COMPARE(server->activeClientCount(), 2);
    QTRY_COMPARE(target->property("count").toInt(), 3);
    const auto key = server->sendTargets().at(1).toMap()["key"].toString();
    QCOMPARE(target->property("currentValue").toString(), "0");
    target->forceActiveFocus();
    QTest::keyClick(&window, Qt::Key_Down);
    QTRY_COMPARE(server->sendTargetKey(), key);
    QCOMPARE(target->property("currentValue").toString(), key);
    QVERIFY(send->isEnabled());
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
                      send->mapToScene(send->boundingRect().center()).toPoint());
    QTRY_VERIFY(!values1.isEmpty() && !server->sending());
    client1.disconnect();
    QTRY_COMPARE(server->activeClientCount(), 1);
    QVERIFY(server->sendTargetKey().isEmpty());
    QCOMPARE(target->property("currentIndex").toInt(), -1);
    QVERIFY(!send->isEnabled());
    QVERIFY(!server->sendSelected(key));
    QVERIFY(values2.isEmpty());
    target->forceActiveFocus();
    QTest::keyClick(&window, Qt::Key_Down);
    QTRY_COMPARE(server->sendTargetKey(), "0");
    QVERIFY(send->isEnabled());
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
                      send->mapToScene(send->boundingRect().center()).toPoint());
    QTRY_COMPARE(values2.size(), 1);
    QCOMPARE(values2.first().first().toUInt(), 1u);
    server->stop();
    QTRY_VERIFY(!server->running() && !server->busy());
    QCOMPARE(warnings.count(), 0);
}

QTEST_MAIN(Iec104ServerWorkspaceTest)
#include "tstiec104serverworkspace.moc"
