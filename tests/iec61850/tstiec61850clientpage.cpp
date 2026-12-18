#include "iec61850clientcontroller.h"
#include "iec61850clientsessionmanager.h"

#include <QFile>
#include <QJSValue>
#include <QQmlComponent>
#include <QQuickItem>
#include <QQuickWindow>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QSettings>
#include <QTemporaryDir>
#include <QTcpServer>
#include <QtTest>

static QQuickItem *findVisualItem(QQuickItem *parent, const QString &objectName)
{
    if (!parent)
        return nullptr;
    if (parent->objectName() == objectName)
        return parent;
    for (QQuickItem *child : parent->childItems()) {
        if (auto *match = findVisualItem(child, objectName))
            return match;
    }
    return nullptr;
}

class Iec61850ClientPageTest : public QObject
{
    Q_OBJECT

private slots:
    void refreshesPreviewWhenCategoryAndModelChange();
    void pickerFiltersTargetsAndColumnFilterIsDebounced();
    void clearsPointSelectionWhenFilterChanges();
    void keepsSearchAccessibleWhenOptionsShrink();
    void clearsReportSelectionWhenFiltered();
    void keepsBatchReportSelectionAcrossFilterAndTabs();
    void narrowViewportKeepsReportNavigationReachable_data();
    void narrowViewportKeepsReportNavigationReachable();
    void exposesDiagnosticsAndExportActions();
    void switchesConcurrentIedSessions();
    void followsReceivedVisiblePoints();
};

void Iec61850ClientPageTest::followsReceivedVisiblePoints()
{
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC61850/Iec61850ClientPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(page.data());
    QVERIFY(item);
    QQuickWindow window;
    window.resize(1120, 720);
    item->setParentItem(window.contentItem());
    item->setSize(window.size());
    window.show();
    auto *controller = page->findChild<Iec61850ClientController *>();
    QVERIFY(controller);
    auto *proxy = qobject_cast<Iec61850PointFilterModel *>(controller->pointModel());
    QVERIFY(proxy);
    auto *points = qobject_cast<Iec61850PointModel *>(proxy->sourceModel());
    QVERIFY(points);
    QVector<Iec61850PointRow> rows;
    for (int i = 0; i < 50; ++i) {
        Iec61850PointRow row;
        row.name = QStringLiteral("Signal%1").arg(i);
        row.reference = QStringLiteral("D/Signal%1").arg(i);
        row.domain = QStringLiteral("D");
        rows.append(row);
    }
    Iec61850PointRow telemetry;
    telemetry.name = QStringLiteral("Telemetry");
    telemetry.reference = QStringLiteral("D/Telemetry");
    telemetry.domain = QStringLiteral("D");
    telemetry.category = Iec61850PointRow::Telemetry;
    rows.append(telemetry);
    points->setRows(rows);
    auto *list = page->findChild<QObject *>(QStringLiteral("lsv_61850_client_signal"));
    QVERIFY(list);
    const auto now = QDateTime::currentDateTimeUtc();
    points->setValueAtRow(40, 1, now);
    QTRY_COMPARE(page->property("selectedDataIndex").toInt(), 40);
    QTRY_VERIFY(list->property("contentY").toDouble() > 0);
    QCOMPARE(proxy->index(40, 0).data(Iec61850PointModel::ValueRole).toString(), QStringLiteral("true"));
    QCOMPARE(controller->pointDetails(40).value(QStringLiteral("value")).toString(), QStringLiteral("true"));
    points->setValueAtRow(40, 0, now);
    QCOMPARE(proxy->index(40, 0).data(Iec61850PointModel::ValueRole).toString(), QStringLiteral("false"));
    QCOMPARE(controller->pointDetails(40).value(QStringLiteral("previousValue")).toString(), QStringLiteral("true"));
    points->setValueAtRow(40, 2, now);
    QCOMPARE(proxy->index(40, 0).data(Iec61850PointModel::ValueRole).toString(), QStringLiteral("2"));
    points->setReadFailed({}, QStringLiteral("D"), QStringLiteral("D/Signal1"));
    QCOMPARE(page->property("selectedDataIndex").toInt(), 40);
    PowerComm::Iec61850::Quality quality;
    points->setDeviceMetadataAtRow(1, quality, std::nullopt);
    QCOMPARE(page->property("selectedDataIndex").toInt(), 40);
    points->setValueAtRow(50, 1, now);
    QCOMPARE(page->property("selectedDataIndex").toInt(), 40);
    controller->setPointColumnFilter(0, QStringLiteral("Signal1"));
    QTRY_COMPARE(page->property("selectedDataIndex").toInt(), -1);
    points->setValueAtRow(40, 1, now);
    QCOMPARE(page->property("selectedDataIndex").toInt(), -1);
    controller->setPointColumnFilter(0, QString());
    controller->setCategory(Iec61850PointRow::Telemetry);
    QCOMPARE(proxy->index(0, 0).data(Iec61850PointModel::ValueRole).toString(), QStringLiteral("1"));
    points->setValueAtRow(50, 0, now);
    QTRY_COMPARE(page->property("selectedDataIndex").toInt(), 0);
    QCOMPARE(proxy->index(0, 0).data(Iec61850PointModel::ValueRole).toString(), QStringLiteral("0"));
    item->setParentItem(nullptr);
}

