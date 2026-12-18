#include "communicationlogcontroller.h"
#include "communicationlogexporter.h"

#include <QFile>
#include <QDir>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

namespace {
CommunicationEventRecord eventRecord(int index, const QString &channel = QStringLiteral("ch-a"),
                                     const QString &correlation = {})
{
    CommunicationEventRecord record;
    record.observedAtUtc = QDateTime::fromMSecsSinceEpoch(1700000000000LL + index,
                                                          Qt::UTC);
    record.protocol = QStringLiteral("IEC104");
    record.channelId = channel;
    record.sessionId = QStringLiteral("session-1");
    record.severity = index % 2 ? QStringLiteral("warning") : QStringLiteral("info");
    record.categoryKey = index % 2 ? QStringLiteral("state") : QStringLiteral("transport");
    record.categoryLabel = index % 2 ? QStringLiteral("状态") : QStringLiteral("传输");
    record.summary = QStringLiteral("event-%1").arg(index);
    record.detail = QStringLiteral("detail-%1").arg(index);
    record.correlationId = correlation;
    return record;
}

ProtocolFrameRecord frameRecord(int index, int linkType = 1,
                                const QString &correlation = {})
{
    ProtocolFrameRecord record;
    record.observedAtUtc = QDateTime::fromMSecsSinceEpoch(1700000000000LL + index,
                                                          Qt::UTC);
    record.protocol = QStringLiteral("IEC104");
    record.channelId = QStringLiteral("ch-a");
    record.sessionId = QStringLiteral("session-1");
    record.localEndpoint = QStringLiteral("127.0.0.1:2404");
    record.remoteEndpoint = QStringLiteral("127.0.0.2:2404");
    record.direction = index % 2 ? QStringLiteral("TX") : QStringLiteral("RX");
    record.layerKey = QStringLiteral("apdu");
    record.layerLabel = QStringLiteral("APDU");
    record.functionKey = index % 2 ? QStringLiteral("i-format") : QStringLiteral("s-format");
    record.functionLabel = index % 2 ? QStringLiteral("I 格式") : QStringLiteral("S 格式");
    record.summary = QStringLiteral("frame-%1").arg(index);
    record.rawBytes = QByteArray::fromHex(index % 2 ? "680401020304" : "680401000000");
    record.originalByteCount = record.rawBytes.size();
    record.captureLinkType = linkType;
    record.correlationId = correlation;
    record.parseState = QStringLiteral("parsed");
    record.fields = {{QStringLiteral("APCI.Length"), QStringLiteral("4"),
                      QStringLiteral("APDU length"), 0, 1, 1, true}};
    return record;
}
}

class CommunicationLogTest : public QObject
{
    Q_OBJECT

private slots:
    void eventModelFiltersSelectsAndTrims();
    void framePreviewAndHexSearchAreCallerConfigured();
    void rangeSelectionStaysInsideVisibleRows();
    void appendInsertsRowsWithoutResettingModel();
    void captureExportAvailabilityFollowsVisibleFrames();
    void countsNewRecordsUntilAcknowledged();
    void resetFiltersRepublishesScopeOptions();
    void reportsTruncatedFramesAndFrameInterval();
    void navigatesBetweenAnomalies();
    void rebuiltOptionKeysAfterTrim();
    void exportsFilteredRecordsInBackground();
    void pauseBuffersWithoutStoppingCapture();
    void rejectsIncompleteRecords();
    void correlatesEventsAndFrames();
    void followsSelectionWithoutLeakingUnrelatedFrames();
    void evidenceNavigationClearsFiltersAndLocatesFrames();
    void navigatesFromBusinessCorrelationWithinExactSession();
    void navigationPublishesPendingEvidenceUnlessPaused();
    void diagnosticEvidencePreservesUnknownsAndAssociation();
    void frameAssociationRequiresExactScope();
    void exposesDisplayLabelsWithoutChangingFilterKeys();
    void exportsTextJsonPcapAndPcapNg();
    void continuousRecordingWritesRollingJsonLines();
    void qmlFiltersDisplayTheirAppliedValues();
    void qmlFollowAcknowledgesOnlyViewedRecords();
    void loadsReusableQmlPanel();
};

void CommunicationLogTest::frameAssociationRequiresExactScope()
{
    CommunicationLogController controller;
    controller.setBufferingLimits(50, 50, 1);
    auto frame = frameRecord(2);
    QVERIFY(controller.enqueueFrame(frame));
    frame.sessionId = QStringLiteral("session-2");
    QVERIFY(controller.enqueueFrame(frame));
    frame.sessionId = QStringLiteral("session-1");
    frame.channelId = QStringLiteral("ch-b");
    QVERIFY(controller.enqueueFrame(frame));
    QVERIFY(!controller.attachCorrelationToLastFrame("bad", frame.rawBytes, "IEC104", "ch-a", ""));
    QVERIFY(!controller.attachCorrelationToLastFrame("bad", frame.rawBytes, "other", "ch-a", "session-1"));
    QVERIFY(controller.attachCorrelationToLastFrame("pending", frame.rawBytes, "IEC104", "ch-a", "session-1"));
    QVERIFY(!controller.attachCorrelationToLastFrame("conflict", frame.rawBytes, "IEC104", "ch-a", "session-1"));
    QTRY_COMPARE(controller.frameTotalCount(), 3);
    auto records = controller.frameModelObject()->visibleRecords();
    QCOMPARE(records.at(0).correlationId, QStringLiteral("pending"));
    QVERIFY(records.at(1).correlationId.isEmpty());
    QVERIFY(records.at(2).correlationId.isEmpty());
    QVERIFY(controller.attachCorrelationToLastFrame("retained", frame.rawBytes, "IEC104", "ch-a", "session-2"));
    records = controller.frameModelObject()->visibleRecords();
    QCOMPARE(records.at(0).correlationId, QStringLiteral("pending"));
    QCOMPARE(records.at(1).correlationId, QStringLiteral("retained"));
    QVERIFY(records.at(2).correlationId.isEmpty());
    QVERIFY(!controller.attachCorrelationToLastFrame("conflict", frame.rawBytes, "IEC104", "ch-a", "session-2"));
}

void CommunicationLogTest::diagnosticEvidencePreservesUnknownsAndAssociation()
{
    CommunicationLogController controller;
    controller.setBufferingLimits(50, 50, 1);
    auto event = eventRecord(1, "ch-a", "request");
    event.metadata.insert(QStringLiteral("errorCode"), 0);
    QVERIFY(controller.enqueueEvent(event));
    auto tx = frameRecord(1, -1, "request");
    QVERIFY(controller.enqueueFrame(tx));
    auto rx = frameRecord(2, -1, "request");
    QVERIFY(controller.enqueueFrame(rx));
    rx.parseState = QStringLiteral("error");
    rx.parseError = QStringLiteral("invalid response");
    QVERIFY(controller.enqueueFrame(rx));
    rx.parseState = QStringLiteral("notParsed");
    rx.parseError.clear();
    QVERIFY(controller.enqueueFrame(rx));
    rx.sessionId = QStringLiteral("another-session");
    QVERIFY(controller.enqueueFrame(rx));
    QTRY_COMPARE(controller.frameCount(), 5);
    controller.selectEventRow(0);
    auto evidence = controller.selectedEventEvidence();
    QCOMPARE(evidence.value("associatedTx").toInt(), 1);
    QCOMPARE(evidence.value("associatedRx").toInt(), 3);
    QCOMPARE(evidence.value("parsedRx").toInt(), 1);
    QCOMPARE(evidence.value("parseErrorRx").toInt(), 1);
    QCOMPARE(evidence.value("unparsedRx").toInt(), 1);
    const auto fields = evidence.value("contextFields").toList();
    QCOMPARE(fields.size(), 6);
    QCOMPARE(fields.last().toMap().value("value").toString(), QStringLiteral("0"));
    QCOMPARE(fields.at(4).toMap().value("value").toString(), QStringLiteral("未记录"));
    QCOMPARE(evidence.value("diagnosticFields").toList().size(), 5);
    // 未知会话不能借用另一个会话的同名请求；缺失字段仍逐项保留。
    event.sessionId.clear();
    event.metadata.clear();
    QVERIFY(controller.enqueueEvent(event));
    QTRY_COMPARE(controller.eventCount(), 2);
    controller.selectEventRow(1);
    evidence = controller.selectedEventEvidence();
    QCOMPARE(evidence.value("associatedRx").toInt(), 0);
    QCOMPARE(evidence.value("contextFields").toList().size(), 5);
    QVERIFY(evidence.value("diagnosticFields").toList().first().toMap()
        .value("value").toString().contains(QStringLiteral("无法统计")));
}

