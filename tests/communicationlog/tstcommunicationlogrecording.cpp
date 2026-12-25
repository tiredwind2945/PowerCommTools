#include "communicationlogcontroller.h"
#include "communicationlogreader.h"
#include "communicationlogrecorder.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

namespace {
CommunicationEventRecord eventRecord(int id)
{
    CommunicationEventRecord record;
    record.protocol = QStringLiteral("IEC104");
    record.channelId = QStringLiteral("client");
    record.sessionId = QStringLiteral("session-1");
    record.severity = QStringLiteral("warning");
    record.categoryKey = QStringLiteral("protocol");
    record.summary = QStringLiteral("event-%1").arg(id);
    return record;
}

ProtocolFrameRecord frameRecord()
{
    ProtocolFrameRecord record;
    record.protocol = QStringLiteral("IEC104");
    record.channelId = QStringLiteral("client");
    record.sessionId = QStringLiteral("session-1");
    record.direction = QStringLiteral("RX");
    record.layerKey = QStringLiteral("APDU");
    record.functionKey = QStringLiteral("U");
    record.rawBytes = QByteArray::fromHex("680407000000");
    return record;
}

bool blockFirstPart(const QString &directory)
{
    // 使用同名目录制造真实、跨平台的文件打开失败，不依赖账户权限或磁盘容量。
    return QDir(directory).mkdir(QStringLiteral("part-0001.jsonl"));
}

QJsonObject readSession(const QString &directory)
{
    QFile file(QDir(directory).filePath(QStringLiteral("session.json")));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(file.readAll()).object();
}
}

class CommunicationLogRecordingTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void recordsAndKeepsStoppedStatistics();
    void rejectsConcurrentStartWithoutDiscardingSession();
    void recordersSharingBaseDirectoryKeepSeparateSessions();
    void refusesToOverwriteExistingPart();
    void countsUnwrittenRecordsAndRetainsFailureAfterStop();
    void controllerKeepsFailureVisibleUntilRestart();
    void ignoresFailureNotificationFromPreviousSession();
    void failedStartIsVisibleAndCanBeRetried();
    void reportsSessionSummaryWriteFailure();
    void stoppedRecordingPreservesEvidenceAfterNextPartOpenFailure();
    void sessionMetadataSnapshotDoesNotHoldOrFollowTheSessionFile();

private:
    QTemporaryDir m_settingsDirectory;
};

void CommunicationLogRecordingTest::initTestCase()
{
    QVERIFY(m_settingsDirectory.isValid());
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommTests"));
    QCoreApplication::setApplicationName(QStringLiteral("CommunicationLogRecordingTest"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope,
                       m_settingsDirectory.path());
}

void CommunicationLogRecordingTest::recordsAndKeepsStoppedStatistics()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    CommunicationLogRecorder recorder;
    QString error;
    QVERIFY(recorder.start(directory.path(), QStringLiteral("IEC104"), 64 * 1024, &error));
    QVERIFY(recorder.active());
    QVERIFY(!recorder.failedState());
    recorder.appendEvent(eventRecord(1));
    recorder.appendFrame(frameRecord());
    recorder.stop();

    QVERIFY(!recorder.active());
    QVERIFY(!recorder.failedState());
    QVERIFY(recorder.errorString().isEmpty());
    QCOMPARE(recorder.lineCount(), quint64(2));
    QCOMPARE(recorder.droppedCount(), quint64(0));
    QVERIFY(recorder.bytesWritten() > 0);
    QCOMPARE(recorder.partCount(), 1);
    const auto session = readSession(recorder.directory());
    QVERIFY(session.value(QStringLiteral("finished")).toBool());
    QCOMPARE(session.value(QStringLiteral("lines")).toInt(), 2);
    QVERIFY(session.value(QStringLiteral("error")).toString().isEmpty());
    const QString summary = recorder.summary();
    recorder.stop();
    QCOMPARE(recorder.summary(), summary);
    QCOMPARE(recorder.lineCount(), quint64(2));
}

