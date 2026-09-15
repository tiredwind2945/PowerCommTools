#include <QtTest>

#include "iec61850servercontroller.h"

#include <QCoreApplication>
#include <QFile>
#include <QSettings>
#include <QSet>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTemporaryDir>

class Iec61850ServerControllerTest : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();
    void init();
    void loadsIedsAndClassifiesFourTelemetryGroups();
    void filtersAndSelectsIedLeaves();
    void filtersPointsByIndividualColumns();
    void distinguishesDuplicateReferencesByAccessPoint();
    void rejectsUnsupportedAndMalformedModels();
    void buildModelTreeRowsByProtocolHierarchy();
    void startsSelectedIedWithCoreServer();
    void loadsDualNetworkAddressesSelectedByDefault();
    void alignsSelectionWhenNetworkLegHasNoAddress();
    void recognizesNetworkHelperInvocationExactly();

private:
    QTemporaryDir m_settingsDirectory;
};

void Iec61850ServerControllerTest::initTestCase()
{
    QVERIFY(m_settingsDirectory.isValid());
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTests"));
    QCoreApplication::setApplicationName(QStringLiteral("Iec61850ServerController"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope,
                       m_settingsDirectory.path());
}

void Iec61850ServerControllerTest::init()
{
    QSettings settings;
    settings.clear();
    settings.sync();
    QCOMPARE(settings.status(), QSettings::NoError);
}

namespace {

QByteArray testScd()
{
    return R"(<SCL xmlns="http://www.iec.ch/61850/2003/SCL" version="2007">
<Header id="simulator"/>
<IED name="IED_A" manufacturer="PowerComm" desc="线路一保护">
  <AccessPoint name="S1"><Server><LDevice inst="LD0">
    <LN lnClass="GGIO" inst="1" lnType="GGIO-T"/>
  </LDevice></Server></AccessPoint>
</IED>
<IED name="IED_B" manufacturer="PowerComm" desc="线路二测控">
  <AccessPoint name="S1"><Server><LDevice inst="LD0">
    <LN lnClass="GGIO" inst="1" lnType="GGIO-T"/>
  </LDevice></Server></AccessPoint>
</IED>
<DataTypeTemplates>
  <LNodeType id="GGIO-T" lnClass="GGIO">
    <DO name="Ind1" type="SPS-T" desc="保护动作"/>
    <DO name="AnIn1" type="MV-T" desc="电流"/>
    <DO name="SPCSO1" type="SPC-T" desc="开关控制"/>
    <DO name="AnOut1" type="APC-T" desc="有功设定"/>
  </LNodeType>
  <DOType id="SPS-T" cdc="SPS"><DA name="stVal" bType="BOOLEAN" fc="ST"/></DOType>
  <DOType id="MV-T" cdc="MV"><DA name="mag" bType="Struct" type="AnalogueValue" fc="MX"/></DOType>
  <DOType id="SPC-T" cdc="SPC"><DA name="Oper" bType="Struct" type="BoolOperate" fc="CO"/></DOType>
  <DOType id="APC-T" cdc="APC"><DA name="Oper" bType="Struct" type="FloatOperate" fc="CO"/></DOType>
  <DAType id="AnalogueValue"><BDA name="f" bType="FLOAT32"/></DAType>
  <DAType id="BoolOperate"><BDA name="ctlVal" bType="BOOLEAN"/></DAType>
  <DAType id="FloatOperate"><BDA name="ctlVal" bType="FLOAT32"/></DAType>
  <EnumType id="VendorEnum"><EnumVal ord="1000">vendor-high</EnumVal></EnumType>
  <EnumType id="multiplier"><EnumVal ord="0"/></EnumType>
</DataTypeTemplates>
</SCL>)";
}

QByteArray dualNetworkScd()
{
    QByteArray contents = testScd();
    const QByteArray communication = R"(
<Communication>
  <SubNetwork name="StationBus-A" type="8-MMS">
    <ConnectedAP iedName="IED_A" apName="S1"><Address><P type="IP">192.168.10.11</P><P type="IP-SUBNET">255.255.255.0</P></Address></ConnectedAP>
    <ConnectedAP iedName="IED_B" apName="S1"><Address><P type="IP">192.168.10.12</P><P type="IP-SUBNET">255.255.255.0</P></Address></ConnectedAP>
  </SubNetwork>
  <SubNetwork name="StationBus-B" type="8-MMS">
    <ConnectedAP iedName="IED_A" apName="S1"><Address><P type="IP">192.168.20.11</P><P type="IP-SUBNET">255.255.255.0</P></Address></ConnectedAP>
    <ConnectedAP iedName="IED_B" apName="S1"><Address><P type="IP">192.168.20.12</P><P type="IP-SUBNET">255.255.255.0</P></Address></ConnectedAP>
  </SubNetwork>
</Communication>
)";
    contents.replace("<IED name=\"IED_A\"", communication + "<IED name=\"IED_A\"");
    return contents;
}

