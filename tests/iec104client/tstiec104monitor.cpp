#include "iec104clientcontroller.h"
#include "iec104servercontroller.h"
#include "iec104logrecords.h"

#include <powercomm/iec104/iec104monitor.h>

#include <QCoreApplication>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QTcpServer>
#include <QThread>
#include <QtTest>

using namespace PowerComm::Iec104;

namespace {
FrameObservation observation(const QByteArray &raw, bool sent = false)
{
    FrameObservation value;
    value.rawBytes = raw;
    value.sent = sent;
    value.sessionId = 7;
    value.endpoint = QStringLiteral("127.0.0.1:30007");
    value.observedAtUtc = QDateTime::fromString(QStringLiteral("2026-10-02T03:04:05.006Z"), Qt::ISODateWithMs);
    value.monotonicTimestampUs = 1000000;
    value.description = describeFrame(raw);
    return value;
}

void configureLog(CommunicationLogController *log)
{
    log->setBufferingLimits(1000, 1000, 1);
}
}

class Iec104MonitorTest : public QObject
{
    Q_OBJECT
private slots:
    void init() { QSettings().clear(); }
    void preservesCoreFieldsAndBytes_data();
    void preservesCoreFieldsAndBytes();
    void ignoresLegacyDuplicateStreams();
    void clientStatisticsNotifyAfterCoreCounterUpdates();
    void queuedDeliveryPreservesProtocolTime();
    void missingUtcKeepsMonotonicProvenance();
    void decoderDiagnosticsAreNavigableAnomalies();
    void serverLifecycleUsesTypedIdentityOnce();
    void listenerStopClosesOnlyRemainingSessions();
    void exactExchangeIdentityConnectsRequestsAndResponses();
    void loopbackCapturesParsedProtocolFrames();
};

void Iec104MonitorTest::preservesCoreFieldsAndBytes_data()
{
    QTest::addColumn<QByteArray>("raw");
    QTest::addColumn<QString>("state");
    QTest::addColumn<QString>("function");
    QTest::newRow("process-data") << QByteArray::fromHex("680e0000000001010300010001000001")
        << QStringLiteral("parsed") << QStringLiteral("I/TI1");
    QTest::newRow("supervisory") << QByteArray::fromHex("680401000600")
        << QStringLiteral("parsed") << QStringLiteral("S");
    QTest::newRow("start-data-transfer") << QByteArray::fromHex("68040b000000")
        << QStringLiteral("parsed") << QStringLiteral("U/STARTDT_CON");
    QTest::newRow("unsupported-payload") << QByteArray::fromHex("680e000000007f010300010001000001")
        << QStringLiteral("notParsed") << QStringLiteral("I/TI127");
    QTest::newRow("missing-data-value") << QByteArray::fromHex("680d00000000010103000100010000")
        << QStringLiteral("error") << QStringLiteral("I/TI1");
    QTest::newRow("invalid-length") << QByteArray::fromHex("68040b0000")
        << QStringLiteral("error") << QStringLiteral("unknown");
}

