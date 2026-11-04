#include "applicationlogging.h"
#include "applicationlogservice.h"
#include "communicationlogcontroller.h"
#include "communicationlogreader.h"

#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>
#include <vector>

namespace {

Q_LOGGING_CATEGORY(productCategory, "powercommtools.test")
Q_LOGGING_CATEGORY(packetCategory, "powercomm.comm.packet.104")

QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray{};
}

void writeFile(const QString &path, const QByteArray &contents)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(contents), contents.size());
}

quint16 read16(const QByteArray &data, qsizetype offset)
{
    return quint16(quint8(data.at(offset)))
        | quint16(quint8(data.at(offset + 1))) << 8;
}

quint32 read32(const QByteArray &data, qsizetype offset)
{
    return quint32(read16(data, offset))
        | quint32(read16(data, offset + 2)) << 16;
}

QMap<QString, QByteArray> zipContents(const QString &path)
{
    const QByteArray zip = readFile(path);
    QMap<QString, QByteArray> result;
    qsizetype position = 0;
    while (position + 30 <= zip.size() && read32(zip, position) == 0x04034b50) {
        const quint32 size = read32(zip, position + 18);
        const quint16 nameLength = read16(zip, position + 26);
        const quint16 extraLength = read16(zip, position + 28);
        const qsizetype dataOffset = position + 30 + nameLength + extraLength;
        if (dataOffset > zip.size() || size > quint64(zip.size() - dataOffset))
            return {};
        result.insert(QString::fromUtf8(zip.mid(position + 30, nameLength)), zip.mid(dataOffset, size));
        position = dataOffset + size;
    }
    return result;
}

CommunicationEventRecord diagnosticEvent(const QString &summary)
{
    CommunicationEventRecord event;
    event.protocol = QStringLiteral("IEC104");
    event.channelId = QStringLiteral("client");
    event.sessionId = QStringLiteral("7");
    event.severity = QStringLiteral("warning");
    event.categoryKey = QStringLiteral("connection");
    event.summary = summary;
    event.metadata.insert(QStringLiteral("errorCode"), 12);
    return event;
}

} // namespace

class ApplicationLoggingTest final : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QCoreApplication::setOrganizationName(QStringLiteral("PowerCommTests"));
        QCoreApplication::setApplicationName(QStringLiteral("ApplicationLoggingTest"));
        QStandardPaths::setTestModeEnabled(true);
    }
    void init() { QSettings().clear(); }
    void configuresPlatformCategories();
    void installsWriterAndKeepsPacketsOptIn();
    void appliesEnvironmentOverridesAfterSafeDefaults();
    void prunesByAgeAndCapacityWithoutTouchingUnmanagedFiles();
    void exportsDiagnosticBundleWithoutSettingsOrDocuments();
    void includesUnfilteredPendingSnapshotsAndStoppedRecording();
    void keepsEvidenceWhenSourcesExceedBundleLimit();
    void exportsWhileRecordingAndRejectsRepeatedRequests();
    void stoppingRecordingDuringExportKeepsReadableEvidence();
    void reentrantExportKeepsEachCompletionResult();
    void rejectsInvalidSourcesAndReportsAsyncWriteFailure();
    void rejectsOversizedRecordingWithoutReplacingTarget_data();
    void rejectsOversizedRecordingWithoutReplacingTarget();
    void rejectsUnsafeRecordingSources();
    void exportsReadableRecordingAfterSummaryWriteFailure();
};

void ApplicationLoggingTest::configuresPlatformCategories()
{
    const auto config = PowerCommTools::Logging::createLogManagerConfig();
    QVERIFY(config.contextCategoryPrefixes.contains(QStringLiteral("powercomm.comm")));
    QVERIFY(config.contextCategoryPrefixes.contains(QStringLiteral("powercommtools")));
    QCOMPARE(config.packetCategorySuffixes.value(QStringLiteral("powercomm.comm.packet.104")),
             QStringLiteral("104"));
    QCOMPARE(config.packetCategorySuffixes.value(QStringLiteral("powercomm.comm.packet.mms")),
             QStringLiteral("mms"));
    QVERIFY(config.performanceCategoryPrefixes.contains(
        QStringLiteral("powercomm.performance")));
    QCOMPARE(config.baseDirectory, PowerCommTools::Logging::applicationLogDirectory());
    const auto policies = PowerCommTools::Logging::applicationLogRetentionPolicies();
    QCOMPARE(policies.size(), 3);
    QCOMPARE(policies.at(0).subdirectory, QStringLiteral("system"));
    QCOMPARE(policies.at(0).maxAgeDays, 30);
    QCOMPARE(policies.at(0).maxBytes, 200LL * 1024 * 1024);
    QCOMPARE(policies.at(1).subdirectory, QStringLiteral("communication"));
    QCOMPARE(policies.at(1).maxAgeDays, 7);
    QCOMPARE(policies.at(1).maxBytes, 500LL * 1024 * 1024);
    QCOMPARE(policies.at(2).subdirectory, QStringLiteral("performance"));
    QCOMPARE(policies.at(2).maxAgeDays, 7);
    QCOMPARE(policies.at(2).maxBytes, 200LL * 1024 * 1024);
    QVERIFY(config.releaseFilterRules.contains(
        QStringLiteral("powercomm.comm.packet.*=false")));
    QVERIFY(config.releaseFilterRules.contains(QStringLiteral("*.debug=false")));
}