void Iec61850ClientPageTest::refreshesPreviewWhenCategoryAndModelChange()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, directory.path());
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC61850/Iec61850ClientPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *controller = page->findChild<Iec61850ClientController *>();
    QVERIFY(controller);
    const QByteArray model = R"(<SCL><IED name="IED1"><AccessPoint name="S1"><Server><LDevice inst="LD0"><LN lnClass="CSWI" inst="1" lnType="L"/></LDevice></Server></AccessPoint></IED><DataTypeTemplates><LNodeType id="L" lnClass="CSWI"><DO name="Pos" type="D"/></LNodeType><DOType id="D" cdc="SPC"><DA name="Oper" bType="Struct" type="O" fc="CO"/></DOType><DAType id="O"><BDA name="ctlVal" bType="BOOLEAN"/></DAType></DataTypeTemplates></SCL>)";
    const auto load = [&](const QByteArray &contents) {
        QFile file(directory.filePath(QStringLiteral("model.scd")));
        if (!file.open(QIODevice::WriteOnly) || file.write(contents) != contents.size())
            return false;
        file.close();
        controller->openModel(QUrl::fromLocalFile(file.fileName()));
        return true;
    };
    const auto pageMap = [&](const char *property) {
        const QVariant value = page->property(property);
        return value.metaType().id() == qMetaTypeId<QJSValue>()
            ? value.value<QJSValue>().toVariant().toMap() : value.toMap();
    };
    QVERIFY(load(model));
    QTRY_VERIFY(!controller->loading());
    controller->setCategory(Iec61850PointRow::TeleControl);
    QTRY_VERIFY(pageMap("controlPreview").value(QStringLiteral("valid")).toBool());
    QCOMPARE(pageMap("controlPreview").value(QStringLiteral("domain")).toString(),
             QStringLiteral("IED1LD0"));

    // 点值通知刷新详情，但不能让持续更新的值使遥控确认失效。
    const QVariantMap previewBeforeValue = pageMap("controlPreview");
    auto *proxy = qobject_cast<Iec61850PointFilterModel *>(controller->pointModel());
    QVERIFY(proxy);
    auto *points = qobject_cast<Iec61850PointModel *>(proxy->sourceModel());
    QVERIFY(points);
    const auto *point = points->row(proxy->mapToSource(proxy->index(0, 0)).row());
    QVERIFY(point);
    points->setValue(point->accessPoint, point->domain, point->reference, true,
                     QDateTime::currentDateTimeUtc());
    QCOMPARE(controller->pointDetails(0).value(QStringLiteral("value")).toString(),
             QStringLiteral("true"));
    controller->pointsChanged();
    QTRY_COMPARE(pageMap("selectedPointDetails").value(QStringLiteral("value")).toString(),
                 QStringLiteral("true"));
    QCOMPARE(pageMap("controlPreview"), previewBeforeValue);

    QVERIFY(load(QByteArray(model).replace("IED1", "IED2")));
    QTRY_VERIFY(!controller->loading());
    QTRY_COMPARE(pageMap("controlPreview").value(QStringLiteral("domain")).toString(),
                 QStringLiteral("IED2LD0"));
    controller->setCategory(Iec61850PointRow::Telemetry);
    QTRY_VERIFY(!pageMap("controlPreview").value(QStringLiteral("valid")).toBool());
}

