#include "iec61850clientcontroller.h"
#include "iec61850clientsessionmanager.h"
#include "iec61850servercontroller.h"

#include <QFile>
#include <QAbstractItemModel>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QtTest>

class Iec61850StandaloneFileTest : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase()
    {
        QVERIFY(m_settingsDirectory.isValid());
        QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTests"));
        QCoreApplication::setApplicationName(QStringLiteral("Iec61850StandaloneFile"));
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_settingsDirectory.path());
        QQuickStyle::setStyle(QStringLiteral("Basic"));
    }
    void init() { QSettings settings; settings.clear(); settings.sync(); }
    void opensFilesFromStartupMode();
    void serverWorkspaceRevealsOffscreenKeyboardFocus();
    void opensDocumentationFromEveryMode();
    void restoresServerModelAfterEnteringServerMode();
    void selectsServerPointsAndFiltersReportEvents();
    void opensServerReportStates();
    void checksSnapshotsAcrossIedSessions();
    void checksServerSnapshotBeforeClosing();

private:
    QTemporaryDir m_settingsDirectory;
};

static QVariant workbenchCanClose(QObject *window)
{
    QVariant ready;
    if (!QMetaObject::invokeMethod(window, "workbenchCanClose", Q_RETURN_ARG(QVariant, ready)))
        return {};
    return ready;
}

void Iec61850StandaloneFileTest::checksSnapshotsAcrossIedSessions()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QFile file(directory.filePath(QStringLiteral("two.scd")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    const QByteArray model = R"(<SCL>
        <IED name="IED1"><AccessPoint name="S1"><Server><LDevice inst="LD0"><LN lnClass="GGIO" inst="1" lnType="L"/></LDevice></Server></AccessPoint></IED>
        <IED name="IED2"><AccessPoint name="S1"><Server><LDevice inst="LD0"><LN lnClass="GGIO" inst="1" lnType="L"/></LDevice></Server></AccessPoint></IED>
        <DataTypeTemplates><LNodeType id="L" lnClass="GGIO"/></DataTypeTemplates>
    </SCL>)";
    QCOMPARE(file.write(model), model.size());
    file.close();
    QTcpServer peer;
    QVERIFY(peer.listen(QHostAddress::LocalHost, 0));
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral("qrc:/qt/qml/PowerComm61850/Main.qml")));
    QScopedPointer<QObject> window(component.create());
    QVERIFY2(window, qPrintable(component.errorString()));
    QTRY_VERIFY(window->property("modeSelectorVisible").toBool());
    QVERIFY(QMetaObject::invokeMethod(window.data(), "activateMode",
                                      Q_ARG(QVariant, QStringLiteral("iec61850-client"))));
    auto *manager = window->findChild<Iec61850ClientSessionManager *>();
    QVERIFY(manager);
    auto *first = manager->activeController();
    first->openModel(QUrl::fromLocalFile(file.fileName()));
    QTRY_VERIFY(first->hasModel() && !first->loading());
    QVERIFY(first->connectToIed(QStringLiteral("127.0.0.1"), QString::number(peer.serverPort())));
    QTRY_VERIFY(first->connecting());
    QCOMPARE(workbenchCanClose(window.data()), QVariant(true));
    QVERIFY(first->logController()->captureSnapshot());
    QVERIFY(manager->selectIed(1));
    auto *second = manager->activeController();
    QVERIFY(second != first);
    QCOMPARE(workbenchCanClose(window.data()), QVariant(false));
    QVERIFY(first->connecting());

    // 两端都有快照时，切回第一个 IED 处理不能丢弃尚未连接的第二端。
    QVERIFY(!second->connectToIed(QString(), QStringLiteral("102")));
    QVERIFY(second->logController()->captureSnapshot());
    QVERIFY(manager->selectIed(0));
    QCOMPARE(manager->activeController(), first);
    first->logController()->discardSnapshot();
    QCOMPARE(workbenchCanClose(window.data()), QVariant(false));
    QVERIFY(manager->selectIed(1));
    QCOMPARE(manager->activeController(), second);
    auto *log = second->logController();
    QVERIFY(!log->exportSnapshot(QUrl()));
    QCOMPARE(workbenchCanClose(window.data()), QVariant(false));
    const auto target = QUrl::fromLocalFile(directory.filePath(QStringLiteral("snapshot.json")));
    QVERIFY(log->exportSnapshot(target));
    QTRY_COMPARE(log->savedSnapshotUrl(), target);
    QCOMPARE(workbenchCanClose(window.data()), QVariant(true));
    QVERIFY(manager->requestClose());
    QTRY_COMPARE(manager->activeConnectionCount(), 0);
}