void ApplicationLoggingTest::prunesByAgeAndCapacityWithoutTouchingUnmanagedFiles()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QDir root(directory.path());
    writeFile(root.filePath("system/20260815.log"), "expired");
    writeFile(root.filePath("system/20260816.log"), "keep");
    writeFile(root.filePath("system/20260913.log"), "1234");
    writeFile(root.filePath("system/20260914.log"), "5678");
    writeFile(root.filePath("system/notes.txt"), "unmanaged");
    writeFile(root.filePath("communication/20260907_104.log"), "expired");
    writeFile(root.filePath("communication/20260908_104.log"), "keep");

    const QVector<PowerCommTools::Logging::LogRetentionPolicy> policies = {
        {QStringLiteral("system"), 30, 9},
        {QStringLiteral("communication"), 7, 100},
    };
    const auto report = PowerCommTools::Logging::pruneApplicationLogs(
        directory.path(), policies, QDate(2026, 9, 14));
    QCOMPARE(report.removedFileCount, 3);
    QVERIFY(report.errors.isEmpty());
    QVERIFY(!QFile::exists(root.filePath("system/20260815.log")));
    QVERIFY(!QFile::exists(root.filePath("system/20260816.log")));
    QVERIFY(QFile::exists(root.filePath("system/20260913.log")));
    QVERIFY(QFile::exists(root.filePath("system/20260914.log")));
    QVERIFY(QFile::exists(root.filePath("system/notes.txt")));
    QVERIFY(!QFile::exists(root.filePath("communication/20260907_104.log")));
    QVERIFY(QFile::exists(root.filePath("communication/20260908_104.log")));
}

void ApplicationLoggingTest::exportsDiagnosticBundleWithoutSettingsOrDocuments()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QDir root(directory.path());
    writeFile(root.filePath("system/20260914.log"), "system event");
    writeFile(root.filePath("communication/20260914_104.log"), "packet event");
    writeFile(root.filePath("settings.ini"), "secret setting");
    writeFile(root.filePath("system/readme.txt"), "not a managed log");

    ApplicationLogService service(directory.path(), nullptr);
    QSignalSpy finishedSpy(&service, &ApplicationLogService::diagnosticBundleFinished);
    const QString bundlePath = root.filePath("diagnostics.zip");
    // 导出在后台执行：调用立即返回，完成后经信号通知，期间 busy 为真。
    QVERIFY2(service.exportDiagnosticBundle(QUrl::fromLocalFile(bundlePath)),
             qPrintable(service.errorString()));
    QVERIFY(service.busy());
    QTRY_COMPARE_WITH_TIMEOUT(finishedSpy.count(), 1, 5000);
    QVERIFY2(finishedSpy.at(0).at(0).toBool(), qPrintable(service.errorString()));
    QVERIFY(!service.busy());
    QVERIFY(service.errorString().isEmpty());
    QVERIFY(!QFile::exists(bundlePath + QStringLiteral(".tmp")));

    const QByteArray bundle = readFile(bundlePath);
    QVERIFY(bundle.startsWith("PK\x03\x04"));
    QVERIFY(bundle.contains("diagnostics.txt"));
    QVERIFY(bundle.contains("logs/system/20260914.log"));
    QVERIFY(bundle.contains("logs/communication/20260914_104.log"));
    QVERIFY(bundle.contains("system event"));
    QVERIFY(bundle.contains("packet event"));
    QVERIFY(!bundle.contains("settings.ini"));
    QVERIFY(!bundle.contains("secret setting"));
    QVERIFY(!bundle.contains("readme.txt"));
    const qsizetype endRecord = bundle.lastIndexOf("PK\x05\x06");
    QVERIFY(endRecord >= 0);
    QCOMPARE(read16(bundle, endRecord + 10), quint16(4));
    const quint32 centralSize = read32(bundle, endRecord + 12);
    const quint32 centralOffset = read32(bundle, endRecord + 16);
    // CRC 与数据必须来自同一份内容：条目校验失败会让诊断包在解压时报损坏。
    const auto crc32 = [](const QByteArray &data) {
        quint32 crc = 0xffffffffU;
        for (unsigned char byte : data) {
            crc ^= byte;
            for (int bit = 0; bit < 8; ++bit)
                crc = (crc >> 1) ^ (0xedb88320U & quint32(-qint32(crc & 1U)));
        }
        return crc ^ 0xffffffffU;
    };
    qsizetype position = centralOffset;
    QStringList archivedNames;
    for (int index = 0; index < 4; ++index) {
        QCOMPARE(read32(bundle, position), quint32(0x02014b50));
        const quint32 centralCrc = read32(bundle, position + 16);
        const quint32 entrySize = read32(bundle, position + 24);
        const quint16 nameLength = read16(bundle, position + 28);
        const quint16 extraLength = read16(bundle, position + 30);
        const quint16 commentLength = read16(bundle, position + 32);
        const quint32 localOffset = read32(bundle, position + 42);
        QCOMPARE(read32(bundle, localOffset), quint32(0x04034b50));
        // 本地头必须与中央目录一致，且 CRC 覆盖的就是写入的数据。
        QCOMPARE(read32(bundle, localOffset + 14), centralCrc);
        QCOMPARE(read32(bundle, localOffset + 18), entrySize);
        const quint16 localNameLength = read16(bundle, localOffset + 26);
        const quint16 localExtraLength = read16(bundle, localOffset + 28);
        const qsizetype dataOffset = localOffset + 30 + localNameLength + localExtraLength;
        QCOMPARE(crc32(bundle.mid(dataOffset, qsizetype(entrySize))), centralCrc);
        archivedNames.append(QString::fromUtf8(bundle.mid(position + 46, nameLength)));
        position += 46 + nameLength + extraLength + commentLength;
    }
    QCOMPARE(position, qsizetype(centralOffset + centralSize));
    QCOMPARE(archivedNames,
             QStringList({QStringLiteral("diagnostics.txt"),
                          QStringLiteral("logs/system/20260914.log"),
                          QStringLiteral("logs/communication/20260914_104.log"),
                          QStringLiteral("manifest.json")}));

    // 非法目标仍在调用线程立即拒绝，不进入后台任务。
    QVERIFY(!service.exportDiagnosticBundle(QUrl()));
    QVERIFY(!service.errorString().isEmpty());
    QVERIFY(!service.busy());
}

