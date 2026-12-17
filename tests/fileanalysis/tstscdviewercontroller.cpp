#include <QtTest>
#include <algorithm>

#include "scdviewercontroller.h"
#include "filebrowsercontroller.h"
#include "fileanalysissession.h"
#include "dwgscene.h"
#include "dwgcanvas.h"

#include <QScopeGuard>
#include <QSemaphore>
#include <QThreadPool>
#include <QtConcurrentRun>

#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <xlsxdocument.h>

class ScdViewerControllerTest : public QObject
{
    Q_OBJECT

private slots:
    void retainsSvgFrameDuringZoom();
    void rendersSvgDetailAtCurrentZoom();
    void previewsSvgAndSwitchesViews();
    void browsesComtradeAndSvg();
    void browsesCsvAndCcd();
    void rejectsInvalidNewFormats();
    void parsesDxfDrawingScene();
    void acceptsDwgHeader();
    void loadsProvidedDwgSamples();
    void loadsAndBrowsesModel();
    void showsCommunicationAddresses();
    void filtersTree();
    void rejectsUnsupportedAndMalformedFiles();
    void browsesRcdFile();
    void browsesCimeFile();
    void browsesMasterStationWorkbook();
    void validatesAndLocatesIssues();
    void createsFileAnalysisPage();
    void sessionRoutesFormatsAndPreservesRejectedDocument();
    void sessionRejectsChangesDuringLoad();
    void sessionReportsParseFailures();
    void opensMultipleDocumentTabs();
    void comparesSclIdentities();
    void opensSclComparisonAndLocatesSource();
    void opensValidationPanelAndLocatesIssue();
    void resizesFileAnalysisColumns();
    void capturesStructuredBrowserPages();
};

namespace {

QString visualQaOutputDirectory()
{
    return QString::fromUtf8(POWERCOMMTOOLS_TEST_ARTIFACT_DIR);
}

bool openPageFile(QObject *page, const QUrl &url)
{
    QVariant accepted;
    return QMetaObject::invokeMethod(page, "openSelectedFile",
                                    Q_RETURN_ARG(QVariant, accepted), Q_ARG(QVariant, url))
           && accepted.toBool();
}

QString writeScd(QTemporaryDir &directory, const QString &name, const QByteArray &contents)
{
    const QString path = directory.filePath(name);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(contents) != contents.size())
        return {};
    file.close();
    return path;
}

QByteArray validScd()
{
    return R"(<SCL xmlns="http://www.iec.ch/61850/2003/SCL" version="2007" revision="B">
<Header id="browser" version="1" revision="0"/>
<Communication><SubNetwork name="StationBus" type="8-MMS"><ConnectedAP iedName="P_MU01" apName="AP1">
<Address><P type="IP">192.168.1.20</P><P type="IP-SUBNET">255.255.255.0</P></Address>
</ConnectedAP></SubNetwork></Communication>
<IED name="P_MU01" manufacturer="PowerComm" type="MU" configVersion="2.1">
<AccessPoint name="AP1"><Server><LDevice inst="LD0" desc="Measurements">
<LN0 lnClass="LLN0" inst="" lnType="LLN0-T"><DataSet name="DS_MU01_MX">
<FCDA ldInst="LD0" lnClass="MMXU" lnInst="1" fc="MX" doName="A" daName="phsA.cVal.mag.f"/>
</DataSet><ReportControl name="RP_MMXU1" rptID="RP_MMXU1" datSet="DS_MU01_MX" buffered="false"
 confRev="1"><TrgOps dchg="true" gi="true"/><OptFields seqNum="true"/></ReportControl></LN0>
<LN lnClass="MMXU" inst="1" lnType="MMXU-T" desc="Measurements"><DOI name="A" desc="相电流"/></LN>
</LDevice></Server></AccessPoint></IED>
<DataTypeTemplates><LNodeType id="LLN0-T" lnClass="LLN0"/>
<LNodeType id="MMXU-T" lnClass="MMXU"><DO name="A" type="WYE-T"/></LNodeType>
<DOType id="WYE-T" cdc="WYE"><SDO name="phsA" type="CMV-T"/></DOType>
<DOType id="CMV-T" cdc="CMV"><DA name="cVal" fc="MX" bType="Struct" type="Vector-T"/></DOType>
<DAType id="Vector-T"><BDA name="mag" bType="Struct" type="Analogue-T"/></DAType>
<DAType id="Analogue-T"><BDA name="f" bType="FLOAT32"/></DAType>
</DataTypeTemplates></SCL>)";
}

QQuickItem *findVisualItem(QQuickItem *root, const QString &objectName)
{
    if (!root)
        return nullptr;
    if (root->objectName() == objectName && root->isVisible()
        && root->width() > 0 && root->height() > 0)
        return root;
    for (QQuickItem *child : root->childItems()) {
        if (QQuickItem *match = findVisualItem(child, objectName))
            return match;
    }
    return nullptr;
}

} // namespace

void ScdViewerControllerTest::retainsSvgFrameDuringZoom()
{
    QTemporaryDir directory;
    QByteArray svg = "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"800\" height=\"800\">"
                     "<rect width=\"800\" height=\"800\" fill=\"navy\"/>";
    // Make asynchronous replacement last across frames, so clearing the old texture
    // is observable rather than hidden by an almost instantaneous decode.
    for (int i = 0; i < 1200; ++i)
        svg += "<path d=\"M0 0L800 800\" stroke=\"navy\"/>";
    svg += "</svg>";
    const QString path = writeScd(directory, "continuous.svg", svg);
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/FileAnalysis/qml/components/SvgFileBrowser.qml")));
    QScopedPointer<QObject> object(component.createWithInitialProperties({{"source", QUrl::fromLocalFile(path)}}));
    QVERIFY2(object, qPrintable(component.errorString()));
    auto *browser = qobject_cast<QQuickItem *>(object.data());
    QVERIFY(browser);
    QQuickWindow window;
    window.resize(800, 650);
    browser->setParentItem(window.contentItem());
    browser->setSize(QSizeF(800, 650));
    window.show();
    auto *region = browser->findChild<QQuickItem *>("img_svg_visible_region");
    auto *busy = browser->findChild<QQuickItem *>("busy_svg_initial_load");
    QVERIFY(region && busy);
    QTRY_COMPARE_WITH_TIMEOUT(region->property("status").toInt(), 1, 5000);
    QTRY_VERIFY(browser->property("hasFrame").toBool());
    int loadingFrames = 0;
    for (int i = 0; i < 6; ++i) {
        QVERIFY(QMetaObject::invokeMethod(browser, "zoomBy", Q_ARG(QVariant, QVariant(i % 2 ? 0.9 : 1.2))));
        // Process the pending image request, but do not wait for it to complete.
        QCoreApplication::processEvents();
        if (region->property("status").toInt() == 2) ++loadingFrames;
        QVERIFY(!busy->isVisible());
        auto grab = region->grabToImage();
        QVERIFY(grab);
        QSignalSpy captured(grab.data(), &QQuickItemGrabResult::ready);
        QVERIFY(captured.wait(5000));
        const QImage frame = grab->image();
        QVERIFY(!frame.isNull());
        QVERIFY2(qAlpha(frame.pixel(frame.width() / 2, frame.height() / 2)) > 250,
                 "SVG became transparent while its replacement was loading");
    }
    QVERIFY2(loadingFrames > 0, "The test must observe asynchronous loading during zoom");
    QTRY_COMPARE_WITH_TIMEOUT(region->property("status").toInt(), 1, 5000);
    browser->setProperty("source", QUrl());
    QTRY_VERIFY(!browser->property("hasFrame").toBool());
    QTRY_COMPARE(region->property("source").toUrl(), QUrl());
}

void ScdViewerControllerTest::rendersSvgDetailAtCurrentZoom()
{
    QTemporaryDir directory;
    // At fit scale the line is subpixel; at 16x it must be rendered as a solid line,
    // rather than enlarging the faint pixels of a fixed-size whole-document bitmap.
    const QString path = writeScd(directory, "fine.svg",
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"100000\" height=\"100000\">"
        "<rect width=\"100000\" height=\"100000\" fill=\"white\"/>"
        "<path d=\"M0 50000H100000\" stroke=\"black\" stroke-width=\"40\"/></svg>");
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/FileAnalysis/qml/components/SvgFileBrowser.qml")));
    QScopedPointer<QObject> object(component.createWithInitialProperties({{"source", QUrl::fromLocalFile(path)}}));
    QVERIFY2(object, qPrintable(component.errorString()));
    auto *browser = qobject_cast<QQuickItem *>(object.data());
    QVERIFY(browser);
    QQuickWindow window;
    window.resize(800, 650);
    browser->setParentItem(window.contentItem());
    browser->setSize(QSizeF(800, 650));
    window.show();
    QTRY_VERIFY_WITH_TIMEOUT(browser->property("ready").toBool(), 5000);
    QVERIFY(QMetaObject::invokeMethod(browser, "zoomBy", Q_ARG(QVariant, QVariant(16.0))));
    auto *region = browser->findChild<QQuickItem *>("img_svg_visible_region");
    auto *viewport = browser->findChild<QQuickItem *>("sp_svg_viewport");
    QVERIFY(region && viewport);
    QTRY_COMPARE_WITH_TIMEOUT(region->property("status").toInt(), 1, 5000); // Image.Ready
    QVERIFY(region->property("sourceSize").toSize().width() > 4096);
    QVERIFY(region->width() <= viewport->width() + 1);
    QVERIFY(region->height() <= viewport->height() + 1);
    auto grab = region->grabToImage();
    QVERIFY(grab);
    QSignalSpy captured(grab.data(), &QQuickItemGrabResult::ready);
    QVERIFY(captured.wait(5000));
    const QImage rendered = grab->image();
    QVERIFY(!rendered.isNull());
    int darkest = 255;
    for (int y = 0; y < rendered.height(); ++y)
        darkest = qMin(darkest, qGray(rendered.pixel(rendered.width() / 2, y)));
    QVERIFY2(darkest < 30, "Zoomed SVG line lost contrast during rasterization");
    QVERIFY(QMetaObject::invokeMethod(browser, "fitToWindow"));
    QTRY_COMPARE_WITH_TIMEOUT(region->property("status").toInt(), 1, 5000);
    QCOMPARE(browser->property("zoom").toDouble(), 1.0);
}

