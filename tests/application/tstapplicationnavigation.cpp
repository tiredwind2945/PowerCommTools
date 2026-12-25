#include <QtTest>

#include <QFile>
#include <QGuiApplication>
#include <QJSValue>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QQuickItem>
#include <QQuickWindow>
#include <QImage>
#include <QFontDatabase>
#include <QStandardPaths>
#include "iec104servercontroller.h"
#include "iec104connectionmodel.h"
#include "iec104clientcontroller.h"
#include "applicationlogservice.h"
#include "communicationlogcontroller.h"
#include "iec61850clientcontroller.h"
#include "iec61850servercontroller.h"
#include "languageservice.h"
#include "themeservice.h"
#include "modbustcpcontroller.h"
#include "modbusrtucontroller.h"
#include "settingsservice.h"
#include <QSettings>
#include <QScreen>
#include <QTemporaryDir>
#include <QTcpServer>
#include <QUrl>

#include <utility>

class ApplicationNavigationTest : public QObject
{
    Q_OBJECT

private slots:
    void assemblesPagesAndRoutesHomeLinks();
    void protocolStartupModeSelector();
    void compactProtocolStartupModeSelector();
    void iec104EngineeringGuide();
    void iec104DiagnosticEvidenceSources();
    void modbusNavigationRoutesSubPages();
    void modbusRtuLayout();
    void navigationStartsCollapsedOnHome();
    void homeLayoutAndToolEntries();
    void iec61850ClientPageLayout();
    void iec61850WorkspaceLayout();
    void expandedModulesRetranslateInPlace();
    void iec61850ServerRetranslatesWithModelLoaded();
    void languageSwitchPreservesConnectedWorkspace();
    void titleBarThemeMenuSwitchesModes();
    void themeMenuDismissesOutsideAndOnEscape();
    void titleBarSettingsMenuSwitchesLanguage();
    void managedToolHidesThemeButKeepsOtherSettings();
    void compactTitleBarSettingsMenu();
    void themePalettesExposeMatchingTokens();
};

namespace {

// Repeater 动态创建的委托只有 visual parent、没有 QObject parent，
// findChild 找不到它们，因此按 objectName 在 visual 子项树中查找。
QQuickItem *findVisualItem(QQuickItem *root, const QString &name)
{
    if (!root)
        return nullptr;
    if (root->objectName() == name)
        return root;
    const auto children = root->childItems();
    for (QQuickItem *child : children) {
        if (QQuickItem *found = findVisualItem(child, name))
            return found;
    }
    return nullptr;
}

QByteArray iec61850WorkspaceScd()
{
    QByteArray objects;
    for (int index = 1; index <= 12; ++index) {
        objects += QByteArray("<DO name=\"Ind") + QByteArray::number(index)
            + "\" type=\"SPS-T\" desc=\"开关位置 " + QByteArray::number(index) + "\"/>";
    }
    for (int index = 1; index <= 8; ++index) {
        objects += QByteArray("<DO name=\"AnIn") + QByteArray::number(index)
            + "\" type=\"MV-T\" desc=\"测量值 " + QByteArray::number(index) + "\"/>";
    }
    objects += R"(<DO name="SPCSO1" type="SPC-T" desc="断路器分合闸"/>
<DO name="SPCSO2" type="SPC-T" desc="隔离开关分合闸"/>
<DO name="AnOut1" type="APC-T" desc="有功功率设定"/>
<DO name="AnOut2" type="APC-T" desc="无功功率设定"/>)";

    return QByteArray(R"(<SCL xmlns="http://www.iec.ch/61850/2003/SCL" version="2007">
<Header id="workspace-preview"/>
<Communication>
  <SubNetwork name="StationBus-A" type="8-MMS">
    <ConnectedAP iedName="PL2201" apName="S1"><Address><P type="IP">192.168.10.11</P></Address></ConnectedAP>
    <ConnectedAP iedName="PT2201" apName="S1"><Address><P type="IP">192.168.10.12</P></Address></ConnectedAP>
    <ConnectedAP iedName="BCU2201" apName="S1"><Address><P type="IP">192.168.10.13</P></Address></ConnectedAP>
  </SubNetwork>
  <SubNetwork name="StationBus-B" type="8-MMS">
    <ConnectedAP iedName="PL2201" apName="S1"><Address><P type="IP">192.168.20.11</P></Address></ConnectedAP>
    <ConnectedAP iedName="PT2201" apName="S1"><Address><P type="IP">192.168.20.12</P></Address></ConnectedAP>
    <ConnectedAP iedName="BCU2201" apName="S1"><Address><P type="IP">192.168.20.13</P></Address></ConnectedAP>
  </SubNetwork>
</Communication>
<IED name="PL2201" manufacturer="PowerComm" desc="220 kV 线路保护测控装置">
  <AccessPoint name="S1"><Server><LDevice inst="LD0">
    <LN lnClass="GGIO" inst="1" lnType="GGIO-T">
      <DataSet name="dsEvents"><FCDA ldInst="LD0" lnClass="GGIO" lnInst="1" doName="Ind1" daName="stVal" fc="ST"/></DataSet>
      <ReportControl name="brcbEvents" datSet="dsEvents" buffered="true" rptID="PL2201/Events">
        <TrgOps dchg="true" qchg="true" gi="true"/>
      </ReportControl>
    </LN>
  </LDevice></Server></AccessPoint>
</IED>
<IED name="PT2201" manufacturer="PowerComm" desc="220 kV 母线保护装置">
  <AccessPoint name="S1"><Server><LDevice inst="LD0">
    <LN lnClass="GGIO" inst="1" lnType="GGIO-T"/>
  </LDevice></Server></AccessPoint>
</IED>
<IED name="BCU2201" manufacturer="PowerComm" desc="220 kV 间隔测控装置">
  <AccessPoint name="S1"><Server><LDevice inst="LD0">
    <LN lnClass="GGIO" inst="1" lnType="GGIO-T"/>
  </LDevice></Server></AccessPoint>
</IED>
<DataTypeTemplates>
  <LNodeType id="GGIO-T" lnClass="GGIO">)" + objects + R"(</LNodeType>
  <DOType id="SPS-T" cdc="SPS"><DA name="stVal" bType="BOOLEAN" fc="ST"/></DOType>
  <DOType id="MV-T" cdc="MV"><DA name="mag" bType="Struct" type="AnalogueValue" fc="MX"/></DOType>
  <DOType id="SPC-T" cdc="SPC"><DA name="Oper" bType="Struct" type="BoolOperate" fc="CO"/></DOType>
  <DOType id="APC-T" cdc="APC"><DA name="Oper" bType="Struct" type="FloatOperate" fc="CO"/></DOType>
  <DAType id="AnalogueValue"><BDA name="f" bType="FLOAT32"/></DAType>
  <DAType id="BoolOperate"><BDA name="ctlVal" bType="BOOLEAN"/></DAType>
  <DAType id="FloatOperate"><BDA name="ctlVal" bType="FLOAT32"/></DAType>
</DataTypeTemplates>
</SCL>)");
}

qreal dragColumnDivider(QQuickWindow &window, QQuickItem *headerCell, int distance)
{
    const qreal originalWidth = headerCell->width();
    const QPoint start = headerCell->mapToScene(
        QPointF(headerCell->width() - 2, headerCell->height() / 2)).toPoint();
    QTest::mousePress(&window, Qt::LeftButton, Qt::NoModifier, start);
    QTest::mouseMove(&window, start + QPoint(distance, 0), 100);
    QTest::mouseRelease(&window, Qt::LeftButton, Qt::NoModifier,
                        start + QPoint(distance, 0));
    QCoreApplication::processEvents();
    return originalWidth;
}

} // namespace

void ApplicationNavigationTest::protocolStartupModeSelector()
{
    const QVariantList options = {
        QVariantMap{
            {QStringLiteral("modeId"), QStringLiteral("iec104-client")},
            {QStringLiteral("title"), QStringLiteral("客户端调试")},
            {QStringLiteral("description"),
             QStringLiteral("连接远端 104 服务端，读取点表、收发报文并执行控制")},
            {QStringLiteral("iconName"), QStringLiteral("computer")},
            {QStringLiteral("actionText"), QStringLiteral("进入客户端")},
            {QStringLiteral("bullets"), QStringList{
                 QStringLiteral("连接远端 104 服务端"),
                 QStringLiteral("读取点表并实时监视数据"),
                 QStringLiteral("发送控制命令并查看响应")}}
        },
        QVariantMap{
            {QStringLiteral("modeId"), QStringLiteral("iec104-server")},
            {QStringLiteral("title"), QStringLiteral("模拟服务端")},
            {QStringLiteral("description"),
             QStringLiteral("本机监听 2404 端口，维护模拟点表并响应客户端")},
            {QStringLiteral("iconName"), QStringLiteral("database")},
            {QStringLiteral("actionText"), QStringLiteral("进入服务端")},
            {QStringLiteral("bullets"), QStringList{
                 QStringLiteral("本机监听 2404 端口"),
                 QStringLiteral("维护模拟点表与实时值"),
                 QStringLiteral("响应读取、控制与总召请求")}}
        }
    };

    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/AppSupport/ProtocolApplicationWindow.qml")));
    QScopedPointer<QObject> object(component.createWithInitialProperties({
        {QStringLiteral("applicationTitle"), QStringLiteral("PowerComm104")},
        {QStringLiteral("modeSelectorSubtitle"),
         QStringLiteral("选择本次要使用的 IEC 60870-5-104 端")},
        {QStringLiteral("selectedModeId"), QStringLiteral("iec104-client")},
        {QStringLiteral("documentationButtonVisible"), true},
        {QStringLiteral("modeOptions"), options}
    }));
    QVERIFY2(object, qPrintable(component.errorString()));
    auto *window = qobject_cast<QQuickWindow *>(object.get());
    QVERIFY(window);
    QTRY_VERIFY(window->property("modeSelectorVisible").toBool());
    QVERIFY(window->width() <= window->screen()->geometry().width());
    QVERIFY(window->height() <= window->screen()->geometry().height());
    // This case preserves the ordinary two-card desktop layout independently of
    // the size of the headless platform's default virtual screen.
    window->resize(1440, 900);
    QTRY_COMPARE(window->size(), QSize(1440, 900));

    auto *selector = window->findChild<QQuickItem *>(
        QStringLiteral("mode_startup_selector"));
    auto *panel = window->findChild<QQuickItem *>(
        QStringLiteral("pnl_mode_startup_selector"));
    auto *enterButton = window->findChild<QObject *>(
        QStringLiteral("btn_mode_enter"));
    auto *titleLabel = window->findChild<QObject *>(
        QStringLiteral("lbl_application_title"));
    auto *minimizeButton = window->findChild<QQuickItem *>(
        QStringLiteral("btn_window_minimize"));
    auto *documentationButton = window->findChild<QQuickItem *>(
        QStringLiteral("btn_window_documentation"));
    auto *maximizeButton = window->findChild<QQuickItem *>(
        QStringLiteral("btn_window_maximize"));
    auto *closeButton = window->findChild<QQuickItem *>(
        QStringLiteral("btn_window_close"));
    QVERIFY(selector);
    QVERIFY(panel);
    QVERIFY(enterButton);
    QVERIFY(titleLabel);
    QVERIFY(minimizeButton);
    QVERIFY(documentationButton);
    QVERIFY(maximizeButton);
    QVERIFY(closeButton);
    QVERIFY(!window->findChild<QObject *>(QStringLiteral("btn_mode_later")));
    QVERIFY(!window->findChild<QObject *>(QStringLiteral("btn_switch_mode")));
    QVERIFY(!window->findChild<QObject *>(QStringLiteral("img_application_icon")));
    QVERIFY(!window->findChild<QObject *>(QStringLiteral("chk_mode_remember")));
    QVERIFY(minimizeButton->property("windowControlStyle").toBool());
    QVERIFY(maximizeButton->property("windowControlStyle").toBool());
    QVERIFY(closeButton->property("windowControlStyle").toBool());
    QVERIFY(!minimizeButton->property("dangerAction").toBool());
    QVERIFY(!maximizeButton->property("dangerAction").toBool());
    QVERIFY(closeButton->property("dangerAction").toBool());
    QVERIFY(documentationButton->property("visible").toBool());
    QVERIFY(documentationButton->property("windowControlStyle").toBool());
    QVERIFY(documentationButton->property("modernIcons").toBool());
    QCOMPARE(documentationButton->property("iconName").toString(),
             QStringLiteral("document"));
    QSignalSpy documentationRequested(object.get(), SIGNAL(documentationRequested()));
    QVERIFY(QMetaObject::invokeMethod(documentationButton, "clicked"));
    QCOMPARE(documentationRequested.count(), 1);
    QTRY_VERIFY(!panel->property("compact").toBool());
    QTRY_VERIFY(panel->width() >= 1000);
    QTRY_VERIFY(panel->height() >= 640);
    QCOMPARE(window->property("selectedModeId").toString(),
             QStringLiteral("iec104-client"));
    QCOMPARE(enterButton->property("text").toString(),
             QStringLiteral("进入客户端"));
    QCOMPARE(titleLabel->property("text").toString(),
             QStringLiteral("PowerComm104 · 选择工作模式"));

    const QString screenshot =
        qEnvironmentVariable("POWERCOMMTOOLS_MODE_SELECTOR_SCREENSHOT");
    if (!screenshot.isEmpty()) {
        QTest::qWait(200);
        QVERIFY(window->grabWindow().save(screenshot));
    }

    const QString titleBarScreenshot =
        qEnvironmentVariable("POWERCOMMTOOLS_TITLEBAR_SCREENSHOT");
    if (!titleBarScreenshot.isEmpty()) {
        QTest::qWait(200);
        const QRect controlsRegion(window->width() - 180, 0, 180, 46);
        const QImage defaultCapture = window->grabWindow();
        QVERIFY(defaultCapture.save(titleBarScreenshot));
        QVERIFY(defaultCapture.copy(controlsRegion).save(
            titleBarScreenshot + QStringLiteral(".focused.png")));
        const QPoint closeCenter = closeButton->mapToScene(
            QPointF(closeButton->width() / 2, closeButton->height() / 2)).toPoint();
        QTest::mouseMove(window, closeCenter);
        QTRY_VERIFY(closeButton->property("hovered").toBool());
        const QImage closeHoverCapture = window->grabWindow();
        QVERIFY(closeHoverCapture.save(titleBarScreenshot
                                       + QStringLiteral(".closehover.png")));
        QVERIFY(closeHoverCapture.copy(controlsRegion).save(
            titleBarScreenshot + QStringLiteral(".closehover.focused.png")));
    }

    const QPoint serverCardCenter(
        qRound(panel->x() + panel->width() * 0.72),
        qRound(panel->y() + panel->height() * 0.47));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
                      serverCardCenter);
    QTRY_COMPARE(window->property("selectedModeId").toString(),
                 QStringLiteral("iec104-server"));
    QTRY_COMPARE(enterButton->property("text").toString(),
                 QStringLiteral("进入服务端"));
    QVERIFY(QMetaObject::invokeMethod(enterButton, "clicked"));
    QTRY_COMPARE(window->property("activeModeId").toString(),
                 QStringLiteral("iec104-server"));
    QTRY_VERIFY(!window->property("modeSelectorVisible").toBool());
    QTRY_COMPARE(titleLabel->property("text").toString(),
                 QStringLiteral("PowerComm104 · 模拟服务端"));
    QCOMPARE(window->property("selectedModeId").toString(),
             QStringLiteral("iec104-server"));

    const QString activeModeScreenshot =
        qEnvironmentVariable("POWERCOMMTOOLS_ACTIVE_MODE_SCREENSHOT");
    if (!activeModeScreenshot.isEmpty()) {
        QTest::qWait(200);
        QVERIFY(window->grabWindow().save(activeModeScreenshot));
    }
}