void Iec61850StandaloneFileTest::checksServerSnapshotBeforeClosing()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral("qrc:/qt/qml/PowerComm61850/Main.qml")));
    QScopedPointer<QObject> window(component.create());
    QVERIFY2(window, qPrintable(component.errorString()));
    auto *quickWindow = qobject_cast<QQuickWindow *>(window.data());
    QVERIFY(quickWindow);
    QTRY_VERIFY(window->property("modeSelectorVisible").toBool());
    QVERIFY(QMetaObject::invokeMethod(window.data(), "activateMode",
                                      Q_ARG(QVariant, QStringLiteral("iec61850-server"))));
    auto *dialog = window->findChild<QObject *>(QStringLiteral("dlg_61850_server_model"));
    QVERIFY(dialog);
    QTRY_VERIFY(dialog->property("visible").toBool());
    QVERIFY(dialog->setProperty("visible", false));
    auto *server = window->findChild<Iec61850ServerController *>();
    QVERIFY(server);
    QCOMPARE(workbenchCanClose(window.data()), QVariant(true));
    server->openModel(QUrl());
    QVERIFY(server->logController()->captureSnapshot());
    QCOMPARE(workbenchCanClose(window.data()), QVariant(false));
    QVERIFY(!quickWindow->close());
    QVERIFY(quickWindow->isVisible());
    server->logController()->discardSnapshot();
    QCOMPARE(workbenchCanClose(window.data()), QVariant(true));
    QVERIFY(quickWindow->close());
}

void Iec61850StandaloneFileTest::opensServerReportStates()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QFile file(directory.filePath(QStringLiteral("station.scd")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QVERIFY(file.write("<SCL><IED name=\"IED1\"><AccessPoint name=\"S1\"><Server><LDevice inst=\"LD0\"><LN lnClass=\"GGIO\" inst=\"1\" lnType=\"L\"/></LDevice></Server></AccessPoint></IED><DataTypeTemplates><LNodeType id=\"L\" lnClass=\"GGIO\"/></DataTypeTemplates></SCL>") > 0);
    file.close();
    QSettings().setValue(QStringLiteral("protocols/iec61850/server/lastModelPath"), file.fileName());
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral("qrc:/qt/qml/PowerComm61850/Main.qml")));
    QScopedPointer<QObject> window(component.create());
    QVERIFY2(window, qPrintable(component.errorString()));
    QTRY_VERIFY(window->property("modeSelectorVisible").toBool());
    QVERIFY(QMetaObject::invokeMethod(window.data(), "activateMode",
                                      Q_ARG(QVariant, QStringLiteral("iec61850-server"))));
    auto *page = window->findChild<QObject *>(QStringLiteral("page_61850_server"));
    QVERIFY(page);
    QObject *controller = page->property("controller").value<QObject *>();
    QVERIFY(controller);
    QTRY_VERIFY_WITH_TIMEOUT(controller->property("hasModel").toBool(), 5000);
    auto *button = page->findChild<QObject *>(QStringLiteral("btn_61850_server_reportstates"));
    auto *dialog = page->findChild<QObject *>(QStringLiteral("dlg_61850_server_reportstates"));
    QVERIFY(button);
    QVERIFY(dialog);
    QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
    QTRY_VERIFY(dialog->property("visible").toBool());
    auto *model = controller->property("reportStateModel").value<QAbstractItemModel *>();
    QVERIFY(model);
    QCOMPARE(model->rowCount(), 0);
    auto *empty = page->findChild<QObject *>(QStringLiteral("lbl_61850_server_noreportsessions"));
    QVERIFY(empty);
    QVERIFY(empty->property("visible").toBool());
}

static QQuickItem *findVisualItem(QQuickItem *root, const QString &name)
{
    if (root->objectName() == name)
        return root;
    for (QQuickItem *child : root->childItems()) {
        if (QQuickItem *found = findVisualItem(child, name))
            return found;
    }
    return nullptr;
}