QByteArray multiAccessPointScd()
{
    return R"(<SCL xmlns="http://www.iec.ch/61850/2003/SCL" version="2007">
<Header id="multi-access-point"/>
<IED name="IED_A">
  <AccessPoint name="S1"><Server><LDevice inst="LD0">
    <LN lnClass="GGIO" inst="1" lnType="GGIO-T"/>
  </LDevice></Server></AccessPoint>
  <AccessPoint name="S2"><Server><LDevice inst="LD0">
    <LN lnClass="GGIO" inst="1" lnType="GGIO-T"/>
  </LDevice></Server></AccessPoint>
</IED>
<DataTypeTemplates>
  <LNodeType id="GGIO-T" lnClass="GGIO"><DO name="Ind1" type="SPS-T" desc="保护动作"/></LNodeType>
  <DOType id="SPS-T" cdc="SPS"><DA name="stVal" bType="BOOLEAN" fc="ST"/></DOType>
</DataTypeTemplates>
</SCL>)";
}

QByteArray partialDualNetworkScd()
{
    QByteArray contents = dualNetworkScd();
    contents.replace(
        "    <ConnectedAP iedName=\"IED_A\" apName=\"S1\"><Address><P type=\"IP\">192.168.20.11</P><P type=\"IP-SUBNET\">255.255.255.0</P></Address></ConnectedAP>\n",
        "");
    return contents;
}

QString writeFile(QTemporaryDir &directory, const QString &name, const QByteArray &contents)
{
    const QString path = directory.filePath(name);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(contents) != contents.size())
        return {};
    file.close();
    return path;
}

} // namespace

void Iec61850ServerControllerTest::loadsIedsAndClassifiesFourTelemetryGroups()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = writeFile(directory, QStringLiteral("station.scd"), testScd());
    QVERIFY(!path.isEmpty());

    Iec61850ServerController controller;
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
    QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));
    QCOMPARE(controller.fileName(), QStringLiteral("station.scd"));
    QCOMPARE(controller.iedCount(), 2);
    QCOMPARE(controller.currentIedName(), QStringLiteral("IED_A"));
    QCOMPARE(controller.categoryCount(0), 1);
    QCOMPARE(controller.categoryCount(1), 1);
    QCOMPARE(controller.categoryCount(2), 1);
    QCOMPARE(controller.categoryCount(3), 1);
    QCOMPARE(controller.pointCount(), 4);
    QVERIFY(!controller.prepareNetworkConfiguration());
    QVERIFY(controller.errorText().contains(QStringLiteral("Communication")));
    QVERIFY(!controller.updatePoint(0, QStringLiteral("true")));
    QVERIFY(controller.errorText().contains(QStringLiteral("启动服务")));
}

void Iec61850ServerControllerTest::filtersAndSelectsIedLeaves()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = writeFile(directory, QStringLiteral("station.icd"), testScd());
    Iec61850ServerController controller;
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);

    controller.setIedSearchText(QStringLiteral("测控"));
    QCOMPARE(controller.iedModel()->rowCount(), 1);
    QVERIFY(controller.selectIed(0));
    QCOMPARE(controller.currentIedName(), QStringLiteral("IED_B"));
    QCOMPARE(controller.currentIedDescription(), QStringLiteral("线路二测控"));
}

