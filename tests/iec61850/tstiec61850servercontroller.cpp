#include <QtTest>

#include "iec61850servercontroller.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkInterface>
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
    void searchesDisplayedPresetValue();
    void filtersAfterPointModelReset();
    void replacesCachedPointsOnModelReload();
    void distinguishesDuplicateReferencesByAccessPoint();
    void rejectsUnsupportedAndMalformedModels();
    void restoresLastSuccessfulModel();
    void tracksObservedReportStatesPerAssociation();
    void buildModelTreeRowsByProtocolHierarchy();
    void startsSelectedIedWithCoreServer();
    void loadsDualNetworkAddressesSelectedByDefault();
    void alignsSelectionWhenNetworkLegHasNoAddress();
    void recognizesNetworkHelperInvocationExactly();
    void restrictsRecoveryRecordTakeover();
    void serializesRecoveryRecordFields();
    void decodesRecoveryRecordForPhysicalInterface();
    void resolvesRecoveryInterface();
    void keepsRecoveryRecordByRule();
    void retainsFailedRollbackAddresses();
    void configuresConnectionLimit();
    void duplicateAddressProbeFailsClosed();
    void detectsLocalServiceAddressConflicts();
    void allowsCloseAfterCleanupFailure();
    void rejectsOutOfRangeSimulationValues();
    void presetsValuesBeforeStart();
    void readsUnitsAndEnumLabelsFromScl();
    void usesLoadedSnapshotAfterSourceChanged_data();
    void usesLoadedSnapshotAfterSourceChanged();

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

void Iec61850ServerControllerTest::searchesDisplayedPresetValue()
{
    Iec61850PointRow point;
    point.name = QStringLiteral("Point1");
    point.accessPoint = QStringLiteral("AP1");
    point.domain = QStringLiteral("LD1");
    point.reference = QStringLiteral("LD1/Point1");
    point.value = QStringLiteral("current-value");

    Iec61850PointModel source;
    source.setRows({point});
    Iec61850PointFilterModel filter;
    filter.setSourceModel(&source);

    // 未预设时按当前值匹配；预设后只匹配用户看到的值。
    filter.setSearchText(QStringLiteral("CURRENT-VALUE"));
    QCOMPARE(filter.rowCount(), 1);
    source.setPresetValue(point.accessPoint, point.domain, point.reference,
                          QStringLiteral("preset-value"));
    QCOMPARE(filter.rowCount(), 0);
    filter.setSearchText(QStringLiteral("PRESET-VALUE"));
    QCOMPARE(filter.rowCount(), 1);
    source.setPresetValue(point.accessPoint, point.domain, point.reference,
                          QStringLiteral("replacement"));
    QCOMPARE(filter.rowCount(), 0);
    filter.setSearchText(QStringLiteral("replacement"));
    QCOMPARE(filter.rowCount(), 1);

    // 空字符串和 false 仍是有效预设，不应回退匹配当前值。
    source.setPresetValue(point.accessPoint, point.domain, point.reference, QStringLiteral(""));
    QCOMPARE(filter.rowCount(), 0);
    filter.setSearchText(QStringLiteral("current-value"));
    QCOMPARE(filter.rowCount(), 0);
    source.setPresetValue(point.accessPoint, point.domain, point.reference, false);
    filter.setSearchText(QStringLiteral("FALSE"));
    QCOMPARE(filter.rowCount(), 1);

    // 清除预设时应立即重新按当前值匹配。
    filter.setSearchText(QStringLiteral("current-value"));
    QCOMPARE(filter.rowCount(), 0);
    source.setPresetValue(point.accessPoint, point.domain, point.reference, {});
    QCOMPARE(filter.rowCount(), 1);
    filter.setSearchText(QStringLiteral("point1"));
    QCOMPARE(filter.rowCount(), 1);
    filter.setSearchText(QStringLiteral("not-present"));
    QCOMPARE(filter.rowCount(), 0);
    filter.setSearchText({});
    QCOMPARE(filter.rowCount(), 1);
}

void Iec61850ServerControllerTest::filtersAfterPointModelReset()
{
    Iec61850PointRow signal;
    signal.name = QStringLiteral("Signal");
    Iec61850PointRow measurement;
    measurement.name = QStringLiteral("Measurement");
    measurement.category = Iec61850PointRow::Telemetry;
    Iec61850PointModel source;
    Iec61850PointFilterModel filter;
    filter.setSourceModel(&source);
    source.setRows({signal, measurement});
    QCOMPARE(filter.rowCount(), 1);
    QCOMPARE(filter.index(0, 0).data(Iec61850PointModel::NameRole).toString(), signal.name);
    filter.setColumnFilter(Iec61850PointFilterModel::NameColumn, QStringLiteral("absent"));
    QCOMPARE(filter.rowCount(), 0);
    filter.setColumnFiltersEnabled(false);
    QCOMPARE(filter.rowCount(), 1);
    filter.setCategory(Iec61850PointRow::Telemetry);
    source.setRows({signal, measurement});
    QCOMPARE(filter.rowCount(), 1);
    QCOMPARE(filter.index(0, 0).data(Iec61850PointModel::NameRole).toString(), measurement.name);
    filter.setColumnFiltersEnabled(true);
    QCOMPARE(filter.rowCount(), 0);
    filter.setColumnFilter(Iec61850PointFilterModel::NameColumn, {});
    QCOMPARE(filter.rowCount(), 1);
    source.setRows({});
    QCOMPARE(filter.rowCount(), 0);
}

