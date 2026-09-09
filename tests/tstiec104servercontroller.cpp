#include "iec104servercontroller.h"
#include <powercomm/iec104/iec104client.h>
#include <QGuiApplication>
#include <QFontDatabase>
#include <QFile>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTcpServer>
#include <QtTest>

using PowerComm::Iec104::Iec104Client;

class Iec104ServerControllerTest : public QObject
{
    Q_OBJECT
private slots:
    void init() { QSettings().clear(); }
    void validatesConfigurationAndPoints();
    void pointFiltersSelectionAndLimit();
    void loopbackInterrogationAndSubmission();
    void failureCancelRestartAndRelease();
    void loadsAndOperatesPage();
};

static QString freePort()
{
    QTcpServer probe;
    if (!probe.listen(QHostAddress::LocalHost)) return {};
    return QString::number(probe.serverPort());
}

void Iec104ServerControllerTest::validatesConfigurationAndPoints()
{
    Iec104ServerController c;
    QVERIFY(!c.start("bad", "2404", "1", "5"));
    QVERIFY(!c.start("::1", "2404", "1", "5"));
    QVERIFY(!c.start("127.0.0.1", "", "1", "5"));
    QVERIFY(!c.start("127.0.0.1", "65536", "1", "5"));
    QVERIFY(!c.start("127.0.0.1", "2404", "", "5"));
    QVERIFY(!c.start("127.0.0.1", "2404", "-1", "5"));
    QVERIFY(!c.start("127.0.0.1", "2404", "1", "11"));
    QVERIFY(!c.start("127.0.0.1", "2404", "1", "5"));
    QVERIFY(c.errorText().contains(QStringLiteral("点表")));
    QVERIFY(c.saveConfiguration("127.0.0.1", "1", "0", "1"));
    QVERIFY(c.saveConfiguration("127.0.0.1", "65535", "65535", "10"));
    Iec104ServerController restored;
    QCOMPARE(restored.listenPort(), 65535);
    QCOMPARE(restored.commonAddress(), 65535);
    QCOMPARE(restored.maximumClients(), 10);
    QVERIFY(!c.savePoint(-1, "0", 1, "point", "1", "", 0));
    QVERIFY(!c.savePoint(-1, "16777216", 1, "point", "1", "", 0));
    QVERIFY(!c.savePoint(-1, "1", 1, "", "1", "", 0));
    QVERIFY(!c.savePoint(-1, "1", 1, "point", "2", "", 0));
    QVERIFY(!c.savePoint(-1, "1", 2, "point", "nan", "", 0));
    QVERIFY(!c.savePoint(-1, "1", 2, "point", "1e100", "", 0));
    QVERIFY(!c.savePoint(-1, "1", 7, "point", "1", "", 0));
    QVERIFY(!c.savePoint(-1, "1", 1, "point", "1", "", 256));
    QVERIFY(c.savePoint(-1, "1", 1, "breaker", "1", "", 0));
    QVERIFY(!c.savePoint(-1, "1", 1, "duplicate", "0", "", 0));
    QVERIFY(c.savePoint(1, "1", 1, "breaker", "0", "", 128));
    QVERIFY(c.savePoint(-1, "16777215", 2, "voltage", "-12.5", "V", 16));
    QCOMPARE(Iec104ServerPointModel::MaximumPoints,
             PowerComm::Iec104::Iec104Server::MaximumPointCount);
    QVERIFY(!c.saveControl(-1, -1, "11", 3, "breaker command", "16777215"));
    QVERIFY(!c.saveControl(-1, -1, "11", 4, "setpoint", "1"));
    QVERIFY(c.saveControl(-1, -1, "11", 3, "breaker command", "1"));
    QVERIFY(c.saveControl(-1, -1, "22", 4, "voltage setpoint", "16777215"));
    QCOMPARE(c.controlCount(), 2);
    QCOMPARE(c.unmappedControlCount(), 0);
    QVERIFY(!c.saveControl(-1, -1, "11", 3, "duplicate", "1"));
    QVERIFY(c.savePoint(1, "1", 2, "breaker changed type", "0", "V", 0));
    QCOMPARE(c.unmappedControlCount(), 1);
    c.selectPoint(1, true);
    QCOMPARE(c.selectedPoint().value("value").toString(), QStringLiteral("0"));
    QVERIFY(!c.sendSelected("0"));
    QCOMPARE(c.pointCount(), 2);
}

