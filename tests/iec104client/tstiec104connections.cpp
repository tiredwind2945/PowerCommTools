#include "iec104connectionmodel.h"
#include "iec104corecontract.h"
#include "iec104datamodel.h"
#include "iec104languagenotifier.h"
#include "iec104servercontroller.h"
#include <powercomm/iec104/iec104server.h>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlListReference>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QSignalSpy>
#include <QScopeGuard>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QtTest>

class Iec104ConnectionsTest : public QObject
{
    Q_OBJECT
private slots:
    void init() { QSettings().clear(); }
    void settingsAndValidation();
    void duplicateEndpointAcrossSavePaths();
    void persistenceFailureKeepsList();
    void simultaneousConnectionsAndCommandTarget();
    void exportBlocksRemoval();
    void restoreFailureIsVisiblePerConnection();
    void sidebarShowsBothErrorSources();
    void languageChangeUsesSharedNotifier();
    void pageSwitchesModelsAndKeepsFilters();
    void compactWorkspaceAndAdvancedDialog();
    void workspaceDiagnosticsIncludesEveryConnection();
    void exampleWorkspaceLifecycle();
    void exampleRespectsExistingSettings_data();
    void exampleRespectsExistingSettings();
    void exampleLoopback();
    void exampleMenu();
    void generatesTablesAndStartsBothPages();
    void importEncodingWarningDialog_data();
    void importEncodingWarningDialog();
};

namespace {
QQuickItem *findVisualItem(QQuickItem *item, const QString &name)
{
    QList<QQuickItem *> pending = item->childItems();
    while (!pending.isEmpty()) {
        auto *candidate = pending.takeFirst();
        if (candidate->objectName() == name) return candidate;
        pending.append(candidate->childItems());
    }
    return nullptr;
}

QUrl pointFile(const QString &directory, const QString &name, const QByteArray &contents)
{
    QFile file(directory + QLatin1Char('/') + name);
    if (!file.open(QIODevice::WriteOnly) || file.write(contents) != contents.size()) return {};
    return QUrl::fromLocalFile(file.fileName());
}
void prime(Iec104ClientController *controller, const QUrl &file)
{
    QVERIFY(controller->importPointTable(file));
    QTRY_VERIFY_WITH_TIMEOUT(!controller->importing(), 5000);
    QVERIFY(controller->pointDefinitionCount() > 0);
}
}

void Iec104ConnectionsTest::settingsAndValidation()
{
    Iec104Shared::ClientConnectionSettings legacy;
    legacy.serverAddress = QStringLiteral("10.0.0.8");
    legacy.commonAddress = 17;
    QVERIFY(Iec104Shared::saveClientConnectionSettings(legacy));
    {
        Iec104ConnectionModel model;
        QCOMPARE(model.count(), 1);
        QCOMPARE(model.activeController()->serverAddress(), legacy.serverAddress);
        QCOMPARE(model.activeController()->commonAddress(), 17);
        QVERIFY(!model.removeConnection(0));
        QVERIFY(!model.selectConnection(-1));
        QVERIFY(!model.addConnection({}, "127.0.0.1", 2404, 1));
        QVERIFY(!model.addConnection("bad", "not-an-ip", 2404, 1));
        QVERIFY(!model.addConnection("bad", "127.0.0.1", 0, 1));
        QVERIFY(!model.addConnection("bad", "127.0.0.1", 2404, 65536));
        QCOMPARE(model.count(), 1);
        QCOMPARE(model.maximumCount(), 64);
        QCOMPARE(model.suggestedName(), QStringLiteral("连接 2"));
        QVERIFY(model.addConnection("second", "::1", 65535, 65535));
        // 名称是连接卡片与日志来源的唯一标识，必须拒绝重名。
        QVERIFY(!model.addConnection(QStringLiteral("second"), QStringLiteral("127.0.0.3"), 2406, 3));
        QVERIFY(model.errorText().contains(QStringLiteral("同名")));
        QVERIFY(!model.renameConnection(0, QStringLiteral("second")));
        QVERIFY(model.errorText().contains(QStringLiteral("同名")));
        QVERIFY(model.selectConnection(1));
        QVERIFY(model.activeController()->applyConnectionOptions(65535, {}, false, 1000).isEmpty());
        QVERIFY(model.renameConnection(1, "renamed"));
        // 改名后日志来源名跟随，诊断包清单才能区分不同连接。
        QVERIFY(model.activeController()->logController()->protocolDisplayName()
                    .contains(QStringLiteral("renamed")));
        QCOMPARE(model.logControllers().size(), 2);
        QCOMPARE(Iec104Shared::loadClientConnectionSettings().serverAddress, legacy.serverAddress);
    }
    Iec104ConnectionModel restored;
    QCOMPARE(restored.count(), 2);
    QCOMPARE(restored.activeIndex(), 1);
    QCOMPARE(restored.activeName(), QStringLiteral("renamed"));
    QCOMPARE(restored.activeController()->commonAddress(), 65535);
    QVERIFY(!restored.activeController()->autoReconnect());
    QTRY_COMPARE(restored.activeController()->pointDefinitionCount(), 640);
    QVERIFY(restored.activeController()->examplePointTable());
    QVERIFY(!restored.activeController()->connected());
    QVERIFY(restored.selectConnection(0));
    QCOMPARE(restored.activeController()->commonAddress(), 17);
    QVERIFY(restored.removeConnection(1));
    QCOMPARE(restored.count(), 1);
}

