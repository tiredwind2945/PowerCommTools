#include "iec61850clientcontroller.h"

#include <QHostAddress>
#include <QFile>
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

} // namespace

class Iec61850ClientControllerTest : public QObject
{
    Q_OBJECT

private slots:
    void rejectsInvalidEndpoint();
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
};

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
             QStringLiteral("良好"));
    const QString updatedTime = model->data(point, roles.key("updatedTime")).toString();
    QVERIFY(updatedTime.size() >= 2);

    const QList<QPair<int, QString>> matchingFilters = {
        {0, QStringLiteral("—")},
        {1, QStringLiteral("GGIO1")},
        {2, QStringLiteral("st")},
        {3, QStringLiteral("—")},
        {4, QStringLiteral("true")},
        {5, QStringLiteral("良好")},
        {6, updatedTime.left(2)},
    };
    for (const auto &[column, text] : matchingFilters) {
        controller.setPointColumnFilter(column, text);
        QCOMPARE(controller.visiblePointCount(), 1);
        controller.setPointColumnFilter(column, QStringLiteral("not-present"));
        QCOMPARE(controller.visiblePointCount(), 0);
        controller.setPointColumnFilter(column, {});
        QCOMPARE(controller.visiblePointCount(), 1);
    }
    controller.setPointColumnFilter(7, QStringLiteral("ignored"));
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
    QVERIFY(controller.writePoint(0, QStringLiteral("1")));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("CSWI1$SP$Set$setVal"));
    QVERIFY(request.contains(QByteArray::fromHex("8705083f800000")));
    peer->write(response(5, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    peer->readAll();
    peer->write(response(6, 0xA4,
                         tlv(0xA1, QByteArray::fromHex("8705083f800000"))));
    QTRY_VERIFY(!controller.busy());

    QCOMPARE(controller.reportCount(), 1);
    QVERIFY(controller.setReportEnabled(0, true));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("CSWI1$BR$brcb01$ResvTms"));
    peer->write(response(7, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("CSWI1$BR$brcb01$RptEna"));
    peer->write(response(8, 0xA5, QByteArray::fromHex("8100")));
    QTRY_VERIFY(!controller.busy());
    auto *reportModel = controller.reportModel();
    const auto reportRoles = reportModel->roleNames();
    QTRY_VERIFY(reportModel->data(reportModel->index(0, 0),
                                  reportRoles.key("subscribed")).toBool());
    QVERIFY(controller.triggerGeneralInterrogation(0));
    QTRY_VERIFY(peer->bytesAvailable() > 0);
    request = peer->readAll();
    QVERIFY(request.contains("CSWI1$BR$brcb01$GI"));
    peer->write(response(9, 0xA5, QByteArray::fromHex("8100")));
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

QTEST_GUILESS_MAIN(Iec61850ClientControllerTest)
#include "tstiec61850clientcontroller.moc"
