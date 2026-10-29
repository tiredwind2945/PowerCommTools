#include "communicationlogreader.h"

#include "communicationlogexporter.h"
#include "communicationlogjson.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QtTest>

#include <limits>

namespace {
CommunicationEventRecord eventRecord(quint64 sequence = std::numeric_limits<quint64>::max())
{
    CommunicationEventRecord record;
    record.sequence = sequence;
    record.observedAtUtc = QDateTime::fromString(QStringLiteral("2026-10-26T01:02:03.456Z"), Qt::ISODateWithMs);
    record.monotonicOffsetUs = std::numeric_limits<qint64>::max();
    record.timestampSource = QStringLiteral("protocol-callback");
    record.monotonicSource = QStringLiteral("worker-capture");
    record.monotonicClock = QStringLiteral("process-steady-clock");
    record.protocol = QStringLiteral("IEC104");
    record.channelId = QStringLiteral("client");
    record.sessionId = QStringLiteral("session-7");
    record.localEndpoint = QStringLiteral("192.0.2.1:10000");
    record.remoteEndpoint = QStringLiteral("192.0.2.2:2404");
    record.severity = QStringLiteral("warning");
    record.categoryKey = QStringLiteral("diagnostic");
    record.categoryLabel = QStringLiteral("诊断");
    record.summary = QStringLiteral("Request timed out");
    record.detail = QStringLiteral("仅有协议回调证据\n保留原始说明");
    record.sourceText = QStringLiteral("Core worker");
    record.correlationId = QStringLiteral("request-9007199254740995");
    record.relatedFrameIds = {9007199254740995ULL, 12};
    record.metadata = {{QStringLiteral("requestId"), QStringLiteral("18446744073709551615")},
                       {QStringLiteral("nested"), QVariantMap{{QStringLiteral("ok"), false}}}};
    return record;
}

ProtocolFrameRecord frameRecord(quint64 sequence = 9007199254740995ULL)
{
    ProtocolFrameRecord record;
    record.sequence = sequence;
    record.observedAtUtc = QDateTime::fromString(QStringLiteral("2026-10-26T01:02:03.450Z"), Qt::ISODateWithMs);
    record.monotonicOffsetUs = 9007199254740997LL;
    record.timestampSource = QStringLiteral("protocol-callback");
    record.monotonicSource = QStringLiteral("worker-capture");
    record.monotonicClock = QStringLiteral("process-steady-clock");
    record.protocol = QStringLiteral("IEC104");
    record.channelId = QStringLiteral("client");
    record.sessionId = QStringLiteral("session-7");
    record.localEndpoint = QStringLiteral("192.0.2.1:10000");
    record.remoteEndpoint = QStringLiteral("192.0.2.2:2404");
    record.direction = QStringLiteral("RX");
    record.layerKey = QStringLiteral("apdu");
    record.layerLabel = QStringLiteral("APDU");
    record.functionKey = QStringLiteral("u-format");
    record.functionLabel = QStringLiteral("U");
    record.summary = QStringLiteral("STARTDT_ACT");
    record.rawBytes = QByteArray::fromHex("680407000000");
    record.originalByteCount = record.rawBytes.size();
    record.correlationId = QStringLiteral("request-9007199254740995");
    record.parseState = QStringLiteral("parsed");
    record.parseError = QStringLiteral("原始解析说明");
    record.fields.append({QStringLiteral("APCI.Function"), QStringLiteral("STARTDT_ACT"),
                          QStringLiteral("启动"), 1, 2, 1, true});
    record.fields.append({QStringLiteral("inferred"), QStringLiteral("42"), {}, 2, -1, 0, false});
    record.metadata = {{QStringLiteral("exchangeId"), QStringLiteral("18446744073709551615")},
                       {QStringLiteral("bytesEvidence"), QVariantList{1, QStringLiteral("two"), true}}};
    return record;
}

QJsonObject snapshotJson()
{
    return {{QStringLiteral("schema"), QStringLiteral("powercomm.communication-log")},
            {QStringLiteral("version"), 2}, {QStringLiteral("kind"), QStringLiteral("snapshot")},
            {QStringLiteral("context"), QJsonObject{{QStringLiteral("scope"), QStringLiteral("filtered-visible-records")},
                {QStringLiteral("completeness"), QStringLiteral("retained records only")}}},
            {QStringLiteral("events"), QJsonArray{CommunicationLogJson::eventJson(eventRecord())}},
            {QStringLiteral("frames"), QJsonArray{CommunicationLogJson::frameJson(frameRecord())}}};
}

QString writeFile(const QTemporaryDir &directory, const QString &name, const QByteArray &bytes)
{
    const QString path = directory.filePath(name);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size())
        return {};
    return path;
}

