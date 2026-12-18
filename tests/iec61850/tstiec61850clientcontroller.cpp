#include "iec61850clientcontroller.h"
#include "iec61850clientsessionmanager.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QHostAddress>
#include <QFile>
#include <QJsonDocument>
#include <QSettings>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>

namespace {

QByteArray tlv(quint8 tag, const QByteArray &content)
{
    QByteArray output;
    output.append(char(tag));
    if (content.size() < 128) {
        output.append(char(content.size()));
    } else {
        output.append(char(0x82));
        output.append(char(content.size() >> 8));
        output.append(char(content.size()));
    }
    output.append(content);
    return output;
}

QByteArray packet(const QByteArray &payload)
{
    QByteArray frame = QByteArray::fromHex("0300000002f080") + payload;
    frame[2] = char(frame.size() >> 8);
    frame[3] = char(frame.size());
    return frame;
}

QByteArray associationFrames()
{
    return QByteArray::fromHex("0300000b06d00001000200")
        + packet(QByteArray::fromHex("0e750506130100160102c16b3169a003800101a262a512300780010081025101300780010081025101614c304a020101a0456143a10706052b0a030001a203020100a305a103020100be2c282a020103a025a923800300fa00810105820105a4168001018103050000820c03fffffffffffffffffffff8"));
}

QByteArray response(int id, quint8 service, const QByteArray &data)
{
    QByteArray invoke;
    do {
        invoke.prepend(char(id & 255));
        id >>= 8;
    } while (id);
    if (quint8(invoke.at(0)) & 128)
        invoke.prepend(char(0));
    const QByteArray mms = tlv(0xA1, tlv(0x02, invoke) + tlv(service, data));
    return packet(QByteArray::fromHex("01000100")
                  + tlv(0x61, tlv(0x30, QByteArray::fromHex("020103") + tlv(0xA0, mms))));
}

QByteArray nameListResponse(int id, const QStringList &names)
{
    QByteArray identifiers;
    for (const QString &name : names)
        identifiers += tlv(0x1A, name.toUtf8());
    return response(id, 0xA1,
                    tlv(0xA0, identifiers) + tlv(0x81, QByteArray(1, char(0))));
}

QByteArray controllerScd()
{
    return QByteArray("<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\">"
        "<Header id=\"client-controller-test\"/>"
        "<IED name=\"IED1\"><AccessPoint name=\"S1\"><Server><LDevice inst=\"LD0\">"
        "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI-T\">"
        "<DataSet name=\"events\"><FCDA ldInst=\"LD0\" lnClass=\"CSWI\" lnInst=\"1\" "
        "doName=\"Pos\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"brcb01\" datSet=\"events\" buffered=\"true\" "
        "rptID=\"IED1/Events\"><TrgOps dchg=\"true\" gi=\"true\"/></ReportControl>"
        "</LN></LDevice></Server></AccessPoint></IED><DataTypeTemplates>"
        "<LNodeType id=\"CSWI-T\" lnClass=\"CSWI\"><DO name=\"Pos\" type=\"DPC-T\"/>"
        "<DO name=\"Set\" type=\"APC-T\"/></LNodeType>"
        "<DOType id=\"DPC-T\" cdc=\"DPC\"><DA name=\"Oper\" bType=\"Struct\" "
        "type=\"DpcOperate\" fc=\"CO\"/></DOType>"
        "<DOType id=\"APC-T\" cdc=\"APC\"><DA name=\"setVal\" bType=\"FLOAT32\" "
        "fc=\"SP\"/></DOType>"
        "<DAType id=\"DpcOperate\"><BDA name=\"ctlVal\" bType=\"Dbpos\"/></DAType>"
        "</DataTypeTemplates></SCL>");
}

QByteArray ldNameScd()
{
    return QByteArray("<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\">"
        "<Header id=\"client-ldname-test\"/>"
        "<IED name=\"IED1\"><AccessPoint name=\"S1\"><Server>"
        "<LDevice inst=\"LD0\" ldName=\"STATION_LD0\">"
        "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI-T\">"
        "<DataSet name=\"events\"><FCDA ldInst=\"LD0\" lnClass=\"CSWI\" lnInst=\"1\" "
        "doName=\"Pos\" daName=\"stVal\" fc=\"ST\"/></DataSet>"
        "<ReportControl name=\"brcb01\" datSet=\"events\" buffered=\"true\" "
        "rptID=\"IED1/Events\"><TrgOps dchg=\"true\" gi=\"true\"/></ReportControl>"
        "</LN></LDevice></Server></AccessPoint></IED><DataTypeTemplates>"
        "<LNodeType id=\"CSWI-T\" lnClass=\"CSWI\"><DO name=\"Pos\" type=\"DPC-T\"/></LNodeType>"
        "<DOType id=\"DPC-T\" cdc=\"DPC\"><DA name=\"Oper\" bType=\"Struct\" "
        "type=\"DpcOperate\" fc=\"CO\"/></DOType>"
        "<DAType id=\"DpcOperate\"><BDA name=\"ctlVal\" bType=\"Dbpos\"/></DAType>"
        "</DataTypeTemplates></SCL>");
}

// 两个 AccessPoint 复用同一 LDevice 名（无 ldName），MMS 域与点引用完全相同。
QByteArray sharedLogicalDeviceScd()
{
    return QByteArray("<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\">"
        "<Header id=\"client-shared-ld\"/>"
        "<IED name=\"IED1\">"
        "<AccessPoint name=\"S1\"><Server><LDevice inst=\"LD0\">"
        "<LN lnClass=\"GGIO\" inst=\"1\" lnType=\"GGIO-T\"/></LDevice></Server></AccessPoint>"
        "<AccessPoint name=\"S2\"><Server><LDevice inst=\"LD0\">"
        "<LN lnClass=\"GGIO\" inst=\"1\" lnType=\"GGIO-T\"/></LDevice></Server></AccessPoint>"
        "</IED><DataTypeTemplates>"
        "<LNodeType id=\"GGIO-T\" lnClass=\"GGIO\"><DO name=\"Ind1\" type=\"SPS-T\"/></LNodeType>"
        "<DOType id=\"SPS-T\" cdc=\"SPS\"><DA name=\"stVal\" bType=\"BOOLEAN\" fc=\"ST\"/></DOType>"
        "</DataTypeTemplates></SCL>");
}

// S1/S2 各自带服务地址，S1 另有 B 网地址：用于验证访问点选择与点表收敛。
QByteArray multiAccessPointAddressScd()
{
    return QByteArray("<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\">"
        "<Header id=\"client-ap-addresses\"/>"
        "<Communication>"
        "<SubNetwork name=\"StationBus-A\" type=\"8-MMS\">"
        "<ConnectedAP iedName=\"IED1\" apName=\"S1\"><Address><P type=\"IP\">192.168.10.11</P></Address></ConnectedAP>"
        "<ConnectedAP iedName=\"IED1\" apName=\"S2\"><Address><P type=\"IP\">192.168.30.11</P></Address></ConnectedAP>"
        "</SubNetwork>"
        "<SubNetwork name=\"StationBus-B\" type=\"8-MMS\">"
        "<ConnectedAP iedName=\"IED1\" apName=\"S1\"><Address><P type=\"IP\">192.168.20.11</P></Address></ConnectedAP>"
        "</SubNetwork>"
        "</Communication>"
        "<IED name=\"IED1\">"
        "<AccessPoint name=\"S1\"><Server><LDevice inst=\"LD0\">"
        "<LN lnClass=\"GGIO\" inst=\"1\" lnType=\"GGIO-T\"/></LDevice></Server></AccessPoint>"
        "<AccessPoint name=\"S2\"><Server><LDevice inst=\"LD1\">"
        "<LN lnClass=\"GGIO\" inst=\"2\" lnType=\"GGIO-T\"/></LDevice></Server></AccessPoint>"
        "</IED><DataTypeTemplates>"
        "<LNodeType id=\"GGIO-T\" lnClass=\"GGIO\"><DO name=\"Ind1\" type=\"SPS-T\"/></LNodeType>"
        "<DOType id=\"SPS-T\" cdc=\"SPS\"><DA name=\"stVal\" bType=\"BOOLEAN\" fc=\"ST\"/></DOType>"
        "</DataTypeTemplates></SCL>");
}

// 600 个遥信点：用于验证批量读取上限。
QByteArray largeCategoryScd()
{
    QByteArray objects;
    for (int index = 1; index <= 600; ++index)
        objects += QByteArray("<DO name=\"Ind") + QByteArray::number(index) + "\" type=\"SPS-T\"/>";
    return QByteArray("<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\">"
        "<Header id=\"client-large-category\"/>"
        "<IED name=\"IED1\"><AccessPoint name=\"S1\"><Server><LDevice inst=\"LD0\">"
        "<LN lnClass=\"GGIO\" inst=\"1\" lnType=\"GGIO-T\"/></LDevice></Server></AccessPoint></IED>"
        "<DataTypeTemplates><LNodeType id=\"GGIO-T\" lnClass=\"GGIO\">") + objects
        + QByteArray("</LNodeType>"
        "<DOType id=\"SPS-T\" cdc=\"SPS\"><DA name=\"stVal\" bType=\"BOOLEAN\" fc=\"ST\"/></DOType>"
        "</DataTypeTemplates></SCL>");
}

// S1/LD0 与 S2/LD1 发布不同逻辑设备：单次关联只能看到其中一个 AccessPoint。
QByteArray multiAccessPointScd()
{
    return QByteArray("<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\">"
        "<Header id=\"client-multi-access-point\"/>"
        "<IED name=\"IED1\">"
        "<AccessPoint name=\"S1\"><Server><LDevice inst=\"LD0\">"
        "<LN lnClass=\"CSWI\" inst=\"1\" lnType=\"CSWI-T\"/></LDevice></Server></AccessPoint>"
        "<AccessPoint name=\"S2\"><Server><LDevice inst=\"LD1\">"
        "<LN lnClass=\"GGIO\" inst=\"2\" lnType=\"GGIO-T\"/></LDevice></Server></AccessPoint>"
        "</IED><DataTypeTemplates>"
        "<LNodeType id=\"CSWI-T\" lnClass=\"CSWI\"><DO name=\"Pos\" type=\"DPC-T\"/></LNodeType>"
        "<DOType id=\"DPC-T\" cdc=\"DPC\">"
        "<DA name=\"Oper\" bType=\"Struct\" type=\"DpcOperate\" fc=\"CO\"/>"
        "<DA name=\"stVal\" bType=\"Dbpos\" fc=\"ST\"/></DOType>"
        "<DAType id=\"DpcOperate\"><BDA name=\"ctlVal\" bType=\"Dbpos\"/></DAType>"
        "<LNodeType id=\"GGIO-T\" lnClass=\"GGIO\"><DO name=\"Ind2\" type=\"SPS-T\"/></LNodeType>"
        "<DOType id=\"SPS-T\" cdc=\"SPS\"><DA name=\"stVal\" bType=\"BOOLEAN\" fc=\"ST\"/></DOType>"
        "</DataTypeTemplates></SCL>");
}

} // namespace

class Iec61850ClientControllerTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void rejectsInvalidEndpoint();
    void managesTenIedConnections();
    void keepsDirectSessionsIndependent();
    void refusesCommandsAfterFailedDiscovery();
    void logsInterleavedReportUnderItsOwnOperation();
    void rechecksFullModelAfterReconnect();
    void rejectsStaleControlConfirmation();
    void indexedUpdatesRespectPointIdentity();
    void presentsAndLocatesReceivedPoints();
    void rejectsInvalidModelFiles();
    void discoversAndReadsOnlinePoint();
    void batchReadsAllVisiblePoints();
    void pointDetailsReportReadValue();
    void filtersAuxiliaryTelemetryAndMarksReadFailure();
    void sequencesControlsTypesWritesAndResetsReports();
    void reportUpdatesMatchExactRptId();
    void rejectsCommandsForMismatchedEngineeringModel();
    void rejectsIedSwitchWhileConnected();
    void autoRefreshTriggersPeriodicReads();
    void reportsUseLogicalDeviceDomainFromLdName();
    void deduplicatesPointsSharedByAccessPoints();
    void keepsModelMatchedWhenConnectedAccessPointPublishesSubset();
    void controlPreviewMatchesSubmittedCommand();
    void controlPreviewPreservesNestedObjectPath();
    void persistsConnectionConfiguration();
    void selectsAccessPointAndScopesPointModel();
    void replacesCachedEngineeringPointsOnModelReload();
    void capsBatchReadOfLargeCategories();
    void automaticRefreshReachesLargeCategoryTail();
    void detectsSilentConnectionWhileIdle();
    void resetsOnlineIdentityOnNewConnection();
    void reportsSingleReadFailureInStatus();
    void autoRefreshSuspendsForCommandViews();
    void buildsOnlineReportControlsFromNameList();
    void batchesAndRestoresReportSubscriptions();
    void disablesAutoRefreshAfterReportSubscription();
    void doesNotRestoreReportsForMismatchedModel();
    void marksInterruptedReportBatchFailed();
    void rejectsWriteWithoutOnlineDataType();
    void validatesSetpointIntegerRanges_data();
    void validatesSetpointIntegerRanges();
    void reportsModelMismatchDetail();
    void endpointFieldsFollowSelection();
    void healthProbeUsesReadablePointsOnly();
    void filtersReportControlBlocks();
    void readsStatusPointAfterControl();
    void readsDeviceQualityAndDeviceTime();
    void readsNestedValueUsingObjectMetadataReferences();
    void metadataReferencesRequireMatchingObjectAndFc();
    void onlineDiscoveryDoesNotGuessMetadataReferences();
    void appliesStructuredReportMember();
    void exposesUnitsAndEnumLabelsFromScl();
    void cancelsSelectedControl();
    void preventsConcurrentControlSelections();
    void adjustablePointsAcceptStructuredSetVal();
    void countsPointChangesOnlyWhenValueDiffers();
    void exportsVisiblePointsToCsv();
    void boundsReportEntriesAndMapsReasons();

private:
    QTemporaryDir m_settingsDirectory;
};