void CommunicationLogRecordingTest::rejectsConcurrentStartWithoutDiscardingSession()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    CommunicationLogRecorder recorder;
    QString error;
    QVERIFY(recorder.start(directory.path(), QStringLiteral("IEC104"), 64 * 1024, &error));
    const QString recordingDirectory = recorder.directory();
    QVERIFY(!recorder.start(directory.path(), QStringLiteral("IEC104"), 64 * 1024, &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(recorder.active());
    QVERIFY(!recorder.failedState());
    QCOMPARE(recorder.directory(), recordingDirectory);
    recorder.appendEvent(eventRecord(1));
    recorder.stop();
    QCOMPARE(recorder.lineCount(), quint64(1));
    QVERIFY(recorder.errorString().isEmpty());
}

void CommunicationLogRecordingTest::recordersSharingBaseDirectoryKeepSeparateSessions()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    CommunicationLogRecorder first, second;
    QString error;
    QVERIFY2(first.start(directory.path(), QStringLiteral("A"), 64 * 1024, &error), qPrintable(error));
    QVERIFY2(second.start(directory.path(), QStringLiteral("B"), 64 * 1024, &error), qPrintable(error));
    QVERIFY(first.directory() != second.directory());
    first.appendEvent(eventRecord(1));
    second.appendEvent(eventRecord(2));
    second.stop();
    first.stop();
    QVERIFY(!first.failedState());
    QVERIFY(!second.failedState());
    QCOMPARE(readSession(first.directory()).value(QStringLiteral("protocol")).toString(), QStringLiteral("A"));
    QCOMPARE(readSession(second.directory()).value(QStringLiteral("protocol")).toString(), QStringLiteral("B"));
}

void CommunicationLogRecordingTest::refusesToOverwriteExistingPart()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    CommunicationLogRecorder recorder;
    QString error;
    QVERIFY2(recorder.start(directory.path(), QStringLiteral("IEC104"), 64 * 1024, &error),
             qPrintable(error));
    // 第一条记录入队前放入已有分卷，稳定模拟同名冲突。
    QFile part(QDir(recorder.directory()).filePath(QStringLiteral("part-0001.jsonl")));
    const QByteArray original("previous recording\n");
    QVERIFY(part.open(QIODevice::WriteOnly | QIODevice::NewOnly));
    QCOMPARE(part.write(original), original.size());
    part.close();
    recorder.appendEvent(eventRecord(1));
    recorder.stop();

    QVERIFY(recorder.failedState());
    QCOMPARE(recorder.partCount(), 0);
    QCOMPARE(recorder.lineCount(), quint64(0));
    QCOMPARE(recorder.droppedCount(), quint64(1));
    QVERIFY(part.open(QIODevice::ReadOnly));
    QCOMPARE(part.readAll(), original);
}

void CommunicationLogRecordingTest::countsUnwrittenRecordsAndRetainsFailureAfterStop()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    CommunicationLogRecorder recorder;
    QSignalSpy failedSpy(&recorder, &CommunicationLogRecorder::failed);
    QString error;
    QVERIFY(recorder.start(directory.path(), QStringLiteral("IEC104"), 64 * 1024, &error));
    QVERIFY(blockFirstPart(recorder.directory()));
    for (int id = 1; id <= 20; ++id)
        recorder.appendEvent(eventRecord(id));

    QTRY_COMPARE_WITH_TIMEOUT(failedSpy.count(), 1, 5000);
    QVERIFY(!recorder.active());
    QVERIFY(recorder.failedState());
    const QString failure = recorder.errorString();
    QVERIFY(!failure.isEmpty());
    QCOMPARE(recorder.lineCount(), quint64(0));
    QCOMPARE(recorder.droppedCount(), quint64(20));
    const auto unfinished = readSession(recorder.directory());
    QVERIFY(!unfinished.value(QStringLiteral("finished")).toBool());
    QCOMPARE(unfinished.value(QStringLiteral("error")).toString(), failure);

    recorder.appendFrame(frameRecord());
    recorder.appendEvent(eventRecord(21));
    QCOMPARE(recorder.droppedCount(), quint64(22));
    recorder.stop();
    QCOMPARE(recorder.errorString(), failure);
    QCOMPARE(recorder.lineCount(), quint64(0));
    QCOMPARE(recorder.droppedCount(), quint64(22));
    QVERIFY(recorder.failedState());
    const auto finished = readSession(recorder.directory());
    QVERIFY(finished.value(QStringLiteral("finished")).toBool());
    QCOMPARE(finished.value(QStringLiteral("error")).toString(), failure);
    QCOMPARE(finished.value(QStringLiteral("dropped")).toInt(), 22);
    recorder.stop();
    QCOMPARE(recorder.droppedCount(), quint64(22));
}