void Iec61850ServerControllerTest::replacesCachedPointsOnModelReload()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = writeFile(directory, QStringLiteral("first.scd"), testScd());
    Iec61850ServerController controller;
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY(!controller.loading());
    QVERIFY(controller.hasModel());
    QVERIFY(controller.updatePoint(0, QStringLiteral("true")));
    QVERIFY(controller.selectIed(1));
    QVERIFY(controller.selectIed(0));
    QByteArray replacement = testScd();
    replacement.replace("Ind1", "Replacement");
    const QString replacementPath = writeFile(directory, QStringLiteral("second.scd"), replacement);
    QVERIFY(!replacementPath.isEmpty());
    controller.openModel(QUrl::fromLocalFile(replacementPath));
    QTRY_VERIFY(!controller.loading());
    const auto *model = controller.pointModel();
    QCOMPARE(model->rowCount(), 1);
    const QModelIndex index = model->index(0, 0);
    QVERIFY(index.data(model->roleNames().key("pointReference"))
                .toString().contains(QStringLiteral("Replacement")));
    QVERIFY(!index.data(model->roleNames().key("hasPreset")).toBool());
}

void Iec61850ServerControllerTest::tracksObservedReportStatesPerAssociation()
{
    using namespace PowerComm::Iec61850;
    QTemporaryDir directory;
    const QString path = writeFile(directory, QStringLiteral("station.scd"), testScd());
    QVERIFY(!path.isEmpty());
    Iec61850ServerController controller;
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
    QVERIFY(controller.hasModel());
    auto *server = controller.findChild<Iec61850Server *>();
    QVERIFY(server);
    auto *model = controller.reportStateModel();
    const auto roles = model->roleNames();
    const auto data = [&](int row, const char *role) {
        return model->data(model->index(row, 0), roles.key(role));
    };
    QCOMPARE(model->rowCount(), 0);

    const AssociationInfo first{1, QStringLiteral("192.0.2.1"), {}, QStringLiteral("IED_A"), {}, QStringLiteral("S1")};
    const AssociationInfo second{2, QStringLiteral("192.0.2.2"), {}, QStringLiteral("IED_A"), {}, QStringLiteral("S1")};
    const AssociationInfo other{3, QStringLiteral("192.0.2.3"), {}, QStringLiteral("IED_B"), {}, QStringLiteral("S1")};
    emit server->associationConnected(first);
    emit server->associationConnected(second);
    emit server->associationConnected(other);
    QCOMPARE(model->rowCount(), 2);
    QVERIFY(!data(0, "stateKnown").toBool());
    QCOMPARE(data(0, "associationId").toString(), QStringLiteral("1"));
    QCOMPARE(data(0, "remoteIp").toString(), first.remoteIp);

    ReportControlState invalid{first, {}, true, QDateTime::currentDateTime()};
    emit server->reportControlStateChanged(invalid);
    QVERIFY(!data(0, "stateKnown").toBool());
    invalid.reportReference = QStringLiteral("IED_ALD0/LLN0$RP$Events01");
    invalid.association.accessPoint = QStringLiteral("other");
    emit server->reportControlStateChanged(invalid);
    QVERIFY(!data(0, "stateKnown").toBool());

    ReportControlState state{first, QStringLiteral("IED_ALD0/LLN0$RP$Events01"), true,
                             QDateTime::currentDateTime()};
    emit server->reportControlStateChanged(state);
    QCOMPARE(model->rowCount(), 2);
    QVERIFY(data(0, "stateKnown").toBool());
    QVERIFY(data(0, "reportEnabled").toBool());
    QCOMPARE(data(0, "reportReference").toString(), state.reportReference);
    QVERIFY(!data(0, "changedAt").toString().isEmpty());
    QVERIFY(!data(1, "stateKnown").toBool());
    state.reportEnabled = false;
    emit server->reportControlStateChanged(state);
    QVERIFY(!data(0, "reportEnabled").toBool());
    ReportControlState secondState{second, state.reportReference, true,
                                   QDateTime::currentDateTime()};
    emit server->reportControlStateChanged(secondState);
    QCOMPARE(model->rowCount(), 2);
    QVERIFY(!data(0, "reportEnabled").toBool());
    QVERIFY(data(1, "reportEnabled").toBool());
    state.reportReference = QStringLiteral("IED_ALD0/LLN0$BR$Alarms01");
    emit server->reportControlStateChanged(state);
    QCOMPARE(model->rowCount(), 3);
    state.association = other;
    emit server->reportControlStateChanged(state);
    QVERIFY(controller.selectIed(1));
    QCOMPARE(model->rowCount(), 1);
    QCOMPARE(data(0, "associationId").toString(), QStringLiteral("3"));
    QVERIFY(data(0, "stateKnown").toBool());
    emit server->associationDisconnected(other);
    QCOMPARE(model->rowCount(), 0);
    emit server->reportControlStateChanged(state); // 迟到事件不能恢复已断开的会话。
    QCOMPARE(model->rowCount(), 0);
    QVERIFY(controller.selectIed(0));
    QCOMPARE(model->rowCount(), 3);
    emit server->associationDisconnected(first);
    QCOMPARE(model->rowCount(), 1);
    QCOMPARE(data(0, "associationId").toString(), QStringLiteral("2"));
    emit server->stateChanged(Iec61850Server::Stopped);
    QCOMPARE(model->rowCount(), 0);
}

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
    // 未启动时的编辑记为预设，不直接写协议栈。
    QVERIFY(controller.updatePoint(0, QStringLiteral("true")));
    QVERIFY(controller.statusText().contains(QStringLiteral("预设")));
    const auto roles = controller.pointModel()->roleNames();
    QCOMPARE(controller.pointModel()->data(controller.pointModel()->index(0, 0),
                                          roles.key("pointValue")).toString(),
             QStringLiteral("—"));
    QCOMPARE(controller.pointModel()->data(controller.pointModel()->index(0, 0),
                                          roles.key("presetValue")).toString(),
             QStringLiteral("true"));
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