void Iec61850ClientControllerTest::initTestCase()
{
    QVERIFY(m_settingsDirectory.isValid());
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTests"));
    QCoreApplication::setApplicationName(QStringLiteral("Iec61850ClientController"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope,
                       m_settingsDirectory.path());
}

void Iec61850ClientControllerTest::logsInterleavedReportUnderItsOwnOperation()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(false);
    QVERIFY(controller.connectToIed("127.0.0.1", QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    peer->write(nameListResponse(1, {"IED1LD0"}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {"GGIO1$ST$Ind1$stVal"}));
    QTRY_COMPARE(controller.visiblePointCount(), 1);
    QVERIFY(controller.busy());
    const QByteArray mms = tlv(0xA3, tlv(0xA0, tlv(0xA1, tlv(0x80, "RPT"))
        + tlv(0xA0, tlv(0x8A, "rpt") + QByteArray::fromHex("840306040084020780")
                    + tlv(0x8A, "IED1LD0/GGIO1$ST$Ind1$stVal") + tlv(0x83, QByteArray(1, char(0))))));
    const QByteArray report = packet(QByteArray::fromHex("01000100")
        + tlv(0x61, tlv(0x30, QByteArray::fromHex("020103") + tlv(0xA0, mms))));
    const QByteArray read = response(3, 0xA4, tlv(0xA1, tlv(0x83, QByteArray(1, char(1)))));
    peer->write(report + read);
    QTRY_VERIFY(!controller.busy());
    auto *frames = controller.logController()->frameModelObject();
    const auto correlation = [&](const QByteArray &raw) {
        for (int row = 0; row < frames->rowCount(); ++row) {
            const auto *record = frames->recordAt(row);
            if (record && record->rawBytes == raw)
                return record->correlationId;
        }
        return QString();
    };
    QTRY_VERIFY(correlation(report).startsWith("IEC61850-REPORT-"));
    QTRY_VERIFY(correlation(read).startsWith("IEC61850-READ-"));
    QVERIFY(correlation(report) != correlation(read));
    // 断开必须先落地未满一秒的报告窗口，再开启新会话。
    controller.disconnectFromIed();
    QVERIFY(controller.connectToIed("127.0.0.1", QString::number(server.serverPort())));
    auto *events = controller.logController()->eventModelObject();
    const auto reportSession = [&] {
        for (int row = 0; row < events->rowCount(); ++row) {
            const auto *record = events->recordAt(row);
            if (record && record->categoryKey == "report")
                return record->sessionId;
        }
        return QString();
    };
    QTRY_COMPARE(reportSession(), QStringLiteral("1"));
    controller.disconnectFromIed();
}

void Iec61850ClientControllerTest::refusesCommandsAfterFailedDiscovery()
{
    QTemporaryDir dir;
    const QString path = dir.filePath("failed.scd");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(controllerScd());
    file.close();
    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(path));
    // 异步加载期间必须拒绝建立关联，不允许加载结果覆盖在途会话。
    QVERIFY(controller.loading());
    QVERIFY(!controller.connectToIed("127.0.0.1", "102"));
    QTRY_VERIFY(!controller.loading());
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    QVERIFY(controller.connectToIed("127.0.0.1", QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    // 空域列表结束浏览，必须继续保持未核验状态。
    peer->write(nameListResponse(1, {}));
    QTRY_VERIFY(!controller.busy());
    controller.setCategory(Iec61850PointRow::TeleControl);
    QVERIFY(!controller.operatePoint(0, true));
    controller.setCategory(Iec61850PointRow::TeleAdjust);
    QVERIFY(!controller.writePoint(0, "1"));
    QVERIFY(!controller.setReportEnabled(0, true));
    QVERIFY(!controller.triggerGeneralInterrogation(0));
    QTest::qWait(30);
    QCOMPARE(peer->bytesAvailable(), qint64(0));
}

void Iec61850ClientControllerTest::rejectsStaleControlConfirmation()
{
    QTemporaryDir dir;
    const QString path = dir.filePath("one.scd");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(controllerScd());
    file.close();
    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY(!controller.loading());
    controller.setCategory(Iec61850PointRow::TeleControl);
    const auto preview = controller.controlPreview(0, true);
    QVERIFY(preview.value("valid").toBool());
    controller.setCategory(Iec61850PointRow::TeleAdjust);
    controller.setCategory(Iec61850PointRow::TeleControl);
    QVERIFY(preview != controller.controlPreview(0, true));
    QVERIFY(!controller.operateConfirmedPoint(0, true, -1, preview));
    QVERIFY(controller.errorText().contains(QStringLiteral("重新确认")));
}

void Iec61850ClientControllerTest::indexedUpdatesRespectPointIdentity()
{
    Iec61850PointModel model;
    Iec61850PointRow a;
    a.accessPoint = "S1"; a.domain = "D"; a.reference = "D/LN$ST$Ind$stVal";
    auto b = a; b.accessPoint = "S2";
    auto c = a; c.reference = "D/LN$ST$Other$stVal"; c.category = Iec61850PointRow::Telemetry;
    model.setRows({a, b, c});
    QSignalSpy changes(&model, &Iec61850PointModel::dataChanged);
    const auto now = QDateTime::currentDateTimeUtc();
    model.setValue("S2", "D", a.reference, true, now);
    QVERIFY(!changes.isEmpty());
    QVERIFY(changes.last().at(2).value<QList<int>>().contains(Iec61850PointModel::QualityStateRole));
    QVERIFY(!model.row(0)->value.isValid());
    QCOMPARE(model.row(1)->value.toBool(), true);
    model.setValue({}, "wrong-domain", a.reference, false, now);
    QCOMPARE(model.row(1)->value.toBool(), true);
    model.setValue({}, "D", a.reference, false, now);
    QCOMPARE(model.row(0)->value.toBool(), false);
    QCOMPARE(model.row(1)->value.toBool(), false);
    model.setReadFailed("S1", "D", a.reference);
    QVERIFY(changes.last().at(2).value<QList<int>>().contains(Iec61850PointModel::QualityStateRole));
    QCOMPARE(model.row(0)->quality, Iec61850PointRow::ReadFailed);
    QCOMPARE(model.row(1)->quality, Iec61850PointRow::Good);
    model.markAllStale();
    QVERIFY(changes.last().at(2).value<QList<int>>().contains(Iec61850PointModel::QualityStateRole));
    QCOMPARE(model.row(1)->quality, Iec61850PointRow::Stale);
    QCOMPARE(model.categoryCount(0), 2);
    QCOMPARE(model.categoryCount(1), 1);
    QCOMPARE(model.categoryCount(-1), 0);
    model.setRows({c});
    model.setValue({}, "D", a.reference, 42, now);
    QVERIFY(!model.row(0)->value.isValid());
    QCOMPARE(model.categoryCount(0), 0);
}

void Iec61850ClientControllerTest::presentsAndLocatesReceivedPoints()
{
    Iec61850ClientController controller;
    auto *proxy = qobject_cast<Iec61850PointFilterModel *>(controller.pointModel());
    QVERIFY(proxy);
    auto *points = qobject_cast<Iec61850PointModel *>(proxy->sourceModel());
    QVERIFY(points);
    Iec61850PointRow first;
    first.name = QStringLiteral("First");
    first.domain = QStringLiteral("D");
    first.reference = QStringLiteral("D/First");
    auto second = first;
    second.name = QStringLiteral("Second");
    second.reference = QStringLiteral("D/Second");
    auto telemetry = first;
    telemetry.reference = QStringLiteral("D/Telemetry");
    telemetry.category = Iec61850PointRow::Telemetry;
    points->setRows({first, second, telemetry});
    QSignalSpy received(&controller, &Iec61850ClientController::pointValueReceived);
    const auto now = QDateTime::currentDateTimeUtc();
    points->setValueAtRow(1, 1, now);
    QCOMPARE(received.count(), 1);
    QCOMPARE(received.takeFirst().at(0).toInt(), 1);
    QCOMPARE(proxy->index(1, 0).data(Iec61850PointModel::ValueRole).toString(), QStringLiteral("true"));
    points->setValueAtRow(1, 0, now);
    QCOMPARE(proxy->index(1, 0).data(Iec61850PointModel::ValueRole).toString(), QStringLiteral("false"));
    QCOMPARE(controller.pointDetails(1).value(QStringLiteral("previousValue")).toString(), QStringLiteral("true"));
    points->setValueAtRow(1, 2, now);
    QCOMPARE(proxy->index(1, 0).data(Iec61850PointModel::ValueRole).toString(), QStringLiteral("2"));
    received.clear();
    points->setReadFailed({}, QStringLiteral("D"), QStringLiteral("D/First"));
    points->setValueAtRow(2, 1, now);
    QVERIFY(received.isEmpty());
    controller.setPointColumnFilter(0, QStringLiteral("First"));
    points->setValueAtRow(1, 1, now);
    QVERIFY(received.isEmpty());
    points->setValueAtRow(0, 0, now);
    QCOMPARE(received.count(), 1);
    QCOMPARE(received.takeFirst().at(0).toInt(), 0);
    controller.setPointColumnFilter(0, {});
    controller.setCategory(Iec61850PointRow::Telemetry);
    QCOMPARE(proxy->index(0, 0).data(Iec61850PointModel::ValueRole).toString(), QStringLiteral("1"));
}

void Iec61850ClientControllerTest::managesTenIedConnections()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QByteArray scd = controllerScd();
    const int begin = scd.indexOf("<IED name=");
    const int end = scd.indexOf("</IED>", begin) + int(sizeof("</IED>") - 1);
    QVERIFY(begin >= 0);
    QVERIFY(end > begin);
    const QByteArray original = scd.mid(begin, end - begin);
    QByteArray devices;
    for (int index = 1; index <= 11; ++index) {
        QByteArray device = original;
        device.replace("IED1", QByteArray("IED") + QByteArray::number(index));
        devices += device;
    }
    scd.replace(begin, end - begin, devices);
    QFile file(directory.filePath(QStringLiteral("eleven.scd")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(scd), scd.size());
    file.close();

    QTcpServer server;
    server.setMaxPendingConnections(32);
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientSessionManager manager;
    auto *first = manager.activeController();
    first->openModel(QUrl::fromLocalFile(file.fileName()));
    QTRY_VERIFY_WITH_TIMEOUT(!first->loading(), 5000);
    QVERIFY2(first->hasModel(), qPrintable(first->errorText()));
    QCOMPARE(first->iedCount(), 11);
    for (int i = 0; i < 10; ++i) {
        auto *session = manager.activeController();
        QCOMPARE(session->currentIedName(), QStringLiteral("IED%1").arg(i + 1));
        if (i > 0)
            QVERIFY(session->addressText().isEmpty());
        QVERIFY(session->connectToIed(QStringLiteral("127.0.0.1"),
                                      QString::number(server.serverPort())));
        QCOMPARE(manager.activeConnectionCount(), i + 1);
        if (i < 9)
            QVERIFY(manager.selectIed(i + 1));
    }
    QCOMPARE(manager.iedStates().size(), 10);
    QVERIFY(!manager.modelReplacementAllowed());
    QVERIFY(manager.selectIed(10));
    auto *eleventh = manager.activeController();
    QVERIFY(!eleventh->connectToIed(QStringLiteral("127.0.0.1"),
                                     QString::number(server.serverPort())));
    QVERIFY(eleventh->errorText().contains(QStringLiteral("10")));
    QCOMPARE(manager.activeConnectionCount(), 10);
    QVERIFY(manager.selectIed(0));
    QCOMPARE(manager.activeController(), first);
    first->openModel(QUrl::fromLocalFile(file.fileName()));
    QVERIFY(!first->loading());
    first->disconnectFromIed();
    QTRY_COMPARE(manager.activeConnectionCount(), 9);
    QVERIFY(manager.selectIed(10));
    QVERIFY(manager.activeController()->connectToIed(QStringLiteral("127.0.0.1"),
                                                       QString::number(server.serverPort())));
    QCOMPARE(manager.activeConnectionCount(), 10);
    QVERIFY(manager.selectIed(1));
    QCOMPARE(manager.activeController()->currentIedName(), QStringLiteral("IED2"));
    QVERIFY(manager.activeController()->connecting() || manager.activeController()->connected());
    QVERIFY(manager.requestClose());
    QTRY_COMPARE(manager.activeConnectionCount(), 0);
}

void Iec61850ClientControllerTest::keepsDirectSessionsIndependent()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientSessionManager manager;
    auto *first = manager.activeController();
    first->setAutoRefresh(false);
    QVERIFY(first->connectToIed(QStringLiteral("127.0.0.1"), QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer1(server.nextPendingConnection());
    peer1->write(associationFrames());
    QTRY_VERIFY(first->connected());
    peer1->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer1->bytesAvailable() > 0);
    peer1->readAll();
    peer1->write(nameListResponse(2, {QStringLiteral("GGIO1$ST$Ind1$stVal")}));
    QTRY_VERIFY(peer1->bytesAvailable() > 0);
    peer1->readAll();
    peer1->write(response(3, 0xA4, tlv(0xA1, QByteArray::fromHex("830100"))));
    QTRY_VERIFY(!first->busy());
    QCOMPARE(first->pointDetails(0).value(QStringLiteral("value")).toString(), QStringLiteral("false"));

    QVERIFY(manager.addDirectSession());
    auto *second = manager.activeController();
    QVERIFY(second != first);
    second->setAutoRefresh(false);
    QVERIFY(second->connectToIed(QStringLiteral("127.0.0.1"), QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer2(server.nextPendingConnection());
    peer2->write(associationFrames());
    QTRY_VERIFY(second->connected());
    peer2->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer2->bytesAvailable() > 0);
    peer2->readAll();
    peer2->write(nameListResponse(2, {QStringLiteral("GGIO1$ST$Ind1$stVal")}));
    QTRY_VERIFY(peer2->bytesAvailable() > 0);
    peer2->readAll();
    peer2->write(response(3, 0xA4, tlv(0xA1, QByteArray::fromHex("830101"))));
    QTRY_VERIFY(!second->busy());
    QCOMPARE(second->pointDetails(0).value(QStringLiteral("value")).toString(), QStringLiteral("true"));
    QCOMPARE(first->pointDetails(0).value(QStringLiteral("value")).toString(), QStringLiteral("false"));
    QVERIFY(first->logController() != second->logController());
    QCOMPARE(manager.activeConnectionCount(), 2);

    const QByteArray mms = tlv(0xA3, tlv(0xA0,
        tlv(0xA1, tlv(0x80, "RPT")) + tlv(0xA0,
            tlv(0x8A, "rpt") + QByteArray::fromHex("840306000084020780830100"))));
    peer1->write(packet(QByteArray::fromHex("01000100")
        + tlv(0x61, tlv(0x30, QByteArray::fromHex("020103") + tlv(0xA0, mms)))));
    QTRY_COMPARE(first->reportEntryCount(), 1);
    QCOMPARE(second->reportEntryCount(), 0);
    QVERIFY(manager.selectDirectSession(0));
    QCOMPARE(manager.activeController(), first);
    first->disconnectFromIed();
    QTRY_COMPARE(manager.activeConnectionCount(), 1);
    QVERIFY(second->connected());
    QVERIFY(manager.removeDirectSession());
    QCOMPARE(manager.activeController(), second);
    QVERIFY(manager.requestClose());
    QTRY_COMPARE(manager.activeConnectionCount(), 0);
}

void Iec61850ClientControllerTest::rejectsInvalidEndpoint()
{
    Iec61850ClientController controller;
    QVERIFY(!controller.connectToIed(QStringLiteral("invalid"), QStringLiteral("102")));
    QVERIFY(!controller.errorText().isEmpty());
    QVERIFY(!controller.connectToIed(QStringLiteral("127.0.0.1"), QStringLiteral("0")));
    QVERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::rejectsInvalidModelFiles()
{
    Iec61850ClientController controller;
    controller.openModel(QUrl(QStringLiteral("http://example.com/model.scd")));
    QVERIFY(!controller.hasModel());
    QVERIFY(controller.errorText().contains(QStringLiteral("本地")));

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString textPath = directory.filePath(QStringLiteral("notes.txt"));
    QFile textFile(textPath);
    QVERIFY(textFile.open(QIODevice::WriteOnly));
    textFile.write("not a model");
    textFile.close();
    controller.openModel(QUrl::fromLocalFile(textPath));
    QVERIFY(!controller.hasModel());
    QVERIFY(controller.errorText().contains(QStringLiteral("SCD")));

    const QString brokenPath = directory.filePath(QStringLiteral("broken.scd"));
    QFile brokenFile(brokenPath);
    QVERIFY(brokenFile.open(QIODevice::WriteOnly));
    brokenFile.write("<SCL xmlns=\"http://www.iec.ch/61850/2003/SCL\">"
                     "<Header id=\"broken\"/></SCL>");
    brokenFile.close();
    controller.openModel(QUrl::fromLocalFile(brokenPath));
    QTRY_VERIFY(!controller.loading());
    QVERIFY(!controller.hasModel());
    QVERIFY(!controller.errorText().isEmpty());
}

void Iec61850ClientControllerTest::discoversAndReadsOnlinePoint()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QVERIFY(peer);
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());

    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("GGIO1$ST$Ind1$stVal")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(3, 0xA4, tlv(0xA1, QByteArray::fromHex("830101"))));

    QTRY_COMPARE(controller.pointCount(), 1);
    QTRY_COMPARE(controller.visiblePointCount(), 1);
    auto *model = controller.pointModel();
    const QModelIndex point = model->index(0, 0);
    const auto roles = model->roleNames();
    QCOMPARE(model->data(point, roles.key("pointName")).toString(), QStringLiteral("—"));
    QCOMPARE(model->data(point, roles.key("pointReference")).toString(),
             QStringLiteral("IED1LD0/GGIO1.Ind1.stVal"));
    QTRY_COMPARE(model->data(point, roles.key("pointValue")).toString(),
                 QStringLiteral("true"));
    QCOMPARE(model->data(point, roles.key("qualityText")).toString(),
             QStringLiteral("已读取"));
    // 页面按状态数值着色，不依赖本地化文本。
    QCOMPARE(model->data(point, roles.key("qualityState")).toInt(),
             int(Iec61850PointRow::Good));
    const QString updatedTime = model->data(point, roles.key("updatedTime")).toString();
    QVERIFY(updatedTime.size() >= 2);

    // 列序：描述、引用、FC、CDC、当前值、装置品质、装置时标、本机读取、本地接收时间。
    const QList<QPair<int, QString>> matchingFilters = {
        {0, QStringLiteral("—")},
        {1, QStringLiteral("GGIO1")},
        {2, QStringLiteral("st")},
        {3, QStringLiteral("—")},
        {4, QStringLiteral("true")},
        // 在线模型没有 q/t：装置品质/时标列显示占位符，过滤同样生效。
        {5, QStringLiteral("—")},
        {6, QStringLiteral("—")},
        {7, QStringLiteral("已读取")},
        {8, updatedTime.left(2)},
    };
    for (const auto &[column, text] : matchingFilters) {
        controller.setPointColumnFilter(column, text);
        QCOMPARE(controller.visiblePointCount(), 1);
        controller.setPointColumnFilter(column, QStringLiteral("not-present"));
        QCOMPARE(controller.visiblePointCount(), 0);
        controller.setPointColumnFilter(column, {});
        QCOMPARE(controller.visiblePointCount(), 1);
    }
    controller.setPointColumnFilter(9, QStringLiteral("ignored"));
    QCOMPARE(controller.visiblePointCount(), 1);
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::batchReadsAllVisiblePoints()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());

    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("GGIO1$ST$Ind1$stVal"),
                                     QStringLiteral("GGIO1$ST$Ind2$stVal")}));

    QTRY_COMPARE(controller.pointCount(), 2);
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(3, 0xA4, tlv(0xA1, QByteArray::fromHex("830100"))));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(4, 0xA4, tlv(0xA1, QByteArray::fromHex("830101"))));
    QTRY_VERIFY(!controller.busy());

    auto *model = controller.pointModel();
    const auto roles = model->roleNames();
    QCOMPARE(controller.visiblePointCount(), 2);
    QCOMPARE(model->data(model->index(0, 0), roles.key("pointValue")).toString(),
             QStringLiteral("false"));
    QCOMPARE(model->data(model->index(1, 0), roles.key("pointValue")).toString(),
             QStringLiteral("true"));

    controller.readVisiblePoints();
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(5, 0xA4, tlv(0xA1, QByteArray::fromHex("830101"))));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(6, 0xA4, tlv(0xA1, QByteArray::fromHex("830100"))));
    QTRY_VERIFY(!controller.busy());
    QCOMPARE(model->data(model->index(0, 0), roles.key("pointValue")).toString(),
             QStringLiteral("true"));
    QCOMPARE(model->data(model->index(1, 0), roles.key("pointValue")).toString(),
             QStringLiteral("false"));
}