void Iec104ServerControllerTest::pointFiltersSelectionAndLimit()
{
    Iec104ServerController c;
    QVERIFY(c.savePoint(-1, "1001", 1, "breaker", "1", "", 0));
    QVERIFY(c.savePoint(-1, "4001", 2, "voltage", "220.5", "kV", 0));
    c.filterPoints("", 1); QCOMPARE(c.visiblePointCount(), 1);
    c.selectVisible(true); QCOMPARE(c.selectedCount(), 1);
    c.filterPoints("voltage", 0); QCOMPARE(c.visiblePointCount(), 1);
    c.selectVisible(true); QCOMPARE(c.selectedCount(), 2);
    c.filterPoints("no match", 0); QCOMPARE(c.visiblePointCount(), 0);
    c.filterPoints("220.5", 2); QCOMPARE(c.visiblePointCount(), 1);
    c.filterPoints("", 0);
    c.setPointColumnFilter(1, "1001"); QCOMPARE(c.visiblePointCount(), 1);
    c.setPointColumnFilter(2, QStringLiteral("遥测")); QCOMPARE(c.visiblePointCount(), 0);
    c.setPointColumnFilter(1, ""); QCOMPARE(c.visiblePointCount(), 1);
    c.setPointColumnFilter(2, "");
    c.setPointColumnFilter(4, "220.5"); QCOMPARE(c.visiblePointCount(), 1);
    c.setPointColumnFilter(4, "");
    c.selectVisible(false); QCOMPARE(c.selectedCount(), 0);
    Iec104ServerPointModel model;
    Iec104ServerPoint point;
    for (int i = 1; i <= Iec104ServerPointModel::MaximumPoints; ++i) {
        point.ioa = i; QVERIFY(model.upsert(point));
    }
    point.ioa++; QVERIFY(!model.upsert(point));
    point.ioa = 1; point.value = 42; QVERIFY(model.upsert(point));
    QCOMPARE(model.point(1)->value, 42.0);
}

void Iec104ServerControllerTest::loopbackInterrogationAndSubmission()
{
    Iec104ServerController c;
    QVERIFY(c.savePoint(-1, "1001", 1, "breaker", "1", "", 0));
    QVERIFY(c.saveControl(-1, -1, "11", 3, "breaker command", "1001"));
    const QString port = freePort(); QVERIFY(!port.isEmpty());
    QVERIFY(c.start("127.0.0.1", port, "1", "2"));
    QVERIFY(!c.start("127.0.0.1", port, "1", "2"));
    QTRY_VERIFY(c.running());
    QVERIFY(!c.saveConfiguration("127.0.0.1", "2404", "1", "2"));
    Iec104Client client;
    QSignalSpy received(&client, &Iec104Client::yxDataReceived);
    QSignalSpy commands(&client, &Iec104Client::commandFinished);
    client.connectTo("127.0.0.1", port.toInt());
    QTRY_VERIFY(client.isConnected()); QTRY_COMPARE(c.activeClientCount(), 1);
    client.sendGeneralInterrogation(); QTRY_VERIFY(!received.isEmpty());
    QCOMPARE(received.last()[0].toUInt(), quint32(1001));
    QCOMPARE(received.last()[1].toBool(), true);
    QVERIFY(client.sendRemoteControl(11, false));
    QTRY_COMPARE(commands.size(), 2);
    QVERIFY(commands.last()[2].toBool());
    QTRY_VERIFY(received.last()[0].toUInt() == quint32(1001)
                && !received.last()[1].toBool());
    QVERIFY(client.sendRemoteControl(12, true));
    QTRY_COMPARE(commands.size(), 3);
    QVERIFY(!commands.last()[2].toBool());
    QVERIFY(c.savePoint(1001, "1001", 1, "breaker", "0", "", 128));
    c.selectPoint(1001, true);
    QVERIFY(!c.sendSelected("9999"));
    const QString key = c.sendTargets()[1].toMap()["key"].toString();
    const int before = received.size();
    QVERIFY(c.sendSelected(key));
    QVERIFY(!c.sendSelected(key));
    QTRY_VERIFY(!c.sending()); QTRY_VERIFY(received.size() > before);
    QCOMPARE(received.last()[1].toBool(), false);
    QCOMPARE(received.last()[2].toUInt(), quint32(128));
    QVERIFY(c.receiveCount() > 0); QVERIFY(c.sendCount() > 0);
    QTRY_VERIFY(c.logController()->frameCount() > 0);
    QTRY_VERIFY(c.logController()->eventCount() > 0);
    c.disconnectClient(key); QTRY_COMPARE(c.clientCount(), 0);
    QVERIFY(c.running());
    c.stop(); QTRY_VERIFY(!c.busy()); QVERIFY(!c.running());
    QCOMPARE(c.pointCount(), 1);
}

void Iec104ServerControllerTest::failureCancelRestartAndRelease()
{
    const QString port = freePort(); QVERIFY(!port.isEmpty());
    {
        Iec104ServerController first, second;
        QVERIFY(first.savePoint(-1, "1", 1, "first", "0", "", 0));
        QVERIFY(second.savePoint(-1, "1", 1, "second", "0", "", 0));
        QVERIFY(first.start("127.0.0.1", port, "1", "2")); QTRY_VERIFY(first.running());
        QVERIFY(second.start("127.0.0.1", port, "1", "2"));
        QTRY_VERIFY(!second.busy()); QVERIFY(!second.running()); QVERIFY(!second.errorText().isEmpty());
        first.stop(); first.stop(); QTRY_VERIFY(!first.busy());
        QVERIFY(second.start("127.0.0.1", port, "1", "2"));
        second.stop(); QTRY_VERIFY(!second.busy()); QVERIFY(!second.running());
        QVERIFY(second.start("127.0.0.1", port, "1", "2")); QTRY_VERIFY(second.running());
    }
    QTcpServer probe; QVERIFY(probe.listen(QHostAddress::LocalHost, port.toUShort()));
}