void Iec104ConnectionsTest::duplicateEndpointAcrossSavePaths()
{
    {
        Iec104ConnectionModel model;
        QVERIFY(model.configureConnection(0, "first", "2001:db8::17", 24304));
        // Numeric comparison must also detect an equivalent spelling of the same IPv6 address.
        QVERIFY(!model.addConnection("duplicate", "2001:0db8:0:0:0:0:0:17", 24304, 1));
        QVERIFY(model.addConnection("other-ca", "2001:db8::17", 24304, 2));
        QVERIFY(model.addConnection("other-port", "2001:db8::17", 24305, 1));
        QVERIFY(!model.configureConnection(2, "other-port", "2001:db8::17", 24304));
        QVERIFY(model.selectConnection(2));
        auto *differentPort = model.activeController();
        QVERIFY(!differentPort->saveConfiguration("2001:db8::17", 24304));
        QCOMPARE(differentPort->serverPort(), 24305);
        // Rejected before the missing point table check or any network operation.
        QVERIFY(!differentPort->connectToServer("2001:db8::17", 24304));
        QVERIFY(differentPort->errorText().contains(QStringLiteral("相同")));
        QCOMPARE(differentPort->serverPort(), 24305);
        QVERIFY(!differentPort->connected() && !differentPort->connecting());

        QVERIFY(model.selectConnection(1));
        auto *differentCa = model.activeController();
        QSignalSpy changed(differentCa, &Iec104ClientController::configurationChanged);
        const auto before = differentCa->connectionSettings();
        const auto message = differentCa->applyConnectionOptions(1, "2001:db8::1", false, 17000, 1);
        QVERIFY(message.contains(QStringLiteral("相同")));
        QCOMPARE(changed.size(), 0);
        QCOMPARE(differentCa->commonAddress(), before.commonAddress);
        QCOMPARE(differentCa->commonAddressSize(), before.commonAddressSize);
        QCOMPARE(differentCa->localAddress(), before.localAddress);
        QCOMPARE(differentCa->autoReconnect(), before.autoReconnect);
        QCOMPARE(differentCa->reconnectIntervalMs(), before.reconnectIntervalMs);
        QVERIFY(differentCa->applyConnectionOptions(3, {}, false, 17000, 1).isEmpty());
    }
    Iec104ConnectionModel restored;
    QCOMPARE(restored.count(), 3);
    QCOMPARE(restored.activeIndex(), 1);
    QCOMPARE(restored.activeController()->commonAddress(), 3);
    QCOMPARE(restored.activeController()->commonAddressSize(), 1);
    QCOMPARE(restored.activeController()->reconnectIntervalMs(), 17000);
    QVERIFY(!restored.activeController()->autoReconnect());
    QVERIFY(!restored.activeController()->connected());

    // A previously saved duplicate remains visible and independently repairable after reopening.
    QSettings settings;
    const auto key = QStringLiteral("protocols/iec104/clientConnections/connections");
    auto saved = settings.value(key).toList();
    auto legacy = saved.at(1).toMap();
    legacy["commonAddress"] = 1;
    saved[1] = legacy;
    settings.setValue(key, saved);
    settings.sync();
    {
        Iec104ConnectionModel legacyModel;
        QCOMPARE(legacyModel.count(), 3);
        QCOMPARE(legacyModel.activeController()->commonAddress(), 1);
        QVERIFY(legacyModel.activeController()->applyConnectionOptions(2, {}, false, 17000, 1).isEmpty());
    }
    Iec104ConnectionModel repaired;
    QCOMPARE(repaired.count(), 3);
    QCOMPARE(repaired.activeController()->commonAddress(), 2);
}

void Iec104ConnectionsTest::persistenceFailureKeepsList()
{
    Iec104ConnectionModel model;
    QVERIFY(model.addConnection("second", "127.0.0.1", 2404, 1));
    QVERIFY(model.selectConnection(1));
    auto *selected = model.activeController();
    QDir previous = QFileInfo(QSettings().fileName()).absoluteDir();
    QVERIFY(previous.cdUp());
    QTemporaryDir dir;
    const auto blocker = pointFile(dir.path(), "not-a-directory", "blocked");
    QVERIFY(!blocker.isEmpty());
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, blocker.toLocalFile());
    const auto restore = qScopeGuard([&] {
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, previous.absolutePath());
    });
    const auto oldOptions = selected->connectionSettings();
    QVERIFY(!selected->applyConnectionOptions(8, "127.0.0.3", false, 12000, 1).isEmpty());
    QCOMPARE(selected->commonAddress(), oldOptions.commonAddress);
    QCOMPARE(selected->commonAddressSize(), oldOptions.commonAddressSize);
    QCOMPARE(selected->localAddress(), oldOptions.localAddress);
    QCOMPARE(selected->autoReconnect(), oldOptions.autoReconnect);
    QCOMPARE(selected->reconnectIntervalMs(), oldOptions.reconnectIntervalMs);
    QVERIFY(!model.addConnection("third", "127.0.0.2", 2404, 1));
    QCOMPARE(model.count(), 2);
    QCOMPARE(model.activeController(), selected);
    QVERIFY(!model.renameConnection(1, "unsaved"));
    QCOMPARE(model.activeName(), QStringLiteral("second"));
    QVERIFY(!model.removeConnection(1));
    QCOMPARE(model.count(), 2);
    QCOMPARE(model.activeController(), selected);
    // 切换连接写配置失败：切换本身生效，但必须明确返回失败并保留错误提示。
    QVERIFY(!model.selectConnection(0));
    QCOMPARE(model.activeIndex(), 0);
    QVERIFY(!model.errorText().isEmpty());
    // 编辑连接把名称与端点作为一次整组保存：失败时两者都不能半更新。
    const QString secondAddress = model.data(model.index(1), Iec104ConnectionModel::AddressRole).toString();
    QCOMPARE(secondAddress, QStringLiteral("127.0.0.1"));
    QVERIFY(!model.configureConnection(1, QStringLiteral("renamed"),
                                       QStringLiteral("127.0.0.9"), 2405));
    QCOMPARE(model.data(model.index(1), Iec104ConnectionModel::NameRole).toString(),
             QStringLiteral("second"));
    QCOMPARE(model.data(model.index(1), Iec104ConnectionModel::AddressRole).toString(), secondAddress);
    QCOMPARE(model.data(model.index(1), Iec104ConnectionModel::PortRole).toInt(), 2404);
}