QJsonObject sessionJson(int parts, int lines, qint64 bytes)
{
    return {{QStringLiteral("format"), QStringLiteral("powercomm.communication-log.recording")},
            {QStringLiteral("version"), 1}, {QStringLiteral("protocol"), QStringLiteral("IEC104")},
            {QStringLiteral("directory"), QStringLiteral("/original-computer/moved-recording")},
            {QStringLiteral("startedAtUtc"), QStringLiteral("2026-10-26T01:00:00.000Z")},
            {QStringLiteral("finishedAtUtc"), QStringLiteral("2026-10-26T02:00:00.000Z")},
            {QStringLiteral("finished"), true}, {QStringLiteral("error"), QStringLiteral("Disk full")},
            {QStringLiteral("parts"), parts}, {QStringLiteral("lines"), lines},
            {QStringLiteral("bytes"), bytes}, {QStringLiteral("dropped"), 3},
            {QStringLiteral("summary"), QStringLiteral("Stopped with 3 dropped records")}};
}

void checkFailure(const CommunicationLogReader::Result &result)
{
    QVERIFY(!result);
    QVERIFY(!result.error.isEmpty());
    QVERIFY(result.snapshot.events.isEmpty());
    QVERIFY(result.snapshot.frames.isEmpty());
    QVERIFY(result.snapshot.context.isEmpty());
    QVERIFY(result.recordingSummary.isEmpty());
}
}

class CommunicationLogReaderTest : public QObject
{
    Q_OBJECT
private slots:
    void keepsReadEvidenceStableWhileSourceIsReplaced();
    void readsExporterFilesWithoutLosingEvidence_data();
    void readsExporterFilesWithoutLosingEvidence();
    void readsMixedJsonlAndKeepsUnknownTimeAndPartialBytes();
    void readsMovedRecordingPartsInNumericOrderAndKeepsLossSummary();
    void readsLegacyAndUnfinishedRecordingSummaries();
    void rejectsMalformedSnapshots_data();
    void rejectsMalformedSnapshots();
    void rejectsTruncatedOrInvalidJsonl_data();
    void rejectsTruncatedOrInvalidJsonl();
    void rejectsMissingDuplicateOrInconsistentRecordingParts_data();
    void rejectsMissingDuplicateOrInconsistentRecordingParts();
    void enforcesInputRecordLineAndPartLimits();
    void readsBoundedJsonlPagesAndRejectsInvalidBoundaries();
    void handlesEmptyDocumentsAndMissingFiles();
};