void Iec61850ClientPageTest::pickerFiltersTargetsAndColumnFilterIsDebounced()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, directory.path());
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC61850/Iec61850ClientPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *controller = page->findChild<Iec61850ClientController *>();
    QVERIFY(controller);
    auto *pageItem = qobject_cast<QQuickItem *>(page.data());
    QVERIFY(pageItem);
    // 用最小窗口尺寸验证工具条不溢出（长文件名不再进入按钮文本）。
    pageItem->setWidth(1120);
    pageItem->setHeight(720);
    QTest::qWait(50);

    // 三个遥控点：用于验证目标选择器的搜索与下标映射。
    const QByteArray model = R"(<SCL><IED name="IED1"><AccessPoint name="S1"><Server><LDevice inst="LD0"><LN lnClass="CSWI" inst="1" lnType="L"/></LDevice></Server></AccessPoint></IED><DataTypeTemplates><LNodeType id="L" lnClass="CSWI"><DO name="Pos1" type="D"/><DO name="Pos2" type="D"/><DO name="Pos3" type="D"/><DO name="Set" type="A"/></LNodeType><DOType id="D" cdc="SPC"><DA name="Oper" bType="Struct" type="O" fc="CO"/></DOType><DOType id="A" cdc="APC"><DA name="setVal" bType="FLOAT32" fc="SP"/></DOType><DAType id="O"><BDA name="ctlVal" bType="BOOLEAN"/></DAType></DataTypeTemplates></SCL>)";
    QFile file(directory.filePath(QStringLiteral("model.scd")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(model), model.size());
    file.close();
    controller->openModel(QUrl::fromLocalFile(file.fileName()));
    QTRY_VERIFY(!controller->loading());
    controller->setPointColumnFilter(1, QStringLiteral("no-such-point"));
    controller->setCategory(Iec61850PointRow::TeleControl);
    QTRY_COMPARE(controller->visiblePointCount(), 3);
    controller->setCategory(Iec61850PointRow::TeleSignal);
    QCOMPARE(controller->visiblePointCount(), 0);
    controller->setCategory(Iec61850PointRow::TeleControl);
    QTRY_COMPARE(controller->visiblePointCount(), 3);
    controller->setPointColumnFilter(1, QString());

    auto *picker = page->findChild<QObject *>(QStringLiteral("picker_61850_control_target"));
    QVERIFY(picker);
    QTRY_COMPARE(picker->property("optionCount").toInt(), 3);
    QVERIFY(QMetaObject::invokeMethod(picker, "setSearchText",
                                      Q_ARG(QVariant, QStringLiteral("Pos2"))));
    QTRY_COMPARE(picker->property("optionCount").toInt(), 1);
    // 过滤后仍要回写被过滤前在可见点表中的行下标（Pos2 排第二）。
    QCOMPARE(picker->property("selectedIndex").toInt(), 1);
    QTRY_COMPARE(page->property("selectedDataIndex").toInt(), 1);

    // 无匹配结果必须清除实际操作目标，不能保留上一个选择。
    QVERIFY(QMetaObject::invokeMethod(picker, "setSearchText",
                                      Q_ARG(QVariant, QStringLiteral("no such target"))));
    QTRY_COMPARE(picker->property("optionCount").toInt(), 0);
    QTRY_COMPARE(page->property("selectedDataIndex").toInt(), -1);
    auto *operate = page->findChild<QQuickItem *>(QStringLiteral("btn_61850_client_operate"));
    QVERIFY(operate);
    QVERIFY(!operate->isEnabled());

    // 两个选择器的搜索互不覆盖，切换后仅活动页面可以改变目标。
    controller->setCategory(Iec61850PointRow::TeleAdjust);
    auto *adjust = page->findChild<QObject *>(QStringLiteral("picker_61850_adjust_target"));
    QVERIFY(adjust);
    QTRY_COMPARE(adjust->property("optionCount").toInt(), 1);
    QTRY_COMPARE(page->property("selectedDataIndex").toInt(), 0);
    QVERIFY(QMetaObject::invokeMethod(adjust, "setSearchText",
                                      Q_ARG(QVariant, QStringLiteral("missing"))));
    QTRY_COMPARE(page->property("selectedDataIndex").toInt(), -1);
    auto *write = page->findChild<QQuickItem *>(QStringLiteral("btn_61850_client_adjust"));
    QVERIFY(write);
    QVERIFY(!write->isEnabled());
    controller->setCategory(Iec61850PointRow::TeleControl);
    QTRY_COMPARE(picker->property("optionCount").toInt(), 0);
    QTRY_COMPARE(page->property("selectedDataIndex").toInt(), -1);
    QVERIFY(QMetaObject::invokeMethod(picker, "setSearchText",
                                      Q_ARG(QVariant, QStringLiteral("Pos2"))));
    QTRY_COMPARE(page->property("selectedDataIndex").toInt(), 1);

    // 列过滤防抖：连续输入只提交最后一次，且延迟提交。
    auto *header = page->findChild<QObject *>(QStringLiteral("header_61850_client_points"));
    QVERIFY(header);
    QSignalSpy filterSpy(header, SIGNAL(filterTextEdited(int, QString)));
    QVERIFY(QMetaObject::invokeMethod(header, "queueFilter",
                                      Q_ARG(QVariant, 1), Q_ARG(QVariant, QStringLiteral("P"))));
    QVERIFY(QMetaObject::invokeMethod(header, "queueFilter",
                                      Q_ARG(QVariant, 1), Q_ARG(QVariant, QStringLiteral("Pos2"))));
    QCOMPARE(filterSpy.count(), 0);
    QTRY_COMPARE(filterSpy.count(), 1);
    QCOMPARE(filterSpy.at(0).at(0).toInt(), 1);
    QCOMPARE(filterSpy.at(0).at(1).toString(), QStringLiteral("Pos2"));

    // 最小宽度下“连接 IED”必须仍在页面内，不能被工具条挤出可视区。
    auto *connectButton =
        page->findChild<QQuickItem *>(QStringLiteral("btn_61850_client_connect"));
    QVERIFY(connectButton);
    const QRectF buttonRect = connectButton->mapRectToItem(
        pageItem, QRectF(0, 0, connectButton->width(), connectButton->height()));
    QVERIFY2(buttonRect.right() <= pageItem->width() + 1,
             qPrintable(QStringLiteral("连接按钮右边界 %1 超出页面 %2")
                            .arg(buttonRect.right()).arg(pageItem->width())));
}