void Iec104ConnectionsTest::simultaneousConnectionsAndCommandTarget()
{
    QTemporaryDir dir;
    const auto file = pointFile(dir.path(), "points.csv", "ioa,name,type\n1,status,YX\n1,control,YK\n");
    QTcpServer probeA, probeB;
    QVERIFY(probeA.listen(QHostAddress::LocalHost)); QVERIFY(probeB.listen(QHostAddress::LocalHost));
    const int portA = probeA.serverPort(), portB = probeB.serverPort();
    probeA.close(); probeB.close();
    PowerComm::Iec104::Iec104Server a, b;
    a.setPointValue(1, 1, false, 0); b.setPointValue(1, 1, true, 0);
    a.setCommandMapping(1, 3, 1); b.setCommandMapping(1, 3, 1);
    a.start("127.0.0.1", portA, 1); b.start("127.0.0.1", portB, 1);
    QTRY_VERIFY(a.isRunning() && b.isRunning());
    {
        Iec104ConnectionModel model;
        auto *first = model.activeController();
        prime(first, file);
        QVERIFY(first->connectToServer("127.0.0.1", portA));
        QVERIFY(model.addConnection("second", "127.0.0.1", portB, 1));
        QVERIFY(model.selectConnection(1));
        auto *second = model.activeController();
        QTRY_VERIFY(second->examplePointTable());
        prime(second, file);
        QVERIFY(!second->examplePointTable());
        QVERIFY(second->connectToServer("127.0.0.1", portB));
        QTRY_VERIFY(first->connected() && second->connected());
        // The same feedback updates both the status and the imported control definition.
        QTRY_COMPARE(first->receivedDataCount(), 2); QTRY_COMPARE(second->receivedDataCount(), 2);
        QTRY_VERIFY(first->eventHistoryCount() > 0 && second->eventHistoryCount() > 0);
        const int secondHistory = second->eventHistoryCount();
        first->clearEventHistory();
        QCOMPARE(first->eventHistoryCount(), 0);
        QCOMPARE(second->eventHistoryCount(), secondHistory);
        const auto value = [](Iec104ClientController *c) {
            return c->realTimeDataModel()->data(c->realTimeDataModel()->index(0, 0), Iec104DataModel::ValueOnRole).toBool();
        };
        QVERIFY(!value(first)); QVERIFY(value(second));
        QVERIFY(!model.removeConnection(0));
        QVERIFY(model.selectConnection(0));
        QVERIFY(first->prepareCommand(1, 3));
        QVERIFY(first->sendRemoteSelect(true));
        QVERIFY(!model.selectConnection(1));
        QCOMPARE(model.activeController(), first);
        QTRY_VERIFY(first->commandSelected());
        QVERIFY(!model.selectConnection(1));
        QVERIFY(first->sendRemoteExecute(true));
        QTRY_VERIFY(first->commandSucceeded());
        QVERIFY(model.selectConnection(1));
        QTRY_VERIFY(value(first));
        first->disconnectFromServer();
        QTRY_VERIFY(!first->connected());
        QVERIFY(second->connected());
        QVERIFY(second->requestGeneralInterrogation());
        QVERIFY(second->logController() != first->logController());
        QTRY_VERIFY(second->logController()->frameCount() > 0);
        for (const auto &frame : second->logController()->frameModelObject()->visibleRecords())
            QCOMPARE(frame.remoteEndpoint, QStringLiteral("127.0.0.1:%1").arg(portB));
        for (const auto &frame : first->logController()->frameModelObject()->visibleRecords())
            QCOMPARE(frame.remoteEndpoint, QStringLiteral("127.0.0.1:%1").arg(portA));
        // 两条连接的日志分组必须可区分：组编号都从 1 开始，只靠编号会撞车。
        const auto secondFrames = second->logController()->frameModelObject()->visibleRecords();
        const auto firstFrames = first->logController()->frameModelObject()->visibleRecords();
        QVERIFY(!secondFrames.isEmpty() && !firstFrames.isEmpty());
        const QString secondGroup = secondFrames.first().metadata.value(QStringLiteral("sessionGroupId")).toString();
        const QString firstGroup = firstFrames.first().metadata.value(QStringLiteral("sessionGroupId")).toString();
        QVERIFY(!secondGroup.isEmpty() && !firstGroup.isEmpty());
        QVERIFY(secondGroup != firstGroup);
        // 来源名带连接名，诊断包清单据此区分快照归属。
        QVERIFY(second->logController()->protocolDisplayName().contains(QStringLiteral("second")));
        QVERIFY(first->logController()->protocolDisplayName().contains(QStringLiteral("连接 1")));
        // 数据区标题按当前页签显示已接收点数。
        first->setTypeFilter(QStringLiteral("yx"));
        QCOMPARE(first->activeTabReceivedCount(), 1);
        first->setTypeFilter(QStringLiteral("yk"));
        QCOMPARE(first->activeTabReceivedCount(), 1);
        first->setTypeFilter(QStringLiteral("yc"));
        QCOMPARE(first->activeTabReceivedCount(), 0);
        // 页签可用状态：点表只有遥信/遥控时，其余类别置灰；变位/SOE 因有遥信可用。
        const QVariantList availability{true, false, true, false, false, true};
        QCOMPARE(first->tabAvailability(), availability);
    }
    a.stop(); b.stop();
    QTRY_VERIFY(!a.isRunning() && !b.isRunning());
}

void Iec104ConnectionsTest::restoreFailureIsVisiblePerConnection()
{
    // 非激活连接的点表自动恢复失败必须就地可见：旧界面只在点表字段的
    // 悬浮说明里给出原因，多连接后该字段由连接卡片承担。
    QTemporaryDir dir;
    const auto broken = pointFile(dir.path(), QStringLiteral("broken.csv"),
                                  "name,type\nbad,YX\n");
    QVERIFY(!broken.isEmpty());
    Iec104Shared::ClientConnectionSettings settings;
    QVariantMap first = Iec104Shared::clientConnectionSettingsToMap(settings);
    first.insert(QStringLiteral("id"), QStringLiteral("conn-a"));
    first.insert(QStringLiteral("name"), QStringLiteral("alpha"));
    QVariantMap second = first;
    second.insert(QStringLiteral("id"), QStringLiteral("conn-b"));
    second.insert(QStringLiteral("name"), QStringLiteral("beta"));
    second.insert(QStringLiteral("pointTablePath"), broken.toLocalFile());
    QVariantMap third = first;
    third.insert(QStringLiteral("id"), QStringLiteral("conn-c"));
    third.insert(QStringLiteral("name"), QStringLiteral("gamma"));
    third.insert(QStringLiteral("pointTablePath"),
                 dir.filePath(QStringLiteral("missing.csv")));
    QSettings stored;
    stored.beginGroup(QStringLiteral("protocols/iec104/clientConnections"));
    stored.setValue(QStringLiteral("schemaVersion"), 1);
    stored.setValue(QStringLiteral("connections"), QVariantList{first, second, third});
    stored.setValue(QStringLiteral("activeId"), QStringLiteral("conn-a"));
    stored.endGroup();
    stored.sync();

    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl("qrc:/qt/qml/PowerComm/IEC104/Iec104Page.qml"));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    QQuickWindow window;
    auto *item = qobject_cast<QQuickItem *>(page.data());
    QVERIFY(item);
    item->setParentItem(window.contentItem());
    item->setSize(QSizeF(1280, 800)); window.resize(1280, 800); window.show();

    auto *manager = page->findChild<Iec104ConnectionModel *>();
    QVERIFY(manager);
    QCOMPARE(manager->count(), 3);
    const auto message = [manager](int row) {
        return manager->data(manager->index(row),
                             Iec104ConnectionModel::ImportMessageRole).toString();
    };
    QTRY_VERIFY(!message(1).isEmpty());
    // 文件被移动/删除也要给出原因，而不是只剩“未导入点表”。
    QTRY_VERIFY(message(2).contains(QStringLiteral("不存在")));
    QVERIFY(message(0).isEmpty());
    const auto findItem = [item](const QString &name) { return findVisualItem(item, name); };
    auto *failed = findItem(QStringLiteral("lbl_104_point_table_state_1"));
    QVERIFY(failed);
    QTRY_VERIFY(failed->property("visible").toBool());
    QCOMPARE(failed->property("text").toString(), message(1));
    auto *missing = findItem(QStringLiteral("lbl_104_point_table_state_2"));
    QVERIFY(missing);
    QTRY_VERIFY(missing->property("visible").toBool());
    QCOMPARE(missing->property("text").toString(), message(2));
    auto *healthy = findItem(QStringLiteral("lbl_104_point_table_state_0"));
    QVERIFY(healthy);
    QVERIFY(!healthy->property("visible").toBool());
    item->setParentItem(nullptr);
}

void Iec104ConnectionsTest::exportBlocksRemoval()
{
    Iec104ConnectionModel model;
    QVERIFY(model.addConnection(QStringLiteral("second"), QStringLiteral("127.0.0.2"), 2404, 1));
    auto *first = model.activeController();
    auto *client = first->findChild<PowerComm::Iec104::Iec104Client *>();
    QVERIFY(client);
    PowerComm::Iec104::PointSample sample;
    sample.typeId = 1;
    sample.ioa = 1;
    client->pointSampleReceived(sample);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QVERIFY(first->exportEventHistory(QUrl::fromLocalFile(directory.filePath(QStringLiteral("events.csv")))));
    QVERIFY(first->eventExporting());
    QVERIFY(!model.removeConnection(0));
    QCOMPARE(model.count(), 2);
    QTRY_VERIFY_WITH_TIMEOUT(!first->eventExporting(), 5000);
    QVERIFY(model.removeConnection(0));
}