void ApplicationNavigationTest::compactProtocolStartupModeSelector()
{
    QVariantList options;
    for (const QString &mode : {QStringLiteral("client"), QStringLiteral("server"), QStringLiteral("files")}) {
        options.append(QVariantMap{
            {QStringLiteral("modeId"), mode},
            {QStringLiteral("title"), mode},
            {QStringLiteral("description"), QStringLiteral("Description for the %1 mode").arg(mode)},
            {QStringLiteral("iconName"), QStringLiteral("computer")},
            {QStringLiteral("actionText"), QStringLiteral("Open %1").arg(mode)},
            {QStringLiteral("bullets"), QStringList{QStringLiteral("Additional details")}}
        });
    }
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(&engine, QUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/AppSupport/ProtocolApplicationWindow.qml")));
    QScopedPointer<QObject> object(component.createWithInitialProperties({
        {QStringLiteral("modeOptions"), options},
        {QStringLiteral("selectedModeId"), QStringLiteral("client")},
        {QStringLiteral("documentationButtonVisible"), true}
    }));
    QVERIFY2(object, qPrintable(component.errorString()));
    auto *window = qobject_cast<QQuickWindow *>(object.get());
    QVERIFY(window);
    QTRY_VERIFY(window->property("modeSelectorVisible").toBool());
    QCOMPARE(window->width(), qMin(1440, window->property("usableWidth").toInt()));
    QCOMPARE(window->height(), qMin(900, window->property("usableHeight").toInt()));
    window->setMinimumSize(QSize(320, 300));
    window->resize(540, 360);
    QVERIFY(QTest::qWaitForWindowExposed(window));
    window->requestActivate();

    auto *selector = findVisualItem(window->contentItem(), QStringLiteral("mode_startup_selector"));
    auto *panel = findVisualItem(selector, QStringLiteral("pnl_mode_startup_selector"));
    auto *enter = findVisualItem(selector, QStringLiteral("btn_mode_enter"));
    auto *client = findVisualItem(selector, QStringLiteral("btn_mode_client"));
    auto *server = findVisualItem(selector, QStringLiteral("btn_mode_server"));
    auto *files = findVisualItem(selector, QStringLiteral("btn_mode_files"));
    QVERIFY(selector && panel && enter && client && server && files);
    QTRY_VERIFY(panel->property("compact").toBool());
    QTRY_COMPARE(window->activeFocusItem(), client);
    QVERIFY(client->y() < server->y());
    QVERIFY(server->y() < files->y());
    QVERIFY(enter->mapToScene(QPointF(enter->width(), enter->height())).y() <= window->height());

    QTest::keyClick(window, Qt::Key_Down);
    QTRY_COMPARE(window->activeFocusItem(), server);
    QCOMPARE(window->property("selectedModeId").toString(), QStringLiteral("server"));
    QTest::keyClick(window, Qt::Key_Right);
    QTRY_COMPARE(window->activeFocusItem(), files);
    QCOMPARE(enter->property("text").toString(), QStringLiteral("Open files"));
    QVERIFY(window->property("activeModeId").toString().isEmpty());
    QTest::keyClick(window, Qt::Key_Return);
    QTRY_COMPARE(window->property("activeModeId").toString(), QStringLiteral("files"));
    QTRY_VERIFY(!selector->isVisible());
    QCOMPARE(warnings.size(), 0);
}

void ApplicationNavigationTest::iec104EngineeringGuide()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/IEC104/Iec104Workspace.qml")));
    QScopedPointer<QObject> workspace(component.create());
    QVERIFY2(workspace, qPrintable(component.errorString()));

    QQuickWindow window;
    window.resize(1200, 760);
    auto *item = qobject_cast<QQuickItem *>(workspace.get());
    QVERIFY(item);
    item->setParentItem(window.contentItem());
    item->setSize(QSizeF(1200, 760));
    window.show();

    auto *dialog = workspace->findChild<QObject *>(
        QStringLiteral("dlg_104_documentation"));
    auto *sequenceRule = workspace->findChild<QObject *>(
        QStringLiteral("lbl_104_guide_sequence_rule"));
    auto *pointRule = workspace->findChild<QObject *>(
        QStringLiteral("lbl_104_guide_point_rule"));
    auto *ioaRule = workspace->findChild<QObject *>(
        QStringLiteral("lbl_104_guide_ioa_rule"));
    auto *importRule = workspace->findChild<QObject *>(
        QStringLiteral("lbl_104_guide_import_rule"));
    QVERIFY(dialog);
    QVERIFY(sequenceRule);
    QVERIFY(pointRule);
    QVERIFY(ioaRule);
    QVERIFY(importRule);
    QVERIFY(sequenceRule->property("text").toString().contains(QStringLiteral("不参与")));
    QVERIFY(pointRule->property("text").toString().contains(QStringLiteral("原始")));
    QVERIFY(ioaRule->property("text").toString().contains(QStringLiteral("绝不使用界面序号")));
    QVERIFY(importRule->property("text").toString().contains(QStringLiteral("0 基")));

    QVERIFY(QMetaObject::invokeMethod(workspace.get(), "openDocumentation"));
    QTRY_VERIFY(dialog->property("visible").toBool());
    QQuickItem *documentTree = nullptr;
    QQuickItem *pointTableButton = nullptr;
    QQuickItem *pointNumberingButton = nullptr;
    QQuickItem *importButton = nullptr;
    QTRY_VERIFY((documentTree = findVisualItem(
                     window.contentItem(),
                     QStringLiteral("lsv_104_documentation_tree"))));
    QTRY_VERIFY((pointTableButton = findVisualItem(
                     window.contentItem(),
                     QStringLiteral("btn_104_documentation_pointtable"))));
    QTRY_VERIFY((pointNumberingButton = findVisualItem(
                     window.contentItem(),
                     QStringLiteral("btn_104_documentation_pointnumbering"))));
    QTRY_VERIFY((importButton = findVisualItem(
                     window.contentItem(),
                     QStringLiteral("btn_104_documentation_import"))));
    QVERIFY(documentTree->isVisible());
    QVERIFY(pointNumberingButton->isVisible());

    // 目录分组可折叠；重新展开后选择文档会切换右侧正文。
    QVERIFY(QMetaObject::invokeMethod(pointTableButton, "clicked"));
    QTRY_VERIFY(!pointNumberingButton->isVisible());
    QVERIFY(QMetaObject::invokeMethod(pointTableButton, "clicked"));
    QTRY_VERIFY(pointNumberingButton->isVisible());
    QVERIFY(QMetaObject::invokeMethod(importButton, "clicked"));
    QTRY_COMPARE(dialog->property("currentDocumentIndex").toInt(), 1);
    QVERIFY(QMetaObject::invokeMethod(pointNumberingButton, "clicked"));
    QTRY_COMPARE(dialog->property("currentDocumentIndex").toInt(), 0);

    auto *search = dialog->findChild<QObject *>(QStringLiteral("le_104_documentation_search"));
    auto *results = dialog->findChild<QObject *>(QStringLiteral("lsv_104_documentation_searchresults"));
    auto *searchCount = dialog->findChild<QObject *>(QStringLiteral("lbl_104_documentation_searchcount"));
    QVERIFY(search && results && searchCount);
    QSignalSpy searchWarnings(&engine, &QQmlEngine::warnings);
    // 搜索未展开文档的正文，不依赖目录是否展开；英文大小写不影响结果。
    QVERIFY(QMetaObject::invokeMethod(pointTableButton, "clicked"));
    QVERIFY(search->setProperty("text", QStringLiteral("SeSsIoN.JsOn")));
    QTRY_VERIFY(results->property("count").toInt() > 0);
    QVERIFY(!documentTree->isVisible());
    QQuickItem *firstSearchResult = nullptr;
    QTRY_VERIFY((firstSearchResult = findVisualItem(
                     window.contentItem(), QStringLiteral("btn_104_documentation_result_0"))));
    QVERIFY(QMetaObject::invokeMethod(firstSearchResult, "clicked"));
    QTRY_COMPARE(dialog->property("currentDocumentIndex").toInt(), 7);
    QObject *highlight = nullptr;
    QTRY_VERIFY(([&] {
        const QVariant value = dialog->property("highlightedSearchItem");
        highlight = value.value<QObject *>();
        if (!highlight && value.canConvert<QJSValue>()) highlight = value.value<QJSValue>().toQObject();
        return highlight != nullptr;
    }()));
    QVERIFY(highlight->property("searchHighlighted").toBool());
    QVERIFY(highlight->property("searchableText").toString().contains(QStringLiteral("session.json")));
    auto *highlightItem = qobject_cast<QQuickItem *>(highlight);
    auto *documentStack = dialog->findChild<QQuickItem *>(QStringLiteral("stk_104_documentation"));
    QVERIFY(highlightItem && documentStack);
    QTRY_VERIFY(highlightItem->isVisible());
    QTRY_VERIFY(highlightItem->mapToItem(documentStack, QPointF()).y() < documentStack->height());
    QTRY_VERIFY(highlightItem->mapToItem(documentStack, QPointF()).y() + highlightItem->height() > 0);

    QVERIFY(search->setProperty("text", QStringLiteral("主站接入并进入数据传输状态后")));
    QTRY_VERIFY(results->property("count").toInt() > 0);
    QVERIFY(QMetaObject::invokeMethod(search, "accepted"));
    QTRY_COMPARE(dialog->property("currentDocumentIndex").toInt(), 8);
    QTRY_VERIFY(([&] {
        const auto value = dialog->property("highlightedSearchItem");
        auto *result = qobject_cast<QQuickItem *>(value.value<QObject *>());
        return result && result->isVisible()
            && result->mapToItem(documentStack, QPointF()).y() < documentStack->height()
            && result->mapToItem(documentStack, QPointF()).y() + result->height() > 0;
    }()));
    QVERIFY(search->setProperty("text", QStringLiteral("不存在的检索词98765")));
    QTRY_COMPARE(results->property("count").toInt(), 0);
    QVERIFY(searchCount->property("text").toString().contains(QStringLiteral("没有找到")));
    QVERIFY(!highlight->property("searchHighlighted").toBool());
    QVERIFY(search->setProperty("text", QStringLiteral("导入与分段")));
    QTRY_VERIFY(results->property("count").toInt() > 0);
    QVERIFY(QMetaObject::invokeMethod(search, "accepted"));
    QTRY_COMPARE(dialog->property("currentDocumentIndex").toInt(), 1);
    QVERIFY(search->setProperty("text", QStringLiteral("IOA = BaseIOA + 点号")));
    QTRY_VERIFY(results->property("count").toInt() > 0);
    QVERIFY(QMetaObject::invokeMethod(search, "accepted"));
    QTRY_COMPARE(dialog->property("currentDocumentIndex").toInt(), 0);
    QVERIFY(search->setProperty("text", QString()));
    QTRY_VERIFY(documentTree->isVisible());
    QTRY_VERIFY((pointNumberingButton = findVisualItem(
                     window.contentItem(), QStringLiteral("btn_104_documentation_pointnumbering"))));
    QTRY_VERIFY(pointNumberingButton->isVisible());
    QCOMPARE(searchWarnings.count(), 0);

    const QString screenshot =
        qEnvironmentVariable("IEC104_ENGINEERING_GUIDE_SCREENSHOT");
    if (!screenshot.isEmpty()) {
        QTest::qWait(200);
        QVERIFY(window.grabWindow().save(screenshot));
    }
    QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
    QTRY_VERIFY(!dialog->property("visible").toBool());
}