void Iec61850StandaloneFileTest::opensDocumentationFromEveryMode()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QFile file(directory.filePath(QStringLiteral("station.scd")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QVERIFY(file.write("<SCL><IED name=\"IED1\"><AccessPoint name=\"S1\"><Server><LDevice inst=\"LD0\"><LN lnClass=\"GGIO\" inst=\"1\" lnType=\"L\"/></LDevice></Server></AccessPoint></IED><DataTypeTemplates><LNodeType id=\"L\" lnClass=\"GGIO\"/></DataTypeTemplates></SCL>") > 0);
    file.close();
    QSettings().setValue(QStringLiteral("protocols/iec61850/server/lastModelPath"), file.fileName());

    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral("qrc:/qt/qml/PowerComm61850/Main.qml")));
    QScopedPointer<QObject> window(component.create());
    QVERIFY2(window, qPrintable(component.errorString()));
    auto *quickWindow = qobject_cast<QQuickWindow *>(window.data());
    QVERIFY(quickWindow);
    auto *button = window->findChild<QObject *>(QStringLiteral("btn_window_documentation"));
    auto *dialog = window->findChild<QObject *>(QStringLiteral("dlg_61850_documentation"));
    QVERIFY(button);
    QVERIFY(dialog);
    QTRY_VERIFY(window->property("modeSelectorVisible").toBool());

    // 启动选择页以及三种工作模式均使用同一个标题栏入口。
    const QStringList modes = {QString(), QStringLiteral("iec61850-client"),
                               QStringLiteral("iec61850-server"), QStringLiteral("iec61850-files")};
    for (const QString &mode : modes) {
        if (!mode.isEmpty()) {
            QVERIFY(QMetaObject::invokeMethod(window.data(), "activateMode", Q_ARG(QVariant, mode)));
            QCOMPARE(window->property("activeModeId").toString(), mode);
        }
        QTRY_VERIFY(button->property("visible").toBool());
        QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
        QTRY_VERIFY(dialog->property("visible").toBool());
        QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
        QTRY_VERIFY(!dialog->property("visible").toBool());
    }

    QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
    QTRY_VERIFY(dialog->property("visible").toBool());
    QQuickItem *reportDocument = nullptr;
    QTRY_VERIFY((reportDocument = findVisualItem(quickWindow->contentItem(),
                                                QStringLiteral("btn_61850_documentation_report"))));
    QVERIFY(QMetaObject::invokeMethod(reportDocument, "clicked"));
    QTRY_COMPARE(dialog->property("currentDocumentIndex").toInt(), 4);
    auto *search = dialog->findChild<QObject *>(QStringLiteral("le_61850_documentation_search"));
    auto *results = dialog->findChild<QObject *>(QStringLiteral("lsv_61850_documentation_searchresults"));
    QVERIFY(search);
    QVERIFY(results);
    QVERIFY(search->setProperty("text", QStringLiteral("装置品质")));
    QTRY_VERIFY(results->property("count").toInt() > 0);
    QQuickItem *firstResult = nullptr;
    QTRY_VERIFY((firstResult = findVisualItem(quickWindow->contentItem(),
                                              QStringLiteral("btn_61850_documentation_result_0"))));
    QVERIFY(QMetaObject::invokeMethod(firstResult, "clicked"));
    QTRY_COMPARE(dialog->property("currentDocumentIndex").toInt(), 2);
    QVERIFY(search->setProperty("text", QStringLiteral("TCP 和 MMS")));
    QTRY_COMPARE(results->property("count").toInt(), 1);
    QTRY_VERIFY((firstResult = findVisualItem(quickWindow->contentItem(),
                                              QStringLiteral("btn_61850_documentation_result_0"))));
    QVERIFY(QMetaObject::invokeMethod(firstResult, "clicked"));
    QTRY_COMPARE(dialog->property("currentDocumentIndex").toInt(), 1);
    QVERIFY(search->setProperty("text", QStringLiteral("已关联但没收到报告")));
    QTRY_COMPARE(results->property("count").toInt(), 1);
    QTRY_VERIFY((firstResult = findVisualItem(quickWindow->contentItem(),
                                              QStringLiteral("btn_61850_documentation_result_0"))));
    QVERIFY(QMetaObject::invokeMethod(firstResult, "clicked"));
    QTRY_COMPARE(dialog->property("currentDocumentIndex").toInt(), 4);
    QVERIFY(search->setProperty("text", QStringLiteral("no-such-document-61850")));
    QTRY_COMPARE(results->property("count").toInt(), 0);
    QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
    QTRY_VERIFY(!dialog->property("visible").toBool());
}