void CommunicationLogRecordingTest::controllerKeepsFailureVisibleUntilRestart()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    CommunicationLogController controller;
    controller.setExportDirectory(QUrl::fromLocalFile(directory.path()));
    QCOMPARE(controller.startRecording(), QString());
    QVERIFY(blockFirstPart(controller.recordingDirectory()));
    QVERIFY(controller.enqueueFrame(frameRecord()));
    QTRY_VERIFY_WITH_TIMEOUT(controller.recordingFailed(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(!controller.errorMessage().isEmpty(), 5000);
    QVERIFY(!controller.recording());
    const QString failure = controller.recordingError();
    QVERIFY(!failure.isEmpty());
    QCOMPARE(controller.errorMessage(), failure);

    QVERIFY(controller.enqueueEvent(eventRecord(1)));
    QVERIFY(controller.enqueueFrame(frameRecord()));
    QCOMPARE(controller.errorMessage(), failure);
    QCOMPARE(controller.recordingDroppedCount(), 3);
    QVERIFY(controller.captureSnapshot());
    QCOMPARE(controller.errorMessage(), failure);
    controller.stopRecording();
    QVERIFY(controller.recordingFailed());
    QCOMPARE(controller.recordingError(), failure);
    QCOMPARE(controller.recordingDroppedCount(), 3);
    QVERIFY(controller.enqueueEvent(eventRecord(2)));
    QCOMPARE(controller.recordingDroppedCount(), 3);
    QCOMPARE(controller.errorMessage(), failure);

    QCOMPARE(controller.startRecording(), QString());
    QVERIFY(controller.recording());
    QVERIFY(!controller.recordingFailed());
    QVERIFY(controller.recordingError().isEmpty());
    QVERIFY(controller.errorMessage().isEmpty());
    QCOMPARE(controller.recordingDroppedCount(), 0);
    QVERIFY(controller.enqueueEvent(eventRecord(3)));
    controller.stopRecording();
    QCOMPARE(controller.recordingLineCount(), 1);
    QVERIFY(!controller.recordingFailed());
}

void CommunicationLogRecordingTest::ignoresFailureNotificationFromPreviousSession()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    CommunicationLogRecorder recorder;
    QSignalSpy failedSpy(&recorder, &CommunicationLogRecorder::failed);
    QString error;
    QVERIFY(recorder.start(directory.path(), QStringLiteral("IEC104"), 64 * 1024, &error));
    QVERIFY(blockFirstPart(recorder.directory()));
    recorder.appendEvent(eventRecord(1));

    // 等待写线程失败而不处理 GUI 回调，复现失败通知晚于用户 stop/restart 的顺序。
    QElapsedTimer deadline;
    deadline.start();
    while (recorder.active() && deadline.elapsed() < 5000)
        QTest::qSleep(1);
    QVERIFY(!recorder.active());
    recorder.stop();
    QVERIFY(recorder.start(directory.path(), QStringLiteral("IEC104"), 64 * 1024, &error));
    QCoreApplication::processEvents();
    QCOMPARE(failedSpy.count(), 0);
    QVERIFY(recorder.active());
    QVERIFY(!recorder.failedState());
    recorder.appendEvent(eventRecord(2));
    recorder.stop();
    QCOMPARE(recorder.lineCount(), quint64(1));
    QCOMPARE(recorder.droppedCount(), quint64(0));
    QVERIFY(recorder.errorString().isEmpty());
}

void CommunicationLogRecordingTest::failedStartIsVisibleAndCanBeRetried()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString blockedDirectory = directory.filePath(QStringLiteral("blocked"));
    QVERIFY(QDir().mkdir(blockedDirectory));
    CommunicationLogController controller;
    controller.setExportDirectory(QUrl::fromLocalFile(blockedDirectory));
    QVERIFY(QDir().rmdir(blockedDirectory));
    QFile file(blockedDirectory);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();

    QVERIFY(!controller.startRecording().isEmpty());
    QVERIFY(!controller.recording());
    QVERIFY(controller.recordingFailed());
    const QString failure = controller.recordingError();
    QVERIFY(!failure.isEmpty());
    QVERIFY(controller.enqueueEvent(eventRecord(1)));
    QCOMPARE(controller.errorMessage(), failure);
    controller.stopRecording();
    QVERIFY(controller.recordingFailed());

    controller.setExportDirectory(QUrl::fromLocalFile(directory.path()));
    QCOMPARE(controller.startRecording(), QString());
    QVERIFY(!controller.recordingFailed());
    QVERIFY(controller.recordingError().isEmpty());
    controller.stopRecording();
}