void Iec104ServerControllerTest::loadsAndOperatesPage()
{
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(&engine, QUrl("qrc:/qt/qml/PowerCommTools/qml/pages/Iec104ServerPage.qml"));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    QQuickWindow window;
    window.setColor(QColor(QStringLiteral("#f3f8ff")));
    window.resize(1260, 780);
    auto *item = qobject_cast<QQuickItem *>(page.get()); QVERIFY(item);
    item->setParentItem(window.contentItem()); item->setSize(QSizeF(1260, 780));
    window.show();
    auto *importButton = page->findChild<QObject *>("btn_104srv_import");
    QVERIFY(importButton);
    auto *importDialog = page->findChild<QObject *>("dlg_104_point_import");
    QVERIFY(importDialog);
    for (int attempt = 0; attempt < 2; ++attempt) {
        QVERIFY(QMetaObject::invokeMethod(importButton, "clicked"));
        QTRY_VERIFY(importDialog->property("visible").toBool());
        QVERIFY(QMetaObject::invokeMethod(importDialog, "close"));
        QTRY_VERIFY(!importDialog->property("visible").toBool());
    }
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto *c = page->findChild<Iec104ServerController *>(); QVERIFY(c);
    auto *listen = page->findChild<QObject *>("btn_104srv_listen"); QVERIFY(listen);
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
    auto *ip = page->findChild<QObject *>("le_104srv_address"); QVERIFY(ip);
    auto *port = page->findChild<QObject *>("le_104srv_port"); QVERIFY(port);
    ip->setProperty("text", "127.0.0.1"); port->setProperty("text", freePort());
    QVERIFY(QMetaObject::invokeMethod(listen, "clicked"));
    QTRY_VERIFY(importDialog->property("visible").toBool());
    QVERIFY(!c->running());
    QTemporaryDir pointDir;
    QVERIFY(pointDir.isValid());
    const QString pointPath = pointDir.filePath(QStringLiteral("serverpoints.csv"));
    QFile pointFile(pointPath);
    QVERIFY(pointFile.open(QIODevice::WriteOnly));
    const QByteArray pointCsv("ioa,name,type\n900,imported point,YX\n");
    QCOMPARE(pointFile.write(pointCsv), qint64(pointCsv.size()));
    pointFile.close();
    QVERIFY(c->importPointTable(QUrl::fromLocalFile(pointPath)));
    QTRY_COMPARE(c->pointCount(), 1);
    QTRY_VERIFY(c->running());
    QTRY_VERIFY(!importDialog->property("visible").toBool());
    QVERIFY(!ip->property("enabled").toBool());
    auto *add = page->findChild<QObject *>("btn_104srv_add"); QVERIFY(add);
    QVERIFY(QMetaObject::invokeMethod(add, "clicked"));
    auto *ioa = page->findChild<QObject *>("le_104srv_point_ioa"); QVERIFY(ioa);
    auto *name = page->findChild<QObject *>("le_104srv_point_name"); QVERIFY(name);
    ioa->setProperty("text", "1001"); name->setProperty("text", "test breaker");
    auto *value = page->findChild<QObject *>("le_104srv_point_value"); QVERIFY(value);
    value->setProperty("text", "2");
    auto *save = page->findChild<QObject *>("btn_104srv_point_save"); QVERIFY(save);
    QVERIFY(QMetaObject::invokeMethod(save, "clicked")); QCOMPARE(c->pointCount(), 1);
    QVERIFY(!c->errorText().isEmpty());
    value->setProperty("text", "1");
    QVERIFY(QMetaObject::invokeMethod(save, "clicked")); QCOMPARE(c->pointCount(), 2);
    const QString screenshot = qEnvironmentVariable("POWERCOMMTOOLS_TEST_SCREENSHOT");
    if (!screenshot.isEmpty()) {
        QCoreApplication::processEvents();
        QVERIFY(window.grabWindow().save(screenshot));
    }
    c->stop(); QTRY_VERIFY(!c->busy());
    QVERIFY(c->saveControl(-1, -1, "11", 3, "test command", "1001"));
    auto *dataTabs = page->findChild<QObject *>("tab_104srv_data"); QVERIFY(dataTabs);
    dataTabs->setProperty("currentIndex", 1);
    QCoreApplication::processEvents();
    auto *controlList = page->findChild<QQuickItem *>("lsv_104srv_controls");
    QVERIFY(controlList && controlList->isVisible());
    QCOMPARE(c->controlCount(), 1);
    QCoreApplication::processEvents();
    QVERIFY2(warnings.isEmpty(), "QML emitted warnings while loading or operating the server page");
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