void CommunicationLogReaderTest::readsBoundedJsonlPagesAndRejectsInvalidBoundaries()
{
    QTemporaryDir directory;
    const auto first = CommunicationLogJson::line(eventRecord(1));
    const auto second = CommunicationLogJson::line(eventRecord(2));
    const auto third = CommunicationLogJson::line(eventRecord(3));
    const auto path = writeFile(directory, QStringLiteral("part-0001.jsonl"), first + second + third);
    CommunicationLogReader::Limits limits;
    limits.maximumRecords = 2;
    limits.maximumInputBytes = first.size() + second.size() + 1;
    auto page = CommunicationLogReader::readPartPage(path, 0, limits);
    QVERIFY2(page, qPrintable(page.error));
    QCOMPARE(page.snapshot.events.size(), 2);
    QCOMPARE(page.pageNext, qint64(first.size() + second.size()));
    QCOMPARE(page.snapshot.context.value(QStringLiteral("pageEndByte")).toString(), QString::number(page.pageNext));
    auto last = CommunicationLogReader::readPartPage(path, page.pageNext, limits);
    QVERIFY2(last, qPrintable(last.error));
    QCOMPARE(last.snapshot.events.size(), 1);
    QCOMPARE(last.snapshot.events.first().sequence, quint64(3));
    QCOMPARE(last.pageNext, qint64(-1));
    checkFailure(CommunicationLogReader::readPartPage(path, 1, limits));
    limits.maximumRecords = 1;
    limits.maximumInputBytes = first.size() - 1;
    checkFailure(CommunicationLogReader::readPartPage(path, 0, limits));
    const auto incomplete = writeFile(directory, QStringLiteral("incomplete.jsonl"), first + second.left(second.size() - 1));
    limits.maximumInputBytes = first.size() * 2;
    page = CommunicationLogReader::readPartPage(incomplete, 0, limits);
    QVERIFY(page);
    checkFailure(CommunicationLogReader::readPartPage(incomplete, page.pageNext, limits));
}

void CommunicationLogReaderTest::keepsReadEvidenceStableWhileSourceIsReplaced()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QByteArray original = QJsonDocument(snapshotJson()).toJson();
    const QString path = writeFile(directory, QStringLiteral("snapshot.json"), original);
    QVERIFY(!path.isEmpty());
    const auto frozen = CommunicationLogReader::read(path);
    QVERIFY2(bool(frozen), qPrintable(frozen.error));
    auto updated = snapshotJson();
    updated.insert(QStringLiteral("events"), QJsonArray{});
    const QByteArray replacement = QJsonDocument(updated).toJson();
    QSaveFile writer(path);
    QVERIFY(writer.open(QIODevice::WriteOnly));
    QCOMPARE(writer.write(replacement), replacement.size());
    // 发布后的离线证据只有值，不持有会阻碍原文件更新的读句柄。
    QVERIFY2(writer.commit(), qPrintable(writer.errorString()));
    QCOMPARE(frozen.snapshot.events.size(), 1);
    QCOMPARE(frozen.snapshot.events.first().sequence, eventRecord().sequence);
    QCOMPARE(frozen.snapshot.frames.first().rawBytes, frameRecord().rawBytes);
    const auto current = CommunicationLogReader::read(path);
    QVERIFY2(bool(current), qPrintable(current.error));
    QCOMPARE(current.snapshot.events.size(), 0);
    QCOMPARE(current.snapshot.frames.size(), 1);
    const auto missing = CommunicationLogReader::read(directory.filePath(QStringLiteral("missing.json")));
    QVERIFY(!missing);
    QVERIFY(!missing.error.isEmpty());
}

void CommunicationLogReaderTest::readsExporterFilesWithoutLosingEvidence_data()
{
    QTest::addColumn<QString>("kind");
    for (const auto *kind : {"events", "frames", "snapshot"})
        QTest::newRow(kind) << QString::fromLatin1(kind);
}