void Iec61850ServerControllerTest::restoresLastSuccessfulModel()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = writeFile(directory, QStringLiteral("station.scd"), testScd());
    QVERIFY(!path.isEmpty());
    {
        Iec61850ServerController controller;
        QVERIFY(!controller.restoreLastModel());
        controller.openModel(QUrl::fromLocalFile(path));
        QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
        QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));
    }
    const QString key = QStringLiteral("protocols/iec61850/server/lastModelPath");
    QCOMPARE(QSettings().value(key).toString(), path);
    {
        Iec61850ServerController controller;
        QVERIFY(controller.restoreLastModel());
        QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
        QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));
        QCOMPARE(controller.fileName(), QStringLiteral("station.scd"));
        const QString broken = writeFile(directory, QStringLiteral("broken.cid"), "<SCL><IED>");
        controller.openModel(QUrl::fromLocalFile(broken));
        QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
        QVERIFY(!controller.errorText().isEmpty());
        QCOMPARE(controller.fileName(), QStringLiteral("station.scd"));
        QCOMPARE(QSettings().value(key).toString(), path);
    }
    QVERIFY(QFile::remove(path));
    Iec61850ServerController missing;
    QVERIFY(missing.restoreLastModel());
    QTRY_VERIFY_WITH_TIMEOUT(!missing.loading(), 5000);
    QVERIFY(!missing.hasModel());
    QVERIFY(missing.errorText().contains(QStringLiteral("station.scd")));
    QCOMPARE(QSettings().value(key).toString(), path);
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
    // 窗口可能因清理期间出现新快照而保留，随后正常启停不应重放上一次退出。
    QVERIFY2(controller.start(QStringLiteral("127.0.0.1"), QString::number(port)),
             qPrintable(controller.errorText()));
    QTRY_VERIFY_WITH_TIMEOUT(controller.running(), 5000);
    controller.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.running() && !controller.busy(), 5000);
    QCOMPARE(closeReady.count(), 1);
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

void Iec61850ServerControllerTest::restrictsRecoveryRecordTakeover()
{
    const QString other = QStringLiteral("powercomm61850");
    const QString self = QStringLiteral("powercommtools");
    constexpr qint64 selfPid = 4242;
    constexpr qint64 otherPid = 1717;

    // 旧版本记录或归属信息不完整：按可接管处理，避免升级后永久阻塞用户。
    QVERIFY(iec61850MayTakeOverRecovery(QString(), 0, selfPid, false));
    QVERIFY(iec61850MayTakeOverRecovery(QString(), otherPid, selfPid, true));
    QVERIFY(iec61850MayTakeOverRecovery(other, 0, selfPid, true));
    // 本进程自己的记录必须可接管，停止清理依赖它。
    QVERIFY(iec61850MayTakeOverRecovery(self, selfPid, selfPid, true));
    // 其它仍在运行的实例持有记录时不得接管，否则会删除其正在使用的服务地址。
    QVERIFY(!iec61850MayTakeOverRecovery(other, otherPid, selfPid, true));
    QVERIFY(!iec61850MayTakeOverRecovery(self, otherPid, selfPid, true));
    // 持有记录的实例已结束：遗留记录按崩溃恢复处理。
    QVERIFY(iec61850MayTakeOverRecovery(other, otherPid, selfPid, false));
}

void Iec61850ServerControllerTest::serializesRecoveryRecordFields()
{
    Iec61850NetworkOperation operation;
    operation.interfaceIndex = 7;
    operation.systemName = QStringLiteral("eth0");
    operation.displayName = QStringLiteral("以太网");
    const QStringList addresses{QStringLiteral("192.168.10.11"),
                                QStringLiteral("192.168.10.12")};

    // 记录格式与所有者身份是恢复流程的对外契约，字段名不允许随手更改。
    const QByteArray bytes = encodeIec61850RecoveryRecord(
        operation, addresses, QStringLiteral("powercomm61850"), 4242);
    const QJsonObject object = QJsonDocument::fromJson(bytes).object();
    QCOMPARE(object.value(QStringLiteral("version")).toInt(), 1);
    QCOMPARE(object.value(QStringLiteral("interfaceIndex")).toInt(), 7);
    QCOMPARE(object.value(QStringLiteral("systemName")).toString(), QStringLiteral("eth0"));
    QCOMPARE(object.value(QStringLiteral("displayName")).toString(), QStringLiteral("以太网"));
    QCOMPARE(object.value(QStringLiteral("ownerExecutable")).toString(),
             QStringLiteral("powercomm61850"));
    QCOMPARE(qint64(object.value(QStringLiteral("ownerPid")).toDouble()), qint64(4242));
    QCOMPARE(object.value(QStringLiteral("addresses")).toArray().size(), 2);

    // 字节损坏（无法解析）与内容无效（版本或地址不合法）必须区分处理。
    Iec61850RecoveryRecord damaged;
    QVERIFY(!decodeIec61850RecoveryRecord(QByteArrayLiteral("not-json"), &damaged));
    QVERIFY(damaged.damaged);

    Iec61850RecoveryRecord unsupported;
    QVERIFY(!decodeIec61850RecoveryRecord(QByteArrayLiteral("{\"version\":2}"), &unsupported));
    QVERIFY(!unsupported.damaged);

    Iec61850RecoveryRecord invalidAddress;
    const QByteArray invalidBytes = encodeIec61850RecoveryRecord(
        operation, {QStringLiteral("127.0.0.1")}, QStringLiteral("powercomm61850"), 42);
    QVERIFY(!decodeIec61850RecoveryRecord(invalidBytes, &invalidAddress));
    QVERIFY(!invalidAddress.damaged);

    // 变更地址必须全部来自本次请求。
    QVERIFY(iec61850ChangedAddressesWithinRequest(addresses, {addresses.first()}));
    QVERIFY(iec61850ChangedAddressesWithinRequest(addresses, {}));
    QVERIFY(!iec61850ChangedAddressesWithinRequest(addresses, {QStringLiteral("10.0.0.1")}));
    QVERIFY(!iec61850ChangedAddressesWithinRequest(
        addresses, {addresses.first(), QStringLiteral("10.0.0.1")}));
}

