#include "communicationlogcontroller.h"

#include <QClipboard>
#include <QFile>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

namespace {
CommunicationEventRecord eventRecord(const QString &summary)
{
    CommunicationEventRecord event;
    event.protocol = QStringLiteral("IEC104");
    event.channelId = QStringLiteral("client");
    event.sessionId = QStringLiteral("session-1");
    event.localEndpoint = QStringLiteral("127.0.0.1:30000");
    event.remoteEndpoint = QStringLiteral("127.0.0.1:2404");
    event.severity = QStringLiteral("warning");
    event.categoryKey = QStringLiteral("command");
    event.categoryLabel = QStringLiteral("Command");
    event.summary = summary;
    event.detail = QStringLiteral("The device rejected this request");
    event.correlationId = QStringLiteral("request-1");
    event.metadata.insert(QStringLiteral("requestParameters"), QStringLiteral("CA=1 IOA=100"));
    return event;
}

ProtocolFrameRecord frameRecord()
{
    ProtocolFrameRecord frame;
    frame.protocol = QStringLiteral("IEC104");
    frame.channelId = QStringLiteral("client");
    frame.sessionId = QStringLiteral("session-1");
    frame.direction = QStringLiteral("RX");
    frame.layerKey = QStringLiteral("apdu");
    frame.layerLabel = QStringLiteral("APDU");
    frame.functionKey = QStringLiteral("u");
    frame.functionLabel = QStringLiteral("U");
    frame.summary = QStringLiteral("frame-1");
    frame.rawBytes = QByteArray::fromHex("680407000000");
    frame.originalByteCount = frame.rawBytes.size();
    frame.correlationId = QStringLiteral("request-1");
    return frame;
}

struct PanelFixture {
    QQmlEngine engine;
    QQmlComponent component{&engine, QUrl(QStringLiteral(
        "qrc:/qt/qml/PowerComm/Services/CommunicationLogPanel.qml"))};
    QQuickWindow window;
    QScopedPointer<QObject> object{component.create()};
    QQuickItem *panel = qobject_cast<QQuickItem *>(object.data());

    PanelFixture()
    {
        if (!panel)
            return;
        window.resize(1280, 720);
        panel->setParentItem(window.contentItem());
        panel->setSize(QSizeF(1280, 720));
        window.show();
    }

    CommunicationLogController *controller() const
    {
        return panel ? panel->findChild<CommunicationLogController *>() : nullptr;
    }

    QObject *find(const char *name) const
    {
        return panel ? panel->findChild<QObject *>(QString::fromLatin1(name)) : nullptr;
    }
};
}

class CommunicationLogWorkflowTest : public QObject
{
    Q_OBJECT
private slots:
    void searchConditionsRemainVisibleAndCanBeCleared();
    void anomalyNavigationRevealsTheEventAndCopiesDetails();
    void snapshotSavesCapturedRecordsAndCancelReleasesThem();
    void exportPreparationSurvivesNewTrafficAndCanBeCancelled();
    void failedFilteredExportCanRetryFromAnotherPanel();
};