void ScdViewerControllerTest::previewsSvgAndSwitchesViews()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = writeScd(directory, QStringLiteral("图纸 #1.svg"),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"800\" height=\"400\" viewBox=\"0 0 800 400\">"
        "<rect width=\"800\" height=\"400\" fill=\"red\"/></svg>");
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/FileAnalysis/qml/pages/FileAnalysisPage.qml")));
    QScopedPointer<QObject> pageObject(component.create());
    QVERIFY2(pageObject, qPrintable(component.errorString()));
    auto *page = qobject_cast<QQuickItem *>(pageObject.data());
    QVERIFY(page);
    QQuickWindow window;
    window.resize(1200, 800);
    page->setParentItem(window.contentItem());
    page->setSize(QSizeF(1200, 800));
    window.show();
    QVERIFY(openPageFile(page, QUrl::fromLocalFile(path)));
    QTRY_VERIFY_WITH_TIMEOUT(!page->property("loading").toBool(), 5000);
    auto *browser = page->findChild<QQuickItem *>("pnl_svg_browser");
    auto *preview = page->findChild<QQuickItem *>("img_svg_preview");
    auto *viewport = page->findChild<QQuickItem *>("sp_svg_viewport");
    QVERIFY(browser && preview && viewport);
    QTRY_VERIFY_WITH_TIMEOUT(browser->property("ready").toBool(), 5000);
    QVERIFY(browser->isVisible());
    QVERIFY(!page->property("svgStructureVisible").toBool());
    QTRY_VERIFY(preview->width() > 0);
    QVERIFY(qAbs(preview->width() / preview->height() - 2) < 0.01);
    QVERIFY(preview->width() <= viewport->width() + 1);
    QVERIFY(preview->height() <= viewport->height() + 1);

    auto click = [page](const char *name) {
        QObject *button = page->findChild<QObject *>(QString::fromLatin1(name));
        return button && QMetaObject::invokeMethod(button, "clicked");
    };
    QVERIFY(click("btn_svg_zoom_in"));
    QVERIFY(browser->property("zoom").toDouble() > 1);
    QVERIFY(click("btn_svg_zoom_out"));
    QVERIFY(qAbs(browser->property("zoom").toDouble() - 1) < 0.001);
    for (int i = 0; i < 5; ++i) QVERIFY(click("btn_svg_zoom_in"));
    QTRY_VERIFY(viewport->property("contentWidth").toDouble() > viewport->width());
    const qreal previousX = viewport->property("contentX").toDouble();
    const QPoint start = viewport->mapToScene(QPointF(viewport->width() / 2, viewport->height() / 2)).toPoint();
    QTest::mousePress(&window, Qt::LeftButton, Qt::NoModifier, start);
    QTest::mouseMove(&window, start - QPoint(30, 0), 40);
    QTest::mouseMove(&window, start - QPoint(120, 0), 40);
    QTest::mouseRelease(&window, Qt::LeftButton, Qt::NoModifier, start - QPoint(120, 0));
    QTRY_VERIFY(viewport->property("contentX").toDouble() > previousX);
    const double zoom = browser->property("zoom").toDouble();
    QVERIFY(click("btn_svg_structure"));
    QVERIFY(!browser->isVisible());
    QVERIFY(page->property("svgStructureVisible").toBool());
    QVERIFY(click("btn_svg_original"));
    QVERIFY(browser->isVisible());
    QCOMPARE(browser->property("zoom").toDouble(), zoom);
    QVERIFY(click("btn_svg_fit"));
    QCOMPARE(browser->property("zoom").toDouble(), 1.0);
    QTRY_COMPARE(viewport->property("contentX").toDouble(), 0.0);
    page->setSize(QSizeF(900, 600));
    QTRY_VERIFY(preview->width() <= viewport->width() + 1);
    QTRY_VERIFY(preview->height() <= viewport->height() + 1);
    QVERIFY(click("btn_svg_structure"));
    QVERIFY(QMetaObject::invokeMethod(page, "reloadDocument"));
    QTRY_VERIFY_WITH_TIMEOUT(!page->property("loading").toBool(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(browser->property("ready").toBool(), 5000);
    QVERIFY(!page->property("svgStructureVisible").toBool());
    QVERIFY(QMetaObject::invokeMethod(page, "resetDocument"));
    QVERIFY(!browser->isVisible());
    QCOMPARE(preview->property("source").toUrl(), QUrl());

    QQmlComponent previewComponent(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/FileAnalysis/qml/components/SvgFileBrowser.qml")));
    QScopedPointer<QObject> failed(previewComponent.createWithInitialProperties(
        {{"source", QUrl::fromLocalFile(directory.filePath("missing.svg"))}}));
    QVERIFY2(failed, qPrintable(previewComponent.errorString()));
    QTRY_VERIFY_WITH_TIMEOUT(failed->property("failed").toBool(), 5000);
    auto *error = failed->findChild<QQuickItem *>("lbl_svg_error");
    QVERIFY(error && error->isVisible());
}

void ScdViewerControllerTest::browsesComtradeAndSvg()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString cfg = writeScd(directory, "record.CfG",
        "Station,Device,1999\n2,1A,1D\n1,Voltage,A,Bus,V,2,1,0,-32768,32767,1,1,P\n"
        "1,Trip,,,0\n50\n1\n1000,2\n01/01/2024,00:00:00.000000\n"
        "01/01/2024,00:00:00.001000\nASCII\n1\n");
    const QString dat = writeScd(directory, "record.DaT", "1,0,3,0\n2,1000,4,1\n");
    const QString svg = writeScd(directory, "drawing.SVG",
        "<svg xmlns=\"http://www.w3.org/2000/svg\"><g id=\"layer\"><text id=\"label\">Hello</text></g></svg>");
    QVERIFY(!cfg.isEmpty() && !dat.isEmpty() && !svg.isEmpty());
    FileAnalysisSession session;
    for (const QString &path : {cfg, dat}) {
        QVERIFY(session.openFile(QUrl::fromLocalFile(path)));
        QTRY_VERIFY_WITH_TIMEOUT(!session.loading(), 5000);
        QVERIFY2(session.hasDocument(), qPrintable(session.errorMessage()));
        QCOMPARE(session.fileType(), QStringLiteral("CFG/DAT"));
        auto *controller = session.structuredController();
        QCOMPARE(controller->viewerKind(), QStringLiteral("comtrade"));
        QCOMPARE(controller->waveformChannels().size(), 2);
        QCOMPARE(controller->waveformChannels().at(0).toMap().value("name").toString(),
                 QStringLiteral("A1 · Voltage"));
        const QVariantMap analog = controller->waveformSeries(0, 1);
        QCOMPARE(analog.value("points").toList().size(), 2);
        QCOMPARE(analog.value("minimum").toDouble(), 7.0);
        QCOMPARE(analog.value("maximum").toDouble(), 9.0);
        const QVariantMap digital = controller->waveformSeries(1, 100);
        QVERIFY(digital.value("digital").toBool());
        QCOMPARE(digital.value("minimum").toDouble(), 0.0);
        QCOMPARE(digital.value("maximum").toDouble(), 1.0);
        QVERIFY(controller->waveformSeries(-1, 100).isEmpty());
        controller->selectSection("channels");
        QCOMPARE(controller->rowCount(), 2);
        controller->selectSection("samples");
        QCOMPARE(controller->rowCount(), 2);
        QCOMPARE(controller->tableModel()->index(0, 2).data(Qt::DisplayRole).toDouble(), 7.0);
        QCOMPARE(controller->tableModel()->index(1, 3).data(Qt::DisplayRole).toInt(), 1);
        QCOMPARE(controller->tableModel()->index(1, 1).data(Qt::DisplayRole).toDouble(), 0.001);
        session.reload();
        QTRY_VERIFY_WITH_TIMEOUT(!session.loading(), 5000);
        QVERIFY(session.hasDocument());
    }
    QVERIFY(session.openFile(QUrl::fromLocalFile(svg)));
    QTRY_VERIFY_WITH_TIMEOUT(!session.loading(), 5000);
    QVERIFY2(session.hasDocument(), qPrintable(session.errorMessage()));
    auto *controller = session.structuredController();
    QCOMPARE(controller->viewerKind(), QStringLiteral("svg"));
    QCOMPARE(controller->rowCount(), 4);
    controller->setSearchText("Hello");
    QCOMPARE(controller->rowCount(), 1);
    controller->resetFilters();
    controller->selectSection("layers");
    QCOMPARE(controller->rowCount(), 1);
    QVERIFY(!controller->sourceRows().isEmpty());
    controller->validateCurrentFile();
    QVERIFY(controller->statusMessage().contains(QStringLiteral("尚无独立业务校验")));
    QVERIFY(session.closeFile());
    QVERIFY(!session.hasDocument());

    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/FileAnalysis/qml/pages/FileAnalysisPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *pageItem = qobject_cast<QQuickItem *>(page.data());
    QVERIFY(pageItem);
    QQuickWindow window;
    window.resize(1200, 800);
    pageItem->setParentItem(window.contentItem());
    pageItem->setSize(QSizeF(1200, 800));
    window.show();
    QVERIFY(openPageFile(page.data(), QUrl::fromLocalFile(cfg)));
    QTRY_VERIFY_WITH_TIMEOUT(!page->property("loading").toBool(), 5000);
    QVERIFY(page->property("hasDocument").toBool());
    QVERIFY(page->property("structuredActive").toBool());
    auto *waveform = page->findChild<QQuickItem *>("pnl_comtrade_waveform");
    QVERIFY(waveform && waveform->isVisible());
    auto *plot = page->findChild<QQuickItem *>("plot_comtrade_waveform");
    QVERIFY(plot);
    QTRY_VERIFY(plot->width() > 100 && plot->height() > 100);
    QTRY_VERIFY(!waveform->property("seriesData").toMap().value("points").toList().isEmpty());
    QVERIFY(QMetaObject::invokeMethod(waveform, "zoomAt",
                                     Q_ARG(QVariant, QVariant(0.5)),
                                     Q_ARG(QVariant, QVariant(0.5))));
    QVERIFY(waveform->property("visibleFraction").toDouble() < 0.6);
    auto *resetWaveform = page->findChild<QObject *>("btn_comtrade_waveform_reset");
    QVERIFY(resetWaveform && QMetaObject::invokeMethod(resetWaveform, "clicked"));
    QCOMPARE(waveform->property("visibleFraction").toDouble(), 1.0);
    auto *tableButton = page->findChild<QObject *>("btn_comtrade_table");
    QVERIFY(tableButton && QMetaObject::invokeMethod(tableButton, "clicked"));
    QVERIFY(page->property("comtradeTableVisible").toBool());
    QVERIFY(!waveform->isVisible());
    QVERIFY(!writeScd(directory, "record.DaT", "invalid sample\n").isEmpty());
    QVERIFY(session.openFile(QUrl::fromLocalFile(cfg)));
    QTRY_VERIFY_WITH_TIMEOUT(!session.loading(), 5000);
    QVERIFY(!session.hasDocument());
    QVERIFY(!session.errorMessage().isEmpty());
}

void ScdViewerControllerTest::browsesCsvAndCcd()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString csv = writeScd(directory, QStringLiteral("主站点表.CSV"),
        QString::fromUtf8("点号,信号名称,类型,间隔,设备,变比,单位\n"
                         "0,断路器合位,YX,220kV,CB1,1,\n"
                         "1,A相电压,YC,220kV,PT1,0.1,kV\n"
                         "2,跳闸,YK,220kV,CB1,1,\n").toUtf8());
    const QString ccd = writeScd(directory, QStringLiteral("装置.CcD"),
        "<IED name='P1'><GOOSEPUB><GSEControl name='gcb' appID='123'>"
        "<DataSet><FCDA doName='Trip'/></DataSet></GSEControl></GOOSEPUB>"
        "<GOOSESUB><ExtRef iedName='P2' intAddr='trip'/></GOOSESUB>"
        "<SVPUB/><SVSUB/><CRC id='1'>abcd</CRC><Private type='vendor'/></IED>");
    QVERIFY(!csv.isEmpty() && !ccd.isEmpty());
    FileAnalysisSession session;

    QVERIFY(session.openFile(QUrl::fromLocalFile(csv)));
    QTRY_VERIFY_WITH_TIMEOUT(!session.loading(), 5000);
    QVERIFY2(session.hasDocument(), qPrintable(session.errorMessage()));
    QVERIFY(session.structuredActive());
    auto *controller = session.structuredController();
    QCOMPARE(controller->viewerKind(), QStringLiteral("pointtable"));
    QCOMPARE(controller->fileType(), QStringLiteral("CSV"));
    QCOMPARE(controller->summary().value("rowCount").toInt(), 3);
    controller->selectSection(QStringLiteral("yc"));
    QCOMPARE(controller->rowCount(), 1);
    QCOMPARE(controller->tableModel()->index(0, 7).data(Qt::DisplayRole).toString(),
             QStringLiteral("kV"));
    QCOMPARE(controller->tableModel()->index(0, 8).data(Qt::DisplayRole).toInt(), 3);

    const QString ycOnly = writeScd(directory, "yc-only.csv",
                                    "id,name,type\n3,Current,YC\n");
    QVERIFY(session.openFile(QUrl::fromLocalFile(ycOnly)));
    QTRY_VERIFY_WITH_TIMEOUT(!session.loading(), 5000);
    QVERIFY(session.hasDocument());
    QCOMPARE(session.structuredController()->selectedSection(), QStringLiteral("yc"));
    QCOMPARE(session.structuredController()->rowCount(), 1);

    QVERIFY(session.openFile(QUrl::fromLocalFile(ccd)));
    QTRY_VERIFY_WITH_TIMEOUT(!session.loading(), 5000);
    QVERIFY2(session.hasDocument(), qPrintable(session.errorMessage()));
    controller = session.structuredController();
    QCOMPARE(controller->viewerKind(), QStringLiteral("ccd"));
    QCOMPARE(controller->fileType(), QStringLiteral("CCD"));
    QCOMPARE(controller->summary().value("iedName").toString(), QStringLiteral("P1"));
    QCOMPARE(controller->navigationItems().size(), 6);
    QCOMPARE(controller->selectedSection(), QStringLiteral("goosepub"));
    QCOMPARE(controller->rowCount(), 4);
    controller->setSearchText(QStringLiteral("Trip"));
    QCOMPARE(controller->rowCount(), 1);
    controller->selectRow(0);
    QVERIFY(!controller->sourceRows().isEmpty());
    controller->resetFilters();
    controller->selectSection(QStringLiteral("svpub"));
    QCOMPARE(controller->rowCount(), 1);
    controller->selectSection(QStringLiteral("extensions"));
    QCOMPARE(controller->rowCount(), 1);

    const QString badCsv = writeScd(directory, "bad.csv", "id,name\n1,missing-type\n");
    const QString badCcd = writeScd(directory, "bad.ccd", "<CCD/>");
    for (const QString &path : {badCsv, badCcd}) {
        QVERIFY(session.openFile(QUrl::fromLocalFile(path)));
        QTRY_VERIFY_WITH_TIMEOUT(!session.loading(), 5000);
        QVERIFY(!session.hasDocument());
        QVERIFY(!session.errorMessage().isEmpty());
        QVERIFY(session.closeFile());
    }
}