void Iec61850ServerControllerTest::decodesRecoveryRecordForPhysicalInterface()
{
    // 恢复记录只在物理网卡上生效：本机没有可用于校验的网卡时跳过该项。
    int interfaceIndex = 0;
    QString systemName;
    for (const QNetworkInterface &candidate : QNetworkInterface::allInterfaces()) {
        if (candidate.type() != QNetworkInterface::Ethernet
            && candidate.type() != QNetworkInterface::Wifi) {
            continue;
        }
        if (isVirtualNetworkInterface(candidate))
            continue;
        interfaceIndex = candidate.index();
        systemName = candidate.name();
        break;
    }
    if (interfaceIndex <= 0)
        QSKIP("本机没有可用于恢复记录校验的物理网卡");

    Iec61850NetworkOperation operation;
    operation.interfaceIndex = interfaceIndex;
    operation.systemName = systemName;
    const QStringList addresses{QStringLiteral("192.168.10.11")};
    const QByteArray bytes = encodeIec61850RecoveryRecord(
        operation, addresses, QStringLiteral("powercomm61850"), 4242);

    Iec61850RecoveryRecord record;
    QVERIFY(decodeIec61850RecoveryRecord(bytes, &record));
    QVERIFY(!record.damaged);
    // 恢复记录只描述“移除遗留地址”，不带保留语义。
    QVERIFY(record.operation.remove);
    QVERIFY(!record.operation.retainAddresses);
    QCOMPARE(record.operation.interfaceIndex, interfaceIndex);
    QCOMPARE(record.operation.systemName, systemName);
    QCOMPARE(record.operation.addresses, addresses);
    QCOMPARE(record.ownerExecutable, QStringLiteral("powercomm61850"));
    QCOMPARE(record.ownerPid, qint64(4242));
    // 记录属于其它仍在运行的实例时不得接管。
    QVERIFY(!iec61850MayTakeOverRecovery(record.ownerExecutable, record.ownerPid, 1234, true));
}

void Iec61850ServerControllerTest::resolvesRecoveryInterface()
{
    int interfaceIndex = 0;
    QString systemName;
    for (const QNetworkInterface &candidate : QNetworkInterface::allInterfaces()) {
        if (candidate.type() != QNetworkInterface::Ethernet
            && candidate.type() != QNetworkInterface::Wifi) {
            continue;
        }
        if (isVirtualNetworkInterface(candidate))
            continue;
        interfaceIndex = candidate.index();
        systemName = candidate.name();
        break;
    }
    if (interfaceIndex <= 0)
        QSKIP("本机没有可用于恢复记录校验的物理网卡");

    Iec61850NetworkOperation operation;
    operation.interfaceIndex = interfaceIndex;
    operation.systemName = systemName;
    operation.addresses = {QStringLiteral("192.168.10.11")};

    // 序号与系统名都命中。
    QCOMPARE(iec61850ResolveRecoveryInterface(operation), interfaceIndex);

    // 网卡被重新枚举（序号变化）但系统名仍在：仍能定位，否则记录会一直无法清理。
    Iec61850NetworkOperation renamed = operation;
    renamed.interfaceIndex = 999999;
    QCOMPARE(iec61850ResolveRecoveryInterface(renamed), interfaceIndex);

    // 网卡已拔除：按缺失处理，调用方清除记录后继续，不应挡住配置与清理。
    Iec61850NetworkOperation removed = operation;
    removed.interfaceIndex = 999999;
    removed.systemName = QStringLiteral("no-such-interface");
    QCOMPARE(iec61850ResolveRecoveryInterface(removed), 0);

    QCOMPARE(iec61850ResolveRecoveryInterface(Iec61850NetworkOperation{}), 0);
}

