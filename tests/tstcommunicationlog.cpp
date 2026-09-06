#include "communicationlogcontroller.h"
#include "communicationlogexporter.h"

#include <QFile>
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
    void pauseBuffersWithoutStoppingCapture();
    void rejectsIncompleteRecords();
    void correlatesEventsAndFrames();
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
    for (int i = 0; i < 5; ++i)
        QVERIFY(controller.enqueueEvent(eventRecord(i)));
    QCOMPARE(controller.eventTotalCount(), 0);
    QCOMPARE(controller.pendingEventCount(), 3);
    QCOMPARE(controller.newEventCount(), quint64(5));
    QCOMPARE(controller.omittedEventCount(), quint64(2));

    controller.setPaused(false);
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
            "qrc:/qt/qml/PowerCommTools/qml/components/CommunicationLogPanel.qml")));
    QScopedPointer<QObject> panelObject(component.create());
    QVERIFY2(panelObject, qPrintable(component.errorString()));

    auto *panel = qobject_cast<QQuickItem *>(panelObject.data());
    QVERIFY(panel);
    auto *controller = panel->findChild<CommunicationLogController *>();
    QVERIFY(controller);
    controller->setPreviewByteLimit(4);
    controller->setBufferingLimits(20, 20, 1);
    QVERIFY(controller->enqueueEvent(eventRecord(1)));
    QVERIFY(controller->enqueueFrame(frameRecord(1)));
    QTRY_COMPARE_WITH_TIMEOUT(controller->eventTotalCount(), 1, 1000);
    QTRY_COMPARE_WITH_TIMEOUT(controller->frameTotalCount(), 1, 1000);

    QVERIFY(panel->findChild<QObject *>(QStringLiteral("btn_communicationlog_pause")));
    QVERIFY(panel->findChild<QObject *>(QStringLiteral("chk_communicationlog_autoscroll")));
    QVERIFY(panel->findChild<QObject *>(QStringLiteral("cmb_communicationlog_channel")));
    QVERIFY(panel->findChild<QObject *>(QStringLiteral("cmb_communicationlog_session")));
    QVERIFY(panel->findChild<QObject *>(QStringLiteral("le_communicationlog_event_search")));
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
    app.setFont(QFont(QStringLiteral("Microsoft YaHei")));
#endif
    CommunicationLogTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstcommunicationlog.moc"