void CommunicationLogReaderTest::readsExporterFilesWithoutLosingEvidence()
{
    QFETCH(QString, kind);
    QTemporaryDir directory;
    CommunicationLogSnapshot snapshot;
    snapshot.kind = kind;
    snapshot.context = {{QStringLiteral("scope"), QStringLiteral("all-retained-and-pending-records")},
                        {QStringLiteral("omitted"), QStringLiteral("9007199254740999")}};
    if (kind != QStringLiteral("frames")) snapshot.events.append(eventRecord());
    if (kind != QStringLiteral("events")) snapshot.frames.append(frameRecord());
    const auto path = directory.filePath(QStringLiteral("export.json"));
    QString error;
    QVERIFY2(CommunicationLogExporter::writeSnapshot(snapshot, path, CommunicationLogExporter::Format::Json, &error), qPrintable(error));
    const auto result = CommunicationLogReader::read(path);
    QVERIFY2(result, qPrintable(result.error));
    QCOMPARE(result.sourcePath, path);
    QVERIFY(!result.sourceDescription.isEmpty());
    QCOMPARE(result.snapshot.kind, kind);
    QCOMPARE(result.snapshot.context.value(QStringLiteral("scope")), snapshot.context.value(QStringLiteral("scope")));
    QCOMPARE(result.snapshot.context.value(QStringLiteral("omitted")).toString(), QStringLiteral("9007199254740999"));
    QCOMPARE(result.snapshot.events.size(), snapshot.events.size());
    QCOMPARE(result.snapshot.frames.size(), snapshot.frames.size());
    if (!snapshot.events.isEmpty()) {
        const auto &record = result.snapshot.events.first();
        QCOMPARE(record.sequence, std::numeric_limits<quint64>::max());
        QCOMPARE(record.monotonicOffsetUs, std::numeric_limits<qint64>::max());
        QCOMPARE(record.relatedFrameIds, QVector<quint64>({9007199254740995ULL, 12}));
        QCOMPARE(record.detail, eventRecord().detail);
        QCOMPARE(record.sourceText, eventRecord().sourceText);
        QCOMPARE(record.metadata, eventRecord().metadata);
        QCOMPARE(record.observedAtUtc, eventRecord().observedAtUtc);
        QCOMPARE(record.timestampSource, QStringLiteral("protocol-callback"));
        QCOMPARE(record.monotonicSource, QStringLiteral("worker-capture"));
        QCOMPARE(record.monotonicClock, QStringLiteral("process-steady-clock"));
    }
    if (!snapshot.frames.isEmpty()) {
        const auto &record = result.snapshot.frames.first();
        QCOMPARE(record.sequence, quint64(9007199254740995ULL));
        QCOMPARE(record.rawBytes, QByteArray::fromHex("680407000000"));
        QCOMPARE(record.monotonicOffsetUs, qint64(9007199254740997LL));
        QCOMPARE(record.correlationId, QStringLiteral("request-9007199254740995"));
        QCOMPARE(record.captureLinkType, -1);
        QCOMPARE(record.fields.size(), 2);
        QCOMPARE(record.fields.first().description, QStringLiteral("启动"));
        QCOMPARE(record.fields.first().byteOffset, 2);
        QCOMPARE(record.fields.at(1).byteOffset, -1);
        QVERIFY(!record.fields.at(1).valid);
        QCOMPARE(record.parseError, QStringLiteral("原始解析说明"));
        QCOMPARE(record.metadata, frameRecord().metadata);
        QCOMPARE(record.localEndpoint, QStringLiteral("192.0.2.1:10000"));
        QCOMPARE(record.remoteEndpoint, QStringLiteral("192.0.2.2:2404"));
    }
}

void CommunicationLogReaderTest::readsMixedJsonlAndKeepsUnknownTimeAndPartialBytes()
{
    QTemporaryDir directory;
    auto frame = frameRecord(std::numeric_limits<quint64>::max());
    frame.observedAtUtc = {};
    frame.monotonicOffsetUs = -1;
    frame.timestampSource.clear();
    frame.monotonicSource.clear();
    frame.monotonicClock.clear();
    frame.fullDataAvailable = false;
    frame.originalByteCount = 20;
    frame.rawBytes = QByteArray::fromHex("6804");
    const auto bytes = CommunicationLogJson::line(eventRecord()) + CommunicationLogJson::line(frame);
    const auto result = CommunicationLogReader::read(writeFile(directory, QStringLiteral("part.jsonl"), bytes));
    QVERIFY2(result, qPrintable(result.error));
    QCOMPARE(result.snapshot.events.size(), 1);
    QCOMPARE(result.snapshot.frames.size(), 1);
    const auto &actual = result.snapshot.frames.first();
    QCOMPARE(actual.sequence, std::numeric_limits<quint64>::max());
    QVERIFY(!actual.observedAtUtc.isValid());
    QCOMPARE(actual.monotonicOffsetUs, qint64(-1));
    QVERIFY(actual.timestampSource.isEmpty());
    QVERIFY(actual.monotonicClock.isEmpty());
    QVERIFY(!actual.fullDataAvailable);
    QCOMPARE(actual.originalByteCount, 20);
    QCOMPARE(actual.rawBytes, QByteArray::fromHex("6804"));
    QVERIFY(result.sourceDescription.contains(QStringLiteral("only this file")));
}