void CommunicationLogWorkflowTest::searchConditionsRemainVisibleAndCanBeCleared()
{
    PanelFixture fixture;
    QVERIFY2(fixture.panel, qPrintable(fixture.component.errorString()));
    auto *controller = fixture.controller();
    QVERIFY(controller);
    controller->setBufferingLimits(20, 20, 1);
    QVERIFY(controller->enqueueEvent(eventRecord(QStringLiteral("event-1"))));
    QVERIFY(controller->enqueueFrame(frameRecord()));
    QTRY_COMPARE(controller->eventCount(), 1);
    QTRY_COMPARE(controller->frameCount(), 1);

    auto *eventClear = fixture.find("btn_communicationlog_cleareventfilters");
    auto *frameClear = fixture.find("btn_communicationlog_clearframefilters");
    auto *eventConditions = fixture.find("lbl_communicationlog_eventfilters");
    auto *frameConditions = fixture.find("lbl_communicationlog_framefilters");
    auto *frameFilterRow = qobject_cast<QQuickItem *>(fixture.find("grp_communicationlog_framefilters"));
    auto *search = qobject_cast<QQuickItem *>(fixture.find("le_communicationlog_search"));
    QVERIFY(eventClear && frameClear && eventConditions && frameConditions && frameFilterRow && search);
    fixture.panel->setProperty("searchExpanded", true);
    controller->setEventSearchText(QStringLiteral("missing"));
    controller->setFrameSearchText(QStringLiteral("missing"));
    QCOMPARE(controller->frameCount(), 0);
    QVERIFY(QMetaObject::invokeMethod(eventClear, "clicked"));
    QCOMPARE(controller->eventCount(), 1);
    QCOMPARE(controller->frameCount(), 0);
    QVERIFY(fixture.panel->property("searchesDiffer").toBool());
    QVERIFY(frameFilterRow->isVisible());
    QVERIFY(frameConditions->property("text").toString().contains(QStringLiteral("missing")));
    QVERIFY(!search->property("placeholderText").toString().isEmpty());
    QVERIFY(QMetaObject::invokeMethod(frameClear, "clicked"));
    QCOMPARE(controller->frameCount(), 1);
    QVERIFY(!frameFilterRow->isVisible());
    QVERIFY(!fixture.panel->property("searchesDiffer").toBool());

    controller->setEventSearchText(QStringLiteral("event-1"));
    controller->setFrameSearchText(QStringLiteral("event-1"));
    controller->selectEventRow(0);
    controller->showRelatedFrames();
    QCOMPARE(controller->frameCount(), 1);
    QVERIFY(fixture.panel->property("searchesDiffer").toBool());
    QVERIFY(eventConditions->property("text").toString().contains(QStringLiteral("event-1")));
    // 两侧条件不同后重新输入，绑定重算不能在赋值中途把第二侧查询变为空。
    search->forceActiveFocus();
    for (char key : QByteArray("session-1"))
        QTest::keyClick(&fixture.window, key);
    QTRY_COMPARE(controller->eventSearchText(), QStringLiteral("session-1"));
    QTRY_COMPARE(controller->frameSearchText(), QStringLiteral("session-1"));
    QCOMPARE(search->property("text").toString(), QStringLiteral("session-1"));
    QVERIFY(QMetaObject::invokeMethod(frameClear, "clicked"));
    QCOMPARE(controller->frameViewScope(), QStringLiteral("all"));
    QCOMPARE(controller->eventSearchText(), QStringLiteral("session-1"));
    QVERIFY(controller->frameSearchText().isEmpty());
}

void CommunicationLogWorkflowTest::anomalyNavigationRevealsTheEventAndCopiesDetails()
{
    PanelFixture fixture;
    QVERIFY2(fixture.panel, qPrintable(fixture.component.errorString()));
    auto *controller = fixture.controller();
    QVERIFY(controller);
    controller->setBufferingLimits(20, 20, 1);
    QVERIFY(controller->enqueueEvent(eventRecord(QStringLiteral("event-1"))));
    QVERIFY(controller->enqueueFrame(frameRecord()));
    QTRY_COMPARE(controller->eventCount(), 1);
    QTRY_COMPARE(controller->frameCount(), 1);
    fixture.panel->setSize(QSizeF(760, 420));
    fixture.panel->setProperty("currentTab", 1);
    QVERIFY(controller->selectAdjacentAnomaly(true));
    QTRY_COMPARE(fixture.panel->property("currentTab").toInt(), 0);
    auto *events = qobject_cast<QQuickItem *>(fixture.find("lsv_communicationlog_events"));
    QVERIFY(events && events->isVisible());
    QVERIFY(QMetaObject::invokeMethod(fixture.panel, "showDetails", Q_ARG(QVariant, 0)));
    auto *copy = fixture.find("btn_communicationlog_copyeventdetails");
    QVERIFY(copy);
    QVERIFY(QMetaObject::invokeMethod(copy, "clicked"));
    const QString copied = QGuiApplication::clipboard()->text();
    QVERIFY(copied.contains(QStringLiteral("event-1")));
    QVERIFY(copied.contains(QStringLiteral("The device rejected this request")));
    QVERIFY(copied.contains(QStringLiteral("127.0.0.1:2404")));
    QVERIFY(copied.contains(QStringLiteral("request-1")));
    QVERIFY(copied.contains(QStringLiteral("CA=1 IOA=100")));
}