void Iec61850ClientPageTest::clearsPointSelectionWhenFilterChanges()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC61850/Iec61850ClientPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *controller = page->findChild<Iec61850ClientController *>();
    QVERIFY(controller);
    const QByteArray model = R"(<SCL><IED name="IED1"><AccessPoint name="S1"><Server><LDevice inst="LD0"><LN lnClass="GGIO" inst="1" lnType="L"/></LDevice></Server></AccessPoint></IED><DataTypeTemplates><LNodeType id="L" lnClass="GGIO"><DO name="Ind1" type="D"/><DO name="Ind2" type="D"/><DO name="Pos" type="C"/></LNodeType><DOType id="D" cdc="SPS"><DA name="stVal" bType="BOOLEAN" fc="ST"/></DOType><DOType id="C" cdc="SPC"><DA name="Oper" bType="Struct" type="O" fc="CO"/></DOType><DAType id="O"><BDA name="ctlVal" bType="BOOLEAN"/></DAType></DataTypeTemplates></SCL>)";
    QFile file(directory.filePath(QStringLiteral("model.scd")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(model), model.size());
    file.close();
    controller->openModel(QUrl::fromLocalFile(file.fileName()));
    QTRY_VERIFY(!controller->loading());
    QTRY_COMPARE(controller->visiblePointCount(), 2);
    QVERIFY(page->setProperty("selectedDataIndex", 1));
    controller->setPointColumnFilter(1, QStringLiteral("Ind1"));
    QTRY_COMPARE(controller->visiblePointCount(), 1);
    QCOMPARE(page->property("selectedDataIndex").toInt(), -1);
    QVERIFY(controller->pointDetails(-1).isEmpty());
    QVERIFY(page->setProperty("selectedDataIndex", 0));
    QVERIFY(controller->pointDetails(0).value(QStringLiteral("reference")).toString()
                .contains(QStringLiteral("Ind1")));
    controller->setCategory(Iec61850PointRow::TeleControl);
    QTRY_COMPARE(controller->visiblePointCount(), 1);
    controller->setCategory(Iec61850PointRow::TeleSignal);
    QTRY_COMPARE(controller->visiblePointCount(), 1);
    QVERIFY(controller->pointDetails(0).value(QStringLiteral("reference")).toString()
                .contains(QStringLiteral("Ind1")));
    controller->setPointColumnFilter(1, QStringLiteral("no-such-point"));
    QTRY_COMPARE(controller->visiblePointCount(), 0);
    QCOMPARE(page->property("selectedDataIndex").toInt(), -1);
}