void CommunicationLogTest::evidenceNavigationClearsFiltersAndLocatesFrames()
{
    CommunicationLogController controller;
    controller.setBufferingLimits(50, 50, 1);
    QVERIFY(controller.enqueueEvent(eventRecord(10, "ch-a", "request")));
    auto noSession = eventRecord(11, "ch-a", "request");
    noSession.sessionId.clear();
    QVERIFY(controller.enqueueEvent(noSession));
    for (int i : {0, 9, 11, 20}) {
        QVERIFY(controller.enqueueFrame(frameRecord(i, -1, i == 9 ? "request" : "other")));
    }
    auto foreign = frameRecord(10, -1, "request");
    foreign.sessionId = "session-2";
    QVERIFY(controller.enqueueFrame(foreign));
    foreign.sessionId = "session-1";
    foreign.protocol = "Modbus";
    QVERIFY(controller.enqueueFrame(foreign));
    QTRY_COMPARE(controller.frameTotalCount(), 6);
    QTRY_COMPARE(controller.eventTotalCount(), 2);
    controller.selectEventRow(0);
    QSignalSpy views(&controller, &CommunicationLogController::viewRequested);
    QSignalSpy positions(&controller, &CommunicationLogController::frameRowRequested);
    controller.showRelatedFrames();
    QCOMPARE(controller.frameCount(), 1);
    QCOMPARE(controller.eventCount(), 2);
    QVERIFY(controller.sessionFilter().isEmpty());
    QVERIFY(controller.channelFilter().isEmpty());
    QCOMPARE(views.last().at(0).toInt(), 1);
    QCOMPARE(positions.last().at(0).toInt(), 0);
    QCOMPARE(controller.selectedFrameSummary(), QStringLiteral("frame-9"));
    // Repeated navigation must clear filters even when the range is unchanged.
    controller.setFrameSearchText("missing");
    controller.setFrameDirectionFilter("RX");
    controller.showRelatedFrames();
    QCOMPARE(controller.frameCount(), 1);
    QCOMPARE(controller.frameSearchText(), QString());
    QCOMPARE(controller.frameDirectionFilter(), QString());
    QCOMPARE(positions.count(), 2);
    controller.showSessionFrames();
    QCOMPARE(controller.frameCount(), 4);
    QCOMPARE(positions.last().at(0).toInt(), 1); // Tie: earlier retained row.
    QCOMPARE(controller.selectedFrameSummary(), QStringLiteral("frame-9"));
    controller.setFrameSearchText("missing");
    controller.setEventSearchText("missing");
    controller.showSessionFrames();
    QCOMPARE(controller.frameCount(), 4);
    QCOMPARE(controller.eventSearchText(), QStringLiteral("missing"));
    QCOMPARE(controller.frameSearchText(), QString());
    controller.resetEventFilters();
    QCOMPARE(controller.frameViewScope(), QStringLiteral("session"));
    QCOMPARE(controller.eventCount(), 2);
    // 新的无会话遥信/遥测事件不能被报文导航隐藏。
    noSession.summary = QStringLiteral("遥测上送已提交");
    QVERIFY(controller.enqueueEvent(noSession));
    QTRY_COMPARE(controller.eventCount(), 3);
    controller.setEventCategoryFilter("missing");
    QCOMPARE(controller.eventCount(), 0);
    controller.resetEventFilters();
    QCOMPARE(controller.eventCount(), 3);
    controller.setFrameViewScope("all");
    QCOMPARE(controller.frameCount(), 6);
    controller.showSessionFrames();
    QCOMPARE(controller.selectedEventEvidence().value("associatedTx").toInt(), 1);
    controller.setFrameViewScope("received");
    QCOMPARE(controller.frameViewScope(), QStringLiteral("session")); // Removed scope rejected.
    controller.selectEventRow(1);
    const int before = positions.count();
    controller.showSessionFrames();
    QCOMPARE(positions.count(), before);
    QVERIFY(!controller.errorMessage().isEmpty());
    QCOMPARE(controller.frameCount(), 0);
    controller.selectEventRow(0);
    controller.clearFrames();
    controller.showRelatedFrames();
    QCOMPARE(controller.frameCount(), 0);
    QCOMPARE(positions.last().at(0).toInt(), -1);
    QVERIFY(controller.selectedFrameSummary().isEmpty());
    QVERIFY(controller.errorMessage().isEmpty());
    controller.clearEvents();
    controller.showSessionFrames();
    QVERIFY(!controller.errorMessage().isEmpty());
    controller.resetFilters();
    QCOMPARE(controller.frameViewScope(), QStringLiteral("all"));
}

void CommunicationLogTest::navigatesFromBusinessCorrelationWithinExactSession()
{
    CommunicationLogController controller;
    controller.setBufferingLimits(20, 20, 1);
    auto otherEvent = eventRecord(1, "ch-a", "same-correlation");
    auto targetEvent = eventRecord(2, "ch-a", "same-correlation");
    targetEvent.sessionId = QStringLiteral("session-2");
    targetEvent.remoteEndpoint = QStringLiteral("10.0.0.2:2404");
    QVERIFY(controller.enqueueEvent(otherEvent));
    QVERIFY(controller.enqueueEvent(targetEvent));
    auto otherFrame = frameRecord(1, -1, "same-correlation");
    auto targetFrame = frameRecord(2, -1, "same-correlation");
    targetFrame.sessionId = QStringLiteral("session-2");
    QVERIFY(controller.enqueueFrame(otherFrame));
    QVERIFY(controller.enqueueFrame(targetFrame));
    QTRY_COMPARE(controller.eventTotalCount(), 2);
    QTRY_COMPARE(controller.frameTotalCount(), 2);

    controller.setEventSearchText(QStringLiteral("missing"));
    controller.setFrameSearchText(QStringLiteral("missing"));
    QVERIFY(!controller.navigateToRelatedFrames("IEC104", "ch-a", "session-3", "same-correlation"));
    QCOMPARE(controller.eventSearchText(), QStringLiteral("missing"));
    QVERIFY(!controller.navigateToRelatedFrames("IEC104", "ch-a", "", "same-correlation"));
    QCOMPARE(controller.frameSearchText(), QStringLiteral("missing"));

    QSignalSpy eventPositions(&controller, &CommunicationLogController::eventRowRequested);
    QSignalSpy framePositions(&controller, &CommunicationLogController::frameRowRequested);
    QVERIFY(controller.navigateToRelatedFrames("IEC104", "ch-a", "session-2", "same-correlation"));
    QCOMPARE(controller.sessionFilter(), QStringLiteral("session-2"));
    QCOMPARE(controller.eventSearchText(), QString());
    QCOMPARE(controller.frameSearchText(), QString());
    QCOMPARE(controller.selectedEventData().value("summary").toString(), QStringLiteral("event-2"));
    QCOMPARE(controller.frameViewScope(), QStringLiteral("related"));
    QCOMPARE(controller.frameCount(), 1);
    QCOMPARE(controller.selectedFrameSummary(), QStringLiteral("frame-2"));
    QCOMPARE(eventPositions.size(), 1);
    QCOMPARE(framePositions.size(), 1);
}

void CommunicationLogTest::navigationPublishesPendingEvidenceUnlessPaused()
{
    CommunicationLogController controller;
    controller.setBufferingLimits(20, 20, 1000);
    QVERIFY(controller.enqueueEvent(eventRecord(1, "ch-a", "new-soe")));
    QVERIFY(controller.enqueueFrame(frameRecord(1, -1, "new-soe")));
    QCOMPARE(controller.frameTotalCount(), 0);

    controller.setPaused(true);
    QVERIFY(!controller.navigateToRelatedFrames("IEC104", "ch-a", "session-1", "new-soe"));
    QCOMPARE(controller.frameTotalCount(), 0);
    QCOMPARE(controller.pendingFrameCount(), 1);

    controller.setPaused(false);
    QVERIFY(controller.navigateToRelatedFrames("IEC104", "ch-a", "session-1", "new-soe"));
    QCOMPARE(controller.selectedFrameSummary(), QStringLiteral("frame-1"));
    QCOMPARE(controller.pendingFrameCount(), 0);
}

void CommunicationLogTest::eventModelFiltersSelectsAndTrims()
{
    CommunicationEventModel model;
    model.setCapacity(5, 3);
    QVector<CommunicationEventRecord> records;
    for (int i = 0; i < 6; ++i) {
        auto record = eventRecord(i, i == 5 ? QStringLiteral("ch-b")
                                            : QStringLiteral("ch-a"));
        record.sequence = quint64(i + 1);
        records.append(record);
    }
    model.appendBatch(records);
    QCOMPARE(model.totalCount(), 3);
    QCOMPARE(model.discardedCount(), quint64(3));
    QCOMPARE(model.recordAt(0)->sequence, quint64(4));

    model.setScopeFilter(QStringLiteral("ch-b"), {});
    QCOMPARE(model.rowCount(), 1);
    model.setScopeFilter({}, {});
    model.setSearchText(QStringLiteral("detail-4"));
    QCOMPARE(model.rowCount(), 1);
    model.setSearchText({});
    model.selectRow(0);
    model.selectRow(2, CommunicationEventModel::RangeSelection);
    QCOMPARE(model.selectedCount(), 3);
}

void CommunicationLogTest::framePreviewAndHexSearchAreCallerConfigured()
{
    ProtocolFrameModel model;
    auto record = frameRecord(1);
    record.sequence = 1;
    model.appendBatch({record});
    QCOMPARE(model.previewByteLimit(), 0);
    QCOMPARE(model.data(model.index(0), ProtocolFrameModel::PreviewHexRole).toString(),
             QString());
    QVERIFY(model.data(model.index(0), ProtocolFrameModel::PreviewTruncatedRole).toBool());

    model.setPreviewByteLimit(4);
    QCOMPARE(model.data(model.index(0), ProtocolFrameModel::PreviewHexRole).toString(),
             QStringLiteral("68 04 01 02"));
    QVERIFY(model.data(model.index(0), ProtocolFrameModel::PreviewTruncatedRole).toBool());
    model.setSearchText(QStringLiteral("68 04 01 02"));
    QCOMPARE(model.rowCount(), 1);
    model.setSearchText(QStringLiteral("DE AD BE EF"));
    QCOMPARE(model.rowCount(), 0);
}

void CommunicationLogTest::pauseBuffersWithoutStoppingCapture()
{
    CommunicationLogController controller;
    controller.setBufferingLimits(3, 2, 1);
    controller.setPaused(true);
    QCOMPARE(controller.statusMessage(), QStringLiteral("已暂停显示，通信采集继续"));
    for (int i = 0; i < 5; ++i)
        QVERIFY(controller.enqueueEvent(eventRecord(i)));
    QCOMPARE(controller.eventTotalCount(), 0);
    QCOMPARE(controller.pendingEventCount(), 3);
    QCOMPARE(controller.newEventCount(), quint64(5));
    QCOMPARE(controller.omittedEventCount(), quint64(2));
    QCOMPARE(controller.queueOmittedCount(), quint64(2));
    QCOMPARE(controller.cacheEvictedCount(), quint64(0));

    controller.setPaused(false);
    QCOMPARE(controller.statusMessage(), QStringLiteral("已恢复显示"));
    QTRY_COMPARE_WITH_TIMEOUT(controller.pendingEventCount(), 0, 1000);
    QCOMPARE(controller.eventTotalCount(), 3);
    controller.acknowledgePendingCounts();
    QCOMPARE(controller.newEventCount(), quint64(0));

    controller.setPaused(true);
    QVERIFY(controller.enqueueEvent(eventRecord(9)));
    controller.clearEvents();
    controller.setPaused(false);
    QTest::qWait(20);
    QCOMPARE(controller.eventTotalCount(), 0);

    controller.eventModelObject()->setCapacity(2, 1);
    controller.setBufferingLimits(10, 10, 1);
    for (int i = 0; i < 3; ++i)
        QVERIFY(controller.enqueueEvent(eventRecord(i)));
    QTRY_VERIFY(controller.cacheEvictedCount() > 0);
    QCOMPARE(controller.queueOmittedCount(), quint64(0));
    QCOMPARE(controller.omittedEventCount(), controller.cacheEvictedCount());
}