void Iec104MonitorTest::preservesCoreFieldsAndBytes()
{
    QFETCH(QByteArray, raw);
    QFETCH(QString, state);
    QFETCH(QString, function);
    const auto source = observation(raw, true);
    const auto record = Iec104Shared::makeObservedFrameRecord(
        Iec104Shared::LogEndpoint::server(QStringLiteral("7"), source.endpoint), source);
    QCOMPARE(record.rawBytes, raw);
    QCOMPARE(record.originalByteCount, raw.size());
    QCOMPARE(record.direction, QStringLiteral("TX"));
    QCOMPARE(record.parseState, state);
    QCOMPARE(record.functionKey, function);
    QCOMPARE(record.observedAtUtc, source.observedAtUtc);
    QCOMPARE(record.monotonicOffsetUs, source.monotonicTimestampUs);
    QCOMPARE(record.timestampSource, QStringLiteral("protocol-callback"));
    QCOMPARE(record.monotonicClock, QStringLiteral("process-steady-clock"));
    QCOMPARE(record.monotonicSource, QStringLiteral("protocol-callback"));
    QCOMPARE(record.fields.size(), source.description.fields.size());
    for (int i = 0; i < record.fields.size(); ++i) {
        QCOMPARE(record.fields.at(i).name, source.description.fields.at(i).name);
        QCOMPARE(record.fields.at(i).value, source.description.fields.at(i).value);
        QCOMPARE(record.fields.at(i).byteOffset, source.description.fields.at(i).byteOffset);
        QCOMPARE(record.fields.at(i).byteLength, source.description.fields.at(i).byteLength);
    }
    QCOMPARE(record.parseError.isEmpty(), state != QStringLiteral("error"));
    if (state == QStringLiteral("notParsed"))
        QVERIFY(!record.metadata.value(QStringLiteral("parseNote")).toString().isEmpty());
    if (state == QStringLiteral("parsed") && function == QStringLiteral("I/TI1")) {
        QVERIFY(record.summary.contains(QStringLiteral("TI=1")));
        QVERIFY(record.summary.contains(QStringLiteral("COT=3")));
        QVERIFY(record.summary.contains(QStringLiteral("CA=1")));
        QVERIFY(record.summary.contains(QStringLiteral("IOA=")));
        QVERIFY(!record.fields.isEmpty());
    }
    // APDU observation has no network/link header; parsing cannot manufacture capture data.
    QCOMPARE(record.captureLinkType, -1);
}

void Iec104MonitorTest::ignoresLegacyDuplicateStreams()
{
    Iec104ClientController client;
    Iec104ServerController server;
    auto *clientCore = client.findChild<Iec104Client *>();
    auto *serverCore = server.findChild<Iec104Server *>();
    QVERIFY(clientCore);
    QVERIFY(serverCore);
    configureLog(client.logController());
    configureLog(server.logController());
    clientCore->stateChanged(Iec104Client::Connecting);
    client.logController()->clearEvents();
    const auto frame = observation(QByteArray::fromHex("680401000000"));
    ProtocolDiagnostic diagnostic;
    diagnostic.message = QStringLiteral("one typed protocol fact");
    diagnostic.sessionId = frame.sessionId;
    diagnostic.endpoint = frame.endpoint;
    diagnostic.observedAtUtc = frame.observedAtUtc;
    diagnostic.monotonicTimestampUs = frame.monotonicTimestampUs;
    clientCore->frameObservedDetailed(frame);
    clientCore->frameReceived(frame.rawBytes);
    clientCore->diagnosticOccurred(diagnostic);
    clientCore->eventOccurred(diagnostic.message);
    serverCore->frameObservedDetailed(frame);
    serverCore->frameObserved(frame.sessionId, frame.endpoint, frame.rawBytes, false);
    serverCore->frameReceived(frame.rawBytes);
    serverCore->diagnosticOccurred(diagnostic);
    serverCore->eventOccurred(diagnostic.message);
    for (auto *log : {client.logController(), server.logController()}) {
        QTRY_COMPARE(log->frameTotalCount(), 1);
        QTRY_COMPARE(log->eventTotalCount(), 1);
        const auto event = log->eventModelObject()->visibleRecords().first();
        QCOMPARE(event.summary, diagnostic.message);
        QCOMPARE(event.remoteEndpoint, frame.endpoint);
        QCOMPARE(event.observedAtUtc, diagnostic.observedAtUtc);
        QCOMPARE(event.monotonicOffsetUs, diagnostic.monotonicTimestampUs);
        QCOMPARE(event.timestampSource, QStringLiteral("core-diagnostic"));
    }
    QCOMPARE(client.logController()->frameModelObject()->visibleRecords().first().sessionId, QStringLiteral("1"));
    QCOMPARE(server.logController()->frameModelObject()->visibleRecords().first().sessionId, QStringLiteral("7"));
}