void Iec61850ClientPageTest::keepsSearchAccessibleWhenOptionsShrink()
{
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC61850/Iec61850PointPicker.qml")));
    QStringList options;
    for (int i = 0; i < 31; ++i)
        options.append(QStringLiteral("Point%1").arg(i));
    QScopedPointer<QObject> picker(component.createWithInitialProperties(
        {{QStringLiteral("optionLabels"), options}}));
    QVERIFY2(picker, qPrintable(component.errorString()));
    QVERIFY(picker->property("searchVisible").toBool());
    QVERIFY(QMetaObject::invokeMethod(picker.get(), "setSearchText",
                                      Q_ARG(QVariant, QStringLiteral("Point30"))));
    QCOMPARE(picker->property("optionCount").toInt(), 1);
    QVERIFY(picker->setProperty("optionLabels", QStringList{QStringLiteral("Other")}));
    QCOMPARE(picker->property("optionCount").toInt(), 0);
    QVERIFY(picker->property("searchVisible").toBool());
    QVERIFY(QMetaObject::invokeMethod(picker.get(), "setSearchText", Q_ARG(QVariant, QString())));
    QCOMPARE(picker->property("optionCount").toInt(), 1);
    QVERIFY(!picker->property("searchVisible").toBool());
}

void Iec61850ClientPageTest::clearsReportSelectionWhenFiltered()
{
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC61850/Iec61850ClientPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *controller = page->findChild<Iec61850ClientController *>();
    QVERIFY(controller);
    auto *proxy = qobject_cast<QSortFilterProxyModel *>(controller->reportModel());
    QVERIFY(proxy);
    auto *reports = qobject_cast<Iec61850ClientReportModel *>(proxy->sourceModel());
    QVERIFY(reports);
    Iec61850ClientReportRow first;
    first.reference = first.displayReference = QStringLiteral("first");
    Iec61850ClientReportRow second;
    second.reference = second.displayReference = QStringLiteral("second");
    reports->setRows({first, second});
    QCOMPARE(proxy->rowCount(), 2);
    QVERIFY(page->setProperty("selectedReportIndex", 0));
    controller->setReportSearchText(QStringLiteral("second"));
    QCOMPARE(proxy->rowCount(), 1);
    QCOMPARE(page->property("selectedReportIndex").toInt(), -1);
    QVERIFY(page->setProperty("selectedReportIndex", 0));
    controller->setReportSearchText(QString());
    QCOMPARE(proxy->rowCount(), 2);
    QCOMPARE(page->property("selectedReportIndex").toInt(), -1);

    auto *adjust = page->findChild<QObject *>(QStringLiteral("le_61850_client_adjustvalue"));
    QVERIFY(adjust);
    QVERIFY(adjust->setProperty("text", QStringLiteral("0.000000001")));
    QVERIFY(adjust->property("acceptableInput").toBool());
    QVERIFY(adjust->setProperty("text", QStringLiteral("1e-20")));
    QVERIFY(adjust->property("acceptableInput").toBool());
}

void Iec61850ClientPageTest::keepsBatchReportSelectionAcrossFilterAndTabs()
{
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC61850/Iec61850ClientPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(page.data());
    QVERIFY(item);
    QQuickWindow window;
    window.resize(1120, 720);
    item->setParentItem(window.contentItem());
    item->setSize(window.size());
    window.show();
    auto *controller = page->findChild<Iec61850ClientController *>();
    QVERIFY(controller);
    auto *proxy = qobject_cast<QSortFilterProxyModel *>(controller->reportModel());
    auto *reports = proxy ? qobject_cast<Iec61850ClientReportModel *>(proxy->sourceModel()) : nullptr;
    QVERIFY(reports);
    Iec61850ClientReportRow first;
    first.domain = QStringLiteral("D");
    first.controllable = true;
    first.reference = first.displayReference = QStringLiteral("first");
    Iec61850ClientReportRow second;
    second.domain = QStringLiteral("D");
    second.controllable = true;
    second.reference = second.displayReference = QStringLiteral("second");
    reports->setRows({first, second});
    QVERIFY(QMetaObject::invokeMethod(controller, "reportsChanged"));
    QVERIFY(page->setProperty("reportsVisible", true));
    QQuickItem *rowCheckbox = nullptr;
    QTRY_VERIFY((rowCheckbox = findVisualItem(item, QStringLiteral("chk_61850_client_reportselection"))));
    auto *reportList = page->findChild<QQuickItem *>(QStringLiteral("lsv_61850_client_reports"));
    QVERIFY(reportList);
    QTRY_VERIFY(reportList->height() >= rowCheckbox->height());
    const QPoint checkboxPosition = rowCheckbox->mapToScene(
        QPointF(rowCheckbox->width() / 2, rowCheckbox->height() / 2)).toPoint();
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, checkboxPosition);
    QTRY_COMPARE(controller->selectedReportCount(), 1);
    auto *selectAll = page->findChild<QQuickItem *>(QStringLiteral("chk_61850_client_selectvisiblereports"));
    auto *tabs = page->findChild<QObject *>(QStringLiteral("tab_61850_client_reports"));
    auto *restore = page->findChild<QObject *>(QStringLiteral("chk_61850_client_reportrestore"));
    QVERIFY(selectAll);
    QVERIFY(tabs);
    QVERIFY(restore);
    QVERIFY(!restore->property("checked").toBool());
    QCOMPARE(selectAll->property("checkState").toInt(), int(Qt::PartiallyChecked));
    const QPoint selectAllPosition = selectAll->mapToScene(
        QPointF(selectAll->width() / 2, selectAll->height() / 2)).toPoint();
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, selectAllPosition);
    QTRY_COMPARE(controller->selectedReportCount(), 2);
    QCOMPARE(selectAll->property("checkState").toInt(), int(Qt::Checked));
    controller->setReportSearchText(QStringLiteral("second"));
    QVERIFY(tabs->setProperty("currentIndex", 1));
    QVERIFY(tabs->setProperty("currentIndex", 0));
    QCOMPARE(controller->selectedReportCount(), 2);
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, selectAllPosition);
    QTRY_COMPARE(controller->selectedReportCount(), 1);
    QCOMPARE(selectAll->property("checkState").toInt(), int(Qt::Unchecked));
    controller->setReportSearchText(QString());
    QCOMPARE(selectAll->property("checkState").toInt(), int(Qt::PartiallyChecked));
    QVERIFY(proxy->index(0, 0).data(Iec61850ClientReportModel::SelectedRole).toBool());
    QVERIFY(!proxy->index(1, 0).data(Iec61850ClientReportModel::SelectedRole).toBool());
    item->setParentItem(nullptr);
}