void Iec61850StandaloneFileTest::selectsServerPointsAndFiltersReportEvents()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QFile file(directory.filePath(QStringLiteral("station.scd")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    const QByteArray model = R"(<SCL><IED name="IED1"><AccessPoint name="S1"><Server><LDevice inst="LD0"><LN lnClass="GGIO" inst="1" lnType="L"/></LDevice></Server></AccessPoint></IED><DataTypeTemplates><LNodeType id="L" lnClass="GGIO"><DO name="Ind1" type="D"/><DO name="SPCSO1" type="C"/></LNodeType><DOType id="D" cdc="SPS"><DA name="stVal" bType="BOOLEAN" fc="ST"/></DOType><DOType id="C" cdc="SPC"><DA name="Oper" bType="Struct" type="O" fc="CO"/></DOType><DAType id="O"><BDA name="ctlVal" bType="BOOLEAN"/></DAType></DataTypeTemplates></SCL>)";
    QCOMPARE(file.write(model), model.size());
    file.close();
    QSettings().setValue(QStringLiteral("protocols/iec61850/server/lastModelPath"), file.fileName());
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral("qrc:/qt/qml/PowerComm61850/Main.qml")));
    QScopedPointer<QObject> window(component.create());
    QVERIFY2(window, qPrintable(component.errorString()));
    auto *quickWindow = qobject_cast<QQuickWindow *>(window.data());
    QVERIFY(quickWindow);
    QTRY_VERIFY(window->property("modeSelectorVisible").toBool());
    QVERIFY(QMetaObject::invokeMethod(window.data(), "activateMode",
                                      Q_ARG(QVariant, QStringLiteral("iec61850-server"))));
    auto *page = window->findChild<QObject *>(QStringLiteral("page_61850_server"));
    QVERIFY(page);
    QObject *controller = page->property("controller").value<QObject *>();
    QVERIFY(controller);
    QTRY_VERIFY_WITH_TIMEOUT(controller->property("hasModel").toBool(), 5000);
    QTRY_COMPARE(controller->property("visiblePointCount").toInt(), 1);
    QQuickItem *row = nullptr;
    QTRY_VERIFY((row = findVisualItem(quickWindow->contentItem(), QStringLiteral("row_61850_server_point_0"))));
    const QPoint point = row->mapToScene(QPointF(20, row->height() / 2)).toPoint();
    QTest::mouseClick(quickWindow, Qt::LeftButton, Qt::NoModifier, point);
    auto *reference = page->findChild<QObject *>(QStringLiteral("lbl_61850_server_pointreference"));
    QVERIFY(reference);
    QTRY_VERIFY(reference->property("text").toString().contains(QStringLiteral("Ind1")));
    QCOMPARE(page->property("editingPointIndex").toInt(), -1);
    QTest::mouseDClick(quickWindow, Qt::LeftButton, Qt::NoModifier, point);
    QTRY_COMPARE(page->property("editingPointIndex").toInt(), 0);
    auto *booleanEditor = findVisualItem(row, QStringLiteral("cmb_61850_server_booleanvalue"));
    QVERIFY(booleanEditor);
    QVERIFY(booleanEditor->setProperty("currentIndex", 1));
    QVERIFY(QMetaObject::invokeMethod(booleanEditor, "activated", Q_ARG(int, 1)));
    QCOMPARE(page->property("editingPointIndex").toInt(), -1);
    auto *pointModel = controller->property("pointModel").value<QAbstractItemModel *>();
    QVERIFY(pointModel);
    const auto roles = pointModel->roleNames();
    const auto index = pointModel->index(0, 0);
    QVERIFY(pointModel->data(index, roles.key("hasPreset")).toBool());
    QCOMPARE(pointModel->data(index, roles.key("presetValue")).toString(), QStringLiteral("true"));

    // 表头的每一列必须筛选对应的显示字段，包括服务端独有的访问点和类型。
    auto *header = page->findChild<QObject *>(QStringLiteral("header_61850_points"));
    QVERIFY(header);
    const QStringList labels = header->property("labels").toStringList();
    QCOMPARE(labels.mid(0, 5), QStringList({QStringLiteral("描述"), QStringLiteral("对象引用"),
        QStringLiteral("FC"), QStringLiteral("CDC"), QStringLiteral("当前值")}));
    const QList<QPair<int, QString>> columnFilters = {
        {2, QStringLiteral("ST")}, {3, QStringLiteral("SPS")},
        {4, QStringLiteral("true")}, {5, QStringLiteral("S1")},
        {6, QStringLiteral("BOOLEAN")}, {7, QStringLiteral("预设待应用")}
    };
    for (const auto &filter : columnFilters) {
        QVERIFY(QMetaObject::invokeMethod(header, "filterTextEdited",
                                         Q_ARG(int, filter.first), Q_ARG(QString, filter.second)));
        QCOMPARE(controller->property("visiblePointCount").toInt(), 1);
        QVERIFY(QMetaObject::invokeMethod(header, "filterTextEdited",
                                         Q_ARG(int, filter.first), Q_ARG(QString, QStringLiteral("no-match"))));
        QCOMPARE(controller->property("visiblePointCount").toInt(), 0);
        QVERIFY(QMetaObject::invokeMethod(header, "filterTextEdited",
                                         Q_ARG(int, filter.first), Q_ARG(QString, QString())));
        QCOMPARE(controller->property("visiblePointCount").toInt(), 1);
    }
    // 已启用值筛选时编辑预设，行必须立即按新显示值重新筛选。
    QVERIFY(QMetaObject::invokeMethod(header, "filterTextEdited",
                                     Q_ARG(int, 4), Q_ARG(QString, QStringLiteral("true"))));
    bool updated = false;
    QVERIFY(QMetaObject::invokeMethod(controller, "updatePoint", Q_RETURN_ARG(bool, updated),
                                      Q_ARG(int, 0), Q_ARG(QString, QStringLiteral("false"))));
    QVERIFY(updated);
    QTRY_COMPARE(controller->property("visiblePointCount").toInt(), 0);
    QVERIFY(QMetaObject::invokeMethod(header, "filterTextEdited",
                                     Q_ARG(int, 4), Q_ARG(QString, QStringLiteral("false"))));
    QTRY_COMPARE(controller->property("visiblePointCount").toInt(), 1);
    QVERIFY(QMetaObject::invokeMethod(header, "filterTextEdited",
                                     Q_ARG(int, 4), Q_ARG(QString, QString())));
    auto *pointList = page->findChild<QObject *>(QStringLiteral("lsv_61850_points"));
    QVERIFY(pointList);
    QVERIFY(QMetaObject::invokeMethod(pointList, "forceLayout"));
    QTRY_VERIFY((row = findVisualItem(quickWindow->contentItem(), QStringLiteral("row_61850_server_point_0"))));
    QVERIFY(row->isVisible());
    const QPoint refilteredPoint = row->mapToScene(QPointF(20, row->height() / 2)).toPoint();
    QTest::mouseClick(quickWindow, Qt::LeftButton, Qt::NoModifier, refilteredPoint);
    QTRY_VERIFY(reference->property("text").toString().contains(QStringLiteral("Ind1")));
    QTest::mouseDClick(quickWindow, Qt::LeftButton, Qt::NoModifier, refilteredPoint);
    QTRY_COMPARE(page->property("editingPointIndex").toInt(), 0);
    QVERIFY(QMetaObject::invokeMethod(controller, "setPointColumnFilter",
                                      Q_ARG(int, 0), Q_ARG(QString, QStringLiteral("missing"))));
    QTRY_COMPARE(controller->property("visiblePointCount").toInt(), 0);
    QCOMPARE(page->property("editingPointIndex").toInt(), -1);
    QVERIFY(!reference->property("text").toString().contains(QStringLiteral("Ind1")));
    QVERIFY(QMetaObject::invokeMethod(controller, "setPointColumnFilter",
                                      Q_ARG(int, 0), Q_ARG(QString, QString())));
    QVERIFY(controller->setProperty("category", 2));
    QTRY_COMPARE(controller->property("visiblePointCount").toInt(), 1);
    QTRY_VERIFY((row = findVisualItem(quickWindow->contentItem(), QStringLiteral("row_61850_server_point_0"))));
    const QPoint controlPoint = row->mapToScene(QPointF(20, row->height() / 2)).toPoint();
    QTest::mouseClick(quickWindow, Qt::LeftButton, Qt::NoModifier, controlPoint);
    QTRY_VERIFY(reference->property("text").toString().contains(QStringLiteral("SPCSO1")));
    QTest::mouseDClick(quickWindow, Qt::LeftButton, Qt::NoModifier, controlPoint);
    QCOMPARE(page->property("editingPointIndex").toInt(), -1);
    auto *detailsButton = page->findChild<QObject *>(QStringLiteral("btn_61850_server_pointdetails"));
    auto *detailsPanel = page->findChild<QObject *>(QStringLiteral("panel_61850_server_pointdetails"));
    QVERIFY(detailsButton);
    QVERIFY(detailsPanel);
    QVERIFY(QMetaObject::invokeMethod(detailsButton, "clicked"));
    QVERIFY(!detailsPanel->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(detailsButton, "clicked"));
    QVERIFY(detailsPanel->property("visible").toBool());
    auto *reportButton = page->findChild<QObject *>(QStringLiteral("btn_61850_server_reportevents"));
    QVERIFY(reportButton);
    QObject *log = controller->property("logController").value<QObject *>();
    QVERIFY(log);
    QVERIFY(log->setProperty("eventSearchText", QStringLiteral("stale filter")));
    QVERIFY(log->setProperty("eventAnomaliesOnly", true));
    QVERIFY(QMetaObject::invokeMethod(reportButton, "clicked"));
    QCOMPARE(log->property("eventCategoryFilter").toString(), QStringLiteral("report"));
    QVERIFY(log->property("eventSearchText").toString().isEmpty());
    QVERIFY(!log->property("eventAnomaliesOnly").toBool());
}

