#include "iec104serverinstancemodel.h"
#include "iec104servercontroller.h"
#include "communicationlogreader.h"
#include <powercomm/iec104/iec104client.h>
#include <QFile>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QScopeGuard>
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

class Iec104ServerInstancesTest : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase()
    {
        QVERIFY(m_settings.isValid());
        QQuickStyle::setStyle("Basic");
        QCoreApplication::setOrganizationName("PowerCommTests");
        QCoreApplication::setApplicationName("Iec104ServerInstancesTest");
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_settings.path());
    }
    void init() { QSettings().clear(); }
    void listValidationAndRemoval();
    void newInstanceRestoresExampleUntilCleared();
    void restoresValidEntriesAndRemovesOnlyTheirSettings();
    void selectionPreservesNewerList();
    void failedSavePreservesInstances();
    void copyAndRestoreIndependentSettings();
    void simultaneousListenersAndLifecycle();
    void switchesWithoutBroadeningSendTarget();
    void switchesServerCards();

private:
    QTemporaryDir m_settings;
};

void Iec104ServerInstancesTest::listValidationAndRemoval()
{
    Iec104ServerInstanceModel model;
    QCOMPARE(model.count(), 1);
    QCOMPARE(model.maximumCount(), 8);
    QCOMPARE(model.activeController()->listenPort(), 2404);
    QCOMPARE(model.suggestedPort(), 2405);
    const int previousLimit = model.activeController()->maximumClients();
    QVERIFY(!model.activeController()->start("2405", "9"));
    QCOMPARE(model.activeController()->listenPort(), 2404);
    QCOMPARE(model.activeController()->maximumClients(), previousLimit);
    QVERIFY(!model.selectInstance(-1));
    QVERIFY(!model.removeInstance(0));
    QVERIFY(!model.addInstance(" ", 2405, 5));
    QVERIFY(!model.addInstance(model.activeName(), 2405, 5));
    QVERIFY(!model.addInstance("north", 2404, 5));
    QVERIFY(!model.addInstance("north", 0, 5));
    QVERIFY(!model.addInstance("north", 65536, 5));
    QVERIFY(!model.addInstance("north", 2405, 11));
    QVERIFY(model.addInstance("north", 65535, 1));
    auto *north = model.activeController();
    QCOMPARE(north->listenPort(), 65535);
    QTRY_VERIFY(!north->importing());
    QVERIFY(north->examplePointTable());
    QVERIFY(!model.configureInstance(1, "south", 2404, 10));
    QVERIFY(!model.configureInstance(1, "south", 1, 0));
    QCOMPARE(model.activeName(), "north");
    QCOMPARE(north->maximumClients(), 1);
    QVERIFY(model.configureInstance(1, "south", 1, 10));
    QCOMPARE(north->listenPort(), 1);
    QCOMPARE(north->maximumClients(), 10);
    QVERIFY(north->logController()->protocolDisplayName().contains("south"));
    QVERIFY(!model.copyInstance(1, "duplicate", 1));
    QVERIFY(model.removeInstance(0));
    QCOMPARE(model.activeIndex(), 0);
    QCOMPARE(model.activeController(), north);
    for (int i = 1; i < model.maximumCount(); ++i)
        QVERIFY(model.addInstance(model.suggestedName(), model.suggestedPort(), 5));
    QVERIFY(!model.addInstance("extra", 6000, 5));
    QCOMPARE(model.logControllers().size(), model.maximumCount());
    QTRY_VERIFY(!model.activeController()->importing());
    QVERIFY(model.removeInstance(model.activeIndex()));
    QVERIFY(model.activeController());
    QCOMPARE(model.count(), 7);
}