void Iec104MonitorTest::clientStatisticsNotifyAfterCoreCounterUpdates()
{
    Iec104ClientController client;
    auto *core = client.findChild<Iec104Client *>();
    QVERIFY(core);
    quint32 observedRx = 0;
    quint32 observedTx = 0;
    connect(&client, &Iec104ClientController::statisticsChanged, &client, [&] {
        observedRx = client.receiveCount();
        observedTx = client.sendCount();
    });
    auto frame = observation(QByteArray::fromHex("680401000000"));
    core->frameObservedDetailed(frame);
    QVERIFY(QMetaObject::invokeMethod(core, "onFrameReceived", Qt::DirectConnection,
                                     Q_ARG(QByteArray, frame.rawBytes)));
    QCOMPARE(observedRx, quint32(1));
    frame.sent = true;
    core->frameObservedDetailed(frame);
    QVERIFY(QMetaObject::invokeMethod(core, "onFrameSent", Qt::DirectConnection,
                                     Q_ARG(QByteArray, frame.rawBytes)));
    QCOMPARE(observedTx, quint32(1));
    QTRY_COMPARE(client.logController()->frameTotalCount(), 2);
}

void Iec104MonitorTest::queuedDeliveryPreservesProtocolTime()
{
    Iec104ClientController client;
    Iec104ServerController server;
    auto *clientCore = client.findChild<Iec104Client *>();
    auto *serverCore = server.findChild<Iec104Server *>();
    QVERIFY(clientCore);
    QVERIFY(serverCore);
    configureLog(client.logController());
    configureLog(server.logController());
    const auto first = observation(QByteArray::fromHex("680401000000"));
    auto second = first;
    second.observedAtUtc = first.observedAtUtc.addMSecs(5);
    second.monotonicTimestampUs += 5432;
    // Simulate a blocked GUI queue; protocol capture time must survive queued delivery.
    QVERIFY(QMetaObject::invokeMethod(clientCore, [=] {
        clientCore->frameObservedDetailed(first);
        clientCore->frameObservedDetailed(second);
    }, Qt::QueuedConnection));
    QVERIFY(QMetaObject::invokeMethod(serverCore, [=] {
        serverCore->frameObservedDetailed(first);
        serverCore->frameObservedDetailed(second);
    }, Qt::QueuedConnection));
    QThread::msleep(60);
    for (auto *log : {client.logController(), server.logController()}) {
        QTRY_COMPARE(log->frameTotalCount(), 2);
        const auto records = log->frameModelObject()->visibleRecords();
        QCOMPARE(records.first().observedAtUtc, first.observedAtUtc);
        QCOMPARE(records.last().observedAtUtc, second.observedAtUtc);
        QCOMPARE(records.first().monotonicOffsetUs, first.monotonicTimestampUs);
        QCOMPARE(records.last().monotonicOffsetUs, second.monotonicTimestampUs);
        log->selectFrameRow(1);
        QCOMPARE(log->selectedFrameIntervalUs(), qint64(5432));
        QCOMPARE(records.first().timestampSource, QStringLiteral("protocol-callback"));
    }
}