void ApplicationLoggingTest::includesUnfilteredPendingSnapshotsAndStoppedRecording()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    auto first = std::make_unique<CommunicationLogController>();
    CommunicationLogController second;
    first->setProtocolDisplayName(QStringLiteral("104 client ../../untrusted"));
    first->setExportDirectory(QUrl::fromLocalFile(directory.path()));
    first->setBufferingLimits(100, 100, 60000);
    first->setPaused(true);
    first->setEventSearchText(QStringLiteral("does not match"));
    QCOMPARE(first->startRecording(), QString());
    QVERIFY(first->enqueueEvent(diagnosticEvent(QStringLiteral("preserved pending evidence"))));
    ProtocolFrameRecord frame;
    frame.protocol = QStringLiteral("IEC104");
    frame.channelId = QStringLiteral("client");
    frame.direction = QStringLiteral("RX");
    frame.layerKey = QStringLiteral("APDU");
    frame.functionKey = QStringLiteral("U");
    frame.rawBytes = QByteArray::fromHex("6804");
    frame.originalByteCount = 6;
    frame.fullDataAvailable = false;
    QVERIFY(first->enqueueFrame(frame));
    first->stopRecording();
    const QString recording = first->recordingDirectory();
    const QString part = QDir(recording).filePath(QStringLiteral("part-0001.jsonl"));
    const QByteArray completePart = readFile(part);
    QVERIFY(completePart.endsWith('\n'));
    QFile append(part);
    QVERIFY(append.open(QIODevice::Append));
    QCOMPARE(append.write("partial-tail"), qint64(12));
    append.close();
    writeFile(QDir(recording).filePath(QStringLiteral("settings.ini")), "must not be bundled");
    const QByteArray originalSession = readFile(QDir(recording).filePath(QStringLiteral("session.json")));
    const auto snapshot = first->diagnosticSnapshot();
    QCOMPARE(snapshot.events.size(), 1);
    QCOMPARE(first->pendingEventCount(), 1);
    QVERIFY(!first->snapshotAvailable());

    ApplicationLogService service(directory.filePath(QStringLiteral("process")), nullptr);
    QSignalSpy completed(&service, &ApplicationLogService::diagnosticBundleFinished);
    const QString target = directory.filePath(QStringLiteral("bundle.zip"));
    QVERIFY(service.exportDiagnosticBundle(QUrl::fromLocalFile(target), {first.get(), first.get(), &second}));
    QVERIFY(first->paused());
    QCOMPARE(first->pendingEventCount(), 1);
    QCOMPARE(first->eventSearchText(), QStringLiteral("does not match"));
    QVERIFY(!first->snapshotAvailable());
    first.reset(); // Workers own immutable values, not the source QObject.
    QTRY_COMPARE_WITH_TIMEOUT(completed.count(), 1, 5000);
    QVERIFY2(completed.first().first().toBool(), qPrintable(service.errorString()));
    const auto entries = zipContents(target);
    const QString prefix = QStringLiteral("communication/001/");
    const auto exported = QJsonDocument::fromJson(entries.value(prefix + QStringLiteral("snapshot.json"))).object();
    QCOMPARE(exported.value(QStringLiteral("schema")).toString(), QStringLiteral("powercomm.communication-log"));
    QCOMPARE(exported.value(QStringLiteral("version")).toInt(), 2);
    QCOMPARE(exported.value(QStringLiteral("events")).toArray().size(), 1);
    QCOMPARE(exported.value(QStringLiteral("frames")).toArray().size(), 1);
    QCOMPARE(exported.value(QStringLiteral("events")).toArray().first().toObject()
                 .value(QStringLiteral("summary")).toString(), QStringLiteral("preserved pending evidence"));
    QCOMPARE(entries.value(prefix + QStringLiteral("recording/session.json")), originalSession);
    QCOMPARE(entries.value(prefix + QStringLiteral("recording/part-0001.jsonl")), completePart);
    QVERIFY(entries.contains(QStringLiteral("communication/002/snapshot.json")));
    QVERIFY(!entries.contains(QStringLiteral("communication/003/snapshot.json")));
    QVERIFY(!readFile(target).contains("must not be bundled"));
    const auto manifest = QJsonDocument::fromJson(entries.value(QStringLiteral("manifest.json"))).object();
    const auto logs = manifest.value(QStringLiteral("communicationLogs")).toArray();
    QCOMPARE(logs.size(), 2);
    QCOMPARE(logs.first().toObject().value(QStringLiteral("snapshot")).toObject()
                 .value(QStringLiteral("truncatedFrames")).toInt(), 1);
    bool reportsTail = false;
    for (const auto &value : manifest.value(QStringLiteral("files")).toArray()) {
        const auto file = value.toObject();
        if (file.value(QStringLiteral("path")).toString().endsWith(QStringLiteral("part-0001.jsonl")))
            reportsTail = file.value(QStringLiteral("omittedBytesAtFreeze")).toString() == QStringLiteral("12");
    }
    QVERIFY(reportsTail);
    const QString offline = directory.filePath(QStringLiteral("offline.json"));
    writeFile(offline, entries.value(prefix + QStringLiteral("snapshot.json")));
    const auto reread = CommunicationLogReader::read(offline);
    QVERIFY2(reread.success, qPrintable(reread.error));
    QCOMPARE(reread.snapshot.events.size(), 1);
    QCOMPARE(reread.snapshot.frames.first().rawBytes, frame.rawBytes);
}