void Iec61850ClientPageTest::narrowViewportKeepsReportNavigationReachable_data()
{
    QTest::addColumn<QSize>("viewport");
    QTest::newRow("desktop-minimum") << QSize(1120, 720);
    QTest::newRow("small-logical-screen") << QSize(640, 354);
}

void Iec61850ClientPageTest::narrowViewportKeepsReportNavigationReachable()
{
    QFETCH(QSize, viewport);
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC61850/Iec61850ClientPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(page.data());
    QVERIFY(item);
    QQuickWindow window;
    window.resize(viewport);
    item->setParentItem(window.contentItem());
    item->setSize(viewport);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const auto find = [&](const char *name) { return findVisualItem(item, QString::fromLatin1(name)); };
    const auto bounds = [](QQuickItem *control) {
        return QRectF(control->mapToScene(QPointF{}), control->size());
    };
    const auto inside = [&](QQuickItem *control) {
        return control && control->isVisible() && bounds(control).width() > 0 &&
            QRectF(QPointF(), QSizeF(viewport)).contains(bounds(control));
    };
    const auto click = [&](QQuickItem *control) {
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, bounds(control).center().toPoint());
    };

    auto *title = find("lbl_61850_client_data_title");
    auto *report = find("btn_61850_client_reports");
    auto *category = find("cmb_61850_client_category_compact");
    QVERIFY(title && report && category);
    QTRY_VERIFY(inside(title) && inside(report) && inside(category));
    QVERIFY(!bounds(title).intersects(bounds(report)));
    QVERIFY(!bounds(report).intersects(bounds(category)));
    QTRY_VERIFY(inside(find("btn_61850_client_connect")));
    click(report);
    QTRY_VERIFY(page->property("reportsVisible").toBool());
    auto *tabs = find("tab_61850_client_reports");
    auto *exit = find("btn_61850_client_exit_reports");
    QTRY_VERIFY(inside(tabs) && inside(exit)
                && (inside(find("cmb_61850_client_report_category"))
                    || inside(find("cmb_61850_client_report_category_compact"))));
    QVERIFY(!bounds(tabs).intersects(bounds(exit)));
    click(exit);
    QTRY_VERIFY(!page->property("reportsVisible").toBool());
    QTRY_VERIFY(inside(report));
    if (viewport.width() < 900) {
        auto *ieds = find("btn_61850_client_compact_ieds");
        QTRY_VERIFY(inside(ieds));
        click(ieds);
        auto *dialog = page->findChild<QObject *>(QStringLiteral("dlg_61850_client_compact_ieds"));
        QVERIFY(dialog);
        QTRY_VERIFY(dialog->property("opened").toBool());
        QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
    }
    QCOMPARE(page->property("connected").toBool(), false);
    QCOMPARE(warnings.size(), 0);
    item->setParentItem(nullptr);
}