void ScdViewerControllerTest::rejectsInvalidNewFormats()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString missingCfg = writeScd(directory, "orphan.dat", "1,0,0\n");
    const QString missingDat = writeScd(directory, "orphan2.cfg", "invalid\n");
    const QString invalidCfg = writeScd(directory, "bad.cfg", "invalid\n");
    QVERIFY(!writeScd(directory, "bad.dat", "invalid\n").isEmpty());
    const QString badSvg = writeScd(directory, "bad.svg", "<svg><g></svg>");
    const QString wrongRoot = writeScd(directory, "root.svg", "<document/>");
    const QString emptySvg = writeScd(directory, "empty.svg", "");
    const QString badDwg = writeScd(directory, "bad.dwg", "not-a-drawing");
    FileAnalysisSession session;
    for (const QString &path : {missingCfg, missingDat, invalidCfg, badSvg, wrongRoot, emptySvg,
                               badDwg, directory.filePath("missing.svg")}) {
        QVERIFY(session.openFile(QUrl::fromLocalFile(path)));
        QTRY_VERIFY_WITH_TIMEOUT(!session.loading(), 5000);
        QVERIFY(!session.hasDocument());
        QVERIFY(!session.errorMessage().isEmpty());
        QVERIFY(session.closeFile());
    }
    const QString minimal = writeScd(directory, "minimal.svg", "<svg xmlns=\"http://www.w3.org/2000/svg\"/>");
    QVERIFY(session.openFile(QUrl::fromLocalFile(minimal)));
    QTRY_VERIFY_WITH_TIMEOUT(!session.loading(), 5000);
    QVERIFY(session.hasDocument());
    session.structuredController()->selectSection("layers");
    QCOMPARE(session.structuredController()->rowCount(), 0);
}

void ScdViewerControllerTest::parsesDxfDrawingScene()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QByteArray dxf = R"(  0
SECTION
  2
HEADER
  9
$EXTMIN
 10
0
 20
0
  9
$EXTMAX
 10
500
 20
500
  0
ENDSEC
  0
SECTION
  2
TABLES
  0
LAYER
  2
POINTS
 62
     1
  0
ENDSEC
  0
SECTION
  2
BLOCKS
  0
BLOCK
  2
LABEL
 10
0
 20
0
  0
TEXT
  8
POINTS
 10
1
 20
2
 72
1
 11
3
 21
4
 40
2.5
  1
POINT-NESTED
  0
ENDBLK
  0
BLOCK
  2
PANEL
 10
0
 20
0
  0
LINE
  8
POINTS
 10
0
 20
0
 11
10
 21
0
  0
TEXT
  8
POINTS
 10
1
 20
2
 40
2.5
  1
POINT-01
  0
INSERT
  2
LABEL
 10
10
 20
20
  0
ENDBLK
  0
ENDSEC
  0
SECTION
  2
ENTITIES
  0
INSERT
  2
PANEL
 10
100
 20
200
 41
2
 42
2
  0
MTEXT
 10
300
 20
400
 40
3
  1
POINT-02\PSTATUS
  0
ENDSEC
  0
EOF
)";
    const QString path = writeScd(directory, QStringLiteral("drawing.dxf"), dxf);
    const DwgSceneLoadResult result = DwgSceneReader::readDxf(path);
    QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
    QCOMPARE(result.scene.entities.size(), 2);
    QCOMPARE(result.scene.texts.size(), 3);
    QCOMPARE(result.scene.texts.at(0).text, QStringLiteral("POINT-01"));
    QCOMPARE(result.scene.texts.at(0).position, QPointF(102.0, 204.0));
    QCOMPARE(result.scene.texts.at(1).text, QStringLiteral("POINT-NESTED"));
    QCOMPARE(result.scene.texts.at(1).position, QPointF(126.0, 248.0));
    QCOMPARE(result.scene.texts.at(2).text, QStringLiteral("POINT-02 STATUS"));
    QCOMPARE(result.scene.bounds, QRectF(0.0, 0.0, 500.0, 500.0));
    QCOMPARE(result.scene.layerColors.value(QStringLiteral("POINTS")), QColor("#ff4d5a"));

    const QString malformed = writeScd(directory, QStringLiteral("bad.dxf"), "not-a-code\nvalue\n");
    QVERIFY(!DwgSceneReader::readDxf(malformed).error.isEmpty());
}

void ScdViewerControllerTest::acceptsDwgHeader()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = writeScd(directory, QStringLiteral("station.dwg"), "AC1021payload");
    FileAnalysisSession session;
    QVERIFY(session.openFile(QUrl::fromLocalFile(path)));
    QTRY_VERIFY_WITH_TIMEOUT(!session.loading(), 5000);
    QVERIFY2(session.errorMessage().isEmpty(), qPrintable(session.errorMessage()));
    QVERIFY(session.hasDocument());
    QCOMPARE(session.structuredController()->viewerKind(), QStringLiteral("dwg"));
    QCOMPARE(session.fileType(), QStringLiteral("DWG"));
}

void ScdViewerControllerTest::loadsProvidedDwgSamples()
{
    const QStringList files = qEnvironmentVariable("POWERCOMM_DWG_TEST_FILES")
                                  .split(QLatin1Char('|'), Qt::SkipEmptyParts);
    const QStringList queries = qEnvironmentVariable("POWERCOMM_DWG_TEST_QUERIES")
                                    .split(QLatin1Char('|'), Qt::KeepEmptyParts);
    const QString screenshotDirectory = qEnvironmentVariable("POWERCOMM_DWG_TEST_SCREENSHOT_DIR");
    for (int index = 0; index < files.size(); ++index) {
        QQuickWindow window;
        window.setGeometry(0, 0, 1200, 800);
        DwgCanvas canvas;
        canvas.setParentItem(window.contentItem());
        canvas.setWidth(1200);
        canvas.setHeight(800);
        window.show();
        canvas.setSource(QUrl::fromLocalFile(files.at(index)));
        QTRY_VERIFY_WITH_TIMEOUT(!canvas.loading(), 60000);
        QVERIFY2(canvas.ready(), qPrintable(canvas.errorMessage()));
        QVERIFY(!canvas.statusMessage().isEmpty());
        qInfo().noquote() << QFileInfo(files.at(index)).fileName() << canvas.statusMessage();
        if (index < queries.size() && !queries.at(index).isEmpty()) {
            canvas.setSearchText(queries.at(index));
            QVERIFY2(canvas.matchCount() > 0, qPrintable(queries.at(index)));
            canvas.selectNextMatch();
            QCOMPARE(canvas.currentMatch(), 1);
            QVERIFY(!canvas.currentMatchText().isEmpty());
            qInfo() << "match" << canvas.currentMatchText() << "zoom" << canvas.zoomPercent();
        }
        if (!screenshotDirectory.isEmpty()) {
            QDir().mkpath(screenshotDirectory);
            QTest::qWait(100);
            const QString screenshot = QDir(screenshotDirectory).filePath(
                QStringLiteral("dwg-sample-%1.png").arg(index + 1));
            QVERIFY2(window.grabWindow().save(screenshot), qPrintable(screenshot));
        }
    }
}

void ScdViewerControllerTest::loadsAndBrowsesModel()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = writeScd(directory, QStringLiteral("station.scd"), validScd());
    QVERIFY(!path.isEmpty());

    ScdViewerController controller;
    controller.openFile(QUrl::fromLocalFile(path));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
    QVERIFY2(controller.errorMessage().isEmpty(), qPrintable(controller.errorMessage()));
    QVERIFY(controller.hasDocument());
    QCOMPARE(controller.fileName(), QStringLiteral("station.scd"));
    QCOMPARE(controller.documentSummary().value(QStringLiteral("iedCount")).toInt(), 1);
    QCOMPARE(controller.documentSummary().value(QStringLiteral("logicalNodeCount")).toInt(), 2);
    QCOMPARE(controller.documentSummary().value(QStringLiteral("dataObjectCount")).toInt(), 1);
    QCOMPARE(controller.documentSummary().value(QStringLiteral("dataSetCount")).toInt(), 1);
    QCOMPARE(controller.documentSummary().value(QStringLiteral("reportCount")).toInt(), 1);
    QCOMPARE(controller.selectionTitle(), QStringLiteral("MMXU1"));
    QCOMPARE(controller.dataObjectModel()->rowCount(), 1);

    auto *tree = controller.treeModel();
    QCOMPARE(tree->rowCount(), 3);
    const QModelIndex ied = tree->index(0, 0);
    const QModelIndex accessPoint = tree->index(0, 0, ied);
    const QModelIndex logicalDevice = tree->index(0, 0, accessPoint);
    const QModelIndex mmxu = tree->index(1, 0, logicalDevice);
    controller.selectNode(mmxu);
    QCOMPARE(controller.selectionTitle(), QStringLiteral("MMXU1"));
    QCOMPARE(controller.dataObjectModel()->rowCount(), 1);
    QCOMPARE(controller.dataSetSummary().value(QStringLiteral("name")).toString(),
             QStringLiteral("DS_MU01_MX"));
    QCOMPARE(controller.reportSummary().value(QStringLiteral("name")).toString(),
             QStringLiteral("RP_MMXU1"));
    QCOMPARE(controller.communicationSummary().value(QStringLiteral("ip")).toString(),
             QStringLiteral("192.168.1.20"));
}