void Iec61850ServerControllerTest::filtersPointsByIndividualColumns()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = writeFile(directory, QStringLiteral("station.scd"), testScd());
    Iec61850ServerController controller;
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
    QCOMPARE(controller.visiblePointCount(), 1);

    const QList<QPair<int, QString>> matchingFilters = {
        {0, QStringLiteral("保护动作")},
        {1, QStringLiteral("Ind1")},
        {2, QStringLiteral("S1")},
        {3, QStringLiteral("st")},
        {4, QStringLiteral("SPS")},
        {5, QStringLiteral("boolean")},
        {6, QStringLiteral("—")},
        {7, QStringLiteral("未读取")},
        {8, QStringLiteral("—")},
        {9, QStringLiteral("模拟可改")},
    };
    for (const auto &[column, text] : matchingFilters) {
        controller.setPointColumnFilter(column, text);
        QCOMPARE(controller.visiblePointCount(), 1);
        controller.setPointColumnFilter(column, QStringLiteral("not-present"));
        QCOMPARE(controller.visiblePointCount(), 0);
        controller.setPointColumnFilter(column, {});
        QCOMPARE(controller.visiblePointCount(), 1);
    }

    controller.setPointColumnFilter(0, QStringLiteral("保护"));
    controller.setPointColumnFilter(3, QStringLiteral("ST"));
    QCOMPARE(controller.visiblePointCount(), 1);
    controller.setPointColumnFilter(5, QStringLiteral("FLOAT"));
    QCOMPARE(controller.visiblePointCount(), 0);
    controller.setPointColumnFilter(5, {});
    controller.setPointColumnFilter(0, {});
    controller.setPointColumnFilter(3, {});

    controller.setCategory(2);
    controller.setPointColumnFilter(9, QStringLiteral("客户端请求"));
    QCOMPARE(controller.visiblePointCount(), 1);
    controller.setPointColumnFilter(9, {});
    controller.setPointColumnFilter(-1, QStringLiteral("ignored"));
    QCOMPARE(controller.visiblePointCount(), 1);
}

void Iec61850ServerControllerTest::distinguishesDuplicateReferencesByAccessPoint()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = writeFile(directory, QStringLiteral("multi-ap.scd"),
                                   multiAccessPointScd());
    Iec61850ServerController controller;
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
    QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));
    QCOMPARE(controller.pointCount(), 2);

    const auto roles = controller.pointModel()->roleNames();
    const int referenceRole = roles.key("pointReference");
    const int accessPointRole = roles.key("accessPoint");
    QVERIFY(referenceRole >= Qt::UserRole);
    QVERIFY(accessPointRole >= Qt::UserRole);
    QCOMPARE(controller.pointModel()->data(controller.pointModel()->index(0, 0),
                                           referenceRole).toString(),
             controller.pointModel()->data(controller.pointModel()->index(1, 0),
                                           referenceRole).toString());
    const QSet<QString> accessPoints = {
        controller.pointModel()->data(controller.pointModel()->index(0, 0),
                                      accessPointRole).toString(),
        controller.pointModel()->data(controller.pointModel()->index(1, 0),
                                      accessPointRole).toString(),
    };
    QCOMPARE(accessPoints, QSet<QString>({QStringLiteral("S1"), QStringLiteral("S2")}));
}

void Iec61850ServerControllerTest::rejectsUnsupportedAndMalformedModels()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    Iec61850ServerController controller;

    const QString textPath = writeFile(directory, QStringLiteral("station.txt"), testScd());
    controller.openModel(QUrl::fromLocalFile(textPath));
    QVERIFY(!controller.hasModel());
    QVERIFY(controller.errorText().contains(QStringLiteral("SCD")));

    const QString brokenPath = writeFile(directory, QStringLiteral("broken.cid"), "<SCL><IED>");
    controller.openModel(QUrl::fromLocalFile(brokenPath));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
    QVERIFY(!controller.hasModel());
    QVERIFY(!controller.errorText().isEmpty());
}