void ApplicationNavigationTest::iec104DiagnosticEvidenceSources()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData(R"(
import QtQuick
import PowerComm.AppSupport
import PowerComm.IEC104

ProtocolApplicationWindow {
    visible: false
    applicationTitle: "PowerComm104 diagnostic test"
    diagnosticLogControllers: workspace.diagnosticLogControllers
    readonly property QtObject diagnosticService: ApplicationLogService
    readonly property int diagnosticSourceCount: diagnosticLogControllers.length
    function canCloseWithSnapshots() { return workbenchCanClose() }
    function exportEvidence(target) {
        return ApplicationLogService.exportDiagnosticBundle(target, diagnosticLogControllers)
    }
    Iec104Workspace {
        id: workspace
        anchors.fill: parent
    }
}
)", QUrl(QStringLiteral("qrc:/qt/qml/PowerCommTests/Iec104DiagnosticProbe.qml")));
    QScopedPointer<QObject> window(component.create());
    QVERIFY2(window, qPrintable(component.errorString()));
    QCOMPARE(window->property("diagnosticSourceCount").toInt(), 2);
    auto *client = window->findChild<Iec104ClientController *>();
    auto *server = window->findChild<Iec104ServerController *>();
    auto *service = qobject_cast<ApplicationLogService *>(
        window->property("diagnosticService").value<QObject *>());
    QVERIFY(client);
    QVERIFY(server);
    QVERIFY(service);
    const auto enqueueEvidence = [](CommunicationLogController *log, const QString &channel,
                                     const QString &summary) {
        log->setPaused(true);
        CommunicationEventRecord event;
        event.protocol = QStringLiteral("IEC104");
        event.channelId = channel;
        event.sessionId = QStringLiteral("diagnostic-integration");
        event.severity = QStringLiteral("warning");
        event.categoryKey = QStringLiteral("connection");
        event.summary = summary;
        return log->enqueueEvent(std::move(event));
    };
    QVERIFY(enqueueEvidence(client->logController(), QStringLiteral("iec104-client"),
                            QStringLiteral("client diagnostic integration evidence")));
    QVERIFY(enqueueEvidence(server->logController(), QStringLiteral("iec104-server"),
                            QStringLiteral("server diagnostic integration evidence")));
    auto *clients = window->findChild<Iec104ConnectionModel *>();
    QVERIFY(clients);
    QCOMPARE(window->findChildren<Iec104ServerController *>().size(), 1);
    QVERIFY(server->logController()->captureSnapshot());
    QVERIFY(clients->addConnection("Second client", "127.0.0.2", 2404, 1));
    QVERIFY(clients->selectConnection(1));
    QTRY_VERIFY(clients->activeController()->examplePointTable() && !clients->activeController()->importing());
    QCOMPARE(window->property("diagnosticSourceCount").toInt(), 3);
    QVERIFY(enqueueEvidence(clients->activeController()->logController(), QStringLiteral("iec104-client"),
                            QStringLiteral("second client evidence")));
    QVariant canClose;
    QVERIFY(QMetaObject::invokeMethod(window.get(), "canCloseWithSnapshots", Q_RETURN_ARG(QVariant, canClose)));
    QVERIFY(!canClose.toBool());
    server->logController()->discardSnapshot();
    // 当前只显示第二条客户端连接，第一条连接的未保存快照仍须阻止关闭。
    QVERIFY(client->logController()->captureSnapshot());
    QVERIFY(QMetaObject::invokeMethod(window.get(), "canCloseWithSnapshots", Q_RETURN_ARG(QVariant, canClose)));
    QVERIFY(!canClose.toBool());
    client->logController()->discardSnapshot();
    QVERIFY(QMetaObject::invokeMethod(window.get(), "canCloseWithSnapshots", Q_RETURN_ARG(QVariant, canClose)));
    QVERIFY(canClose.toBool());
    QSignalSpy completed(service, &ApplicationLogService::diagnosticBundleFinished);
    const QString target = directory.filePath(QStringLiteral("iec104-diagnostics.zip"));
    const QVariant targetUrl = QUrl::fromLocalFile(target);
    QVariant accepted;
    // Exercise the actual QML list<QtObject> conversion to QList<QObject *>.
    QVERIFY(QMetaObject::invokeMethod(window.get(), "exportEvidence",
        Q_RETURN_ARG(QVariant, accepted), Q_ARG(QVariant, targetUrl)));
    QVERIFY2(accepted.toBool(), qPrintable(service->errorString()));
    QTRY_COMPARE_WITH_TIMEOUT(completed.count(), 1, 10000);
    QVERIFY2(completed.first().first().toBool(), qPrintable(service->errorString()));
    QFile bundle(target);
    QVERIFY(bundle.open(QIODevice::ReadOnly));
    const QByteArray bytes = bundle.readAll();
    QVERIFY(bytes.startsWith("PK\x03\x04"));
    QVERIFY(bytes.contains("communication/001/snapshot.json"));
    QVERIFY(bytes.contains("communication/002/snapshot.json"));
    QVERIFY(bytes.contains("communication/003/snapshot.json"));
    QVERIFY(bytes.contains("client diagnostic integration evidence"));
    QVERIFY(bytes.contains("server diagnostic integration evidence"));
    QVERIFY(bytes.contains("second client evidence"));
    QVERIFY(clients->removeConnection(1));
    QCOMPARE(window->property("diagnosticSourceCount").toInt(), 2);
    QVERIFY(client->logController()->paused());
    QVERIFY(server->logController()->paused());
    QVERIFY(!client->connected());
    QVERIFY(!server->running());
}