void CommunicationLogReaderTest::readsMovedRecordingPartsInNumericOrderAndKeepsLossSummary()
{
    QTemporaryDir directory;
    const auto first = CommunicationLogJson::line(eventRecord(1));
    const auto second = CommunicationLogJson::line(eventRecord(2)) + CommunicationLogJson::line(frameRecord());
    QVERIFY(!writeFile(directory, QStringLiteral("part-0001.jsonl"), first).isEmpty());
    // 用不同位宽证明按编号排序，不能依赖文件名的字典序。
    QVERIFY(!writeFile(directory, QStringLiteral("part-00002.jsonl"), second).isEmpty());
    const auto session = sessionJson(2, 3, first.size() + second.size());
    const auto path = writeFile(directory, QStringLiteral("session.json"), QJsonDocument(session).toJson());
    const auto result = CommunicationLogReader::read(path);
    QVERIFY2(result, qPrintable(result.error));
    QCOMPARE(result.snapshot.events.size(), 2);
    QCOMPARE(result.snapshot.events.at(0).sequence, quint64(1));
    QCOMPARE(result.snapshot.events.at(1).sequence, quint64(2));
    QCOMPARE(result.recordingSummary.value(QStringLiteral("dropped")).toInt(), 3);
    QCOMPARE(result.recordingSummary.value(QStringLiteral("error")).toString(), QStringLiteral("Disk full"));
    QCOMPARE(result.recordingSummary.value(QStringLiteral("directory")).toString(), QStringLiteral("/original-computer/moved-recording"));
    QVERIFY(CommunicationLogReader::read(directory.path()));
}

void CommunicationLogReaderTest::readsLegacyAndUnfinishedRecordingSummaries()
{
    QTemporaryDir directory;
    const auto line = CommunicationLogJson::line(frameRecord());
    QVERIFY(!writeFile(directory, QStringLiteral("part-0001.jsonl"), line).isEmpty());
    auto session = sessionJson(1, 1, line.size());
    session.remove(QStringLiteral("finished"));
    session.remove(QStringLiteral("error"));
    const auto path = writeFile(directory, QStringLiteral("session.json"), QJsonDocument(session).toJson());
    QVERIFY(CommunicationLogReader::read(path));
    for (const auto *key : {"finishedAtUtc", "parts", "lines", "bytes", "dropped", "summary"})
        session.remove(QLatin1String(key));
    session.insert(QStringLiteral("finished"), false);
    QVERIFY(!writeFile(directory, QStringLiteral("session.json"), QJsonDocument(session).toJson()).isEmpty());
    const auto result = CommunicationLogReader::read(path);
    QVERIFY2(result, qPrintable(result.error));
    QVERIFY(result.sourceDescription.contains(QStringLiteral("unfinished")));
    QCOMPARE(result.snapshot.frames.size(), 1);
    QVERIFY(!result.recordingSummary.contains(QStringLiteral("dropped")));
    // 新版录制开始时的摘要保留零计数；尚未停止时这些计数不是完整性承诺。
    for (const auto *key : {"parts", "lines", "bytes", "dropped"})
        session.insert(QLatin1String(key), 0);
    session.insert(QStringLiteral("error"), QString());
    QVERIFY(!writeFile(directory, QStringLiteral("session.json"), QJsonDocument(session).toJson()).isEmpty());
    const auto active = CommunicationLogReader::read(path);
    QVERIFY2(active, qPrintable(active.error));
    QCOMPARE(active.snapshot.frames.size(), 1);
    QCOMPARE(active.recordingSummary.value(QStringLiteral("parts")).toInt(), 0);
}

