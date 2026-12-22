#include "communicationlogarchivecontroller.h"
#include "communicationlogexporter.h"
#include "communicationlogjson.h"

#include <QFile>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointer>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>
#include <limits>

namespace {
CommunicationLogSnapshot snapshot(int count = 1)
{
    CommunicationLogSnapshot result;
    result.kind = QStringLiteral("snapshot");
    result.context = {{QStringLiteral("scope"), QStringLiteral("filtered-displayed-records")},
                      {QStringLiteral("omitted"), QStringLiteral("17")}};
    CommunicationEventRecord event;
    event.sequence = 9007199254740993ULL;
    event.protocol = QStringLiteral("IEC104");
    event.channelId = QStringLiteral("client");
    event.sessionId = QStringLiteral("attempt-2");
    event.severity = QStringLiteral("warning");
    event.categoryKey = QStringLiteral("interrogation");
    event.summary = QStringLiteral("interrogation timeout");
    event.correlationId = QStringLiteral("request-2");
    event.observedAtUtc = QDateTime::fromString(QStringLiteral("2026-10-26T01:02:03.004Z"), Qt::ISODateWithMs);
    event.monotonicOffsetUs = 500;
    event.timestampSource = event.monotonicSource = QStringLiteral("protocol-callback");
    event.monotonicClock = QStringLiteral("source-clock");
    result.events.append(event);
    for (int index = 1; index <= count; ++index) {
        ProtocolFrameRecord frame;
        frame.sequence = quint64(index);
        frame.protocol = event.protocol;
        frame.channelId = event.channelId;
        frame.sessionId = event.sessionId;
        frame.direction = QStringLiteral("RX");
        frame.layerKey = QStringLiteral("APDU");
        frame.functionKey = QStringLiteral("U");
        frame.summary = QStringLiteral("STARTDT_CON");
        frame.rawBytes = QByteArray::fromHex("68040b000000");
        frame.originalByteCount = frame.rawBytes.size();
        frame.correlationId = event.correlationId;
        frame.observedAtUtc = event.observedAtUtc;
        frame.monotonicOffsetUs = index * 100;
        frame.timestampSource = frame.monotonicSource = event.timestampSource;
        frame.monotonicClock = event.monotonicClock;
        frame.parseState = QStringLiteral("parsed");
        frame.fields.append({QStringLiteral("APCI.Function"), QStringLiteral("STARTDT_CON"), {}, 0, 2, 1, true});
        result.frames.append(frame);
    }
    return result;
}

bool save(const CommunicationLogSnapshot &records, const QString &path)
{
    return CommunicationLogExporter::writeSnapshot(records, path, CommunicationLogExporter::Format::Json);
}
}

class ArchiveHostWindow final : public QQuickWindow
{
    Q_OBJECT
public:
    QList<CommunicationLogController *> m_logs;
    Q_INVOKABLE void registerArchiveLog(CommunicationLogController *log) { m_logs.append(log); }
    Q_INVOKABLE void unregisterArchiveLog(CommunicationLogController *log) { m_logs.removeOne(log); }
};

class CommunicationLogArchiveTest final : public QObject
{
    Q_OBJECT
private slots:
    void opensAllRecordsAndPreservesEvidence();
    void failedOpenPreservesDocumentAndRejectsRepeatedLoad();
    void sourceContextSurvivesExport();
    void singleJsonlSourceRangeSurvivesExportAndReopen();
    void destroyedWhileReadingDoesNotWaitForGuiCallback();
    void viewOpensAndShowsErrorsWithoutChangingOnlineLog();
    void pagedPartNavigationAndEvidenceSummary();
    void initialPickerCancelClosesOnlyEmptyArchive();
    void closingArchiveKeepsUnsavedSnapshotUntilSavedOrDiscarded();
    void summarizesOriginalEvidenceAfterReexport();
};

