#include "iec61850clientcontroller.h"

#include <QFile>
#include <QJSValue>
#include <QQmlComponent>
#include <QQuickItem>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

class Iec61850ClientPageTest : public QObject
{
    Q_OBJECT

private slots:
    void refreshesPreviewWhenCategoryAndModelChange();
    void pickerFiltersTargetsAndColumnFilterIsDebounced();
    void exposesDiagnosticsAndExportActions();
};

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
    const QByteArray model = R"(<SCL><IED name="IED1"><AccessPoint name="S1"><Server><LDevice inst="LD0"><LN lnClass="CSWI" inst="1" lnType="L"/></LDevice></Server></AccessPoint></IED><DataTypeTemplates><LNodeType id="L" lnClass="CSWI"><DO name="Pos1" type="D"/><DO name="Pos2" type="D"/><DO name="Pos3" type="D"/></LNodeType><DOType id="D" cdc="SPC"><DA name="Oper" bType="Struct" type="O" fc="CO"/></DOType><DAType id="O"><BDA name="ctlVal" bType="BOOLEAN"/></DAType></DataTypeTemplates></SCL>)";
    QFile file(directory.filePath(QStringLiteral("model.scd")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(model), model.size());
    file.close();
    controller->openModel(QUrl::fromLocalFile(file.fileName()));
    QTRY_VERIFY(!controller->loading());
    controller->setCategory(Iec61850PointRow::TeleControl);
    QTRY_COMPARE(controller->visiblePointCount(), 3);

    auto *picker = page->findChild<QObject *>(QStringLiteral("picker_61850_control_target"));
    QVERIFY(picker);
    QTRY_COMPARE(picker->property("optionCount").toInt(), 3);
    QVERIFY(QMetaObject::invokeMethod(picker, "setSearchText",
                                      Q_ARG(QVariant, QStringLiteral("Pos2"))));
    QTRY_COMPARE(picker->property("optionCount").toInt(), 1);
    // 过滤后仍要回写被过滤前在可见点表中的行下标（Pos2 排第二）。
    QCOMPARE(picker->property("selectedIndex").toInt(), 1);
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
