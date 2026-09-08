#include <QtTest>

#include "iec61850servercontroller.h"

#include <QFile>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTemporaryDir>

class Iec61850ServerControllerTest : public QObject
{
    Q_OBJECT
private slots:
    void loadsIedsAndClassifiesFourTelemetryGroups();
    void filtersAndSelectsIedLeaves();
    void rejectsUnsupportedAndMalformedModels();
    void startsSelectedIedWithCoreServer();
};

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
</DataTypeTemplates>
</SCL>)";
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
    QVERIFY(!controller.updatePoint(0, QStringLiteral("not-a-boolean")));
    QVERIFY(controller.updatePoint(0, QStringLiteral("true")));
    const int valueRole = controller.pointModel()->roleNames().key("pointValue");
    QTRY_COMPARE_WITH_TIMEOUT(
        controller.pointModel()->data(controller.pointModel()->index(0, 0), valueRole).toString(),
        QStringLiteral("true"), 5000);
    controller.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.running() && !controller.busy(), 5000);
}

QTEST_GUILESS_MAIN(Iec61850ServerControllerTest)
#include "tstiec61850servercontroller.moc"