void CommunicationLogArchiveTest::pagedPartNavigationAndEvidenceSummary()
{
    QTemporaryDir directory;
    const QString path = directory.filePath(QStringLiteral("part-0001.jsonl"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    auto event = snapshot().events.first();
    for (int i = 1; i <= 501; ++i) {
        event.sequence = quint64(i);
        const auto line = CommunicationLogJson::line(event);
        QCOMPARE(file.write(line), line.size());
    }
    file.close();
    CommunicationLogArchiveController archive;
    QSignalSpy completed(&archive, &CommunicationLogArchiveController::openFinished);
    QVERIFY(archive.openPartFile(QUrl::fromLocalFile(path)));
    QTRY_COMPARE(completed.count(), 1);
    QVERIFY2(completed.last().first().toBool(), qPrintable(archive.errorMessage()));
    QVERIFY(archive.partPage());
    QCOMPARE(archive.pageNumber(), 1);
    QCOMPARE(archive.logController()->eventTotalCount(), 500);
    QVERIFY(!archive.hasPreviousPage());
    QVERIFY(archive.hasNextPage());
    QVERIFY(archive.evidenceSummary().contains(QStringLiteral("仅查看")));
    QVERIFY(archive.nextPage());
    QTRY_COMPARE(completed.count(), 2);
    QVERIFY(completed.last().first().toBool());
    QCOMPARE(archive.pageNumber(), 2);
    QCOMPARE(archive.logController()->eventTotalCount(), 1);
    QVERIFY(archive.hasPreviousPage());
    QVERIFY(!archive.hasNextPage());
    QVERIFY(archive.previousPage());
    QTRY_COMPARE(completed.count(), 3);
    QCOMPARE(archive.pageNumber(), 1);
    QCOMPARE(archive.logController()->eventTotalCount(), 500);
    QVERIFY(file.open(QIODevice::Append));
    event.sequence = 502;
    const auto extra = CommunicationLogJson::line(event);
    QCOMPARE(file.write(extra), extra.size());
    file.close();
    QVERIFY(archive.nextPage());
    QTRY_COMPARE(completed.count(), 4);
    QVERIFY(!completed.last().first().toBool());
    QVERIFY(archive.errorMessage().contains(QStringLiteral("发生变化")));
    QCOMPARE(archive.pageNumber(), 1);
    QCOMPARE(archive.logController()->eventTotalCount(), 500);
}

void CommunicationLogArchiveTest::summarizesOriginalEvidenceAfterReexport()
{
    QTemporaryDir directory;
    auto original = snapshot();
    original.context = {{QStringLiteral("sourceContext"), QVariantMap{
        {QStringLiteral("scope"), QStringLiteral("filtered-displayed-records")},
        {QStringLiteral("events"), QVariantMap{{QStringLiteral("queueOmittedSinceClear"), QStringLiteral("2")},
            {QStringLiteral("capacityOmittedSinceClear"), QStringLiteral("3")},
            {QStringLiteral("omittedBeforeClear"), QStringLiteral("1")}, {QStringLiteral("cleared"), QStringLiteral("4")}}},
        {QStringLiteral("recording"), QVariantMap{{QStringLiteral("finished"), false},
            {QStringLiteral("dropped"), 7}, {QStringLiteral("error"), QStringLiteral("disk error")}}}}}};
    const QString path = directory.filePath(QStringLiteral("evidence.json"));
    QVERIFY(save(original, path));
    CommunicationLogArchiveController archive;
    QSignalSpy completed(&archive, &CommunicationLogArchiveController::openFinished);
    QVERIFY(archive.openFile(QUrl::fromLocalFile(path)));
    QTRY_COMPARE(completed.count(), 1);
    QVERIFY(completed.last().first().toBool());
    const QString summary = archive.evidenceSummary();
    QVERIFY(summary.contains(QStringLiteral("未完成")));
    QVERIFY(summary.contains(QStringLiteral("丢弃 7")));
    QVERIFY(summary.contains(QStringLiteral("disk error")));
    QVERIFY(summary.contains(QStringLiteral("省略 6")));
    QVERIFY(summary.contains(QStringLiteral("清空 4")));
    QVERIFY(summary.contains(QStringLiteral("筛选")));
}

void CommunicationLogArchiveTest::opensAllRecordsAndPreservesEvidence()
{
    QTemporaryDir directory;
    const QString path = directory.filePath(QStringLiteral("snapshot.json"));
    const auto original = snapshot(750);
    QVERIFY(save(original, path));
    CommunicationLogArchiveController archive;
    QSignalSpy completed(&archive, &CommunicationLogArchiveController::openFinished);
    QVERIFY(archive.openFile(QUrl::fromLocalFile(path)));
    QVERIFY(archive.loading());
    QTRY_COMPARE(completed.count(), 1);
    QVERIFY(completed.first().first().toBool());
    auto *log = archive.logController();
    QVERIFY(log->offline());
    QCOMPARE(log->eventTotalCount(), 1);
    QCOMPARE(log->frameTotalCount(), 750);
    QVERIFY(log->startRecording().size() > 0);
    QVERIFY(!log->enqueueFrame(original.frames.first()));
    log->selectEventRow(0);
    QCOMPARE(log->selectedEventData().value(QStringLiteral("sequence")).toString(), QStringLiteral("9007199254740993"));
    log->showRelatedFrames();
    QCOMPARE(log->frameCount(), 750);
    log->selectFrameRow(1);
    QCOMPARE(log->selectedFrameIntervalUs(), qint64(100));
    QCOMPARE(log->selectedFrameHex().remove(QLatin1Char(' ')).contains(QStringLiteral("68040B000000")), true);
    QCOMPARE(log->fieldModel()->rowCount(), 1);
    log->setFrameSearchText(QStringLiteral("does-not-exist"));
    QCOMPARE(log->frameCount(), 0);
    log->resetFilters();
    QCOMPARE(log->frameCount(), 750);
    log->setRetainedFrameLimit(200);
    QCOMPARE(log->frameTotalCount(), 750);
}

void CommunicationLogArchiveTest::failedOpenPreservesDocumentAndRejectsRepeatedLoad()
{
    QTemporaryDir directory;
    const QString path = directory.filePath(QStringLiteral("snapshot.json"));
    QVERIFY(save(snapshot(), path));
    CommunicationLogArchiveController archive;
    QSignalSpy completed(&archive, &CommunicationLogArchiveController::openFinished);
    QVERIFY(!archive.openFile(QUrl(QStringLiteral("https://example.invalid/log.json"))));
    QVERIFY(!archive.errorMessage().isEmpty());
    QVERIFY(archive.openFile(QUrl::fromLocalFile(path)));
    QVERIFY(!archive.openFile(QUrl::fromLocalFile(path)));
    QTRY_COMPARE(completed.count(), 1);
    const QString source = archive.sourcePath();
    archive.logController()->setEventSearchText(QStringLiteral("timeout"));
    QVERIFY(archive.logController()->captureSnapshot());
    QVERIFY(!archive.openFile(QUrl::fromLocalFile(path)));
    QVERIFY(archive.errorMessage().contains(QStringLiteral("未保存")));
    QVERIFY(archive.logController()->snapshotUnsaved());
    QCOMPARE(archive.sourcePath(), source);
    archive.logController()->discardSnapshot();
    QVERIFY(archive.openFile(QUrl::fromLocalFile(directory.filePath(QStringLiteral("missing.json")))));
    QTRY_COMPARE(completed.count(), 2);
    QVERIFY(!completed.last().first().toBool());
    QCOMPARE(archive.sourcePath(), source);
    QCOMPARE(archive.logController()->eventCount(), 1);
    QCOMPARE(archive.logController()->eventSearchText(), QStringLiteral("timeout"));
    QVERIFY(!archive.errorMessage().isEmpty());
    QVERIFY(archive.openFile(QUrl::fromLocalFile(path)));
    QTRY_COMPARE(completed.count(), 3);
    QVERIFY(archive.errorMessage().isEmpty());
    QVERIFY(archive.logController()->eventSearchText().isEmpty());
}

void CommunicationLogArchiveTest::sourceContextSurvivesExport()
{
    QTemporaryDir directory;
    const QString path = directory.filePath(QStringLiteral("snapshot.json"));
    auto original = snapshot();
    original.events.first().sequence = std::numeric_limits<quint64>::max();
    QVERIFY(save(original, path));
    CommunicationLogArchiveController archive;
    QSignalSpy completed(&archive, &CommunicationLogArchiveController::openFinished);
    QVERIFY(archive.openFile(QUrl::fromLocalFile(path)));
    QTRY_COMPARE(completed.count(), 1);
    const auto evidence = archive.logController()->diagnosticSnapshot();
    QCOMPARE(evidence.context.value(QStringLiteral("events")).toMap()
                 .value(QStringLiteral("lastAssignedSequence")).toString(), QStringLiteral("18446744073709551615"));
    QCOMPARE(evidence.context.value(QStringLiteral("sourceContext")).toMap()
                 .value(QStringLiteral("omitted")).toString(), QStringLiteral("17"));
    const QString exported = directory.filePath(QStringLiteral("reexported.json"));
    QVERIFY(archive.logController()->captureSnapshot());
    QVERIFY(archive.logController()->exportSnapshot(QUrl::fromLocalFile(exported)));
    QTRY_VERIFY(!archive.logController()->exporting());
    const auto loaded = CommunicationLogReader::read(exported);
    QVERIFY2(bool(loaded), qPrintable(loaded.error));
    QCOMPARE(loaded.snapshot.frames.first().rawBytes, snapshot().frames.first().rawBytes);
    QCOMPARE(loaded.snapshot.events.first().sequence, std::numeric_limits<quint64>::max());
    QVERIFY(loaded.snapshot.context.contains(QStringLiteral("sourceContext")));
}

void CommunicationLogArchiveTest::singleJsonlSourceRangeSurvivesExportAndReopen()
{
    QTemporaryDir directory;
    const QString sourcePath = directory.filePath(QStringLiteral("captured.jsonl"));
    const auto original = snapshot();
    const auto line = CommunicationLogJson::line(original.frames.first());
    QFile file(sourcePath);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(line), line.size());
    file.close();
    const auto source = CommunicationLogReader::read(sourcePath);
    QVERIFY2(bool(source), qPrintable(source.error));
    QVERIFY(source.sourceDescription.contains(QStringLiteral("only this file is included")));

    CommunicationLogArchiveController archive;
    QSignalSpy completed(&archive, &CommunicationLogArchiveController::openFinished);
    QVERIFY(archive.openFile(QUrl::fromLocalFile(sourcePath)));
    QTRY_COMPARE(completed.count(), 1);
    QVERIFY2(completed.first().first().toBool(), qPrintable(archive.errorMessage()));
    const auto context = QJsonDocument::fromJson(archive.sourceContext().toUtf8()).object();
    QCOMPARE(context.value(QStringLiteral("sourceDescription")).toString(), source.sourceDescription);

    const QString exported = directory.filePath(QStringLiteral("reexported.json"));
    QVERIFY(archive.logController()->captureSnapshot());
    QVERIFY(archive.logController()->exportSnapshot(QUrl::fromLocalFile(exported)));
    QTRY_VERIFY(!archive.logController()->exporting());
    const auto loaded = CommunicationLogReader::read(exported);
    QVERIFY2(bool(loaded), qPrintable(loaded.error));
    const auto sourceContext = loaded.snapshot.context.value(QStringLiteral("sourceContext")).toMap();
    QCOMPARE(sourceContext.value(QStringLiteral("sourcePath")).toString(), sourcePath);
    QCOMPARE(sourceContext.value(QStringLiteral("sourceDescription")).toString(), source.sourceDescription);
    QCOMPARE(loaded.snapshot.frames.size(), 1);
    QCOMPARE(loaded.snapshot.frames.first().rawBytes, original.frames.first().rawBytes);

    // 再次打开导出文件时，当前 JSON 的说明不能覆盖原 JSONL 的单分卷边界。
    QVERIFY(archive.openFile(QUrl::fromLocalFile(exported)));
    QTRY_COMPARE(completed.count(), 2);
    QVERIFY2(completed.last().first().toBool(), qPrintable(archive.errorMessage()));
    const auto reopenedContext = QJsonDocument::fromJson(archive.sourceContext().toUtf8()).object();
    QCOMPARE(reopenedContext.value(QStringLiteral("sourceContext")).toObject()
                 .value(QStringLiteral("sourceDescription")).toString(), source.sourceDescription);
}

void CommunicationLogArchiveTest::destroyedWhileReadingDoesNotWaitForGuiCallback()
{
    QTemporaryDir directory;
    const QString path = directory.filePath(QStringLiteral("snapshot.json"));
    QVERIFY(save(snapshot(1500), path));
    {
        CommunicationLogArchiveController archive;
        QVERIFY(archive.openFile(QUrl::fromLocalFile(path)));
    }
    // 后台只拥有路径和值；事件循环继续运行，不向已销毁的页面发布数据。
    QCoreApplication::processEvents();
    CommunicationLogArchiveController next;
    QSignalSpy completed(&next, &CommunicationLogArchiveController::openFinished);
    QVERIFY(next.openFile(QUrl::fromLocalFile(path)));
    QTRY_COMPARE(completed.count(), 1);
    QVERIFY(completed.first().first().toBool());
}

void CommunicationLogArchiveTest::viewOpensAndShowsErrorsWithoutChangingOnlineLog()
{
    CommunicationLogController online;
    QVERIFY(online.enqueueEvent(snapshot().events.first()));
    const auto onlineBefore = online.diagnosticSnapshot();
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/Services/CommunicationLogArchiveView.qml")));
    QScopedPointer<QObject> object(component.create());
    QVERIFY2(object, qPrintable(component.errorString()));
    auto *view = qobject_cast<QQuickItem *>(object.data());
    QVERIFY(view);
    QQuickWindow window;
    window.resize(1100, 700);
    view->setParentItem(window.contentItem());
    view->setSize(QSizeF(1100, 700));
    window.show();
    auto *archive = object->findChild<CommunicationLogArchiveController *>();
    QVERIFY(archive);
    QVERIFY(object->findChild<QObject *>(QStringLiteral("btn_communicationlog_archive_open")));
    QVERIFY(!object->findChild<QObject *>(QStringLiteral("btn_communicationlog_startrecording"))
                 ->property("visible").toBool());
    QVERIFY(!archive->openFile(QUrl(QStringLiteral("https://example.invalid/log.json"))));
    QTRY_VERIFY(object->findChild<QObject *>(QStringLiteral("lbl_communicationlog_archive_error"))
                    ->property("visible").toBool());
    QCOMPARE(online.diagnosticSnapshot().events.size(), onlineBefore.events.size());
    QCOMPARE(online.diagnosticSnapshot().events.first().sequence, onlineBefore.events.first().sequence);
    view->setParentItem(nullptr);
}

void CommunicationLogArchiveTest::initialPickerCancelClosesOnlyEmptyArchive()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/Services/CommunicationLogPanel.qml")));
    QScopedPointer<QObject> object(component.create());
    QVERIFY2(object, qPrintable(component.errorString()));
    auto *panel = qobject_cast<QQuickItem *>(object.data());
    QVERIFY(panel);
    QQuickWindow window;
    window.resize(620, 360);
    panel->setParentItem(window.contentItem());
    panel->setSize(QSizeF(620, 360));
    window.show();
    auto *action = panel->findChild<QObject *>("btn_communicationlog_openarchive");
    auto *dialog = panel->findChild<QObject *>("dlg_communicationlog_archive");
    QVERIFY(action && dialog);
    auto *more = panel->findChild<QQuickItem *>("btn_communicationlog_more");
    QVERIFY(more);
    QTRY_VERIFY(more->isVisible() &&
                more->mapToItem(panel, QPointF()).x() + more->width() <= panel->width());
    auto picker = [&] { return dialog->findChild<QObject *>("dlg_communicationlog_archive_file"); };
    QSignalSpy closed(dialog, SIGNAL(closed()));
    QVERIFY(closed.isValid());
    QVERIFY(QMetaObject::invokeMethod(action, "triggered"));
    QTRY_VERIFY(dialog->property("visible").toBool() && picker() && picker()->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(picker(), "reject"));
    QTRY_VERIFY(!dialog->property("visible").toBool());
    QTRY_COMPARE(closed.size(), 1);
    QTRY_VERIFY(!picker());

    QTemporaryDir directory;
    const auto path = directory.filePath("fixture.json");
    QVERIFY(save(snapshot(), path));
    QVERIFY(QMetaObject::invokeMethod(action, "triggered"));
    QTRY_VERIFY(dialog->property("visible").toBool() && picker());
    auto *archive = dialog->findChild<CommunicationLogArchiveController *>();
    QVERIFY(archive);
    QVERIFY(archive->openFile(QUrl::fromLocalFile(path)));
    QTRY_VERIFY(!archive->sourcePath().isEmpty());
    auto *scroll = dialog->findChild<QQuickItem *>("scv_communicationlog_archive");
    QVERIFY(scroll);
    QTRY_VERIFY(scroll->property("contentHeight").toDouble() > scroll->height());
    // Finish the first picker as accepted, then test cancellation of a subsequent selection.
    QVERIFY(picker()->setProperty("initialSelection", false));
    QVERIFY(QMetaObject::invokeMethod(picker(), "reject"));
    QTRY_VERIFY(!picker()->property("visible").toBool());
    auto *open = dialog->findChild<QObject *>("btn_communicationlog_archive_open");
    QVERIFY(open);
    QVERIFY(QMetaObject::invokeMethod(open, "clicked"));
    QTRY_VERIFY(picker()->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(picker(), "reject"));
    QTRY_VERIFY(!picker()->property("visible").toBool());
    QVERIFY(dialog->property("visible").toBool());
    archive->openFile(QUrl::fromLocalFile(directory.filePath("missing.json")));
    QTRY_VERIFY(!archive->errorMessage().isEmpty() && !archive->sourcePath().isEmpty());
    QVERIFY(dialog->property("visible").toBool());
    panel->setParentItem(nullptr);
}

