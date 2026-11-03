#include "iec104connectionmodel.h"
#include "iec104datamodel.h"
#include <powercomm/iec104/iec104server.h>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QPointer>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlListReference>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QSignalSpy>
#include <QScopeGuard>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QtTest>

class Iec104ConnectionsTest : public QObject
{
    Q_OBJECT
private slots:
    void init() { QSettings().clear(); }
    void settingsAndValidation();
    void persistenceFailureKeepsList();
    void batchImportIsIndependentAndAtomic();
    void cancellationAndDestruction();
    void simultaneousConnectionsAndCommandTarget();
    void pageSwitchesModelsAndKeepsFilters();
    void workspaceDiagnosticsIncludesEveryConnection();
    void importEncodingWarningDialog_data();
    void importEncodingWarningDialog();
};

namespace {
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
        QVERIFY(model.addConnection("second", "::1", 65535, 65535));
        QVERIFY(model.selectConnection(1));
        QVERIFY(model.activeController()->applyConnectionOptions(65535, {}, false, 1000).isEmpty());
        QVERIFY(model.renameConnection(1, "renamed"));
        QCOMPARE(model.logControllers().size(), 2);
        QCOMPARE(Iec104Shared::loadClientConnectionSettings().serverAddress, legacy.serverAddress);
    }
    Iec104ConnectionModel restored;
    QCOMPARE(restored.count(), 2);
    QCOMPARE(restored.activeIndex(), 1);
    QCOMPARE(restored.activeName(), QStringLiteral("renamed"));
    QCOMPARE(restored.activeController()->commonAddress(), 65535);
    QVERIFY(!restored.activeController()->autoReconnect());
    QVERIFY(!restored.activeController()->connected());
    QVERIFY(restored.selectConnection(0));
    QCOMPARE(restored.activeController()->commonAddress(), 17);
    QVERIFY(restored.removeConnection(1));
    QCOMPARE(restored.count(), 1);
}

void Iec104ConnectionsTest::batchImportIsIndependentAndAtomic()
{
    QTemporaryDir dir;
    const auto a = pointFile(dir.path(), "north.csv", "ioa,name,type\n1,north,YX\n");
    const auto b = pointFile(dir.path(), "south.csv", "ioa,name,type\n1,south,YX\n");
    const auto bad = pointFile(dir.path(), "broken.csv", "name,type\nbad,YX\n");
    Iec104ConnectionModel model;
    auto *original = model.activeController();
    prime(original, a);
    QVERIFY(model.beginImport({a, b, bad}, "UTF-8"));
    QVERIFY(!model.commitImport());
    QTRY_VERIFY_WITH_TIMEOUT(!model.drafts()->busy(), 5000);
    QCOMPARE(model.drafts()->readyCount(), 2);
    QVERIFY(!model.commitImport());
    QCOMPARE(model.count(), 1);
    for (int row = 0; row < 2; ++row) model.drafts()->update(row, "address", "127.0.0.1");
    QVERIFY(!model.commitImport()); // Duplicate endpoint must not create a partial batch.
    QCOMPARE(model.count(), 1);
    model.drafts()->update(1, "port", "2405");
    model.drafts()->update(1, "commonAddress", "invalid");
    QVERIFY(!model.commitImport());
    model.drafts()->update(1, "commonAddress", "2");
    QVERIFY(model.commitImport());
    QCOMPARE(model.count(), 3);
    QCOMPARE(model.activeController(), original);
    QVERIFY(model.selectConnection(2));
    auto *south = model.activeController();
    QCOMPARE(south->pointTableName(), QStringLiteral("south.csv"));
    QVERIFY(!south->connected());
    QCOMPARE(south->realTimeDataModel()->data(south->realTimeDataModel()->index(0, 0),
        Iec104DataModel::NameRole).toString(), QStringLiteral("south"));
    QVERIFY(model.selectConnection(1));
    auto *north = model.activeController();
    QVERIFY(north->realTimeDataModel() != south->realTimeDataModel());
    QVERIFY(north->logController() != south->logController());
    QVERIFY(north->importPointTable(bad));
    QTRY_VERIFY(!north->importing());
    QCOMPARE(north->pointTableName(), QStringLiteral("north.csv"));
    QCOMPARE(south->pointTableName(), QStringLiteral("south.csv"));
    Iec104ConnectionModel restored;
    QCOMPARE(restored.count(), 3);
    QVERIFY(restored.selectConnection(2));
    QTRY_COMPARE(restored.activeController()->pointDefinitionCount(), 1);
    QCOMPARE(restored.activeController()->pointTableName(), QStringLiteral("south.csv"));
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
    QVERIFY(!model.addConnection("third", "127.0.0.2", 2404, 1));
    QCOMPARE(model.count(), 2);
    QCOMPARE(model.activeController(), selected);
    QVERIFY(!model.renameConnection(1, "unsaved"));
    QCOMPARE(model.activeName(), QStringLiteral("second"));
    QVERIFY(!model.removeConnection(1));
    QCOMPARE(model.count(), 2);
    QCOMPARE(model.activeController(), selected);
}