void ApplicationLoggingTest::keepsEvidenceWhenSourcesExceedBundleLimit()
{
    // 连接上限（64）高于诊断包的 16 个来源上限：只有少数连接有记录时导出
    // 必须成功，有记录的来源排在前面，空连接不能挤掉真实证据。
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    std::vector<std::unique_ptr<CommunicationLogController>> controllers;
    controllers.reserve(20);
    for (int index = 0; index < 20; ++index)
        controllers.push_back(std::make_unique<CommunicationLogController>());
    // 4 号与 12 号来源各有一条停在待刷新队列的记录（尚未落表也算证据）。
    for (const int index : {3, 11}) {
        auto &controller = *controllers.at(size_t(index));
        controller.setBufferingLimits(100, 100, 60000);
        controller.setPaused(true);
        QVERIFY(controller.enqueueEvent(diagnosticEvent(
            QStringLiteral("source %1 evidence").arg(index + 1))));
        QCOMPARE(controller.pendingEventCount(), 1);
        QCOMPARE(controller.eventTotalCount(), 0);
    }

    QList<QObject *> sources;
    for (const auto &controller : controllers)
        sources.append(controller.get());
    ApplicationLogService service(directory.filePath(QStringLiteral("process")), nullptr);
    QSignalSpy completed(&service, &ApplicationLogService::diagnosticBundleFinished);
    const QString target = directory.filePath(QStringLiteral("bundle.zip"));
    QVERIFY2(service.exportDiagnosticBundle(QUrl::fromLocalFile(target), sources),
             qPrintable(service.errorString()));
    QTRY_COMPARE_WITH_TIMEOUT(completed.count(), 1, 5000);
    QVERIFY2(completed.first().first().toBool(), qPrintable(service.errorString()));

    const auto entries = zipContents(target);
    const auto manifest = QJsonDocument::fromJson(entries.value(QStringLiteral("manifest.json"))).object();
    const auto limits = manifest.value(QStringLiteral("communicationSources")).toObject();
    QCOMPARE(limits.value(QStringLiteral("limit")).toInt(), 16);
    QCOMPARE(limits.value(QStringLiteral("requested")).toInt(), 20);
    QCOMPARE(limits.value(QStringLiteral("included")).toInt(), 16);
    const auto logs = manifest.value(QStringLiteral("communicationLogs")).toArray();
    QCOMPARE(logs.size(), 16);
    // 有记录的两条来源必须进入包内，且排在空连接之前。
    const QList<int> expectedSources{4, 12};
    for (int index = 0; index < expectedSources.size(); ++index) {
        QCOMPARE(logs.at(index).toObject().value(QStringLiteral("sourceIndex")).toInt(),
                 expectedSources.at(index));
        const QString path = QStringLiteral("communication/%1/snapshot.json")
            .arg(index + 1, 3, 10, QLatin1Char('0'));
        const auto snapshot = QJsonDocument::fromJson(entries.value(path)).object();
        QCOMPARE(snapshot.value(QStringLiteral("events")).toArray().size(), 1);
    }
    // 其余 4 个空连接不占名额，而是记录为未收录。
    const auto skipped = limits.value(QStringLiteral("skipped")).toArray();
    QCOMPARE(skipped.size(), 4);
    QCOMPARE(skipped.first().toObject().value(QStringLiteral("sourceIndex")).toInt(), 17);
    for (const auto &value : skipped)
        QCOMPARE(value.toObject().value(QStringLiteral("reason")).toString(),
                 QStringLiteral("source-limit"));
}