void Iec61850ServerControllerTest::buildModelTreeRowsByProtocolHierarchy()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    Iec61850ServerController controller;
    QVERIFY(controller.modelTreeRows().isEmpty());

    const QString path = writeFile(directory, QStringLiteral("station.scd"), testScd());
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
    QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));
    QCOMPARE(controller.pointCount(), 4);

    QVariantList rows = controller.modelTreeRows();
    QCOMPARE(rows.size(), 7);
    QCOMPARE(rows.at(0).toMap().value(QStringLiteral("depth")).toInt(), 0);
    QCOMPARE(rows.at(0).toMap().value(QStringLiteral("label")).toString(),
             QStringLiteral("IED_A"));
    QVERIFY(rows.at(0).toMap().value(QStringLiteral("expanded")).toBool());
    QCOMPARE(rows.at(1).toMap().value(QStringLiteral("depth")).toInt(), 1);
    QCOMPARE(rows.at(1).toMap().value(QStringLiteral("label")).toString(),
             QStringLiteral("IED_ALD0"));
    QCOMPARE(rows.at(2).toMap().value(QStringLiteral("depth")).toInt(), 2);
    QCOMPARE(rows.at(2).toMap().value(QStringLiteral("label")).toString(),
             QStringLiteral("GGIO1"));
    for (int index = 3; index < rows.size(); ++index) {
        QCOMPARE(rows.at(index).toMap().value(QStringLiteral("depth")).toInt(), 3);
        QVERIFY(!rows.at(index).toMap().value(QStringLiteral("label")).toString().isEmpty());
    }

    QVERIFY(controller.selectIed(1));
    QCOMPARE(controller.currentIedName(), QStringLiteral("IED_B"));
    rows = controller.modelTreeRows();
    QCOMPARE(rows.size(), 7);
    QCOMPARE(rows.at(0).toMap().value(QStringLiteral("label")).toString(),
             QStringLiteral("IED_B"));
    QCOMPARE(rows.at(1).toMap().value(QStringLiteral("label")).toString(),
             QStringLiteral("IED_BLD0"));
}

void Iec61850ServerControllerTest::startsSelectedIedWithCoreServer()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = writeFile(directory, QStringLiteral("station.cid"), testScd());
    Iec61850ServerController controller;
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
    QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));

    QTcpServer probe;
    QVERIFY(probe.listen(QHostAddress::LocalHost, 0));
    const quint16 port = probe.serverPort();
    probe.close();

    QVERIFY2(controller.start(QStringLiteral("127.0.0.1"), QString::number(port)),
             qPrintable(controller.errorText()));
    QTRY_VERIFY_WITH_TIMEOUT(controller.running(), 5000);
    QCOMPARE(controller.activeIedNames(), QStringList{QStringLiteral("IED_A")});
    QVERIFY(!controller.updatePoint(0, QStringLiteral("not-a-boolean")));
    QVERIFY(controller.updatePoint(0, QStringLiteral("true")));
    const auto pointRoles = controller.pointModel()->roleNames();
    const int valueRole = pointRoles.key("pointValue");
    const int qualityRole = pointRoles.key("qualityText");
    QTRY_COMPARE_WITH_TIMEOUT(
        controller.pointModel()->data(controller.pointModel()->index(0, 0), valueRole).toString(),
        QStringLiteral("true"), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(
        controller.pointModel()->data(controller.pointModel()->index(0, 0), qualityRole).toString(),
        QStringLiteral("已读取"), 5000);
    QSignalSpy closeReady(&controller, &Iec61850ServerController::closeReady);
    QVERIFY(!controller.requestClose());
    QTRY_VERIFY_WITH_TIMEOUT(!controller.running() && !controller.busy(), 5000);
    QVERIFY(controller.activeIedNames().isEmpty());
    QVERIFY(controller.iedSessionCounts().isEmpty());
    QCOMPARE(controller.pointModel()->data(controller.pointModel()->index(0, 0),
                                           qualityRole).toString(),
             QStringLiteral("数据陈旧"));
    QTRY_COMPARE_WITH_TIMEOUT(closeReady.count(), 1, 5000);
    QVERIFY(controller.requestClose());
}