void CommunicationLogWorkflowTest::snapshotSavesCapturedRecordsAndCancelReleasesThem()
{
    PanelFixture fixture;
    QVERIFY2(fixture.panel, qPrintable(fixture.component.errorString()));
    auto *controller = fixture.controller();
    auto *button = fixture.find("btn_communicationlog_snapshot");
    auto *dialog = fixture.find("dlg_communicationlog_snapshot");
    auto *save = fixture.find("dlg_communicationlog_snapshotsave");
    QVERIFY(controller && button && dialog && save);
    QVERIFY(!button->property("enabled").toBool());
    controller->setPaused(true);
    QVERIFY(controller->enqueueEvent(eventRecord(QStringLiteral("before-capture"))));
    QVERIFY(controller->enqueueFrame(frameRecord()));
    QVERIFY(button->property("enabled").toBool());
    QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
    QVERIFY(controller->snapshotAvailable());
    QTRY_VERIFY(dialog->property("visible").toBool());
    auto *summary = fixture.find("lbl_communicationlog_snapshot");
    QVERIFY(summary && !summary->property("text").toString().isEmpty());
    QVERIFY(controller->enqueueEvent(eventRecord(QStringLiteral("after-capture"))));

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString filePath = directory.filePath(QStringLiteral("snapshot.json"));
    QVERIFY(save->setProperty("selectedFile", QUrl::fromLocalFile(filePath)));
    QVERIFY(QMetaObject::invokeMethod(save, "accepted"));
    QTRY_VERIFY_WITH_TIMEOUT(!controller->exporting(), 5000);
    QFile exported(filePath);
    QVERIFY(exported.open(QIODevice::ReadOnly));
    const QByteArray content = exported.readAll();
    QVERIFY(content.contains("before-capture"));
    QVERIFY(!content.contains("after-capture"));
    QVERIFY(controller->paused());
    QCOMPARE(controller->pendingEventCount(), 2);
    QCOMPARE(controller->eventTotalCount(), 0);
    auto *resave = fixture.find("btn_communicationlog_resavesnapshot");
    QVERIFY(resave && resave->property("enabled").toBool());
    const QString capturedSummary = controller->snapshotSummary();
    QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
    QVERIFY(QMetaObject::invokeMethod(resave, "triggered"));
    QCOMPARE(controller->snapshotSummary(), capturedSummary);
    QTRY_VERIFY(dialog->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(dialog, "rejected"));
    QVERIFY(!controller->snapshotAvailable());
    QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
    QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
    QVERIFY(controller->snapshotAvailable());
    QVERIFY(QMetaObject::invokeMethod(save, "rejected"));
    QVERIFY(!controller->snapshotAvailable());
}

void CommunicationLogWorkflowTest::exportPreparationSurvivesNewTrafficAndCanBeCancelled()
{
    PanelFixture fixture;
    QVERIFY2(fixture.panel, qPrintable(fixture.component.errorString()));
    auto *controller = fixture.controller();
    QVERIFY(controller);
    controller->setBufferingLimits(20, 20, 1);
    QVERIFY(controller->enqueueEvent(eventRecord(QStringLiteral("before-export"))));
    QTRY_COMPARE(controller->eventCount(), 1);
    QVERIFY(QMetaObject::invokeMethod(fixture.panel, "beginExport", Q_ARG(QVariant, 0)));
    auto *save = fixture.find("dlg_communicationlog_export");
    QVERIFY(save);
    QVERIFY(controller->enqueueEvent(eventRecord(QStringLiteral("after-export"))));
    QTRY_COMPARE(controller->eventCount(), 2);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString filePath = directory.filePath(QStringLiteral("events.txt"));
    QVERIFY(save->setProperty("selectedFile", QUrl::fromLocalFile(filePath)));
    QVERIFY(QMetaObject::invokeMethod(save, "accepted"));
    QTRY_VERIFY_WITH_TIMEOUT(!controller->exporting(), 5000);
    QFile exported(filePath);
    QVERIFY(exported.open(QIODevice::ReadOnly));
    const QByteArray content = exported.readAll();
    QVERIFY(content.contains("before-export"));
    QVERIFY(!content.contains("after-export"));
    QVERIFY(QMetaObject::invokeMethod(save, "close"));
    QVERIFY(QMetaObject::invokeMethod(fixture.panel, "beginExport", Q_ARG(QVariant, 0)));
    QVERIFY(QMetaObject::invokeMethod(save, "rejected"));
    QVERIFY(!controller->exportPrepared(QUrl::fromLocalFile(directory.filePath(QStringLiteral("cancelled.txt"))),
                                       QStringLiteral("txt")));
    QVERIFY(!QFile::exists(directory.filePath(QStringLiteral("cancelled.txt"))));
}