void Iec104MonitorTest::missingUtcKeepsMonotonicProvenance()
{
    CommunicationLogController log;
    configureLog(&log);
    auto frame = observation(QByteArray::fromHex("680401000000"));
    frame.observedAtUtc = {};
    const auto endpoint = Iec104Shared::LogEndpoint::server(QStringLiteral("7"));
    log.enqueueFrame(Iec104Shared::makeObservedFrameRecord(endpoint, frame));
    frame.monotonicTimestampUs += 4321;
    log.enqueueFrame(Iec104Shared::makeObservedFrameRecord(endpoint, frame));
    QTRY_COMPARE(log.frameTotalCount(), 2);
    for (const auto &record : log.frameModelObject()->visibleRecords()) {
        QVERIFY(record.observedAtUtc.isValid());
        QCOMPARE(record.monotonicSource, QStringLiteral("protocol-callback"));
        QCOMPARE(record.monotonicClock, QStringLiteral("process-steady-clock"));
    }
    log.selectFrameRow(1);
    QCOMPARE(log.selectedFrameIntervalUs(), qint64(4321));
    ProtocolDiagnostic diagnostic;
    diagnostic.monotonicTimestampUs = 99;
    const auto event = Iec104Shared::makeDiagnosticRecord(endpoint, diagnostic);
    QVERIFY(event.timestampSource.isEmpty());
    QCOMPARE(event.monotonicSource, QStringLiteral("core-diagnostic"));
    QCOMPARE(event.monotonicClock, QStringLiteral("process-steady-clock"));
}

void Iec104MonitorTest::decoderDiagnosticsAreNavigableAnomalies()
{
    Iec104ClientController client;
    auto *core = client.findChild<Iec104Client *>();
    QVERIFY(core);
    auto *log = client.logController();
    configureLog(log);
    core->stateChanged(Iec104Client::Connecting);
    log->clearEvents();
    // Invoke the actual Core decoder with independently specified ASDU bytes.
    const QByteArray wrongAddress = QByteArray::fromHex("01010300020001000001");
    QVERIFY(QMetaObject::invokeMethod(core, "onWorkerAsduReceived", Qt::DirectConnection,
                                     Q_ARG(QByteArray, wrongAddress)));
    const QByteArray missingValue = QByteArray::fromHex("010103000100010000");
    QVERIFY(QMetaObject::invokeMethod(core, "onWorkerAsduReceived", Qt::DirectConnection,
                                     Q_ARG(QByteArray, missingValue)));
    QTRY_COMPARE(log->eventTotalCount(), 2);
    const auto events = log->eventModelObject()->visibleRecords();
    QCOMPARE(events.at(0).severity, QStringLiteral("warning"));
    QCOMPARE(events.at(0).sessionId, QStringLiteral("1"));
    QCOMPARE(events.at(0).metadata.value(QStringLiteral("diagnosticReason")).toInt(), int(DiagnosticReason::CommonAddressMismatch));
    QCOMPARE(events.at(0).metadata.value(QStringLiteral("expectedCommonAddress")).toInt(), 1);
    QCOMPARE(events.at(0).metadata.value(QStringLiteral("actualCommonAddress")).toInt(), 2);
    QCOMPARE(events.at(1).severity, QStringLiteral("error"));
    QCOMPARE(events.at(1).metadata.value(QStringLiteral("diagnosticReason")).toInt(), int(DiagnosticReason::AsduParseFailed));
    QVERIFY(!events.at(1).metadata.value(QStringLiteral("errorSource")).toString().isEmpty());
    QVERIFY(log->selectAdjacentAnomaly(true));
    QCOMPARE(log->selectedEventSummary(), events.first().summary);
    QVERIFY(log->selectAdjacentAnomaly(true));
    QCOMPARE(log->selectedEventSummary(), events.last().summary);
    log->setEventSeverityFilter(QStringLiteral("warning"));
    QCOMPARE(log->eventCount(), 1);
    log->setEventSeverityFilter(QStringLiteral("error"));
    QCOMPARE(log->eventCount(), 1);
}