void ScdViewerControllerTest::showsCommunicationAddresses()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QByteArray contents = validScd();
    const QByteArray originalCommunication = R"(<Communication><SubNetwork name="StationBus" type="8-MMS"><ConnectedAP iedName="P_MU01" apName="AP1">
<Address><P type="IP">192.168.1.20</P><P type="IP-SUBNET">255.255.255.0</P></Address>
</ConnectedAP></SubNetwork></Communication>)";
    const QByteArray communication = R"(<Communication>
<SubNetwork name="Bus-A" type="8-MMS">
  <ConnectedAP iedName="P_MU01" apName="AP1"><Address><P type="MAC-Address">00-11-22-33-44-55</P></Address></ConnectedAP>
  <ConnectedAP iedName="P_MU01" apName="AP2"><Address><P type="IP">192.168.2.20</P><P type="IP-GATEWAY">192.168.2.1</P></Address></ConnectedAP>
  <ConnectedAP iedName="OTHER" apName="AP1"><Address><P type="IP">10.0.0.1</P></Address></ConnectedAP>
</SubNetwork>
<SubNetwork name="Bus-B" type="8-MMS">
  <ConnectedAP iedName="P_MU01" apName="AP1"><Address><P type="IP">192.168.1.20</P><P type="IP-SUBNET">255.255.255.0</P></Address></ConnectedAP>
</SubNetwork></Communication>)";
    QVERIFY(contents.contains(originalCommunication));
    contents.replace(originalCommunication, communication);
    contents.replace("</AccessPoint></IED>",
                     "</AccessPoint><AccessPoint name=\"AP2\"/><AccessPoint name=\"AP3\"/></IED>"
                     "<IED name=\"OTHER\"><AccessPoint name=\"AP1\"/></IED>");
    const QString path = writeScd(directory, QStringLiteral("addresses.scd"), contents);
    QVERIFY(!path.isEmpty());

    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/FileAnalysis/qml/pages/FileAnalysisPage.qml")));
    QScopedPointer<QObject> pageObject(component.create());
    QVERIFY2(pageObject, qPrintable(component.errorString()));
    auto *page = qobject_cast<QQuickItem *>(pageObject.get());
    QVERIFY(page);
    QQuickWindow window;
    window.resize(1600, 1000);
    page->setParentItem(window.contentItem());
    page->setSize(QSizeF(1600, 1000));
    window.show();
    auto *controller = page->findChild<ScdViewerController *>();
    QVERIFY(controller);
    QVERIFY(openPageFile(page, QUrl::fromLocalFile(path)));
    QTRY_VERIFY_WITH_TIMEOUT(!controller->loading(), 5000);
    QVERIFY2(controller->hasDocument(), qPrintable(controller->errorMessage()));

    QAbstractItemModel *tree = controller->treeModel();
    const QModelIndex ied = tree->index(0, 0);
    const QModelIndex ap1 = tree->index(0, 0, ied);
    const QModelIndex ap2 = tree->index(1, 0, ied);
    const QModelIndex ap3 = tree->index(2, 0, ied);
    const QModelIndex otherIed = tree->index(1, 0);
    QVERIFY(ied.isValid());
    QVERIFY(ap1.isValid());
    QVERIFY(ap2.isValid());
    QVERIFY(ap3.isValid());
    QVERIFY(otherIed.isValid());
    controller->selectNode(ied);
    QVariantList rows = controller->communicationAddresses();
    QCOMPARE(rows.size(), 3);
    QCOMPARE(controller->communicationSummary().value(QStringLiteral("count")).toInt(), 3);
    QCOMPARE(rows.at(0).toMap().value(QStringLiteral("ip")).toString(), QString());
    QCOMPARE(rows.at(1).toMap().value(QStringLiteral("accessPoint")).toString(), QStringLiteral("AP2"));
    QCOMPARE(rows.at(1).toMap().value(QStringLiteral("gateway")).toString(), QStringLiteral("192.168.2.1"));
    QCOMPARE(rows.at(2).toMap().value(QStringLiteral("subNetwork")).toString(), QStringLiteral("Bus-B"));
    QCOMPARE(rows.at(2).toMap().value(QStringLiteral("subnet")).toString(), QStringLiteral("255.255.255.0"));
    QQuickItem *addressTable = nullptr;
    QTRY_VERIFY_WITH_TIMEOUT((addressTable = findVisualItem(page, QStringLiteral("tbv_scd_communication"))), 1000);
    QVERIFY(addressTable->isVisible());
    QQuickItem *ipLabel = nullptr;
    QTRY_VERIFY_WITH_TIMEOUT((ipLabel = findVisualItem(page, QStringLiteral("lbl_scd_communication_2_2"))), 1000);
    QCOMPARE(ipLabel->property("text").toString(), QStringLiteral("192.168.1.20"));
    QQuickItem *emptyLabel = nullptr;
    QTRY_VERIFY_WITH_TIMEOUT((emptyLabel = findVisualItem(page, QStringLiteral("lbl_scd_communication_0_2"))), 1000);
    QCOMPARE(emptyLabel->property("text").toString(), QStringLiteral("未配置"));
    auto *summary = findVisualItem(page, QStringLiteral("lbl_scd_communication_summary"));
    QVERIFY(summary);
    QCOMPARE(summary->property("text").toString(), QStringLiteral("3 条记录"));
    auto *rightPane = page->findChild<QQuickItem *>(QStringLiteral("col_scd_related"));
    auto *toggle = page->findChild<QObject *>(QStringLiteral("btn_scd_toggle_details"));
    QVERIFY(rightPane);
    QVERIFY(toggle);
    QVERIFY(QMetaObject::invokeMethod(toggle, "clicked"));
    QTRY_VERIFY(!rightPane->isVisible());
    QVERIFY(addressTable->isVisible());
    QVERIFY(QMetaObject::invokeMethod(toggle, "clicked"));
    QTRY_VERIFY(rightPane->isVisible());

    controller->selectNode(ap1);
    rows = controller->communicationAddresses();
    QCOMPARE(rows.size(), 2);
    QCOMPARE(rows.at(1).toMap().value(QStringLiteral("ip")).toString(), QStringLiteral("192.168.1.20"));
    const QModelIndex logicalDevice = tree->index(0, 0, ap1);
    QVERIFY(logicalDevice.isValid());
    controller->selectNode(logicalDevice);
    QCOMPARE(controller->communicationAddresses().size(), 2);
    controller->selectNode(ap2);
    rows = controller->communicationAddresses();
    QCOMPARE(rows.size(), 1);
    QCOMPARE(rows.first().toMap().value(QStringLiteral("ip")).toString(), QStringLiteral("192.168.2.20"));
    QTRY_VERIFY_WITH_TIMEOUT((summary = findVisualItem(page, QStringLiteral("lbl_scd_communication_summary"))), 1000);
    QTRY_COMPARE(summary->property("text").toString(), QStringLiteral("192.168.2.20"));
    controller->selectNode(ap3);
    QVERIFY(controller->communicationAddresses().isEmpty());
    QCOMPARE(controller->communicationSummary().value(QStringLiteral("count")).toInt(), 0);
    QVERIFY(!addressTable->isVisible());
    QTRY_VERIFY_WITH_TIMEOUT((summary = findVisualItem(page, QStringLiteral("lbl_scd_communication_summary"))), 1000);
    QTRY_COMPARE(summary->property("text").toString(), QStringLiteral("未配置"));
    controller->selectNode(otherIed);
    rows = controller->communicationAddresses();
    QCOMPARE(rows.size(), 1);
    QCOMPARE(rows.first().toMap().value(QStringLiteral("ip")).toString(), QStringLiteral("10.0.0.1"));
    controller->closeFile();
    QVERIFY(controller->communicationAddresses().isEmpty());
}

void ScdViewerControllerTest::filtersTree()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = writeScd(directory, QStringLiteral("station.cid"), validScd());
    ScdViewerController controller;
    controller.openFile(QUrl::fromLocalFile(path));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);

    controller.setSearchText(QStringLiteral("MMXU"));
    QCOMPARE(controller.treeModel()->rowCount(), 2);
    QVERIFY(!controller.selectionTitle().isEmpty());
    controller.setSearchText(QStringLiteral("not-present"));
    QCOMPARE(controller.treeModel()->rowCount(), 0);
    QVERIFY(controller.selectionTitle().isEmpty());
}

void ScdViewerControllerTest::rejectsUnsupportedAndMalformedFiles()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    ScdViewerController controller;
    const QString textPath = writeScd(directory, QStringLiteral("station.txt"), validScd());
    controller.openFile(QUrl::fromLocalFile(textPath));
    QVERIFY(!controller.errorMessage().isEmpty());
    QVERIFY(!controller.hasDocument());

    const QString brokenPath = writeScd(directory, QStringLiteral("broken.scd"),
                                        QByteArrayLiteral("<SCL><IED></SCL>"));
    controller.openFile(QUrl::fromLocalFile(brokenPath));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.errorMessage().isEmpty(), 5000);
    QVERIFY(!controller.loading());
    QVERIFY(!controller.hasDocument());
}

void ScdViewerControllerTest::browsesRcdFile()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = writeScd(directory, QStringLiteral("forwarding.rcd"), R"(
<!Entity=RCD>
<遥信转发信息>
@ sn yxNo reference des alias type negative timeTag priv
# 1 100 IED1/LD0$ST$Pos$stVal 断路器合位 POS SPS Positive true NULL
</遥信转发信息>
<遥测转发信息>
@ sn ycNo reference des alias type timeTag factor offset threshold priv
# 2 200 IED1/LD0$MX$A$mag$f A相电流 IA FLOAT true 1 0 0.1 NULL
</遥测转发信息>
)");
    QVERIFY(!path.isEmpty());

    FileBrowserController controller;
    controller.openFile(QUrl::fromLocalFile(path));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
    QVERIFY2(controller.errorMessage().isEmpty(), qPrintable(controller.errorMessage()));
    QCOMPARE(controller.viewerKind(), QStringLiteral("rcd"));
    QCOMPARE(controller.summary().value(QStringLiteral("rowCount")).toInt(), 2);
    QCOMPARE(controller.rowCount(), 2);
    QVERIFY(!controller.detailRows().isEmpty());
    controller.selectSection(QStringLiteral("yc"));
    QCOMPARE(controller.rowCount(), 1);
    QCOMPARE(controller.currentSectionTitle(), QStringLiteral("遥测转发点"));
}