void CommunicationLogWorkflowTest::failedFilteredExportCanRetryFromAnotherPanel()
{
    PanelFixture fixture;
    QVERIFY2(fixture.panel, qPrintable(fixture.component.errorString()));
    auto *controller = fixture.controller();
    QVERIFY(controller);
    controller->setBufferingLimits(20, 20, 1);
    auto before = frameRecord();
    before.summary = QStringLiteral("before-export");
    before.captureLinkType = 1;
    QVERIFY(controller->enqueueFrame(before));
    QTRY_COMPARE(controller->frameCount(), 1);
    QVERIFY(QMetaObject::invokeMethod(fixture.panel, "beginExport", Q_ARG(QVariant, 1)));
    auto *save = fixture.find("dlg_communicationlog_export");
    QVERIFY(save);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QVERIFY(save->setProperty("selectedFile", QUrl::fromLocalFile(
        directory.filePath(QStringLiteral("missing/frames.txt")))));
    QVERIFY(QMetaObject::invokeMethod(save, "accepted"));
    QTRY_VERIFY_WITH_TIMEOUT(!controller->exporting(), 5000);
    QVERIFY(!controller->errorMessage().isEmpty());
    QVERIFY(controller->preparedExportAvailable());
    auto after = frameRecord();
    after.summary = QStringLiteral("after-export");
    QVERIFY(controller->enqueueFrame(after));
    QTRY_COMPARE(controller->frameCount(), 2);
    QVERIFY(!controller->framePcapExportAvailable());
    QVERIFY(!controller->errorMessage().isEmpty());

    // 调试页与分析页共享控制器；另一面板须使用冻结类型及抓包能力，不能改用当前缓存。
    PanelFixture retryFixture;
    QVERIFY2(retryFixture.panel, qPrintable(retryFixture.component.errorString()));
    QVERIFY(retryFixture.panel->setProperty("logController", QVariant::fromValue(controller)));
    auto *retry = retryFixture.find("btn_communicationlog_retryexport");
    auto *retrySave = retryFixture.find("dlg_communicationlog_export");
    QVERIFY(retry && retrySave);
    QVERIFY(retry->property("enabled").toBool());
    QVERIFY(QMetaObject::invokeMethod(retry, "triggered"));
    QCOMPARE(retryFixture.panel->property("exportTab").toInt(), 1);
    QVERIFY(retrySave->property("nameFilters").toStringList().join(QLatin1Char(' '))
                .contains(QStringLiteral("*.pcap)")));
    const QString path = directory.filePath(QStringLiteral("retry.txt"));
    QVERIFY(retrySave->setProperty("selectedFile", QUrl::fromLocalFile(path)));
    QVERIFY(QMetaObject::invokeMethod(retrySave, "accepted"));
    QTRY_VERIFY_WITH_TIMEOUT(!controller->exporting(), 5000);
    QFile exported(path);
    QVERIFY(exported.open(QIODevice::ReadOnly));
    const QByteArray content = exported.readAll();
    QVERIFY(content.contains("before-export"));
    QVERIFY(!content.contains("after-export"));
    QVERIFY(!controller->preparedExportAvailable());
}

int main(int argc, char **argv)
{
    QStandardPaths::setTestModeEnabled(true);
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommTests"));
    QCoreApplication::setApplicationName(QStringLiteral("CommunicationLogWorkflowTest"));
    CommunicationLogWorkflowTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstcommunicationlogworkflow.moc"