void ApplicationLoggingTest::exportsWhileRecordingAndRejectsRepeatedRequests()
{
    QTemporaryDir directory;
    CommunicationLogController controller;
    controller.setExportDirectory(QUrl::fromLocalFile(directory.path()));
    QCOMPARE(controller.startRecording(), QString());
    QVERIFY(controller.enqueueEvent(diagnosticEvent(QStringLiteral("before export"))));
    QTRY_COMPARE_WITH_TIMEOUT(controller.recordingLineCount(), 1, 5000);
    ApplicationLogService service(directory.filePath(QStringLiteral("process")), nullptr);
    QSignalSpy completed(&service, &ApplicationLogService::diagnosticBundleFinished);
    const QString target = directory.filePath(QStringLiteral("active.zip"));
    QVERIFY(service.exportDiagnosticBundle(QUrl::fromLocalFile(target), {&controller}));
    QVERIFY(service.busy());
    QVERIFY(!service.exportDiagnosticBundle(QUrl::fromLocalFile(target), {&controller}));
    QVERIFY(controller.enqueueEvent(diagnosticEvent(QStringLiteral("after export"))));
    QTRY_COMPARE_WITH_TIMEOUT(completed.count(), 1, 5000);
    QVERIFY2(completed.first().first().toBool(), qPrintable(service.errorString()));
    QVERIFY(controller.recording());
    const auto entries = zipContents(target);
    const auto manifest = QJsonDocument::fromJson(entries.value(QStringLiteral("manifest.json"))).object();
    QVERIFY(manifest.value(QStringLiteral("collectionContinues")).toBool());
    QVERIFY(manifest.value(QStringLiteral("communicationLogs")).toArray().first().toObject()
                .value(QStringLiteral("recording")).toObject().value(QStringLiteral("active")).toBool());
    const auto snapshot = QJsonDocument::fromJson(entries.value(QStringLiteral("communication/001/snapshot.json"))).object();
    QCOMPARE(snapshot.value(QStringLiteral("events")).toArray().size(), 1);
    const QByteArray part = entries.value(QStringLiteral("communication/001/recording/part-0001.jsonl"));
    QVERIFY(part.endsWith('\n'));
    for (const QByteArray &line : part.split('\n')) {
        if (!line.isEmpty()) {
            QJsonParseError error;
            QJsonDocument::fromJson(line, &error);
            QCOMPARE(error.error, QJsonParseError::NoError);
        }
    }
    controller.stopRecording();
}

void ApplicationLoggingTest::rejectsInvalidSourcesAndReportsAsyncWriteFailure()
{
    QTemporaryDir directory;
    ApplicationLogService service(directory.path(), nullptr);
    QSignalSpy completed(&service, &ApplicationLogService::diagnosticBundleFinished);
    QObject invalid;
    const QUrl target = QUrl::fromLocalFile(directory.filePath(QStringLiteral("out.zip")));
    QVERIFY(!service.exportDiagnosticBundle(target, {&invalid}));
    QVERIFY(!service.exportDiagnosticBundle(target, {nullptr}));
    QVERIFY(!service.busy());
    QCOMPARE(completed.count(), 0);
    CommunicationLogController controller;
    const QString blocked = directory.filePath(QStringLiteral("blocked"));
    writeFile(blocked, "a regular file cannot be an output directory");
    QVERIFY(service.exportDiagnosticBundle(QUrl::fromLocalFile(QDir(blocked).filePath(QStringLiteral("out.zip"))), {&controller}));
    QTRY_COMPARE_WITH_TIMEOUT(completed.count(), 1, 5000);
    QVERIFY(!completed.first().first().toBool());
    QVERIFY(!service.errorString().isEmpty());
    QVERIFY(!service.busy());
}