void ApplicationNavigationTest::navigationStartsCollapsedOnHome()
{
    QQmlEngine engine;
    QQmlComponent pagesComponent(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerCommTools/qml/AppPages.qml")));
    QScopedPointer<QObject> pages(pagesComponent.create());
    QVERIFY2(pages, qPrintable(pagesComponent.errorString()));

    QQmlComponent navigationComponent(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/Controls/NavigationRail.qml")));
    QScopedPointer<QObject> navigation(navigationComponent.createWithInitialProperties({
        {QStringLiteral("navigationModel"), pages->property("navigationItems")}
    }));
    QVERIFY2(navigation, qPrintable(navigationComponent.errorString()));
    QCOMPARE(navigation->property("currentIndex").toInt(), 0);
    QCOMPARE(navigation->property("expandedGroupKey").toString(), QString());
}

void ApplicationNavigationTest::assemblesPagesAndRoutesHomeLinks()
{
    QVERIFY(QFile::exists(QStringLiteral(":/qt/qml/PowerCommTools/images/homehero.png")));
    QVERIFY(QFile::exists(QStringLiteral(":/qt/qml/PowerCommTools/images/brandmark.png")));
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerCommTools/qml/AppPages.qml")));
    QScopedPointer<QObject> pages(component.create());
    QVERIFY2(pages, qPrintable(component.errorString()));

    const auto indexOf = [&](const QString &key) {
        QVariant result;
        if (!QMetaObject::invokeMethod(pages.get(), "indexOfPage",
                Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, key)))
            return -1;
        return result.toInt();
    };
    const auto pageAt = [&](int index) -> QObject * {
        QVariant result;
        if (!QMetaObject::invokeMethod(pages.get(), "pageAt",
                Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, index)))
            return nullptr;
        if (result.canConvert<QObject *>())
            return result.value<QObject *>();
        return result.value<QJSValue>().toQObject();
    };

    for (const QString &key : {QStringLiteral("home"), QStringLiteral("network"),
                              QStringLiteral("iec104"), QStringLiteral("iec61850"),
                              QStringLiteral("iec103"), QStringLiteral("fileanalysis"),
                              QStringLiteral("monitor"), QStringLiteral("settings")}) {
        const int index = indexOf(key);
        QVERIFY(index >= 0);
        QTRY_VERIFY(pageAt(index));
    }

    QObject *monitor = pageAt(indexOf(QStringLiteral("monitor")));
    QCOMPARE(monitor->property("title").toString(), QStringLiteral("报文监视"));
    QVERIFY(!monitor->property("tabCount").isValid());
    QObject *files = pageAt(indexOf(QStringLiteral("fileanalysis")));
    QCOMPARE(files->property("tabCount").toInt(), 1);
    QVERIFY(files != monitor);

    QObject *iec104 = pageAt(indexOf(QStringLiteral("iec104")));
    auto *server = iec104->findChild<Iec104ServerController *>();
    QVERIFY(server);
    QCOMPARE(iec104->property("currentTool").toString(), QStringLiteral("iec104-client"));
    auto *logAnalysisPage = iec104->findChild<QObject *>(QStringLiteral("page_104_loganalysis"));
    QVERIFY(logAnalysisPage);
    auto *troubleshootingPage = iec104->findChild<QObject *>(
        QStringLiteral("page_104_troubleshooting"));
    QVERIFY(troubleshootingPage);
    // 两个只读页面必须绑定到工作区里同一组控制器，而不是各自造实例。
    auto *clientController = iec104->findChild<Iec104ClientController *>();
    QVERIFY(clientController);
    QCOMPARE(logAnalysisPage->property("clientLogController")
                 .value<CommunicationLogController *>(),
             clientController->logController());
    QCOMPARE(logAnalysisPage->property("serverLogController")
                 .value<CommunicationLogController *>(),
             server->logController());
    QVERIFY(troubleshootingPage->property("clientMode").toBool());
    // 检查卡是固定实例（不再使用聚合 checks 模型），四张卡必须就位且等级可读。
    const QStringList troubleshootingCards = {
        QStringLiteral("card_104_troubleshooting_params"),
        QStringLiteral("card_104_troubleshooting_link"),
        QStringLiteral("card_104_troubleshooting_traffic"),
        QStringLiteral("card_104_troubleshooting_points")};
    for (const QString &cardName : troubleshootingCards) {
        auto *card = troubleshootingPage->findChild<QObject *>(cardName);
        QVERIFY2(card, qPrintable(QStringLiteral("missing check card: %1").arg(cardName)));
        QVERIFY(card->property("level").isValid());
    }
    {
        // 首次打开工作区会异步装入示例，等它完成后再验证用本地文件替换及跨页保留。
        QTRY_VERIFY(!server->importing());
        QTemporaryDir serverPoints;
        QVERIFY(serverPoints.isValid());
        const QString serverPointPath =
            serverPoints.filePath(QStringLiteral("serverpoints.csv"));
        QFile serverPointFile(serverPointPath);
        QVERIFY(serverPointFile.open(QIODevice::WriteOnly | QIODevice::Text));
        const QByteArray serverPointCsv = QByteArrayLiteral("ioa,name,type\n1001,breaker,YX\n");
        QCOMPARE(serverPointFile.write(serverPointCsv), qint64(serverPointCsv.size()));
        serverPointFile.close();
        QVERIFY(server->importPointTable(QUrl::fromLocalFile(serverPointPath)));
        QTRY_VERIFY(!server->importing());
    }
    QVERIFY(QMetaObject::invokeMethod(pages.get(), "openPage",
                                     Q_ARG(QVariant, QStringLiteral("iec104-server"))));
    QCOMPARE(pages->property("currentIec104Tool").toString(),
             QStringLiteral("iec104-server"));
    QTRY_COMPARE(iec104->property("currentTool").toString(),
                 QStringLiteral("iec104-server"));
    QVERIFY(QMetaObject::invokeMethod(pages.get(), "openPage",
                                     Q_ARG(QVariant, QStringLiteral("iec104-client"))));
    QTRY_COMPARE(iec104->property("currentTool").toString(),
                 QStringLiteral("iec104-client"));
    QCOMPARE(iec104->findChild<Iec104ServerController *>(), server);
    QCOMPARE(server->pointCount(), 1);

    QSignalSpy navigationSpy(pages.get(), SIGNAL(navigate(int)));
    QObject *home = pageAt(indexOf(QStringLiteral("home")));
    QVERIFY(QMetaObject::invokeMethod(home, "openPage",
                                     Q_ARG(QString, QStringLiteral("monitor"))));
    QCOMPARE(navigationSpy.count(), 1);
    QCOMPARE(navigationSpy.takeFirst().at(0).toInt(), indexOf(QStringLiteral("monitor")));
    QCOMPARE(indexOf(QStringLiteral("unknown")), -1);
    QVERIFY(QMetaObject::invokeMethod(pages.get(), "openPage",
                                     Q_ARG(QVariant, QStringLiteral("unknown"))));
    QVERIFY(navigationSpy.isEmpty());

    QVERIFY(QMetaObject::invokeMethod(pages.get(), "openPage",
                                     Q_ARG(QVariant, QStringLiteral("iec104-troubleshooting"))));
    QCOMPARE(pages->property("currentIec104Tool").toString(),
             QStringLiteral("iec104-troubleshooting"));
    QCOMPARE(navigationSpy.count(), 1);
    QCOMPARE(navigationSpy.takeFirst().at(0).toInt(), indexOf(QStringLiteral("iec104")));
    auto *openClient = iec104->findChild<QObject *>(
        QStringLiteral("btn_104_troubleshooting_open_tool"));
    auto *openLogs = iec104->findChild<QObject *>(
        QStringLiteral("btn_104_troubleshooting_open_logs"));
    QVERIFY(openClient);
    QVERIFY(openLogs);
    QVERIFY(QMetaObject::invokeMethod(openClient, "clicked"));
    QTRY_COMPARE(pages->property("currentIec104Tool").toString(),
                 QStringLiteral("iec104-client"));
    QVERIFY(QMetaObject::invokeMethod(openLogs, "clicked"));
    QTRY_COMPARE(pages->property("currentIec104Tool").toString(),
                 QStringLiteral("iec104-log"));
    QVERIFY(navigationSpy.isEmpty());

    QVERIFY(QMetaObject::invokeMethod(pages.get(), "openPage",
                                     Q_ARG(QVariant, QStringLiteral("iec61850-server"))));
    QCOMPARE(pages->property("currentIec61850Tool").toString(),
             QStringLiteral("iec61850-server"));
    QCOMPARE(navigationSpy.count(), 1);
    QCOMPARE(navigationSpy.takeFirst().at(0).toInt(), indexOf(QStringLiteral("iec61850")));

    QQmlComponent navigationComponent(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/Controls/NavigationRail.qml")));
    QScopedPointer<QObject> navigation(navigationComponent.createWithInitialProperties({
        {QStringLiteral("navigationModel"), pages->property("navigationItems")},
        {QStringLiteral("currentIndex"), indexOf(QStringLiteral("iec61850"))},
        {QStringLiteral("currentSubPage"), QStringLiteral("iec61850-server")},
        {QStringLiteral("subPageSelections"), pages->property("subPageSelections")}
    }));
    QVERIFY2(navigation, qPrintable(navigationComponent.errorString()));
    auto *navigationItem = qobject_cast<QQuickItem *>(navigation.get());
    QVERIFY(navigationItem);
    QQuickWindow navigationWindow;
    navigationWindow.resize(178, 720);
    navigationItem->setParentItem(navigationWindow.contentItem());
    navigationItem->setSize(QSizeF(178, 720));
    navigationWindow.show();
    QTest::qWait(100);
    const QImage navigationCapture = navigationWindow.grabWindow();
    QVERIFY(!navigationCapture.isNull());
    QVERIFY(navigationCapture.save(QStringLiteral("navigation-iec61850.png")));
    const auto findNavigationItem = [navigationItem](const QString &objectName) -> QQuickItem * {
        QList<QQuickItem *> pending = navigationItem->childItems();
        while (!pending.isEmpty()) {
            QQuickItem *candidate = pending.takeFirst();
            if (candidate->objectName() == objectName)
                return candidate;
            pending.append(candidate->childItems());
        }
        return nullptr;
    };
    auto *iec61850NavigationGroup = findNavigationItem(
        QStringLiteral("grp_navigation_iec61850"));
    QVERIFY(iec61850NavigationGroup);
    QCOMPARE(iec61850NavigationGroup->property("hasChildren").toBool(), true);
    QCOMPARE(iec61850NavigationGroup->property("groupExpanded").toBool(), true);
    QTRY_VERIFY_WITH_TIMEOUT(findNavigationItem(
                                 QStringLiteral("btn_navigation_iec61850-server")), 1000);
    QTRY_VERIFY_WITH_TIMEOUT(findNavigationItem(
                                 QStringLiteral("btn_navigation_iec61850-log")), 1000);
    auto *logNavigation = findNavigationItem(QStringLiteral("btn_navigation_iec61850-log"));
    QSignalSpy subNavigationSpy(navigation.get(), SIGNAL(navigateSubPage(int,QString)));
    QVERIFY(QMetaObject::invokeMethod(logNavigation, "clicked"));
    QCOMPARE(subNavigationSpy.count(), 1);
    QCOMPARE(subNavigationSpy.takeFirst().at(1).toString(), QStringLiteral("iec61850-log"));

    navigation->setProperty("currentIndex", indexOf(QStringLiteral("iec104")));
    navigation->setProperty("currentSubPage", QStringLiteral("iec104-troubleshooting"));
    navigation->setProperty("subPageSelections", pages->property("subPageSelections"));
    auto *iec104NavigationGroup = findNavigationItem(QStringLiteral("grp_navigation_iec104"));
    QVERIFY(iec104NavigationGroup);
    QTRY_COMPARE(iec104NavigationGroup->property("groupExpanded").toBool(), true);
    QTRY_VERIFY_WITH_TIMEOUT(findNavigationItem(
                                 QStringLiteral("btn_navigation_iec104-server")), 1000);
    QTRY_VERIFY_WITH_TIMEOUT(findNavigationItem(
                                 QStringLiteral("btn_navigation_iec104-log")), 1000);
    QTRY_VERIFY_WITH_TIMEOUT(findNavigationItem(
                                 QStringLiteral("btn_navigation_iec104-troubleshooting")), 1000);
    QVERIFY(navigationWindow.grabWindow().save(QStringLiteral("navigation-iec104.png")));
    auto *serverNavigation = findNavigationItem(QStringLiteral("btn_navigation_iec104-server"));
    QVERIFY(QMetaObject::invokeMethod(serverNavigation, "clicked"));
    QCOMPARE(subNavigationSpy.count(), 1);
    QCOMPARE(subNavigationSpy.takeFirst().at(1).toString(), QStringLiteral("iec104-server"));

    // Changing navigation must preserve the existing workspace instance.
    pages->setProperty("currentIndex", indexOf(QStringLiteral("fileanalysis")));
    pages->setProperty("currentIndex", indexOf(QStringLiteral("monitor")));
    pages->setProperty("currentIndex", indexOf(QStringLiteral("fileanalysis")));
    QCOMPARE(pageAt(indexOf(QStringLiteral("fileanalysis"))), files);
}

void ApplicationNavigationTest::homeLayoutAndToolEntries()
{
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerCommTools/qml/pages/HomePage.qml")));
    QScopedPointer<QObject> home(component.create());
    QVERIFY2(home, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(home.get());
    QVERIFY(item);
    QQuickWindow window;
    item->setParentItem(window.contentItem());
    QSignalSpy routes(home.get(), SIGNAL(openPage(QString)));
    for (const QSize size : {QSize(1260, 850), QSize(760, 680), QSize(480, 680)}) {
        window.resize(size);
        item->setSize(size);
        window.show();
        QTest::qWait(150);
        int count = 0;
        QList<QQuickItem *> pending = item->childItems();
        while (!pending.isEmpty()) {
            QQuickItem *child = pending.takeLast();
            pending.append(child->childItems());
            if (!child->property("targetPage").isValid())
                continue;
            auto *card = qobject_cast<QQuickItem *>(child);
            QVERIFY(card);
            QVERIFY(card->width() > 250);
            const QPointF origin = card->mapToItem(item, QPointF());
            QVERIFY(origin.x() >= 0);
            QVERIFY(origin.x() + card->width() <= size.width());
            QVERIFY(QMetaObject::invokeMethod(card, "activated"));
            QCOMPARE(routes.takeFirst().at(0).toString(), child->property("targetPage").toString());
            ++count;
        }
        QCOMPARE(count, 6);
        const QImage capture = window.grabWindow();
        QVERIFY(!capture.isNull());
        QVERIFY(capture.save(QStringLiteral("home-%1.png").arg(size.width())));
    }
}

void ApplicationNavigationTest::iec61850WorkspaceLayout()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("substation.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    const QByteArray modelContents = iec61850WorkspaceScd();
    QCOMPARE(modelFile.write(modelContents), modelContents.size());
    modelFile.close();

    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC61850/Iec61850ServerPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(page.get());
    QVERIFY(item);
    auto *controller = page->findChild<Iec61850ServerController *>();
    QVERIFY(controller);

    QQuickWindow window;
    const QSize workspaceSize(1360, 930);
    window.resize(workspaceSize);
    item->setParentItem(window.contentItem());
    item->setSize(workspaceSize);
    window.show();
    controller->openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY_WITH_TIMEOUT(!controller->loading(), 5000);
    QVERIFY2(controller->hasModel(), qPrintable(controller->errorText()));
    QCOMPARE(controller->iedCount(), 3);
    QCOMPARE(controller->categoryCount(0), 12);
    QCOMPARE(controller->categoryCount(1), 8);
    QCOMPARE(controller->categoryCount(2), 2);
    QCOMPARE(controller->categoryCount(3), 2);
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
    for (int column = 0; column < 10; ++column) {
        const QString objectName = QStringLiteral("le_61850_pointfilter_%1").arg(column);
        QTRY_VERIFY_WITH_TIMEOUT(findItem(objectName), 1000);
        auto *filter = findItem(objectName);
        QVERIFY(filter->property("height").toReal() >= 20.0);
    }
    auto *nameFilter = findItem(QStringLiteral("le_61850_pointfilter_0"));
    auto *categorySelector = findItem(QStringLiteral("cmb_61850_category"));
    QVERIFY(categorySelector);
    QCOMPARE(categorySelector->property("currentIndex").toInt(), 0);
    nameFilter->setProperty("text", QStringLiteral("开关位置 1"));
    QVERIFY(QMetaObject::invokeMethod(nameFilter, "textEdited"));
    QTRY_COMPARE(controller->visiblePointCount(), 4);
    nameFilter->setProperty("text", QString());
    QVERIFY(QMetaObject::invokeMethod(nameFilter, "textEdited"));
    QTRY_COMPARE(controller->visiblePointCount(), 12);
    auto *serverHeader = findItem(QStringLiteral("header_61850_points_0"));
    QVERIFY(serverHeader);
    const qreal serverHeaderWidth = dragColumnDivider(window, serverHeader, 40);
    QTRY_VERIFY_WITH_TIMEOUT(serverHeader->width() > serverHeaderWidth + 30, 1000);
    QTest::qWait(200);

    const QImage capture = window.grabWindow();
    QVERIFY(!capture.isNull());
    QVERIFY(capture.save(QStringLiteral("iec61850-workspace.png")));

    QVERIFY(QMetaObject::invokeMethod(categorySelector, "activated", Q_ARG(int, 2)));
    QTRY_COMPARE(categorySelector->property("currentIndex").toInt(), 2);
    QTRY_COMPARE(controller->category(), 2);
    QTRY_COMPARE(controller->visiblePointCount(), 2);
    QTest::qWait(100);
    QVERIFY(window.grabWindow().save(QStringLiteral("iec61850-control-workspace.png")));

    QVERIFY(QMetaObject::invokeMethod(categorySelector, "activated", Q_ARG(int, 3)));
    QTRY_COMPARE(categorySelector->property("currentIndex").toInt(), 3);
    QTRY_COMPARE(controller->category(), 3);
    QTRY_COMPARE(controller->visiblePointCount(), 2);
    QTest::qWait(100);
    QVERIFY(window.grabWindow().save(QStringLiteral("iec61850-adjust-workspace.png")));

    QVERIFY(controller->dualNetworkAvailable());
    QCOMPARE(controller->selectedNetworkIedCount(), 3);
    controller->refreshNetworkAdapters();
    auto *networkDialog = page->findChild<QObject *>(QStringLiteral("dlg_61850_networkconfig"));
    QVERIFY(networkDialog);
    QVERIFY(QMetaObject::invokeMethod(networkDialog, "open"));
    QTRY_VERIFY(networkDialog->property("visible").toBool());
    QTest::qWait(200);
    QVERIFY(window.grabWindow().save(QStringLiteral("iec61850-network-config.png")));
    QVERIFY(QMetaObject::invokeMethod(networkDialog, "close"));
}

void ApplicationNavigationTest::iec61850ClientPageLayout()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("client-substation.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    const QByteArray modelContents = iec61850WorkspaceScd();
    QCOMPARE(modelFile.write(modelContents), modelContents.size());
    modelFile.close();

    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC61850/Iec61850ClientPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(page.get());
    QVERIFY(item);
    auto *controller = page->findChild<Iec61850ClientController *>();
    QVERIFY(controller);

    QQuickWindow window;
    const QSize workspaceSize(1360, 930);
    window.resize(workspaceSize);
    item->setParentItem(window.contentItem());
    item->setSize(workspaceSize);
    window.show();
    controller->openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY_WITH_TIMEOUT(!controller->loading(), 5000);
    QVERIFY2(controller->hasModel(), qPrintable(controller->errorText()));
    QCOMPARE(controller->iedCount(), 3);
    QCOMPARE(controller->categoryCount(0), 12);
    QCOMPARE(controller->categoryCount(1), 8);
    QCOMPARE(controller->categoryCount(2), 2);
    QCOMPARE(controller->categoryCount(3), 2);
    QCOMPARE(controller->reportCount(), 1);
    QTest::qWait(250);

    auto *connectButton = page->findChild<QObject *>(QStringLiteral("btn_61850_client_connect"));
    auto *categorySelector = page->findChild<QObject *>(QStringLiteral("cmb_61850_client_category"));
    auto *reportButton = page->findChild<QObject *>(QStringLiteral("btn_61850_client_reports"));
    auto *signalList = page->findChild<QObject *>(QStringLiteral("lsv_61850_client_signal"));
    auto *iedTree = page->findChild<QObject *>(QStringLiteral("tree_61850_client_ieds"));
    auto *fullModelButton = page->findChild<QObject *>(QStringLiteral("btn_61850_client_fullmodel"));
    auto *fullModelDialog = page->findChild<QObject *>(QStringLiteral("dlg_61850_client_fullmodel"));
    QVERIFY(connectButton);
    QVERIFY(categorySelector);
    QVERIFY(reportButton);
    QVERIFY(signalList);
    QVERIFY(iedTree);
    QVERIFY(fullModelButton);
    QVERIFY(fullModelDialog);
    QCOMPARE(page->property("connected").toBool(), false);
    QCOMPARE(categorySelector->property("currentIndex").toInt(), 0);
    QCOMPARE(page->property("reportsVisible").toBool(), false);
    const auto *points = controller->pointModel();
    const int iedAddressRole = controller->iedModel()->roleNames().key("iedAddress");
    QVERIFY(iedAddressRole >= Qt::UserRole);
    QCOMPARE(controller->iedModel()->data(controller->iedModel()->index(0, 0),
                                          iedAddressRole).toString(),
             QStringLiteral("192.168.10.11"));
    const int descriptionRole = points->roleNames().key("pointName");
    const int referenceRole = points->roleNames().key("pointReference");
    QVERIFY(descriptionRole >= Qt::UserRole);
    QVERIFY(referenceRole >= Qt::UserRole);
    QVERIFY(points->rowCount() > 0);
    QVERIFY(points->data(points->index(0, 0), descriptionRole)
                .toString().startsWith(QStringLiteral("开关位置")));
    QVERIFY(points->data(points->index(0, 0), referenceRole)
                .toString().contains(QStringLiteral("GGIO1.Ind")));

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
    for (int column = 0; column < 7; ++column) {
        const QString objectName = QStringLiteral("le_61850_client_pointfilter_%1").arg(column);
        QTRY_VERIFY_WITH_TIMEOUT(findItem(objectName), 1000);
        QVERIFY(findItem(objectName)->property("height").toReal() >= 20.0);
    }
    auto *descriptionFilter = findItem(QStringLiteral("le_61850_client_pointfilter_0"));
    descriptionFilter->setProperty("text", QStringLiteral("开关位置 1"));
    QVERIFY(QMetaObject::invokeMethod(descriptionFilter, "textEdited"));
    QTRY_COMPARE(controller->visiblePointCount(), 4);
    descriptionFilter->setProperty("text", QString());
    QVERIFY(QMetaObject::invokeMethod(descriptionFilter, "textEdited"));
    QTRY_COMPARE(controller->visiblePointCount(), 12);
    auto *clientHeader = findItem(QStringLiteral("header_61850_client_points_0"));
    QVERIFY(clientHeader);
    const qreal clientHeaderWidth = dragColumnDivider(window, clientHeader, 40);
    QTRY_VERIFY_WITH_TIMEOUT(clientHeader->width() > clientHeaderWidth + 30, 1000);

    const QImage capture = window.grabWindow();
    QVERIFY(!capture.isNull());
    QVERIFY(capture.save(QStringLiteral("iec61850-client-page.png")));

    QVERIFY(QMetaObject::invokeMethod(page.get(), "selectIed", Q_ARG(QVariant, 1)));
    QTRY_COMPARE(page->property("currentIedName").toString(), QStringLiteral("PT2201"));
    QCOMPARE(page->property("currentIedAddress").toString(), QStringLiteral("192.168.10.12"));
    QVERIFY(window.grabWindow().save(QStringLiteral("iec61850-client-ied2.png")));
    QVERIFY(QMetaObject::invokeMethod(page.get(), "selectIed", Q_ARG(QVariant, 0)));
    QTRY_COMPARE(page->property("currentIedName").toString(), QStringLiteral("PL2201"));

    QVERIFY(QMetaObject::invokeMethod(fullModelButton, "clicked"));
    QTRY_VERIFY(fullModelDialog->property("visible").toBool());
    QTest::qWait(100);
    QVERIFY(window.grabWindow().save(QStringLiteral("iec61850-client-fullmodel.png")));
    QVERIFY(QMetaObject::invokeMethod(fullModelDialog, "close"));

    Iec61850ServerController device;
    device.openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY_WITH_TIMEOUT(!device.loading(), 5000);
    QVERIFY2(device.hasModel(), qPrintable(device.errorText()));
    QTcpServer probe;
    QVERIFY(probe.listen(QHostAddress::LocalHost, 0));
    const quint16 devicePort = probe.serverPort();
    probe.close();
    QVERIFY2(device.start(QStringLiteral("127.0.0.1"), QString::number(devicePort)),
             qPrintable(device.errorText()));
    QTRY_VERIFY_WITH_TIMEOUT(device.running(), 5000);
    QVERIFY(controller->connectToIed(QStringLiteral("127.0.0.1"),
                                     QString::number(devicePort)));
    QTRY_VERIFY_WITH_TIMEOUT(controller->connected(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(!controller->busy(), 10000);
    QTRY_COMPARE_WITH_TIMEOUT(device.iedSessionCounts().value(QStringLiteral("PL2201")).toInt(),
                              1, 5000);
    QVERIFY(device.activeIedNames().contains(QStringLiteral("PL2201")));
    QVERIFY(QMetaObject::invokeMethod(categorySelector, "activated", Q_ARG(int, 0)));
    QTest::qWait(150);
    QVERIFY(window.grabWindow().save(QStringLiteral("iec61850-client-page.png")));
    QCOMPARE(connectButton->property("text").toString(), QStringLiteral("断开连接"));

    QVERIFY(QMetaObject::invokeMethod(categorySelector, "activated", Q_ARG(int, 1)));
    QTRY_COMPARE(categorySelector->property("currentIndex").toInt(), 1);
    auto *telemetryList = page->findChild<QObject *>(QStringLiteral("lsv_61850_client_telemetry"));
    QVERIFY(telemetryList);
    QTRY_COMPARE(controller->category(), 1);
    QCOMPARE(controller->visiblePointCount(), 8);
    QVERIFY(window.grabWindow().save(QStringLiteral("iec61850-client-telemetry.png")));

    QVERIFY(QMetaObject::invokeMethod(categorySelector, "activated", Q_ARG(int, 2)));
    QTRY_COMPARE(categorySelector->property("currentIndex").toInt(), 2);
    QTRY_COMPARE(controller->category(), 2);
    QCOMPARE(controller->visiblePointCount(), 2);
    QVERIFY(window.grabWindow().save(QStringLiteral("iec61850-client-controls.png")));
    auto *operateButton = page->findChild<QObject *>(QStringLiteral("btn_61850_client_operate"));
    auto *operateDialog = page->findChild<QObject *>(QStringLiteral("dlg_61850_client_operate"));
    QVERIFY(operateButton);
    QVERIFY(operateDialog);
    QVERIFY(operateButton->property("enabled").toBool());
    QVERIFY(QMetaObject::invokeMethod(operateButton, "clicked"));
    QTRY_VERIFY(operateDialog->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(operateDialog, "close"));

    QVERIFY(QMetaObject::invokeMethod(categorySelector, "activated", Q_ARG(int, 3)));
    QTRY_COMPARE(categorySelector->property("currentIndex").toInt(), 3);
    QTRY_COMPARE(controller->category(), 3);
    QCOMPARE(controller->visiblePointCount(), 2);
    QVERIFY(window.grabWindow().save(QStringLiteral("iec61850-client-adjust.png")));
    auto *adjustButton = page->findChild<QObject *>(QStringLiteral("btn_61850_client_adjust"));
    auto *adjustDialog = page->findChild<QObject *>(QStringLiteral("dlg_61850_client_adjust"));
    QVERIFY(adjustButton);
    QVERIFY(adjustDialog);
    QVERIFY(adjustButton->property("enabled").toBool());
    QVERIFY(QMetaObject::invokeMethod(adjustButton, "clicked"));
    QTRY_VERIFY(adjustDialog->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(adjustDialog, "close"));

    QVERIFY(QMetaObject::invokeMethod(reportButton, "clicked"));
    QTRY_VERIFY(page->property("reportsVisible").toBool());
    auto *reportHeader = findItem(QStringLiteral("header_61850_client_reports_0"));
    QVERIFY(reportHeader);
    const qreal reportHeaderWidth = dragColumnDivider(window, reportHeader, 40);
    QTRY_VERIFY_WITH_TIMEOUT(reportHeader->width() > reportHeaderWidth + 30, 1000);
    QVERIFY(window.grabWindow().save(QStringLiteral("iec61850-client-reports.png")));
    auto *subscribeButton = page->findChild<QObject *>(QStringLiteral("btn_61850_client_subscribe"));
    QVERIFY(subscribeButton);
    QVERIFY(subscribeButton->property("enabled").toBool());

    QQmlComponent workspaceComponent(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC61850/Iec61850Workspace.qml")));
    QScopedPointer<QObject> workspace(workspaceComponent.create());
    QVERIFY2(workspace, qPrintable(workspaceComponent.errorString()));
    auto *workspaceItem = qobject_cast<QQuickItem *>(workspace.get());
    QVERIFY(workspaceItem);
    QCOMPARE(workspace->property("currentTool").toString(), QStringLiteral("iec61850-client"));
    QVERIFY(workspace->findChild<Iec61850ClientController *>());
    QVERIFY(workspace->findChild<Iec61850ServerController *>());
    auto *logAnalysis = workspace->findChild<QObject *>(QStringLiteral("page_61850_loganalysis"));
    QVERIFY(logAnalysis);

    QQuickWindow workspaceWindow;
    workspaceWindow.resize(workspaceSize);
    workspaceItem->setParentItem(workspaceWindow.contentItem());
    workspaceItem->setSize(workspaceSize);
    workspaceWindow.show();
    QTest::qWait(200);
    QVERIFY(workspaceWindow.grabWindow().save(QStringLiteral("iec61850-client-workspace.png")));

    workspace->setProperty("currentTool", QStringLiteral("iec61850-server"));
    QTRY_COMPARE(workspace->property("currentTool").toString(),
                 QStringLiteral("iec61850-server"));
    workspace->setProperty("currentTool", QStringLiteral("iec61850-log"));
    QTRY_COMPARE(workspace->property("currentTool").toString(), QStringLiteral("iec61850-log"));
    QCOMPARE(logAnalysis->property("title").toString(),
             QStringLiteral("IEC 61850 communication log analysis"));
    controller->disconnectFromIed();
    device.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!device.running() && !device.busy(), 5000);
}

void ApplicationNavigationTest::expandedModulesRetranslateInPlace()
{
    QQmlEngine engine;
    auto *language = engine.singletonInstance<LanguageService *>("PowerComm.Services", "LanguageService");
    QVERIFY(language);
    QVERIFY(language->setLanguage("zh-CN"));
    QQmlComponent networkComponent(
        &engine, QUrl(QStringLiteral("qrc:/qt/qml/PowerCommTools/qml/pages/NetworkToolsPage.qml")));
    QScopedPointer<QObject> networkPage(networkComponent.create());
    QVERIFY2(networkPage, qPrintable(networkComponent.errorString()));
    auto *networkStart =
        networkPage->findChild<QObject *>(QStringLiteral("btn_network_start"));
    QVERIFY(networkStart);
    QCOMPARE(networkStart->property("text").toString(), QStringLiteral("开始检测"));
    networkPage->setProperty("currentTool", 1);

    QQmlComponent fileComponent(
        &engine, QUrl(QStringLiteral("qrc:/qt/qml/PowerCommTools/qml/pages/FileAnalysisWorkspacePage.qml")));
    QScopedPointer<QObject> filePage(fileComponent.create());
    QVERIFY2(filePage, qPrintable(fileComponent.errorString()));
    auto *openFile = filePage->findChild<QObject *>(QStringLiteral("btn_fileanalysis_open"));
    QVERIFY(openFile);
    QCOMPARE(openFile->property("text").toString(), QStringLiteral("打开文件"));
    const int tabCount = filePage->property("tabCount").toInt();

    QQmlComponent iec61850Component(
        &engine, QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC61850/Iec61850ClientPage.qml")));
    QScopedPointer<QObject> iec61850Page(iec61850Component.create());
    QVERIFY2(iec61850Page, qPrintable(iec61850Component.errorString()));
    auto *client = iec61850Page->findChild<Iec61850ClientController *>();
    auto *connectButton =
        iec61850Page->findChild<QObject *>(QStringLiteral("btn_61850_client_connect"));
    auto *localAddress =
        iec61850Page->findChild<QObject *>(QStringLiteral("cmb_61850_client_localaddress"));
    QVERIFY(client);
    QVERIFY(connectButton);
    QVERIFY(localAddress);
    QCOMPARE(client->stateText(), QStringLiteral("未连接"));
    QCOMPARE(localAddress->property("currentIndex").toInt(), 0);

    QVERIFY(language->setLanguage("en"));
    QTRY_COMPARE(networkStart->property("text").toString(), QStringLiteral("Start test"));
    QTRY_COMPARE(openFile->property("text").toString(), QStringLiteral("Open File"));
    QTRY_COMPARE(connectButton->property("text").toString(), QStringLiteral("Connect IED"));
    QTRY_COMPARE(client->stateText(), QStringLiteral("Disconnected"));
    QTRY_COMPARE(localAddress->property("displayText").toString(),
                 QStringLiteral("Automatically select the outbound network adapter"));
    QCOMPARE(networkPage->property("currentTool").toInt(), 1);
    QCOMPARE(filePage->property("tabCount").toInt(), tabCount);
    QCOMPARE(localAddress->property("currentIndex").toInt(), 0);
    QCOMPARE(iec61850Page->findChild<Iec61850ClientController *>(), client);

    QVERIFY(language->setLanguage("zh-CN"));
    QTRY_COMPARE(networkStart->property("text").toString(), QStringLiteral("开始检测"));
    QTRY_COMPARE(openFile->property("text").toString(), QStringLiteral("打开文件"));
    QTRY_COMPARE(client->stateText(), QStringLiteral("未连接"));
    QCOMPARE(networkPage->property("currentTool").toInt(), 1);
    QCOMPARE(filePage->property("tabCount").toInt(), tabCount);
}

void ApplicationNavigationTest::iec61850ServerRetranslatesWithModelLoaded()
{
    QTemporaryDir fixture;
    QVERIFY(fixture.isValid());
    QFile model(fixture.filePath("server-language.scd"));
    QVERIFY(model.open(QIODevice::WriteOnly));
    QVERIFY(model.write(iec61850WorkspaceScd()) > 0);
    model.close();

    QQmlEngine engine;
    auto *language = engine.singletonInstance<LanguageService *>("PowerComm.Services", "LanguageService");
    QVERIFY(language);
    QVERIFY(language->setLanguage("zh-CN"));
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC61850/Iec61850ServerPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(page.get());
    auto *controller = page->findChild<Iec61850ServerController *>();
    QVERIFY(item);
    QVERIFY(controller);
    QQuickWindow window;
    window.resize(1440, 900);
    item->setParentItem(window.contentItem());
    item->setSize(window.size());
    window.show();

    controller->openModel(QUrl::fromLocalFile(model.fileName()));
    QTRY_VERIFY(!controller->loading());
    QVERIFY2(controller->hasModel(), qPrintable(controller->errorText()));
    const auto ied = controller->currentIedName();
    QVERIFY(!ied.isEmpty());
    const int points = controller->pointCount();
    QVERIFY(points > 0);
    QVERIFY(!controller->running() && !controller->busy());
    QCOMPARE(controller->clientCount(), 0);

    const auto hasVisibleText = [](auto &&self, QQuickItem *root, const QString &text) -> bool {
        if (!root->isVisible()) return false;
        if (root->property("text").toString() == text) return true;
        for (auto *child : root->childItems())
            if (self(self, child, text)) return true;
        return false;
    };
    const auto hasText = [&](const QString &text) {
        return hasVisibleText(hasVisibleText, item, text);
    };
    QTRY_VERIFY(hasText(QStringLiteral("对象详情")));
    QTRY_VERIFY(hasText(QStringLiteral("报告状态")));
    QTRY_VERIFY(hasText(QStringLiteral("开关位置 1")));

    QVERIFY(language->setLanguage("en"));
    QTRY_VERIFY(hasText(QStringLiteral("Object details")));
    QTRY_VERIFY(hasText(QStringLiteral("Select a point")));
    QTRY_VERIFY(hasText(QStringLiteral("Report status")));
    QTRY_VERIFY(hasText(QStringLiteral("Report events")));
    QTRY_VERIFY(hasText(QStringLiteral("Not configured (select from SCD at startup)")));
    QVERIFY(!hasText(QStringLiteral("对象详情")));
    QVERIFY(hasText(QStringLiteral("开关位置 1"))); // SCL description is not user-interface text.
    QCOMPARE(controller->currentIedName(), ied);
    QCOMPARE(controller->pointCount(), points);
    QCOMPARE(controller->clientCount(), 0);
    QVERIFY(!controller->running() && !controller->busy());

    QVERIFY(language->setLanguage("zh-CN"));
    QTRY_VERIFY(hasText(QStringLiteral("对象详情")));
    QTRY_VERIFY(hasText(QStringLiteral("报告状态")));
    QCOMPARE(controller->currentIedName(), ied);
    QCOMPARE(controller->pointCount(), points);
    item->setParentItem(nullptr);
}

void ApplicationNavigationTest::languageSwitchPreservesConnectedWorkspace()
{
    QQmlEngine engine;
    auto *language = engine.singletonInstance<LanguageService *>("PowerComm.Services", "LanguageService");
    QVERIFY(language);
    QVERIFY(language->setLanguage("en"));
    QQmlComponent component(&engine, QUrl("qrc:/qt/qml/PowerCommTools/qml/AppPages.qml"));
    QScopedPointer<QObject> pages(component.create());
    QVERIFY2(pages, qPrintable(component.errorString()));
    const auto workspace = [&]() -> QObject * {
        QVariant index;
        if (!QMetaObject::invokeMethod(pages.get(), "indexOfPage", Q_RETURN_ARG(QVariant, index),
                                      Q_ARG(QVariant, QString("iec104")))) return nullptr;
        QVariant result;
        if (!QMetaObject::invokeMethod(pages.get(), "pageAt", Q_RETURN_ARG(QVariant, result),
                                      Q_ARG(QVariant, index))) return nullptr;
        return result.canConvert<QObject *>() ? result.value<QObject *>() : result.value<QJSValue>().toQObject();
    };
    QTRY_VERIFY(workspace());
    QObject *iec104 = workspace();
    auto *server = iec104->findChild<Iec104ServerController *>();
    auto *client = iec104->findChild<Iec104ClientController *>();
    QVERIFY(server);
    QVERIFY(client);
    auto *filter = iec104->findChild<QObject *>("tab_104_data_type");
    auto *connectButton = iec104->findChild<QObject *>("btn_104_connect");
    QVERIFY(filter);
    QVERIFY(connectButton);
    QTcpServer probe;
    QVERIFY(probe.listen(QHostAddress::LocalHost));
    const auto port = probe.serverPort();
    probe.close();
    {
        // 服务端点表只能通过导入建立，随后勾选该点用于上送。
        QTemporaryDir serverPoints;
        QVERIFY(serverPoints.isValid());
        const QString serverPointPath =
            serverPoints.filePath(QStringLiteral("serverpoints.csv"));
        QFile serverPointFile(serverPointPath);
        QVERIFY(serverPointFile.open(QIODevice::WriteOnly | QIODevice::Text));
        const QByteArray serverPointCsv = QByteArrayLiteral("ioa,name,type\n1001,breaker,YX\n");
        QCOMPARE(serverPointFile.write(serverPointCsv), qint64(serverPointCsv.size()));
        serverPointFile.close();
        QVERIFY(server->importPointTable(QUrl::fromLocalFile(serverPointPath)));
        QTRY_VERIFY(!server->importing());
    }
    server->selectPoint(1001, true);
    // 监听 IP 与公共地址属于仅当前会话生效的高级配置，先应用再启动监听。
    QVERIFY(server->applyAdvancedSettings(QStringLiteral("127.0.0.1"), 1).isEmpty());
    QVERIFY(server->start(QString::number(port), QStringLiteral("2")));
    QTRY_VERIFY(server->running());
    // connectToServer() requires a loaded client point table (guard added in
    // 633dff4). Import a matching YX point so general interrogation yields data.
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("clientpoints.csv"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Text));
        const QByteArray bytes = QByteArrayLiteral("ioa,name,type\n1001,breaker,YX\n");
        QCOMPARE(file.write(bytes), qint64(bytes.size()));
        file.close();
        QVERIFY(client->importPointTable(QUrl::fromLocalFile(path)));
        QTRY_VERIFY(!client->importing());
        QCOMPARE(client->pointDefinitionCount(), 1);
    }
    QVERIFY(client->connectToServer("127.0.0.1", port));
    QTRY_VERIFY(client->connected());
    QTRY_COMPARE(server->activeClientCount(), 1);
    QTRY_COMPARE(client->totalDataCount(), 1);
    QVERIFY(filter->setProperty("currentIndex", 0));
    QCOMPARE(client->typeFilter(), "yx");
    auto *data = client->realTimeDataModel();
    const int typeRole = data->roleNames().key("typeName");
    const int valueRole = data->roleNames().key("pointValue");
    const QString value = data->data(data->index(0, 0), valueRole).toString();
    QSignalSpy rowsChanged(data, &QAbstractItemModel::dataChanged);
    QSignalSpy rowsReset(data, &QAbstractItemModel::modelReset);
    for (int repeat = 0; repeat < 3; ++repeat) {
        QVERIFY(language->setLanguage("zh-CN"));
        QTRY_COMPARE(connectButton->property("text").toString(), QStringLiteral("断开连接"));
        QCOMPARE(client->stateText(), QStringLiteral("已连接"));
        QCOMPARE(server->stateText(), QStringLiteral("监听中"));
        QCOMPARE(data->data(data->index(0, 0), typeRole).toString(), QStringLiteral("遥信"));
        QVERIFY(language->setLanguage("en"));
        QTRY_COMPARE(connectButton->property("text").toString(), "Disconnect");
        QCOMPARE(client->stateText(), "Connected");
        QCOMPARE(server->stateText(), "Listening");
        QCOMPARE(data->data(data->index(0, 0), typeRole).toString(), "Indications");
        // SectionTabs 的 titles 保持源文，由页签按钮在委托内翻译，
        // 因此校验当前页签按钮的文本（retranslate 为异步事件，用 QTRY 等待）。
        auto *currentTab = filter->property("currentItem").value<QObject *>();
        QVERIFY(currentTab);
        QTRY_COMPARE(currentTab->property("text").toString(),
                     QStringLiteral("Indications"));
        QCOMPARE(filter->property("currentIndex").toInt(), 0);
        QCOMPARE(client->typeFilter(), "yx");
        QCOMPARE(workspace(), iec104);
        QCOMPARE(iec104->findChild<Iec104ClientController *>(), client);
        QCOMPARE(iec104->findChild<Iec104ServerController *>(), server);
        QCOMPARE(client->realTimeDataModel(), data);
        QCOMPARE(data->data(data->index(0, 0), valueRole).toString(), value);
        QCOMPARE(server->selectedCount(), 1);
        QCOMPARE(server->pointCount(), 1);
        QCOMPARE(server->activeClientCount(), 1);
        QVERIFY(client->connected());
    }
    QVERIFY(!rowsChanged.isEmpty());
    QVERIFY(rowsReset.isEmpty());
    client->disconnectFromServer();
    server->stop();
    QTRY_VERIFY(!server->running() && !server->busy());
}

void ApplicationNavigationTest::modbusNavigationRoutesSubPages()
{
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerCommTools/qml/AppPages.qml")));
    QScopedPointer<QObject> pages(component.create());
    QVERIFY2(pages, qPrintable(component.errorString()));

    const auto indexOf = [&](const QString &key) {
        QVariant result;
        if (!QMetaObject::invokeMethod(pages.get(), "indexOfPage",
                Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, key)))
            return -1;
        return result.toInt();
    };
    const auto pageAt = [&](int index) -> QObject * {
        QVariant result;
        if (!QMetaObject::invokeMethod(pages.get(), "pageAt",
                Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, index)))
            return nullptr;
        if (result.canConvert<QObject *>())
            return result.value<QObject *>();
        return result.value<QJSValue>().toQObject();
    };

    QVERIFY(indexOf(QStringLiteral("modbus")) >= 0);
    QTRY_VERIFY(pageAt(indexOf(QStringLiteral("modbus"))));
    QObject *modbus = pageAt(indexOf(QStringLiteral("modbus")));

    QSignalSpy navigationSpy(pages.get(), SIGNAL(navigate(int)));

    QVERIFY(QMetaObject::invokeMethod(pages.get(), "openPage",
                                     Q_ARG(QVariant, QStringLiteral("modbus-tcp"))));
    QCOMPARE(pages->property("currentModbusTool").toString(),
             QStringLiteral("modbus-tcp"));
    QCOMPARE(navigationSpy.count(), 1);
    QCOMPARE(navigationSpy.takeFirst().at(0).toInt(), indexOf(QStringLiteral("modbus")));
    QTRY_COMPARE(modbus->property("currentTool").toString(),
                 QStringLiteral("modbus-tcp"));
    QObject *modbusTcp = modbus->findChild<QObject *>(QStringLiteral("page_modbus_tcp"));
    QVERIFY(modbusTcp);
    QVERIFY(modbusTcp->findChild<QObject *>(QStringLiteral("pnl_modbus_tcp_connection")));
    QVERIFY(modbusTcp->findChild<QObject *>(QStringLiteral("pnl_modbus_tcp_requests")));
    QVERIFY(modbusTcp->findChild<QObject *>(QStringLiteral("pnl_modbus_tcp_response")));
    QVERIFY(modbusTcp->findChild<QObject *>(QStringLiteral("pnl_modbus_tcp_details")));
    QVERIFY(modbusTcp->findChild<QObject *>(QStringLiteral("pnl_modbus_tcp_log")));
    auto *modbusTcpController = modbusTcp->findChild<ModbusTcpController *>(
        QStringLiteral("controller_modbus_tcp"));
    QVERIFY(modbusTcpController);
    QVERIFY(!modbusTcpController->connected());
    QVERIFY(!modbusTcpController->connecting());
    QVERIFY(modbusTcpController->responseRows().isEmpty());
    QCOMPARE(modbusTcpController->selectedRequest().value(QStringLiteral("pduOffset")).toInt(), 0);
    QCOMPARE(modbusTcpController->logController()->protocolDisplayName(),
             QStringLiteral("Modbus TCP"));

    QVERIFY(QMetaObject::invokeMethod(pages.get(), "openPage",
                                     Q_ARG(QVariant, QStringLiteral("modbus-rtu"))));
    QCOMPARE(pages->property("currentModbusTool").toString(),
             QStringLiteral("modbus-rtu"));
    QCOMPARE(navigationSpy.count(), 1);
    QCOMPARE(navigationSpy.takeFirst().at(0).toInt(), indexOf(QStringLiteral("modbus")));
    QTRY_COMPARE(modbus->property("currentTool").toString(),
                 QStringLiteral("modbus-rtu"));
    QVERIFY(modbus->findChild<QObject *>(QStringLiteral("page_modbus_rtu")));
    QVERIFY(modbus->findChild<QObject *>(QStringLiteral("page_modbus_tcp")));

    QVERIFY(QMetaObject::invokeMethod(pages.get(), "openPage",
                                     Q_ARG(QVariant, QStringLiteral("modbus"))));
    QCOMPARE(navigationSpy.count(), 1);
    QCOMPARE(navigationSpy.takeFirst().at(0).toInt(), indexOf(QStringLiteral("modbus")));
}

void ApplicationNavigationTest::modbusRtuLayout()
{
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/Modbus/ModbusRtuPage.qml")));
    QScopedPointer<QObject> pageObject(component.create());
    QVERIFY2(pageObject, qPrintable(component.errorString()));

    auto *page = qobject_cast<QQuickItem *>(pageObject.get());
    QVERIFY(page);
    QQuickWindow window;
    window.resize(1440, 1024);
    page->setParentItem(window.contentItem());
    page->setSize(QSizeF(1440, 1024));
    window.show();
    QTest::qWait(180);

    auto *controller = page->findChild<ModbusRtuController *>();
    auto *requestList = page->findChild<QQuickItem *>(QStringLiteral("lsv_modbus_rtu_requests"));
    auto *responseList = page->findChild<QQuickItem *>(QStringLiteral("lsv_modbus_rtu_response"));
    auto *search = page->findChild<QObject *>(QStringLiteral("le_modbus_rtu_search"));
    auto *send = page->findChild<QObject *>(QStringLiteral("btn_modbus_rtu_send"));
    auto *connectButton = page->findChild<QObject *>(QStringLiteral("btn_modbus_rtu_connect"));
    auto *loadTemplates = page->findChild<QObject *>(QStringLiteral("btn_modbus_rtu_load_template"));
    auto *pollingSwitch = page->findChild<QObject *>(QStringLiteral("swt_modbus_rtu_polling"));
    auto *writeValues = page->findChild<QObject *>(QStringLiteral("le_modbus_rtu_write_values"));
    auto *title = page->findChild<QObject *>(QStringLiteral("lbl_modbus_rtu_request_title"));
    auto *logPanel = page->findChild<QQuickItem *>(QStringLiteral("pnl_modbus_rtu_log"));
    QVERIFY(controller);
    QVERIFY(requestList);
    QVERIFY(responseList);
    QVERIFY(search);
    QVERIFY(send);
    QVERIFY(connectButton);
    QVERIFY(loadTemplates);
    QVERIFY(pollingSwitch);
    QVERIFY(writeValues);
    QVERIFY(title);
    QVERIFY(logPanel);
    QCOMPARE(controller->connected(), false);
    QCOMPARE(controller->requests().size(), 4);
    QCOMPARE(controller->responseRows().size(), 0);
    QCOMPARE(controller->logController()->eventCount(), 0);
    QCOMPARE(controller->logController()->frameCount(), 0);
    QVERIFY(!controller->pollingReady());
    QCOMPARE(controller->requestPreviewHex(1, QStringLiteral("03"),
                                            QStringLiteral("40001"), 8, QString()),
             QStringLiteral("010300000008440C"));
    QCOMPARE(controller->requestPreviewHex(1, QStringLiteral("10"),
                                            QStringLiteral("40100"), 4,
                                            QStringLiteral("0, 0, 0, 0")),
             QStringLiteral("01100063000408000000000000000032FE"));
    QVERIFY(controller->requestPreviewHex(0, QStringLiteral("03"),
                                          QStringLiteral("40001"), 8, QString()).isEmpty());
    QTRY_COMPARE(requestList->property("count").toInt(), 4);
    QTRY_COMPARE(responseList->property("count").toInt(), 0);
    QCOMPARE(pollingSwitch->property("checked").toBool(), false);
    if (controller->availablePorts().isEmpty())
        QCOMPARE(connectButton->property("enabled").toBool(), false);
    QVERIFY(logPanel->height() >= 250);

    const QImage capture = window.grabWindow();
    QVERIFY(!capture.isNull());
    QCOMPARE(capture.size(), QSize(1440, 1024));
    QVERIFY(capture.save(QStringLiteral("modbus-rtu.png")));

    search->setProperty("text", QStringLiteral("功率"));
    QTRY_COMPARE(requestList->property("count").toInt(), 1);
    search->setProperty("text", QString());
    QTRY_COMPARE(requestList->property("count").toInt(), 4);

    controller->selectRequestByName(QStringLiteral("读取频率与功率因数"));
    QTRY_COMPARE(title->property("text").toString(), QStringLiteral("读取频率与功率因数"));
    QCOMPARE(controller->responseRows().size(), 0);
    QVERIFY(controller->addSelectedRequestToPolling());
    QVERIFY(controller->pollingReady());
    QCOMPARE(controller->pollingRequestName(), QStringLiteral("读取频率与功率因数"));
    controller->selectRequestByName(QStringLiteral("写入控制字"));
    QVERIFY(!controller->addSelectedRequestToPolling());
    QVERIFY(controller->pollingReady());
    QVERIFY(controller->statusText().contains(QStringLiteral("仅 03/04")));
    QVERIFY(QMetaObject::invokeMethod(loadTemplates, "clicked"));
    QTRY_COMPARE(controller->requests().size(), 4);
    QVERIFY(!controller->pollingReady());
    const int frameCount = controller->logController()->frameCount();
    QVERIFY(QMetaObject::invokeMethod(send, "clicked"));
    QTRY_VERIFY_WITH_TIMEOUT(!controller->sending(), 1000);
    QCOMPARE(controller->logController()->frameCount(), frameCount);
    QVERIFY(controller->statusText().contains(QStringLiteral("连接"))
            || controller->statusText().contains(QStringLiteral("串口")));
    QCOMPARE(send->property("enabled").toBool(), false);
    controller->setPortName(QStringLiteral("POWERCOMMTOOLS_INVALID_PORT"));
    controller->setBaudRate(19200);
    controller->setFrameFormat(QStringLiteral("8-E-1"));
    QCOMPARE(controller->portName(), QStringLiteral("POWERCOMMTOOLS_INVALID_PORT"));
    QCOMPARE(controller->baudRate(), 19200);
    QCOMPARE(controller->frameFormat(), QStringLiteral("8-E-1"));
    controller->toggleConnection();
    QCOMPARE(controller->connected(), false);
}

void ApplicationNavigationTest::compactTitleBarSettingsMenu()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/AppSupport/ProtocolApplicationWindow.qml")));
    QScopedPointer<QObject> object(component.create());
    QVERIFY2(object, qPrintable(component.errorString()));
    auto *window = qobject_cast<QQuickWindow *>(object.get());
    QVERIFY(window);
    window->setMinimumSize(QSize(1, 1));
    window->resize(640, 400);
    QTRY_COMPARE(window->size(), QSize(640, 400));
    auto *settings = window->findChild<QQuickItem *>(QStringLiteral("btn_window_settings"));
    auto *menu = window->findChild<QObject *>(QStringLiteral("mnu_window_settings"));
    auto *about = window->findChild<QObject *>(QStringLiteral("dlg_window_about"));
    QVERIFY(settings && menu && about);

    QVERIFY(QMetaObject::invokeMethod(settings, "clicked"));
    QTRY_VERIFY(menu->property("opened").toBool());
    auto *viewport = menu->property("contentItem").value<QQuickItem *>();
    QVERIFY(viewport);
    auto *aboutButton = findVisualItem(viewport, QStringLiteral("btn_window_about"));
    QVERIFY(aboutButton);
    const auto viewportBottom = [&] {
        return viewport->mapToScene(QPointF(0, viewport->height())).y();
    };
    const auto buttonBottom = [&] {
        return aboutButton->mapToScene(QPointF(0, aboutButton->height())).y();
    };
    QTRY_VERIFY(viewportBottom() < window->height());
    QVERIFY(viewport->property("contentHeight").toReal() > viewport->height());
    QVERIFY(buttonBottom() > viewportBottom());

    // Keyboard traversal must reveal the focused item instead of focusing it offscreen.
    aboutButton->forceActiveFocus(Qt::TabFocusReason);
    QTRY_VERIFY(aboutButton->hasActiveFocus());
    QTRY_VERIFY(viewport->property("contentY").toReal() > 0);
    QTRY_VERIFY(buttonBottom() <= viewportBottom() + 1);
    QVERIFY(QMetaObject::invokeMethod(aboutButton, "clicked"));
    QTRY_VERIFY(!menu->property("visible").toBool());
    QTRY_VERIFY(about->property("visible").toBool());
}