void Iec104ServerInstancesTest::newInstanceRestoresExampleUntilCleared()
{
    {
        Iec104ServerInstanceModel model;
        QVERIFY(model.addInstance("east", 2405, 3));
        // 保存后立即关闭，即使解析还在后台运行，下一次打开也应使用示例。
        QVERIFY(model.activeController()->importing());
    }
    {
        Iec104ServerInstanceModel restored;
        QCOMPARE(restored.activeName(), "east");
        auto *east = restored.activeController();
        QTRY_COMPARE(east->pointCount(), 640);
        QVERIFY(east->examplePointTable());
        QVERIFY(!east->running() && !east->busy() && !east->simulationActive());
        QVERIFY(east->clearPointTable());
        QVERIFY(restored.copyInstance(1, "copy", 2406));
        QVERIFY(!restored.activeController()->importing());
        QCOMPARE(restored.activeController()->pointCount(), 0);
    }
    Iec104ServerInstanceModel reopened;
    QCoreApplication::processEvents();
    for (int row : {1, 2}) {
        QVERIFY(reopened.selectInstance(row));
        auto *server = reopened.activeController();
        QVERIFY(!server->importing());
        QCOMPARE(server->pointCount(), 0);
        QVERIFY(!server->examplePointTable());
    }
}

void Iec104ServerInstancesTest::restoresValidEntriesAndRemovesOnlyTheirSettings()
{
    {
        Iec104ServerInstanceModel model;
        QVERIFY(model.addInstance("east", 2405, 1));
        auto *east = model.activeController();
        QVERIFY(east->saveSimulationOptions(east->simulationOptions()));
    }
    QSettings settings;
    settings.beginGroup("protocols/iec104/serverInstances");
    auto items = settings.value("instances").toList();
    QCOMPARE(items.size(), 2);
    const auto id = items.last().toMap().value("id").toString();
    QVERIFY(!id.isEmpty() && settings.contains(id + "/simulation/maximum"));
    auto invalid = items.last().toMap();
    invalid["name"] = "alias";
    items.append(invalid);
    invalid["id"] = "other/group";
    items.append(invalid);
    settings.setValue("instances", items);
    settings.setValue("other/group/port", 3456);
    settings.setValue("activeId", "other/group");
    settings.sync();
    Iec104ServerInstanceModel restored;
    QCOMPARE(restored.count(), 2);
    QCOMPARE(restored.activeIndex(), 0);
    QCOMPARE(restored.activeController()->listenPort(), 2404);
    QVERIFY(restored.removeInstance(1));
    settings.sync();
    QVERIFY(!settings.childGroups().contains(id));
    QCOMPARE(settings.value("other/group/port").toInt(), 3456);
    Iec104ServerInstanceModel reopened;
    QCOMPARE(reopened.count(), 1);
    QCOMPARE(reopened.activeController()->listenPort(), 2404);
}

void Iec104ServerInstancesTest::selectionPreservesNewerList()
{
    Iec104ServerInstanceModel first;
    QVERIFY(first.addInstance("west", 2405, 3));
    Iec104ServerInstanceModel second;
    QVERIFY(first.addInstance("east", 2406, 2));
    QVERIFY(second.selectInstance(0));
    Iec104ServerInstanceModel restored;
    QCOMPARE(restored.count(), 3);
    QCOMPARE(restored.activeIndex(), 0);
    QVERIFY(restored.selectInstance(2));
    QCOMPARE(restored.activeName(), "east");
}

void Iec104ServerInstancesTest::failedSavePreservesInstances()
{
    Iec104ServerInstanceModel model;
    QVERIFY(model.addInstance("west", 2405, 3));
    auto *west = model.activeController();
    QTRY_VERIFY(!west->importing());
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const auto blocker = writeTable(dir, "not a directory");
    QVERIFY(!blocker.isEmpty());
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, blocker.toLocalFile());
    const auto restore = qScopeGuard([this] {
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_settings.path());
    });
    QVERIFY(!model.configureInstance(1, "new", 2406, 4));
    QVERIFY(!model.addInstance("east", 2407, 5));
    QVERIFY(!model.removeInstance(1));
    QVERIFY(!model.errorText().isEmpty());
    QCOMPARE(model.count(), 2);
    QCOMPARE(model.activeName(), "west");
    QCOMPARE(model.activeController(), west);
    QCOMPARE(west->listenPort(), 2405);
    QCOMPARE(west->maximumClients(), 3);
    QVERIFY(model.selectInstance(0));
    QCOMPARE(model.activeIndex(), 0);
    QVERIFY(!model.errorText().isEmpty());
    QTemporaryDir points;
    QVERIFY(west->importPointTable(writeTable(points, "ioa,name,type\n1,breaker,YX\n")));
    QTRY_VERIFY(!west->importing());
    QCOMPARE(west->pointCount(), 1);
    QVERIFY(west->importMessage().contains(QStringLiteral("保存失败")));
    QCOMPARE(model.activeController()->pointCount(), 0);
}