void Iec61850ClientControllerTest::pointDetailsReportReadValue()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());

    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("GGIO1$ST$Ind1$stVal")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(3, 0xA4, tlv(0xA1, QByteArray::fromHex("830101"))));
    QTRY_VERIFY(!controller.busy());

    const QVariantMap details = controller.pointDetails(0);
    QCOMPARE(details.value(QStringLiteral("reference")).toString(),
             QStringLiteral("IED1LD0/GGIO1.Ind1.stVal"));
    QCOMPARE(details.value(QStringLiteral("value")).toString(), QStringLiteral("true"));
    QVERIFY(details.contains(QStringLiteral("description")));
    QVERIFY(details.contains(QStringLiteral("cdc")));
    QVERIFY(details.contains(QStringLiteral("type")));
    QVERIFY(details.contains(QStringLiteral("quality")));
    QVERIFY(controller.pointDetails(5).isEmpty());

    QVERIFY(controller.requestClose());
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::filtersAuxiliaryTelemetryAndMarksReadFailure()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());

    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("MMXU1$MX$Hz$mag$f"),
                                     QStringLiteral("MMXU1$MX$Hz$q"),
                                     QStringLiteral("MMXU1$MX$Hz$t")}));
    controller.setCategory(Iec61850PointRow::Telemetry);
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(3, 0xA4, tlv(0xA1, QByteArray::fromHex("800103"))));

    QTRY_COMPARE(controller.pointCount(), 1);
    QTRY_COMPARE(controller.visiblePointCount(), 1);
    auto *model = controller.pointModel();
    const QModelIndex point = model->index(0, 0);
    const auto roles = model->roleNames();
    QTRY_COMPARE(model->data(point, roles.key("qualityText")).toString(),
                 QStringLiteral("读取失败"));
    QCOMPARE(model->data(point, roles.key("qualityState")).toInt(),
             int(Iec61850PointRow::ReadFailed));
    const auto failureDetail = [&] {
        const auto *events = controller.logController()->eventModelObject();
        for (const auto &record : events->retainedRecords()) {
            if (record.categoryKey == QLatin1String("read")
                && record.severity == QLatin1String("error")) {
                return QJsonDocument::fromJson(record.detail.toUtf8()).toVariant().toMap();
            }
        }
        return QVariantMap();
    };
    QTRY_VERIFY(!failureDetail().isEmpty());
    QCOMPARE(failureDetail().value(QStringLiteral("errorCode")).toInt(),
             int(PowerComm::ErrorCode::ProtocolError));
    QCOMPARE(failureDetail().value(QStringLiteral("domain")).toString(), QStringLiteral("IED1LD0"));
    QCOMPARE(failureDetail().value(QStringLiteral("item")).toString(), QStringLiteral("MMXU1$MX$Hz$mag$f"));
}

void Iec61850ClientControllerTest::sequencesControlsTypesWritesAndResetsReports()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("client.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    QCOMPARE(modelFile.write(controllerScd()), controllerScd().size());
    modelFile.close();

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY(!controller.loading());
    QVERIFY(controller.hasModel());
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());

    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {
        QStringLiteral("CSWI1$CO$Pos$Oper$ctlVal"),
        QStringLiteral("CSWI1$CO$Pos$SBOw"),
        QStringLiteral("CSWI1$SP$Set$setVal"),
        QStringLiteral("CSWI1$BR$brcb01$RptEna"),
        QStringLiteral("CSWI1$BR$brcb01$ResvTms")}));
    QTRY_VERIFY(!controller.busy());

    controller.setCategory(Iec61850PointRow::TeleControl);
    QCOMPARE(controller.visiblePointCount(), 1);
    QVERIFY(controller.operatePoint(0, true, false));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    QByteArray request = peer->readAll();
    QVERIFY(request.contains("CSWI1$CO$Pos$SBOw"));
    QVERIFY(request.contains(QByteArray::fromHex("84020680")));
    peer->write(response(3, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("CSWI1$CO$Pos$Oper"));
    QVERIFY(request.contains(QByteArray::fromHex("84020680")));
    peer->write(response(4, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(!controller.busy());

    controller.setCategory(Iec61850PointRow::TeleAdjust);
    QCOMPARE(controller.visiblePointCount(), 1);
    // 0.1 经 FLOAT32 编码会舍入，回读相同的编码值仍应判定一致。
    QVERIFY(controller.writePoint(0, QStringLiteral("0.1")));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("CSWI1$SP$Set$setVal"));
    QVERIFY(request.contains(QByteArray::fromHex("8705083dcccccd")));
    peer->write(response(5, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(6, 0xA4,
                         tlv(0xA1, QByteArray::fromHex("8705083dcccccd"))));
    QTRY_VERIFY(!controller.busy());
    QVERIFY2(controller.statusText().contains(QStringLiteral("回读一致")),
             qPrintable(controller.statusText()));

    QVERIFY(controller.writePoint(0, QStringLiteral("1")));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(7, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(8, 0xA4,
                         tlv(0xA1, QByteArray::fromHex("87050840000000"))));
    QTRY_VERIFY(!controller.busy());
    QVERIFY2(controller.statusText().contains(QStringLiteral("回读不一致")),
             qPrintable(controller.statusText()));

    QVERIFY(controller.writePoint(0, QStringLiteral("1")));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(9, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(10, 0xA4, tlv(0xA1, QByteArray::fromHex("800103"))));
    QTRY_VERIFY(!controller.busy());
    QVERIFY2(controller.statusText().contains(QStringLiteral("回读失败")),
             qPrintable(controller.statusText()));

    QCOMPARE(controller.reportCount(), 1);
    QVERIFY(controller.setReportEnabled(0, true));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("CSWI1$BR$brcb01$ResvTms"));
    peer->write(response(11, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("CSWI1$BR$brcb01$RptEna"));
    peer->write(response(12, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(!controller.busy());
    auto *reportModel = controller.reportModel();
    const auto reportRoles = reportModel->roleNames();
    QTRY_VERIFY(reportModel->data(reportModel->index(0, 0),
                                  reportRoles.key("subscribed")).toBool());
    QVERIFY(controller.triggerGeneralInterrogation(0));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("CSWI1$BR$brcb01$GI"));
    peer->write(response(13, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(!controller.busy());

    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
    QVERIFY(!reportModel->data(reportModel->index(0, 0),
                               reportRoles.key("subscribed")).toBool());
}

void Iec61850ClientControllerTest::reportUpdatesMatchExactRptId()
{
    Iec61850ClientReportRow row;
    row.domain = QStringLiteral("IED1LD0");
    row.reference = QStringLiteral("CSWI1$BR$brcb01");
    row.displayReference = QStringLiteral("IED1LD0/CSWI1.BR.brcb01");
    row.reportId = QStringLiteral("IED1/Events");
    Iec61850ClientReportModel model;
    model.setRows({row});
    const int updatedRole = model.roleNames().key("updated");
    QCOMPARE(model.data(model.index(0, 0), updatedRole).toString(), QStringLiteral("—"));

    model.markUpdated(QStringLiteral("unrelated/CSWI1$BR$brcb01-suffix"),
                      QDateTime::currentDateTimeUtc());
    QCOMPARE(model.data(model.index(0, 0), updatedRole).toString(), QStringLiteral("—"));

    model.markUpdated(QStringLiteral("IED1/Events"), QDateTime::currentDateTimeUtc());
    QVERIFY(model.data(model.index(0, 0), updatedRole).toString() != QStringLiteral("—"));
}

void Iec61850ClientControllerTest::rejectsCommandsForMismatchedEngineeringModel()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("client.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    QCOMPARE(modelFile.write(controllerScd()), controllerScd().size());
    modelFile.close();

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY(!controller.loading());
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("GGIO1$SP$Set$setVal"),
                                     QStringLiteral("CSWI1$BR$brcb01$RptEna")}));
    QTRY_VERIFY(!controller.busy());

    controller.setCategory(Iec61850PointRow::TeleAdjust);
    QCOMPARE(controller.visiblePointCount(), 1);
    QVERIFY(!controller.writePoint(0, QStringLiteral("1.0")));
    QVERIFY(controller.errorText().contains(QStringLiteral("不匹配")));
    QCOMPARE(controller.reportCount(), 1);
    QVERIFY(!controller.setReportEnabled(0, true));
    QVERIFY(controller.errorText().contains(QStringLiteral("不匹配")));
}

void Iec61850ClientControllerTest::rechecksFullModelAfterReconnect()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("client.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    QCOMPARE(modelFile.write(controllerScd()), controllerScd().size());
    modelFile.close();

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY(!controller.loading());
    for (int attempt = 0; attempt < 2; ++attempt) {
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1 + attempt * 2, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2 + attempt * 2, {QStringLiteral("GGIO1$SP$Set$setVal"),
                                     QStringLiteral("CSWI1$BR$brcb01$RptEna")}));
    QTRY_VERIFY(!controller.busy());

    controller.setCategory(Iec61850PointRow::TeleAdjust);
    QCOMPARE(controller.visiblePointCount(), 1);
    QVERIFY(!controller.writePoint(0, QStringLiteral("1.0")));
    QVERIFY(controller.errorText().contains(QStringLiteral("不匹配")));
    QCOMPARE(controller.reportCount(), 1);
    QVERIFY(!controller.setReportEnabled(0, true));
    QVERIFY(controller.errorText().contains(QStringLiteral("不匹配")));
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
    }
}