void ApplicationLoggingTest::stoppingRecordingDuringExportKeepsReadableEvidence()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    CommunicationLogController controller;
    controller.setExportDirectory(QUrl::fromLocalFile(directory.path()));
    ApplicationLogService service(directory.filePath(QStringLiteral("process")), nullptr);
    QSignalSpy completed(&service, &ApplicationLogService::diagnosticBundleFinished);
    for (int iteration = 0; iteration < 4; ++iteration) {
        QCOMPARE(controller.startRecording(), QString());
        QVERIFY(controller.enqueueEvent(diagnosticEvent(QStringLiteral("before boundary"))));
        QTRY_COMPARE_WITH_TIMEOUT(controller.recordingLineCount(), 1, 5000);
        const QString target = directory.filePath(QStringLiteral("boundary%1.zip").arg(iteration));
        QVERIFY(service.exportDiagnosticBundle(QUrl::fromLocalFile(target), {&controller}));
        QVERIFY(controller.enqueueEvent(diagnosticEvent(QStringLiteral("while exporting"))));
        controller.stopRecording();
        QTRY_COMPARE_WITH_TIMEOUT(completed.count(), iteration + 1, 5000);
        QVERIFY2(completed.last().first().toBool(), qPrintable(service.errorString()));
        const auto entries = zipContents(target);
        const QString extracted = directory.filePath(QStringLiteral("extracted%1").arg(iteration));
        const QString prefix = QStringLiteral("communication/001/recording/");
        for (auto it = entries.cbegin(); it != entries.cend(); ++it) {
            if (it.key().startsWith(prefix))
                writeFile(QDir(extracted).filePath(it.key().mid(prefix.size())), it.value());
        }
        const auto reread = CommunicationLogReader::read(QDir(extracted).filePath(QStringLiteral("session.json")));
        QVERIFY2(reread.success, qPrintable(reread.error));
        QVERIFY(!reread.snapshot.events.isEmpty());
    }
}

void ApplicationLoggingTest::reentrantExportKeepsEachCompletionResult()
{
    QTemporaryDir directory;
    ApplicationLogService service(directory.path(), nullptr);
    QSignalSpy completed(&service, &ApplicationLogService::diagnosticBundleFinished);
    const QString blocked = directory.filePath(QStringLiteral("blocked"));
    writeFile(blocked, "not a directory");
    bool requestedAgain = false;
    bool acceptedAgain = false;
    connect(&service, &ApplicationLogService::busyChanged, &service, [&] {
        if (!service.busy() && !requestedAgain) {
            requestedAgain = true;
            acceptedAgain = service.exportDiagnosticBundle(
                QUrl::fromLocalFile(QDir(blocked).filePath(QStringLiteral("second.zip"))));
        }
    });
    QVERIFY(service.exportDiagnosticBundle(QUrl::fromLocalFile(directory.filePath(QStringLiteral("first.zip")))));
    QTRY_COMPARE_WITH_TIMEOUT(completed.count(), 2, 5000);
    QVERIFY(acceptedAgain);
    QVERIFY(completed.at(0).at(0).toBool());
    QVERIFY(!completed.at(1).at(0).toBool());
    QVERIFY(QFile::exists(directory.filePath(QStringLiteral("first.zip"))));
}

void ApplicationLoggingTest::rejectsOversizedRecordingWithoutReplacingTarget_data()
{
    QTest::addColumn<int>("limitKind");
    QTest::addColumn<QString>("expectedError");
    QTest::newRow("file-above-64-MiB") << 0 << QStringLiteral("64 MiB");
    QTest::newRow("recording-above-128-MiB") << 1 << QStringLiteral("128 MiB");
    QTest::newRow("bundle-above-256-MiB") << 2 << QStringLiteral("256 MiB");
    QTest::newRow("bundle-above-256-files") << 3 << QStringLiteral("256 files");
}