void Iec104ServerInstancesTest::copyAndRestoreIndependentSettings()
{
    QTemporaryDir dir, otherDir;
    QVERIFY(dir.isValid() && otherDir.isValid());
    const auto file = writeTable(dir, "ioa,name,type\n69,left,YX\n70,right,YX\n24577,control,YK\n");
    const auto otherFile = writeTable(otherDir, "ioa,name,type\n7,other,YX\n");
    QVERIFY(!file.isEmpty() && !otherFile.isEmpty());
    {
        Iec104ServerController legacy;
        QVERIFY(legacy.saveConfiguration("4100", "4"));
        legacy.setClockSyncResponse(false);
        QVERIFY(legacy.importPointTable(file));
        QTRY_VERIFY(!legacy.importing());
        QVERIFY(legacy.setFeedbackMapping(24577, 69));
    }
    {
        Iec104ServerInstanceModel model;
        auto *first = model.activeController();
        QCOMPARE(first->listenPort(), 4100);
        QTRY_COMPARE(first->pointCount(), 3);
        QTRY_VERIFY(!first->importing());
        QCOMPARE(first->feedbackMapping(24577)["ioa"].toInt(), 69);
        QVERIFY(first->applyAdvancedSettings("127.0.0.1", 12, 1, true).isEmpty());
        QVERIFY(first->assignStatusValue(69, true, 0, false, false));
        auto options = first->simulationOptions();
        options["maximum"] = 125;
        QVERIFY(first->saveSimulationOptions(options));
        QVERIFY(model.copyInstance(0, "copy", 4101));
        auto *copy = model.activeController();
        QSettings settings;
        settings.beginGroup("protocols/iec104/serverInstances");
        const auto copyId = settings.value("activeId").toString();
        QVERIFY(!copyId.isEmpty());
        QCOMPARE(settings.value(copyId + "/simulation/schemaVersion").toInt(), 3);
        QCOMPARE(settings.value(copyId + "/simulation/maximum").toInt(), 125);
        QVERIFY(copy != first);
        QCOMPARE(copy->listenPort(), 4101);
        QCOMPARE(copy->maximumClients(), 4);
        QCOMPARE(copy->commonAddress(), 12);
        QVERIFY(copy->soeEnabled());
        QVERIFY(!copy->clockSyncResponse());
        QCOMPARE(copy->simulationOptions(), first->simulationOptions());
        QTRY_COMPARE(copy->pointCount(), 3);
        QTRY_VERIFY(!copy->importing());
        QCOMPARE(copy->feedbackMapping(24577)["ioa"].toInt(), 69);
        QCOMPARE(copy->feedbackMapping(24577)["value"].toDouble(), 0.0);
        QCOMPARE(first->feedbackMapping(24577)["value"].toDouble(), 1.0);
        QVERIFY(copy->setFeedbackMapping(24577, 70));
        options["maximum"] = 225;
        QVERIFY(copy->saveSimulationOptions(options));
        copy->setClockSyncResponse(true);
        QVERIFY(model.configureInstance(1, "renamed", 4102, 6));
        QVERIFY(model.addInstance("other", 4103, 5));
        auto *other = model.activeController();
        QTRY_COMPARE(other->pointCount(), 640);
        QVERIFY(other->examplePointTable());
        QVERIFY(other->importPointTable(otherFile));
        QTRY_VERIFY(!other->importing());
        QCOMPARE(other->pointCount(), 1);
        QVERIFY(model.selectInstance(1));
    }
    Iec104ServerInstanceModel restored;
    QCOMPARE(restored.count(), 3);
    QCOMPARE(restored.activeName(), "renamed");
    auto *copy = restored.activeController();
    QCOMPARE(copy->listenPort(), 4102);
    QCOMPARE(copy->maximumClients(), 6);
    QCOMPARE(copy->commonAddress(), 1);
    QVERIFY(!copy->soeEnabled() && !copy->running() && !copy->simulationActive());
    QVERIFY(copy->clockSyncResponse());
    QCOMPARE(copy->simulationOptions()["maximum"].toInt(), 225);
    QTRY_COMPARE(copy->feedbackMapping(24577)["ioa"].toInt(), 70);
    QVERIFY(restored.selectInstance(0));
    auto *first = restored.activeController();
    QCOMPARE(first->listenPort(), 4100);
    QVERIFY(!first->clockSyncResponse());
    QCOMPARE(first->simulationOptions()["maximum"].toInt(), 125);
    QTRY_COMPARE(first->feedbackMapping(24577)["ioa"].toInt(), 69);
    QVERIFY(restored.selectInstance(2));
    QTRY_COMPARE(restored.activeController()->pointCount(), 1);
}