void Iec104MonitorTest::serverLifecycleUsesTypedIdentityOnce()
{
    Iec104ServerController server;
    auto *core = server.findChild<Iec104Server *>();
    QVERIFY(core);
    auto *log = server.logController();
    configureLog(log);
    ProtocolDiagnostic diagnostic;
    diagnostic.sessionId = 7;
    diagnostic.endpoint = QStringLiteral("127.0.0.1:30007");
    diagnostic.message = QStringLiteral("arbitrary text is not a discriminator");
    core->sessionOpened(7, diagnostic.endpoint);
    diagnostic.reason = DiagnosticReason::SessionOpened;
    core->diagnosticOccurred(diagnostic);
    core->sessionActiveChanged(7, true);
    diagnostic.reason = DiagnosticReason::SessionActiveChanged;
    core->diagnosticOccurred(diagnostic);
    core->sessionClosed(7);
    diagnostic.reason = DiagnosticReason::SessionClosed;
    core->diagnosticOccurred(diagnostic);
    core->eventOccurred(diagnostic.message);
    // The same text with a genuinely separate reason must still be recorded.
    diagnostic.reason = DiagnosticReason::ProtocolEvent;
    core->diagnosticOccurred(diagnostic);
    QTRY_COMPARE(log->eventTotalCount(), 4);
    const auto events = log->eventModelObject()->visibleRecords();
    for (const auto &event : events) {
        QCOMPARE(event.sessionId, QStringLiteral("7"));
        QCOMPARE(event.remoteEndpoint, diagnostic.endpoint);
    }
    QCOMPARE(events.last().summary, diagnostic.message);
}

void Iec104MonitorTest::listenerStopClosesOnlyRemainingSessions()
{
    Iec104ServerController server;
    auto *core = server.findChild<Iec104Server *>();
    QVERIFY(core);
    auto *log = server.logController();
    configureLog(log);
    core->sessionOpened(7, QStringLiteral("peer-7"));
    core->sessionOpened(9, QStringLiteral("peer-9"));
    core->sessionOpened(11, QStringLiteral("peer-11"));
    core->sessionClosed(7);
    core->stopped();
    core->stopped(); // an empty/repeated notification cannot close sessions twice
    QTRY_COMPARE(log->eventTotalCount(), 6);
    QCOMPARE(server.clientCount(), 0);
    for (const auto session : {QStringLiteral("9"), QStringLiteral("11")}) {
        log->setSessionFilter(session);
        QCOMPARE(log->eventCount(), 2);
        const auto last = log->eventModelObject()->visibleRecords().last();
        QCOMPARE(last.remoteEndpoint, QStringLiteral("peer-") + session);
        QCOMPARE(last.metadata.value(QStringLiteral("sessionState")).toString(), QStringLiteral("closed"));
        QCOMPARE(last.metadata.value(QStringLiteral("sessionCloseReason")).toString(), QStringLiteral("listenerStopped"));
    }
    log->setSessionFilter(QStringLiteral("7"));
    QCOMPARE(log->eventCount(), 2);
    const auto last = log->eventModelObject()->visibleRecords().last();
    QCOMPARE(last.remoteEndpoint, QStringLiteral("peer-7"));
    QVERIFY(!last.metadata.contains(QStringLiteral("sessionCloseReason")));
}