void ScdViewerControllerTest::browsesCimeFile()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = writeScd(directory, QStringLiteral("station.e"), R"(
<Substation::SB>
@ sn mRID name pathName
# 1 SUB1 东城站 /区域/东城站
</Substation::SB>
<FesYC::SB>
@ fields
# 1 YC1 unused SUB1 unused A相电流 1.0 0.0
</FesYC::SB>
<FesYX::SB>
@ fields
# 1 YX1 unused SUB1 unused 断路器位置 1.0 0.0
</FesYX::SB>
)");
    QVERIFY(!path.isEmpty());

    FileBrowserController controller;
    controller.openFile(QUrl::fromLocalFile(path));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
    QVERIFY2(controller.errorMessage().isEmpty(), qPrintable(controller.errorMessage()));
    QCOMPARE(controller.viewerKind(), QStringLiteral("cime"));
    QCOMPARE(controller.summary().value(QStringLiteral("primaryCount")).toInt(), 1);
    QCOMPARE(controller.summary().value(QStringLiteral("rowCount")).toInt(), 2);
    QCOMPARE(controller.rowCount(), 2);
    QVERIFY(controller.navigationItems().size() >= 4);
    controller.setSearchText(QStringLiteral("断路器"));
    QCOMPARE(controller.rowCount(), 1);
}

void ScdViewerControllerTest::browsesMasterStationWorkbook()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("master.xlsx"));
    QXlsx::Document workbook;
    QVERIFY(workbook.addSheet(QStringLiteral("遥信表")));
    workbook.write(1, 1, QStringLiteral("点号"));
    workbook.write(1, 2, QStringLiteral("信号名称"));
    workbook.write(2, 1, 1);
    workbook.write(2, 2, QStringLiteral("断路器合位"));
    QVERIFY(workbook.addSheet(QStringLiteral("遥测表")));
    workbook.write(1, 1, QStringLiteral("点号"));
    workbook.write(1, 2, QStringLiteral("遥测量名称"));
    workbook.write(2, 1, 2);
    workbook.write(2, 2, QStringLiteral("A相电流"));
    workbook.write(2, 3, 160.0);
    QVERIFY(workbook.saveAs(path));

    FileBrowserController controller;
    controller.openFile(QUrl::fromLocalFile(path));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
    QVERIFY2(controller.errorMessage().isEmpty(), qPrintable(controller.errorMessage()));
    QCOMPARE(controller.viewerKind(), QStringLiteral("pointtable"));
    QCOMPARE(controller.summary().value(QStringLiteral("rowCount")).toInt(), 2);
    QCOMPARE(controller.rowCount(), 1);
    QCOMPARE(controller.detailRows().first().toMap().value(QStringLiteral("value")).toInt(), 1);
    controller.setStatusFilter(QStringLiteral("错误"));
    QCOMPARE(controller.rowCount(), 0);
    controller.resetFilters();
    QCOMPARE(controller.rowCount(), 1);
}

void ScdViewerControllerTest::validatesAndLocatesIssues()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString rcdPath = writeScd(directory, QStringLiteral("duplicate.rcd"), R"(
<!Entity=RCD>
<遥信转发信息>
@ sn yxNo reference des alias type negative timeTag priv
# 1 100 IED1/LD0$ST$Pos$stVal 断路器合位 POS SPS Positive true NULL
# 2 100 IED1/LD0$ST$Pos2$stVal 隔离开关合位 POS2 SPS Positive true NULL
</遥信转发信息>
)");
    QVERIFY(!rcdPath.isEmpty());

    FileBrowserController fileController;
    fileController.openFile(QUrl::fromLocalFile(rcdPath));
    QTRY_VERIFY_WITH_TIMEOUT(fileController.hasDocument(), 5000);
    QVERIFY(!fileController.loading());
    QVERIFY2(fileController.errorMessage().isEmpty(), qPrintable(fileController.errorMessage()));
    QCOMPARE(fileController.validationSummary().value(QStringLiteral("errorCount")).toInt(), 1);
    fileController.setValidationSeverityFilter(QStringLiteral("error"));
    QCOMPARE(fileController.validationModel()->rowCount(), 1);
    const QModelIndex rcdIssue = fileController.validationModel()->index(0, 0);
    QCOMPARE(rcdIssue.data(Qt::UserRole + 1).toString(), QStringLiteral("error"));
    QVERIFY(fileController.locateValidationIssue(0));
    QCOMPARE(fileController.selectedSection(), QStringLiteral("yx"));
    QCOMPARE(fileController.detailRows().at(1).toMap().value(QStringLiteral("value")).toInt(), 100);

    const QString scdPath = writeScd(directory, QStringLiteral("missing-ap.scd"), R"(
<SCL xmlns="http://www.iec.ch/61850/2003/SCL" version="2007" revision="B">
<Header id="validation" version="1" revision="0"/>
<IED name="NO_AP"/>
</SCL>)");
    QVERIFY(!scdPath.isEmpty());

    ScdViewerController scdController;
    scdController.openFile(QUrl::fromLocalFile(scdPath));
    QTRY_VERIFY_WITH_TIMEOUT(scdController.hasDocument(), 5000);
    QVERIFY(!scdController.loading());
    QVERIFY2(scdController.errorMessage().isEmpty(), qPrintable(scdController.errorMessage()));
    QVERIFY(scdController.validationSummary().value(QStringLiteral("errorCount")).toInt() >= 1);
    scdController.setValidationSeverityFilter(QStringLiteral("error"));
    QVERIFY(scdController.validationModel()->rowCount() >= 1);
    QVERIFY(scdController.locateValidationIssue(0));
    QCOMPARE(scdController.currentLocation(), QStringLiteral("NO_AP"));
}

void ScdViewerControllerTest::sessionRoutesFormatsAndPreservesRejectedDocument()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    FileAnalysisSession session;
    QVERIFY(!session.hasDocument());
    QVERIFY(!session.loading());
    QVERIFY(!session.validateCurrentFile());
    QVERIFY(session.closeFile());
    QCOMPARE(session.fileName(), QStringLiteral("打开文件"));

    for (const QString &suffix : {QStringLiteral("SCD"), QStringLiteral("cid"),
                                  QStringLiteral("icd"), QStringLiteral("ssd")}) {
        const QString path = writeScd(directory, QStringLiteral("station #1.") + suffix, validScd());
        QVERIFY(session.openFile(QUrl::fromLocalFile(path)));
        QTRY_VERIFY_WITH_TIMEOUT(!session.loading(), 5000);
        QVERIFY(session.hasDocument());
        QVERIFY(!session.structuredActive());
        QCOMPARE(session.activeController(), session.scdController());
        QCOMPARE(session.fileName(), QFileInfo(path).fileName());
    }
    const QUrl previousUrl = session.sourceFileUrl();
    for (const QUrl &url : {QUrl(), QUrl(QStringLiteral("https://example.invalid/station.scd")),
                           QUrl::fromLocalFile(directory.filePath(QStringLiteral("unsupported.txt")))}) {
        QVERIFY(!session.openFile(url));
        QVERIFY(session.hasDocument());
        QCOMPARE(session.sourceFileUrl(), previousUrl);
        QVERIFY(!session.errorMessage().isEmpty());
    }
    const QString rcdPath = writeScd(directory, QStringLiteral("station.rcd"), R"(
<!Entity=RCD>
<遥信转发信息>
@ sn yxNo reference des alias type negative timeTag priv
# 1 100 IED1/LD0$ST$Pos$stVal 断路器合位 POS SPS Positive true NULL
</遥信转发信息>
)");
    QVERIFY(session.openFile(QUrl::fromLocalFile(rcdPath)));
    QTRY_VERIFY_WITH_TIMEOUT(!session.loading(), 5000);
    QVERIFY(session.hasDocument());
    QVERIFY(session.structuredActive());
    QCOMPARE(session.activeController(), session.structuredController());
    QVERIFY(!session.scdController()->hasDocument());
    QVERIFY(session.errorMessage().isEmpty());
    QVERIFY(session.validateCurrentFile());
    session.reload();
    QTRY_VERIFY_WITH_TIMEOUT(!session.loading(), 5000);
    QVERIFY(session.hasDocument());
    QVERIFY(session.closeFile());
    QVERIFY(session.closeFile());
    QVERIFY(!session.hasDocument());
    QVERIFY(session.sourceFileUrl().isEmpty());
    QCOMPARE(session.fileName(), QStringLiteral("打开文件"));
}

void ScdViewerControllerTest::sessionRejectsChangesDuringLoad()
{
    QTemporaryDir directory;
    const QString path = writeScd(directory, QStringLiteral("station.scd"), validScd());
    FileAnalysisSession session;
    {
        // Hold the pool so the loading-state assertions do not depend on disk speed.
        QThreadPool *pool = QThreadPool::globalInstance();
        const int originalLimit = pool->maxThreadCount();
        pool->setMaxThreadCount(1);
        QSemaphore gate;
        const auto blocker = QtConcurrent::run(pool, [&gate] { gate.acquire(); });
        const auto releasePool = qScopeGuard([&] {
            gate.release();
            pool->waitForDone();
            pool->setMaxThreadCount(originalLimit);
        });
        QVERIFY(session.openFile(QUrl::fromLocalFile(path)));
        QVERIFY(session.loading());
        QVERIFY(!session.openFile(QUrl::fromLocalFile(directory.filePath(QStringLiteral("other.rcd")))));
        QVERIFY(!session.closeFile());
        QVERIFY(!session.validateCurrentFile());
        QVERIFY(!session.structuredActive());
        QCOMPARE(session.sourceFileUrl(), QUrl::fromLocalFile(path));
    }
    QTRY_VERIFY_WITH_TIMEOUT(!session.loading(), 5000);
    QVERIFY(session.hasDocument());
    QVERIFY(session.closeFile());
}

void ScdViewerControllerTest::sessionReportsParseFailures()
{
    QTemporaryDir directory;
    FileAnalysisSession session;
    for (const QString &name : {QStringLiteral("missing.scd"), QStringLiteral("missing.rcd")}) {
        QVERIFY(session.openFile(QUrl::fromLocalFile(directory.filePath(name))));
        QTRY_VERIFY_WITH_TIMEOUT(!session.loading(), 5000);
        QVERIFY(!session.hasDocument());
        QVERIFY(!session.errorMessage().isEmpty());
        QCOMPARE(session.fileName(), name);
        QVERIFY(session.closeFile());
    }
    const QString path = writeScd(directory, QStringLiteral("invalid.scd"), "<SCL><broken>");
    QVERIFY(session.openFile(QUrl::fromLocalFile(path)));
    QTRY_VERIFY_WITH_TIMEOUT(!session.loading(), 5000);
    QVERIFY(!session.hasDocument());
    QVERIFY(!session.errorMessage().isEmpty());
    QVERIFY(session.closeFile());
    QVERIFY(session.errorMessage().isEmpty());
}

