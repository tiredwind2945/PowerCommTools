#include <QtTest>

#include "scdviewercontroller.h"

#include <QFile>
#include <QTemporaryDir>

class ScdViewerControllerTest : public QObject
{
    Q_OBJECT

private slots:
    void loadsAndBrowsesModel();
    void filtersTree();
    void rejectsUnsupportedAndMalformedFiles();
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
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
    QVERIFY(!controller.errorMessage().isEmpty());
    QVERIFY(!controller.hasDocument());
}

QTEST_MAIN(ScdViewerControllerTest)

#include "tstscdviewercontroller.moc"