void Iec104MonitorTest::exactExchangeIdentityConnectsRequestsAndResponses()
{
    Iec104ClientController client;
    Iec104ServerController server;
    auto *clientCore = client.findChild<Iec104Client *>();
    auto *serverCore = server.findChild<Iec104Server *>();
    QVERIFY(clientCore);
    QVERIFY(serverCore);
    configureLog(client.logController());
    configureLog(server.logController());
    clientCore->stateChanged(Iec104Client::Connecting);
    client.logController()->clearEvents();
    auto request = observation(QByteArray::fromHex("680e000000002d010600010071170080"));
    request.exchangeKind = ExchangeKind::Command;
    request.exchangeId = 71;
    auto response = observation(QByteArray::fromHex("680e000000002d010700010071170080"), true);
    response.exchangeKind = request.exchangeKind;
    response.exchangeId = request.exchangeId;
    auto unrelated = response;
    unrelated.exchangeKind = ExchangeKind::None;
    unrelated.exchangeId = 0;
    ProtocolDiagnostic diagnostic;
    diagnostic.reason = DiagnosticReason::ExchangeStarted;
    diagnostic.message = QStringLiteral("protocol command submitted");
    diagnostic.endpoint = request.endpoint;
    diagnostic.context.insert(QStringLiteral("exchangeKind"), int(request.exchangeKind));
    diagnostic.context.insert(QStringLiteral("exchangeId"), QVariant::fromValue(request.exchangeId));
    diagnostic.context.insert(QStringLiteral("requestFrameHex"), QString::fromLatin1(request.rawBytes.toHex()));
    clientCore->diagnosticOccurred(diagnostic);
    auto clientRequest = request;
    clientRequest.sent = true;
    auto clientResponse = response;
    clientResponse.sent = false;
    clientCore->frameObservedDetailed(clientRequest);
    clientCore->frameObservedDetailed(clientResponse);
    clientCore->frameObservedDetailed(unrelated);

    serverCore->frameObservedDetailed(request);
    ServerCommand command;
    command.sessionId = request.sessionId;
    command.endpoint = request.endpoint;
    command.ioa = 6001;
    command.typeId = 45;
    command.stage = CommandStage::Select;
    command.frame = request.rawBytes;
    command.exchangeId = request.exchangeId;
    serverCore->commandReceivedDetailed(command);
    diagnostic.sessionId = request.sessionId;
    serverCore->diagnosticOccurred(diagnostic); // received callback already records this request
    serverCore->frameObservedDetailed(response);
    serverCore->frameObservedDetailed(unrelated);
    ServerCommandResult result;
    result.sessionId = command.sessionId;
    result.endpoint = command.endpoint;
    result.ioa = command.ioa;
    result.typeId = command.typeId;
    result.stage = command.stage;
    result.accepted = true;
    result.exchangeId = command.exchangeId;
    serverCore->commandCompletedDetailed(result);

    for (auto *log : {client.logController(), server.logController()}) {
        QTRY_COMPARE(log->frameTotalCount(), 3);
        QTRY_VERIFY(log->eventTotalCount() >= 1);
        const auto events = log->eventModelObject()->visibleRecords();
        const auto frames = log->frameModelObject()->visibleRecords();
        const QString correlation = events.first().correlationId;
        QVERIFY(!correlation.isEmpty());
        QCOMPARE(frames.at(0).correlationId, correlation);
        QCOMPARE(frames.at(1).correlationId, correlation);
        QVERIFY(frames.at(2).correlationId.isEmpty());
        for (const auto &event : events) QCOMPARE(event.correlationId, correlation);
        log->selectEventRow(0);
        QVERIFY(log->selectedEventHasRelatedFrames());
        log->setFrameViewScope(QStringLiteral("related"));
        QCOMPARE(log->frameCount(), 2);
    }
    QCOMPARE(server.logController()->eventTotalCount(), 2);
    // Caller/peer monitor identities are deliberately different scopes.
    QVERIFY(client.logController()->selectedEventCorrelationId()
            != server.logController()->selectedEventCorrelationId());

    auto gi = observation(QByteArray::fromHex("680e0000000064010600010000000014"));
    gi.exchangeKind = ExchangeKind::GeneralInterrogation;
    gi.exchangeId = 99;
    serverCore->frameObservedDetailed(gi);
    ServerInterrogationEvent interrogation;
    interrogation.sessionId = gi.sessionId;
    interrogation.endpoint = gi.endpoint;
    interrogation.requestId = 12345; // requestId is not the monitor exchangeId
    interrogation.exchangeId = gi.exchangeId;
    interrogation.requestFrame = gi.rawBytes;
    interrogation.stage = InterrogationStage::Received;
    serverCore->interrogationEvent(interrogation);
    server.logController()->setFrameViewScope(QStringLiteral("all"));
    QTRY_COMPARE(server.logController()->frameTotalCount(), 4);
    QTRY_COMPARE(server.logController()->eventTotalCount(), 3);
    const auto events = server.logController()->eventModelObject()->visibleRecords();
    const auto frames = server.logController()->frameModelObject()->visibleRecords();
    QCOMPARE(events.last().correlationId, frames.last().correlationId);
    QVERIFY(events.last().correlationId.endsWith(QStringLiteral("-GI-99")));
    QVERIFY(events.last().correlationId != events.first().correlationId);
}