void ApplicationNavigationTest::themeMenuDismissesOutsideAndOnEscape()
{
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData(R"(
        import QtQuick
        import QtQuick.Controls
        import PowerComm.AppSupport

        ApplicationWindow {
            width: 640
            height: 420
            visible: true
            property int underlyingClicks: 0

            Button {
                x: 25
                y: 85
                width: 90
                height: 40
                onClicked: ++underlyingClicks
            }

            ThemeMenuButton { x: 540; y: 8 }
        }
    )", QUrl());
    QScopedPointer<QObject> object(component.create());
    QVERIFY2(object, qPrintable(component.errorString()));
    auto *window = qobject_cast<QQuickWindow *>(object.get());
    QVERIFY(window);
    auto *menu = window->findChild<QObject *>(QStringLiteral("mnu_window_theme"));
    QVERIFY(menu);

    const QPoint menuButton(560, 24);
    const QPoint outside(60, 105);
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, menuButton);
    QTRY_VERIFY(menu->property("opened").toBool());
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, outside);
    QTRY_VERIFY(!menu->property("visible").toBool());
    QCOMPARE(window->property("underlyingClicks").toInt(), 0);

    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, outside);
    QTRY_COMPARE(window->property("underlyingClicks").toInt(), 1);
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, menuButton);
    QTRY_VERIFY(menu->property("opened").toBool());
    QTest::keyClick(window, Qt::Key_Escape);
    QTRY_VERIFY(!menu->property("visible").toBool());

    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, menuButton);
    QTRY_VERIFY(menu->property("opened").toBool());
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, menuButton);
    QTRY_VERIFY(!menu->property("visible").toBool());
}