void Iec104ConnectionsTest::sidebarShowsBothErrorSources()
{
    // 列表操作错误与当前连接错误来源不同：同时存在时必须都显示，
    // 不能用一个遮住另一个。
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl("qrc:/qt/qml/PowerComm/IEC104/Iec104Page.qml"));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *manager = page->findChild<Iec104ConnectionModel *>();
    auto *label = page->findChild<QObject *>(QStringLiteral("lbl_104_connection_error"));
    QVERIFY(manager);
    QVERIFY(label);
    QVERIFY(!label->property("visible").toBool());

    QVERIFY(manager->addConnection(QStringLiteral("second"), QStringLiteral("127.0.0.1"), 2404, 1));
    QVERIFY(manager->selectConnection(1));
    QTRY_VERIFY(manager->activeController()->examplePointTable());
    QVERIFY(manager->activeController()->clearPointTable());
    QVERIFY(!manager->addConnection(QStringLiteral("second"), QStringLiteral("127.0.0.9"), 2405, 2));
    QVERIFY(!manager->errorText().isEmpty());
    // 未导入点表时连接：控制器级错误与列表级错误必须同时可见。
    QVERIFY(!manager->activeController()->connectToServer(QStringLiteral("127.0.0.1"), 2404));
    const QString text = label->property("text").toString();
    QVERIFY2(text.contains(QStringLiteral("请先选择点表")), qPrintable(text));
    QVERIFY2(text.contains(QStringLiteral("同名")), qPrintable(text));
    QVERIFY(label->property("visible").toBool());
    // 未导入点表：除遥信锚点外其余页签置灰；手动选择的页签不被强制回退。
    auto *tabs = page->findChild<QObject *>(QStringLiteral("tab_104_data_type"));
    QVERIFY(tabs);
    const QVariantList noTableFlags{true, false, false, false, false, false};
    QCOMPARE(tabs->property("enabledFlags").toList(), noTableFlags);
    manager->activeController()->setTypeFilter(QStringLiteral("counter"));
    QCOMPARE(manager->activeController()->typeFilter(), QStringLiteral("counter"));
}

void Iec104ConnectionsTest::languageChangeUsesSharedNotifier()
{
    // 语言切换由共享通知源广播：连接数量再多也只保留一次全局事件过滤。
    auto *notifier = Iec104Shared::LanguageNotifier::instance();
    QVERIFY(notifier);
    QCOMPARE(notifier->parent(), QCoreApplication::instance());
    QSignalSpy spy(notifier, &Iec104Shared::LanguageNotifier::languageChanged);
    QEvent event(QEvent::LanguageChange);
    QCoreApplication::sendEvent(QCoreApplication::instance(), &event);
    QCOMPARE(spy.count(), 1);
}

void Iec104ConnectionsTest::compactWorkspaceAndAdvancedDialog()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl("qrc:/qt/qml/PowerComm/IEC104/Iec104Page.qml"));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(page.get());
    QVERIFY(item);
    auto *manager = page->findChild<Iec104ConnectionModel *>();
    QVERIFY(manager);
    auto *controller = manager->activeController();

    QQuickWindow window;
    window.resize(640, 355);
    item->setParentItem(window.contentItem());
    item->setSize(window.size());
    window.show();

    auto *viewport = page->findChild<QQuickItem *>("scv_104_client_workspace");
    auto *tabs = page->findChild<QQuickItem *>("tab_104_data_type");
    auto *log = page->findChild<QQuickItem *>("btn_communicationlog_maximize");
    QVERIFY(viewport && tabs && log);
    const auto bounds = [](QQuickItem *control) {
        return control->mapRectToScene(QRectF(QPointF(), control->size()));
    };
    const QRectF screen(QPointF(), window.size());
    QTRY_VERIFY(viewport->property("contentWidth").toReal() > viewport->width());
    QVERIFY(viewport->setProperty("contentX", viewport->property("contentWidth").toReal() - viewport->width()));
    QTRY_VERIFY(screen.contains(bounds(tabs)));
    QVERIFY(tabs->setProperty("currentIndex", 5));
    QTRY_COMPARE(controller->typeFilter(), QStringLiteral("events"));
    QVERIFY(viewport->setProperty("contentX", 0));
    QVERIFY(viewport->setProperty("contentY", viewport->property("contentHeight").toReal() - viewport->height()));
    QTRY_VERIFY(screen.contains(bounds(log)));
    QVERIFY(viewport->setProperty("contentY", 0));

    auto *open = page->findChild<QQuickItem *>("btn_104_advanced");
    auto *dialog = page->findChild<QObject *>("dlg_104_advanced");
    auto *confirm = page->findChild<QQuickItem *>("btn_104_advanced_apply");
    auto *cancel = page->findChild<QQuickItem *>("btn_104_advanced_cancel");
    auto *interval = page->findChild<QObject *>("le_104_reconnect_interval");
    QVERIFY(open && dialog && confirm && cancel && interval);
    QVERIFY(QMetaObject::invokeMethod(open, "clicked"));
    QTRY_VERIFY(dialog->property("visible").toBool());
    QTRY_VERIFY(screen.contains(bounds(confirm)) && screen.contains(bounds(cancel)));
    QVERIFY(interval->setProperty("text", QStringLiteral("0")));
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, bounds(confirm).center().toPoint());
    QTRY_VERIFY(!dialog->property("applyError").toString().isEmpty());
    QTRY_VERIFY(screen.contains(bounds(confirm)) && screen.contains(bounds(cancel)));
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, bounds(cancel).center().toPoint());
    QTRY_VERIFY(!dialog->property("visible").toBool());

    QVERIFY(QMetaObject::invokeMethod(open, "clicked"));
    QTRY_VERIFY(dialog->property("visible").toBool());
    QVERIFY(interval->setProperty("text", QStringLiteral("11")));
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, bounds(confirm).center().toPoint());
    QTRY_VERIFY(!dialog->property("visible").toBool());
    QCOMPARE(controller->reconnectIntervalMs(), 11000);
    QVERIFY(!controller->connected() && !controller->connecting());
    item->setParentItem(nullptr);
}