void CommunicationLogRecordingTest::reportsSessionSummaryWriteFailure()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    CommunicationLogRecorder recorder;
    QString error;
    QVERIFY(recorder.start(directory.path(), QStringLiteral("IEC104"), 64 * 1024, &error));
    recorder.appendEvent(eventRecord(1));
    QTRY_COMPARE_WITH_TIMEOUT(recorder.lineCount(), quint64(1), 5000);
    const QByteArray metadataBeforeStop = recorder.sessionMetadata();
    const QString sessionPath = QDir(recorder.directory()).filePath(QStringLiteral("session.json"));
    QVERIFY(QFile::remove(sessionPath));
    QVERIFY(QDir().mkdir(sessionPath));
    recorder.stop();
    QVERIFY(!recorder.active());
    QVERIFY(recorder.failedState());
    QVERIFY(!recorder.errorString().isEmpty());
    QVERIFY(recorder.summary().contains(recorder.errorString()));
    QCOMPARE(recorder.lineCount(), quint64(1));
    QCOMPARE(recorder.droppedCount(), quint64(0));
    const auto failedMetadata = QJsonDocument::fromJson(recorder.sessionMetadata()).object();
    QVERIFY(failedMetadata.value(QStringLiteral("finished")).toBool());
    QCOMPARE(failedMetadata.value(QStringLiteral("error")).toString(), recorder.errorString());
    QCOMPARE(failedMetadata.value(QStringLiteral("summary")).toString(), recorder.summary());
    QCOMPARE(failedMetadata.value(QStringLiteral("lines")).toInt(), 1);
    QVERIFY(!QJsonDocument::fromJson(metadataBeforeStop).object()
        .value(QStringLiteral("finished")).toBool());
}

void CommunicationLogRecordingTest::stoppedRecordingPreservesEvidenceAfterNextPartOpenFailure()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    {
        QSettings settings;
        settings.setValue(QStringLiteral("communicationlog/recordingPartBytes"), 64 * 1024);
        settings.sync();
    }
    CommunicationLogController controller;
    controller.setExportDirectory(QUrl::fromLocalFile(directory.path()));
    QCOMPARE(controller.startRecording(), QString());
    auto preserved = eventRecord(1);
    preserved.detail = QString(70 * 1024, QLatin1Char('x'));
    QVERIFY(controller.enqueueEvent(preserved));
    QTRY_COMPARE_WITH_TIMEOUT(controller.recordingLineCount(), 1, 5000);
    QVERIFY(QDir(controller.recordingDirectory()).mkdir(QStringLiteral("part-0002.jsonl")));
    QVERIFY(controller.enqueueEvent(eventRecord(2)));
    QTRY_VERIFY_WITH_TIMEOUT(controller.recordingFailed(), 5000);
    controller.stopRecording();
    QCOMPARE(controller.recordingLineCount(), 1);
    QCOMPARE(controller.recordingDroppedCount(), 1);
    const auto result = CommunicationLogReader::read(controller.recordingDirectory());
    QVERIFY2(result.success, qPrintable(result.error));
    QCOMPARE(result.snapshot.events.size(), 1);
    QCOMPARE(result.snapshot.events.first().summary, preserved.summary);
    QCOMPARE(result.snapshot.events.first().detail, preserved.detail);
    QCOMPARE(result.recordingSummary.value(QStringLiteral("error")).toString(), controller.recordingError());
    QCOMPARE(result.recordingSummary.value(QStringLiteral("dropped")).toInt(), 1);
    QVERIFY(result.recordingSummary.value(QStringLiteral("finished")).toBool());
}

void CommunicationLogRecordingTest::sessionMetadataSnapshotDoesNotHoldOrFollowTheSessionFile()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    CommunicationLogRecorder recorder;
    QString error;
    QVERIFY(recorder.start(directory.path(), QStringLiteral("IEC104"), 64 * 1024, &error));
    const QByteArray initialMetadata = recorder.sessionMetadata();
    QVERIFY(!initialMetadata.isEmpty());
    const auto initial = QJsonDocument::fromJson(initialMetadata).object();
    QVERIFY(!initial.value(QStringLiteral("finished")).toBool());
    QCOMPARE(initial.value(QStringLiteral("lines")).toInt(), 0);
    recorder.appendEvent(eventRecord(1));
    recorder.stop();
    QCOMPARE(recorder.lineCount(), quint64(1));
    QVERIFY(!recorder.failedState());
    const auto stoppedMetadata = recorder.sessionMetadata();
    QVERIFY(stoppedMetadata != initialMetadata);
    QCOMPARE(QJsonDocument::fromJson(initialMetadata).object(), initial);
    const auto stopped = QJsonDocument::fromJson(stoppedMetadata).object();
    QVERIFY(stopped.value(QStringLiteral("finished")).toBool());
    QCOMPARE(stopped.value(QStringLiteral("lines")).toInt(), 1);
    QFile session(QDir(recorder.directory()).filePath(QStringLiteral("session.json")));
    QVERIFY(session.open(QIODevice::ReadOnly));
    QCOMPARE(session.readAll(), stoppedMetadata);
}

QTEST_GUILESS_MAIN(CommunicationLogRecordingTest)
#include "tstcommunicationlogrecording.moc"