void CommunicationLogReaderTest::rejectsMalformedSnapshots_data()
{
    QTest::addColumn<QString>("problem");
    for (const auto *problem : {"schema", "version", "kind", "context-type", "events-type", "mixed-kind",
         "missing-field", "metadata-type", "field-type", "frame-number", "frame-fraction", "frame-boolean",
         "numeric-id", "zero-id", "overflow-id", "signed-id", "duplicate-event", "duplicate-frame",
         "related-type", "duplicate-related", "invalid-time", "local-time", "offset-type", "offset-overflow",
         "odd-hex", "invalid-hex", "non-string-hex", "invalid-direction", "empty-full-frame", "short-original"})
        QTest::newRow(problem) << QString::fromLatin1(problem);
}

void CommunicationLogReaderTest::rejectsMalformedSnapshots()
{
    QFETCH(QString, problem);
    QTemporaryDir directory;
    auto document = snapshotJson();
    auto event = document.value(QStringLiteral("events")).toArray().first().toObject();
    auto frame = document.value(QStringLiteral("frames")).toArray().first().toObject();
    if (problem == QStringLiteral("schema")) document.insert(QStringLiteral("schema"), QStringLiteral("unknown"));
    else if (problem == QStringLiteral("version")) document.insert(QStringLiteral("version"), 3);
    else if (problem == QStringLiteral("kind")) document.insert(QStringLiteral("kind"), QStringLiteral("unknown"));
    else if (problem == QStringLiteral("context-type")) document.insert(QStringLiteral("context"), QJsonArray{});
    else if (problem == QStringLiteral("events-type")) document.insert(QStringLiteral("events"), QJsonObject{});
    else if (problem == QStringLiteral("mixed-kind")) document.insert(QStringLiteral("kind"), QStringLiteral("events"));
    else if (problem == QStringLiteral("missing-field")) event.remove(QStringLiteral("timestampSource"));
    else if (problem == QStringLiteral("metadata-type")) event.insert(QStringLiteral("metadata"), QJsonArray{});
    else if (problem == QStringLiteral("field-type")) frame.insert(QStringLiteral("fields"), QJsonArray{42});
    else if (problem == QStringLiteral("frame-number")) frame.insert(QStringLiteral("originalByteCount"), QStringLiteral("6"));
    else if (problem == QStringLiteral("frame-fraction")) frame.insert(QStringLiteral("originalByteCount"), 6.5);
    else if (problem == QStringLiteral("frame-boolean")) frame.insert(QStringLiteral("fullDataAvailable"), 1);
    else if (problem == QStringLiteral("numeric-id")) event.insert(QStringLiteral("sequence"), 123);
    else if (problem == QStringLiteral("zero-id")) event.insert(QStringLiteral("sequence"), QStringLiteral("0"));
    else if (problem == QStringLiteral("overflow-id")) event.insert(QStringLiteral("sequence"), QStringLiteral("18446744073709551616"));
    else if (problem == QStringLiteral("signed-id")) event.insert(QStringLiteral("sequence"), QStringLiteral("+1"));
    else if (problem == QStringLiteral("related-type")) event.insert(QStringLiteral("relatedFrameIds"), QJsonArray{12});
    else if (problem == QStringLiteral("duplicate-related")) event.insert(QStringLiteral("relatedFrameIds"), QJsonArray{QStringLiteral("12"), QStringLiteral("12")});
    else if (problem == QStringLiteral("invalid-time")) frame.insert(QStringLiteral("observedAtUtc"), QStringLiteral("invalid"));
    else if (problem == QStringLiteral("local-time")) frame.insert(QStringLiteral("observedAtUtc"), QStringLiteral("2026-10-26T01:02:03.000"));
    else if (problem == QStringLiteral("offset-type")) frame.insert(QStringLiteral("monotonicOffsetUs"), 1);
    else if (problem == QStringLiteral("offset-overflow")) frame.insert(QStringLiteral("monotonicOffsetUs"), QStringLiteral("9223372036854775808"));
    else if (problem == QStringLiteral("odd-hex")) frame.insert(QStringLiteral("rawHex"), QStringLiteral("680"));
    else if (problem == QStringLiteral("invalid-hex")) frame.insert(QStringLiteral("rawHex"), QStringLiteral("68 XX"));
    else if (problem == QStringLiteral("non-string-hex")) frame.insert(QStringLiteral("rawHex"), 6804);
    else if (problem == QStringLiteral("invalid-direction")) frame.insert(QStringLiteral("direction"), QStringLiteral("LEFT"));
    else if (problem == QStringLiteral("empty-full-frame")) frame.insert(QStringLiteral("rawHex"), QString());
    else if (problem == QStringLiteral("short-original")) frame.insert(QStringLiteral("originalByteCount"), 2);
    if (problem != QStringLiteral("events-type")) {
        QJsonArray events{event};
        if (problem == QStringLiteral("duplicate-event")) events.append(event);
        document.insert(QStringLiteral("events"), events);
    }
    QJsonArray frames{frame};
    if (problem == QStringLiteral("duplicate-frame")) frames.append(frame);
    document.insert(QStringLiteral("frames"), frames);
    checkFailure(CommunicationLogReader::read(writeFile(directory, QStringLiteral("bad.json"), QJsonDocument(document).toJson())));
}