void Iec104ConnectionsTest::pageSwitchesModelsAndKeepsFilters()
{
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(&engine, QUrl("qrc:/qt/qml/PowerComm/IEC104/Iec104Page.qml"));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    QQuickWindow window;
    auto *item = qobject_cast<QQuickItem *>(page.data());
    QVERIFY(item);
    window.resize(1280, 800); item->setParentItem(window.contentItem());
    item->setSize(QSizeF(1280, 800)); window.show();
    const auto findItem = [item](const QString &name) { return findVisualItem(item, name); };
    QTRY_VERIFY(findItem("le_104_data_column_filter_4"));
    auto *manager = page->findChild<Iec104ConnectionModel *>();
    QVERIFY(manager);
    auto *first = manager->activeController();
    first->setDataColumnFilter(4, "north"); first->setTypeFilter("yc");
    auto *importDialog = page->findChild<QObject *>("dlg_104_point_import");
    QVERIFY(importDialog);
    importDialog->setProperty("startAfterImport", true);
    importDialog->setProperty("importInitiated", true);
    importDialog->setProperty("sourceFile", QUrl::fromLocalFile("previous.csv"));
    QVERIFY(manager->addConnection("second", "127.0.0.2", 2404, 2));
    QVERIFY(manager->selectConnection(1));
    QVERIFY(!importDialog->property("startAfterImport").toBool());
    QVERIFY(!importDialog->property("importInitiated").toBool());
    QVERIFY(importDialog->property("sourceFile").toUrl().isEmpty());
    auto *second = manager->activeController();
    auto *log = page->findChild<QObject *>("pnl_104_client_log");
    auto *table = page->findChild<QObject *>("lsv_104_realtime_data");
    QVERIFY(log); QVERIFY(table);
    QTRY_COMPARE(log->property("logController").value<QObject *>(), second->logController());
    QCOMPARE(table->property("model").value<QObject *>(), second->realTimeDataModel());
    second->setDataColumnFilter(4, "south");
    QVERIFY(manager->selectConnection(0));
    QCOMPARE(first->typeFilter(), QStringLiteral("yc"));
    QTRY_VERIFY(findItem("le_104_data_column_filter_4"));
    auto *field = findItem("le_104_data_column_filter_4");
    QCOMPARE(field->property("text").toString(), QStringLiteral("north"));
    QCOMPARE(second->dataColumnFilter(4), QStringLiteral("south"));
    QVERIFY(manager->selectConnection(1));
    QCOMPARE(field->property("text").toString(), QStringLiteral("south"));
    auto *tabs = page->findChild<QObject *>("tab_104_data_type");
    auto *historySearch = page->findChild<QObject *>("le_104_event_search");
    QVERIFY(tabs && historySearch);
    QVERIFY(tabs->setProperty("currentIndex", 5));
    QTRY_COMPARE(second->typeFilter(), QStringLiteral("events"));
    QVERIFY(historySearch->setProperty("text", QStringLiteral("south-events")));
    QVERIFY(QMetaObject::invokeMethod(historySearch, "textEdited"));
    QCOMPARE(second->eventSearchText(), QStringLiteral("south-events"));
    auto *clearEvents = page->findChild<QObject *>("dlg_104_clear_event_history");
    QVERIFY(clearEvents);
    QVERIFY(QMetaObject::invokeMethod(clearEvents, "open"));
    QTRY_VERIFY(clearEvents->property("visible").toBool());
    QVERIFY(manager->selectConnection(0));
    QTRY_VERIFY(!clearEvents->property("visible").toBool());
    QCOMPARE(first->typeFilter(), QStringLiteral("yc"));
    QVERIFY(manager->selectConnection(1));
    QTRY_COMPARE(tabs->property("currentIndex").toInt(), 5);
    QTRY_COMPARE(historySearch->property("text").toString(), QStringLiteral("south-events"));
    auto *settingsButton = page->findChild<QObject *>("btn_104_connection_settings");
    QVERIFY(settingsButton);
    QVERIFY(QMetaObject::invokeMethod(settingsButton, "clicked"));
    auto *dialog = page->findChild<QObject *>("dlg_104_connection_settings");
    QVERIFY(dialog); QTRY_VERIFY(dialog->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
    auto *addButton = page->findChild<QObject *>("btn_104_add_connection");
    QVERIFY(addButton); QVERIFY(QMetaObject::invokeMethod(addButton, "clicked"));
    QTRY_VERIFY(dialog->property("visible").toBool());
    auto *address = dialog->findChild<QObject *>("le_104_server_address");
    auto *saveButton = dialog->findChild<QObject *>("btn_104_save_connection");
    QVERIFY(address); QVERIFY(saveButton);
    address->setProperty("text", "192.0.2.3");
    QVERIFY(QMetaObject::invokeMethod(saveButton, "clicked"));
    QCOMPARE(manager->count(), 3);
    QCOMPARE(manager->activeIndex(), 2);
    auto *created = manager->activeController();
    QTRY_COMPARE(created->pointDefinitionCount(), 640);
    QCOMPARE(created->serverAddress(), QStringLiteral("192.0.2.3"));
    QVERIFY(created->examplePointTable() && created->exampleNeedsConfirmation());
    QVERIFY(!created->connecting() && !created->connected() && !created->retryPending());
    QVERIFY(!importDialog->property("visible").toBool());
    QCOMPARE(importDialog->property("targetController").value<QObject *>(), created);
    QVERIFY(!page->findChild<QObject *>("lbl_104_point_table"));
    QTRY_VERIFY(findItem("btn_104_import_point_table_0"));
    QVERIFY(QMetaObject::invokeMethod(findItem("btn_104_import_point_table_0"), "clicked"));
    QCOMPARE(manager->activeController(), first);
    QTRY_VERIFY(importDialog->property("visible").toBool());
    QCOMPARE(importDialog->property("targetController").value<QObject *>(), first);
    QVERIFY(QMetaObject::invokeMethod(importDialog, "close"));
    window.resize(960, 620);
    item->setSize(QSizeF(960, 620));
    QTest::qWait(100);
    QCOMPARE(warnings.count(), 0);
    item->setParentItem(nullptr);
}

void Iec104ConnectionsTest::workspaceDiagnosticsIncludesEveryConnection()
{
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(&engine);
    component.setData(R"(
        import QtQuick
        import PowerComm.IEC104
        Iec104Workspace {
            property list<QtObject> diagnosticLogs: diagnosticLogControllers
        }
    )", QUrl());
    QScopedPointer<QObject> workspace(component.create());
    QVERIFY2(workspace, qPrintable(component.errorString()));
    auto *manager = workspace->findChild<Iec104ConnectionModel *>();
    QVERIFY(manager);
    const auto servers = workspace->findChildren<Iec104ServerController *>();
    QCOMPARE(servers.size(), 1);
    auto *serverLog = servers.first()->logController();
    QCOMPARE(workspace->property("serverLogController").value<QObject *>(), serverLog);
    QQmlListReference logs(workspace.data(), "diagnosticLogs");
    QCOMPARE(logs.count(), 2);
    QCOMPARE(logs.at(1), serverLog);
    QVERIFY(manager->addConnection("second", "127.0.0.2", 2404, 2));
    QCOMPARE(logs.count(), 3);
    QCOMPARE(logs.at(2), serverLog);
    QVERIFY(manager->selectConnection(1));
    QCOMPARE(workspace->property("clientLogController").value<QObject *>(),
             manager->activeController()->logController());
    QCOMPARE(logs.at(1), manager->activeController()->logController());
    QTRY_VERIFY(manager->activeController()->examplePointTable());
    QVERIFY(manager->removeConnection(1));
    QCOMPARE(logs.count(), 2);
    QCOMPARE(logs.at(1), serverLog);
    QCOMPARE(warnings.count(), 0);
}

void Iec104ConnectionsTest::exampleWorkspaceLifecycle()
{
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(&engine, QUrl("qrc:/qt/qml/PowerComm/IEC104/Iec104Workspace.qml"));
    for (int launch = 0; launch < 3; ++launch) {
        QScopedPointer<QObject> workspace(component.create());
        QVERIFY2(workspace, qPrintable(component.errorString()));
        auto *clients = workspace->findChild<Iec104ConnectionModel *>();
        auto *server = workspace->findChild<Iec104ServerController *>();
        QVERIFY(clients && server);
        auto *client = clients->activeController();
        QCOMPARE(client->serverAddress(), QStringLiteral("127.0.0.1"));
        if (launch < 2) {
            QTRY_COMPARE(client->pointDefinitionCount(), 640);
            QTRY_COMPARE(server->pointCount(), 640);
            QVERIFY(client->examplePointTable() && server->examplePointTable());
            QVERIFY(!client->exampleNeedsConfirmation());
            QCOMPARE(client->pointTableName(), server->pointTableName());
            QVERIFY(!client->pointTableName().isEmpty());
            QVERIFY(Iec104Shared::loadPointTableDirectory().isEmpty());
            if (launch == 1) {
                QVERIFY(client->clearPointTable());
                QVERIFY(server->clearPointTable());
            }
        } else {
            QCoreApplication::processEvents();
            QVERIFY(!client->importing() && !server->importing());
            QCOMPARE(client->pointDefinitionCount(), 0);
            QCOMPARE(server->pointCount(), 0);
            QVERIFY(clients->addConnection("new client", "127.0.0.2", 2404, 1));
            QVERIFY(clients->selectConnection(1));
            QCoreApplication::processEvents();
            auto *added = clients->activeController();
            QTRY_COMPARE(added->pointDefinitionCount(), 640);
            QCOMPARE(added->serverAddress(), QStringLiteral("127.0.0.2"));
            QVERIFY(added->examplePointTable() && !added->exampleNeedsConfirmation());
            QVERIFY(!added->connecting() && !added->connected() && !added->retryPending());
            QCOMPARE(client->pointDefinitionCount(), 0);
            // 新建客户端只给新连接装入示例，不能重新填充已清空的服务端。
            QCOMPARE(workspace->findChildren<Iec104ServerController *>().size(), 1);
            QVERIFY(!server->examplePointTable());
            QCOMPARE(server->pointCount(), 0);
            QVERIFY(!added->importing() && !server->importing());
        }
        QVERIFY(!client->connecting() && !client->connected() && !client->retryPending());
        QVERIFY(!server->running() && !server->busy() && !server->simulationActive());
    }
    QCOMPARE(warnings.count(), 0);
}

void Iec104ConnectionsTest::exampleRespectsExistingSettings_data()
{
    QTest::addColumn<QString>("key");
    QTest::addColumn<QVariant>("value");
    QTest::newRow("legacy-client") << QString("iec104Client/serverAddress") << QVariant("192.0.2.1");
    QTest::newRow("legacy-server") << QString("iec104server/port") << QVariant(2417);
    QTest::newRow("empty-client-list") << QString("protocols/iec104/clientConnections/connections")
                                       << QVariant(QVariantList{});
    QTest::newRow("empty-server-list") << QString("protocols/iec104/serverInstances/instances")
                                       << QVariant(QVariantList{});
    QTest::newRow("cleared-client") << QString("protocols/iec104/client/pointTablePath") << QVariant("");
    QTest::newRow("layout-only") << QString("protocols/iec104/ui/points/schemaVersion") << QVariant(1);
    QTest::newRow("missing-server") << QString("protocols/iec104/server/pointTablePath")
                                     << QVariant("/missing/iec104-example-test.csv");
}

void Iec104ConnectionsTest::exampleRespectsExistingSettings()
{
    QFETCH(QString, key);
    QFETCH(QVariant, value);
    QSettings().setValue(key, value);
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl("qrc:/qt/qml/PowerComm/IEC104/Iec104Workspace.qml"));
    QScopedPointer<QObject> workspace(component.create());
    QVERIFY2(workspace, qPrintable(component.errorString()));
    auto *client = workspace->findChild<Iec104ClientController *>();
    auto *server = workspace->findChild<Iec104ServerController *>();
    QVERIFY(client && server);
    QCoreApplication::processEvents();
    QTRY_VERIFY(!client->importing() && !server->importing());
    QCOMPARE(client->pointDefinitionCount(), 0);
    QCOMPARE(server->pointCount(), 0);
    QCOMPARE(client->serverAddress(), key.endsWith("serverAddress") ? value.toString()
             : Iec104Shared::ClientConnectionSettings{}.serverAddress);
    QCOMPARE(QSettings().value(key), value);
}