void Iec61850ServerControllerTest::duplicateAddressProbeFailsClosed()
{
    QVERIFY(!iec61850ProbeDuplicateAddress({}, "eth0", "192.168.1.10").isEmpty());
#ifdef Q_OS_LINUX
    QTemporaryDir dir;
    const auto stub = [&](const QByteArray &version, int exitCode) {
        const QString path = writeFile(dir, "arping", "#!/bin/sh\nif [ \"$1\" = \"-V\" ]; then echo \"" + version
            + "\"; exit 0; fi\n[ \"$1\" = \"-D\" ] || exit 2\n[ \"$3\" = \"-I\" ] || exit 2\nexit " + QByteArray::number(exitCode) + "\n");
        QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        return path;
    };
    QVERIFY(iec61850ProbeDuplicateAddress(stub("arping from iputils", 0), "eth0", "192.168.1.10").isEmpty());
    QVERIFY(iec61850ProbeDuplicateAddress(stub("arping from iputils", 1), "eth0", "192.168.1.10").contains("192.168.1.10"));
    QVERIFY(!iec61850ProbeDuplicateAddress(stub("arping from iputils", 2), "eth0", "192.168.1.10").isEmpty());
    QVERIFY(!iec61850ProbeDuplicateAddress(stub("incompatible arping", 0), "eth0", "192.168.1.10").isEmpty());
    const QStringList addresses{"192.168.1.10", "192.168.1.11", "192.168.1.12"};
    QVERIFY(iec61850ProbeDuplicateAddresses(stub("arping from iputils", 0), "eth0", addresses).isEmpty());
    const QString selective = writeFile(dir, "arping-selective",
        "#!/bin/sh\nif [ \"$1\" = \"-V\" ]; then echo 'arping from iputils'; exit 0; fi\n"
        "[ \"$7\" = '192.168.1.11' ] && exit 1\nexit 0\n");
    QVERIFY(QFile::setPermissions(selective, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
    QVERIFY(iec61850ProbeDuplicateAddresses(selective, "eth0", addresses).contains("192.168.1.11"));
    QVERIFY(iec61850ProbeDuplicateAddresses({}, "eth0", {}).isEmpty());
#endif
}

void Iec61850ServerControllerTest::detectsLocalServiceAddressConflicts()
{
    // 承载网卡 eth0 = 172.18.87.10/24，另一张物理网卡 eth1 = 192.168.1.5/24。
    const QVector<Iec61850LocalAddressEntry> entries{
        {QStringLiteral("172.18.87.10"), QStringLiteral("255.255.255.0"),
         QStringLiteral("eth0"), 7},
        // 上次未清理的 /32 辅助地址：可复用，不算冲突。
        {QStringLiteral("172.18.87.236"), QStringLiteral("255.255.255.255"),
         QStringLiteral("eth0"), 7},
        {QStringLiteral("192.168.1.5"), QStringLiteral("255.255.255.0"),
         QStringLiteral("eth1"), 9},
    };

    // 承载网卡同网段的新服务地址可以添加。
    QVERIFY(iec61850FindLocalAddressConflicts(
                entries, 7, {QStringLiteral("172.18.87.235")}).isEmpty());
    QVERIFY(iec61850FindLocalAddressConflicts(
                entries, 7, {QStringLiteral("172.18.87.236")}).isEmpty());

    // 不同网段：192.168.1.x 与承载网卡 172.18.87.0/24 不在同一网段，仿真不会生效。
    const auto otherSubnet = iec61850FindLocalAddressConflicts(
        entries, 7, {QStringLiteral("192.168.1.20")});
    QCOMPARE(otherSubnet.size(), 1);
    QCOMPARE(int(otherSubnet.first().kind), int(Iec61850AddressConflictKind::SubnetMismatch));
    QCOMPARE(otherSubnet.first().detail, QStringLiteral("172.18.87.0/24"));
    QVERIFY(otherSubnet.first().reason.contains(QStringLiteral("172.18.87.0/24")));
    const auto unrelatedSubnet = iec61850FindLocalAddressConflicts(
        entries, 7, {QStringLiteral("10.10.10.10")});
    QCOMPARE(unrelatedSubnet.size(), 1);
    QCOMPARE(int(unrelatedSubnet.first().kind), int(Iec61850AddressConflictKind::SubnetMismatch));

    // 与承载网卡主地址重复：不能把本机地址再当作服务地址。
    const auto sameAsCarrier = iec61850FindLocalAddressConflicts(
        entries, 7, {QStringLiteral("172.18.87.10")});
    QCOMPARE(sameAsCarrier.size(), 1);
    QCOMPARE(sameAsCarrier.first().address, QStringLiteral("172.18.87.10"));
    QCOMPARE(int(sameAsCarrier.first().kind),
             int(Iec61850AddressConflictKind::OccupiedByLocalAddress));
    QVERIFY(sameAsCarrier.first().reason.contains(QStringLiteral("eth0")));

    // 与另一张网卡的地址完全相同仍按地址重复处理，优先于网段判定。
    const auto duplicateOnOther = iec61850FindLocalAddressConflicts(
        entries, 7, {QStringLiteral("192.168.1.5")});
    QCOMPARE(duplicateOnOther.size(), 1);
    QCOMPARE(int(duplicateOnOther.first().kind),
             int(Iec61850AddressConflictKind::OccupiedByLocalAddress));
    QVERIFY(duplicateOnOther.first().reason.contains(QStringLiteral("eth1")));

    // 多个地址混合时只返回冲突项，顺序与请求一致。
    const auto mixed = iec61850FindLocalAddressConflicts(
        entries, 7, {QStringLiteral("172.18.87.235"), QStringLiteral("192.168.1.20"),
                     QStringLiteral("172.18.87.11"), QStringLiteral("192.168.1.30")});
    QCOMPARE(mixed.size(), 2);
    QCOMPARE(mixed.at(0).address, QStringLiteral("192.168.1.20"));
    QCOMPARE(mixed.at(1).address, QStringLiteral("192.168.1.30"));

    // 非法地址不做判定；承载网卡未知时不做网段结论，但地址重复仍然报告。
    QVERIFY(iec61850FindLocalAddressConflicts(entries, 7, {QStringLiteral("not-an-ip")}).isEmpty());
    QVERIFY(iec61850FindLocalAddressConflicts(entries, 0, {QStringLiteral("10.10.10.10")}).isEmpty());
    const auto unknownCarrier = iec61850FindLocalAddressConflicts(
        entries, 0, {QStringLiteral("172.18.87.236")});
    QCOMPARE(unknownCarrier.size(), 1);
    QVERIFY(unknownCarrier.first().reason.contains(QStringLiteral("eth0")));
}

void Iec61850ServerControllerTest::configuresConnectionLimit()
{
    Iec61850ServerController controller;
    QCOMPARE(controller.maxMmsConnections(), 5);
    controller.setMaxMmsConnections(16);
    QCOMPARE(controller.maxMmsConnections(), 16);
    controller.setMaxMmsConnections(0);
    controller.setMaxMmsConnections(65);
    QCOMPARE(controller.maxMmsConnections(), 16);
    Iec61850ServerController restored;
    QCOMPARE(restored.maxMmsConnections(), 16);
}

void Iec61850ServerControllerTest::retainsFailedRollbackAddresses()
{
    QStringList addresses{"192.168.1.10", "192.168.1.11", "192.168.1.12"};
    QStringList removed;
    const auto error = iec61850RollbackAddresses(&addresses, [&](const QString &ip) {
        removed.append(ip);
        return ip.endsWith("11") ? QStringLiteral("permission denied") : QString();
    });
    QCOMPARE(removed, QStringList({"192.168.1.12", "192.168.1.11", "192.168.1.10"}));
    QCOMPARE(addresses, QStringList({"192.168.1.11"}));
    QVERIFY(error.contains("192.168.1.11"));
    QVERIFY(iec61850KeepsRecoveryRecord(addresses, false, true));
    QVERIFY(iec61850RollbackAddresses(&addresses, [](const QString &) { return QString(); }).isEmpty());
    QVERIFY(addresses.isEmpty());
}

void Iec61850ServerControllerTest::usesLoadedSnapshotAfterSourceChanged_data()
{
    QTest::addColumn<bool>("remove");
    QTest::newRow("deleted") << true;
    QTest::newRow("overwritten") << false;
}

void Iec61850ServerControllerTest::usesLoadedSnapshotAfterSourceChanged()
{
    QFETCH(bool, remove);
    QTemporaryDir dir;
    const QString path = writeFile(dir, "snapshot.scd", testScd());
    Iec61850ServerController controller;
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY(!controller.loading());
    QVERIFY(controller.hasModel());
    if (remove)
        QVERIFY(QFile::remove(path));
    else
        QVERIFY(!writeFile(dir, "snapshot.scd", QByteArray("not XML")).isEmpty());
    QTcpServer probe;
    QVERIFY(probe.listen(QHostAddress::LocalHost, 0));
    const auto port = probe.serverPort();
    probe.close();
    QVERIFY(controller.start("127.0.0.1", QString::number(port)));
    QTRY_VERIFY(controller.running());
    const int valueRole = controller.pointModel()->roleNames().key("pointValue");
    QTRY_COMPARE(controller.pointModel()->data(controller.pointModel()->index(0, 0), valueRole).toString(), QStringLiteral("false"));
    QVERIFY(controller.updatePoint(0, "true"));
    QTRY_COMPARE(controller.pointModel()->data(controller.pointModel()->index(0, 0), valueRole).toString(), QStringLiteral("true"));
    controller.stop();
    QTRY_VERIFY(!controller.running() && !controller.busy());
}

void Iec61850ServerControllerTest::keepsRecoveryRecordByRule()
{
    const QStringList changed{QStringLiteral("192.168.10.11")};
    // 清理模式：保留记录，供停止服务时移除辅助 IP。
    QVERIFY(iec61850KeepsRecoveryRecord(changed, false, false));
    // 操作失败 → 保留，供崩溃恢复；与是否要求保留地址无关。
    QVERIFY(iec61850KeepsRecoveryRecord(changed, false, true));
    QVERIFY(iec61850KeepsRecoveryRecord(changed, true, true));
    // 用户要求保留地址且本次成功 → 清除记录，避免后续操作删除明确保留的地址。
    QVERIFY(!iec61850KeepsRecoveryRecord(changed, true, false));
    // 没有实际改动（例如地址已存在）→ 无需恢复记录。
    QVERIFY(!iec61850KeepsRecoveryRecord({}, true, true));
    QVERIFY(!iec61850KeepsRecoveryRecord({}, false, false));
}

void Iec61850ServerControllerTest::allowsCloseAfterCleanupFailure()
{
    Iec61850ServerController controller;
    QSignalSpy closeReady(&controller, &Iec61850ServerController::closeReady);
    QSignalSpy cleanupFailed(&controller,
                             &Iec61850ServerController::networkCleanupFailedOnClose);
    QVERIFY(controller.activeServiceAddresses().isEmpty());

    controller.simulateCleanupFailureWhileClosing(
        QStringLiteral("已取消管理员授权，网络未修改。"));
    // 已生效地址必须能在运行态页面展示（清理失败时地址仍在系统里）。
    QCOMPARE(controller.activeServiceAddresses().size(), 1);
    QCOMPARE(controller.activeServiceAddresses().at(0).toString(),
             QStringLiteral("192.0.2.10"));

    // 清理失败不能静默退出，也不能直接关窗：必须先让用户决定。
    QCOMPARE(cleanupFailed.count(), 1);
    QCOMPARE(closeReady.count(), 0);
    // 关闭被拒后用户仍能看到原因，而不是停在“关不掉”的循环里。
    QVERIFY(controller.errorText().contains(QStringLiteral("已取消管理员授权")));

    // 选择“保留地址并退出”后，关闭流程（含统一版再次询问）必须放行。
    controller.closeKeepingNetworkAddresses();
    QCOMPARE(closeReady.count(), 1);
    QVERIFY(controller.requestClose());
}

void Iec61850ServerControllerTest::rejectsOutOfRangeSimulationValues()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QByteArray model = R"(<SCL xmlns="http://www.iec.ch/61850/2003/SCL"><Header id="int"/>
<IED name="IED_A"><AccessPoint name="S1"><Server><LDevice inst="LD0">
  <LN lnClass="GGIO" inst="1" lnType="GGIO-T"/>
</LDevice></Server></AccessPoint></IED>
<DataTypeTemplates>
  <LNodeType id="GGIO-T" lnClass="GGIO"><DO name="Cnt1" type="INS-T"/></LNodeType>
  <DOType id="INS-T" cdc="INS"><DA name="stVal" bType="INT16" fc="ST"/></DOType>
</DataTypeTemplates></SCL>)";
    const QString path = writeFile(directory, QStringLiteral("int.cid"), model);
    Iec61850ServerController controller;
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
    QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));
    controller.setCategory(Iec61850PointRow::TeleSignal);
    QCOMPARE(controller.visiblePointCount(), 1);

    // 越界值必须在这里拒绝：交给 Core 截断会静默给出与输入不一致的模拟值。
    QVERIFY(!controller.updatePoint(0, QStringLiteral("40000")));
    QVERIFY2(controller.errorText().contains(QStringLiteral("范围")),
             qPrintable(controller.errorText()));
    QVERIFY(!controller.updatePoint(0, QStringLiteral("abc")));
    // 未启动时合法输入作为预设保存，不直接写协议栈。
    QVERIFY(controller.updatePoint(0, QStringLiteral("-12")));

    controller.setCategory(Iec61850PointRow::Telemetry);
    // 另一个模型覆盖 FLOAT32 的有限范围以及正常数值。
    QByteArray floatModel = model;
    floatModel.replace("cdc=\"INS\"", "cdc=\"MV\"");
    floatModel.replace("bType=\"INT16\" fc=\"ST\"", "bType=\"FLOAT32\" fc=\"MX\"");
    floatModel.replace("name=\"stVal\"", "name=\"f\"");
    const QString floatPath = writeFile(directory, QStringLiteral("float.cid"), floatModel);
    controller.openModel(QUrl::fromLocalFile(floatPath));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
    QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));
    QCOMPARE(controller.visiblePointCount(), 1);
    QVERIFY(!controller.updatePoint(0, QStringLiteral("1e39")));
    QVERIFY(!controller.updatePoint(0, QStringLiteral("-1e39")));
    QVERIFY(!controller.updatePoint(0, QStringLiteral("1e-46")));
    QVERIFY(controller.updatePoint(0, QStringLiteral("3.4e38")));
}

