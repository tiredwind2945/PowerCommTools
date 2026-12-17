#include <QtTest>

#include "iec61850servercontroller.h"
#include "iec61850clientcontroller.h"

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
    void indexedEngineeringReportsReceiveOnTheirOwnInstance();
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

void Iec61850ServerReportIntegrationTest::indexedEngineeringReportsReceiveOnTheirOwnInstance()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTests"));
    QCoreApplication::setApplicationName(QStringLiteral("Iec61850IndexedReports"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, directory.path());
    const auto writeModel = [&directory](const QString &name, const QByteArray &xml) {
        QFile file(directory.filePath(name));
        if (!file.open(QIODevice::WriteOnly) || file.write(xml) != xml.size())
            return QUrl{};
        return QUrl::fromLocalFile(file.fileName());
    };
    QByteArray model = reportScd;
    model.replace("name=\"urcb\"", "name=\"urcb\" rptID=\"shared-rptid\" indexed=\"true\"");
    model.replace("max=\"1\"", "max=\"2\"");
    QByteArray engineering = model;
    engineering.replace("</LN0>",
        "<ReportControl name=\"missing\" datSet=\"ds\" indexed=\"false\"/></LN0>");
    const QUrl local = writeModel(QStringLiteral("engineering.scd"), engineering);
    QVERIFY(local.isValid());
    QByteArray online = model;
    online.replace("</LN0>",
        "<ReportControl name=\"extra\" datSet=\"ds\"/><ReportControl name=\"urcb03\" datSet=\"ds\"/></LN0>");
    const QUrl serverModel = writeModel(QStringLiteral("online.scd"), online);
    QVERIFY(serverModel.isValid());

    Iec61850ServerController server;
    server.openModel(serverModel);
    QTRY_VERIFY_WITH_TIMEOUT(!server.loading(), 5000);
    QVERIFY2(server.hasModel(), qPrintable(server.errorText()));
    QTcpServer portProbe;
    QVERIFY(portProbe.listen(QHostAddress::LocalHost, 0));
    const QString port = QString::number(portProbe.serverPort());
    portProbe.close();
    const QString loopback = QStringLiteral("127.0.0.1");
    QVERIFY2(server.start(loopback, port), qPrintable(server.errorText()));
    QTRY_VERIFY_WITH_TIMEOUT(server.running(), 5000);

    Iec61850ClientController client;
    client.setAutoRefresh(false);
    client.openModel(local);
    QTRY_VERIFY_WITH_TIMEOUT(!client.loading(), 5000);
    QVERIFY2(client.hasModel(), qPrintable(client.errorText()));
    QCOMPARE(client.reportCount(), 2);
    QVERIFY(client.connectToIed(loopback, port));
    QTRY_VERIFY_WITH_TIMEOUT(client.connected() && !client.busy(), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(client.reportCount(), 5, 5000);
    auto *reports = client.reportModel();
    const auto roles = reports->roleNames();
    const auto lookup = [reports, roles](const QString &name) {
        for (int i = 0; i < reports->rowCount(); ++i) {
            if (reports->index(i, 0).data(roles.key("rcb")).toString()
                    == QStringLiteral("FUNCTIONAL_LD/LLN0.RP.") + name)
                return i;
        }
        return -1;
    };
    const int first = lookup(QStringLiteral("urcb01"));
    const int second = lookup(QStringLiteral("urcb02"));
    const int third = lookup(QStringLiteral("urcb03"));
    const int extra = lookup(QStringLiteral("extra"));
    const int missing = lookup(QStringLiteral("missing"));
    QVERIFY(first >= 0 && second >= 0 && third >= 0 && extra >= 0 && missing >= 0);
    QCOMPARE(client.controllableVisibleReportCount(), 2);
    client.selectVisibleReports(true);
    QCOMPARE(client.selectedReportCount(), 2);
    client.selectVisibleReports(false);
    QVERIFY(!client.setReportEnabled(third, true));
    QVERIFY(!client.setReportEnabled(extra, true));
    QVERIFY(!client.setReportEnabled(missing, true));
    QCOMPARE(reports->index(first, 0).data(roles.key("dataset")).toString(), QStringLiteral("ds"));
    QVERIFY(client.setReportEnabled(second, true));
    QTRY_VERIFY_WITH_TIMEOUT(!client.busy(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(reports->index(second, 0).data(roles.key("subscribed")).toBool(), 5000);
    QVERIFY(!reports->index(first, 0).data(roles.key("subscribed")).toBool());
    QVERIFY(client.triggerGeneralInterrogation(second));
    QTRY_VERIFY_WITH_TIMEOUT(client.reportEntryCount() > 0, 5000);
    const auto *entries = client.reportEntryModel();
    const auto entryRoles = entries->roleNames();
    const auto entry = entries->index(0, 0);
    QVERIFY(entry.data(entryRoles.key("entryReference")).toString()
                .contains(QStringLiteral("LLN0")));
    QCOMPARE(reports->index(first, 0).data(roles.key("updated")).toString(), QStringLiteral("—"));
    QVERIFY(reports->index(second, 0).data(roles.key("updated")).toString() != QStringLiteral("—"));

    client.setAutoRestoreReports(true);
    client.disconnectFromIed();
    QTRY_VERIFY_WITH_TIMEOUT(!client.connected(), 5000);
    QVERIFY(client.connectToIed(loopback, port));
    QTRY_VERIFY_WITH_TIMEOUT(client.connected() && !client.busy(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(reports->index(lookup(QStringLiteral("urcb02")), 0)
                                 .data(roles.key("subscribed")).toBool(), 5000);
    QVERIFY(!reports->index(lookup(QStringLiteral("urcb01")), 0).data(roles.key("subscribed")).toBool());
    // Let the simulator observe and retire the association before stopping its listener.
    client.disconnectFromIed();
    QTRY_VERIFY_WITH_TIMEOUT(!client.connected(), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(server.reportStateModel()->rowCount(), 0, 5000);
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.running() && !server.busy(), 5000);
}

QTEST_GUILESS_MAIN(Iec61850ServerReportIntegrationTest)
#include "tstiec61850serverreportintegration.moc"