void Iec104ConnectionsTest::exampleLoopback()
{
    QTcpServer probe;
    QVERIFY(probe.listen(QHostAddress::LocalHost));
    const int port = probe.serverPort();
    probe.close();
    Iec104ServerController server;
    Iec104ClientController client;
    QVERIFY(server.loadExamplePointTable());
    QVERIFY(client.loadExamplePointTable());
    QTRY_VERIFY(!client.importing() && !server.importing());
    QVERIFY(server.applyAdvancedSettings("127.0.0.1", 1).isEmpty());
    QVERIFY(server.start(QString::number(port), "1"));
    QTRY_VERIFY(server.running());
    QVERIFY(client.connectToServer("127.0.0.1", port));
    QTRY_VERIFY(client.connected());
    auto *data = client.findChild<Iec104DataModel *>();
    QVERIFY(data);
    using Kind = Iec104DataModel::PointKind;
    QTRY_COMPARE(data->receivedDataCount(Kind::Yx), 200);
    QTRY_COMPARE(data->receivedDataCount(Kind::Yc), 200);
    server.selectPoint(0x100C8, true);
    QVERIFY(server.sendSelected("0"));
    client.setTypeFilter("counter");
    QTRY_VERIFY(data->receivedDataCount(Kind::Counter) > 0);
    QCOMPARE(client.visibleDataCount(), 200);
    const auto lastCounter = client.realTimeDataModel()->index(199, 0);
    QCOMPARE(lastCounter.data(Iec104DataModel::IoaRole).toInt(), 0x100C8);
    QTRY_COMPARE(lastCounter.data(Iec104DataModel::ValueRole).toString(), QStringLiteral("0"));

    client.setTypeFilter("yk");
    QVERIFY(client.prepareCommand(0x6001, int(Kind::Yk)));
    QVERIFY(client.sendRemoteSelect(true));
    QTRY_VERIFY(client.commandSelected());
    QVERIFY(client.sendRemoteExecute(true));
    QTRY_VERIFY(client.commandSucceeded());
    QTRY_VERIFY(client.realTimeDataModel()->index(0, 0).data(Iec104DataModel::ValueOnRole).toBool());
    client.setTypeFilter("yt");
    QVERIFY(client.prepareCommand(0x6201, int(Kind::Yt)));
    QVERIFY(client.sendSetpointSelect(10.5));
    QTRY_VERIFY(client.commandSelected());
    QVERIFY(client.sendSetpointExecute(10.5));
    QTRY_VERIFY(client.commandSucceeded());
    QTRY_COMPARE(client.realTimeDataModel()->index(0, 0).data(Iec104DataModel::ValueRole).toDouble(), 10.5);
    client.disconnectFromServer();
    QTRY_VERIFY(!client.connected());
    server.stop();
    QTRY_VERIFY(!server.busy() && !server.running());
}