void Iec61850ServerControllerTest::presetsValuesBeforeStart()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = writeFile(directory, QStringLiteral("station.cid"), testScd());
    Iec61850ServerController controller;
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
    QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));

    const auto pointRoles = controller.pointModel()->roleNames();
    const int valueRole = pointRoles.key("pointValue");
    const int pendingRole = pointRoles.key("pending");
    const int presetRole = pointRoles.key("presetValue");
    const int hasPresetRole = pointRoles.key("hasPreset");
    // 服务未启动：点值还没从 Core 回读，显示为“—”。
    QCOMPARE(controller.pointModel()->data(controller.pointModel()->index(0, 0), valueRole).toString(),
             QStringLiteral("—"));
    QVERIFY(!controller.pointModel()->data(controller.pointModel()->index(0, 0), hasPresetRole).toBool());

    // 未启动：值先记入预设，点表标记待应用。
    QVERIFY(controller.updatePoint(0, QStringLiteral("true")));
    QVERIFY(controller.statusText().contains(QStringLiteral("预设")));
    QCOMPARE(controller.pointModel()->data(controller.pointModel()->index(0, 0), valueRole).toString(),
             QStringLiteral("—"));
    QVERIFY(controller.pointModel()->data(controller.pointModel()->index(0, 0), pendingRole).toBool());
    QCOMPARE(controller.pointModel()->data(controller.pointModel()->index(0, 0), presetRole).toString(),
             QStringLiteral("true"));
    QVERIFY(controller.pointModel()->data(controller.pointModel()->index(0, 0), hasPresetRole).toBool());

    // 切换 IED 会重建点表，预设仍属于原来的点；再次编辑应替换原值。
    QVERIFY(controller.selectIed(1));
    QVERIFY(controller.selectIed(0));
    QCOMPARE(controller.pointModel()->data(controller.pointModel()->index(0, 0), presetRole).toString(),
             QStringLiteral("true"));
    QVERIFY(controller.pointModel()->data(controller.pointModel()->index(0, 0), pendingRole).toBool());
    QVERIFY(controller.updatePoint(0, QStringLiteral("false")));
    QCOMPARE(controller.pointModel()->data(controller.pointModel()->index(0, 0), presetRole).toString(),
             QStringLiteral("false"));
    QVERIFY(!controller.updatePoint(0, QStringLiteral("invalid")));
    QCOMPARE(controller.pointModel()->data(controller.pointModel()->index(0, 0), presetRole).toString(),
             QStringLiteral("false"));
    QVERIFY(controller.updatePoint(0, QStringLiteral("true")));

    QTcpServer probe;
    QVERIFY(probe.listen(QHostAddress::LocalHost, 0));
    const quint16 port = probe.serverPort();
    probe.close();
    QVERIFY2(controller.start(QStringLiteral("127.0.0.1"), QString::number(port)),
             qPrintable(controller.errorText()));
    QTRY_VERIFY_WITH_TIMEOUT(controller.running(), 5000);
    // 启动后预设必须自动生效，不必再手工设置一次。
    QTRY_COMPARE_WITH_TIMEOUT(
        controller.pointModel()->data(controller.pointModel()->index(0, 0), valueRole).toString(),
        QStringLiteral("true"), 5000);
    QVERIFY(controller.statusText().contains(QStringLiteral("已应用")));
    QVERIFY(!controller.pointModel()->data(controller.pointModel()->index(0, 0), hasPresetRole).toBool());
    controller.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.running() && !controller.busy(), 5000);
}