void Iec61850ClientPageTest::switchesConcurrentIedSessions()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, directory.path());
    const QByteArray model = R"(<SCL><IED name="IED1"><AccessPoint name="S1"><Server><LDevice inst="LD0"><LN lnClass="GGIO" inst="1" lnType="L"/></LDevice></Server></AccessPoint></IED><IED name="IED2"><AccessPoint name="S1"><Server><LDevice inst="LD0"><LN lnClass="GGIO" inst="1" lnType="L"/></LDevice></Server></AccessPoint></IED><DataTypeTemplates><LNodeType id="L" lnClass="GGIO"><DO name="Ind1" type="D"/></LNodeType><DOType id="D" cdc="SPS"><DA name="stVal" bType="BOOLEAN" fc="ST"/></DOType></DataTypeTemplates></SCL>)";
    QFile file(directory.filePath(QStringLiteral("two.scd")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(model), model.size());
    file.close();
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC61850/Iec61850ClientPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *pageItem = qobject_cast<QQuickItem *>(page.data());
    QVERIFY(pageItem);
    pageItem->setWidth(1120);
    pageItem->setHeight(720);
    auto *manager = page->findChild<Iec61850ClientSessionManager *>();
    QVERIFY(manager);
    auto *first = manager->activeController();
    first->openModel(QUrl::fromLocalFile(file.fileName()));
    QTRY_VERIFY(!first->loading());
    QVERIFY2(first->hasModel(), qPrintable(first->errorText()));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    auto *emptyReport = page->findChild<QObject *>(QStringLiteral("lbl_61850_client_reportempty"));
    QVERIFY(emptyReport);
    QVERIFY(emptyReport->property("text").toString().contains(QStringLiteral("没有 MMS 关联")));
    QVERIFY(first->connectToIed(QStringLiteral("127.0.0.1"), QString::number(server.serverPort())));
    QTRY_VERIFY(emptyReport->property("text").toString().contains(QStringLiteral("正在建立 MMS 关联")));

    auto *header = page->findChild<QObject *>(QStringLiteral("header_61850_client_points"));
    QQuickItem *column = nullptr;
    QTRY_VERIFY_WITH_TIMEOUT((column = findVisualItem(pageItem, QStringLiteral("le_61850_client_pointfilter_1"))), 5000);
    auto *reportSearch = page->findChild<QObject *>(QStringLiteral("le_61850_reportsearch"));
    QVERIFY(header);
    QVERIFY(column);
    QVERIFY(reportSearch);
    auto reportModel = [](Iec61850ClientController *controller) {
        auto *proxy = qobject_cast<QSortFilterProxyModel *>(controller->reportModel());
        auto *source = proxy ? qobject_cast<Iec61850ClientReportModel *>(proxy->sourceModel()) : nullptr;
        if (source) {
            Iec61850ClientReportRow report;
            report.reference = report.displayReference = QStringLiteral("ExampleReport");
            source->setRows({report});
        }
        return proxy;
    };
    auto *firstReports = reportModel(first);
    QVERIFY(firstReports);
    QCOMPARE(first->visiblePointCount(), 1);
    QSignalSpy filterSpy(header, SIGNAL(filterTextEdited(int, QString)));
    QVERIFY(column->setProperty("text", QStringLiteral("missing")));
    QVERIFY(QMetaObject::invokeMethod(column, "textEdited"));
    QCOMPARE(filterSpy.count(), 0);
    QVERIFY(reportSearch->setProperty("text", QStringLiteral("missing")));
    QVERIFY(QMetaObject::invokeMethod(reportSearch, "textEdited"));
    QCOMPARE(firstReports->rowCount(), 0);

    // 输入还在防抖期时切换，当前文本立即作用于新设备，不留延迟任务。
    QVERIFY(QMetaObject::invokeMethod(page.data(), "selectIed", Q_ARG(QVariant, 1)));
    auto *second = manager->activeController();
    QVERIFY(second != first);
    QCOMPARE(second->currentIedName(), QStringLiteral("IED2"));
    QCOMPARE(column->property("text").toString(), QStringLiteral("missing"));
    QCOMPARE(second->visiblePointCount(), 0);
    auto *secondReports = reportModel(second);
    QVERIFY(secondReports);
    QCOMPARE(secondReports->rowCount(), 0);
    QTest::qWait(250);
    QCOMPARE(first->visiblePointCount(), 1);
    QCOMPARE(second->visiblePointCount(), 0);
    QVERIFY(first->connecting() || first->connected());
    QCOMPARE(manager->iedStates().value(QStringLiteral("IED1")).toString(), QStringLiteral("connecting"));
    auto *modelButton = page->findChild<QObject *>(QStringLiteral("btn_61850_client_model"));
    QVERIFY(modelButton);
    QVERIFY(!modelButton->property("enabled").toBool());
    QVERIFY(second->connectToIed(QStringLiteral("127.0.0.1"), QString::number(server.serverPort())));
    QCOMPARE(manager->activeConnectionCount(), 2);

    // 在第二个设备修改条件后立即返回，第一个设备必须使用屏幕上最新的条件。
    QVERIFY(column->setProperty("text", QStringLiteral("Ind1")));
    const int emittedBeforeEdit = filterSpy.count();
    QVERIFY(QMetaObject::invokeMethod(column, "textEdited"));
    QCOMPARE(filterSpy.count(), emittedBeforeEdit);
    QVERIFY(reportSearch->setProperty("text", QStringLiteral("Example")));
    QVERIFY(QMetaObject::invokeMethod(reportSearch, "textEdited"));
    QVERIFY(QMetaObject::invokeMethod(page.data(), "selectIed", Q_ARG(QVariant, 0)));
    QCOMPARE(manager->activeController(), first);
    QCOMPARE(page->property("currentIedName").toString(), QStringLiteral("IED1"));
    QCOMPARE(column->property("text").toString(), QStringLiteral("Ind1"));
    QCOMPARE(first->visiblePointCount(), 1);
    QCOMPARE(firstReports->rowCount(), 1);
    QTest::qWait(250);
    QCOMPARE(second->visiblePointCount(), 0);
    QVERIFY(QMetaObject::invokeMethod(page.data(), "selectIed", Q_ARG(QVariant, 1)));
    QCOMPARE(second->visiblePointCount(), 1);
    QCOMPARE(secondReports->rowCount(), 1);
    QVERIFY(second->connecting() || second->connected());
    QVERIFY(manager->requestClose());
    QTRY_COMPARE(manager->activeConnectionCount(), 0);
}