void Iec104ConnectionsTest::exampleMenu()
{
    const bool testMode = QStandardPaths::isTestModeEnabled();
    QStandardPaths::setTestModeEnabled(true);
    const auto resetTestMode = qScopeGuard([testMode] { QStandardPaths::setTestModeEnabled(testMode); });
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQuickWindow window;
    window.resize(1280, 800);
    window.show();
    for (bool serverSide : {false, true}) {
        QQmlComponent component(&engine, QUrl(serverSide
            ? "qrc:/qt/qml/PowerComm/IEC104/Iec104ServerPage.qml"
            : "qrc:/qt/qml/PowerComm/IEC104/Iec104Page.qml"));
        QScopedPointer<QObject> page(component.create());
        QVERIFY2(page, qPrintable(component.errorString()));
        auto *item = qobject_cast<QQuickItem *>(page.data());
        QVERIFY(item);
        item->setParentItem(window.contentItem());
        item->setSize(window.size());
        auto *controller = page->property("controller").value<QObject *>();
        auto *menu = page->findChild<QObject *>("menu_104_point_table");
        auto *restore = page->findChild<QObject *>("btn_104_point_table_restore");
        auto *clear = page->findChild<QObject *>("btn_104_point_table_clear");
        auto *dialog = page->findChild<QObject *>("dlg_104_clear_point_table");
        auto *notice = page->findChild<QQuickItem *>("lbl_104_example_point_table");
        QVERIFY(controller && menu && restore && clear && dialog && notice);
        const QString buttonName = serverSide ? "btn_104srv_import_point_table"
                                              : "btn_104_import_point_table_0_menu";
        QQuickItem *button = nullptr;
        QTRY_VERIFY((button = findVisualItem(item, buttonName)) && button->isVisible());
        QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
        QTRY_VERIFY(menu->property("opened").toBool());
        QVERIFY(restore->property("enabled").toBool());
        QVERIFY(!clear->property("enabled").toBool());
        QVERIFY(QMetaObject::invokeMethod(restore, "triggered"));
        QTRY_VERIFY(controller->property("examplePointTable").toBool());
        QTRY_VERIFY(notice->isVisible());
        QVERIFY(!restore->property("enabled").toBool());
        QVERIFY(clear->property("enabled").toBool());
        QVERIFY(QMetaObject::invokeMethod(menu, "close"));
        if (!serverSide) {
            auto *client = qobject_cast<Iec104ClientController *>(controller);
            QVERIFY(client && client->saveConfiguration("192.0.2.2", 2404));
            QVERIFY(client->exampleNeedsConfirmation());
            auto *action = page->findChild<QObject *>("btn_104_connect");
            auto *confirm = page->findChild<QObject *>("dlg_104_example_connection");
            QVERIFY(action && confirm);
            QVERIFY(QMetaObject::invokeMethod(action, "clicked"));
            QTRY_VERIFY(confirm->property("opened").toBool());
            QVERIFY(QMetaObject::invokeMethod(confirm, "reject"));
            QVERIFY(!client->connecting() && !client->connected() && !client->retryPending());
            QVERIFY(client->saveConfiguration("127.0.0.1", 2404));
        }
        QVERIFY(QMetaObject::invokeMethod(clear, "triggered"));
        QTRY_VERIFY(dialog->property("opened").toBool());
        QVERIFY(QMetaObject::invokeMethod(dialog, "accept"));
        QTRY_VERIFY(!notice->isVisible());
        QVERIFY(controller->property("pointTableName").toString().isEmpty());
        auto *generate = page->findChild<QObject *>("btn_104_point_table_generate");
        auto *quick = page->findChild<QObject *>("dlg_104_quick_point_table");
        QVERIFY(generate && quick);
        QVERIFY(QMetaObject::invokeMethod(generate, "triggered"));
        QTRY_VERIFY(quick->property("opened").toBool());
        QVERIFY(!quick->property("startAfterGeneration").toBool());
        auto *apply = page->findChild<QObject *>("btn_104_quick_point_table_generate");
        QVERIFY(apply && QMetaObject::invokeMethod(apply, "clicked"));
        QTRY_VERIFY(!quick->property("visible").toBool());
        const auto path = serverSide ? Iec104Shared::loadServerPointTablePath()
            : qobject_cast<Iec104ClientController *>(controller)->connectionSettings().pointTablePath;
        const auto removeGenerated = qScopeGuard([&] { QFile::remove(path); });
        QVERIFY(QFileInfo(path).isFile());
        if (serverSide) {
            auto *server = qobject_cast<Iec104ServerController *>(controller);
            QVERIFY(server && !server->busy() && !server->running());
        } else {
            auto *client = qobject_cast<Iec104ClientController *>(controller);
            QVERIFY(!client->connecting() && !client->connected() && !client->retryPending());
        }
        QVERIFY(QMetaObject::invokeMethod(restore, "triggered"));
        auto *confirmRestore = page->findChild<QObject *>("dlg_104_restore_point_table");
        QVERIFY(confirmRestore);
        QTRY_VERIFY(confirmRestore->property("opened").toBool());
        QVERIFY(QMetaObject::invokeMethod(confirmRestore, "accept"));
        QTRY_VERIFY(controller->property("examplePointTable").toBool());
        QVERIFY(QFileInfo(path).isFile());
        item->setParentItem(nullptr);
    }
    QCOMPARE(warnings.count(), 0);
}