void Iec61850ServerControllerTest::readsUnitsAndEnumLabelsFromScl()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    // 单位是 LN 实例值（DOI/SDI units），枚举名称来自 DataTypeTemplates/EnumType。
    const QByteArray model = R"(<SCL xmlns="http://www.iec.ch/61850/2003/SCL"><Header id="units"/>
<IED name="IED_A"><AccessPoint name="S1"><Server><LDevice inst="LD0">
  <LN lnClass="GGIO" inst="1" lnType="GGIO-T">
    <DOI name="AnIn1">
      <SDI name="mag"><DAI name="f"><Val>1.500000</Val></DAI></SDI>
      <SDI name="units">
        <DAI name="SIUnit"><Val>V</Val></DAI>
        <DAI name="multiplier"><Val>k</Val></DAI>
      </SDI>
    </DOI>
    <DOI name="Ind1"><SDI name="stVal"><DAI name="stVal"><Val>1</Val></DAI></SDI></DOI>
  </LN>
</LDevice></Server></AccessPoint></IED>
<DataTypeTemplates>
  <LNodeType id="GGIO-T" lnClass="GGIO">
    <DO name="AnIn1" type="MV-T" desc="母线电压"/>
    <DO name="Ind1" type="ENS-T" desc="运行模式"/>
  </LNodeType>
  <DOType id="MV-T" cdc="MV"><DA name="mag" bType="Struct" type="AnalogValue" fc="MX"/></DOType>
  <DOType id="ENS-T" cdc="ENS"><DA name="stVal" bType="Enum" type="Mode" fc="ST"/></DOType>
  <DAType id="AnalogValue"><BDA name="f" bType="FLOAT32"/></DAType>
  <EnumType id="Mode"><EnumVal ord="-1">无效</EnumVal><EnumVal ord="1">就地</EnumVal><EnumVal ord="1000">远方</EnumVal></EnumType>