void Iec104ServerInstancesTest::simultaneousListenersAndLifecycle()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const auto file = writeTable(dir, "ioa,name,type\n1,breaker,YX\n6001,command,YK\n");
    QTcpServer probeA, probeB;
    QVERIFY(probeA.listen(QHostAddress::LocalHost));
    QVERIFY(probeB.listen(QHostAddress::LocalHost));
    const QString portA = QString::number(probeA.serverPort());
    const QString portB = QString::number(probeB.serverPort());
    Iec104ServerInstanceModel model;
    auto *a = model.activeController();
    QVERIFY(a->saveConfiguration(portA, "2"));
    QVERIFY(model.addInstance("B", portB.toInt(), 2));
    auto *b = model.activeController();
    QTRY_VERIFY(!b->importing());
    for (auto *server : {a, b}) {
        QVERIFY(server->applyAdvancedSettings("127.0.0.1", 1).isEmpty());
        QVERIFY(server->importPointTable(file));
    }
    QVERIFY(!model.removeInstance(1));
    QTRY_VERIFY(!a->importing() && !b->importing());
    QVERIFY(b->assignStatusValue(1, true, 0, false, false));
    // 直接修改端口或启动同样不能绕开列表校验，即使目标实例尚未启动。
    QVERIFY(!b->saveConfiguration(portA, "3"));
    QVERIFY(!b->start(portA, "3"));
    QCOMPARE(b->listenPort(), portB.toInt());
    QCOMPARE(b->maximumClients(), 2);
    probeA.close();
    probeB.close();
    QVERIFY(a->start(portA, "2"));
    QVERIFY(b->start(portB, "2"));
    QTRY_VERIFY(a->running() && b->running());
    QVERIFY(!model.removeInstance(0));
    QVERIFY(!model.configureInstance(1, "B", 1, 5));
    for (auto *server : {a, b}) {
        server->logController()->setExportDirectory(QUrl::fromLocalFile(dir.path()));
        QCOMPARE(server->logController()->startRecording(), QString());
    }
    const auto recordingA = a->logController()->recordingDirectory();
    const auto recordingB = b->logController()->recordingDirectory();
    QVERIFY(recordingA != recordingB);
    QHash<quint32, bool> valuesA, valuesB;
    Iec104Client clientA, clientB;
    clientA.setAutoReconnect(false);
    clientB.setAutoReconnect(false);
    connect(&clientA, &Iec104Client::yxDataReceived, this,
            [&](quint32 ioa, bool value) { valuesA.insert(ioa, value); });
    connect(&clientB, &Iec104Client::yxDataReceived, this,
            [&](quint32 ioa, bool value) { valuesB.insert(ioa, value); });
    clientA.connectTo("127.0.0.1", portA.toInt());
    clientB.connectTo("127.0.0.1", portB.toInt());
    QTRY_VERIFY(clientA.isConnected() && clientB.isConnected());
    QTRY_VERIFY(a->activeClientCount() == 1 && b->activeClientCount() == 1);
    QVERIFY(model.selectInstance(0));
    QCOMPARE(model.activeController(), a);
    clientA.sendGeneralInterrogation();
    clientB.sendGeneralInterrogation();
    QTRY_VERIFY(valuesA.contains(1) && valuesB.contains(1));
    QVERIFY(!valuesA.value(1));
    QVERIFY(valuesB.value(1));
    QVERIFY(a->logController() != b->logController());
    // 后台完成的命令按期收起，另一个站的拒绝详情保留。
    QVERIFY(model.selectInstance(1));
    QVERIFY(clientB.sendRemoteSelect(9999, true));
    QTRY_VERIFY(b->commandRejected());
    QSignalSpy confirmed(&clientA, &Iec104Client::commandFinished);
    QVERIFY(clientA.sendRemoteSelect(6001, true));
    QTRY_VERIFY(a->commandVisible() && a->commandKnown());
    QTRY_COMPARE(confirmed.count(), 1);
    QCOMPARE(confirmed.first().at(1).toUInt(), 6001u);
    QVERIFY(confirmed.first().at(2).toBool());
    QVERIFY(clientA.sendRemoteExecute(6001, true));
    QTRY_VERIFY(a->commandApplied());
    QCOMPARE(a->commandIoa(), 6001);
    QCOMPARE(b->commandIoa(), 9999);
    QTRY_VERIFY(valuesA.value(6001));
    QVERIFY(valuesB.contains(6001) && !valuesB.value(6001));
    QTRY_VERIFY(!a->commandVisible());
    QVERIFY(b->commandVisible() && b->commandRejected());
    auto options = a->simulationOptions();
    options["statusChangePercent"] = 100;
    valuesA.clear();
    valuesB.clear();
    QVERIFY(a->startSimulation(options));
    QVERIFY(a->simulationActive() && !b->simulationActive());
    QVERIFY(b->startSimulation(options));
    QTRY_VERIFY(valuesA.contains(1) && valuesB.contains(1));
    a->stop();
    QTRY_VERIFY(!a->busy() && !a->running() && !a->simulationActive());
    QTRY_VERIFY(!clientA.isConnected());
    QVERIFY(!model.removeInstance(0));
    a->logController()->stopRecording();
    QVERIFY(a->logController()->captureSnapshot());
    QVERIFY(!model.removeInstance(0));
    a->logController()->discardSnapshot();
    QVERIFY(model.removeInstance(0));
    QCOMPARE(model.activeController(), b);
    QCOMPARE(model.logControllers().size(), 1);
    QVERIFY(b->running() && b->simulationActive() && clientB.isConnected());
    QVERIFY(b->logController()->recording());
    valuesB.clear();
    QTRY_VERIFY(valuesB.contains(1));
    b->stopSimulation();
    QTRY_VERIFY(!b->simulationActive());
    valuesB.clear();
    QVERIFY(b->assignStatusValue(1, false, 0, true, false));
    QTRY_VERIFY(valuesB.contains(1) && !valuesB.value(1));
    b->stop();
    QTRY_VERIFY(!b->busy() && !b->running());
    b->logController()->stopRecording();
    const auto checkRecording = [](const QString &path, const QString &port) {
        const auto result = CommunicationLogReader::read(path);
        QVERIFY2(result.success, qPrintable(result.error));
        QVERIFY(!result.snapshot.frames.isEmpty());
        for (const auto &frame : result.snapshot.frames)
            QCOMPARE(frame.localEndpoint, "127.0.0.1:" + port);
    };
    checkRecording(recordingA, portA);
    checkRecording(recordingB, portB);
}