void ScdViewerControllerTest::createsFileAnalysisPage()
{
    QQmlEngine engine;
    QQmlComponent component(&engine,
                            QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/FileAnalysis/qml/pages/FileAnalysisPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
}

void ScdViewerControllerTest::comparesSclIdentities()
{
    using namespace PowerComm::Data;
    const QString endpoint = QStringLiteral("endpoint");
    const QString point = QStringLiteral("point");
    const QString dataset = QStringLiteral("dataset");
    const QString report = QStringLiteral("report");
    const QString ied = QStringLiteral("IED1");
    SclIedModel oldIed;
    oldIed.name = ied;
    SclDataObjectInfo object;
    object.name = QStringLiteral("Pos");
    object.attributes = {{QStringLiteral("stVal"), QStringLiteral("stVal"), QStringLiteral("ST")}};
    oldIed.accessPoints = {{QStringLiteral("AP1"), {{QStringLiteral("LD0"), {}, {}, {
        {{}, QStringLiteral("XCBR"), QStringLiteral("1"), {}, {}, {object}}}}}}};
    SclDataSetInfo oldSet;
    oldSet.iedName = ied;
    oldSet.ldInst = QStringLiteral("LD0");
    oldSet.logicalNode = QStringLiteral("LLN0");
    oldSet.name = QStringLiteral("SetA");
    SclFcdaInfo m1, m2;
    m1.doName = QStringLiteral("Pos1");
    m2.doName = QStringLiteral("Pos2");
    oldSet.members = {m1, m2};
    SclReportControlInfo oldReport;
    oldReport.iedName = ied;
    oldReport.ldInst = oldSet.ldInst;
    oldReport.logicalNode = oldSet.logicalNode;
    oldReport.name = QStringLiteral("ReportA");
    oldReport.dataSet = oldSet.name;
    const SclModel oldModel{{oldIed}, {oldSet}, {oldReport}};
    SclModel newModel = oldModel;
    const QVariantMap connectA{{QStringLiteral("accessPoint"), QStringLiteral("AP1")},
        {QStringLiteral("subNetwork"), QStringLiteral("LAN-A")},
        {QStringLiteral("ip"), QStringLiteral("192.0.2.10")}};
    const SclComparisonModel::Communications oldAddresses{{ied, {connectA}}};
    QVERIFY(SclComparisonModel::compare(oldModel, oldAddresses, newModel, oldAddresses).isEmpty());
    std::reverse(newModel.dataSets.first().members.begin(), newModel.dataSets.first().members.end());
    const auto reorder = SclComparisonModel::compare(oldModel, oldAddresses, newModel, oldAddresses);
    QCOMPARE(reorder.size(), 1);
    QCOMPARE(reorder.first().category, dataset);
    QVERIFY(reorder.first().oldValue.contains(QStringLiteral("1. //")));
    QVERIFY(reorder.first().oldValue != reorder.first().newValue);
    std::reverse(newModel.dataSets.first().members.begin(), newModel.dataSets.first().members.end());

    auto newAddresses = oldAddresses;
    auto changedAddress = connectA;
    changedAddress[QStringLiteral("ip")] = QStringLiteral("192.0.2.11");
    newAddresses[ied] = {changedAddress};
    newModel.dataSets.first().members.push_back(SclFcdaInfo{ied});
    newModel.reportControls.first().buffered = true;
    newModel.reportControls.first().reportInstanceCount = 2;
    auto &newObject = newModel.ieds.first().accessPoints.first().logicalDevices.first()
                          .logicalNodes.first().dataObjects.first();
    newObject.attributes.first().fc = QStringLiteral("MX");
    newObject.attributes.append({QStringLiteral("q"), QStringLiteral("q"), QStringLiteral("ST")});
    const auto rows = SclComparisonModel::compare(oldModel, oldAddresses, newModel, newAddresses);
    QCOMPARE(rows.size(), 5);
    QVERIFY(std::any_of(rows.cbegin(), rows.cend(), [&](const auto &row) {
        return row.category == report
            && row.oldValue.contains(QStringLiteral("RptEnabled.max: 1"))
            && row.newValue.contains(QStringLiteral("RptEnabled.max: 2"));
    }));
    const auto includes = [](const auto &entries, const QString &category, const QString &change,
                             const QString &identity) {
        return std::any_of(entries.cbegin(), entries.cend(), [&](const auto &row) {
            return row.category == category && row.status == change && row.identity == identity;
        });
    };
    const QString changed = QStringLiteral("changed");
    QVERIFY(includes(rows, endpoint, changed, QStringLiteral("IED1/AP1/LAN-A")));
    QVERIFY(includes(rows, dataset, changed, QStringLiteral("IED1/LD0/LLN0.SetA")));
    QVERIFY(includes(rows, report, changed, QStringLiteral("IED1/LD0/LLN0.ReportA")));
    QVERIFY(includes(rows, point, changed, QStringLiteral("IED1/AP1/LD0/XCBR1.Pos.stVal")));
    QVERIFY(includes(rows, point, QStringLiteral("added"), QStringLiteral("IED1/AP1/LD0/XCBR1.Pos.q")));
    QVERIFY(includes(SclComparisonModel::compare(newModel, newAddresses, oldModel, oldAddresses),
        point, QStringLiteral("removed"), QStringLiteral("IED1/AP1/LD0/XCBR1.Pos.q")));
    newModel.reportControls.append(newModel.reportControls.first());
    newModel.dataSets.append(newModel.dataSets.first());
    const auto ambiguous = SclComparisonModel::compare(oldModel, oldAddresses, newModel, newAddresses);
    QVERIFY(includes(ambiguous, report, QStringLiteral("ambiguous"), QStringLiteral("IED1/LD0/LLN0.ReportA")));
    QVERIFY(includes(ambiguous, dataset, QStringLiteral("ambiguous"), QStringLiteral("IED1/LD0/LLN0.SetA")));
}

void ScdViewerControllerTest::opensSclComparisonAndLocatesSource()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto oldPath = writeScd(directory, QStringLiteral("old.scd"), validScd());
    auto newFile = validScd();
    newFile.replace("192.168.1.20", "192.168.1.21");
    newFile.replace("confRev=\"1\"", "confRev=\"2\"");
    const auto newPath = writeScd(directory, QStringLiteral("new.scd"), newFile);
    QVERIFY(!oldPath.isEmpty());
    QVERIFY(!newPath.isEmpty());

    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/FileAnalysis/qml/pages/FileAnalysisWorkspacePage.qml")));
    QScopedPointer<QObject> workspaceObject(component.createWithInitialProperties(
        {{QStringLiteral("desktopLayout"), true}}));
    QVERIFY2(workspaceObject, qPrintable(component.errorString()));
    auto *workspace = qobject_cast<QQuickItem *>(workspaceObject.get());
    QVERIFY(workspace);
    QQuickWindow window;
    window.resize(1320, 850);
    workspace->setParentItem(window.contentItem());
    workspace->setSize(QSizeF(1320, 850));
    window.show();
    QTest::qWait(100);

    auto openFile = [workspace](const QString &path) {
        return QMetaObject::invokeMethod(workspace, "openFileInTab",
                                         Q_ARG(QVariant, QUrl::fromLocalFile(path)));
    };
    const auto activeDocument = [workspace] {
        return workspace->property("activeDocument").value<QObject *>();
    };
    QVERIFY(openFile(oldPath));
    auto *oldDocument = activeDocument();
    QVERIFY(oldDocument);
    QTRY_VERIFY_WITH_TIMEOUT(oldDocument->property("hasDocument").toBool(), 5000);
    QVERIFY(openFile(newPath));
    auto *newDocument = activeDocument();
    QVERIFY(newDocument && oldDocument != newDocument);
    QTRY_VERIFY_WITH_TIMEOUT(newDocument->property("hasDocument").toBool(), 5000);
    // Explicitly start from the baseline tab; the other ready tab defaults as the new version.
    QVERIFY(openFile(oldPath));
    QCOMPARE(activeDocument(), oldDocument);
    auto *openButton = workspace->findChild<QQuickItem *>(QStringLiteral("btn_fileanalysis_desktop_compare"));
    QVERIFY(openButton && openButton->isEnabled());
    const auto click = [&window](QQuickItem *item) {
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
                          item->mapToScene(QPointF(item->width()/2, item->height()/2)).toPoint());
    };
    click(openButton);
    auto *dialog = workspace->findChild<QObject *>(QStringLiteral("dlg_scl_compare"));
    QVERIFY(dialog);
    QTRY_VERIFY(dialog->property("opened").toBool());
    auto *compareButton = dialog->findChild<QQuickItem *>(QStringLiteral("btn_scl_compare_run"));
    QVERIFY(compareButton && compareButton->isEnabled());
    click(compareButton);
    auto *results = dialog->findChild<QQuickItem *>(QStringLiteral("lsv_scl_compare_results"));
    QVERIFY(results);
    QTRY_COMPARE_WITH_TIMEOUT(results->property("count").toInt(), 2, 5000);
    const auto screenshot = window.grabWindow();
    QVERIFY(!screenshot.isNull());
    QVERIFY(QDir().mkpath(visualQaOutputDirectory()));
    QVERIFY(screenshot.save(QDir(visualQaOutputDirectory()).filePath(QStringLiteral("scl-compare.png"))));
    QVERIFY(QMetaObject::invokeMethod(dialog, "requestLocate",
        Q_ARG(QString, QUrl::fromLocalFile(newPath).toString()), Q_ARG(QString, QStringLiteral("report")),
        Q_ARG(QString, QStringLiteral("P_MU01/LD0/LLN0.RP_MMXU1"))));
    QCOMPARE(activeDocument(), newDocument);
    QTRY_VERIFY(!dialog->property("opened").toBool());
    auto *newController = newDocument->property("activeController").value<QObject *>();
    QVERIFY(newController);
    QCOMPARE(newController->property("currentLocation").toString(), QStringLiteral("P_MU01/LD0/LLN0.RP_MMXU1"));
}