void CommunicationLogArchiveTest::closingArchiveKeepsUnsavedSnapshotUntilSavedOrDiscarded()
{
    QTemporaryDir directory;
    const auto path = directory.filePath("fixture.json");
    QVERIFY(save(snapshot(), path));
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/Services/CommunicationLogPanel.qml")));
    ArchiveHostWindow window;
    QScopedPointer<QObject> object(component.create());
    QVERIFY2(object, qPrintable(component.errorString()));
    auto *panel = qobject_cast<QQuickItem *>(object.data());
    QVERIFY(panel);
    window.resize(1100, 700);
    panel->setParentItem(window.contentItem());
    panel->setSize(window.size());
    window.show();
    auto *dialog = panel->findChild<QObject *>("dlg_communicationlog_archive");
    QVERIFY(dialog);

    for (const bool saveSnapshot : {true, false}) {
        QVERIFY(dialog->setProperty("initialFile", QUrl::fromLocalFile(path)));
        QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
        QTRY_VERIFY(dialog->findChild<CommunicationLogArchiveController *>());
        QPointer<CommunicationLogArchiveController> archive = dialog->findChild<CommunicationLogArchiveController *>();
        QTRY_COMPARE(archive->sourcePath(), path);
        auto *log = archive->logController();
        QCOMPARE(window.m_logs, QList<CommunicationLogController *>{log});
        QVERIFY(log->captureSnapshot());
        const auto summary = log->snapshotSummary();
        auto *prompt = dialog->findChild<QObject *>("dlg_communicationlog_snapshot");
        QVERIFY(prompt);
        QVERIFY(QMetaObject::invokeMethod(dialog, "reject"));
        QVERIFY(archive);
        QTRY_VERIFY(dialog->property("visible").toBool() && prompt->property("visible").toBool());
        QVERIFY(QMetaObject::invokeMethod(prompt, "reject"));
        QVERIFY(log->snapshotUnsaved());
        QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
        QVERIFY(archive);
        QTRY_VERIFY(prompt->property("visible").toBool());
        QCOMPARE(window.m_logs, QList<CommunicationLogController *>{log});
        QCOMPARE(log->snapshotSummary(), summary);

        if (saveSnapshot) {
            QVERIFY(QMetaObject::invokeMethod(prompt, "close"));
            QVERIFY(log->exportSnapshot(QUrl::fromLocalFile(directory.filePath("saved.json"))));
            QTRY_VERIFY(!log->exporting());
            QVERIFY(QFile::exists(directory.filePath("saved.json")));
        } else {
            auto *discard = dialog->findChild<QObject *>("btn_communicationlog_discardsnapshot");
            auto *confirm = dialog->findChild<QObject *>("dlg_communicationlog_replacesnapshot");
            QVERIFY(discard && confirm);
            QVERIFY(QMetaObject::invokeMethod(discard, "clicked"));
            QTRY_VERIFY(confirm->property("visible").toBool());
            QVERIFY(log->snapshotUnsaved());
            QVERIFY(QMetaObject::invokeMethod(confirm, "accept"));
        }
        QVERIFY(!log->snapshotUnsaved());
        QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
        QTRY_VERIFY(!dialog->property("visible").toBool() && !archive);
        QVERIFY(window.m_logs.isEmpty());
    }
}

int main(int argc, char **argv)
{
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommTests"));
    QCoreApplication::setApplicationName(QStringLiteral("CommunicationLogArchiveTest"));
    CommunicationLogArchiveTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstcommunicationlogarchive.moc"