void Iec104ConnectionsTest::generatesTablesAndStartsBothPages()
{
    const bool testModeWasEnabled = QStandardPaths::isTestModeEnabled();
    QStandardPaths::setTestModeEnabled(true);
    const auto restoreTestMode = qScopeGuard([testModeWasEnabled] {
        QStandardPaths::setTestModeEnabled(testModeWasEnabled);
    });
    QStringList generatedFiles;
    const auto removeGeneratedFiles = qScopeGuard([&generatedFiles] {
        for (const QString &path : generatedFiles)
            QFile::remove(path);
    });

    QTcpServer probe;
    QVERIFY(probe.listen(QHostAddress::LocalHost));
    const int port = probe.serverPort();
    probe.close();

    QQmlEngine engine;
    QQmlComponent serverComponent(&engine, QUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/IEC104/Iec104ServerPage.qml")));
    QQmlComponent clientComponent(&engine, QUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/IEC104/Iec104Page.qml")));
    QQuickWindow window;
    window.resize(1280, 800);
    QScopedPointer<QObject> serverPage(serverComponent.create());
    QScopedPointer<QObject> clientPage(clientComponent.create());
    QVERIFY2(serverPage, qPrintable(serverComponent.errorString()));
    QVERIFY2(clientPage, qPrintable(clientComponent.errorString()));
    auto *server = serverPage->findChild<Iec104ServerController *>();
    auto *client = clientPage->findChild<Iec104ClientController *>();
    QVERIFY(server && client);
    QVERIFY(server->applyAdvancedSettings(QStringLiteral("127.0.0.1"), 1).isEmpty());
    auto *portField = serverPage->findChild<QObject *>("le_104srv_port");
    QVERIFY(portField);
    QVERIFY(portField->setProperty("text", QString::number(port)));
    QVERIFY(client->saveConfiguration(QStringLiteral("127.0.0.1"), port));
    window.show();

    for (QObject *page : {serverPage.data(), clientPage.data()}) {
        const bool serverSide = page == serverPage.data();
        auto *item = qobject_cast<QQuickItem *>(page);
        QVERIFY(item);
        item->setParentItem(window.contentItem());
        item->setSize(window.size());
        auto *action = page->findChild<QObject *>(serverSide ? "btn_104srv_listen" : "btn_104_connect");
        auto *dialog = page->findChild<QObject *>("dlg_104_quick_point_table");
        auto *cancel = page->findChild<QObject *>("btn_104_quick_point_table_cancel");
        auto *generate = page->findChild<QObject *>("btn_104_quick_point_table_generate");
        auto *status = page->findChild<QObject *>("le_104_quick_point_table_status");
        auto *measurement = page->findChild<QObject *>("le_104_quick_point_table_measurement");
        auto *counter = page->findChild<QObject *>("le_104_quick_point_table_counter");
        QVERIFY(action && dialog && cancel && generate && status && measurement && counter);

        QVERIFY(action->property("enabled").toBool());
        QVERIFY(QMetaObject::invokeMethod(action, "clicked"));
        QTRY_VERIFY(dialog->property("opened").toBool());
        for (auto *count : {status, measurement, counter})
            QCOMPARE(count->property("text").toString(), QStringLiteral("200"));
        QVERIFY(QMetaObject::invokeMethod(cancel, "clicked"));
        QTRY_VERIFY(!dialog->property("visible").toBool());
        if (serverSide) {
            QCOMPARE(server->pointCount(), 0);
            QVERIFY(!server->busy() && !server->running());
        } else {
            QCOMPARE(client->pointDefinitionCount(), 0);
            QVERIFY(!client->connecting() && !client->connected());
        }

        QVERIFY(QMetaObject::invokeMethod(action, "clicked"));
        QTRY_VERIFY(dialog->property("opened").toBool());
        for (auto *count : {status, measurement, counter})
            QVERIFY(count->setProperty("text", QStringLiteral("0")));
        QTRY_VERIFY(!generate->property("enabled").toBool());
        QVERIFY(status->setProperty("text", QStringLiteral("2")));
        QVERIFY(measurement->setProperty("text", QStringLiteral("3")));
        QVERIFY(counter->setProperty("text", QStringLiteral("1")));
        QTRY_VERIFY(generate->property("enabled").toBool());
        QVERIFY(QMetaObject::invokeMethod(generate, "clicked"));
        QTRY_VERIFY(!dialog->property("visible").toBool());
        if (serverSide) {
            QTRY_VERIFY(server->running());
            QCOMPARE(server->pointCount(), 6);
            generatedFiles.append(Iec104Shared::loadServerPointTablePath());
            const int counterType = Iec104Shared::toValue(Iec104Shared::PointType::Counter);
            QVERIFY(server->tabAvailability().at(counterType - 1).toBool());
            server->filterPoints(counterType);
            QCOMPARE(server->visiblePointCount(), 1);
        } else {
            QTRY_VERIFY(client->connected());
            QCOMPARE(client->pointDefinitionCount(), 6);
            generatedFiles.append(client->connectionSettings().pointTablePath);
            client->setTypeFilter(QStringLiteral("counter"));
            QCOMPARE(client->visibleDataCount(), 1);
        }
        QVERIFY(QFileInfo(generatedFiles.constLast()).isFile());
        item->setParentItem(nullptr);
    }

    QVERIFY(generatedFiles.at(0) != generatedFiles.at(1));
    QTRY_COMPARE(server->activeClientCount(), 1);
    const int counterIoa = server->pointModel()->index(0, 0).data(Iec104ServerPointModel::IoaRole).toInt();
    QVERIFY(counterIoa > 0);
    server->selectPoint(counterIoa, true);
    QVERIFY(server->sendSelected(QStringLiteral("0")));
    QTRY_COMPARE(client->activeTabReceivedCount(), 1);
    const auto receivedCounter = client->realTimeDataModel()->index(0, 0);
    QCOMPARE(receivedCounter.data(Iec104DataModel::IoaRole).toInt(), counterIoa);
    QCOMPARE(receivedCounter.data(Iec104DataModel::ValueRole).toString(), QStringLiteral("0"));

    client->disconnectFromServer();
    QTRY_VERIFY(!client->connected());
    server->stop();
    QTRY_VERIFY(!server->busy() && !server->running());
    clientPage.reset();
    serverPage.reset();

    Iec104ConnectionModel restoredClient;
    Iec104ServerController restoredServer;
    QTRY_COMPARE(restoredClient.activeController()->pointDefinitionCount(), 6);
    QTRY_COMPARE(restoredServer.pointCount(), 6);
}

void Iec104ConnectionsTest::importEncodingWarningDialog_data()
{
    QTest::addColumn<QString>("pageName");
    QTest::newRow("client") << QStringLiteral("Iec104Page");
    QTest::newRow("server") << QStringLiteral("Iec104ServerPage");
}

void Iec104ConnectionsTest::importEncodingWarningDialog()
{
    QFETCH(QString, pageName);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const auto valid = pointFile(dir.path(), "valid.csv", QStringLiteral("ioa,name,type\n1,开关,YX\n").toUtf8());
    const auto invalid = pointFile(dir.path(), "legacy.csv",
        QByteArray("ioa,name,type\n1,") + QByteArray::fromHex("bfaab9d8") + ",YX\n");
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl("qrc:/qt/qml/PowerComm/IEC104/" + pageName + ".qml"));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *controller = page->property("controller").value<QObject *>();
    auto *dialog = page->findChild<QObject *>("dlg_104_point_import");
    auto *warning = page->findChild<QObject *>("dlg_104_import_encoding_warning");
    auto *start = page->findChild<QObject *>("btn_104_point_import_start");
    QVERIFY(controller); QVERIFY(dialog); QVERIFY(warning); QVERIFY(start);
    QQuickWindow window;
    auto *item = qobject_cast<QQuickItem *>(page.data());
    QVERIFY(item);
    item->setParentItem(window.contentItem());
    item->setSize(QSizeF(1280, 800)); window.resize(1280, 800); window.show();
    for (const auto &file : {valid, invalid, valid}) {
        dialog->setProperty("sourceFile", file);
        QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
        QTRY_VERIFY(dialog->property("opened").toBool());
        QVERIFY(QMetaObject::invokeMethod(start, "clicked"));
        QTRY_VERIFY(!controller->property("importing").toBool());
        QCOMPARE(controller->property("pointTableName").toString(), QStringLiteral("valid.csv"));
        if (file == invalid) {
            QTRY_VERIFY(warning->property("visible").toBool());
            QVERIFY(dialog->property("visible").toBool());
            QVERIFY(!warning->property("message").toString().isEmpty());
            QVERIFY(QMetaObject::invokeMethod(warning, "close"));
            QTRY_VERIFY(!warning->property("visible").toBool());
        } else {
            QTRY_VERIFY(!dialog->property("visible").toBool());
            QVERIFY(!warning->property("visible").toBool());
        }
    }
    item->setParentItem(nullptr);
}

int main(int argc, char **argv)
{
    QQuickStyle::setStyle("Basic");
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName("PowerCommTests");
    QCoreApplication::setApplicationName("Iec104ConnectionsTest");
    QTemporaryDir settings;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
    Iec104ConnectionsTest test;
    return QTest::qExec(&test, argc, argv);
}
#include "tstiec104connections.moc"
