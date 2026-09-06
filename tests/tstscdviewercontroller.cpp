#include <QtTest>

#include "scdviewercontroller.h"
#include "filebrowsercontroller.h"

#include <QFile>
#include <QDir>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <xlsxdocument.h>

class ScdViewerControllerTest : public QObject
{
    Q_OBJECT

private slots:
    void loadsAndBrowsesModel();
    void filtersTree();
    void rejectsUnsupportedAndMalformedFiles();
    void browsesRcdFile();
    void browsesCimeFile();
    void browsesMasterStationWorkbook();
    void validatesAndLocatesIssues();
    void createsFileAnalysisPage();
    void opensMultipleDocumentTabs();
    void opensValidationPanelAndLocatesIssue();
    void resizesFileAnalysisColumns();
    void capturesStructuredBrowserPages();
};

namespace {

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

void ScdViewerControllerTest::createsFileAnalysisPage()
{
    QQmlEngine engine;
    QQmlComponent component(&engine,
                            QUrl(QStringLiteral("qrc:/qt/qml/PowerCommTools/qml/pages/FileAnalysisPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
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
        QUrl(QStringLiteral("qrc:/qt/qml/PowerCommTools/qml/pages/FileAnalysisWorkspacePage.qml")));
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

    const QString outputDirectory = QDir::current().filePath(QStringLiteral("visualqa"));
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
                            QUrl(QStringLiteral("qrc:/qt/qml/PowerCommTools/qml/pages/FileAnalysisPage.qml")));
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
    controller->openFile(QUrl::fromLocalFile(rcdPath));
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

    auto *severityCombo = page->findChild<QQuickItem *>(
        QStringLiteral("cmb_validation_severity"));
    QVERIFY(severityCombo);
    severityCombo->setProperty("currentIndex", 1);
    controller->setValidationSeverityFilter(QStringLiteral("error"));
    QQuickItem *locateButton = nullptr;
    QTRY_VERIFY_WITH_TIMEOUT(
        (locateButton = findVisualItem(page, QStringLiteral("btn_validation_locate_0"))), 1000);
    QVERIFY(locateButton->isEnabled());

    const QString outputDirectory = QDir::current().filePath(QStringLiteral("visualqa"));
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
                            QUrl(QStringLiteral("qrc:/qt/qml/PowerCommTools/qml/pages/FileAnalysisPage.qml")));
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
    fileController->openFile(QUrl::fromLocalFile(rcdPath));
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

    fileController->closeFile();
    auto *scdController = page->findChild<ScdViewerController *>();
    QVERIFY(scdController);
    scdController->openFile(QUrl::fromLocalFile(scdPath));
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
                            QUrl(QStringLiteral("qrc:/qt/qml/PowerCommTools/qml/pages/FileAnalysisPage.qml")));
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

    const QString outputDirectory = QDir::current().filePath(QStringLiteral("visualqa"));
    QVERIFY(QDir().mkpath(outputDirectory));
    const QList<QPair<QString, QString>> cases = {
        {rcdPath, QStringLiteral("rcd-implementation.png")},
        {workbookPath, QStringLiteral("pointtable-implementation.png")},
        {cimePath, QStringLiteral("cime-implementation.png")},
    };
    for (const auto &entry : cases) {
        controller->openFile(QUrl::fromLocalFile(entry.first));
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

    controller->closeFile();
    auto *scdController = page->findChild<ScdViewerController *>();
    QVERIFY(scdController);
    const QString scdPath = writeScd(directory, QStringLiteral("station.scd"), validScd());
    QVERIFY(!scdPath.isEmpty());
    scdController->openFile(QUrl::fromLocalFile(scdPath));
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