void Iec61850ClientControllerTest::rejectsIedSwitchWhileConnected()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("client.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    QCOMPARE(modelFile.write(controllerScd()), controllerScd().size());
    modelFile.close();

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY(!controller.loading());
    QVERIFY(controller.hasModel());
    QVERIFY(controller.selectIed(0));
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());

    QVERIFY(!controller.selectIed(0));
    QVERIFY(controller.statusText().contains(QStringLiteral("断开")));
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::autoRefreshTriggersPeriodicReads()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    QVERIFY(!controller.autoRefresh());
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());

    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("GGIO1$ST$Ind1$stVal")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(3, 0xA4, tlv(0xA1, QByteArray::fromHex("830101"))));
    QTRY_VERIFY(!controller.busy());

    controller.setAutoRefresh(true);
    QTRY_VERIFY(controller.autoRefresh());
    QTRY_VERIFY_WITH_TIMEOUT(peer->bytesAvailable() > 0, 4000);
    peer->readAll();
    peer->write(response(4, 0xA4, tlv(0xA1, QByteArray::fromHex("830100"))));
    QTRY_VERIFY(!controller.busy());
    auto *model = controller.pointModel();
    const auto roles = model->roleNames();
    QCOMPARE(model->data(model->index(0, 0), roles.key("pointValue")).toString(),
             QStringLiteral("false"));

    controller.setAutoRefresh(false);
    QVERIFY(!controller.autoRefresh());
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::reportsUseLogicalDeviceDomainFromLdName()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("ldname.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    QCOMPARE(modelFile.write(ldNameScd()), ldNameScd().size());
    modelFile.close();

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY(!controller.loading());
    QVERIFY(controller.hasModel());
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QVERIFY(peer);
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());

    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    // 该工程的 MMS 域名来自 LDevice@ldName，与 IED 名 + inst 不同。
    peer->write(nameListResponse(1, {QStringLiteral("STATION_LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("CSWI1$CO$Pos$Oper$ctlVal"),
                                     QStringLiteral("CSWI1$CO$Pos$SBOw"),
                                     QStringLiteral("CSWI1$BR$brcb01$RptEna")}));
    QTRY_VERIFY(!controller.busy());
    QVERIFY(controller.errorText().isEmpty());

    controller.setCategory(Iec61850PointRow::TeleControl);
    QCOMPARE(controller.pointCount(), 1);
    QCOMPARE(controller.visiblePointCount(), 1);
    auto *pointModel = controller.pointModel();
    const auto pointRoles = pointModel->roleNames();
    QCOMPARE(pointModel->data(pointModel->index(0, 0),
                              pointRoles.key("pointReference")).toString(),
             QStringLiteral("STATION_LD0/CSWI1.Pos.Oper.ctlVal"));

    // RCB 的域名必须与点表同源，否则在线枚举后报告列表会被整体过滤掉。
    QCOMPARE(controller.reportCount(), 1);
    QVERIFY(controller.setReportEnabled(0, true));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    const QByteArray request = peer->readAll();
    QVERIFY(request.contains("STATION_LD0"));
    QVERIFY(request.contains("CSWI1$BR$brcb01$RptEna"));
    peer->write(response(3, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(!controller.busy());
    auto *reportModel = controller.reportModel();
    QTRY_VERIFY(reportModel->data(reportModel->index(0, 0),
                                  reportModel->roleNames().key("subscribed")).toBool());
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::deduplicatesPointsSharedByAccessPoints()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("shared-ld.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    QCOMPARE(modelFile.write(sharedLogicalDeviceScd()), sharedLogicalDeviceScd().size());
    modelFile.close();

    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY(!controller.loading());
    QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));
    // 两个 AccessPoint 复用同一 LDevice：点引用完全相同，只保留一条。
    QCOMPARE(controller.pointCount(), 1);
    QCOMPARE(controller.categoryCount(Iec61850PointRow::TeleSignal), 1);
    QCOMPARE(controller.visiblePointCount(), 1);
    auto *pointModel = controller.pointModel();
    QCOMPARE(pointModel->data(pointModel->index(0, 0),
                              pointModel->roleNames().key("qualityState")).toInt(),
             int(Iec61850PointRow::NotRead));
}

void Iec61850ClientControllerTest::keepsModelMatchedWhenConnectedAccessPointPublishesSubset()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("multi-ap.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    QCOMPARE(modelFile.write(multiAccessPointScd()), multiAccessPointScd().size());
    modelFile.close();

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY(!controller.loading());
    QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QVERIFY(peer);
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());

    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("CSWI1$CO$Pos$Oper$ctlVal"),
                                     QStringLiteral("CSWI1$CO$Pos$SBOw"),
                                     QStringLiteral("CSWI1$ST$Pos$stVal")}));
    // 本次只关联到 S1：S2/LD1 的点不在线，不构成“远端模型与所选 IED 不匹配”。
    QVERIFY(controller.errorText().isEmpty());

    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(3, 0xA4, tlv(0xA1, QByteArray::fromHex("830101"))));
    QTRY_VERIFY(!controller.busy());
    QVERIFY(controller.errorText().isEmpty());
    QCOMPARE(controller.pointCount(), 2);

    controller.setCategory(Iec61850PointRow::TeleControl);
    QCOMPARE(controller.visiblePointCount(), 1);

    // 预览必须与随后提交的命令一致。
    const QVariantMap preview = controller.controlPreview(0, true, -1);
    QVERIFY(preview.value(QStringLiteral("valid")).toBool());
    QCOMPARE(preview.value(QStringLiteral("encoding")).toString(), QStringLiteral("doublePoint"));
    QVERIFY(preview.value(QStringLiteral("selectionRequired")).toBool());
    QCOMPARE(preview.value(QStringLiteral("selectMode")).toString(),
             QStringLiteral("selectWithValue"));

    QVERIFY(controller.operatePoint(0, true, false));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    QByteArray request = peer->readAll();
    QVERIFY(request.contains("CSWI1$CO$Pos$SBOw"));
    peer->write(response(4, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("CSWI1$CO$Pos$Oper"));
    peer->write(response(5, 0xA5, QByteArray::fromHex("8100")));
    // Operate 受理后控制器会回读同一对象的 stVal，这里一并应答以结束忙碌状态。
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("CSWI1$ST$Pos$stVal"));
    peer->write(response(6, 0xA4, tlv(0xA1, QByteArray::fromHex("850102"))));
    QTRY_VERIFY(!controller.busy());
    QVERIFY(controller.errorText().isEmpty());
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::controlPreviewMatchesSubmittedCommand()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("client.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    QCOMPARE(modelFile.write(controllerScd()), controllerScd().size());
    modelFile.close();

    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY(!controller.loading());
    QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));
    controller.setCategory(Iec61850PointRow::TeleControl);
    QCOMPARE(controller.visiblePointCount(), 1);

    // 自动（按 SCL）：DPC 双点，合闸 ctlVal = 2；来源与命令编码同源。
    QVariantMap preview = controller.controlPreview(0, true, -1);
    QVERIFY(preview.value(QStringLiteral("valid")).toBool());
    QCOMPARE(preview.value(QStringLiteral("object")).toString(), QStringLiteral("CSWI1$CO$Pos"));
    QCOMPARE(preview.value(QStringLiteral("encoding")).toString(), QStringLiteral("doublePoint"));
    QCOMPARE(preview.value(QStringLiteral("value")).toInt(), 2);
    QCOMPARE(preview.value(QStringLiteral("originCategory")).toInt(), 3);
    QCOMPARE(preview.value(QStringLiteral("originIdentifier")).toString(),
             QStringLiteral("PowerCommTools"));
    // 尚未关联时没有在线变量：按直接控制呈现，而不是声称已选择 SBO。
    QVERIFY(!preview.value(QStringLiteral("selectionRequired")).toBool());

    // 显式编码覆盖：SPC Boolean 分闸 false，DPC 双点分闸 ctlVal = 1。
    preview = controller.controlPreview(0, false, 0);
    QCOMPARE(preview.value(QStringLiteral("encoding")).toString(), QStringLiteral("boolean"));
    QCOMPARE(preview.value(QStringLiteral("value")).toBool(), false);
    preview = controller.controlPreview(0, false, 1);
    QCOMPARE(preview.value(QStringLiteral("encoding")).toString(), QStringLiteral("doublePoint"));
    QCOMPARE(preview.value(QStringLiteral("value")).toInt(), 1);

    // 非遥控点：预览给出原因，确认框据此禁止确认。
    controller.setCategory(Iec61850PointRow::TeleAdjust);
    QCOMPARE(controller.visiblePointCount(), 1);
    preview = controller.controlPreview(0, true, -1);
    QVERIFY(!preview.value(QStringLiteral("valid")).toBool());
    QVERIFY(!preview.value(QStringLiteral("error")).toString().isEmpty());
}

void Iec61850ClientControllerTest::controlPreviewPreservesNestedObjectPath()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QByteArray model = R"(<SCL><IED name="IED1"><AccessPoint name="S1"><Server><LDevice inst="LD0"><LN lnClass="CSWI" inst="1" lnType="L"/></LDevice></Server></AccessPoint></IED><DataTypeTemplates><LNodeType id="L" lnClass="CSWI"><DO name="Parent" type="P"/></LNodeType><DOType id="P" cdc="SPC"><SDO name="Oper" type="P2"/></DOType><DOType id="P2" cdc="SPC"><SDO name="Child" type="D"/></DOType><DOType id="D" cdc="SPC"><DA name="Oper" bType="Struct" type="O" fc="CO"/></DOType><DAType id="O"><BDA name="ctlVal" bType="BOOLEAN"/></DAType></DataTypeTemplates></SCL>)";
    QFile file(directory.filePath(QStringLiteral("nested.scd")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(model), model.size());
    file.close();

    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(file.fileName()));
    QTRY_VERIFY(!controller.loading());
    QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));
    controller.setCategory(Iec61850PointRow::TeleControl);
    QCOMPARE(controller.visiblePointCount(), 1);
    const QVariantMap preview = controller.controlPreview(0, true);
    QVERIFY(preview.value(QStringLiteral("valid")).toBool());
    QCOMPARE(preview.value(QStringLiteral("object")).toString(),
             QStringLiteral("CSWI1$CO$Parent$Oper$Child"));

    controller.setAutoRefresh(false);
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("CSWI1$CO$Parent$Oper$Child$Oper$ctlVal"),
                                     QStringLiteral("CSWI1$CO$Parent$Oper$Child$SBOw")}));
    // 枚举完成后会先读取当前分类，模拟设备必须应答才能继续控制。
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    QVERIFY(peer->readAll().contains("CSWI1$CO$Parent$Oper$Child$Oper$ctlVal"));
    peer->write(response(3, 0xA4, tlv(0xA1, QByteArray::fromHex("830100"))));
    QTRY_VERIFY(!controller.busy());
    QVERIFY(controller.controlPreview(0, true).value(QStringLiteral("selectionRequired")).toBool());
    QVERIFY(controller.operatePoint(0, true));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    const QByteArray request = peer->readAll();
    QVERIFY(request.contains("CSWI1$CO$Parent$Oper$Child$SBOw"));
    peer->write(response(4, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    QVERIFY(peer->readAll().contains("CSWI1$CO$Parent$Oper$Child$Oper"));
    controller.disconnectFromIed();
}

void Iec61850ClientControllerTest::persistsConnectionConfiguration()
{
    QSettings settings;
    settings.clear();
    settings.sync();

    // 出厂默认端口不应被常量硬编码在页面里。
    Iec61850ClientController controller;
    QCOMPARE(controller.portText(), QStringLiteral("102"));
    QCOMPARE(controller.localAddressIndex(), 0);

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    const QString port = QString::number(server.serverPort());
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"), port, {}));
    controller.setAutoRefresh(true);
    controller.disconnectFromIed();

    // 新建实例必须恢复上次使用的地址、端口和自动刷新开关。
    Iec61850ClientController restored;
    QCOMPARE(restored.portText(), port);
    QVERIFY(restored.autoRefresh());
    QCOMPARE(restored.currentIedAddress(), QStringLiteral("127.0.0.1"));
    QCOMPARE(restored.localAddressIndex(), 0);

    settings.clear();
    settings.sync();
}

void Iec61850ClientControllerTest::selectsAccessPointAndScopesPointModel()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("ap-addresses.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    QCOMPARE(modelFile.write(multiAccessPointAddressScd()), multiAccessPointAddressScd().size());
    modelFile.close();

    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY(!controller.loading());
    QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));

    // S1(A)、S1(B)、S2(A) 三个可选项；默认使用主用地址。
    QCOMPARE(controller.accessPointOptions().size(), 3);
    QCOMPARE(controller.accessPointIndex(), 0);
    QCOMPARE(controller.currentIedAddress(), QStringLiteral("192.168.10.11"));
    // 默认只展开 S1 的逻辑设备，不把 S2 的点混进点表。
    QCOMPARE(controller.pointCount(), 1);

    // 切到 B 网：仍是 S1，地址与点表来源不变。
    controller.setAccessPointIndex(1);
    QCOMPARE(controller.currentIedAddress(), QStringLiteral("192.168.20.11"));
    QCOMPARE(controller.pointCount(), 1);

    // Language changes refresh the display model without changing endpoint selection.
    QSignalSpy labelsChanged(&controller, &Iec61850ClientController::accessPointOptionsChanged);
    QSignalSpy selectionChanged(&controller, &Iec61850ClientController::selectionChanged);
    QEvent languageChange(QEvent::LanguageChange);
    QCoreApplication::sendEvent(QCoreApplication::instance(), &languageChange);
    QCOMPARE(labelsChanged.count(), 1);
    QCOMPARE(selectionChanged.count(), 0);
    QCOMPARE(controller.accessPointIndex(), 1);
    QCOMPARE(controller.currentIedAddress(), QStringLiteral("192.168.20.11"));

    // 切到 S2：地址与逻辑设备都随之切换。
    controller.setAccessPointIndex(2);
    QCOMPARE(controller.currentIedAddress(), QStringLiteral("192.168.30.11"));
    QCOMPARE(controller.pointCount(), 1);
    auto *pointModel = controller.pointModel();
    QVERIFY(pointModel->data(pointModel->index(0, 0),
                             pointModel->roleNames().key("pointReference")).toString()
                .contains(QStringLiteral("LD1")));

    // 越界下标收敛到合法范围。
    controller.setAccessPointIndex(99);
    QCOMPARE(controller.accessPointIndex(), 2);
    controller.setAccessPointIndex(-5);
    QCOMPARE(controller.accessPointIndex(), 0);
    QVERIFY(pointModel->data(pointModel->index(0, 0),
                             pointModel->roleNames().key("pointReference")).toString()
                .contains(QStringLiteral("LD0")));
}