void ApplicationNavigationTest::titleBarThemeMenuSwitchesModes()
{
    const QVariantList options = {
        QVariantMap{
            {QStringLiteral("modeId"), QStringLiteral("iec104-client")},
            {QStringLiteral("title"), QStringLiteral("客户端调试")},
            {QStringLiteral("description"), QStringLiteral("主题切换用例")},
            {QStringLiteral("iconName"), QStringLiteral("computer")},
            {QStringLiteral("actionText"), QStringLiteral("进入客户端")}}
    };

    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/AppSupport/ProtocolApplicationWindow.qml")));
    QScopedPointer<QObject> object(component.createWithInitialProperties({
        {QStringLiteral("applicationTitle"), QStringLiteral("PowerComm104")},
        {QStringLiteral("selectedModeId"), QStringLiteral("iec104-client")},
        {QStringLiteral("modeOptions"), options}
    }));
    QVERIFY2(object, qPrintable(component.errorString()));
    auto *window = qobject_cast<QQuickWindow *>(object.get());
    QVERIFY(window);

    auto *theme = engine.singletonInstance<QObject *>(
        QStringLiteral("PowerComm.Controls"), QStringLiteral("Theme"));
    auto *themeService = engine.singletonInstance<ThemeService *>(
        QStringLiteral("PowerComm.Services"), QStringLiteral("ThemeService"));
    QVERIFY(theme);
    QVERIFY(themeService);

    // 主题已并入设置弹窗，标题栏只保留一个设置入口。
    auto *settingsButton = window->findChild<QQuickItem *>(
        QStringLiteral("btn_window_settings"));
    auto *menu = window->findChild<QObject *>(QStringLiteral("mnu_window_settings"));
    QVERIFY(settingsButton);
    QVERIFY(menu);
    QVERIFY(!window->findChild<QQuickItem *>(QStringLiteral("btn_window_theme")));
    QVERIFY(settingsButton->property("windowControlStyle").toBool());

    const auto themeItem = [menu](const QString &modeId) {
        auto *content = menu->property("contentItem").value<QQuickItem *>();
        return content
            ? findVisualItem(content, QStringLiteral("mni_theme_") + modeId)
            : nullptr;
    };

    // 窗口启动时把持久化模式同步进 Theme 单例（全新设置环境默认浅色）。
    QTRY_COMPARE(theme->property("mode").toString(), themeService->mode());
    QCOMPARE(themeService->mode(), QStringLiteral("light"));
    const QColor lightBackground = theme->property("windowBackground").value<QColor>();
    QCOMPARE(lightBackground, QColor(QStringLiteral("#f3f8ff")));
    QVERIFY(!theme->property("darkPalette").toBool());

    // 打开设置并切换到深色：色板、服务与持久化同步更新，并影响原生边框。
    QVERIFY(QMetaObject::invokeMethod(settingsButton, "clicked"));
    QTRY_VERIFY(menu->property("visible").toBool());
    auto *darkItem = themeItem(QStringLiteral("dark"));
    QVERIFY(darkItem);
    QVERIFY(themeItem(QStringLiteral("standard")));
    QVERIFY(themeItem(QStringLiteral("light")));
    QVERIFY(QMetaObject::invokeMethod(darkItem, "clicked"));
    // 选中即应用并收起设置弹窗，避免遮住刚切换的界面。
    QTRY_VERIFY(!menu->property("visible").toBool());
    QTRY_COMPARE(theme->property("mode").toString(), QStringLiteral("dark"));
    QCOMPARE(themeService->mode(), QStringLiteral("dark"));
    QCOMPARE(theme->property("windowBackground").value<QColor>(),
             QColor(QStringLiteral("#10161f")));
    QVERIFY(lightBackground
            != theme->property("windowBackground").value<QColor>());
    QCOMPARE(SettingsService::readGroup(QStringLiteral("interface"))
                  .value(QStringLiteral("themeMode")).toString(),
             QStringLiteral("dark"));

    const auto windowChromeDarkFrame = [window] {
        const auto chromeChildren = window->findChildren<QObject *>();
        for (QObject *child : chromeChildren) {
            if (QLatin1String(child->metaObject()->className())
                    == QLatin1String("WindowChrome")) {
                return child->property("darkFrame").toBool();
            }
        }
        return false;
    };
    QVERIFY(windowChromeDarkFrame());

    // 再切到标准（科技蓝）：同为深海军蓝色板，原生边框保持深色；非法模式被拒绝。
    QVERIFY(QMetaObject::invokeMethod(settingsButton, "clicked"));
    QTRY_VERIFY(menu->property("visible").toBool());
    auto *standardItem = themeItem(QStringLiteral("standard"));
    QVERIFY(standardItem);
    QVERIFY(QMetaObject::invokeMethod(standardItem, "clicked"));
    QTRY_VERIFY(!menu->property("visible").toBool());
    QTRY_COMPARE(theme->property("mode").toString(), QStringLiteral("standard"));
    QCOMPARE(theme->property("windowBackground").value<QColor>(),
             QColor(QStringLiteral("#172f5d")));
    QVERIFY(theme->property("darkPalette").toBool());
    QVERIFY(windowChromeDarkFrame());
    QVERIFY(!themeService->setMode(QStringLiteral("neon")));
    QCOMPARE(themeService->mode(), QStringLiteral("standard"));

    // 恢复浅色，避免影响后续用例与下次运行。
    QVERIFY(QMetaObject::invokeMethod(settingsButton, "clicked"));
    QTRY_VERIFY(menu->property("visible").toBool());
    auto *lightItem = themeItem(QStringLiteral("light"));
    QVERIFY(lightItem);
    QVERIFY(QMetaObject::invokeMethod(lightItem, "clicked"));
    QTRY_VERIFY(!menu->property("visible").toBool());
    QTRY_COMPARE(theme->property("mode").toString(), QStringLiteral("light"));
    QCOMPARE(SettingsService::readGroup(QStringLiteral("interface"))
                  .value(QStringLiteral("themeMode")).toString(),
             QStringLiteral("light"));

    // 单流程独立工具可限制主题集并省略模式选择标题。
    QVERIFY(themeService->setMode(QStringLiteral("standard")));
    QQmlComponent restrictedComponent(&engine, QUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/AppSupport/ProtocolApplicationWindow.qml")));
    QScopedPointer<QObject> restrictedObject(
        restrictedComponent.createWithInitialProperties({
            {QStringLiteral("applicationTitle"), QStringLiteral("PowerComm104Test")},
            {QStringLiteral("themeModes"),
             QVariantList{QStringLiteral("light"), QStringLiteral("dark")}}
        }));
    QVERIFY2(restrictedObject, qPrintable(restrictedComponent.errorString()));
    auto *restrictedWindow = qobject_cast<QQuickWindow *>(restrictedObject.get());
    QVERIFY(restrictedWindow);
    QCOMPARE(restrictedWindow->property("titleBarText").toString(),
             QStringLiteral("PowerComm104Test"));
    QTRY_COMPARE(themeService->mode(), QStringLiteral("light"));
    auto *restrictedButton = restrictedWindow->findChild<QQuickItem *>(
        QStringLiteral("btn_window_settings"));
    auto *restrictedMenu = restrictedWindow->findChild<QObject *>(
        QStringLiteral("mnu_window_settings"));
    QVERIFY(restrictedButton);
    QVERIFY(restrictedMenu);
    QVERIFY(QMetaObject::invokeMethod(restrictedButton, "clicked"));
    QTRY_VERIFY(restrictedMenu->property("visible").toBool());
    auto *restrictedContent = restrictedMenu->property("contentItem").value<QQuickItem *>();
    QVERIFY(restrictedContent);
    QVERIFY(!findVisualItem(restrictedContent, QStringLiteral("mni_theme_standard")));
    QVERIFY(findVisualItem(restrictedContent, QStringLiteral("mni_theme_light")));
    QVERIFY(findVisualItem(restrictedContent, QStringLiteral("mni_theme_dark")));
}

void ApplicationNavigationTest::managedToolHidesThemeButKeepsOtherSettings()
{
    QQmlEngine engine;
    auto *themeService = engine.singletonInstance<ThemeService *>("PowerComm.Services", "ThemeService");
    QVERIFY(themeService);
    QVERIFY(themeService->applyWorkbenchMode(QStringLiteral("dark")));
    auto *languageService = engine.singletonInstance<LanguageService *>("PowerComm.Services", "LanguageService");
    QVERIFY(languageService);
    QVERIFY(languageService->applyWorkbenchLanguage(QStringLiteral("system"), QStringLiteral("en")));

    QQmlComponent component(&engine, QUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/AppSupport/ProtocolApplicationWindow.qml")));
    QScopedPointer<QObject> window(component.create());
    QVERIFY2(window, qPrintable(component.errorString()));
    auto *button = window->findChild<QQuickItem *>(QStringLiteral("btn_window_settings"));
    auto *menu = window->findChild<QObject *>(QStringLiteral("mnu_window_settings"));
    QVERIFY(button && menu);
    QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
    QTRY_VERIFY(menu->property("visible").toBool());
    auto *content = menu->property("contentItem").value<QQuickItem *>();
    QVERIFY(content);
    for (const auto &mode : {QStringLiteral("standard"), QStringLiteral("light"), QStringLiteral("dark")}) {
        auto *item = findVisualItem(content, QStringLiteral("mni_theme_") + mode);
        QVERIFY(item);
        QVERIFY(!item->isVisible());
    }
    auto *language = findVisualItem(content, QStringLiteral("cmb_window_language"));
    auto *logs = findVisualItem(content, QStringLiteral("btn_window_openlogs"));
    QVERIFY(language);
    QVERIFY(!language->isVisible());
    QVERIFY(logs && logs->isVisible());
}

void ApplicationNavigationTest::titleBarSettingsMenuSwitchesLanguage()
{
    // 独立程序不加载完整工具集的设置页：语言只能在标题栏设置弹窗里切换，
    // 这里验证入口存在、原地刷新文字并持久化选择。
    const QVariantList options = {
        QVariantMap{
            {QStringLiteral("modeId"), QStringLiteral("iec104-client")},
            {QStringLiteral("title"), QStringLiteral("客户端调试")},
            {QStringLiteral("description"), QStringLiteral("标题栏语言用例")},
            {QStringLiteral("iconName"), QStringLiteral("computer")},
            {QStringLiteral("actionText"), QStringLiteral("进入客户端")}}
    };

    QQmlEngine engine;
    auto *language = engine.singletonInstance<LanguageService *>(
        QStringLiteral("PowerComm.Services"), QStringLiteral("LanguageService"));
    QVERIFY(language);
    // 前序用例可能已切换到英文，这里先固定中文再检查下拉初值。
    QVERIFY(language->setLanguage(QStringLiteral("zh-CN")));

    QQmlComponent component(&engine, QUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/AppSupport/ProtocolApplicationWindow.qml")));
    QScopedPointer<QObject> object(component.createWithInitialProperties({
        {QStringLiteral("applicationTitle"), QStringLiteral("PowerComm104")},
        {QStringLiteral("selectedModeId"), QStringLiteral("iec104-client")},
        {QStringLiteral("modeOptions"), options}
    }));
    QVERIFY2(object, qPrintable(component.errorString()));
    auto *window = qobject_cast<QQuickWindow *>(object.get());
    QVERIFY(window);

    auto *settingsButton = window->findChild<QQuickItem *>(
        QStringLiteral("btn_window_settings"));
    auto *settingsMenu = window->findChild<QObject *>(
        QStringLiteral("mnu_window_settings"));
    auto *languageBox = window->findChild<QObject *>(
        QStringLiteral("cmb_window_language"));
    QVERIFY(settingsButton);
    QVERIFY(settingsMenu);
    QVERIFY(languageBox);
    // 语言入口不依赖文档按钮是否显示。
    QVERIFY(settingsButton->property("visible").toBool());
    QCOMPARE(settingsButton->property("windowControlStyle").toBool(), true);

    QCOMPARE(languageBox->property("currentIndex").toInt(), 1);
    QTRY_COMPARE(window->property("titleBarText").toString(),
                 QStringLiteral("PowerComm104 · 选择工作模式"));

    QVERIFY(QMetaObject::invokeMethod(settingsButton, "clicked"));
    QTRY_VERIFY(settingsMenu->property("visible").toBool());

    // 同一个设置弹窗还提供主题与日志诊断入口，独立程序无需再打开完整设置页。
    auto *settingsContent = settingsMenu->property("contentItem").value<QQuickItem *>();
    QVERIFY(settingsContent);
    QVERIFY(findVisualItem(settingsContent, QStringLiteral("mni_theme_dark")));
    QVERIFY(window->findChild<QObject *>(QStringLiteral("btn_window_openlogs")));
    QVERIFY(window->findChild<QObject *>(QStringLiteral("btn_window_exportdiagnostics")));
    QVERIFY(window->findChild<QObject *>(QStringLiteral("dlg_window_diagnosticbundle")));

    const auto selectLanguage = [languageBox](int index) {
        languageBox->setProperty("currentIndex", index);
        return QMetaObject::invokeMethod(languageBox, "activated", Q_ARG(int, index));
    };

    QVERIFY(selectLanguage(2));
    // 选中语言即应用并收起设置弹窗。
    QTRY_VERIFY(!settingsMenu->property("visible").toBool());
    QTRY_COMPARE(language->language(), QStringLiteral("en"));
    QTRY_COMPARE(window->property("titleBarText").toString(),
                 QStringLiteral("PowerComm104 · Choose workspace"));
    auto *titleLabel = window->findChild<QQuickItem *>(
        QStringLiteral("lbl_application_title"));
    QVERIFY(titleLabel);
    QTRY_COMPARE(titleLabel->property("text").toString(),
                 QStringLiteral("PowerComm104 · Choose workspace"));
    QCOMPARE(SettingsService::readGroup(QStringLiteral("interface"))
                 .value(QStringLiteral("language")).toString(),
             QStringLiteral("en"));

    auto *appVersion = window->findChild<QObject *>(QStringLiteral("lbl_window_appversion"));
    QVERIFY(appVersion);
    QTRY_COMPARE(appVersion->property("text").toString(),
                 QStringLiteral("Version %1").arg(QCoreApplication::applicationVersion()));

    // 选项值保持稳定，只有显示文字随语言变化。
    languageBox->setProperty("currentIndex", 0);
    QTRY_COMPARE(languageBox->property("displayText").toString(),
                 QStringLiteral("Follow system"));
    languageBox->setProperty("currentIndex", 2);

    QVERIFY(QMetaObject::invokeMethod(settingsButton, "clicked"));
    QTRY_VERIFY(settingsMenu->property("visible").toBool());
    QVERIFY(selectLanguage(1));
    QTRY_VERIFY(!settingsMenu->property("visible").toBool());
    QTRY_COMPARE(language->language(), QStringLiteral("zh-CN"));
    QTRY_COMPARE(window->property("titleBarText").toString(),
                 QStringLiteral("PowerComm104 · 选择工作模式"));

    QCOMPARE(languageBox->property("count").toInt(), 6);
    const QStringList newLanguages = {QStringLiteral("ja"), QStringLiteral("ko"), QStringLiteral("fr")};
    const QStringList nativeNames = {QStringLiteral("日本語"), QStringLiteral("한국어"), QStringLiteral("Français")};
    for (int offset = 0; offset < newLanguages.size(); ++offset) {
        QVERIFY(QMetaObject::invokeMethod(settingsButton, "clicked"));
        QTRY_VERIFY(settingsMenu->property("visible").toBool());
        QVERIFY(selectLanguage(3 + offset));
        QTRY_VERIFY(!settingsMenu->property("visible").toBool());
        QCOMPARE(language->language(), newLanguages.at(offset));
        QCOMPARE(languageBox->property("displayText").toString(), nativeNames.at(offset));
        const auto translated = QCoreApplication::translate("ProtocolApplicationWindow",
                                                             "选择工作模式");
        QVERIFY(translated != QStringLiteral("Choose workspace"));
        QTRY_COMPARE(window->property("titleBarText").toString(),
                     QStringLiteral("PowerComm104 · %1").arg(translated));
    }
    QVERIFY(QMetaObject::invokeMethod(settingsButton, "clicked"));
    QTRY_VERIFY(settingsMenu->property("visible").toBool());
    QVERIFY(selectLanguage(1));
    QTRY_VERIFY(!settingsMenu->property("visible").toBool());

    QVERIFY(QMetaObject::invokeMethod(settingsButton, "clicked"));
    QTRY_VERIFY(settingsMenu->property("visible").toBool());

    // 关于信息单独成小弹窗，从设置弹窗底部进入。
    auto *aboutButton = window->findChild<QObject *>(QStringLiteral("btn_window_about"));
    auto *aboutDialog = window->findChild<QObject *>(QStringLiteral("dlg_window_about"));
    QVERIFY(aboutButton);
    QVERIFY(aboutDialog);
    QVERIFY(!aboutDialog->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(aboutButton, "clicked"));
    QTRY_VERIFY(aboutDialog->property("visible").toBool());
    QTRY_VERIFY(!settingsMenu->property("visible").toBool());

    auto *appName = window->findChild<QObject *>(QStringLiteral("lbl_window_appname"));
    auto *logPath = window->findChild<QObject *>(QStringLiteral("lbl_window_logpath"));
    QVERIFY(appName);
    QVERIFY(logPath);
    QCOMPARE(appName->property("text").toString(),
             window->property("applicationTitle").toString());
    QCOMPARE(appVersion->property("text").toString(),
             QStringLiteral("版本 %1").arg(QCoreApplication::applicationVersion()));
    QVERIFY(!logPath->property("text").toString().isEmpty());
    QVERIFY(QMetaObject::invokeMethod(aboutDialog, "close"));
    QTRY_VERIFY(!aboutDialog->property("visible").toBool());
}

void ApplicationNavigationTest::themePalettesExposeMatchingTokens()
{
    // Theme 单例按 mode 取色，色板缺键会得到 undefined 且无编译期报错；
    // 这里校验三套色板暴露完全相同的 token 集合，且取值均为合法颜色。
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData(R"(
import QtQuick
import PowerComm.Controls

QtObject {
    readonly property string tokenError: {
        const modes = Object.keys(Theme.palettes)
        if (modes.length !== 3)
            return "色板数量异常：" + modes.length
        const reference = Object.keys(Theme.palettes.light)
        for (let index = 0; index < modes.length; ++index) {
            const mode = modes[index]
            const palette = Theme.palettes[mode]
            if (Object.keys(palette).length !== reference.length)
                return mode + " 色板令牌数量与 light 不一致"
            for (let token = 0; token < reference.length; ++token) {
                const name = reference[token]
                if (!(name in palette))
                    return mode + " 色板缺少令牌 " + name
                if (!/^#[0-9a-fA-F]{6}$/.test(palette[name]))
                    return mode + "." + name + " 不是合法颜色：" + palette[name]
            }
        }
        return "ok"
    }
}
)", QUrl(QStringLiteral("qrc:/qt/qml/PowerCommTests/ThemePaletteProbe.qml")));
    QScopedPointer<QObject> probe(component.create());
    QVERIFY2(probe, qPrintable(component.errorString()));

    const QString result = probe->property("tokenError").toString();
    QVERIFY2(result == QStringLiteral("ok"), qPrintable(result));
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
#ifdef Q_OS_WIN
    const QString fonts = qEnvironmentVariable("WINDIR") + QStringLiteral("/Fonts/");
    QFontDatabase::addApplicationFont(fonts + QStringLiteral("msyh.ttc"));
    QFontDatabase::addApplicationFont(fonts + QStringLiteral("SegoeIcons.ttf"));
    app.setFont(QFont(QStringLiteral("Microsoft YaHei")));
#endif
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTests"));
    QCoreApplication::setApplicationName(QStringLiteral("ApplicationNavigation"));
    QTemporaryDir settings;
    if (!settings.isValid()) return 1;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
    SettingsService::writeGroup("interface", {{"language", "zh-CN"}});
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    ApplicationNavigationTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstapplicationnavigation.moc"