void CommunicationLogTest::rejectsIncompleteRecords()
{
    CommunicationLogController controller;
    CommunicationEventRecord invalidEvent;
    QVERIFY(!controller.enqueueEvent(invalidEvent));
    QVERIFY(controller.errorMessage().contains(QStringLiteral("协议")));

    auto invalidFrame = frameRecord(1);
    invalidFrame.direction = QStringLiteral("sideways");
    QVERIFY(!controller.enqueueFrame(invalidFrame));
    QVERIFY(controller.errorMessage().contains(QStringLiteral("方向")));
    const QString error = controller.errorMessage();
    QVERIFY(controller.enqueueEvent(eventRecord(1)));
    QVERIFY(controller.enqueueFrame(frameRecord(1)));
    QCOMPARE(controller.errorMessage(), error);
    controller.dismissErrorMessage();
    QVERIFY(controller.errorMessage().isEmpty());
}

void CommunicationLogTest::rangeSelectionStaysInsideVisibleRows()
{
    CommunicationEventModel events;
    QVector<CommunicationEventRecord> records;
    for (int i = 0; i < 6; ++i) {
        auto record = eventRecord(i);
        record.sequence = quint64(i + 1);
        records.append(record);
    }
    events.appendBatch(records);
    events.selectRow(5);
    QCOMPARE(events.selectedCount(), 1);

    // 搜索把可见行收缩到 1 行后，旧锚点不得让范围选择访问越界行。
    events.setSearchText(QStringLiteral("detail-1"));
    QCOMPARE(events.rowCount(), 1);
    events.selectRow(0, CommunicationEventModel::RangeSelection);
    QCOMPARE(events.selectedCount(), 1);

    ProtocolFrameModel frames;
    auto first = frameRecord(1);
    first.sequence = 1;
    auto second = frameRecord(2);
    second.sequence = 2;
    frames.appendBatch({first, second});
    frames.selectRow(1);
    frames.setSearchText(QStringLiteral("frame-1"));
    QCOMPARE(frames.rowCount(), 1);
    frames.selectRow(0, ProtocolFrameModel::RangeSelection);
    QCOMPARE(frames.selectedCount(), 1);
}

void CommunicationLogTest::appendInsertsRowsWithoutResettingModel()
{
    CommunicationEventModel events;
    events.setCapacity(6, 4);
    QVector<CommunicationEventRecord> records;
    for (int i = 0; i < 3; ++i) {
        auto record = eventRecord(i);
        record.sequence = quint64(i + 1);
        records.append(record);
    }
    events.appendBatch(records);
    events.selectRow(0);

    // 只追加不裁剪时必须是增量插入：整表 reset 会重建委托并打断滚动与键盘当前项。
    QSignalSpy inserted(&events, &QAbstractItemModel::rowsInserted);
    QSignalSpy reset(&events, &QAbstractItemModel::modelReset);
    auto extra = eventRecord(3);
    extra.sequence = 4;
    events.appendBatch({extra});
    QCOMPARE(inserted.count(), 1);
    QCOMPARE(reset.count(), 0);
    QCOMPARE(events.rowCount(), 4);
    QCOMPARE(events.selectedCount(), 1);
    QVERIFY(events.recordAt(3));
    QCOMPARE(events.recordAt(3)->sequence, quint64(4));

    // 容量裁剪会移动全部可见行下标，此时必须整体重建。
    QVector<CommunicationEventRecord> overflow;
    for (int i = 0; i < 5; ++i) {
        auto record = eventRecord(i + 10);
        record.sequence = quint64(i + 10);
        overflow.append(record);
    }
    events.appendBatch(overflow);
    QCOMPARE(events.totalCount(), 4);
    QVERIFY(reset.count() >= 1);
}

void CommunicationLogTest::captureExportAvailabilityFollowsVisibleFrames()
{
    ProtocolFrameModel frames;
    auto capable = frameRecord(1, 1);
    capable.sequence = 1;
    frames.appendBatch({capable});
    QVERIFY(frames.captureExportAvailable());
    QVERIFY(frames.pcapExportAvailable());

    auto linkless = frameRecord(2, -1);
    linkless.sequence = 2;
    frames.appendBatch({linkless});
    QVERIFY(!frames.captureExportAvailable());
    QVERIFY(!frames.pcapExportAvailable());

    frames.setSequenceFilter({1});
    QVERIFY(frames.captureExportAvailable());
    QVERIFY(frames.pcapExportAvailable());

    auto mixed = frameRecord(3, 147);
    mixed.sequence = 3;
    frames.appendBatch({mixed});
    frames.setSequenceFilter({1, 3});
    QVERIFY(frames.captureExportAvailable());
    QVERIFY(!frames.pcapExportAvailable());

    frames.clear();
    QVERIFY(!frames.captureExportAvailable());
    QVERIFY(!frames.pcapExportAvailable());
}

void CommunicationLogTest::countsNewRecordsUntilAcknowledged()
{
    CommunicationLogController controller;
    controller.setBufferingLimits(20, 20, 1);
    QVERIFY(controller.enqueueEvent(eventRecord(1)));
    QVERIFY(controller.enqueueFrame(frameRecord(1)));
    // 新增数不只在暂停显示时累加：面板向上滚动暂停跟随时同样要提示有 N 条新消息。
    QCOMPARE(controller.newEventCount(), quint64(1));
    QCOMPARE(controller.newFrameCount(), quint64(1));
    controller.acknowledgePendingCounts();
    QCOMPARE(controller.newEventCount(), quint64(0));
    QCOMPARE(controller.newFrameCount(), quint64(0));
    QTRY_COMPARE_WITH_TIMEOUT(controller.eventTotalCount(), 1, 1000);
    QTRY_COMPARE_WITH_TIMEOUT(controller.frameTotalCount(), 1, 1000);
}

void CommunicationLogTest::resetFiltersRepublishesScopeOptions()
{
    CommunicationLogController controller;
    controller.setBufferingLimits(20, 20, 1);
    QVERIFY(controller.enqueueEvent(eventRecord(1)));
    QVERIFY(controller.enqueueFrame(frameRecord(1)));
    QTRY_COMPARE_WITH_TIMEOUT(controller.eventTotalCount(), 1, 1000);
    QTRY_COMPARE_WITH_TIMEOUT(controller.frameTotalCount(), 1, 1000);

    controller.setChannelFilter(QStringLiteral("ch-a"));
    controller.setSessionFilter(QStringLiteral("session-1"));
    controller.setEventSearchText(QStringLiteral("event-1"));
    QCOMPARE(controller.eventCount(), 1);

    QSignalSpy optionsSpy(&controller, &CommunicationLogController::optionsChanged);
    controller.resetFilters();
    QVERIFY(controller.channelFilter().isEmpty());
    QVERIFY(controller.sessionFilter().isEmpty());
    QVERIFY(controller.eventSearchText().isEmpty());
    // 会话选项按当前通道生成，重置通道后必须重新发布选项通知。
    QVERIFY(optionsSpy.count() >= 1);
    QCOMPARE(controller.eventCount(), 1);
    QCOMPARE(controller.frameCount(), 1);
}

void CommunicationLogTest::reportsTruncatedFramesAndFrameInterval()
{
    CommunicationLogController controller;
    controller.setBufferingLimits(20, 20, 1);
    auto truncated = frameRecord(1, -1);
    truncated.fullDataAvailable = false;
    truncated.rawBytes = QByteArray(8, 'A');
    truncated.originalByteCount = 4096;
    QVERIFY(controller.enqueueFrame(truncated));
    QVERIFY(controller.enqueueFrame(frameRecord(2, 1)));
    QTRY_COMPARE_WITH_TIMEOUT(controller.frameTotalCount(), 2, 1000);

    // 截断报文必须能被界面识别，避免把部分字节当作完整报文展示。
    controller.selectFrameRow(0);
    QVERIFY(!controller.selectedFrameFullDataAvailable());
    QCOMPARE(controller.selectedFrameCapturedBytes(), 8);
    QCOMPARE(controller.selectedFrameByteCount(), 4096);
    // 首条可见报文没有可比对象。
    QCOMPARE(controller.selectedFrameIntervalUs(), qint64(-1));

    // 控制器的单调时钟会为未提供偏移的记录补齐，因此相邻帧间隔可用。
    controller.selectFrameRow(1);
    QVERIFY(controller.selectedFrameFullDataAvailable());
    QVERIFY(controller.selectedFrameIntervalUs() >= 0);
}

void CommunicationLogTest::navigatesBetweenAnomalies()
{
    CommunicationLogController controller;
    controller.setBufferingLimits(20, 20, 1);
    for (int i = 0; i < 5; ++i)
        QVERIFY(controller.enqueueEvent(eventRecord(i)));
    QTRY_COMPARE_WITH_TIMEOUT(controller.eventTotalCount(), 5, 1000);

    QSignalSpy rowSpy(&controller, &CommunicationLogController::eventRowRequested);
    // eventRecord 的严重级别按下标奇偶交替：奇数为 warning。
    QVERIFY(controller.selectAdjacentAnomaly(true));
    QCOMPARE(rowSpy.count(), 1);
    QCOMPARE(rowSpy.at(0).at(0).toInt(), 1);
    QCOMPARE(controller.selectedEventSummary(), QStringLiteral("event-1"));

    QVERIFY(controller.selectAdjacentAnomaly(true));
    QCOMPARE(rowSpy.count(), 2);
    QCOMPARE(rowSpy.at(1).at(0).toInt(), 3);

    // 到边界后不回绕。
    QVERIFY(!controller.selectAdjacentAnomaly(true));
    QCOMPARE(rowSpy.count(), 2);

    QVERIFY(controller.selectAdjacentAnomaly(false));
    QCOMPARE(rowSpy.count(), 3);
    QCOMPARE(rowSpy.at(2).at(0).toInt(), 1);
}