void Iec61850StandaloneFileTest::restoresServerModelAfterEnteringServerMode()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QFile file(directory.filePath(QStringLiteral("station.scd")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QVERIFY(file.write("<SCL><IED name=\"IED1\"><AccessPoint name=\"S1\"><Server><LDevice inst=\"LD0\"><LN lnClass=\"GGIO\" inst=\"1\" lnType=\"L\"/></LDevice></Server></AccessPoint></IED><DataTypeTemplates><LNodeType id=\"L\" lnClass=\"GGIO\"/></DataTypeTemplates></SCL>") > 0);
    file.close();
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral("qrc:/qt/qml/PowerComm61850/Main.qml")));
    {
        QScopedPointer<QObject> window(component.create());
        QVERIFY2(window, qPrintable(component.errorString()));
        auto *page = window->findChild<QObject *>(QStringLiteral("page_61850_server"));
        auto *dialog = window->findChild<QObject *>(QStringLiteral("dlg_61850_server_model"));
        QVERIFY(page);
        QVERIFY(dialog);
        QTRY_VERIFY(window->property("modeSelectorVisible").toBool());
        QVERIFY(!page->property("modelStartupHandled").toBool());
        QVERIFY(!dialog->property("visible").toBool());
        QVERIFY(QMetaObject::invokeMethod(window.data(), "activateMode",
                                          Q_ARG(QVariant, QStringLiteral("iec61850-server"))));
        QTRY_VERIFY(page->property("modelStartupHandled").toBool());
        QTRY_VERIFY(dialog->property("visible").toBool());
        QVERIFY(dialog->setProperty("visible", false));
        QObject *controller = page->property("controller").value<QObject *>();
        QVERIFY(controller);
        QVERIFY(QMetaObject::invokeMethod(controller, "openModel",
                                          Q_ARG(QUrl, QUrl::fromLocalFile(file.fileName()))));
        QTRY_VERIFY_WITH_TIMEOUT(controller->property("hasModel").toBool(), 5000);
        QTRY_VERIFY(!controller->property("loading").toBool());
        QVERIFY(!controller->property("running").toBool());
    }
    {
        QScopedPointer<QObject> window(component.create());
        QVERIFY2(window, qPrintable(component.errorString()));
        auto *page = window->findChild<QObject *>(QStringLiteral("page_61850_server"));
        QVERIFY(page);
        QObject *controller = page->property("controller").value<QObject *>();
        QVERIFY(controller);
        QTRY_VERIFY(window->property("modeSelectorVisible").toBool());
        QVERIFY(!controller->property("hasModel").toBool());
        QVERIFY(QMetaObject::invokeMethod(window.data(), "activateMode",
                                          Q_ARG(QVariant, QStringLiteral("iec61850-server"))));
        QTRY_VERIFY_WITH_TIMEOUT(controller->property("hasModel").toBool(), 5000);
        QTRY_VERIFY(!controller->property("loading").toBool());
        QCOMPARE(controller->property("fileName").toString(), QStringLiteral("station.scd"));
        QVERIFY(!controller->property("running").toBool());
    }
    QVERIFY(QFile::remove(file.fileName()));
    {
        QScopedPointer<QObject> window(component.create());
        QVERIFY2(window, qPrintable(component.errorString()));
        auto *page = window->findChild<QObject *>(QStringLiteral("page_61850_server"));
        QVERIFY(page);
        QObject *controller = page->property("controller").value<QObject *>();
        auto *reselect = page->findChild<QObject *>(QStringLiteral("btn_61850_server_reselectmodel"));
        auto *dialog = window->findChild<QObject *>(QStringLiteral("dlg_61850_server_model"));
        QVERIFY(controller);
        QVERIFY(reselect);
        QVERIFY(dialog);
        QTRY_VERIFY(window->property("modeSelectorVisible").toBool());
        QVERIFY(QMetaObject::invokeMethod(window.data(), "activateMode",
                                          Q_ARG(QVariant, QStringLiteral("iec61850-server"))));
        QTRY_VERIFY_WITH_TIMEOUT(!controller->property("errorText").toString().isEmpty(), 5000);
        QTRY_VERIFY(!controller->property("loading").toBool());
        QVERIFY(!controller->property("hasModel").toBool());
        QVERIFY(reselect->property("visible").toBool());
        QVERIFY(!dialog->property("visible").toBool());
        QVERIFY(QMetaObject::invokeMethod(reselect, "clicked"));
        QTRY_VERIFY(dialog->property("visible").toBool());
    }
}