void Iec61850ClientControllerTest::replacesCachedEngineeringPointsOnModelReload()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("model.scd"));
    const auto writeModel = [&path](const QByteArray &contents) {
        QFile file(path);
        return file.open(QIODevice::WriteOnly | QIODevice::Truncate)
            && file.write(contents) == contents.size();
    };
    QVERIFY(writeModel(multiAccessPointAddressScd()));
    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY(!controller.loading());
    QVERIFY(controller.hasModel());
    controller.setAccessPointIndex(2);
    controller.setAccessPointIndex(0);

    QByteArray replacement = multiAccessPointAddressScd();
    replacement.replace("Ind1", "Replacement");
    QVERIFY(writeModel(replacement));
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY(!controller.loading());
    const auto *model = controller.pointModel();
    QCOMPARE(model->rowCount(), 1);
    QVERIFY(model->index(0, 0).data(model->roleNames().key("pointReference"))
                .toString().contains(QStringLiteral("Replacement")));
    controller.setAccessPointIndex(2);
    QVERIFY(model->index(0, 0).data(model->roleNames().key("pointReference"))
                .toString().contains(QStringLiteral("Replacement")));
}

void Iec61850ClientControllerTest::automaticRefreshReachesLargeCategoryTail()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("large.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    QCOMPARE(modelFile.write(largeCategoryScd()), largeCategoryScd().size());
    modelFile.close();

    QStringList names;
    names.reserve(600);
    for (int index = 1; index <= 600; ++index)
        names.append(QStringLiteral("GGIO1$ST$Ind%1$stVal").arg(index));

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(true);
    controller.openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY(!controller.loading());
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QVERIFY(peer);
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());

    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, names));

    QTRY_COMPARE(controller.visiblePointCount(), 600);
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    // 模拟连续完成第一轮，第二轮必须从尾部继续而非永远重读前 512 点。
    QByteArray replies;
    for (int id = 3; id < 515; ++id)
        replies += response(id, 0xA4, tlv(0xA1, tlv(0x83, QByteArray(1, char(1)))));
    peer->write(replies);
    // 512 条应答的顺序处理耗时随机器负载波动（Debug 下实测 1.7–7.5 s）。
    // 这里验证的是"最终处理完并续读尾部"，不是时延，因此给足余量而不是收紧断言。
    QTRY_VERIFY_WITH_TIMEOUT(!controller.busy(), 20000);
    // 独立校验首轮末尾之外的完整 MMS item，不能只比较字节数。
    const auto *proxy = qobject_cast<const Iec61850PointFilterModel *>(controller.pointModel());
    QVERIFY(proxy);
    const auto *sourcePoints =
        qobject_cast<const Iec61850PointModel *>(proxy->sourceModel());
    QVERIFY(sourcePoints);
    const int row = proxy->mapToSource(proxy->index(512, 0)).row();
    const QByteArray tailItem = sourcePoints->row(row)->reference.section('/', 1).toUtf8();
    QVERIFY(!tailItem.isEmpty());
    // 首轮尾部请求、第二轮请求都可能在这段时间内到达：累积读取，直到出现第 513 个点。
    // 不能要求“先安静、再出现新字节”——慢机器上第二轮会在安静窗口内被读走。
    QByteArray requests;
    QElapsedTimer window;
    window.start();
    while (window.elapsed() < 8000) {
        if (peer->bytesAvailable() > 0)
            requests += peer->readAll();
        if (requests.contains(tailItem))
            break;
        QTest::qWait(5);
    }
    QVERIFY2(requests.contains(tailItem),
             qPrintable(QStringLiteral("第二轮未从第 513 个点续读，收到 %1 字节")
                            .arg(requests.size())));
    controller.disconnectFromIed();
}

void Iec61850ClientControllerTest::detectsSilentConnectionWhileIdle()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(false);
    QVERIFY(controller.connectToIed("127.0.0.1", QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    peer->write(nameListResponse(1, {"IED1LD0"}));
    QTRY_VERIFY(controller.busy());
    peer->write(nameListResponse(2, {"GGIO1$ST$Ind1$stVal"}));
    QTRY_COMPARE(controller.visiblePointCount(), 1);
    peer->write(response(3, 0xA4, tlv(0xA1, tlv(0x83, QByteArray(1, char(1))))));
    QTRY_VERIFY(!controller.busy());
    peer->readAll();
    // 保持 TCP 建立但停止回答 MMS，空闲探测必须把假连接转为断开。
    QTRY_VERIFY_WITH_TIMEOUT(!controller.connected(), 23000);
    QVERIFY(!controller.errorText().isEmpty());
    const auto healthFailure = [&] {
        const auto *events = controller.logController()->eventModelObject();
        for (const auto &record : events->retainedRecords()) {
            if (record.categoryKey == QLatin1String("error")
                && record.correlationId.startsWith(QLatin1String("IEC61850-HEALTH-")))
                return QJsonDocument::fromJson(record.detail.toUtf8()).toVariant().toMap();
        }
        return QVariantMap();
    };
    QTRY_VERIFY(!healthFailure().isEmpty());
    QCOMPARE(healthFailure().value(QStringLiteral("errorCode")).toInt(),
             int(PowerComm::ErrorCode::Timeout));
    QCOMPARE(controller.pointCount(), 1);
    QCOMPARE(controller.pointModel()->data(controller.pointModel()->index(0, 0),
        Iec61850PointModel::QualityStateRole).toInt(), int(Iec61850PointRow::ReadFailed));
}

void Iec61850ClientControllerTest::capsBatchReadOfLargeCategories()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("large.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    QCOMPARE(modelFile.write(largeCategoryScd()), largeCategoryScd().size());
    modelFile.close();

    QStringList names;
    names.reserve(600);
    for (int index = 1; index <= 600; ++index)
        names.append(QStringLiteral("GGIO1$ST$Ind%1$stVal").arg(index));

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY(!controller.loading());
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QVERIFY(peer);
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());

    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, names));

    // 发现完成后自动批量读取：600 个点必须被截断，并明确告知用户。
    QTRY_VERIFY(controller.statusText().contains(QStringLiteral("600")));
    QVERIFY(controller.statusText().contains(QStringLiteral("512")));
    QCOMPARE(controller.visiblePointCount(), 600);
    QVERIFY(controller.busy());
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::resetsOnlineIdentityOnNewConnection()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(false);
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QVERIFY(peer);
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("GGIO1$ST$Ind1$stVal")}));
    QTRY_COMPARE(controller.visiblePointCount(), 1);
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(3, 0xA4, tlv(0xA1, QByteArray::fromHex("830101"))));
    QTRY_VERIFY(!controller.busy());
    // 在线浏览会为当前连接建一个占位 IED。
    QCOMPARE(controller.iedCount(), 1);
    QVERIFY(!controller.currentIedName().isEmpty());
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());

    // 未加载工程模型时连第二台设备：上一台的 IED 身份与点表不得残留，
    // 否则界面会把新设备显示成上一台。
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QCOMPARE(controller.iedCount(), 0);
    QCOMPARE(controller.pointCount(), 0);
    QVERIFY(controller.currentIedName().isEmpty());
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::reportsSingleReadFailureInStatus()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(false);
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QVERIFY(peer);
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("GGIO1$ST$Ind1$stVal")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(3, 0xA4, tlv(0xA1, QByteArray::fromHex("830101"))));
    QTRY_VERIFY(!controller.busy());

    // 单点读取失败必须反映到结束语，不能仍然提示“读取完成”。
    QVERIFY(controller.readPoint(0));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(4, 0xA4, tlv(0xA1, QByteArray::fromHex("800103"))));
    QTRY_VERIFY(!controller.busy());
    QVERIFY(controller.statusText().contains(QStringLiteral("失败")));
    QVERIFY(!controller.statusText().contains(QStringLiteral("读取完成")));
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::readsDeviceQualityAndDeviceTime()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QFile model(directory.filePath(QStringLiteral("metadata.scd")));
    QVERIFY(model.open(QIODevice::WriteOnly));
    const QByteArray scl = R"(<SCL><IED name="IED1"><AccessPoint name="S1"><Server><LDevice inst="LD0"><LN lnClass="GGIO" inst="1" lnType="L"/></LDevice></Server></AccessPoint></IED><DataTypeTemplates><LNodeType id="L" lnClass="GGIO"><DO name="Ind1" type="D"/></LNodeType><DOType id="D" cdc="SPS"><DA name="stVal" bType="BOOLEAN" fc="ST"/><DA name="q" bType="Quality" fc="ST"/><DA name="t" bType="Timestamp" fc="ST"/></DOType></DataTypeTemplates></SCL>)";
    QCOMPARE(model.write(scl), scl.size());
    model.close();
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(false);
    controller.openModel(QUrl::fromLocalFile(model.fileName()));
    QTRY_VERIFY(!controller.loading());
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QVERIFY(peer);
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    // 先取走 VMD 名称列表请求，避免把在途请求误当成后续的值读取。
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    // SCL 显式声明同一对象的 q/t，在线枚举确认点存在。
    peer->write(nameListResponse(2, {QStringLiteral("GGIO1$ST$Ind1$stVal"),
                                     QStringLiteral("GGIO1$ST$Ind1$q"),
                                     QStringLiteral("GGIO1$ST$Ind1$t")}));
    QTRY_COMPARE(controller.visiblePointCount(), 1);

    // 枚举结束会自动读一轮：值 → q → t。
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    QByteArray request = peer->readAll();
    QVERIFY2(request.contains("GGIO1$ST$Ind1$stVal"), request.toHex(' ').constData());
    peer->write(response(3, 0xA4, tlv(0xA1, QByteArray::fromHex("830101"))));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY2(request.contains("GGIO1$ST$Ind1$q"), request.toHex(' ').constData());
    peer->write(response(4, 0xA4, tlv(0xA1, QByteArray::fromHex("840303c038"))));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY2(request.contains("GGIO1$ST$Ind1$t"), request.toHex(' ').constData());
    // 装置时标 1.5 s，时钟故障 + 未对时。
    peer->write(response(5, 0xA4, tlv(0xA1, QByteArray::fromHex("9108000000018000006a"))));
    QTRY_VERIFY(!controller.busy());

    auto *proxy = qobject_cast<Iec61850PointFilterModel *>(controller.pointModel());
    QVERIFY(proxy);
    auto *points = qobject_cast<Iec61850PointModel *>(proxy->sourceModel());
    QVERIFY(points);
    const auto *point = points->row(0);
    QVERIFY(point);
    QVERIFY2(point->deviceQuality.has_value(), "品质没有被写入点行");
    QCOMPARE(point->deviceQuality->validity,
             PowerComm::Iec61850::QualityValidity::Questionable);
    QVERIFY(point->deviceQuality->test);
    QVERIFY(point->deviceTime.has_value());
    QCOMPARE(point->deviceTime->absoluteUtc, QDateTime::fromMSecsSinceEpoch(1500).toUTC());
    QVERIFY(point->deviceTime->clockFailure);
    QVERIFY(point->deviceTime->clockNotSynchronized);

    // 详情面板与导出走同一套文本映射：不能把“本机读取成功”显示成装置品质良好。
    const QVariantMap details = controller.pointDetails(0);
    QCOMPARE(details.value(QStringLiteral("deviceQuality")).toString(),
             QStringLiteral("可疑·试验·封锁·取代"));
    QVERIFY(details.value(QStringLiteral("deviceTimeWarning")).toBool());
    QCOMPARE(details.value(QStringLiteral("deviceTime")).toString().size(), 18);
    QCOMPARE(details.value(QStringLiteral("quality")).toString(), QStringLiteral("已读取"));

    // 没有 q/t 的模型不得追加请求：控制类点仍是一次读取。
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::readsNestedValueUsingObjectMetadataReferences()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QFile file(directory.filePath(QStringLiteral("nested.scd")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    const QByteArray scl = R"(<SCL><IED name="IED1"><AccessPoint name="S1"><Server><LDevice inst="LD0"><LN lnClass="MMXU" inst="1" lnType="L"/></LDevice></Server></AccessPoint></IED><DataTypeTemplates><LNodeType id="L" lnClass="MMXU"><DO name="Hz" type="D"/></LNodeType><DOType id="D" cdc="MV"><DA name="mag" bType="Struct" type="V" fc="MX"/><DA name="q" bType="Quality" fc="MX"/><DA name="t" bType="Timestamp" fc="MX"/></DOType><DAType id="V"><BDA name="f" bType="FLOAT32"/></DAType></DataTypeTemplates></SCL>)";
    QCOMPARE(file.write(scl), scl.size());
    file.close();
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(false);
    controller.openModel(QUrl::fromLocalFile(file.fileName()));
    QTRY_VERIFY(!controller.loading());
    controller.setCategory(Iec61850PointRow::Telemetry);
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"), QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("MMXU1$MX$Hz$mag$f"),
                                     QStringLiteral("MMXU1$MX$Hz$q"),
                                     QStringLiteral("MMXU1$MX$Hz$t")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    QByteArray request = peer->readAll();
    QVERIFY(request.contains("MMXU1$MX$Hz$mag$f"));
    peer->write(response(3, 0xA4, tlv(0xA1, QByteArray::fromHex("830101"))));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("MMXU1$MX$Hz$q"));
    QVERIFY(!request.contains("Hz$mag$q"));
    peer->write(response(4, 0xA4, tlv(0xA1, QByteArray::fromHex("840303c038"))));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("MMXU1$MX$Hz$t"));
    peer->write(response(5, 0xA4, tlv(0xA1, QByteArray::fromHex("9108000000018000006a"))));
    QTRY_VERIFY(!controller.busy());
    auto *proxy = qobject_cast<Iec61850PointFilterModel *>(controller.pointModel());
    QVERIFY(proxy);
    auto *points = qobject_cast<Iec61850PointModel *>(proxy->sourceModel());
    QVERIFY(points);
    QVERIFY(points->row(0)->deviceQuality.has_value());
    QVERIFY(points->row(0)->deviceTime.has_value());
}