void ApplicationLoggingTest::rejectsOversizedRecordingWithoutReplacingTarget()
{
    QFETCH(int, limitKind);
    QFETCH(QString, expectedError);
    QTemporaryDir directory;
    CommunicationLogController controller;
    controller.setExportDirectory(QUrl::fromLocalFile(directory.path()));
    QCOMPARE(controller.startRecording(), QString());
    controller.stopRecording();
    const QString process = directory.filePath(QStringLiteral("process"));
    const int count = limitKind == 1 ? 3 : limitKind == 2 ? 5 : limitKind == 3 ? 255 : 1;
    const qint64 bytes = limitKind == 0 ? 64LL * 1024 * 1024 + 1
        : limitKind == 1 ? 43LL * 1024 * 1024 : limitKind == 2 ? 60LL * 1024 * 1024 : 0;
    for (int index = 0; index < count; ++index) {
        const QString filePath = limitKind < 2
            ? QDir(controller.recordingDirectory()).filePath(
                QStringLiteral("part-%1.jsonl").arg(index + 1, 4, 10, QLatin1Char('0')))
            : QDir(process).filePath(QStringLiteral("system/20261026_%1.log").arg(index));
        QVERIFY(QDir().mkpath(QFileInfo(filePath).absolutePath()));
        QFile part(filePath);
        QVERIFY(part.open(QIODevice::WriteOnly));
        QVERIFY(part.resize(bytes)); // Sparse test sources exercise metadata limits without copying large files.
    }
    ApplicationLogService service(process, nullptr);
    QSignalSpy completed(&service, &ApplicationLogService::diagnosticBundleFinished);
    const QString target = directory.filePath(QStringLiteral("out.zip"));
    writeFile(target, "previous export");
    QVERIFY(service.exportDiagnosticBundle(QUrl::fromLocalFile(target), {&controller}));
    QTRY_COMPARE_WITH_TIMEOUT(completed.count(), 1, 5000);
    QVERIFY(!completed.first().first().toBool());
    QVERIFY2(service.errorString().contains(expectedError), qPrintable(service.errorString()));
    QCOMPARE(readFile(target), QByteArray("previous export"));
}

void ApplicationLoggingTest::rejectsUnsafeRecordingSources()
{
    QTemporaryDir directory;
    CommunicationLogController controller;
    controller.setExportDirectory(QUrl::fromLocalFile(directory.path()));
    QCOMPARE(controller.startRecording(), QString());
    controller.stopRecording();
    const QString session = QDir(controller.recordingDirectory()).filePath(QStringLiteral("session.json"));
    const QByteArray frozenSession = controller.recordingSessionMetadata();
    QVERIFY(!frozenSession.isEmpty());
    writeFile(session, "invalid metadata");
    QFile oversizedMetadata(session);
    QVERIFY(oversizedMetadata.open(QIODevice::ReadWrite));
    QVERIFY(oversizedMetadata.resize(64LL * 1024 * 1024 + 1));
    oversizedMetadata.close(); // Inline metadata limits apply to the cache, not an unrelated disk replacement.
    ApplicationLogService service(directory.filePath(QStringLiteral("process")), nullptr);
    QSignalSpy completed(&service, &ApplicationLogService::diagnosticBundleFinished);
    const QString target = directory.filePath(QStringLiteral("out.zip"));
    QVERIFY(service.exportDiagnosticBundle(QUrl::fromLocalFile(target), {&controller}));
    QTRY_COMPARE_WITH_TIMEOUT(completed.count(), 1, 5000);
    QVERIFY2(completed.first().first().toBool(), qPrintable(service.errorString()));
    const QByteArray firstBundle = readFile(target);
    const auto entries = zipContents(target);
    QCOMPARE(entries.value(QStringLiteral("communication/001/recording/session.json")), frozenSession);
    const auto manifest = QJsonDocument::fromJson(entries.value(QStringLiteral("manifest.json"))).object();
    QCOMPARE(manifest.value(QStringLiteral("communicationLogs")).toArray().first().toObject()
                 .value(QStringLiteral("recording")).toObject().value(QStringLiteral("metadataSource")).toString(),
             QStringLiteral("recorder-memory-snapshot"));
    bool identifiesMetadataSnapshot = false;
    for (const auto &value : manifest.value(QStringLiteral("files")).toArray()) {
        const auto file = value.toObject();
        if (file.value(QStringLiteral("path")).toString() == QStringLiteral("communication/001/recording/session.json"))
            identifiesMetadataSnapshot = file.value(QStringLiteral("sourceKind")).toString()
                == QStringLiteral("recorder-metadata-snapshot");
    }
    QVERIFY(identifiesMetadataSnapshot);
#ifndef Q_OS_WIN
    // QFile::link creates a Windows shortcut; native symlinks are exercised on Unix.
    const QString secret = directory.filePath(QStringLiteral("private.txt"));
    writeFile(secret, "must not follow links");
    const QString linked = QDir(controller.recordingDirectory()).filePath(QStringLiteral("part-0001.jsonl"));
    QVERIFY(QFile::link(secret, linked));
    completed.clear();
    QVERIFY(service.exportDiagnosticBundle(QUrl::fromLocalFile(target), {&controller}));
    QTRY_COMPARE_WITH_TIMEOUT(completed.count(), 1, 5000);
    QVERIFY(!completed.first().first().toBool());
    QCOMPARE(readFile(target), firstBundle);
#endif
}