void Iec104MonitorTest::loopbackCapturesParsedProtocolFrames()
{
    Iec104ClientController client;
    Iec104ServerController server;
    auto *clientCore = client.findChild<Iec104Client *>();
    auto *serverCore = server.findChild<Iec104Server *>();
    QVERIFY(clientCore);
    QVERIFY(serverCore);
    configureLog(client.logController());
    configureLog(server.logController());
    QTcpServer probe;
    QVERIFY(probe.listen(QHostAddress::LocalHost));
    const quint16 port = probe.serverPort();
    probe.close();
    QTemporaryDir points;
    QVERIFY(points.isValid());
    QFile csv(points.filePath(QStringLiteral("points.csv")));
    QVERIFY(csv.open(QIODevice::WriteOnly));
    const QByteArray content = QByteArrayLiteral("ioa,name,type\n1,breaker,YX\n");
    QCOMPARE(csv.write(content), content.size());
    csv.close();
    QVERIFY(server.importPointTable(QUrl::fromLocalFile(csv.fileName())));
    QTRY_VERIFY(!server.importing());
    QCOMPARE(server.pointCount(), 1);
    QVERIFY(server.applyAdvancedSettings(QStringLiteral("127.0.0.1"), 1).isEmpty());
    QVERIFY(server.start(QString::number(port), QStringLiteral("2")));
    QTRY_VERIFY(server.running());
    clientCore->setAutoReconnect(false);
    clientCore->connectTo(QStringLiteral("127.0.0.1"), port);
    QTRY_VERIFY(clientCore->isConnected());
    QTRY_VERIFY(client.logController()->frameTotalCount() >= 3);
    QTRY_VERIFY(server.logController()->frameTotalCount() >= 3);
    for (auto *log : {client.logController(), server.logController()}) {
        const auto records = log->frameModelObject()->visibleRecords();
        bool hasI = false;
        bool hasU = false;
        for (const auto &record : records) {
            QCOMPARE(record.rawBytes.size(), record.originalByteCount);
            QCOMPARE(quint8(record.rawBytes.at(0)), quint8(0x68));
            QCOMPARE(int(quint8(record.rawBytes.at(1))) + 2, record.rawBytes.size());
            QCOMPARE(record.parseState, QStringLiteral("parsed"));
            QVERIFY(!record.fields.isEmpty());
            QVERIFY(record.observedAtUtc.isValid());
            QVERIFY(record.monotonicOffsetUs >= 0);
            QCOMPARE(record.timestampSource, QStringLiteral("protocol-callback"));
            QCOMPARE(record.monotonicClock, QStringLiteral("process-steady-clock"));
            hasI |= record.functionKey.startsWith(QStringLiteral("I/"));
            hasU |= record.functionKey.startsWith(QStringLiteral("U/"));
        }
        QVERIFY(hasI);
        QVERIFY(hasU);
        QVERIFY(!log->frameCaptureExportAvailable());
    }
    server.stop();
    QTRY_VERIFY(!server.busy());
    const auto closedLocally = [&] {
        for (const auto &event : server.logController()->eventModelObject()->visibleRecords()) {
            if (event.metadata.value(QStringLiteral("sessionCloseReason")).toString() == QStringLiteral("listenerStopped"))
                return !event.sessionId.isEmpty() && !event.remoteEndpoint.isEmpty();
        }
        return false;
    };
    QTRY_VERIFY(closedLocally());
    clientCore->disconnect();
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommTests"));
    QCoreApplication::setApplicationName(QStringLiteral("Iec104MonitorTest"));
    QTemporaryDir settings;
    if (!settings.isValid()) return 1;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
    Iec104MonitorTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstiec104monitor.moc"