void Iec61850ClientControllerTest::metadataReferencesRequireMatchingObjectAndFc()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QFile file(directory.filePath(QStringLiteral("partial.scd")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    const QByteArray scl = R"(<SCL><IED name="IED1"><AccessPoint name="S1"><Server><LDevice inst="LD0"><LN lnClass="GGIO" inst="1" lnType="L"/></LDevice></Server></AccessPoint></IED><DataTypeTemplates><LNodeType id="L" lnClass="GGIO"><DO name="QualityOnly" type="Q"/><DO name="TimeOnly" type="T"/><DO name="OtherFc" type="F"/><DO name="Parent" type="P"/></LNodeType><DOType id="Q" cdc="SPS"><DA name="stVal" bType="BOOLEAN" fc="ST"/><DA name="q" bType="Quality" fc="ST"/></DOType><DOType id="T" cdc="SPS"><DA name="stVal" bType="BOOLEAN" fc="ST"/><DA name="t" bType="Timestamp" fc="ST"/></DOType><DOType id="F" cdc="SPS"><DA name="stVal" bType="BOOLEAN" fc="ST"/><DA name="q" bType="Quality" fc="MX"/><DA name="t" bType="Timestamp" fc="MX"/></DOType><DOType id="P" cdc="SPS"><DA name="q" bType="Quality" fc="ST"/><SDO name="Child" type="Q"/></DOType></DataTypeTemplates></SCL>)";
    QCOMPARE(file.write(scl), scl.size());
    file.close();
    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(file.fileName()));
    QTRY_VERIFY(!controller.loading());
    auto *proxy = qobject_cast<Iec61850PointFilterModel *>(controller.pointModel());
    QVERIFY(proxy);
    auto *points = qobject_cast<Iec61850PointModel *>(proxy->sourceModel());
    QVERIFY(points);
    const auto *quality = points->rowForReference(QStringLiteral("IED1LD0/GGIO1$ST$QualityOnly$stVal"));
    QVERIFY(quality);
    QCOMPARE(quality->qualityItem, QStringLiteral("GGIO1$ST$QualityOnly$q"));
    QVERIFY(quality->timeItem.isEmpty());
    const auto *time = points->rowForReference(QStringLiteral("IED1LD0/GGIO1$ST$TimeOnly$stVal"));
    QVERIFY(time);
    QVERIFY(time->qualityItem.isEmpty());
    QCOMPARE(time->timeItem, QStringLiteral("GGIO1$ST$TimeOnly$t"));
    const auto *other = points->rowForReference(QStringLiteral("IED1LD0/GGIO1$ST$OtherFc$stVal"));
    QVERIFY(other);
    QVERIFY(other->qualityItem.isEmpty());
    QVERIFY(other->timeItem.isEmpty());
    const auto *child = points->rowForReference(QStringLiteral("IED1LD0/GGIO1$ST$Parent$Child$stVal"));
    QVERIFY(child);
    QCOMPARE(child->qualityItem, QStringLiteral("GGIO1$ST$Parent$Child$q"));
    QVERIFY(child->timeItem.isEmpty());
}

void Iec61850ClientControllerTest::onlineDiscoveryDoesNotGuessMetadataReferences()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(false);
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"), QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("GGIO1$ST$Ind1$stVal"),
                                     QStringLiteral("GGIO1$ST$Ind1$q"),
                                     QStringLiteral("GGIO1$ST$Ind1$t")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    QVERIFY(peer->readAll().contains("GGIO1$ST$Ind1$stVal"));
    peer->write(response(3, 0xA4, tlv(0xA1, QByteArray::fromHex("830101"))));
    QTRY_VERIFY(!controller.busy());
    QCOMPARE(peer->bytesAvailable(), 0);
    const auto *proxy = qobject_cast<Iec61850PointFilterModel *>(controller.pointModel());
    QVERIFY(proxy);
    const auto *points = qobject_cast<Iec61850PointModel *>(proxy->sourceModel());
    QVERIFY(points);
    QVERIFY(points->row(0)->qualityItem.isEmpty());
    QVERIFY(points->row(0)->timeItem.isEmpty());
}

void Iec61850ClientControllerTest::appliesStructuredReportMember()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    // DO 级 Dataset 成员：SPS 的 ST 属性顺序为 stVal → q → t。
    const QByteArray model = R"(<SCL xmlns="http://www.iec.ch/61850/2003/SCL"><Header id="structured"/>
<IED name="IED1"><AccessPoint name="S1"><Server><LDevice inst="LD0">
  <LN lnClass="GGIO" inst="1" lnType="GGIO-T"/>
</LDevice></Server></AccessPoint></IED>
<DataTypeTemplates>
  <LNodeType id="GGIO-T" lnClass="GGIO"><DO name="Ind1" type="SPS-T"/></LNodeType>
  <DOType id="SPS-T" cdc="SPS"><DA name="stVal" bType="BOOLEAN" fc="ST"/>
    <DA name="q" bType="Quality" fc="ST"/><DA name="t" bType="Timestamp" fc="ST"/></DOType>