void CommunicationLogTest::rebuiltOptionKeysAfterTrim()
{
    CommunicationEventModel model;
    model.setCapacity(4, 2);
    QVector<CommunicationEventRecord> records;
    for (int i = 0; i < 3; ++i) {
        auto record = eventRecord(i, QStringLiteral("ch-a"));
        record.sequence = quint64(i + 1);
        records.append(record);
    }
    auto other = eventRecord(9, QStringLiteral("ch-b"));
    other.sequence = 4;
    records.append(other);
    model.appendBatch(records);
    QCOMPARE(model.channelOptions(),
             QStringList({QStringLiteral("ch-a"), QStringLiteral("ch-b")}));

    // 追加触发容量裁剪：只保留最近 2 条，ch-b 记录被裁掉，选项随之收缩。
    QVector<CommunicationEventRecord> more;
    for (int i = 0; i < 2; ++i) {
        auto record = eventRecord(i + 20, QStringLiteral("ch-a"));
        record.sequence = quint64(i + 5);
        more.append(record);
    }
    model.appendBatch(more);
    QCOMPARE(model.totalCount(), 2);
    QCOMPARE(model.channelOptions(), QStringList({QStringLiteral("ch-a")}));

    // ch-b 再次出现时必须重新发布选项通知，否则 QML 下拉会缺少该通道。
    QSignalSpy optionsSpy(&model, &CommunicationEventModel::optionsChanged);
    auto again = eventRecord(30, QStringLiteral("ch-b"));
    again.sequence = 7;
    model.appendBatch({again});
    QCOMPARE(optionsSpy.count(), 1);
    QCOMPARE(model.channelOptions(),
             QStringList({QStringLiteral("ch-a"), QStringLiteral("ch-b")}));
}

void CommunicationLogTest::exportsFilteredRecordsInBackground()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    CommunicationLogController controller;
    controller.setBufferingLimits(20, 20, 1);
    QVERIFY(controller.enqueueFrame(frameRecord(1, 1)));
    QTRY_COMPARE_WITH_TIMEOUT(controller.frameTotalCount(), 1, 1000);

    const QString path = directory.filePath(QStringLiteral("frames.json"));
    QVERIFY(controller.exportCurrent(QStringLiteral("frames"),
                                     QUrl::fromLocalFile(path), QStringLiteral("json")));
    QVERIFY(controller.exporting());
    QTRY_VERIFY_WITH_TIMEOUT(!controller.exporting(), 5000);
    QVERIFY2(controller.errorMessage().isEmpty(), qPrintable(controller.errorMessage()));
    // 成功消息按平台习惯显示原生分隔符路径，比较时做同样归一。
    QVERIFY(controller.statusMessage()
                .contains(QDir::toNativeSeparators(path)));
    QFile exported(path);
    QVERIFY(exported.open(QIODevice::ReadOnly));
    QVERIFY(exported.readAll().contains("frame-1"));

    // 校验失败仍立即返回，不进入后台任务。
    controller.clearFrames();
    QVERIFY(!controller.exportCurrent(QStringLiteral("frames"),
                                      QUrl::fromLocalFile(path), QStringLiteral("json")));
    QVERIFY(!controller.exporting());
    QVERIFY(!controller.errorMessage().isEmpty());
}

void CommunicationLogTest::correlatesEventsAndFrames()
{
    CommunicationLogController controller;
    controller.setBufferingLimits(20, 20, 1);
    QVERIFY(controller.enqueueEvent(eventRecord(1, QStringLiteral("ch-a"),
                                                 QStringLiteral("corr-7"))));
    QVERIFY(controller.enqueueEvent(eventRecord(2)));
    QVERIFY(controller.enqueueFrame(frameRecord(1, 1, QStringLiteral("corr-7"))));
    QVERIFY(controller.enqueueFrame(frameRecord(2)));
    QTRY_COMPARE_WITH_TIMEOUT(controller.eventTotalCount(), 2, 1000);
    QTRY_COMPARE_WITH_TIMEOUT(controller.frameTotalCount(), 2, 1000);

    controller.selectEventRow(0);
    QCOMPARE(controller.selectedEventCorrelationId(), QStringLiteral("corr-7"));
    controller.showRelatedFrames();
    QCOMPARE(controller.frameCount(), 1);
    QSignalSpy viewSpy(&controller, &CommunicationLogController::viewRequested);
    controller.selectFrameRow(0);
    QCOMPARE(controller.fieldModel()->rowCount(), 1);
    controller.showRelatedEvents();
    QCOMPARE(controller.eventCount(), 1);
    QCOMPARE(viewSpy.count(), 1);

    CommunicationLogController idController;
    idController.setBufferingLimits(20, 20, 1);
    auto eventWithIds = eventRecord(3);
    eventWithIds.relatedFrameIds = {2};
    QVERIFY(idController.enqueueEvent(eventWithIds));
    QVERIFY(idController.enqueueFrame(frameRecord(3)));
    QVERIFY(idController.enqueueFrame(frameRecord(4)));
    QTRY_COMPARE_WITH_TIMEOUT(idController.frameTotalCount(), 2, 1000);
    idController.selectEventRow(0);
    idController.showRelatedFrames();
    QCOMPARE(idController.frameCount(), 1);
    QCOMPARE(idController.frameModelObject()->recordAt(0)->sequence, quint64(2));
}

void CommunicationLogTest::followsSelectionWithoutLeakingUnrelatedFrames()
{
    CommunicationLogController controller;
    controller.setBufferingLimits(30, 30, 1);
    QVERIFY(controller.enqueueEvent(eventRecord(1, "ch-a", "same-id")));
    QVERIFY(controller.enqueueEvent(eventRecord(2)));
    auto bySequence = eventRecord(3);
    bySequence.relatedFrameIds = {2};
    QVERIFY(controller.enqueueEvent(bySequence));
    QVERIFY(controller.enqueueFrame(frameRecord(1, 1, "same-id")));
    QVERIFY(controller.enqueueFrame(frameRecord(2)));
    auto otherSession = frameRecord(3, 1, "same-id");
    otherSession.sessionId = "session-2";
    QVERIFY(controller.enqueueFrame(otherSession));
    auto otherProtocol = frameRecord(4, 1, "same-id");
    otherProtocol.protocol = "IEC61850";
    QVERIFY(controller.enqueueFrame(otherProtocol));
    QTRY_COMPARE(controller.frameTotalCount(), 4);
    controller.setFollowSelectedEvent(true);
    QCOMPARE(controller.frameCount(), 0);
    controller.selectEventRow(0);
    QCOMPARE(controller.frameCount(), 1);
    QVERIFY(controller.selectedEventContext().contains("IEC104"));
    QVERIFY(controller.selectedEventContext().contains("session-1"));
    controller.selectFrameRow(0);
    const auto selected = controller.selectedFrameSummary();
    QVERIFY(controller.enqueueEvent(eventRecord(4)));
    QTRY_COMPARE(controller.eventTotalCount(), 4);
    QCOMPARE(controller.selectedFrameSummary(), selected);
    controller.selectEventRow(1);
    QCOMPARE(controller.frameCount(), 0);
    QVERIFY(controller.selectedFrameSummary().isEmpty());
    controller.selectEventRow(2);
    QCOMPARE(controller.frameCount(), 1);
    QCOMPARE(controller.frameModelObject()->recordAt(0)->sequence, quint64(2));
    controller.selectEventRow(-1);
    QCOMPARE(controller.frameCount(), 0);
    QVERIFY(controller.selectedEventContext().isEmpty());
    controller.clearCorrelationFilter();
    QVERIFY(!controller.followSelectedEvent());
    QCOMPARE(controller.frameCount(), 4);
    controller.selectEventRow(0);
    controller.setFollowSelectedEvent(true);
    controller.clearEvents();
    QCOMPARE(controller.frameCount(), 0);
    controller.resetFilters();
    QCOMPARE(controller.frameCount(), 4);
    controller.setFollowSelectedEvent(true);
    controller.clearFrames();
    QCOMPARE(controller.frameCount(), 0);
}

void CommunicationLogTest::exposesDisplayLabelsWithoutChangingFilterKeys()
{
    CommunicationLogController controller;
    controller.setBufferingLimits(20, 20, 1);
    QVERIFY(controller.enqueueEvent(eventRecord(1)));
    QVERIFY(controller.enqueueFrame(frameRecord(1)));
    QTRY_COMPARE(controller.frameTotalCount(), 1);
    QCOMPARE(controller.eventCategoryLabels().value("state").toString(), QStringLiteral("状态"));
    QCOMPARE(controller.frameFunctionLabels().value("i-format").toString(), QStringLiteral("I 格式"));
    QVERIFY(controller.sessionLabels().value("session-1").toString().contains("127.0.0.2:2404"));
    controller.setEventCategoryFilter("state");
    QCOMPARE(controller.eventCount(), 1);
    controller.setEventCategoryFilter("missing");
    QCOMPARE(controller.eventCount(), 0);
    QCOMPARE(controller.eventCategoryLabels().value("state").toString(), QStringLiteral("状态"));
    controller.clearEvents();
    QVERIFY(controller.eventCategoryLabels().isEmpty());
}