void Iec61850StandaloneFileTest::serverWorkspaceRevealsOffscreenKeyboardFocus()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/IEC61850/Iec61850ServerPage.qml")));
    QScopedPointer<QObject> page(component.createWithInitialProperties({
        {QStringLiteral("modelStartupHandled"), true}}));
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(page.data());
    QVERIFY(item);
    QQuickWindow window;
    window.resize(640, 400);
    item->setParentItem(window.contentItem());
    item->setSize(window.size());
    window.show();
    window.requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    auto *viewport = item->findChild<QQuickItem *>("scv_61850_server_workspace");
    auto *port = item->findChild<QQuickItem *>("le_61850_listenport");
    QVERIFY(viewport && port);
    QTRY_VERIFY(viewport->property("contentWidth").toReal() > viewport->width());
    QTRY_VERIFY(port->mapToScene(QPointF(port->width(), 0)).x() > window.width());
    port->forceActiveFocus(Qt::TabFocusReason);
    QTRY_VERIFY(viewport->property("contentX").toReal() > 0);
    QTRY_VERIFY(port->mapToScene(QPointF(port->width(), 0)).x() <= window.width());
    QVERIFY(!item->property("controller").value<QObject *>()->property("running").toBool());
    window.resize(1440, 900);
    item->setSize(window.size());
    QTRY_COMPARE(viewport->property("contentWidth").toReal(), viewport->width());
    QTRY_COMPARE(viewport->property("contentHeight").toReal(), viewport->height());
    item->setParentItem(nullptr);
}