</DataTypeTemplates></SCL>)";
    const QString path = directory.filePath(QStringLiteral("structured.scd"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(model), model.size());
    file.close();

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(false);
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY(!controller.loading());
    QCOMPARE(controller.pointCount(), 1);
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QVERIFY(peer);
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("GGIO1$ST$Ind1$stVal"),
                                     QStringLiteral("GGIO1$ST$Ind1$q"),
                                     QStringLiteral("GGIO1$ST$Ind1$t")}));
    QTRY_COMPARE(controller.visiblePointCount(), 1);

    // 结构体成员：stVal=true、q（可疑+试验+封锁+取代）、t（时钟故障+未对时）。
    const QByteArray reportMms = tlv(0xA3, tlv(0xA0,
        tlv(0xA1, tlv(0x80, "RPT"))
        + tlv(0xA0, tlv(0x8A, "rpt") + QByteArray::fromHex("840306040084020780")
                    + tlv(0x8A, "IED1LD0/GGIO1$ST$Ind1")
                    + tlv(0xA2, QByteArray::fromHex("830101")
                        + QByteArray::fromHex("840303c038")
                        + QByteArray::fromHex("9108000000018000006a")))));
    const QByteArray report = packet(QByteArray::fromHex("01000100")
        + tlv(0x61, tlv(0x30, QByteArray::fromHex("020103") + tlv(0xA0, reportMms))));
    const QByteArray read = response(3, 0xA4, tlv(0xA1, QByteArray::fromHex("830101")));
    peer->write(report + read);

    auto *proxy = qobject_cast<Iec61850PointFilterModel *>(controller.pointModel());
    QVERIFY(proxy);
    auto *points = qobject_cast<Iec61850PointModel *>(proxy->sourceModel());
    QVERIFY(points);
    QTRY_VERIFY(points->row(0)->deviceQuality.has_value());
    QCOMPARE(points->row(0)->value.toBool(), true);
    QCOMPARE(points->row(0)->deviceQuality->validity,
             PowerComm::Iec61850::QualityValidity::Questionable);
    QVERIFY(points->row(0)->deviceQuality->test);
    QVERIFY(points->row(0)->deviceTime.has_value());
    QVERIFY(points->row(0)->deviceTime->clockFailure);

    // 条目表要给出可读摘要，而不是把 QVariantList 原样丢给用户。
    QTRY_COMPARE(controller.reportEntryCount(), 1);
    auto *entries = qobject_cast<Iec61850ReportEntryModel *>(controller.reportEntryModel());
    QVERIFY(entries);
    const auto *entry = entries->row(0);
    QVERIFY(entry);
    QVERIFY2(entry->value.contains(QStringLiteral("结构体")), qPrintable(entry->value));
    QVERIFY(entry->deviceTime.isValid());

    // 未发送 DataRef 时，保留匿名值和未落地原因，不猜测所属点。
    const auto sendReport = [&peer](const QByteArray &fields) {
        const QByteArray mms = tlv(0xA3, tlv(0xA0,
            tlv(0xA1, tlv(0x80, "RPT")) + tlv(0xA0, fields)));
        peer->write(packet(QByteArray::fromHex("01000100")
            + tlv(0x61, tlv(0x30, QByteArray::fromHex("020103") + tlv(0xA0, mms)))));
    };
    sendReport(tlv(0x8A, "rpt") + QByteArray::fromHex("840306000084020780830100"));
    // 带引用但格式无效、以及值解码失败，也应保留各自的条目。
    sendReport(tlv(0x8A, "rpt") + QByteArray::fromHex("840306040084020780")
               + tlv(0x8A, "invalid") + QByteArray::fromHex("830100"));
    sendReport(tlv(0x8A, "rpt") + QByteArray::fromHex("840306040084020780")
               + tlv(0x8A, "IED1LD0/GGIO1$ST$Ind1$stVal")
               + QByteArray::fromHex("800103"));
    QTRY_COMPARE(controller.reportEntryCount(), 4);
    QCOMPARE(entries->row(1)->reference, QStringLiteral("（未提供成员引用）"));
    QVERIFY(entries->row(1)->value.contains(QStringLiteral("false")));
    QVERIFY(entries->row(1)->value.contains(QStringLiteral("报告未提供成员引用")));
    QCOMPARE(entries->row(2)->reference, QStringLiteral("invalid"));
    QVERIFY(entries->row(2)->value.contains(QStringLiteral("成员引用格式无效")));
    QVERIFY(entries->row(3)->value.contains(QStringLiteral("成员值解码失败")));
    QCOMPARE(points->row(0)->value.toBool(), true);

    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::autoRefreshSuspendsForCommandViews()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(true);
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QVERIFY(peer);
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("GGIO1$ST$Ind1$stVal"),
                                     QStringLiteral("GGIO1$ST$Ind2$stVal")}));
    QTRY_COMPARE(controller.visiblePointCount(), 2);
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(3, 0xA4, tlv(0xA1, QByteArray::fromHex("830101"))));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(4, 0xA4, tlv(0xA1, QByteArray::fromHex("830100"))));
    QTRY_VERIFY(!controller.busy());

    // 自动刷新开启时，用户主动发起的批量读取不应被切页中断。
    QVERIFY(controller.readVisiblePoints());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    controller.setAutoRefreshSuspended(true);
    peer->write(response(5, 0xA4, tlv(0xA1, QByteArray::fromHex("830101"))));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(6, 0xA4, tlv(0xA1, QByteArray::fromHex("830100"))));
    QTRY_VERIFY(!controller.busy());
    QVERIFY(controller.statusText().contains(QStringLiteral("读取完成")));
    controller.setAutoRefreshSuspended(false);

    // 等到下一轮读取的开始，模拟用户此时进入遥控/报告视图。
    QTRY_VERIFY_WITH_TIMEOUT(peer->bytesAvailable() > 0, 4000);
    peer->readAll();
    controller.setAutoRefreshSuspended(true);
    QVERIFY(controller.autoRefreshSuspended());
    // 用户偏好保持不变，方便离开命令视图后恢复。
    QVERIFY(controller.autoRefresh());
    // 只在途请求等回调，排队读取必须被丢弃，否则命令按钮会长期不可用。
    peer->write(response(7, 0xA4, tlv(0xA1, QByteArray::fromHex("830101"))));
    QTRY_VERIFY(!controller.busy());
    QVERIFY(controller.statusText().contains(QStringLiteral("未读取 1")));
    QTest::qWait(1500);
    QCOMPARE(peer->bytesAvailable(), 0);

    controller.setAutoRefreshSuspended(false);
    QTRY_VERIFY_WITH_TIMEOUT(peer->bytesAvailable() > 0, 4000);
    controller.setAutoRefresh(false);
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::buildsOnlineReportControlsFromNameList()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(false);
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QVERIFY(peer);
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    // 未加载工程模型时，报告控制块只能从在线变量还原：BR/RP 变量组即缓冲判据。
    peer->write(nameListResponse(2, {QStringLiteral("LLN0$BR$brcb01$RptEna"),
                                     QStringLiteral("LLN0$BR$brcb01$ResvTms"),
                                     QStringLiteral("LLN0$RP$urcb01$RptEna"),
                                     QStringLiteral("LLN0$RP$urcb01$Resv")}));
    QTRY_COMPARE(controller.reportCount(), 2);

    const auto *reportModel = controller.reportModel();
    const auto roles = reportModel->roleNames();
    QCOMPARE(reportModel->data(reportModel->index(0, 0), roles.key("rcb")).toString(),
             QStringLiteral("IED1LD0/LLN0.BR.brcb01"));
    QCOMPARE(reportModel->data(reportModel->index(0, 0), roles.key("kind")).toString(),
             QStringLiteral("BRCB"));
    QCOMPARE(reportModel->data(reportModel->index(1, 0), roles.key("kind")).toString(),
             QStringLiteral("URCB"));

    // 在线浏览同样允许订阅：先按 ResvTms 预留，再置 RptEna。
    QVERIFY(controller.setReportEnabled(0, true));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    QByteArray request = peer->readAll();
    QVERIFY(request.contains("LLN0$BR$brcb01$ResvTms"));
    peer->write(response(3, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("LLN0$BR$brcb01$RptEna"));
    peer->write(response(4, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(!controller.busy());
    QTRY_VERIFY(reportModel->data(reportModel->index(0, 0),
                                  roles.key("subscribed")).toBool());

    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::batchesAndRestoresReportSubscriptions()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(false);
    const QString port = QString::number(server.serverPort());
    const QStringList variables{QStringLiteral("LLN0$BR$one$RptEna"),
                                QStringLiteral("LLN0$RP$two$RptEna")};

    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, variables));
    QTRY_COMPARE(controller.reportCount(), 2);
    QTRY_VERIFY(!controller.busy());
    QVERIFY(!controller.autoRestoreReports());
    QVERIFY(!controller.setSelectedReportsEnabled(true));
    controller.selectVisibleReports(true);
    QCOMPARE(controller.selectedReportCount(), 2);
    controller.setAutoRestoreReports(true);
    QVERIFY(controller.setSelectedReportsEnabled(true));
    auto *model = controller.reportModel();
    const auto roles = model->roleNames();
    QCOMPARE(model->index(0, 0).data(roles.key("state")).toString(), QStringLiteral("订阅中"));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    QByteArray request = peer->readAll();
    QVERIFY(request.contains("LLN0$BR$one$RptEna"));
    QVERIFY(!request.contains("LLN0$RP$two$RptEna"));
    peer->write(response(3, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("LLN0$RP$two$RptEna"));
    peer->write(response(4, 0xA5, QByteArray::fromHex("800103")));
    QTRY_VERIFY(!controller.busy());
    QVERIFY(model->index(0, 0).data(roles.key("subscribed")).toBool());
    QVERIFY(!model->index(1, 0).data(roles.key("subscribed")).toBool());
    QVERIFY(!model->index(1, 0).data(roles.key("failure")).toString().isEmpty());

    // 重试失败项，再批量取消两项并重新启用第二项；恢复时只应再启用第二项。
    QVERIFY(controller.setReportEnabled(1, true));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(5, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(!controller.busy());
    QCOMPARE(controller.selectedReportCount(), 2);
    QVERIFY(controller.setSelectedReportsEnabled(false));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("LLN0$BR$one$RptEna"));
    peer->write(response(6, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("LLN0$RP$two$RptEna"));
    peer->write(response(7, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(!controller.busy());
    QVERIFY(!model->index(0, 0).data(roles.key("subscribed")).toBool());
    QVERIFY(!model->index(1, 0).data(roles.key("subscribed")).toBool());
    QVERIFY(controller.setReportEnabled(1, true));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(8, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(!controller.busy());
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
    peer.reset();

    controller.setAutoRefresh(true);
    controller.setAutoRefreshSuspended(true);
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY(server.hasPendingConnections());
    peer.reset(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(9, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(10, variables));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("LLN0$RP$two$RptEna"));
    QVERIFY(!request.contains("LLN0$BR$one$RptEna"));
    QVERIFY(!request.contains("$GI"));
    peer->write(response(11, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(!controller.busy());
    QVERIFY(controller.autoRestoreReports());
    QVERIFY(!controller.autoRefresh());
    QVERIFY(!model->index(0, 0).data(roles.key("subscribed")).toBool());
    QVERIFY(model->index(1, 0).data(roles.key("subscribed")).toBool());
    // 已启用的控制块再次执行启用时，也应关闭后来手动打开的自动刷新。
    controller.setAutoRefresh(true);
    QVERIFY(controller.setReportEnabled(1, true));
    QVERIFY(!controller.autoRefresh());
    QTcpServer otherServer;
    QVERIFY(otherServer.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController otherController;
    QVERIFY(otherController.connectToIed(QStringLiteral("127.0.0.1"),
                                         QString::number(otherServer.serverPort())));
    QVERIFY(!otherController.autoRestoreReports());
    otherController.disconnectFromIed();
    controller.setAutoRestoreReports(false);
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
    peer.reset();
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY(server.hasPendingConnections());
    peer.reset(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(12, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(13, variables));
    QTRY_VERIFY(!controller.busy());
    QTRY_COMPARE(controller.reportCount(), 2);
    QTest::qWait(100);
    QCOMPARE(peer->bytesAvailable(), 0);
    QVERIFY(!controller.autoRestoreReports());
    QVERIFY(!model->index(1, 0).data(roles.key("subscribed")).toBool());
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::disablesAutoRefreshAfterReportSubscription()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(false);
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("LLN0$RP$one$RptEna")}));
    QTRY_COMPARE(controller.reportCount(), 1);
    QTRY_VERIFY(!controller.busy());

    controller.setAutoRefresh(true);
    controller.setAutoRefreshSuspended(true);
    Iec61850ClientController otherSession;
    otherSession.setAutoRefresh(true);
    QSignalSpy autoRefreshChanged(&controller, &Iec61850ClientController::autoRefreshChanged);
    QVERIFY(controller.setReportEnabled(0, true));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    QVERIFY(controller.autoRefresh());
    peer->write(response(3, 0xA5, QByteArray::fromHex("800103")));
    QTRY_VERIFY(!controller.busy());
    QVERIFY(controller.autoRefresh());
    QCOMPARE(autoRefreshChanged.count(), 0);

    QVERIFY(controller.setReportEnabled(0, true));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(4, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(!controller.busy());
    QVERIFY(!controller.autoRefresh());
    QCOMPARE(autoRefreshChanged.count(), 1);
    QVERIFY(otherSession.autoRefresh());
    Iec61850ClientController restoredSettings;
    QVERIFY(!restoredSettings.autoRefresh());

    // 用户仍可手动开启，取消订阅不再改变该开关。
    controller.setAutoRefresh(true);
    QVERIFY(controller.setReportEnabled(0, false));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(5, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(!controller.busy());
    QVERIFY(controller.autoRefresh());
    controller.setAutoRefresh(false);
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::doesNotRestoreReportsForMismatchedModel()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QFile modelFile(directory.filePath(QStringLiteral("client.scd")));
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    QCOMPARE(modelFile.write(controllerScd()), controllerScd().size());
    modelFile.close();
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    const QString port = QString::number(server.serverPort());
    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(modelFile.fileName()));
    QTRY_VERIFY(!controller.loading());
    QVERIFY(controller.hasModel());
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("CSWI1$CO$Pos$Oper$ctlVal"),
                                     QStringLiteral("CSWI1$SP$Set$setVal"),
                                     QStringLiteral("CSWI1$BR$brcb01$RptEna")}));
    QTRY_VERIFY(!controller.busy());
    controller.setAutoRestoreReports(true);
    QVERIFY(controller.setReportEnabled(0, true));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(3, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(!controller.busy());
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
    peer.reset();
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY(server.hasPendingConnections());
    peer.reset(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(4, {QStringLiteral("OTHER")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(5, {QStringLiteral("LLN0$BR$brcb01$RptEna")}));
    QTRY_VERIFY(controller.errorText().contains(QStringLiteral("不匹配")));
    QTRY_VERIFY(!controller.busy());
    QTest::qWait(100);
    QCOMPARE(peer->bytesAvailable(), 0);
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::marksInterruptedReportBatchFailed()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("LLN0$BR$one$RptEna"),
                                     QStringLiteral("LLN0$RP$two$RptEna")}));
    QTRY_COMPARE(controller.reportCount(), 2);
    QTRY_VERIFY(!controller.busy());
    controller.selectVisibleReports(true);
    QVERIFY(controller.setSelectedReportsEnabled(true));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->disconnectFromHost();
    QTRY_VERIFY(!controller.connected());
    const auto *model = controller.reportModel();
    const int failureRole = model->roleNames().key("failure");
    QVERIFY(!model->index(0, 0).data(failureRole).toString().isEmpty());
    QVERIFY(!model->index(1, 0).data(failureRole).toString().isEmpty());
}

void Iec61850ClientControllerTest::validatesSetpointIntegerRanges_data()
{
    QTest::addColumn<QByteArray>("type");
    QTest::addColumn<QString>("valid");
    QTest::addColumn<QString>("below");
    QTest::addColumn<QString>("above");
    QTest::newRow("int8-min") << QByteArray("INT8") << QString("-128") << QString("-129") << QString("128");
    QTest::newRow("int8-max") << QByteArray("INT8") << QString("127") << QString("-129") << QString("128");
    QTest::newRow("int16") << QByteArray("INT16") << QString("32767") << QString("-32769") << QString("32768");
    QTest::newRow("int24") << QByteArray("INT24") << QString("-8388608") << QString("-8388609") << QString("8388608");
    QTest::newRow("int32") << QByteArray("INT32") << QString("2147483647") << QString("-2147483649") << QString("2147483648");
    QTest::newRow("int64-core-limit") << QByteArray("INT64") << QString("-2147483648") << QString("-2147483649") << QString("2147483648");
    QTest::newRow("int8u") << QByteArray("INT8U") << QString("255") << QString("-1") << QString("256");
    QTest::newRow("int16u") << QByteArray("INT16U") << QString("65535") << QString("-1") << QString("65536");
    QTest::newRow("int24u") << QByteArray("INT24U") << QString("16777215") << QString("-1") << QString("16777216");
    QTest::newRow("int32u") << QByteArray("INT32U") << QString("4294967295") << QString("-1") << QString("4294967296");
}

void Iec61850ClientControllerTest::validatesSetpointIntegerRanges()
{
    QFETCH(QByteArray, type);
    QFETCH(QString, valid);
    QFETCH(QString, below);
    QFETCH(QString, above);
    QTemporaryDir directory;
    QFile modelFile(directory.filePath(QStringLiteral("integer.scd")));
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    QByteArray model = controllerScd();
    model.replace("FLOAT32", type);
    QCOMPARE(modelFile.write(model), model.size());
    modelFile.close();

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(false);
    controller.openModel(QUrl::fromLocalFile(modelFile.fileName()));
    QTRY_VERIFY(!controller.loading());
    QVERIFY(controller.hasModel());
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"), QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("CSWI1$CO$Pos$Oper$ctlVal"),
                                     QStringLiteral("CSWI1$SP$Set$setVal")}));
    QTRY_VERIFY(!controller.busy());
    controller.setCategory(Iec61850PointRow::TeleAdjust);
    QCOMPARE(controller.visiblePointCount(), 1);
    QVERIFY(!controller.writePoint(0, below));
    QVERIFY(!controller.writePoint(0, above));
    QVERIFY(!controller.writePoint(0, QStringLiteral("bad")));
    QVERIFY(controller.writePoint(0, valid));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    QVERIFY(peer->readAll().contains("CSWI1$SP$Set$setVal"));
    controller.disconnectFromIed();
}

void Iec61850ClientControllerTest::rejectsWriteWithoutOnlineDataType()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(false);
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QVERIFY(peer);
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("GGIO1$SP$Set1$setVal")}));
    // 必须等枚举结束（整张表建好）再切换分类，否则会在枚举完成时按新分类发起批量读取。
    QTRY_COMPARE(controller.pointCount(), 1);
    QCOMPARE(controller.visiblePointCount(), 0);
    controller.setCategory(Iec61850PointRow::TeleAdjust);
    QTRY_COMPARE(controller.visiblePointCount(), 1);
    QTRY_VERIFY(!controller.busy());

    // 只有引用没有基本类型：不能靠猜编码写入，必须提示加载工程模型。
    QVERIFY(controller.connected());
    QVERIFY(!controller.writePoint(0, QStringLiteral("1.0")));
    QVERIFY2(controller.errorText().contains(QStringLiteral("SCD")),
             qPrintable(controller.errorText()));
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::reportsModelMismatchDetail()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("client.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    QCOMPARE(modelFile.write(controllerScd()), controllerScd().size());
    modelFile.close();

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY(!controller.loading());
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QVERIFY(peer);
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("GGIO1$SP$Set$setVal"),
                                     QStringLiteral("CSWI1$BR$brcb01$RptEna")}));
    QTRY_VERIFY(!controller.busy());

    // 只有一句“不匹配”无法定位问题，差异摘要必须给出两侧的域与匹配点数。
    QVERIFY(controller.errorText().contains(QStringLiteral("不匹配")));
    const QString detail = controller.modelMismatchDetail();
    QVERIFY(!detail.isEmpty());
    QVERIFY(detail.contains(QStringLiteral("IED1LD0")));
    QVERIFY(detail.contains(QStringLiteral("匹配点")));
    QVERIFY(detail.contains(QStringLiteral("0 / 期望 2")));
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::endpointFieldsFollowSelection()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("client.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    const QByteArray scd = multiAccessPointAddressScd();
    QCOMPARE(modelFile.write(scd), scd.size());
    modelFile.close();

    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY(!controller.loading());
    // 加载模型后地址取第一个访问点的主用地址。
    QTRY_COMPARE(controller.addressText(), QStringLiteral("192.168.10.11"));

    // 用户手工输入就是当前连接目标，切换访问点之前不能被旧值覆盖。
    controller.setAddressText(QStringLiteral("10.1.2.3"));
    QCOMPARE(controller.addressText(), QStringLiteral("10.1.2.3"));
    QCOMPARE(controller.currentIedAddress(), QStringLiteral("10.1.2.3"));

    // 切换访问点后地址必须跟到新地址，否则输入框与将要连接的目标不一致。
    controller.setAccessPointIndex(1);
    QCOMPARE(controller.addressText(), QStringLiteral("192.168.20.11"));
    controller.setAccessPointIndex(2);
    QCOMPARE(controller.addressText(), QStringLiteral("192.168.30.11"));

    controller.setPortText(QStringLiteral("2404"));
    QCOMPARE(controller.portText(), QStringLiteral("2404"));
}

void Iec61850ClientControllerTest::healthProbeUsesReadablePointsOnly()
{
    Iec61850PointRow control;
    control.reference = QStringLiteral("IED1LD0/CSWI1$CO$Pos$Oper$ctlVal");
    control.category = Iec61850PointRow::TeleControl;
    Iec61850PointRow measure;
    measure.reference = QStringLiteral("IED1LD0/MMXU1$MX$A$phsA$cVal");
    measure.category = Iec61850PointRow::Telemetry;
    Iec61850PointRow signal;
    signal.reference = QStringLiteral("IED1LD0/GGIO1$ST$Ind1$stVal");
    signal.category = Iec61850PointRow::TeleSignal;

    Iec61850PointModel model;
    model.setRows({control, measure});
    // 遥控对象不保证支持 Read：探测点必须跳过它，落到遥测行。
    QCOMPARE(model.firstProbeRow(), 1);
    model.setRows({control});
    QCOMPARE(model.firstProbeRow(), -1);
    model.setRows({control, signal});
    QCOMPARE(model.firstProbeRow(), 1);
}

void Iec61850ClientControllerTest::filtersReportControlBlocks()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(false);
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QVERIFY(peer);
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("LLN0$BR$brcb01$RptEna"),
                                     QStringLiteral("LLN0$BR$brcb01$ResvTms"),
                                     QStringLiteral("LLN0$RP$urcb01$RptEna")}));
    QTRY_COMPARE(controller.reportCount(), 2);
    QTRY_COMPARE(controller.visibleReportCount(), 2);

    // 关键字只收敛展示列表，源表与目标解析不受影响。
    controller.setReportSearchText(QStringLiteral("urcb01"));
    QTRY_COMPARE(controller.visibleReportCount(), 1);
    QCOMPARE(controller.reportCount(), 2);

    // 过滤后第 0 行必须是 urcb01：订阅请求要落在被过滤出来的那一行。
    QVERIFY(controller.setReportEnabled(0, true));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    QByteArray request = peer->readAll();
    QVERIFY(request.contains("LLN0$RP$urcb01$RptEna"));
    QVERIFY(!request.contains("brcb01"));
    peer->write(response(3, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(!controller.busy());

    controller.setReportSearchText(QString());
    QTRY_COMPARE(controller.visibleReportCount(), 2);
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::readsStatusPointAfterControl()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("control.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    const QByteArray scd = multiAccessPointScd();
    QCOMPARE(modelFile.write(scd), scd.size());
    modelFile.close();

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(false);
    controller.openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY(!controller.loading());
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QVERIFY(peer);
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("CSWI1$CO$Pos$Oper$ctlVal"),
                                     QStringLiteral("CSWI1$ST$Pos$stVal")}));
    QTRY_COMPARE(controller.pointCount(), 2);
    // 枚举结束时按默认分类（遥信）读了一次状态点。
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(3, 0xA4, tlv(0xA1, QByteArray::fromHex("850101"))));
    QTRY_VERIFY(!controller.busy());

    controller.setCategory(Iec61850PointRow::TeleControl);
    QCOMPARE(controller.visiblePointCount(), 1);
    QVERIFY(controller.operatePoint(0, true));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    QByteArray request = peer->readAll();
    QVERIFY(request.contains("CSWI1$CO$Pos$Oper"));
    peer->write(response(4, 0xA5, QByteArray::fromHex("8100")));

    // 受理后必须自动回读同一数据对象的 stVal（Dbpos = 2 合闸）。
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("CSWI1$ST$Pos$stVal"));
    peer->write(response(5, 0xA4, tlv(0xA1, QByteArray::fromHex("850102"))));
    QTRY_VERIFY(!controller.busy());
    QVERIFY2(controller.statusText().contains(QStringLiteral("状态点已更新")),
             qPrintable(controller.statusText()));

    controller.setCategory(Iec61850PointRow::TeleSignal);
    auto *model = controller.pointModel();
    QTRY_COMPARE(model->data(model->index(0, 0),
                             model->roleNames().key("pointValue")).toString(),
                 QStringLiteral("2"));
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::exposesUnitsAndEnumLabelsFromScl()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QByteArray model = R"(<SCL xmlns="http://www.iec.ch/61850/2003/SCL"><Header id="units"/>
<IED name="IED1"><AccessPoint name="S1"><Server><LDevice inst="LD0">
  <LN lnClass="GGIO" inst="1" lnType="GGIO-T">
    <DOI name="AnIn1"><SDI name="units">
      <DAI name="SIUnit"><Val>A</Val></DAI>
      <DAI name="multiplier"><Val>m</Val></DAI>
    </SDI></DOI>
    <DOI name="Ind1"><SDI name="stVal"><DAI name="stVal"><Val>1</Val></DAI></SDI></DOI>
  </LN>