void Iec104ConnectionsTest::cancellationAndDestruction()
{
    QTemporaryDir dir;
    const auto file = pointFile(dir.path(), "points.csv", "ioa,name,type\n1,test,YX\n");
    Iec104ConnectionModel model;
    QVERIFY(!model.beginImport({}, "UTF-8"));
    QVERIFY(!model.beginImport({file}, "invalid"));
    QVERIFY(!model.beginImport(QList<QUrl>(64, file), "UTF-8"));
    QVERIFY(model.beginImport({file, file}, "UTF-8"));
    QPointer<Iec104ClientController> cancelled = model.drafts()->drafts().first().controller;
    model.drafts()->clear();
    QTRY_VERIFY(cancelled.isNull());
    QCOMPARE(model.count(), 1);
    QVERIFY(model.beginImport({file}, "UTF-8"));
    QTRY_VERIFY(!model.drafts()->busy());
    QCOMPARE(model.drafts()->readyCount(), 1);
    model.drafts()->clear();
    QCOMPARE(model.drafts()->rowCount(), 0);
    {
        Iec104ConnectionModel closing;
        QVERIFY(closing.beginImport({file, file}, "UTF-8"));
    }
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();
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
        prime(second, file);
        QVERIFY(second->connectToServer("127.0.0.1", portB));
        QTRY_VERIFY(first->connected() && second->connected());
        // The same feedback updates both the status and the imported control definition.
        QTRY_COMPARE(first->receivedDataCount(), 2); QTRY_COMPARE(second->receivedDataCount(), 2);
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
    }
    a.stop(); b.stop();
    QTRY_VERIFY(!a.isRunning() && !b.isRunning());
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
    const auto findItem = [item](const QString &name) -> QQuickItem * {
        QList<QQuickItem *> pending = item->childItems();
        while (!pending.isEmpty()) {
            auto *candidate = pending.takeFirst();
            if (candidate->objectName() == name) return candidate;
            pending.append(candidate->childItems());
        }
        return nullptr;
    };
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
    address->setProperty("text", "127.0.0.3");
    QVERIFY(QMetaObject::invokeMethod(saveButton, "clicked"));
    QCOMPARE(manager->count(), 3);
    QCOMPARE(manager->activeIndex(), 2);
    QTRY_VERIFY(importDialog->property("visible").toBool());
    QCOMPARE(importDialog->property("targetController").value<QObject *>(), manager->activeController());
    QVERIFY(QMetaObject::invokeMethod(importDialog, "close"));
    QTRY_VERIFY(!importDialog->property("visible").toBool());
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
            property list<QtObject> diagnosticLogs: clientLogControllers.concat([serverLogController])
        }
    )", QUrl());
    QScopedPointer<QObject> workspace(component.create());
    QVERIFY2(workspace, qPrintable(component.errorString()));
    auto *manager = workspace->findChild<Iec104ConnectionModel *>();
    QVERIFY(manager);
    QQmlListReference logs(workspace.data(), "diagnosticLogs");
    QCOMPARE(logs.count(), 2);
    QVERIFY(manager->addConnection("second", "127.0.0.2", 2404, 2));
    QCOMPARE(logs.count(), 3);
    QVERIFY(manager->selectConnection(1));
    QCOMPARE(workspace->property("clientLogController").value<QObject *>(),
             manager->activeController()->logController());
    QCOMPARE(logs.at(1), manager->activeController()->logController());
    QVERIFY(manager->removeConnection(1));
    QCOMPARE(logs.count(), 2);
    QCOMPARE(warnings.count(), 0);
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