void Iec104ServerInstancesTest::switchesWithoutBroadeningSendTarget()
{
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(&engine, QUrl("qrc:/qt/qml/PowerComm/IEC104/Iec104ServerPage.qml"));
    QQuickWindow window;
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(page.data());
    auto *model = page->findChild<Iec104ServerInstanceModel *>();
    auto *target = page->findChild<QQuickItem *>("cmb_104srv_target");
    auto *send = page->findChild<QQuickItem *>("btn_104srv_send");
    QVERIFY(item && model && target && send);
    window.resize(1260, 780);
    item->setParentItem(window.contentItem());
    item->setSize(window.size());
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    QTemporaryDir dir;
    QTcpServer probe;
    QVERIFY(probe.listen(QHostAddress::LocalHost));
    const auto port = probe.serverPort();
    probe.close();
    auto *a = model->activeController();
    QVERIFY(a->applyAdvancedSettings("127.0.0.1", 1).isEmpty());
    QVERIFY(a->importPointTable(writeTable(dir, "ioa,name,type\n1,breaker,YX\n")));
    QTRY_VERIFY(!a->importing());
    QVERIFY(a->start(QString::number(port), "2"));
    QTRY_VERIFY(a->running());
    a->selectPoint(1, true);
    QVERIFY(model->addInstance("B", model->suggestedPort(), 2));
    auto *b = model->activeController();
    QVERIFY(model->selectInstance(0));
    Iec104Client client1, client2;
    client1.setAutoReconnect(false);
    client2.setAutoReconnect(false);
    QSignalSpy values1(&client1, &Iec104Client::yxDataReceived);
    QSignalSpy values2(&client2, &Iec104Client::yxDataReceived);
    client1.connectTo("127.0.0.1", port);
    QTRY_COMPARE(a->activeClientCount(), 1);
    client2.connectTo("127.0.0.1", port);
    QTRY_COMPARE(a->activeClientCount(), 2);
    QTRY_COMPARE(target->property("count").toInt(), 3);
    const auto key = a->sendTargets().at(1).toMap()["key"].toString();
    QCOMPARE(target->property("currentValue").toString(), "0");
    target->forceActiveFocus();
    QTest::keyClick(&window, Qt::Key_Down);
    QTRY_COMPARE(a->sendTargetKey(), key);
    QVERIFY(model->selectInstance(1));
    QCOMPARE(b->sendTargetKey(), "0");
    QCOMPARE(target->property("currentValue").toString(), "0");
    QVERIFY(model->selectInstance(0));
    QCOMPARE(target->property("currentValue").toString(), key);
    QVERIFY(send->isEnabled());
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
                      send->mapToScene(send->boundingRect().center()).toPoint());
    QTRY_VERIFY(!values1.isEmpty() && !a->sending());
    QVERIFY(model->selectInstance(1));
    client1.disconnect();
    QTRY_COMPARE(a->activeClientCount(), 1);
    QVERIFY(model->selectInstance(0));
    QVERIFY(a->sendTargetKey().isEmpty());
    QCOMPARE(target->property("currentIndex").toInt(), -1);
    QVERIFY(!send->isEnabled());
    QVERIFY(values2.isEmpty());
    target->forceActiveFocus();
    QTest::keyClick(&window, Qt::Key_Down);
    QTRY_COMPARE(a->sendTargetKey(), "0");
    QVERIFY(send->isEnabled());
    a->stop();
    QTRY_VERIFY(!a->running() && !a->busy());
    QCOMPARE(warnings.count(), 0);
}