</LDevice></Server></AccessPoint></IED>
<DataTypeTemplates>
  <LNodeType id="GGIO-T" lnClass="GGIO">
    <DO name="AnIn1" type="MV-T"/><DO name="Ind1" type="ENS-T"/>
  </LNodeType>
  <DOType id="MV-T" cdc="MV"><DA name="mag" bType="Struct" type="AnalogValue" fc="MX"/></DOType>
  <DOType id="ENS-T" cdc="ENS"><DA name="stVal" bType="Enum" type="Mode" fc="ST"/></DOType>
  <DAType id="AnalogValue"><BDA name="f" bType="FLOAT32"/></DAType>
  <EnumType id="Mode"><EnumVal ord="3">检修</EnumVal><EnumVal ord="4">运行</EnumVal></EnumType>
</DataTypeTemplates></SCL>)";
    const QString path = directory.filePath(QStringLiteral("units.scd"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(model), model.size());
    file.close();

    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY(!controller.loading());
    QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));
    auto *points = controller.pointModel();
    const auto roles = points->roleNames();
    QCOMPARE(controller.visiblePointCount(), 1);
    const QVariantList options =
        points->data(points->index(0, 0), roles.key("enumOptions")).toList();
    QCOMPARE(options.size(), 2);
    QCOMPARE(options.at(1).toMap().value(QStringLiteral("ord")).toInt(), 4);
    QCOMPARE(options.at(1).toMap().value(QStringLiteral("label")).toString(),
             QStringLiteral("运行"));

    controller.setCategory(Iec61850PointRow::Telemetry);
    QCOMPARE(points->data(points->index(0, 0), roles.key("unit")).toString(),
             QStringLiteral("mA"));
}

void Iec61850ClientControllerTest::cancelsSelectedControl()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("control.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    const QByteArray scd = controllerScd();
    QCOMPARE(modelFile.write(scd), scd.size());
    modelFile.close();

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(false);
    controller.openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY(!controller.loading());
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QVERIFY(peer);
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("CSWI1$CO$Pos$Oper$ctlVal"),
                                     QStringLiteral("CSWI1$SP$Set$setVal"),
                                     QStringLiteral("CSWI1$CO$Pos$SBOw")}));
    QTRY_COMPARE(controller.pointCount(), 2);
    QTRY_VERIFY(!controller.busy());

    controller.setCategory(Iec61850PointRow::TeleControl);
    QCOMPARE(controller.visiblePointCount(), 1);
    QVERIFY(controller.controlPreview(0, true, -1).value(QStringLiteral("selectionRequired")).toBool());

    // 仅选择：设备侧进入 selected 状态，10 秒内可 Cancel。
    QVERIFY(controller.operatePoint(0, true, true));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    QByteArray request = peer->readAll();
    QVERIFY(request.contains("CSWI1$CO$Pos$SBOw"));
    peer->write(response(3, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(controller.hasSelectedControl());

    // 设备拒绝 Cancel 后仍保留有效选择，允许再次提交。
    QVERIFY(controller.cancelSelectedControl());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("CSWI1$CO$Pos$Cancel"));
    peer->write(response(4, 0xA5, QByteArray::fromHex("800103")));
    QTRY_VERIFY(!controller.busy());
    QVERIFY(controller.hasSelectedControl());

    QVERIFY(controller.cancelSelectedControl());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("CSWI1$CO$Pos$Cancel"));
    peer->write(response(5, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(!controller.busy());
    QVERIFY2(controller.statusText().contains(QStringLiteral("已取消")),
             qPrintable(controller.statusText()));
    QVERIFY(!controller.hasSelectedControl());

    // 取消后再执行必须重新发起 Select，而不是复用已失效的选择。
    QVERIFY(controller.operatePoint(0, true, false));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("CSWI1$CO$Pos$SBOw"));
    controller.disconnectFromIed();
    QTRY_VERIFY(!controller.connected());
}

void Iec61850ClientControllerTest::preventsConcurrentControlSelections()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    Iec61850ClientController controller;
    controller.setAutoRefresh(false);
    QVERIFY(controller.connectToIed(QStringLiteral("127.0.0.1"),
                                    QString::number(server.serverPort())));
    QTRY_VERIFY(server.hasPendingConnections());
    QScopedPointer<QTcpSocket> peer(server.nextPendingConnection());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(associationFrames());
    QTRY_VERIFY(controller.connected());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(1, {QStringLiteral("IED1LD0")}));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(nameListResponse(2, {QStringLiteral("CSWI1$CO$Pos1$Oper$ctlVal"),
                                     QStringLiteral("CSWI1$CO$Pos1$SBOw"),
                                     QStringLiteral("CSWI1$CO$Pos2$Oper$ctlVal"),
                                     QStringLiteral("CSWI1$CO$Pos2$SBOw")}));
    QTRY_VERIFY(!controller.busy());
    controller.setCategory(Iec61850PointRow::TeleControl);
    QTRY_COMPARE(controller.visiblePointCount(), 2);
    QVERIFY(controller.operatePoint(0, true, true, 0));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    QVERIFY(peer->readAll().contains("CSWI1$CO$Pos1$SBOw"));
    peer->write(response(3, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(controller.hasSelectedControl());
    QCOMPARE(controller.selectedControlReference(), QStringLiteral("IED1LD0/CSWI1$CO$Pos1"));
    QVERIFY(!controller.operatePoint(1, true, true, 0));
    QVERIFY(!controller.operatePoint(0, false, false, 0));
    QCOMPARE(peer->bytesAvailable(), 0);
    QVERIFY(controller.cancelSelectedControl());
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    QVERIFY(peer->readAll().contains("CSWI1$CO$Pos1$Cancel"));
    peer->write(response(4, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(!controller.hasSelectedControl());
    QVERIFY(controller.operatePoint(1, true, true, 0));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    QVERIFY(peer->readAll().contains("CSWI1$CO$Pos2$SBOw"));
    peer->write(response(5, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(controller.hasSelectedControl());
    QSignalSpy stateSpy(&controller, &Iec61850ClientController::stateChanged);
    QTRY_VERIFY_WITH_TIMEOUT(!stateSpy.isEmpty(), 12000);
    QVERIFY(!controller.hasSelectedControl());
    controller.disconnectFromIed();
}

void Iec61850ClientControllerTest::adjustablePointsAcceptStructuredSetVal()
{
    // 真实 SCD 中 APC/ASG 的 setVal 是 AnalogueValue 结构：父项是 Struct，可写的是
    // setVal.f。只按 endsWith("setval") 判断会让这类装置的遥调点整体消失。
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QByteArray model = R"(<SCL xmlns="http://www.iec.ch/61850/2003/SCL">
<Header id="structured-setval"/>
<IED name="IED1"><AccessPoint name="S1"><Server><LDevice inst="LD0">
  <LN lnClass="GGIO" inst="1" lnType="GGIO-T">
    <DOI name="AnOut1"/>
  </LN>
</LDevice></Server></AccessPoint></IED>
<DataTypeTemplates>
  <LNodeType id="GGIO-T" lnClass="GGIO"><DO name="AnOut1" type="APC-T"/></LNodeType>
  <DOType id="APC-T" cdc="APC"><DA name="setVal" bType="Struct" type="AnalogueValue" fc="SP"/></DOType>
  <DAType id="AnalogueValue"><BDA name="f" bType="FLOAT32"/></DAType>
</DataTypeTemplates></SCL>)";
    const QString path = directory.filePath(QStringLiteral("structured-setval.scd"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(model), model.size());
    file.close();

    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY(!controller.loading());
    QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));

    controller.setCategory(Iec61850PointRow::TeleAdjust);
    QCOMPARE(controller.visiblePointCount(), 1);
    const QVariantMap details = controller.pointDetails(0);
    QVERIFY2(details.value(QStringLiteral("mmsReference")).toString()
                 .endsWith(QStringLiteral("$setVal$f")),
             qPrintable(details.value(QStringLiteral("mmsReference")).toString()));
    QCOMPARE(details.value(QStringLiteral("type")).toString(), QStringLiteral("FLOAT32"));
}

void Iec61850ClientControllerTest::countsPointChangesOnlyWhenValueDiffers()
{
    Iec61850PointModel model;
    Iec61850PointRow row;
    row.accessPoint = QStringLiteral("S1");
    row.domain = QStringLiteral("IED1LD0");
    row.reference = QStringLiteral("IED1LD0/GGIO1$ST$Ind1$stVal");
    row.category = Iec61850PointRow::TeleSignal;
    model.setRows({row});

    const QDateTime first = QDateTime::currentDateTimeUtc();
    const auto roles = model.roleNames();
    model.setValue(row.accessPoint, row.domain, row.reference, true, first);
    // 首次读到值不算变位，否则现场会把“刚连上读了一次”当成装置动作。
    QCOMPARE(model.row(0)->changeCount, 0);
    QCOMPARE(model.index(0, 0).data(roles.key("changeCount")).toInt(), 0);

    model.setValue(row.accessPoint, row.domain, row.reference, true, first.addSecs(1));
    QCOMPARE(model.row(0)->changeCount, 0);

    model.setValue(row.accessPoint, row.domain, row.reference, false, first.addSecs(2));
    QCOMPARE(model.row(0)->changeCount, 1);
    QCOMPARE(model.row(0)->previousValue.toBool(), true);
    QCOMPARE(model.row(0)->lastChangeAt, first.addSecs(2));
    QCOMPARE(model.index(0, 0).data(roles.key("previousValue")).toString(),
             QStringLiteral("true"));

    // 值不变不应累计；再次变化继续累计。
    model.setValue(row.accessPoint, row.domain, row.reference, false, first.addSecs(3));
    QCOMPARE(model.row(0)->changeCount, 1);
    model.setValue(row.accessPoint, row.domain, row.reference, true, first.addSecs(4));
    QCOMPARE(model.row(0)->changeCount, 2);
}

void Iec61850ClientControllerTest::exportsVisiblePointsToCsv()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("export.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    const QByteArray scd = controllerScd();
    QCOMPARE(modelFile.write(scd), scd.size());
    modelFile.close();

    Iec61850ClientController controller;
    controller.openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY(!controller.loading());
    QVERIFY2(controller.hasModel(), qPrintable(controller.errorText()));
    // controllerScd() 的 CSWI 只有 CO/SP 两类点，遥控分类用于验证导出内容。
    controller.setCategory(Iec61850PointRow::TeleControl);
    QCOMPARE(controller.visiblePointCount(), 1);

    const QString csvPath = directory.filePath(QStringLiteral("points.csv"));
    QVERIFY2(controller.exportPoints(QUrl::fromLocalFile(csvPath)),
             qPrintable(controller.errorText()));
    QFile csv(csvPath);
    QVERIFY(csv.open(QIODevice::ReadOnly));
    const QByteArray content = csv.readAll();
    // Excel 只有在带 BOM 时才按 UTF-8 打开，否则中文描述是乱码。
    QVERIFY(content.startsWith(QByteArray::fromHex("efbbbf")));
    QVERIFY(content.contains(QStringLiteral("变位次数").toUtf8()));
    QVERIFY(content.contains(QStringLiteral("本机读取结果").toUtf8()));
    QVERIFY(content.contains("IED1LD0/CSWI1$CO$Pos$Oper$ctlVal"));
    // 表头 + 1 个遥控点。
    QCOMPARE(content.count("\r\n"), 2);

    // 没有可导出的点时必须明确拒绝，而不是写出一份只有表头的文件。
    controller.setCategory(Iec61850PointRow::Telemetry);
    QCOMPARE(controller.visiblePointCount(), 0);
    QVERIFY(!controller.exportPoints(
        QUrl::fromLocalFile(directory.filePath(QStringLiteral("empty.csv")))));
    QVERIFY(!QFile::exists(directory.filePath(QStringLiteral("empty.csv"))));
}

void Iec61850ClientControllerTest::boundsReportEntriesAndMapsReasons()
{
    Iec61850ReportEntryModel model;
    const auto roles = model.roleNames();

    Iec61850ReportEntryRow row;
    row.receivedAt = QDateTime::currentDateTimeUtc();
    row.deviceTime = row.receivedAt.addSecs(-1);
    row.reference = QStringLiteral("IED1LD0/CSWI1$ST$Pos$stVal");
    row.value = QStringLiteral("true");
    row.reasonCode = 0x11; // 变位 + 总召：多位置位必须分别列出，不能合并成“其它”。
    row.hasSequenceNumber = true;
    row.sequenceNumber = 7;
    model.append({row});
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.index(0, 0).data(roles.key("entryReason")).toString(),
             QStringLiteral("变位 / 总召"));
    QCOMPARE(model.index(0, 0).data(roles.key("entrySequence")).toString(),
             QStringLiteral("7"));
    // 装置时标存在时优先展示装置时间；格式带日期，跨天 SOE 才能核对。
    const QString deviceTime = model.index(0, 0).data(roles.key("deviceTime")).toString();
    QVERIFY2(deviceTime.size() == 18, qPrintable(deviceTime));
    QCOMPARE(model.index(0, 0).data(roles.key("receivedTime")).toString().size(), 18);
    QVERIFY(Iec61850ReportEntryModel::reasonText(0).isEmpty());

    // 有界保留：超过上限时丢弃最旧条目，不能无限增长。
    QVector<Iec61850ReportEntryRow> many;
    many.reserve(Iec61850ReportEntryModel::MaxEntries);
    for (int index = 0; index < Iec61850ReportEntryModel::MaxEntries; ++index) {
        auto item = row;
        item.value = QString::number(index);
        many.append(item);
    }
    model.append(many);
    QCOMPARE(model.rowCount(), Iec61850ReportEntryModel::MaxEntries);
    QCOMPARE(model.row(model.rowCount() - 1)->value,
             QString::number(Iec61850ReportEntryModel::MaxEntries - 1));

    model.clear();
    QCOMPARE(model.rowCount(), 0);
}

QTEST_GUILESS_MAIN(Iec61850ClientControllerTest)
#include "tstiec61850clientcontroller.moc"