void Iec61850ServerControllerTest::loadsDualNetworkAddressesSelectedByDefault()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = writeFile(directory, QStringLiteral("dual-network.scd"),
                                   dualNetworkScd());
    QVERIFY(!path.isEmpty());

    Iec61850ServerController controller;
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
    QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));
    QVERIFY(controller.dualNetworkAvailable());
    QVERIFY(!controller.useBNetwork());
    QCOMPARE(controller.networkIedCount(), 2);
    QCOMPARE(controller.selectedNetworkIedCount(), 2);
    QCOMPARE(controller.currentIedName(), QStringLiteral("IED_A"));

    const int treeAddressRole = controller.iedModel()->roleNames().key("iedAddress");
    QVERIFY(treeAddressRole >= Qt::UserRole);
    QCOMPARE(controller.iedModel()->data(controller.iedModel()->index(0, 0),
                                         treeAddressRole).toString(),
             QStringLiteral("192.168.10.11 / 192.168.20.11"));

    const int addressRole = controller.networkIedModel()->roleNames().key("serviceAddress");
    const int selectedRole = controller.networkIedModel()->roleNames().key("selected");
    QCOMPARE(controller.networkIedModel()->data(controller.networkIedModel()->index(0, 0),
                                                addressRole).toString(),
             QStringLiteral("192.168.10.11"));
    QVERIFY(controller.networkIedModel()->data(controller.networkIedModel()->index(0, 0),
                                               selectedRole).toBool());
    QVERIFY(controller.setNetworkIedSelected(0, false));
    QCOMPARE(controller.selectedNetworkIedCount(), 1);
    QCOMPARE(controller.currentIedName(), QStringLiteral("IED_B"));
    QVERIFY(controller.setNetworkIedSelected(0, true));
    QCOMPARE(controller.selectedNetworkIedCount(), 2);

    controller.setUseBNetwork(true);
    QCOMPARE(controller.networkIedModel()->data(controller.networkIedModel()->index(0, 0),
                                                addressRole).toString(),
             QStringLiteral("192.168.20.11"));
    QVERIFY(controller.setNetworkIedSelected(0, false));
    QCOMPARE(controller.selectedNetworkIedCount(), 1);
    controller.selectAllNetworkIeds(false);
    QCOMPARE(controller.selectedNetworkIedCount(), 0);
    controller.selectAllNetworkIeds(true);
    QCOMPARE(controller.selectedNetworkIedCount(), 2);
}

void Iec61850ServerControllerTest::alignsSelectionWhenNetworkLegHasNoAddress()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = writeFile(directory, QStringLiteral("partial-dual-network.scd"),
                                   partialDualNetworkScd());
    Iec61850ServerController controller;
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
    QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));
    controller.setUseBNetwork(false);
    QVERIFY(controller.selectIed(0));
    QCOMPARE(controller.currentIedName(), QStringLiteral("IED_A"));

    controller.setUseBNetwork(true);
    QCOMPARE(controller.selectedNetworkIedCount(), 1);
    QCOMPARE(controller.currentIedName(), QStringLiteral("IED_B"));
}

void Iec61850ServerControllerTest::recognizesNetworkHelperInvocationExactly()
{
    char executable[] = "powercommtools";
    char helper[] = "--apply-iec61850-network";
    char endpoint[] = "endpoint";
    char identity[] = "identity";
    char unrelated[] = "--unrelated";
    char *valid[] = {executable, helper, endpoint, identity};
    char *wrongCommand[] = {executable, unrelated, endpoint, identity};

    QVERIFY(isIec61850NetworkHelperInvocation(4, valid));
    QVERIFY(!isIec61850NetworkHelperInvocation(3, valid));
    QVERIFY(!isIec61850NetworkHelperInvocation(4, wrongCommand));
}

QTEST_GUILESS_MAIN(Iec61850ServerControllerTest)
#include "tstiec61850servercontroller.moc"