void ApplicationLoggingTest::exportsReadableRecordingAfterSummaryWriteFailure()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    CommunicationLogController controller;
    controller.setExportDirectory(QUrl::fromLocalFile(directory.path()));
    QCOMPARE(controller.startRecording(), QString());
    QVERIFY(controller.enqueueEvent(diagnosticEvent(QStringLiteral("evidence before summary failure"))));
    QTRY_COMPARE_WITH_TIMEOUT(controller.recordingLineCount(), 1, 5000);
    const QString sessionPath = QDir(controller.recordingDirectory()).filePath(QStringLiteral("session.json"));
    QVERIFY(QFile::remove(sessionPath));
    QVERIFY(QDir().mkdir(sessionPath)); // Prevent QSaveFile from committing the final summary.
    controller.stopRecording();
    QVERIFY(controller.recordingFailed());
    const QString recordingError = controller.recordingError();
    QVERIFY(!recordingError.isEmpty());
    const QByteArray frozenSession = controller.recordingSessionMetadata();
    QCOMPARE(QJsonDocument::fromJson(frozenSession).object().value(QStringLiteral("error")).toString(), recordingError);

    ApplicationLogService service(directory.filePath(QStringLiteral("process")), nullptr);
    QSignalSpy completed(&service, &ApplicationLogService::diagnosticBundleFinished);
    for (int iteration = 0; iteration < 2; ++iteration) {
        if (iteration == 1)
            QVERIFY(QDir().rmdir(sessionPath)); // A missing on-disk summary also keeps its cached evidence.
        const QString target = directory.filePath(QStringLiteral("summaryfailure%1.zip").arg(iteration));
        QVERIFY(service.exportDiagnosticBundle(QUrl::fromLocalFile(target), {&controller}));
        QTRY_COMPARE_WITH_TIMEOUT(completed.count(), iteration + 1, 5000);
        QVERIFY2(completed.last().first().toBool(), qPrintable(service.errorString()));
        const auto entries = zipContents(target);
        const QString prefix = QStringLiteral("communication/001/recording/");
        QCOMPARE(entries.value(prefix + QStringLiteral("session.json")), frozenSession);
        const auto manifest = QJsonDocument::fromJson(entries.value(QStringLiteral("manifest.json"))).object();
        const auto recording = manifest.value(QStringLiteral("communicationLogs")).toArray().first().toObject()
            .value(QStringLiteral("recording")).toObject();
        QVERIFY(recording.value(QStringLiteral("failed")).toBool());
        QCOMPARE(recording.value(QStringLiteral("error")).toString(), recordingError);
        const QString extracted = directory.filePath(QStringLiteral("failedrecording%1").arg(iteration));
        for (auto it = entries.cbegin(); it != entries.cend(); ++it) {
            if (it.key().startsWith(prefix))
                writeFile(QDir(extracted).filePath(it.key().mid(prefix.size())), it.value());
        }
        const auto reread = CommunicationLogReader::read(QDir(extracted).filePath(QStringLiteral("session.json")));
        QVERIFY2(reread.success, qPrintable(reread.error));
        QCOMPARE(reread.snapshot.events.size(), 1);
        QCOMPARE(reread.snapshot.events.first().summary, QStringLiteral("evidence before summary failure"));
        QCOMPARE(reread.recordingSummary.value(QStringLiteral("error")).toString(), recordingError);
    }
}

void ApplicationLoggingTest::appliesEnvironmentOverridesAfterSafeDefaults()
{
    qputenv("QT_LOGGING_RULES", "powercomm.comm.packet.104=true");
    PowerCommTools::Logging::applyStartupFilterRules();
    QVERIFY(packetCategory().isInfoEnabled());
}

void ApplicationLoggingTest::installsWriterAndKeepsPacketsOptIn()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    qunsetenv("QT_LOGGING_RULES");
    PowerCommTools::Logging::applyStartupFilterRules();
    QVERIFY(productCategory().isInfoEnabled());
    QVERIFY(!packetCategory().isInfoEnabled());

    auto config = PowerCommTools::Logging::createLogManagerConfig();
    config.baseDirectory = directory.path();
    PowerComm::Logging::LogManager manager(config);
    QString error;
    QVERIFY2(manager.install(&error), qPrintable(error));
    qCInfo(productCategory) << "product event";
    qCInfo(packetCategory) << "packet should stay disabled";
    manager.uninstall();

    const QString date = QDate::currentDate().toString(QStringLiteral("yyyyMMdd"));
    const QByteArray systemLog = readFile(
        directory.filePath(QStringLiteral("system/%1.log").arg(date)));
    QVERIFY(systemLog.contains("product event"));
    QVERIFY(!QFile::exists(
        directory.filePath(QStringLiteral("communication/%1_104.log").arg(date))));
}

QTEST_GUILESS_MAIN(ApplicationLoggingTest)

#include "tstapplicationlogging.moc"