void ScdViewerControllerTest::opensMultipleDocumentTabs()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString firstPath = writeScd(directory, QStringLiteral("first.rcd"), R"(
<!Entity=RCD>
<遥信转发信息>
@ sn yxNo reference des alias type negative timeTag priv
# 1 100 IED1/LD0$ST$Pos$stVal 断路器合位 POS SPS Positive true NULL
# 2 100 IED1/LD0$ST$Pos2$stVal 隔离开关合位 POS2 SPS Positive true NULL
</遥信转发信息>
)");
    const QString secondPath = writeScd(directory, QStringLiteral("second.rcd"), R"(
<!Entity=RCD>
<遥信转发信息>
@ sn yxNo reference des alias type negative timeTag priv
# 1 200 IED2/LD0$ST$Pos$stVal 断路器位置 POS SPS Positive true NULL
</遥信转发信息>
)");
    QVERIFY(!firstPath.isEmpty());
    QVERIFY(!secondPath.isEmpty());

    QQmlEngine engine;
    QQmlComponent component(
        &engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/FileAnalysis/qml/pages/FileAnalysisWorkspacePage.qml")));
    QScopedPointer<QObject> workspaceObject(component.create());
    QVERIFY2(workspaceObject, qPrintable(component.errorString()));
    auto *workspace = qobject_cast<QQuickItem *>(workspaceObject.get());
    QVERIFY(workspace);

    QQuickWindow window;
    window.resize(1600, 1000);
    workspace->setParentItem(window.contentItem());
    workspace->setSize(QSizeF(1600, 1000));
    window.show();
    QTest::qWait(100);

    QCOMPARE(workspace->property("tabCount").toInt(), 1);
    QVERIFY(workspace->findChild<QQuickItem *>(QStringLiteral("btn_fileanalysis_tab_add")));
    QObject *firstDocument = nullptr;
    QTRY_VERIFY_WITH_TIMEOUT(
        (firstDocument = workspace->property("activeDocument").value<QObject *>()), 1000);
    QQuickItem *emptyState = nullptr;
    QTRY_VERIFY_WITH_TIMEOUT(
        (emptyState = firstDocument->findChild<QQuickItem *>(
             QStringLiteral("pnl_fileanalysis_empty"))), 1000);
    QVERIFY(emptyState->isVisible());

    const auto openFile = [workspace](const QString &path) {
        return QMetaObject::invokeMethod(
            workspace, "openFileInTab",
            Q_ARG(QVariant, QUrl::fromLocalFile(path)));
    };
    QVERIFY(openFile(firstPath));
    QCOMPARE(workspace->property("tabCount").toInt(), 1);

    QVERIFY(openFile(secondPath));
    QCOMPARE(workspace->property("tabCount").toInt(), 2);
    QCOMPARE(workspace->property("currentTabIndex").toInt(), 1);
    QObject *secondDocument = workspace->property("activeDocument").value<QObject *>();
    QVERIFY(secondDocument);
    QTRY_VERIFY_WITH_TIMEOUT(firstDocument->property("hasDocument").toBool(), 5000);
    QVERIFY(!firstDocument->property("loading").toBool());
    QVERIFY(!emptyState->isVisible());
    QTRY_VERIFY_WITH_TIMEOUT(secondDocument->property("hasDocument").toBool(), 5000);
    QVERIFY(!secondDocument->property("loading").toBool());
    QCOMPARE(firstDocument->property("validationErrorCount").toInt(), 1);
    QCOMPARE(secondDocument->property("validationErrorCount").toInt(), 0);
    QCOMPARE(secondDocument->property("fileName").toString(), QStringLiteral("second.rcd"));

    const QString outputDirectory = visualQaOutputDirectory();
    QVERIFY(QDir().mkpath(outputDirectory));
    const QImage image = window.grabWindow();
    QVERIFY(!image.isNull());
    QVERIFY(image.save(QDir(outputDirectory).filePath(
        QStringLiteral("multi-document-tabs.png"))));

    QObject *secondController = secondDocument->property("activeController").value<QObject *>();
    QVERIFY(secondController);
    QVERIFY(!secondController->property("statusMessage").toString().isEmpty());
    auto *statusCloseButton = secondDocument->findChild<QQuickItem *>(
        QStringLiteral("btn_fileanalysis_status_close"));
    QVERIFY(statusCloseButton);
    const QPoint statusClosePosition = statusCloseButton->mapToScene(
        QPointF(statusCloseButton->width() / 2, statusCloseButton->height() / 2)).toPoint();
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, statusClosePosition);
    QTRY_VERIFY_WITH_TIMEOUT(
        secondController->property("statusMessage").toString().isEmpty(), 1000);
    QVERIFY(secondDocument->property("hasDocument").toBool());
    QCOMPARE(workspace->property("tabCount").toInt(), 2);

    QVERIFY(openFile(firstPath));
    QCOMPARE(workspace->property("tabCount").toInt(), 2);
    QCOMPARE(workspace->property("currentTabIndex").toInt(), 0);
    QCOMPARE(workspace->property("activeDocument").value<QObject *>(), firstDocument);

    QVERIFY(QMetaObject::invokeMethod(workspace, "closeTab", Q_ARG(QVariant, 0)));
    QCOMPARE(workspace->property("tabCount").toInt(), 1);
    QCOMPARE(workspace->property("activeDocument").value<QObject *>(), secondDocument);
    QVERIFY(QMetaObject::invokeMethod(workspace, "closeTab", Q_ARG(QVariant, 0)));
    QCOMPARE(workspace->property("tabCount").toInt(), 1);
    QObject *emptyDocument = workspace->property("activeDocument").value<QObject *>();
    QVERIFY(emptyDocument);
    QVERIFY(!emptyDocument->property("hasDocument").toBool());
    QCOMPARE(emptyDocument->property("fileName").toString(), QStringLiteral("打开文件"));
}

void ScdViewerControllerTest::opensValidationPanelAndLocatesIssue()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString rcdPath = writeScd(directory, QStringLiteral("duplicate.rcd"), R"(
<!Entity=RCD>
<遥信转发信息>
@ sn yxNo reference des alias type negative timeTag priv
# 1 100 IED1/LD0$ST$Pos$stVal 断路器合位 POS SPS Positive true NULL
# 2 100 IED1/LD0$ST$Pos2$stVal 隔离开关合位 POS2 SPS Positive true NULL
</遥信转发信息>
)");
    QVERIFY(!rcdPath.isEmpty());

    QQmlEngine engine;
    QQmlComponent component(&engine,
                            QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/FileAnalysis/qml/pages/FileAnalysisPage.qml")));
    QScopedPointer<QObject> pageObject(component.create());
    QVERIFY2(pageObject, qPrintable(component.errorString()));
    auto *page = qobject_cast<QQuickItem *>(pageObject.get());
    QVERIFY(page);

    QQuickWindow window;
    window.resize(1600, 1000);
    page->setParentItem(window.contentItem());
    page->setSize(QSizeF(1600, 1000));
    window.show();
    QTest::qWait(100);

    auto *controller = page->findChild<FileBrowserController *>();
    QVERIFY(controller);
    QVERIFY(openPageFile(page, QUrl::fromLocalFile(rcdPath)));
    QTRY_VERIFY_WITH_TIMEOUT(!controller->loading(), 5000);

    auto *validationSurface = page->findChild<QQuickItem *>(
        QStringLiteral("pnl_fileanalysis_validation"));
    auto *validateButton = page->findChild<QQuickItem *>(
        QStringLiteral("btn_fileanalysis_validate"));
    QVERIFY(validationSurface);
    QVERIFY(validateButton);
    QVERIFY(!validationSurface->isVisible());
    QTRY_VERIFY_WITH_TIMEOUT(validateButton->isEnabled(), 1000);

    const QPoint validatePosition = validateButton->mapToScene(
        QPointF(validateButton->width() / 2, validateButton->height() / 2)).toPoint();
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, validatePosition);
    QTRY_VERIFY_WITH_TIMEOUT(validationSurface->isVisible(), 1000);

    window.resize(1120, 720);
    page->setSize(QSizeF(1120, 720));
    auto *closeButton = page->findChild<QQuickItem *>(QStringLiteral("btn_validation_close"));
    QVERIFY(closeButton);
    const auto panelContains = [validationSurface](const QQuickItem *item) {
        const auto left = item->mapToItem(validationSurface, QPointF());
        return left.x() >= 0 && left.x() + item->width() <= validationSurface->width();
    };
    QTRY_VERIFY(panelContains(closeButton));

    auto *severityCombo = page->findChild<QQuickItem *>(
        QStringLiteral("cmb_validation_severity"));
    QVERIFY(severityCombo);
    QTRY_VERIFY(panelContains(severityCombo));
    severityCombo->setProperty("currentIndex", 1);
    controller->setValidationSeverityFilter(QStringLiteral("error"));
    QQuickItem *locateButton = nullptr;
    QTRY_VERIFY_WITH_TIMEOUT(
        (locateButton = findVisualItem(page, QStringLiteral("btn_validation_locate_0"))), 1000);
    QTRY_VERIFY(panelContains(locateButton));
    QVERIFY(locateButton->isEnabled());

    const QString outputDirectory = visualQaOutputDirectory();
    QVERIFY(QDir().mkpath(outputDirectory));
    const QImage image = window.grabWindow();
    QVERIFY(!image.isNull());
    QVERIFY(image.save(QDir(outputDirectory).filePath(
        QStringLiteral("validation-implementation.png"))));

    const QPoint locatePosition = locateButton->mapToScene(
        QPointF(locateButton->width() / 2, locateButton->height() / 2)).toPoint();
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, locatePosition);
    QTRY_VERIFY_WITH_TIMEOUT(!validationSurface->isVisible(), 1000);
    QCOMPARE(controller->selectedSection(), QStringLiteral("yx"));
    QCOMPARE(controller->detailRows().at(1).toMap().value(QStringLiteral("value")).toInt(), 100);
}