void Iec61850ClientPageTest::exposesDiagnosticsAndExportActions()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, directory.path());
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC61850/Iec61850ClientPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *controller = page->findChild<Iec61850ClientController *>();
    QVERIFY(controller);

    // 诊断与交付入口必须是真实控件，而不是只写在评审建议里。
    auto *detailButton = page->findChild<QObject *>(QStringLiteral("btn_61850_client_pointdetails"));
    auto *detailPanel = page->findChild<QObject *>(QStringLiteral("panel_61850_client_pointdetails"));
    QVERIFY(detailButton);
    QVERIFY(detailPanel);
    QVERIFY(page->property("pointDetailsVisible").toBool());
    QVERIFY(QMetaObject::invokeMethod(detailButton, "clicked"));
    QVERIFY(!page->property("pointDetailsVisible").toBool());
    QVERIFY(QMetaObject::invokeMethod(detailButton, "clicked"));
    QVERIFY(page->property("pointDetailsVisible").toBool());
    QVERIFY(page->findChild<QObject *>(QStringLiteral("lsv_61850_client_entries")));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("btn_61850_client_exportentries")));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("btn_61850_client_clearentries")));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("btn_61850_client_copyreference")));
    // 右键复制：点表与报告条目各一套，复制的是对象引用而不是整屏文本。
    QVERIFY(page->findChild<QObject *>(QStringLiteral("menu_61850_client_points")));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("menu_61850_client_entries_table")));

    // 装置品质/时标必须各占一列，否则读回来也没地方显示。
    auto *header = page->findChild<QObject *>(QStringLiteral("header_61850_client_points"));
    QVERIFY(header);
    const QStringList labels = header->property("labels").toStringList();
    QCOMPARE(labels.size(), 9);
    QVERIFY(labels.contains(QStringLiteral("装置品质")));
    QVERIFY(labels.contains(QStringLiteral("装置时标")));

    auto *exportPoints =
        page->findChild<QQuickItem *>(QStringLiteral("btn_61850_client_exportpoints"));
    QVERIFY(exportPoints);
    // 没有点可导出时按钮不可用，避免生成只有表头的空文件。
    QVERIFY(!exportPoints->isEnabled());

    QCOMPARE(controller->reportEntryCount(), 0);
    QVERIFY(controller->reportEntryModel());
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTests"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Iec61850ClientPageTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstiec61850clientpage.moc"