void CommunicationLogReaderTest::rejectsTruncatedOrInvalidJsonl_data()
{
    QTest::addColumn<QByteArray>("tail");
    QTest::newRow("truncated-json") << QByteArray("{\"kind\":\"frame\",\"record\":");
    auto validLine = CommunicationLogJson::line(frameRecord());
    validLine.chop(1);
    QTest::newRow("missing-terminator") << validLine;
    QTest::newRow("bad-kind") << QByteArray("{\"kind\":\"other\",\"record\":{}}\n");
    QTest::newRow("bad-record-type") << QByteArray("{\"kind\":\"frame\",\"record\":[]}\n");
    QTest::newRow("blank-line") << QByteArray("\n");
    QTest::newRow("array-line") << QByteArray("[]\n");
    QTest::newRow("duplicate-sequence") << CommunicationLogJson::line(eventRecord());
}

void CommunicationLogReaderTest::rejectsTruncatedOrInvalidJsonl()
{
    QFETCH(QByteArray, tail);
    QTemporaryDir directory;
    const auto path = writeFile(directory, QStringLiteral("bad.jsonl"), CommunicationLogJson::line(eventRecord()) + tail);
    const auto result = CommunicationLogReader::read(path);
    checkFailure(result);
    QVERIFY(result.error.contains(QStringLiteral(":2:")));
}

void CommunicationLogReaderTest::rejectsMissingDuplicateOrInconsistentRecordingParts_data()
{
    QTest::addColumn<QString>("problem");
    for (const auto *problem : {"gap", "missing-last", "duplicate-number", "invalid-name", "line-count", "byte-count", "part-count", "summary-type", "session-schema", "session-version"})
        QTest::newRow(problem) << QString::fromLatin1(problem);
}