void Iec61850StandaloneFileTest::opensFilesFromStartupMode()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QByteArray scl = R"(<SCL><IED name="IED1"><AccessPoint name="S1"><Server><LDevice inst="LD0"><LN lnClass="CSWI" inst="1" lnType="L"/></LDevice></Server></AccessPoint></IED><DataTypeTemplates><LNodeType id="L" lnClass="CSWI"><DO name="Pos" type="D"/></LNodeType><DOType id="D" cdc="SPC"><DA name="stVal" bType="BOOLEAN" fc="ST"/></DOType></DataTypeTemplates></SCL>)";
    for (const QString &name : {QStringLiteral("station.scd"), QStringLiteral("station.cid")}) {
        QFile file(directory.filePath(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(scl), scl.size());
    }
    QFile invalid(directory.filePath(QStringLiteral("broken.cid")));
    QVERIFY(invalid.open(QIODevice::WriteOnly));
    QVERIFY(invalid.write("<SCL><IED>") > 0);
    invalid.close();

    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral("qrc:/qt/qml/PowerComm61850/Main.qml")));
    QScopedPointer<QObject> window(component.create());
    QVERIFY2(window, qPrintable(component.errorString()));
    QTRY_VERIFY(window->property("modeSelectorVisible").toBool());
    auto *quickWindow = qobject_cast<QQuickWindow *>(window.get());
    QVERIFY(quickWindow);
    QQuickItem *modeCard = nullptr;
    QTRY_VERIFY((modeCard = findVisualItem(quickWindow->contentItem(),
                                           QStringLiteral("btn_mode_iec61850-files"))));
    QVERIFY(modeCard->isVisible());
    QVERIFY(QMetaObject::invokeMethod(window.get(), "activateMode",
                                      Q_ARG(QVariant, QStringLiteral("iec61850-files"))));
    QCOMPARE(window->property("activeModeId").toString(), QStringLiteral("iec61850-files"));
    auto *workspace = window->findChild<QQuickItem *>(QStringLiteral("page_fileanalysis_workspace"));
    QVERIFY(workspace);
    QTRY_VERIFY(workspace->isVisible());
    QVERIFY(workspace->findChild<QObject *>(QStringLiteral("btn_fileanalysis_open")));

    for (const QString &name : {QStringLiteral("station.scd"), QStringLiteral("station.cid")}) {
        QVERIFY(QMetaObject::invokeMethod(workspace, "openFileInTab",
            Q_ARG(QVariant, QUrl::fromLocalFile(directory.filePath(name)))));
        QObject *document = workspace->property("activeDocument").value<QObject *>();
        QVERIFY(document);
        QTRY_VERIFY_WITH_TIMEOUT(document->property("hasDocument").toBool(), 5000);
        QCOMPARE(document->property("fileName").toString(), name);
    }
    QCOMPARE(workspace->property("tabCount").toInt(), 2);
    QVERIFY(QMetaObject::invokeMethod(workspace, "openFileInTab",
        Q_ARG(QVariant, QUrl::fromLocalFile(invalid.fileName()))));
    QObject *document = workspace->property("activeDocument").value<QObject *>();
    QVERIFY(document);
    QObject *controller = document->property("activeController").value<QObject *>();
    QVERIFY(controller);
    QTRY_VERIFY_WITH_TIMEOUT(!controller->property("errorMessage").toString().isEmpty(), 5000);
    QVERIFY(!document->property("hasDocument").toBool());
    QVERIFY(document->property("loadFailed").toBool());
    auto *title = document->findChild<QObject *>("lbl_fileanalysis_placeholder_title");
    QVERIFY(title);
    QVERIFY(title->property("text").toString().contains(QStringLiteral("broken.cid")));
    QVERIFY(QMetaObject::invokeMethod(window.get(), "activateMode",
                                      Q_ARG(QVariant, QStringLiteral("iec61850-client"))));
    QTRY_VERIFY(!workspace->isVisible());
    QVERIFY(QMetaObject::invokeMethod(window.get(), "activateMode",
                                      Q_ARG(QVariant, QStringLiteral("iec61850-files"))));
    QTRY_VERIFY(workspace->isVisible());
    QCOMPARE(workspace->property("tabCount").toInt(), 3);
    QVERIFY(QMetaObject::invokeMethod(workspace, "closeTab", Q_ARG(QVariant, 2)));
    QCOMPARE(workspace->property("tabCount").toInt(), 2);
    auto *previous = workspace->property("activeDocument").value<QObject *>();
    QVERIFY(previous && previous->property("hasDocument").toBool());
    QCOMPARE(previous->property("fileName").toString(), QStringLiteral("station.cid"));
}

QTEST_MAIN(Iec61850StandaloneFileTest)
#include "tstiec61850standalonefile.moc"
