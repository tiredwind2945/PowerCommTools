#include <QtTest>

#include "iec61850servercontroller.h"

#include <powercomm/iec61850/iec61850client.h>

#include <QFile>
#include <QHostAddress>
#include <QSettings>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTemporaryDir>

using PowerComm::Iec61850::Iec61850Client;

class Iec61850ServerReportIntegrationTest : public QObject
{
    Q_OBJECT
private slots:
    void observesReportSubscriptionsAndDisconnect();
};

namespace {

const QByteArray reportScd = R"(<SCL xmlns="http://www.iec.ch/61850/2003/SCL">
<IED name="IED1"><AccessPoint name="S1"><Server>
<LDevice inst="LD0" ldName="FUNCTIONAL_LD">
  <LN0 lnClass="LLN0" inst="" lnType="ln0">
    <DataSet name="ds"><FCDA ldInst="LD0" lnClass="LLN0" doName="Mod" daName="stVal" fc="ST"/></DataSet>
    <ReportControl name="urcb" buffered="0" datSet="ds" confRev="1" bufTime="0" intgPd="10000">
      <TrgOps dchg="1" gi="1"/>
      <OptFields seqNum="1" timeStamp="1" reasonCode="1" dataSet="1" dataRef="1" configRef="1"/>
      <RptEnabled max="1"/>
    </ReportControl>
  </LN0>
</LDevice></Server></AccessPoint></IED>
<DataTypeTemplates>
  <LNodeType id="ln0" lnClass="LLN0"><DO name="Mod" type="dot"/></LNodeType>
  <DOType id="dot" cdc="SPS"><DA name="stVal" bType="BOOLEAN" fc="ST" dchg="1"/></DOType>
</DataTypeTemplates></SCL>)";

int rowForAssociation(QAbstractItemModel *model, int role, const QString &association)
{
    for (int row = 0; row < model->rowCount(); ++row) {
        if (model->data(model->index(row, 0), role).toString() == association)
            return row;
    }
    return -1;
}

} // namespace

void Iec61850ServerReportIntegrationTest::observesReportSubscriptionsAndDisconnect()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTests"));
    QCoreApplication::setApplicationName(QStringLiteral("Iec61850ServerReportIntegration"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, directory.path());

    const QString path = directory.filePath(QStringLiteral("reports.scd"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(reportScd), reportScd.size());
    file.close();

    Iec61850ServerController server;
    server.openModel(QUrl::fromLocalFile(path));
    QTRY_VERIFY_WITH_TIMEOUT(!server.loading(), 5000);
    QVERIFY2(server.hasModel(), qPrintable(server.errorText()));

    QTcpServer portProbe;
    QVERIFY(portProbe.listen(QHostAddress::LocalHost, 0));
    const quint16 port = portProbe.serverPort();
    portProbe.close();
    QVERIFY2(server.start(QStringLiteral("127.0.0.1"), QString::number(port)),
             qPrintable(server.errorText()));
    QTRY_VERIFY_WITH_TIMEOUT(server.running(), 5000);

    QAbstractItemModel *model = server.reportStateModel();
    const auto roles = model->roleNames();
    const int associationRole = roles.key("associationId", -1);
    const int referenceRole = roles.key("reportReference", -1);
    const int knownRole = roles.key("stateKnown", -1);
    const int enabledRole = roles.key("reportEnabled", -1);
    QVERIFY(associationRole >= 0 && referenceRole >= 0 && knownRole >= 0 && enabledRole >= 0);

    Iec61850Client first;
    first.connectTo(QStringLiteral("127.0.0.1"), port);
    QTRY_VERIFY_WITH_TIMEOUT(first.isAssociated(), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(model->rowCount(), 1, 5000);
    const QString firstAssociation = model->data(model->index(0, 0), associationRole).toString();
    QVERIFY(!firstAssociation.isEmpty());
    QVERIFY(!model->data(model->index(0, 0), knownRole).toBool());

    Iec61850Client second;
    second.connectTo(QStringLiteral("127.0.0.1"), port);
    QTRY_VERIFY_WITH_TIMEOUT(second.isAssociated(), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(model->rowCount(), 2, 5000);
    const int firstRow = rowForAssociation(model, associationRole, firstAssociation);
    QVERIFY(firstRow >= 0);
    const QString secondAssociation = model->data(model->index(1 - firstRow, 0), associationRole).toString();
    QVERIFY(!secondAssociation.isEmpty());
    QVERIFY(secondAssociation != firstAssociation);

    QSignalSpy completed(&first, &Iec61850Client::reportControlFinished);
    const QString domain = QStringLiteral("FUNCTIONAL_LD");
    const QString rcb = QStringLiteral("LLN0$RP$urcb");
    const QString fullReference = domain + QLatin1Char('/') + rcb;
    auto rowData = [&](const QString &association, int role) -> QVariant {
        const int row = rowForAssociation(model, associationRole, association);
        return row < 0 ? QVariant() : model->data(model->index(row, 0), role);
    };

    QVERIFY(first.setReportEnabled(domain, rcb, true));
    QTRY_COMPARE_WITH_TIMEOUT(completed.count(), 1, 5000);
    QVERIFY(!qvariant_cast<PowerComm::Error>(completed.takeFirst().at(3)));
    QTRY_VERIFY_WITH_TIMEOUT(rowData(firstAssociation, knownRole).toBool(), 5000);
    QCOMPARE(rowData(firstAssociation, referenceRole).toString(), fullReference);
    QVERIFY(rowData(firstAssociation, enabledRole).toBool());
    QVERIFY(!rowData(secondAssociation, knownRole).toBool());

    QVERIFY(first.setReportEnabled(domain, rcb, false));
    QTRY_COMPARE_WITH_TIMEOUT(completed.count(), 1, 5000);
    QVERIFY(!qvariant_cast<PowerComm::Error>(completed.takeFirst().at(3)));
    QTRY_VERIFY_WITH_TIMEOUT(!rowData(firstAssociation, enabledRole).toBool(), 5000);
    QVERIFY(rowData(firstAssociation, knownRole).toBool());
    QVERIFY(!rowData(secondAssociation, knownRole).toBool());

    QVERIFY(first.setReportEnabled(domain, rcb, true));
    QTRY_COMPARE_WITH_TIMEOUT(completed.count(), 1, 5000);
    QVERIFY(!qvariant_cast<PowerComm::Error>(completed.takeFirst().at(3)));
    QTRY_VERIFY_WITH_TIMEOUT(rowData(firstAssociation, enabledRole).toBool(), 5000);
    first.disconnect();
    QTRY_COMPARE_WITH_TIMEOUT(model->rowCount(), 1, 5000);
    QCOMPARE(rowForAssociation(model, associationRole, firstAssociation), -1);
    QCOMPARE(rowForAssociation(model, associationRole, secondAssociation), 0);
    QVERIFY(!rowData(secondAssociation, knownRole).toBool());

    second.disconnect();
    QTRY_COMPARE_WITH_TIMEOUT(model->rowCount(), 0, 5000);
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.running() && !server.busy(), 5000);
}

QTEST_GUILESS_MAIN(Iec61850ServerReportIntegrationTest)
#include "tstiec61850serverreportintegration.moc"