void CommunicationLogReaderTest::rejectsMissingDuplicateOrInconsistentRecordingParts()
{
    QFETCH(QString, problem);
    QTemporaryDir directory;
    const auto first = CommunicationLogJson::line(eventRecord(1));
    const auto second = CommunicationLogJson::line(eventRecord(2));
    QVERIFY(!writeFile(directory, QStringLiteral("part-0001.jsonl"), first).isEmpty());
    if (problem != QStringLiteral("missing-last")) {
        const auto name = problem == QStringLiteral("gap") ? QStringLiteral("part-0003.jsonl")
            : problem == QStringLiteral("duplicate-number") ? QStringLiteral("part-00001.jsonl")
            : problem == QStringLiteral("invalid-name") ? QStringLiteral("part-invalid.jsonl") : QStringLiteral("part-0002.jsonl");
        QVERIFY(!writeFile(directory, name, second).isEmpty());
    }
    auto session = sessionJson(2, 2, first.size() + second.size());
    if (problem == QStringLiteral("line-count")) session.insert(QStringLiteral("lines"), 3);
    if (problem == QStringLiteral("byte-count")) session.insert(QStringLiteral("bytes"), first.size() + second.size() + 1);
    if (problem == QStringLiteral("part-count")) session.insert(QStringLiteral("parts"), 1);
    if (problem == QStringLiteral("summary-type")) session.insert(QStringLiteral("summary"), QJsonArray{});
    if (problem == QStringLiteral("session-schema")) session.insert(QStringLiteral("format"), QStringLiteral("unknown"));
    if (problem == QStringLiteral("session-version")) session.insert(QStringLiteral("version"), 2);
    checkFailure(CommunicationLogReader::read(writeFile(directory, QStringLiteral("session.json"), QJsonDocument(session).toJson())));
}

void CommunicationLogReaderTest::enforcesInputRecordLineAndPartLimits()
{
    QTemporaryDir directory;
    const auto first = CommunicationLogJson::line(eventRecord(1));
    const auto second = CommunicationLogJson::line(frameRecord());
    const auto path = writeFile(directory, QStringLiteral("part.jsonl"), first + second);
    CommunicationLogReader::Limits limits;
    limits.maximumInputBytes = first.size() + second.size();
    limits.maximumLineBytes = qMax(first.size(), second.size());
    limits.maximumRecords = 2;
    QVERIFY(CommunicationLogReader::read(path, limits));
    --limits.maximumInputBytes;
    checkFailure(CommunicationLogReader::read(path, limits));
    ++limits.maximumInputBytes;
    --limits.maximumLineBytes;
    checkFailure(CommunicationLogReader::read(path, limits));
    ++limits.maximumLineBytes;
    limits.maximumRecords = 1;
    checkFailure(CommunicationLogReader::read(path, limits));
    limits.maximumRecords = 2;
    QVERIFY(!writeFile(directory, QStringLiteral("part-0001.jsonl"), first).isEmpty());
    const auto sessionPath = writeFile(directory, QStringLiteral("session.json"), QJsonDocument(sessionJson(1, 1, first.size())).toJson());
    limits.maximumInputBytes = 128 * 1024 * 1024;
    limits.maximumParts = 0;
    checkFailure(CommunicationLogReader::read(sessionPath, limits));
    limits.maximumParts = 1;
    QVERIFY(CommunicationLogReader::read(sessionPath, limits));
    limits.maximumInputBytes = -1;
    checkFailure(CommunicationLogReader::read(sessionPath, limits));
}

void CommunicationLogReaderTest::handlesEmptyDocumentsAndMissingFiles()
{
    QTemporaryDir directory;
    checkFailure(CommunicationLogReader::read(directory.filePath(QStringLiteral("missing.json"))));
    checkFailure(CommunicationLogReader::read(writeFile(directory, QStringLiteral("empty.json"), {})));
    auto document = snapshotJson();
    document.insert(QStringLiteral("events"), QJsonArray{});
    document.insert(QStringLiteral("frames"), QJsonArray{});
    const auto empty = CommunicationLogReader::read(writeFile(directory, QStringLiteral("empty-snapshot.json"), QJsonDocument(document).toJson()));
    QVERIFY2(empty, qPrintable(empty.error));
    QVERIFY(empty.snapshot.events.isEmpty());
    QVERIFY(empty.snapshot.frames.isEmpty());
    const auto sessionPath = writeFile(directory, QStringLiteral("session.json"), QJsonDocument(sessionJson(0, 0, 0)).toJson());
    QVERIFY(CommunicationLogReader::read(sessionPath));
}

QTEST_GUILESS_MAIN(CommunicationLogReaderTest)
#include "tstcommunicationlogreader.moc"