void ScdViewerControllerTest::resizesFileAnalysisColumns()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString rcdPath = writeScd(directory, QStringLiteral("forwarding.rcd"), R"(
<!Entity=RCD>
<遥信转发信息>
@ sn yxNo reference des alias type negative timeTag priv
# 1 100 IED1/LD0$ST$Pos$stVal 断路器合位 POS SPS Positive true NULL
</遥信转发信息>
)");
    const QString scdPath = writeScd(directory, QStringLiteral("station.scd"), validScd());
    QVERIFY(!rcdPath.isEmpty());
    QVERIFY(!scdPath.isEmpty());

    QQmlEngine engine;
    QQmlComponent component(&engine,
                            QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/FileAnalysis/qml/pages/FileAnalysisPage.qml")));
    QScopedPointer<QObject> pageObject(component.create());
    QVERIFY2(pageObject, qPrintable(component.errorString()));
    auto *page = qobject_cast<QQuickItem *>(pageObject.get());
    QVERIFY(page);

    QQuickWindow window;
    window.resize(1600, 1000);
    page->setParentItem(window.contentItem());
    page->setSize(QSizeF(1600, 1000));
    window.show();
    QTest::qWait(100);

    const auto dragFirstDivider = [&window, page](const QString &splitName,
                                                  const QString &leftPaneName) {
        auto *splitView = page->findChild<QQuickItem *>(splitName);
        auto *leftPane = page->findChild<QQuickItem *>(leftPaneName);
        QVERIFY(splitView);
        QVERIFY(leftPane);
        QVERIFY(splitView->isVisible());
        const qreal originalWidth = leftPane->width();
        const QPoint start = splitView->mapToScene(
            QPointF(leftPane->x() + leftPane->width() + 4, splitView->height() / 2)).toPoint();
        QTest::mousePress(&window, Qt::LeftButton, Qt::NoModifier, start);
        QTest::mouseMove(&window, start + QPoint(90, 0), 80);
        QTest::mouseRelease(&window, Qt::LeftButton, Qt::NoModifier, start + QPoint(90, 0));
        QTest::qWait(80);
        QVERIFY2(leftPane->width() > originalWidth + 40,
                 qPrintable(QStringLiteral("%1 width did not change: %2 -> %3")
                                 .arg(leftPaneName).arg(originalWidth).arg(leftPane->width())));
    };
    const auto dragTopDivider = [&window, page](const QString &splitName,
                                                const QString &topPaneName) {
        auto *splitView = page->findChild<QQuickItem *>(splitName);
        auto *topPane = page->findChild<QQuickItem *>(topPaneName);
        QVERIFY(splitView);
        QVERIFY(topPane);
        QVERIFY(splitView->isVisible());
        const qreal originalHeight = topPane->height();
        const QPoint start = splitView->mapToScene(
            QPointF(splitView->width() / 2, topPane->y() + topPane->height() + 4)).toPoint();
        QTest::mousePress(&window, Qt::LeftButton, Qt::NoModifier, start);
        QTest::mouseMove(&window, start + QPoint(0, 80), 80);
        QTest::mouseRelease(&window, Qt::LeftButton, Qt::NoModifier, start + QPoint(0, 80));
        QTest::qWait(80);
        QVERIFY2(topPane->height() > originalHeight + 35,
                 qPrintable(QStringLiteral("%1 height did not change: %2 -> %3")
                                 .arg(topPaneName).arg(originalHeight).arg(topPane->height())));
    };
    const auto dragColumnDivider = [&window, page](const QString &headerCellName) {
        QQuickItem *headerCell = nullptr;
        QTRY_VERIFY_WITH_TIMEOUT((headerCell = findVisualItem(page, headerCellName)), 1000);
        const qreal originalWidth = headerCell->width();
        const QPoint start = headerCell->mapToScene(
            QPointF(headerCell->width() - 2, headerCell->height() / 2)).toPoint();
        QTest::mousePress(&window, Qt::LeftButton, Qt::NoModifier, start);
        QTest::mouseMove(&window, start + QPoint(20, 0), 20);
        QTest::mouseMove(&window, start + QPoint(80, 0), 80);
        QTest::mouseRelease(&window, Qt::LeftButton, Qt::NoModifier, start + QPoint(80, 0));
        QTest::qWait(80);
        headerCell = findVisualItem(page, headerCellName);
        QVERIFY(headerCell);
        QVERIFY2(headerCell->width() > originalWidth + 35,
                 qPrintable(QStringLiteral("%1 column width did not change: %2 -> %3")
                                .arg(headerCellName).arg(originalWidth).arg(headerCell->width())));
    };

    auto *fileController = page->findChild<FileBrowserController *>();
    QVERIFY(fileController);
    QVERIFY(openPageFile(page, QUrl::fromLocalFile(rcdPath)));
    QTRY_VERIFY_WITH_TIMEOUT(!fileController->loading(), 5000);
    auto *structuredLeftPane = page->findChild<QQuickItem *>(
        QStringLiteral("pnl_filebrowser_navigation"));
    QVERIFY(structuredLeftPane);
    QVERIFY2(structuredLeftPane->width() <= 222,
             qPrintable(QStringLiteral("left pane should start minimized, actual width: %1")
                            .arg(structuredLeftPane->width())));
    auto *structuredRightPane = page->findChild<QQuickItem *>(
        QStringLiteral("col_filebrowser_details"));
    QVERIFY(structuredRightPane);
    QVERIFY2(structuredRightPane->width() <= 282,
             qPrintable(QStringLiteral("right pane should start minimized, actual width: %1")
                            .arg(structuredRightPane->width())));
    auto *structuredDetailsButton = page->findChild<QQuickItem *>(
        QStringLiteral("btn_filebrowser_toggle_details"));
    QVERIFY(structuredDetailsButton);
    QVERIFY(QMetaObject::invokeMethod(structuredDetailsButton, "clicked"));
    QTRY_VERIFY_WITH_TIMEOUT(!structuredRightPane->isVisible(), 1000);
    QVERIFY(QMetaObject::invokeMethod(structuredDetailsButton, "clicked"));
    QTRY_VERIFY_WITH_TIMEOUT(structuredRightPane->isVisible(), 1000);
    dragColumnDivider(QStringLiteral("header_filebrowser_0"));
    dragFirstDivider(QStringLiteral("sp_filebrowser_columns"),
                     QStringLiteral("pnl_filebrowser_navigation"));

    auto *scdController = page->findChild<ScdViewerController *>();
    QVERIFY(scdController);
    QVERIFY(openPageFile(page, QUrl::fromLocalFile(scdPath)));
    QTRY_VERIFY_WITH_TIMEOUT(!scdController->loading(), 5000);
    auto *scdLeftPane = page->findChild<QQuickItem *>(QStringLiteral("pnl_scd_tree"));
    QVERIFY(scdLeftPane);
    QVERIFY2(scdLeftPane->width() <= 242,
             qPrintable(QStringLiteral("SCD left pane should start minimized, actual width: %1")
                            .arg(scdLeftPane->width())));
    auto *scdRightPane = page->findChild<QQuickItem *>(QStringLiteral("col_scd_related"));
    auto *scdDetailsButton = page->findChild<QQuickItem *>(
        QStringLiteral("btn_scd_toggle_details"));
    QVERIFY(scdRightPane);
    QVERIFY(scdDetailsButton);
    QVERIFY(QMetaObject::invokeMethod(scdDetailsButton, "clicked"));
    QTRY_VERIFY_WITH_TIMEOUT(!scdRightPane->isVisible(), 1000);
    QVERIFY(QMetaObject::invokeMethod(scdDetailsButton, "clicked"));
    QTRY_VERIFY_WITH_TIMEOUT(scdRightPane->isVisible(), 1000);
    dragColumnDivider(QStringLiteral("header_scd_dataobjects_0"));
    dragFirstDivider(QStringLiteral("sp_scd_columns"), QStringLiteral("pnl_scd_tree"));
    dragTopDivider(QStringLiteral("sp_scd_middle_rows"),
                   QStringLiteral("pnl_scd_model_details"));
}

void ScdViewerControllerTest::capturesStructuredBrowserPages()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    const QString rcdPath = writeScd(directory, QStringLiteral("forwarding.rcd"), R"(
<!Entity=RCD>
<遥信转发信息>
@ sn yxNo reference des alias type negative timeTag priv
# 1 100 IED1/LD0$ST$Pos$stVal 断路器合位 POS SPS Positive true NULL
</遥信转发信息>
<遥测转发信息>
@ sn ycNo reference des alias type timeTag factor offset threshold priv
# 2 200 IED1/LD0$MX$A$mag$f A相电流 IA FLOAT true 1 0 0.1 NULL
</遥测转发信息>
)");
    const QString cimePath = writeScd(directory, QStringLiteral("station.e"), R"(
<Substation::SB>
@ sn mRID name pathName
# 1 SUB1 东城站 /区域/东城站
</Substation::SB>
<FesYC::SB>
@ fields
# 1 YC1 unused SUB1 unused A相电流 1.0 0.0
</FesYC::SB>
<FesYX::SB>
@ fields
# 1 YX1 unused SUB1 unused 断路器位置 1.0 0.0
</FesYX::SB>
)");
    const QString workbookPath = directory.filePath(QStringLiteral("master.xlsx"));
    QXlsx::Document workbook;
    QVERIFY(workbook.addSheet(QStringLiteral("遥信表")));
    workbook.write(1, 1, QStringLiteral("点号"));
    workbook.write(1, 2, QStringLiteral("信号名称"));
    workbook.write(1, 3, QStringLiteral("所属厂站"));
    workbook.write(2, 1, 1);
    workbook.write(2, 2, QStringLiteral("断路器合位"));
    workbook.write(2, 3, QStringLiteral("东城站"));
    workbook.write(3, 1, 2);
    workbook.write(3, 2, QStringLiteral("隔离开关位置"));
    workbook.write(3, 3, QStringLiteral("东城站"));
    QVERIFY(workbook.addSheet(QStringLiteral("遥测表")));
    workbook.write(1, 1, QStringLiteral("点号"));
    workbook.write(1, 2, QStringLiteral("遥测量名称"));
    workbook.write(1, 3, QStringLiteral("单位"));
    workbook.write(2, 1, 3);
    workbook.write(2, 2, QStringLiteral("A相电流"));
    workbook.write(2, 3, QStringLiteral("A"));
    QVERIFY(workbook.saveAs(workbookPath));

    QQmlEngine engine;
    QQmlComponent component(&engine,
                            QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/FileAnalysis/qml/pages/FileAnalysisPage.qml")));
    QScopedPointer<QObject> pageObject(component.create());
    QVERIFY2(pageObject, qPrintable(component.errorString()));
    auto *page = qobject_cast<QQuickItem *>(pageObject.get());
    QVERIFY(page);
    auto *controller = page->findChild<FileBrowserController *>();
    QVERIFY(controller);

    QQuickWindow window;
    window.setColor(QColor(QStringLiteral("#f3f7fc")));
    window.resize(1600, 1000);
    page->setParentItem(window.contentItem());
    page->setSize(QSizeF(1600, 1000));
    window.show();
    QTest::qWait(100);

    const QString outputDirectory = visualQaOutputDirectory();
    QVERIFY(QDir().mkpath(outputDirectory));
    const QList<QPair<QString, QString>> cases = {
        {rcdPath, QStringLiteral("rcd-implementation.png")},
        {workbookPath, QStringLiteral("pointtable-implementation.png")},
        {cimePath, QStringLiteral("cime-implementation.png")},
    };
    for (const auto &entry : cases) {
        QVERIFY(openPageFile(page, QUrl::fromLocalFile(entry.first)));
        QTRY_VERIFY_WITH_TIMEOUT(!controller->loading(), 5000);
        QVERIFY2(controller->errorMessage().isEmpty(), qPrintable(controller->errorMessage()));
        QTest::qWait(120);
        auto *sourceViewButton = page->findChild<QQuickItem *>(
            QStringLiteral("btn_filebrowser_source_view"));
        QVERIFY(sourceViewButton);
        QCOMPARE(sourceViewButton->isVisible(), entry.first != workbookPath);
        auto *detailsButton = page->findChild<QQuickItem *>(
            QStringLiteral("btn_filebrowser_toggle_details"));
        auto *detailsPane = page->findChild<QQuickItem *>(
            QStringLiteral("col_filebrowser_details"));
        QVERIFY(detailsButton);
        QVERIFY(detailsPane);
        QVERIFY(QMetaObject::invokeMethod(detailsButton, "clicked"));
        QTRY_VERIFY_WITH_TIMEOUT(!detailsPane->isVisible(), 1000);
        QVERIFY(QMetaObject::invokeMethod(detailsButton, "clicked"));
        QTRY_VERIFY_WITH_TIMEOUT(detailsPane->isVisible(), 1000);
        const QImage image = window.grabWindow();
        QVERIFY(!image.isNull());
        QVERIFY2(image.save(QDir(outputDirectory).filePath(entry.second)),
                 qPrintable(entry.second));
    }

    auto *scdController = page->findChild<ScdViewerController *>();
    QVERIFY(scdController);
    const QString scdPath = writeScd(directory, QStringLiteral("station.scd"), validScd());
    QVERIFY(!scdPath.isEmpty());
    QVERIFY(openPageFile(page, QUrl::fromLocalFile(scdPath)));
    QTRY_VERIFY_WITH_TIMEOUT(!scdController->loading(), 5000);
    QVERIFY2(scdController->errorMessage().isEmpty(), qPrintable(scdController->errorMessage()));
    QTest::qWait(120);
    const QImage scdImage = window.grabWindow();
    QVERIFY(!scdImage.isNull());
    QVERIFY(scdImage.save(QDir(outputDirectory).filePath(QStringLiteral("scd-implementation.png"))));
}

int main(int argc, char **argv)
{
    QStandardPaths::setTestModeEnabled(true);
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QGuiApplication app(argc, argv);
#ifdef Q_OS_WIN
    QFontDatabase::addApplicationFont(QStringLiteral("C:/Windows/Fonts/msyh.ttc"));
    QFontDatabase::addApplicationFont(QStringLiteral("C:/Windows/Fonts/SegoeIcons.ttf"));
    app.setFont(QFont(QStringLiteral("Microsoft YaHei")));
#endif
    ScdViewerControllerTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstscdviewercontroller.moc"