void CommunicationLogTest::exportsTextJsonPcapAndPcapNg()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QVector<CommunicationEventRecord> events = {eventRecord(1)};
    const QVector<ProtocolFrameRecord> frames = {frameRecord(1), frameRecord(2)};
    QString error;
    QVERIFY(!CommunicationLogExporter::formatFromName(QStringLiteral("json"), nullptr));

    const QString textPath = directory.filePath(QStringLiteral("events.txt"));
    QVERIFY(CommunicationLogExporter::exportEvents(
        events, textPath, CommunicationLogExporter::Format::Text, &error));
    QFile textFile(textPath);
    QVERIFY(textFile.open(QIODevice::ReadOnly));
    QVERIFY(textFile.readAll().contains("event-1"));

    const QString jsonPath = directory.filePath(QStringLiteral("frames.json"));
    QVERIFY(CommunicationLogExporter::exportFrames(
        frames, jsonPath, CommunicationLogExporter::Format::Json, &error));
    QFile jsonFile(jsonPath);
    QVERIFY(jsonFile.open(QIODevice::ReadOnly));
    const auto json = QJsonDocument::fromJson(jsonFile.readAll());
    QVERIFY(json.isArray());
    QCOMPARE(json.array().size(), 2);

    const QString pcapPath = directory.filePath(QStringLiteral("frames.pcap"));
    QVERIFY(CommunicationLogExporter::exportFrames(
        frames, pcapPath, CommunicationLogExporter::Format::Pcap, &error));
    QFile pcapFile(pcapPath);
    QVERIFY(pcapFile.open(QIODevice::ReadOnly));
    QCOMPARE(pcapFile.read(4).toHex(), QByteArray("d4c3b2a1"));

    auto mixedFrames = frames;
    mixedFrames[1].captureLinkType = 147;
    QVERIFY(!CommunicationLogExporter::exportFrames(
        mixedFrames, pcapPath, CommunicationLogExporter::Format::Pcap, &error));
    QVERIFY(error.contains(QStringLiteral("PCAPNG")));

    const QString pcapNgPath = directory.filePath(QStringLiteral("frames.pcapng"));
    QVERIFY(CommunicationLogExporter::exportFrames(
        mixedFrames, pcapNgPath, CommunicationLogExporter::Format::PcapNg, &error));
    QFile pcapNgFile(pcapNgPath);
    QVERIFY(pcapNgFile.open(QIODevice::ReadOnly));
    QCOMPARE(pcapNgFile.read(4).toHex(), QByteArray("0a0d0d0a"));

    auto incomplete = frameRecord(3);
    incomplete.fullDataAvailable = false;
    QVERIFY(!CommunicationLogExporter::exportFrames(
        {incomplete}, pcapNgPath, CommunicationLogExporter::Format::PcapNg, &error));
    QVERIFY(error.contains(QStringLiteral("完整原始帧")));
}

void CommunicationLogTest::continuousRecordingWritesRollingJsonLines()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    // 分卷阈值属于设置项：测试调小后才能在少量记录内验证滚动。
    {
        QSettings settings;
        settings.beginGroup(QStringLiteral("communicationlog"));
        // 64 KiB 与生产下限一致；下面用一条 30 KB 原始报文触发分卷。
        settings.setValue(QStringLiteral("recordingPartBytes"), 64 * 1024);
        settings.endGroup();
        settings.sync();
    }

    CommunicationLogController controller;
    controller.setBufferingLimits(2, 2, 1);
    controller.setExportDirectory(QUrl::fromLocalFile(directory.path()));
    QCOMPARE(controller.startRecording(), QString());
    QVERIFY(controller.recording());
    QVERIFY(controller.recordingDirectory().startsWith(directory.path()));

    // 保留上限与暂停显示都不影响录制：这正是长时故障复现需要的完整时间线。
    controller.setPaused(true);
    ProtocolFrameRecord largeFrame = frameRecord(1);
    largeFrame.rawBytes = QByteArray(30 * 1024, char(0x5a));
    largeFrame.originalByteCount = largeFrame.rawBytes.size();
    QVERIFY(controller.enqueueEvent(eventRecord(1)));
    QVERIFY(controller.enqueueFrame(largeFrame));
    QVERIFY(controller.enqueueEvent(eventRecord(2)));

    QTRY_COMPARE(controller.recordingLineCount(), 3);
    controller.stopRecording();
    QVERIFY(!controller.recording());
    QVERIFY(controller.recordingSummary().contains(QStringLiteral("3 条记录")));

    const QDir sessionDir(controller.recordingDirectory());
    const QStringList parts = sessionDir.entryList({QStringLiteral("part-*.jsonl")},
                                                   QDir::Files, QDir::Name);
    QVERIFY2(parts.size() >= 2, qPrintable(parts.join(QLatin1Char(','))));

    QStringList lines;
    for (const QString &part : parts) {
        QFile file(sessionDir.filePath(part));
        QVERIFY(file.open(QIODevice::ReadOnly));
        for (const QByteArray &line : file.readAll().split('\n')) {
            if (!line.trimmed().isEmpty())
                lines.append(QString::fromUtf8(line));
        }
    }
    QCOMPARE(lines.size(), 3);
    bool sawEvent = false;
    bool sawFrame = false;
    for (const QString &line : lines) {
        const QJsonObject object = QJsonDocument::fromJson(line.toUtf8()).object();
        const QString kind = object.value(QStringLiteral("kind")).toString();
        sawEvent = sawEvent || kind == QStringLiteral("event");
        sawFrame = sawFrame || kind == QStringLiteral("frame");
        QVERIFY(object.value(QStringLiteral("record")).isObject());
    }
    QVERIFY(sawEvent);
    QVERIFY(sawFrame);

    // 会话摘要记录分卷数、行数与丢弃计数，事后能核对证据是否完整。
    QFile session(sessionDir.filePath(QStringLiteral("session.json")));
    QVERIFY(session.open(QIODevice::ReadOnly));
    const QJsonObject meta = QJsonDocument::fromJson(session.readAll()).object();
    QCOMPARE(meta.value(QStringLiteral("lines")).toInt(), 3);
    QCOMPARE(meta.value(QStringLiteral("dropped")).toInt(), 0);
    QVERIFY(meta.value(QStringLiteral("parts")).toInt() >= 2);
    QVERIFY(!meta.value(QStringLiteral("startedAtUtc")).toString().isEmpty());
    QVERIFY(!meta.value(QStringLiteral("finishedAtUtc")).toString().isEmpty());
}

void CommunicationLogTest::qmlFiltersDisplayTheirAppliedValues()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/Services/CommunicationLogPanel.qml")));
    QScopedPointer<QObject> panelObject(component.create());
    QVERIFY2(panelObject, qPrintable(component.errorString()));
    auto *panel = qobject_cast<QQuickItem *>(panelObject.data());
    QVERIFY(panel);
    panel->setSize(QSizeF(1280, 720));
    auto *controller = panel->findChild<CommunicationLogController *>();
    auto *direction = panel->findChild<QObject *>(QStringLiteral("cmb_communicationlog_direction"));
    auto *scope = panel->findChild<QObject *>(QStringLiteral("lbl_communicationlog_framescope"));
    QVERIFY(controller && direction && scope);
    controller->setBufferingLimits(20, 20, 1);
    QVERIFY(controller->enqueueEvent(eventRecord(1)));
    QVERIFY(controller->enqueueFrame(frameRecord(1)));
    QVERIFY(controller->enqueueFrame(frameRecord(2)));
    QTRY_COMPARE(controller->frameCount(), 2);
    QTRY_COMPARE(controller->eventCount(), 1);

    // 同一个筛选值同时决定模型与控件选择，不能实际只看发送而界面显示全部方向。
    QVERIFY(QMetaObject::invokeMethod(direction, "chosen", Q_ARG(QString, QStringLiteral("TX"))));
    QCOMPARE(controller->frameDirectionFilter(), QStringLiteral("TX"));
    QCOMPARE(controller->frameCount(), 1);
    QCOMPARE(direction->property("currentIndex").toInt(), 1);
    QCOMPARE(controller->frameModelObject()->recordAt(0)->direction, QStringLiteral("TX"));
    QVERIFY(QMetaObject::invokeMethod(direction, "chosen", Q_ARG(QString, QStringLiteral("RX"))));
    QCOMPARE(controller->frameDirectionFilter(), QStringLiteral("RX"));
    QCOMPARE(direction->property("currentIndex").toInt(), 2);
    QCOMPARE(controller->frameModelObject()->recordAt(0)->direction, QStringLiteral("RX"));
    QVERIFY(QMetaObject::invokeMethod(direction, "chosen", Q_ARG(QString, QString())));
    QCOMPARE(direction->property("currentIndex").toInt(), 0);
    QCOMPARE(controller->frameCount(), 2);

    controller->selectEventRow(0);
    controller->showSessionFrames();
    QCOMPARE(controller->frameViewScope(), QStringLiteral("session"));
    QVERIFY(scope->property("text").toString().contains(QStringLiteral("session-1")));
}