</DataTypeTemplates></SCL>)";
    const QString path = writeFile(directory, QStringLiteral("units.cid"), model);
    Iec61850ServerController controller;
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.loading(), 5000);
    QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));
    QCOMPARE(controller.pointCount(), 2);

    auto *points = controller.pointModel();
    const auto roles = points->roleNames();
    // 点表按分类过滤：先看遥信（ENS.stVal）的枚举标签。
    QCOMPARE(controller.visiblePointCount(), 1);
    QCOMPARE(points->data(points->index(0, 0), roles.key("pointReference")).toString(),
             QStringLiteral("LD0/GGIO1.Ind1.stVal"));
    const QVariantList options =
        points->data(points->index(0, 0), roles.key("enumOptions")).toList();
    QCOMPARE(options.size(), 3);
    QCOMPARE(options.at(0).toMap().value(QStringLiteral("ord")).toInt(), -1);
    QCOMPARE(options.at(0).toMap().value(QStringLiteral("label")).toString(),
             QStringLiteral("无效"));
    QCOMPARE(options.at(2).toMap().value(QStringLiteral("ord")).toInt(), 1000);
    QVERIFY(controller.updatePoint(0, QStringLiteral("-1")));
    QVERIFY(controller.updatePoint(0, QStringLiteral("1000")));
    QVERIFY(!controller.updatePoint(0, QStringLiteral("2147483648")));

    // 再切到遥测：multiplier "k" + SIUnit "V" → "kV"
    controller.setCategory(Iec61850PointRow::Telemetry);
    QCOMPARE(controller.visiblePointCount(), 1);
    QCOMPARE(points->data(points->index(0, 0), roles.key("pointReference")).toString(),
             QStringLiteral("LD0/GGIO1.AnIn1.mag.f"));
    QCOMPARE(points->data(points->index(0, 0), roles.key("unit")).toString(),
             QStringLiteral("kV"));
    QVERIFY(points->data(points->index(0, 0), roles.key("enumOptions")).toList().isEmpty());
}

QTEST_GUILESS_MAIN(Iec61850ServerControllerTest)
#include "tstiec61850servercontroller.moc"
