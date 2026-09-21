#include "communicationlogcontroller.h"
#include "communicationlogexporter.h"

#include <QFile>
#include <QDir>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QJsonDocument>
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
    void exposesDisplayLabelsWithoutChangingFilterKeys();
    void exportsTextJsonPcapAndPcapNg();
    void loadsReusableQmlPanel();
};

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
    QTRY_VERIFY(details->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(details, "close"));
    QTRY_VERIFY(!details->property("visible").toBool());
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
    QCOMPARE(warnings.count(), 0);
    panel->setParentItem(nullptr);
}

int main(int argc, char **argv)
{
    QStandardPaths::setTestModeEnabled(true);
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommTests"));
    QCoreApplication::setApplicationName(QStringLiteral("CommunicationLogTest"));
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