void CommunicationLogTest::qmlFollowAcknowledgesOnlyViewedRecords()
{
    QQmlEngine engine;
    QQmlComponent component(&engine, QUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/Services/CommunicationLogPanel.qml")));
    QScopedPointer<QObject> panelObject(component.create());
    QVERIFY2(panelObject, qPrintable(component.errorString()));
    auto *panel = qobject_cast<QQuickItem *>(panelObject.data());
    QVERIFY(panel);
    QQuickWindow window;
    window.resize(1280, 720);
    panel->setParentItem(window.contentItem());
    panel->setSize(QSizeF(1280, 720));
    window.show();
    auto *controller = panel->findChild<CommunicationLogController *>();
    auto *frames = panel->findChild<QObject *>(QStringLiteral("lsv_communicationlog_frames"));
    auto *followStatus = panel->findChild<QQuickItem *>(QStringLiteral("lbl_communicationlog_followstatus"));
    auto *resume = panel->findChild<QQuickItem *>(QStringLiteral("btn_communicationlog_resumefollow"));
    QVERIFY(controller && frames && followStatus && resume);
    QTRY_COMPARE(followStatus->property("text").toString(), QStringLiteral("实时跟随"));
    QVERIFY(!resume->isVisible());
    controller->setBufferingLimits(20, 20, 1);
    panel->setProperty("active", false);
    QVERIFY(controller->enqueueEvent(eventRecord(1)));
    QVERIFY(controller->enqueueFrame(frameRecord(1)));
    QTRY_COMPARE(controller->eventTotalCount(), 1);
    QTRY_COMPARE(controller->frameTotalCount(), 1);
    QCOMPARE(controller->newEventCount(), quint64(1));
    QCOMPARE(controller->newFrameCount(), quint64(1));

    // 跟随已排入 callLater 后，切页、关闭自动跟随或暂停仍必须阻止确认。
    panel->setProperty("active", true);
    panel->setProperty("active", false);
    QTest::qWait(30);
    QCOMPARE(controller->newEventCount(), quint64(1));
    QCOMPARE(controller->newFrameCount(), quint64(1));
    panel->setProperty("active", true);
    panel->setProperty("autoScroll", false);
    QTest::qWait(30);
    QCOMPARE(followStatus->property("text").toString(), QStringLiteral("跟随已关闭"));
    QVERIFY(resume->isVisible());
    QCOMPARE(controller->newEventCount(), quint64(1));
    QCOMPARE(controller->newFrameCount(), quint64(1));
    panel->setProperty("autoScroll", true);
    QVERIFY(QMetaObject::invokeMethod(panel, "followLatestIfActive"));
    controller->setPaused(true);
    QTest::qWait(30);
    QCOMPARE(followStatus->property("text").toString(), QStringLiteral("显示已暂停"));
    QCOMPARE(controller->newEventCount(), quint64(1));
    QCOMPARE(controller->newFrameCount(), quint64(1));
    controller->setPaused(false);
    QVERIFY(QMetaObject::invokeMethod(panel, "followLatestIfActive"));
    panel->setVisible(false);
    QTest::qWait(30);
    QCOMPARE(controller->newEventCount(), quint64(1));
    QCOMPARE(controller->newFrameCount(), quint64(1));
    panel->setVisible(true);
    QVERIFY(QMetaObject::invokeMethod(panel, "followLatestIfActive"));
    QTRY_COMPARE(controller->newEventCount(), quint64(0));
    QTRY_COMPARE(controller->newFrameCount(), quint64(0));
    const qreal statusX = followStatus->mapToScene(QPointF()).x();

    // 展开事件只暂停事件跟随；查看历史报文后，两类新增都必须保留。
    QVERIFY(QMetaObject::invokeMethod(panel, "selectEvent", Q_ARG(QVariant, 0), Q_ARG(QVariant, 0)));
    QTRY_COMPARE(followStatus->property("text").toString(), QStringLiteral("查看历史"));
    QTRY_VERIFY(resume->isVisible());
    QCOMPARE(followStatus->mapToScene(QPointF()).x(), statusX);
    QVERIFY(controller->enqueueEvent(eventRecord(2)));
    QVERIFY(controller->enqueueFrame(frameRecord(2)));
    QTRY_COMPARE(controller->eventTotalCount(), 2);
    QTRY_COMPARE(controller->frameTotalCount(), 2);
    QTRY_COMPARE(controller->newFrameCount(), quint64(0));
    QCOMPARE(controller->newEventCount(), quint64(1));
    QVERIFY(QMetaObject::invokeMethod(frames, "movementStarted"));
    QVERIFY(controller->enqueueEvent(eventRecord(3)));
    QVERIFY(controller->enqueueFrame(frameRecord(3)));
    QTRY_COMPARE(controller->eventTotalCount(), 3);
    QTRY_COMPARE(controller->frameTotalCount(), 3);
    QTest::qWait(30);
    QCOMPARE(controller->newEventCount(), quint64(2));
    QCOMPARE(controller->newFrameCount(), quint64(1));
    QVERIFY(QMetaObject::invokeMethod(resume, "clicked"));
    QCOMPARE(controller->newEventCount(), quint64(0));
    QCOMPARE(controller->newFrameCount(), quint64(0));
    QVERIFY(!panel->property("eventFollowSuspended").toBool());
    QVERIFY(!panel->property("frameFollowSuspended").toBool());
    QTRY_COMPARE(followStatus->property("text").toString(), QStringLiteral("实时跟随"));
    QCOMPARE(followStatus->mapToScene(QPointF()).x(), statusX);
    panel->setProperty("autoScroll", false);
    QTRY_COMPARE(followStatus->property("text").toString(), QStringLiteral("跟随已关闭"));
    QVERIFY(QMetaObject::invokeMethod(resume, "clicked"));
    QVERIFY(panel->property("autoScroll").toBool());
    QTRY_COMPARE(followStatus->property("text").toString(), QStringLiteral("实时跟随"));

    // 窄屏只确认当前页；没有新流量时切换页或恢复双栏也要追到最新。
    panel->setSize(QSizeF(760, 420));
    panel->setProperty("currentTab", 0);
    QVERIFY(controller->enqueueEvent(eventRecord(4)));
    QVERIFY(controller->enqueueFrame(frameRecord(4)));
    QTRY_COMPARE(controller->eventTotalCount(), 4);
    QTRY_COMPARE(controller->frameTotalCount(), 4);
    QTRY_COMPARE(controller->newEventCount(), quint64(0));
    QCOMPARE(controller->newFrameCount(), quint64(1));
    panel->setProperty("frameFollowSuspended", true);
    QVERIFY(QMetaObject::invokeMethod(resume, "clicked"));
    QVERIFY(!panel->property("frameFollowSuspended").toBool());
    QCOMPARE(controller->newFrameCount(), quint64(1));
    panel->setProperty("currentTab", 1);
    QTRY_COMPARE(controller->newFrameCount(), quint64(0));
    QVERIFY(controller->enqueueEvent(eventRecord(5)));
    QTRY_COMPARE(controller->eventTotalCount(), 5);
    QTest::qWait(30);
    QCOMPARE(controller->newEventCount(), quint64(1));
    panel->setSize(QSizeF(1280, 720));
    QTRY_COMPARE(controller->newEventCount(), quint64(0));

    // 已安排跟随之后新入队、尚未刷新到模型的数据不能被提前确认。
    controller->setBufferingLimits(20, 20, 60000);
    QVERIFY(QMetaObject::invokeMethod(panel, "followLatestIfActive"));
    QVERIFY(controller->enqueueEvent(eventRecord(6)));
    QVERIFY(controller->enqueueFrame(frameRecord(6)));
    QTest::qWait(30);
    QCOMPARE(controller->pendingEventCount(), 1);
    QCOMPARE(controller->pendingFrameCount(), 1);
    QCOMPARE(controller->newEventCount(), quint64(1));
    QCOMPARE(controller->newFrameCount(), quint64(1));
    QVERIFY(QMetaObject::invokeMethod(panel, "scrollToLatest"));
    QCOMPARE(controller->newEventCount(), quint64(1));
    QCOMPARE(controller->newFrameCount(), quint64(1));
    controller->setPaused(true);
    controller->setBufferingLimits(20, 20, 1);
    QVERIFY(QMetaObject::invokeMethod(panel, "followLatestIfActive"));
    QTest::qWait(30);
    QCOMPARE(controller->pendingEventCount(), 1);
    QCOMPARE(controller->newEventCount(), quint64(1));
    controller->setPaused(false);
    QTRY_COMPARE(controller->eventTotalCount(), 6);
    QTRY_COMPARE(controller->frameTotalCount(), 5);
    QTRY_COMPARE(controller->newEventCount(), quint64(0));
    QTRY_COMPARE(controller->newFrameCount(), quint64(0));
    panel->setParentItem(nullptr);
}

void CommunicationLogTest::loadsReusableQmlPanel()
{
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(
        &engine,
        QUrl(QStringLiteral(
            "qrc:/qt/qml/PowerComm/Services/CommunicationLogPanel.qml")));
    QScopedPointer<QObject> panelObject(component.create());
    QVERIFY2(panelObject, qPrintable(component.errorString()));

    auto *panel = qobject_cast<QQuickItem *>(panelObject.data());
    QVERIFY(panel);
    panel->setSize(QSizeF(1280, 720));
    auto *controller = panel->findChild<CommunicationLogController *>();
    QVERIFY(controller);
    controller->setPreviewByteLimit(4);
    controller->setBufferingLimits(20, 20, 1);
    panel->setProperty("active", false);
    QVERIFY(controller->enqueueEvent(eventRecord(1)));
    QVERIFY(controller->enqueueFrame(frameRecord(1)));
    QTRY_COMPARE_WITH_TIMEOUT(controller->eventTotalCount(), 1, 1000);
    QTRY_COMPARE_WITH_TIMEOUT(controller->frameTotalCount(), 1, 1000);
    QCOMPARE(controller->newEventCount(), quint64(1));
    QCOMPARE(controller->newFrameCount(), quint64(1));
    panel->setProperty("active", true);
    QTRY_COMPARE(controller->newEventCount(), quint64(0));
    QTRY_COMPARE(controller->newFrameCount(), quint64(0));

    // An event without an explicit association must not hide otherwise useful frames.
    QVERIFY(QMetaObject::invokeMethod(panel, "selectEvent", Q_ARG(QVariant, 0), Q_ARG(QVariant, 0)));
    QVERIFY(!controller->followSelectedEvent());
    QCOMPARE(controller->frameCount(), 1);

    QVERIFY(panel->findChild<QObject *>(QStringLiteral("btn_communicationlog_pause")));
    QVERIFY(panel->findChild<QObject *>(QStringLiteral("chk_communicationlog_autoscroll")));
    QVERIFY(panel->findChild<QObject *>(QStringLiteral("btn_communicationlog_startrecording")));
    QVERIFY(panel->findChild<QObject *>(QStringLiteral("btn_communicationlog_stoprecording")));
    QVERIFY(panel->findChild<QObject *>(QStringLiteral("lbl_communicationlog_recording")));
    QVERIFY(panel->findChild<QObject *>(QStringLiteral("cmb_communicationlog_channel")));
    QVERIFY(panel->findChild<QObject *>(QStringLiteral("cmb_communicationlog_session")));
    auto *scopeFilters = panel->findChild<QQuickItem *>(QStringLiteral("pnl_communicationlog_scopefilters"));
    QVERIFY(scopeFilters);
    QVERIFY(!scopeFilters->isVisible());
    auto *searchField = panel->findChild<QQuickItem *>(QStringLiteral("le_communicationlog_search"));
    auto *searchButton = panel->findChild<QObject *>(QStringLiteral("btn_communicationlog_search"));
    auto *searchCloseButton = panel->findChild<QObject *>(QStringLiteral("btn_communicationlog_search_close"));
    QVERIFY(searchField && searchButton && searchCloseButton);
    QVERIFY(!searchField->isVisible());
    QVERIFY(QMetaObject::invokeMethod(searchButton, "clicked"));
    QTRY_VERIFY(searchField->isVisible());
    QVERIFY(QMetaObject::invokeMethod(searchCloseButton, "clicked"));
    QTRY_VERIFY(!searchField->isVisible());
    QVERIFY(panel->findChild<QObject *>(QStringLiteral("lsv_communicationlog_events")));
    QVERIFY(panel->findChild<QObject *>(QStringLiteral("lsv_communicationlog_frames")));
    QVERIFY(panel->findChild<QObject *>(QStringLiteral("lsv_communicationlog_fields")));

    QQuickWindow window;
    window.resize(1280, 720);
    panel->setParentItem(window.contentItem());
    panel->setSize(QSizeF(1280, 720));
    window.show();
    QTest::qWait(100);
    QCOMPARE(warnings.count(), 0);
    auto *events = panel->findChild<QQuickItem *>(QStringLiteral("lsv_communicationlog_events"));
    auto *frames = panel->findChild<QQuickItem *>(QStringLiteral("lsv_communicationlog_frames"));
    QVERIFY(events && frames);
    QVERIFY(events->isVisible() && frames->isVisible());
    QVERIFY(events->width() > 400 && frames->width() > 400);
    auto secondEvent = eventRecord(2);
    secondEvent.sessionId = QStringLiteral("session-2");
    secondEvent.remoteEndpoint = QStringLiteral("10.0.0.2:2404");
    auto secondFrame = frameRecord(2);
    secondFrame.sessionId = QStringLiteral("session-2");
    secondFrame.remoteEndpoint = secondEvent.remoteEndpoint;
    panel->setProperty("detailsExpanded", false);
    QVERIFY(controller->enqueueEvent(secondEvent));
    QVERIFY(controller->enqueueFrame(secondFrame));
    QTRY_COMPARE(controller->eventTotalCount(), 2);
    QTRY_VERIFY(panel->property("showSourcePerRow").toBool());
    auto *scopeLabel = panel->findChild<QQuickItem *>(QStringLiteral("lbl_communicationlog_scope"));
    QVERIFY(scopeLabel);
    // 多来源但未筛选时范围由同屏选择器表达，标题不再重复“全部通道/全部会话”。
    QTRY_VERIFY(!scopeLabel->isVisible());
    QVERIFY(!scopeFilters->isVisible());
    auto *sessionSelector = panel->findChild<QQuickItem *>(QStringLiteral("cmb_communicationlog_session"));
    QVERIFY(sessionSelector && sessionSelector->isVisible());
    const auto visibleSourceText = [](QQuickItem *list, const QString &name) {
        QStringList sources;
        QList<QQuickItem *> pending{list};
        while (!pending.isEmpty()) {
            auto *item = pending.takeLast();
            if (item->objectName() == name && item->isVisible()) {
                sources.append(item->property("text").toString());
            }
            pending.append(item->childItems());
        }
        return sources.join(QLatin1Char(' '));
    };
    QTRY_VERIFY(visibleSourceText(events, QStringLiteral("lbl_communicationlog_eventsource"))
                    .contains(QStringLiteral("session-1"))
                && visibleSourceText(events, QStringLiteral("lbl_communicationlog_eventsource"))
                    .contains(QStringLiteral("session-2")));
    QTRY_VERIFY(visibleSourceText(frames, QStringLiteral("lbl_communicationlog_framesource"))
                    .contains(QStringLiteral("session-1"))
                && visibleSourceText(frames, QStringLiteral("lbl_communicationlog_framesource"))
                    .contains(QStringLiteral("session-2")));
    controller->setSessionFilter(QStringLiteral("session-2"));
    QTRY_VERIFY(!panel->property("showSourcePerRow").toBool());
    // 生效的会话筛选仍要在标题提示，解释“为什么只看到部分记录”。
    QTRY_VERIFY(scopeLabel->isVisible());
    QVERIFY(scopeLabel->property("text").toString().contains(QStringLiteral("session-2")));
    controller->setSessionFilter({});
    auto *pause = panel->findChild<QObject *>(QStringLiteral("btn_communicationlog_pause"));
    QVERIFY(QMetaObject::invokeMethod(pause, "clicked"));
    QVERIFY(controller->paused());
    QVERIFY(QMetaObject::invokeMethod(pause, "clicked"));
    QVERIFY(!controller->paused());
    controller->clearEvents();
    controller->clearFrames();
    controller->setProtocolDisplayName(QStringLiteral("IEC104 · 客户端 · 示例数据"));
    const QStringList messages = {QStringLiteral("已连接到 192.168.1.20:2404"), QStringLiteral("已发送 STARTDT 激活请求"),
        QStringLiteral("收到 STARTDT 激活确认"), QStringLiteral("发送总召唤请求（C_IC_NA_1）"),
        QStringLiteral("收到总召唤确认（C_IC_NA_1）"), QStringLiteral("收到遥测与状态数据"),
        QStringLiteral("总召唤完成"), QStringLiteral("链路测试确认已收到")};
    for (int i = 0; i < messages.size(); ++i) {
        auto event = eventRecord(i, "ch-a", i >= 2 ? "request-1" : "");
        event.summary = messages[i];
        event.categoryKey = i < 3 ? "connection" : "operation";
        event.categoryLabel = i < 3 ? QStringLiteral("连接") : QStringLiteral("业务");
        event.severity = "info";
        event.detail = i == 6 ? QStringLiteral("完成一次总召唤，已接收遥测与状态数据。") : messages[i];
        event.localEndpoint = "192.168.1.50:51323";
        event.remoteEndpoint = "192.168.1.20:2404";
        event.sourceText = QStringLiteral("测试适配器");
        event.observedAtUtc = QDateTime(QDate(2026, 9, 8), QTime(6, 32, 10 + i), Qt::UTC);
        QVERIFY(controller->enqueueEvent(event));
    }
    for (int i = 0; i < 3; ++i) {
        auto frame = frameRecord(i, -1, "request-1");
        frame.remoteEndpoint = "192.168.1.20:2404";
        frame.direction = i == 0 ? "TX" : "RX";
        frame.functionLabel = i == 0 ? QStringLiteral("总召唤请求") : i == 1 ? QStringLiteral("总召唤确认") : QStringLiteral("总召唤结束");
        frame.localEndpoint = "192.168.1.50:51323";
        frame.rawBytes = QByteArray::fromHex(i == 0 ? "680e0000000064010600010000000014" : i == 1 ? "680e0000020064010700010000000014" : "680e0200020064010a00010000000014");
        frame.originalByteCount = frame.rawBytes.size();
        frame.fields = {{QStringLiteral("类型标识"), QStringLiteral("C_IC_NA_1"), QStringLiteral("总召唤命令"), 0, 6, 1, true}};
        frame.summary = QStringLiteral("C_IC_NA_1");
        frame.observedAtUtc = QDateTime(QDate(2026, 9, 8), QTime(6, 32, 12 + i), Qt::UTC);
        QVERIFY(controller->enqueueFrame(frame));
    }
    QTRY_COMPARE(controller->eventTotalCount(), 8);
    QTRY_COMPARE(controller->frameTotalCount(), 3);
    QTest::qWait(50);
    // A real click selects the event and activates linked-frame mode.
    QVERIFY(QMetaObject::invokeMethod(events, "positionViewAtBeginning"));
    QTest::qWait(50);
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
                      events->mapToScene(QPointF(200, 6 * panel->property("rowHeight").toInt() + 18)).toPoint());
    QVERIFY(controller->followSelectedEvent());
    QCOMPARE(controller->frameCount(), 3);
    auto *allFrames = panel->findChild<QQuickItem *>(QStringLiteral("btn_communicationlog_allframes"));
    QVERIFY(allFrames);
    QTRY_VERIFY(allFrames->isVisible());
    QTest::qWait(50);
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
                     allFrames->mapToScene(QPointF(allFrames->width() / 2, allFrames->height() / 2)).toPoint());
    QTRY_COMPARE(controller->frameViewScope(), QStringLiteral("all"));
    QVERIFY(!allFrames->isVisible());
    panel->setProperty("currentTab", 0);
    controller->setEventCategoryFilter("missing-category");
    auto *clearEventFilters = panel->findChild<QQuickItem *>(QStringLiteral("btn_communicationlog_cleareventfilters"));
    QVERIFY(clearEventFilters);
    QTRY_VERIFY(clearEventFilters->isVisible());
    QCOMPARE(controller->eventCount(), 0);
    QTest::qWait(50);
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
                     clearEventFilters->mapToScene(QPointF(clearEventFilters->width() / 2, clearEventFilters->height() / 2)).toPoint());
    QTRY_COMPARE(controller->eventCount(), controller->eventTotalCount());
    QVERIFY(!clearEventFilters->isVisible());
    controller->selectFrameRow(2);
    const QString screenshot = qEnvironmentVariable("POWERCOMMTOOLS_LOG_SCREENSHOT");
    if (!screenshot.isEmpty()) {
        window.resize(1440, 720);
        panel->setSize(QSizeF(1440, 720));
        QTest::qWait(100);
        QVERIFY(window.grabWindow().save(screenshot));
    }
    panel->setSize(QSizeF(1100, 260));
    QTest::qWait(50);
    QVERIFY(events->height() > 40 && frames->height() > 40);
    QVERIFY(events->mapToItem(panel, QPointF(0, events->height())).y() <= 260);
    QVERIFY(frames->mapToItem(panel, QPointF(0, frames->height())).y() <= 260);
    if (!screenshot.isEmpty()) {
        window.resize(1100, 260);
        QTest::qWait(50);
        QVERIFY(window.grabWindow().save(screenshot + ".compact.png"));
    }
    window.resize(1100, 720);
    panel->setSize(QSizeF(760, 420));
    panel->setProperty("currentTab", 0);
    QTest::qWait(50);
    QVERIFY(events->isVisible());
    QVERIFY(!frames->isVisible());
    panel->setProperty("currentTab", 1);
    QTest::qWait(50);
    QVERIFY(frames->isVisible());
    QVERIFY(!events->isVisible());
    QVERIFY(QMetaObject::invokeMethod(panel, "showDetails", Q_ARG(QVariant, 1)));
    auto *details = panel->findChild<QObject *>(QStringLiteral("dlg_communicationlog_details"));
    QVERIFY(details);
    QTRY_VERIFY(details->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(details, "close"));
    QTRY_VERIFY(!details->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(panel, "showDetails", Q_ARG(QVariant, 0)));
    auto *evidence = panel->findChild<QQuickItem *>(QStringLiteral("grp_communicationlog_eventevidence"));
    QVERIFY(evidence);
    QTRY_VERIFY(evidence->isVisible());
    QVERIFY(!details->property("visible").toBool());
    // 详情必须属于选中行，不再位于面板底部；真实点击支持重复展开和收起。
    auto *eventRow = evidence->parentItem();
    QVERIFY(eventRow && eventRow != panel);
    QVERIFY(eventRow->property("focusedEvent").toBool());
    QVERIFY(evidence->y() >= panel->property("rowHeight").toReal());
    auto *expandButton = eventRow->findChild<QQuickItem *>(QStringLiteral("btn_communicationlog_eventdetails"));
    QVERIFY(expandButton);
    for (int attempt = 0; attempt < 2; ++attempt) {
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
                         expandButton->mapToScene(QPointF(expandButton->width() / 2, expandButton->height() / 2)).toPoint());
        QTRY_VERIFY(!evidence->isVisible());
        QTRY_COMPARE(eventRow->height(), panel->property("rowHeight").toReal());
        QTest::qWait(50);
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
                         expandButton->mapToScene(QPointF(expandButton->width() / 2, expandButton->height() / 2)).toPoint());
        QTRY_VERIFY(evidence->isVisible());
        QTest::qWait(50);
    }
    auto *sessionButton = evidence->findChild<QQuickItem *>(QStringLiteral("btn_communicationlog_showsession"));
    auto *relatedButton = evidence->findChild<QQuickItem *>(QStringLiteral("btn_communicationlog_showrelated"));
    QVERIFY(sessionButton && relatedButton);
    QTest::qWait(50);
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
                     sessionButton->mapToScene(QPointF(sessionButton->width() / 2, sessionButton->height() / 2)).toPoint());
    QTRY_COMPARE(panel->property("currentTab").toInt(), 1);
    QCOMPARE(controller->frameViewScope(), QStringLiteral("session"));
    QVERIFY(frames->isVisible());
    QVERIFY(panel->property("frameFollowSuspended").toBool());
    QVERIFY(controller->selectedFrameCount() == 1);
    QVERIFY(QMetaObject::invokeMethod(panel, "showDetails", Q_ARG(QVariant, 0)));
    QTest::qWait(50);
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
                     relatedButton->mapToScene(QPointF(relatedButton->width() / 2, relatedButton->height() / 2)).toPoint());
    QTRY_COMPARE(panel->property("currentTab").toInt(), 1);
    QCOMPARE(controller->frameViewScope(), QStringLiteral("related"));
    QCOMPARE(controller->frameCount(), 3);
    panel->setSize(QSizeF(1100, 420));
    QVERIFY(QMetaObject::invokeMethod(panel, "showDetails", Q_ARG(QVariant, 0)));
    QTest::qWait(50);
    QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier,
                     sessionButton->mapToScene(QPointF(sessionButton->width() / 2, sessionButton->height() / 2)).toPoint());
    QCOMPARE(controller->frameViewScope(), QStringLiteral("session"));
    QCOMPARE(panel->property("currentTab").toInt(), 0);
    QVERIFY(evidence->isVisible());
    QVERIFY(frames->isVisible());
    panel->setSize(QSizeF(760, 420));
    panel->setProperty("detailsExpanded", false);
    QTRY_VERIFY(!evidence->isVisible());
    auto *search = panel->findChild<QQuickItem *>(QStringLiteral("le_communicationlog_search"));
    QVERIFY(search);
    search->forceActiveFocus();
    for (char key : QByteArray("missing"))
        QTest::keyClick(&window, key);
    QTRY_COMPARE(controller->eventSearchText(), QStringLiteral("missing"));
    QTRY_COMPARE(controller->frameSearchText(), QStringLiteral("missing"));
    QCOMPARE(controller->eventCount(), 0);
    QCOMPARE(controller->frameCount(), 0);
    QVERIFY(QMetaObject::invokeMethod(panel, "resetFilters"));
    QCOMPARE(search->property("text").toString(), QString());
    QCOMPARE(controller->eventCount(), 8);
    QCOMPARE(controller->frameCount(), 3);
    QCOMPARE(warnings.count(), 0);

    // 报文导出格式随当前可见报文的抓包能力开关，不能提供必然失败的 PCAP/PCAPNG 入口。
    panel->setProperty("exportTab", 1);
    auto *exportDialog = panel->findChild<QObject *>(QStringLiteral("dlg_communicationlog_export"));
    QVERIFY(exportDialog);
    controller->clearFrames();
    QVERIFY(controller->enqueueFrame(frameRecord(1, -1)));
    QTRY_COMPARE(controller->frameTotalCount(), 1);
    const QString linklessFilters =
        exportDialog->property("nameFilters").toStringList().join(QLatin1Char(' '));
    QVERIFY(!linklessFilters.contains(QStringLiteral("pcap")));

    controller->clearFrames();
    QVERIFY(controller->enqueueFrame(frameRecord(2, 1)));
    QTRY_COMPARE(controller->frameTotalCount(), 1);
    const QString captureFilters =
        exportDialog->property("nameFilters").toStringList().join(QLatin1Char(' '));
    QVERIFY(captureFilters.contains(QStringLiteral("PCAP")));
    QVERIFY(captureFilters.contains(QStringLiteral("PCAPNG")));
    // 稀疏记录仍保留完整诊断字段并明确未知；零值错误码也是有效信息。
    controller->resetFilters();
    auto sparse = eventRecord(100);
    sparse.sessionId.clear();
    sparse.detail.clear();
    sparse.summary = QStringLiteral("发送初始化结束 M_EI_NA_1");
    QVERIFY(controller->enqueueEvent(sparse));
    QTRY_COMPARE(controller->eventTotalCount(), 9);
    controller->selectEventRow(8);
    panel->setSize(QSizeF(1440, 520));
    QVERIFY(QMetaObject::invokeMethod(panel, "showDetails", Q_ARG(QVariant, 0)));
    QTest::qWait(50);
    const auto sparseFields = controller->selectedEventEvidence().value("contextFields").toList();
    QCOMPARE(sparseFields.size(), 5);
    for (const auto &field : sparseFields)
        QCOMPARE(field.toMap().value("value").toString(), QStringLiteral("未记录"));
    const qreal sparseHeight = evidence->property("preferredContentHeight").toReal();
    QVERIFY(sparseHeight > 0);
    QVERIFY(!sessionButton->isEnabled());
    QVERIFY(!relatedButton->isEnabled());
    QVERIFY(!sessionButton->isVisible());
    QVERIFY(!relatedButton->isVisible());
    QVERIFY(evidence->parentItem()->property("focusedEvent").toBool());
    if (!screenshot.isEmpty()) {
        window.resize(1440, 520);
        QTest::qWait(50);
        QVERIFY(window.grabWindow().save(screenshot + ".sparse.png"));
    }
    sparse.metadata.insert(QStringLiteral("errorCode"), 0);
    QVERIFY(controller->enqueueEvent(sparse));
    QTRY_COMPARE(controller->eventTotalCount(), 10);
    controller->selectEventRow(9);
    QTest::qWait(50);
    const auto fieldsWithZero = controller->selectedEventEvidence().value("contextFields").toList();
    QCOMPARE(fieldsWithZero.size(), 6);
    QCOMPARE(fieldsWithZero.last().toMap().value("value").toString(), QStringLiteral("0"));
    // 清空会销毁旧行，详情随后仍能挂到新选中行，且不留下底部占位。
    controller->clearEvents();
    QTRY_VERIFY(!evidence->isVisible());
    sparse.metadata.clear();
    for (int i = 0; i < 3; ++i)
        QVERIFY(controller->enqueueEvent(sparse));
    QTRY_COMPARE(controller->eventTotalCount(), 3);
    QVERIFY(QMetaObject::invokeMethod(panel, "selectEvent", Q_ARG(QVariant, 2), Q_ARG(QVariant, 0)));
    QTRY_VERIFY(evidence->isVisible());
    QVERIFY(evidence->parentItem()->property("focusedEvent").toBool());
    if (!screenshot.isEmpty()) {
        QTest::qWait(50);
        QVERIFY(window.grabWindow().save(screenshot + ".threeevents.png"));
    }
    QCOMPARE(warnings.count(), 0);
    panel->setParentItem(nullptr);
}

int main(int argc, char **argv)
{
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommTests"));
    QCoreApplication::setApplicationName(QStringLiteral("CommunicationLogTest"));
    QTemporaryDir settings;
    if (!settings.isValid()) return 1;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
#ifdef Q_OS_WIN
    QFontDatabase::addApplicationFont(QStringLiteral("C:/Windows/Fonts/msyh.ttc"));
    QFontDatabase::addApplicationFont(QStringLiteral("C:/Windows/Fonts/msyhbd.ttc"));
    QFontDatabase::addApplicationFont(QStringLiteral("C:/Windows/Fonts/SegoeIcons.ttf"));
    app.setFont(QFont(QStringLiteral("Microsoft YaHei")));
#endif
    CommunicationLogTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstcommunicationlog.moc"