void Iec104ServerInstancesTest::switchesServerCards()
{
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(&engine, QUrl("qrc:/qt/qml/PowerComm/IEC104/Iec104ServerPage.qml"));
    QQuickWindow window;
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(page.data());
    auto *model = page->findChild<Iec104ServerInstanceModel *>();
    QVERIFY(item && model);
    window.resize(1260, 780);
    item->setParentItem(window.contentItem());
    item->setSize(window.size());
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const auto control = [&](const char *name) {
        return page->findChild<QObject *>(QLatin1String(name));
    };
    const auto click = [&](const char *name) {
        auto *button = qobject_cast<QQuickItem *>(control(name));
        QVERIFY2(button && button->isVisible() && button->isEnabled(), name);
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
                          button->mapToScene(button->boundingRect().center()).toPoint());
    };
    auto *edit = control("dlg_104srv_instance");
    auto *port = control("le_104srv_instance_port");
    auto *name = control("le_104srv_instance_name");
    auto *maximum = control("le_104srv_instance_maximum");
    auto *import = control("dlg_104_point_import");
    auto *list = control("lsv_104srv_instances");
    auto *points = control("lsv_104srv_points");
    auto *logs = control("pnl_104srv_log");
    auto *tabs = control("tab_104srv_data_type");
    QVERIFY(edit && port && name && maximum && import && list && points && logs && tabs);
    auto *first = model->activeController();
    first->setPointColumnFilter(5, "A");
    click("btn_104srv_add_instance");
    QTRY_VERIFY(edit->property("opened").toBool());
    QCOMPARE(port->property("text").toString(), "2405");
    QVERIFY(port->setProperty("text", "2404"));
    click("btn_104srv_save_instance");
    QTRY_VERIFY(!edit->property("applyError").toString().isEmpty());
    QCOMPARE(model->count(), 1);
    QVERIFY(port->setProperty("text", "2405"));
    QVERIFY(name->setProperty("text", QStringLiteral("西城站")));
    QVERIFY(maximum->setProperty("text", "3"));
    click("btn_104srv_save_instance");
    QTRY_COMPARE(model->count(), 2);
    QTRY_VERIFY(!edit->property("visible").toBool());
    QVERIFY(!import->property("visible").toBool());
    auto *second = model->activeController();
    QVERIFY(first != second);
    QCOMPARE(import->property("targetController").value<QObject *>(), second);
    QCOMPARE(second->listenPort(), 2405);
    QCOMPARE(second->maximumClients(), 3);
    QCOMPARE(model->activeName(), QStringLiteral("西城站"));
    QTRY_COMPARE(second->pointCount(), 640);
    QVERIFY(second->examplePointTable());
    QVERIFY(!second->running() && !second->busy() && !second->simulationActive());
    QVERIFY(!import->property("visible").toBool());
    QCOMPARE(first->pointCount(), 0);
    QTemporaryDir dir;
    const auto file = writeTable(dir, "ioa,name,type\n1,A,YX\n16385,B,YC\n");
    QVERIFY(second->importPointTable(file));
    QTRY_COMPARE(second->pointCount(), 2);
    QTRY_VERIFY(!second->importing());
    second->filterPoints(2);
    second->setPointColumnFilter(5, "B");
    QTRY_COMPARE(tabs->property("currentIndex").toInt(), 1);
    QTRY_COMPARE(list->property("currentIndex").toInt(), 1);
    QCOMPARE(logs->property("logController").value<QObject *>(), second->logController());
    QCOMPARE(points->property("model").value<QObject *>(), second->pointModel());
    const auto selectCard = [&](int row, Qt::MouseButton button = Qt::LeftButton) {
        QQuickItem *card = nullptr;
        QVERIFY(QMetaObject::invokeMethod(list, "itemAtIndex", Q_RETURN_ARG(QQuickItem *, card),
                                          Q_ARG(int, row)));
        QVERIFY(card);
        QCOMPARE(card->objectName(), QStringLiteral("btn_104srv_instance_%1").arg(row));
        QTest::mouseClick(&window, button, Qt::NoModifier,
                          card->mapToScene(QPointF(28, 18)).toPoint());
    };
    const auto screenshot = qEnvironmentVariable("POWERCOMMTOOLS_TEST_SCREENSHOT");
    if (!screenshot.isEmpty()) {
        QTest::qWait(200);
        QVERIFY(window.grabWindow().save(screenshot));
    }
    QVERIFY(import->setProperty("startAfterImport", true));
    auto *search = logs->findChild<QQuickItem *>("le_communicationlog_search");
    QVERIFY(search);
    first->logController()->setEventSearchText("event-only");
    second->logController()->setPaused(true);
    QVERIFY(!logs->property("operationFeedback").toString().isEmpty());
    QVERIFY(logs->setProperty("eventFollowSuspended", true));
    QVERIFY(logs->setProperty("searchExpanded", true));
    search->forceActiveFocus();
    QTest::keyClick(&window, Qt::Key_X);
    QCOMPARE(search->property("text").toString(), "x");
    selectCard(0);
    QTRY_COMPARE(model->activeController(), first);
    QVERIFY(logs->property("operationFeedback").toString().isEmpty());
    QVERIFY(!logs->property("eventFollowSuspended").toBool());
    QTest::qWait(300); // 跨过搜索防抖窗口，旧站未提交的输入不能覆盖新站的单侧筛选。
    QCOMPARE(search->property("text").toString(), QString());
    QCOMPARE(first->logController()->eventSearchText(), "event-only");
    QVERIFY(first->logController()->frameSearchText().isEmpty());
    QVERIFY(!first->logController()->paused() && second->logController()->paused());
    QVERIFY(!import->property("startAfterImport").toBool());
    QCOMPARE(first->pointColumnFilter(5), "A");
    QCOMPARE(tabs->property("currentIndex").toInt(), 0);
    QCOMPARE(logs->property("logController").value<QObject *>(), first->logController());
    QCOMPARE(points->property("model").value<QObject *>(), first->pointModel());
    QQuickItem *secondCard = nullptr;
    QVERIFY(QMetaObject::invokeMethod(list, "itemAtIndex", Q_RETURN_ARG(QQuickItem *, secondCard),
                                      Q_ARG(int, 1)));
    QVERIFY(secondCard);
    auto *replace = secondCard->findChild<QQuickItem *>("btn_104srv_instance_import_1");
    QVERIFY(replace && replace->isEnabled());
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
                      replace->mapToScene(replace->boundingRect().center()).toPoint());
    QTRY_VERIFY(import->property("opened").toBool());
    QCOMPARE(import->property("targetController").value<QObject *>(), second);
    QVERIFY(QMetaObject::invokeMethod(import, "close"));
    QTRY_VERIFY(!import->property("visible").toBool());
    QTRY_COMPARE(model->activeController(), second);
    QCOMPARE(second->pointColumnFilter(5), "B");
    QCOMPARE(tabs->property("currentIndex").toInt(), 1);
    click("btn_104srv_edit_instance");
    QTRY_VERIFY(edit->property("opened").toBool());
    QVERIFY(port->setProperty("text", "2406"));
    click("btn_104srv_save_instance");
    QTRY_COMPARE(second->listenPort(), 2406);
    QTRY_VERIFY(!edit->property("visible").toBool());
    // 右键非当前站时，要先切换目标，再复制该站的配置。
    selectCard(0);
    QTRY_COMPARE(model->activeController(), first);
    selectCard(1, Qt::RightButton);
    QTRY_COMPARE(model->activeController(), second);
    auto *copyAction = control("btn_104srv_copy_instance");
    QVERIFY(copyAction);
    QTRY_VERIFY(copyAction->property("visible").toBool());
    click("btn_104srv_copy_instance");
    QTRY_VERIFY(edit->property("opened").toBool());
    QCOMPARE(port->property("text").toString(), "2405");
    click("btn_104srv_save_instance");
    QTRY_COMPARE(model->count(), 3);
    QTRY_COMPARE(model->activeController()->pointCount(), 2);
    QVERIFY(!import->property("visible").toBool());
    QTRY_VERIFY(!model->activeController()->importing());
    QVERIFY(model->removeInstance(2));
    QCOMPARE(model->activeController(), second);
    QTRY_VERIFY(!edit->property("visible").toBool());
    click("btn_104srv_edit_instance");
    QTRY_VERIFY(edit->property("opened").toBool());
    click("btn_104srv_remove_instance");
    auto *confirm = control("dlg_104srv_remove_instance");
    QVERIFY(confirm);
    QTRY_VERIFY(confirm->property("opened").toBool());
    QCOMPARE(model->count(), 2);
    QVERIFY(QMetaObject::invokeMethod(confirm, "accept"));
    QTRY_COMPARE(model->count(), 1);
    QCOMPARE(model->activeController(), first);
    QCOMPARE(logs->property("logController").value<QObject *>(), first->logController());
    window.resize(1120, 640);
    item->setSize(window.size());
    for (int i = 1; i < model->maximumCount(); ++i)
        QVERIFY(model->addInstance(model->suggestedName(), model->suggestedPort()));
    QTRY_COMPARE(list->property("currentIndex").toInt(), model->maximumCount() - 1);
    QVERIFY(!control("btn_104srv_add_instance")->property("enabled").toBool());
    QTRY_COMPARE(model->activeController()->pointCount(), 640);
    QVERIFY(model->activeController()->clearPointTable());
    click("btn_104srv_listen");
    auto *quick = control("dlg_104_quick_point_table");
    QVERIFY(quick);
    QTRY_VERIFY(quick->property("opened").toBool());
    QVERIFY(model->selectInstance(0));
    QTRY_VERIFY(!quick->property("visible").toBool());
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCOMPARE(warnings.count(), 0);
}

QTEST_MAIN(Iec104ServerInstancesTest)
#include "tstiec104serverinstances.moc"
