#include "communicationlogcontroller.h"

#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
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
    void anomalyFilterIncludesWarningsAndErrors();
    void latestAnomalyRespectsScopeAndClearsHiddenConditions();
    void quickAnomalyActionsAndEventFilters();
    void operationFeedbackRemainsVisibleAlongsideLoss();
    void emptyFrameMessagesDistinguishPendingFiltersAndProtocolState();
    void scopeSelectorsAppearAfterNewSessionsAndChannels();
    void searchConditionsRemainVisibleAndCanBeCleared();
    void structuredMetadataCanBeSearchedInspectedAndExported();
    void connectionGroupsScopeBothListsAndAnomalyNavigation();
    void connectionStatusIsAvailableOnDemand_data();
    void connectionStatusIsAvailableOnDemand();
    void anomalyNavigationRevealsTheEventAndCopiesDetails();
    void snapshotPreservesUnsavedRecordsAndOpensSavedFile();
    void exportPreparationSurvivesNewTrafficAndCanBeCancelled();
    void failedFilteredExportCanRetryFromAnotherPanel();
    void retainedLimitsAndExportDirectoryPersist();
    void logSettingsDialogAppliesRetainedLimits();
};

void CommunicationLogWorkflowTest::operationFeedbackRemainsVisibleAlongsideLoss()
{
    PanelFixture fixture;
    QVERIFY2(fixture.panel, qPrintable(fixture.component.errorString()));
    auto *controller = fixture.controller();
    QVERIFY(controller);
    controller->setPaused(true);
    controller->setBufferingLimits(1, 1, 1);
    auto info = eventRecord(QStringLiteral("ordinary event"));
    info.severity = QStringLiteral("info");
    QVERIFY(controller->enqueueEvent(info));
    QVERIFY(controller->enqueueEvent(info));
    QVERIFY(controller->queueOmittedCount() > 0);
    QVERIFY(!controller->selectLatestAnomaly());
    auto *feedback = fixture.find("lbl_communicationlog_operationfeedback");
    auto *status = fixture.find("lbl_communicationlog_statusdetail");
    QVERIFY(feedback && status);
    QTRY_VERIFY(feedback->property("visible").toBool());
    QVERIFY(feedback->property("text").toString().contains(QStringLiteral("没有异常")));
    QVERIFY(status->property("text").toString().contains(QStringLiteral("队列丢弃")));
    QSignalSpy changed(controller, &CommunicationLogController::statusMessageChanged);
    QVERIFY(!controller->selectLatestAnomaly());
    QCOMPARE(changed.count(), 1);
}

void CommunicationLogWorkflowTest::anomalyFilterIncludesWarningsAndErrors()
{
    CommunicationLogController controller;
    controller.setBufferingLimits(20, 20, 1);
    controller.setEventAnomaliesOnly(true);
    QCOMPARE(controller.eventCount(), 0);
    for (const auto &severity : {"info", "warning", "ERROR", "debug"}) {
        auto event = eventRecord(QString::fromLatin1(severity));
        event.severity = QString::fromLatin1(severity);
        QVERIFY(controller.enqueueEvent(event));
    }
    QTRY_COMPARE(controller.eventTotalCount(), 4);
    QCOMPARE(controller.eventCount(), 2);
    QVERIFY(controller.eventModelObject()->filterState().value("anomaliesOnly").toBool());
    for (const auto &record : controller.eventModelObject()->visibleRecords())
        QVERIFY(record.summary == QStringLiteral("warning") || record.summary == QStringLiteral("ERROR"));
    controller.setEventSeverityFilter(QStringLiteral("info"));
    QVERIFY(!controller.eventAnomaliesOnly());
    QCOMPARE(controller.eventCount(), 1);
    QCOMPARE(controller.eventModelObject()->recordAt(0)->summary, QStringLiteral("info"));
    controller.setEventAnomaliesOnly(true);
    QVERIFY(controller.eventSeverityFilter().isEmpty());
    QCOMPARE(controller.eventCount(), 2);
    controller.setEventSearchText(QStringLiteral("missing"));
    QCOMPARE(controller.eventCount(), 0);
    controller.resetEventFilters();
    QVERIFY(!controller.eventAnomaliesOnly());
    QCOMPARE(controller.eventCount(), 4);
    controller.setEventAnomaliesOnly(true);
    controller.resetFilters();
    QVERIFY(!controller.eventAnomaliesOnly());
    QCOMPARE(controller.eventCount(), 4);
}

void CommunicationLogWorkflowTest::latestAnomalyRespectsScopeAndClearsHiddenConditions()
{
    CommunicationLogController controller;
    controller.setBufferingLimits(20, 20, 1);
    auto target = eventRecord(QStringLiteral("target-anomaly"));
    target.sessionId = QStringLiteral("session-2");
    QVERIFY(controller.enqueueEvent(eventRecord(QStringLiteral("older-anomaly"))));
    QVERIFY(controller.enqueueEvent(target));
    auto other = target;
    other.channelId = QStringLiteral("other-channel");
    other.summary = QStringLiteral("other-channel-anomaly");
    QVERIFY(controller.enqueueEvent(other));
    other.channelId = target.channelId;
    other.sessionId = QStringLiteral("session-3");
    other.summary = QStringLiteral("other-session-anomaly");
    QVERIFY(controller.enqueueEvent(other));
    QVERIFY(controller.enqueueFrame(frameRecord()));
    QTRY_COMPARE(controller.eventCount(), 4);
    QTRY_COMPARE(controller.frameCount(), 1);
    controller.selectFrameRow(0);
    controller.showRelatedEvents();
    QVERIFY(controller.relatedEventsOnly());
    controller.setChannelFilter(target.channelId);
    controller.setSessionFilter(target.sessionId);
    controller.setEventSearchText(QStringLiteral("missing"));
    controller.setEventCategoryFilter(QStringLiteral("missing-category"));
    controller.setEventAnomaliesOnly(true);
    controller.setFrameSearchText(QStringLiteral("keep-frame-search"));
    controller.setFrameDirectionFilter(QStringLiteral("TX"));
    controller.setPaused(true);
    QCOMPARE(controller.eventCount(), 0);
    QVERIFY(controller.selectLatestAnomaly());
    QCOMPARE(controller.selectedEventData().value("summary").toString(), target.summary);
    QCOMPARE(controller.channelFilter(), target.channelId);
    QCOMPARE(controller.sessionFilter(), target.sessionId);
    QVERIFY(controller.eventSearchText().isEmpty());
    QVERIFY(controller.eventCategoryFilter().isEmpty());
    QVERIFY(!controller.eventAnomaliesOnly());
    QVERIFY(!controller.relatedEventsOnly());
    QCOMPARE(controller.frameSearchText(), QStringLiteral("keep-frame-search"));
    QCOMPARE(controller.frameDirectionFilter(), QStringLiteral("TX"));
    QVERIFY(controller.paused());

    controller.setSessionFilter(QStringLiteral("missing-session"));
    controller.setEventSearchText(QStringLiteral("keep-event-search"));
    const auto selected = controller.selectedEventData();
    QVERIFY(!controller.selectLatestAnomaly());
    QCOMPARE(controller.sessionFilter(), QStringLiteral("missing-session"));
    QCOMPARE(controller.eventSearchText(), QStringLiteral("keep-event-search"));
    QCOMPARE(controller.selectedEventData(), selected);

    controller.clearEvents();
    QVERIFY(controller.enqueueEvent(target));
    QVERIFY(!controller.selectLatestAnomaly());
    QVERIFY(controller.statusMessage().contains(QStringLiteral("待刷新")));
    QCOMPARE(controller.pendingEventCount(), 1);
    QVERIFY(controller.paused());
}

void CommunicationLogWorkflowTest::quickAnomalyActionsAndEventFilters()
{
    PanelFixture fixture;
    QVERIFY2(fixture.panel, qPrintable(fixture.component.errorString()));
    auto *controller = fixture.controller();
    QVERIFY(controller);
    controller->setBufferingLimits(20, 20, 1);
    auto info = eventRecord(QStringLiteral("normal-event"));
    info.severity = QStringLiteral("info");
    QVERIFY(controller->enqueueEvent(info));
    QVERIFY(controller->enqueueEvent(eventRecord(QStringLiteral("warning-event"))));
    QTRY_COMPARE(controller->eventCount(), 2);
    auto *only = qobject_cast<QQuickItem *>(fixture.find("chk_communicationlog_anomalies"));
    auto *latest = qobject_cast<QQuickItem *>(fixture.find("btn_communicationlog_latestanomaly"));
    auto *filters = qobject_cast<QQuickItem *>(fixture.find("btn_communicationlog_eventfilters"));
    QVERIFY(only && latest && filters);
    QVERIFY(QTest::qWaitForWindowExposed(&fixture.window));
    const auto click = [&](QQuickItem *item) {
        QTest::mouseClick(&fixture.window, Qt::LeftButton, Qt::NoModifier,
            item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint());
    };
    click(only);
    QTRY_VERIFY(controller->eventAnomaliesOnly());
    QCOMPARE(controller->eventCount(), 1);
    click(filters);
    auto *dialog = fixture.find("dlg_communicationlog_eventfilters");
    QVERIFY(dialog);
    QTRY_VERIFY(dialog->property("visible").toBool());
    auto *severity = fixture.find("cmb_communicationlog_severity");
    QVERIFY(severity);
    QVERIFY(QMetaObject::invokeMethod(severity, "chosen", Q_ARG(QString, QStringLiteral("info"))));
    QVERIFY(!controller->eventAnomaliesOnly());
    QCOMPARE(controller->eventCount(), 1);
    QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
    QTRY_VERIFY(!dialog->property("visible").toBool());
    controller->setEventSearchText(QStringLiteral("missing"));
    click(latest);
    QTRY_COMPARE(controller->selectedEventData().value("summary").toString(), QStringLiteral("warning-event"));
    QVERIFY(controller->eventSeverityFilter().isEmpty());
    QVERIFY(fixture.panel->property("detailsExpanded").toBool());
}

void CommunicationLogWorkflowTest::emptyFrameMessagesDistinguishPendingFiltersAndProtocolState()
{
    PanelFixture fixture;
    QVERIFY2(fixture.panel, qPrintable(fixture.component.errorString()));
    auto *controller = fixture.controller();
    QVERIFY(controller);
    controller->setBufferingLimits(20, 20, 1);
    fixture.panel->setProperty("emptyFrameHint", QStringLiteral("adapter-state-hint"));
    auto *hint = fixture.find("lbl_communicationlog_frameempty");
    QVERIFY(hint);
    QCOMPARE(hint->property("text").toString(), QStringLiteral("adapter-state-hint"));
    controller->setPaused(true);
    QVERIFY(controller->enqueueFrame(frameRecord()));
    QTRY_VERIFY(hint->property("text").toString().contains(QStringLiteral("待刷新")));
    controller->setPaused(false);
    QTRY_COMPARE(controller->frameCount(), 1);
    controller->setFrameSearchText(QStringLiteral("missing"));
    QTRY_VERIFY(hint->property("text").toString().contains(QStringLiteral("筛选")));
    controller->resetFrameFilters();
    controller->clearFrames();
    QTRY_COMPARE(hint->property("text").toString(), QStringLiteral("adapter-state-hint"));
    controller->setFrameDirectionFilter(QStringLiteral("TX"));
    QVERIFY(hint->property("text").toString().contains(QStringLiteral("筛选")));
    controller->resetFrameFilters();
    controller->setFrameViewScope(QStringLiteral("session"));
    QVERIFY(hint->property("text").toString().contains(QStringLiteral("会话身份未记录")));
    auto historical = eventRecord(QStringLiteral("historical-event"));
    historical.sessionId = QStringLiteral("old-session");
    QVERIFY(controller->enqueueEvent(historical));
    QTRY_COMPARE(controller->eventCount(), 1);
    controller->selectEventRow(0);
    QVERIFY(hint->property("text").toString().contains(QStringLiteral("同会话报文")));
    QVERIFY(!hint->property("text").toString().contains(QStringLiteral("adapter-state-hint")));
}

void CommunicationLogWorkflowTest::scopeSelectorsAppearAfterNewSessionsAndChannels()
{
    PanelFixture fixture;
    QVERIFY2(fixture.panel, qPrintable(fixture.component.errorString()));
    auto *controller = fixture.controller();
    QVERIFY(controller);
    controller->setBufferingLimits(20, 20, 1);
    auto *scope = qobject_cast<QQuickItem *>(fixture.find("pnl_communicationlog_scopefilters"));
    auto *sessions = qobject_cast<QQuickItem *>(fixture.find("cmb_communicationlog_session"));
    auto *channels = qobject_cast<QQuickItem *>(fixture.find("cmb_communicationlog_channel"));
    QVERIFY(scope && sessions && channels);
    QVERIFY(!scope->isVisible());
    QVERIFY(controller->enqueueEvent(eventRecord(QStringLiteral("first"))));
    QTRY_COMPARE(controller->eventCount(), 1);
    QVERIFY(!scope->isVisible());

    // 从空/单会话动态变为多会话时，必须出现真实可操作的选择器。
    auto second = eventRecord(QStringLiteral("second"));
    second.sessionId = QStringLiteral("session-2");
    second.remoteEndpoint = QStringLiteral("127.0.0.2:2404");
    QVERIFY(controller->enqueueEvent(second));
    QTRY_COMPARE(controller->eventCount(), 2);
    QTRY_VERIFY(sessions->isVisible());
    QVERIFY(!scope->isVisible());
    QVERIFY(!channels->isVisible());
    QVERIFY(QTest::qWaitForWindowExposed(&fixture.window));
    QTest::mouseClick(&fixture.window, Qt::LeftButton, Qt::NoModifier,
                      sessions->mapToScene(QPointF(sessions->width() / 2, sessions->height() / 2)).toPoint());
    auto *popup = sessions->property("popup").value<QObject *>();
    QVERIFY(popup);
    QTRY_VERIFY(popup->property("visible").toBool());
    QTest::keyClick(&fixture.window, Qt::Key_End);
    QTest::keyClick(&fixture.window, Qt::Key_Return);
    QTRY_COMPARE(controller->sessionFilter(), QStringLiteral("session-2"));
    QCOMPARE(controller->eventCount(), 1);
    QCOMPARE(controller->eventModelObject()->recordAt(0)->summary, QStringLiteral("second"));

    controller->resetFilters();
    controller->clearEvents();
    QTRY_VERIFY(!scope->isVisible());
    // 仅报文产生多会话同样必须打开入口，清空后再次出现也不能自锁。
    auto firstFrame = frameRecord();
    QVERIFY(controller->enqueueFrame(firstFrame));
    firstFrame.sessionId = QStringLiteral("session-2");
    QVERIFY(controller->enqueueFrame(firstFrame));
    QTRY_VERIFY(sessions->isVisible());
    QVERIFY(!scope->isVisible());
    controller->clearFrames();
    QTRY_VERIFY(!scope->isVisible());
    auto otherChannel = eventRecord(QStringLiteral("other-channel"));
    otherChannel.channelId = QStringLiteral("server");
    QVERIFY(controller->enqueueEvent(eventRecord(QStringLiteral("client-channel"))));
    QVERIFY(controller->enqueueEvent(otherChannel));
    QTRY_VERIFY(scope->isVisible() && channels->isVisible());
    QVERIFY(!sessions->isVisible());
    QVERIFY(QMetaObject::invokeMethod(channels, "chosen", Q_ARG(QString, QStringLiteral("server"))));
    QCOMPARE(controller->channelFilter(), QStringLiteral("server"));
    QCOMPARE(controller->eventCount(), 1);
}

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

void CommunicationLogWorkflowTest::structuredMetadataCanBeSearchedInspectedAndExported()
{
    PanelFixture fixture;
    QVERIFY2(fixture.panel, qPrintable(fixture.component.errorString()));
    auto *controller = fixture.controller();
    QVERIFY(controller);
    controller->setBufferingLimits(20, 20, 1);
    const QVariantMap context{
        {QStringLiteral("bufferBytes"), 0}, {QStringLiteral("retryable"), false},
        {QStringLiteral("requestId"), qint64(9223372036854775807LL)},
        {QStringLiteral("nested"), QVariantList{QVariantMap{{QStringLiteral("reason"), QStringLiteral("TokenInNestedList")}},
            QStringList{QStringLiteral("tag-in-stringlist"), QStringLiteral("设备断开")},
            QVariantHash{{QStringLiteral("hashKey"), QStringLiteral("value-in-hash")}}}},
        {QStringLiteral("empty"), QVariantMap{}}, {QStringLiteral("absent"), QVariant{}}};
    const QVariantMap parameters{{QStringLiteral("ioa"), 2567}, {QStringLiteral("enabled"), false}};
    CommunicationEventRecord event;
    event.observedAtUtc = QDateTime(QDate(2026, 1, 1), QTime(11, 11, 11, 111)).toUTC();
    event.protocol = QStringLiteral("custom");
    event.channelId = QStringLiteral("lane");
    event.sessionId = QStringLiteral("current");
    event.severity = QStringLiteral("warning");
    event.categoryKey = QStringLiteral("diagnostic");
    event.categoryLabel = QStringLiteral("Diagnostic");
    event.summary = QStringLiteral("target");
    event.metadata = {{QStringLiteral("errorDomain"), 4}, {QStringLiteral("errorCode"), 8},
        {QStringLiteral("errorContext"), context}, {QStringLiteral("requestParameters"), parameters}};
    QVERIFY(controller->enqueueEvent(event));
    auto other = event;
    other.summary = QStringLiteral("other");
    other.metadata.clear();
    QVERIFY(controller->enqueueEvent(other));
    auto frame = frameRecord();
    frame.metadata.insert(QStringLiteral("reason"), QStringLiteral("TokenInNestedList"));
    QVERIFY(controller->enqueueFrame(frame));
    QTRY_COMPARE(controller->eventCount(), 2);
    QTRY_COMPARE(controller->frameCount(), 1);

    for (const auto &query : {QStringLiteral("BUFFERBYTES"), QStringLiteral("tokeninnestedlist"),
             QStringLiteral("tag-in-stringlist"), QStringLiteral("设备断开"), QStringLiteral("hashKey"),
             QStringLiteral("value-in-hash"), QStringLiteral("false"), QStringLiteral("0"),
             QStringLiteral("9223372036854775807"), QStringLiteral("2567")}) {
        controller->setEventSearchText(query);
        QCOMPARE(controller->eventCount(), 1);
        QCOMPARE(controller->eventModelObject()->recordAt(0)->summary, QStringLiteral("target"));
    }
    controller->setChannelFilter(QStringLiteral("different"));
    QCOMPARE(controller->eventCount(), 0);
    controller->setChannelFilter({});
    controller->setSessionFilter(QStringLiteral("historical"));
    QCOMPARE(controller->eventCount(), 0);
    controller->setSessionFilter({});
    QCOMPARE(controller->eventCount(), 1);
    for (const auto &query : {QStringLiteral("null"), QStringLiteral("missing-value")}) {
        controller->setEventSearchText(query);
        QCOMPARE(controller->eventCount(), 0);
    }
    controller->setEventSearchText(QStringLiteral("   "));
    QCOMPARE(controller->eventCount(), 2);

    fixture.panel->setProperty("searchExpanded", true);
    auto *search = qobject_cast<QQuickItem *>(fixture.find("le_communicationlog_search"));
    QVERIFY(search);
    search->forceActiveFocus();
    for (char key : QByteArray("tokeninnestedlist"))
        QTest::keyClick(&fixture.window, key);
    QTRY_COMPARE(controller->eventCount(), 1);
    QCOMPARE(controller->frameSearchText(), QStringLiteral("tokeninnestedlist"));
    QCOMPARE(controller->frameCount(), 0); // 报文搜索仍使用报文字段，不扩展到事件元数据。
    controller->selectEventRow(0);
    const auto fields = controller->selectedEventEvidence().value("contextFields").toList();
    bool contextVisible = false;
    bool parametersVisible = false;
    for (const auto &field : fields) {
        const auto object = field.toMap();
        const auto json = QJsonDocument::fromJson(object.value("value").toString().toUtf8());
        if (object.value("label") == QStringLiteral("错误上下文")) {
            QCOMPARE(json.object(), QJsonObject::fromVariantMap(context));
            contextVisible = true;
        } else if (object.value("label") == QStringLiteral("请求参数")) {
            QCOMPARE(json.object(), QJsonObject::fromVariantMap(parameters));
            parametersVisible = true;
        }
    }
    QVERIFY(contextVisible && parametersVisible);
    QVERIFY(QMetaObject::invokeMethod(fixture.panel, "showDetails", Q_ARG(QVariant, 0)));
    auto *copy = fixture.find("btn_communicationlog_copyeventdetails");
    QVERIFY(copy && QMetaObject::invokeMethod(copy, "clicked"));
    const auto copied = QJsonDocument::fromJson(QGuiApplication::clipboard()->text().toUtf8());
    QCOMPARE(copied.object().value("metadata").toObject(), QJsonObject::fromVariantMap(event.metadata));

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("events.json"));
    QVERIFY(controller->exportCurrent(QStringLiteral("events"), QUrl::fromLocalFile(path), QStringLiteral("json")));
    QTRY_VERIFY_WITH_TIMEOUT(!controller->exporting(), 5000);
    QVERIFY2(controller->errorMessage().isEmpty(), qPrintable(controller->errorMessage()));
    QFile exported(path);
    QVERIFY(exported.open(QIODevice::ReadOnly));
    const auto document = QJsonDocument::fromJson(exported.readAll());
    QVERIFY(document.isObject());
    const auto records = document.object().value("events").toArray();
    QCOMPARE(records.size(), 1);
    QCOMPARE(records.first().toObject().value("metadata").toObject(), QJsonObject::fromVariantMap(event.metadata));
}

void CommunicationLogWorkflowTest::connectionGroupsScopeBothListsAndAnomalyNavigation()
{
    PanelFixture fixture;
    QVERIFY2(fixture.panel, qPrintable(fixture.component.errorString()));
    auto *log = fixture.controller();
    QVERIFY(log);
    log->setBufferingLimits(20, 20, 1);
    auto *groups = qobject_cast<QQuickItem *>(fixture.find("cmb_communicationlog_sessiongroup"));
    QVERIFY(groups);
    QVERIFY(!groups->isVisible());
    for (int i = 1; i <= 3; ++i) {
        const QString group = i < 3 ? QStringLiteral("first") : QStringLiteral("second");
        auto event = eventRecord(QStringLiteral("attempt-%1").arg(i));
        event.sessionId = QString::number(i);
        event.metadata.insert(QStringLiteral("sessionGroupId"), group);
        event.metadata.insert(QStringLiteral("sessionGroupLabel"), group + QStringLiteral(" connection"));
        event.metadata.insert(QStringLiteral("sessionLabel"), QStringLiteral("attempt %1").arg(i));
        QVERIFY(log->enqueueEvent(event));
        auto frame = frameRecord();
        frame.sessionId = event.sessionId;
        frame.metadata = event.metadata;
        QVERIFY(log->enqueueFrame(frame));
    }
    QTRY_COMPARE(log->eventTotalCount(), 3);
    QTRY_COMPARE(log->frameTotalCount(), 3);
    QTRY_VERIFY(groups->isVisible());
    QCOMPARE(log->sessionGroupOptions(), QStringList({QStringLiteral("first"), QStringLiteral("second")}));
    QCOMPARE(log->sessionGroupLabels().value("first").toString(), QStringLiteral("first connection"));
    QVERIFY(QMetaObject::invokeMethod(groups, "chosen", Q_ARG(QString, QStringLiteral("first"))));
    QCOMPARE(log->eventCount(), 2);
    QCOMPARE(log->frameCount(), 2);
    QCOMPARE(log->sessionOptions(), QStringList({QStringLiteral("1"), QStringLiteral("2")}));
    QCOMPARE(log->sessionLabels().value("2").toString(), QStringLiteral("attempt 2"));
    log->setSessionFilter(QStringLiteral("1"));
    QCOMPARE(log->eventCount(), 1);
    QCOMPARE(log->frameCount(), 1);
    log->setSessionFilter({});
    log->setEventSearchText(QStringLiteral("hidden"));
    QVERIFY(log->selectLatestAnomaly());
    QCOMPARE(log->selectedEventData().value("summary").toString(), QStringLiteral("attempt-2"));
    QCOMPARE(log->sessionGroupFilter(), QStringLiteral("first"));
    QCOMPARE(log->eventCount(), 2);
    log->setSessionFilter(QStringLiteral("2"));
    log->setSessionGroupFilter(QStringLiteral("second"));
    QVERIFY(log->sessionFilter().isEmpty());
    QCOMPARE(log->eventCount(), 1);
    QCOMPARE(log->frameCount(), 1);
    QCOMPARE(log->eventModelObject()->filterState().value("sessionGroup").toString(), QStringLiteral("second"));
    QCOMPARE(log->frameModelObject()->filterState().value("sessionGroup").toString(), QStringLiteral("second"));
    log->setSessionGroupFilter(QStringLiteral("missing"));
    QCOMPARE(log->eventCount(), 0);
    QCOMPARE(log->frameCount(), 0);
    QVERIFY(!log->selectLatestAnomaly());
    log->setChannelFilter(QStringLiteral("different"));
    QVERIFY(log->sessionGroupFilter().isEmpty());
    log->resetFilters();
    QCOMPARE(log->eventCount(), 3);
    QCOMPARE(log->frameCount(), 3);
    log->setSessionGroupFilter(QStringLiteral("first"));
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("group.json"));
    QVERIFY(log->exportCurrent(QStringLiteral("events"), QUrl::fromLocalFile(path), QStringLiteral("json")));
    QTRY_VERIFY(!log->exporting());
    QFile exported(path);
    QVERIFY(exported.open(QIODevice::ReadOnly));
    const auto document = QJsonDocument::fromJson(exported.readAll()).object();
    QCOMPARE(document.value("events").toArray().size(), 2);
    QCOMPARE(document.value("context").toObject().value("filters").toObject().value("sessionGroup").toString(),
             QStringLiteral("first"));
    auto *clear = fixture.find("btn_communicationlog_cleareventfilters");
    QVERIFY(clear);
    QTRY_VERIFY(clear->property("visible").toBool());
    log->setFrameDirectionFilter(QStringLiteral("RX"));
    QVERIFY(QMetaObject::invokeMethod(clear, "clicked"));
    QVERIFY(log->sessionGroupFilter().isEmpty());
    QCOMPARE(log->eventCount(), 3);
    QCOMPARE(log->frameCount(), 3);
    QCOMPARE(log->frameDirectionFilter(), QStringLiteral("RX"));
    log->resetFilters();
    // 来源会话不变，仅新增分组或标签时也必须通知下拉框更新。
    auto sameSession = eventRecord(QStringLiteral("metadata-only-option"));
    sameSession.sessionId = QStringLiteral("1");
    sameSession.metadata.insert(QStringLiteral("sessionGroupId"), QStringLiteral("third"));
    sameSession.metadata.insert(QStringLiteral("sessionGroupLabel"), QStringLiteral("third connection"));
    QVERIFY(log->enqueueEvent(sameSession));
    QTRY_COMPARE(groups->property("choices").toStringList().size(), 3);
    auto frameOnly = frameRecord();
    frameOnly.sessionId = QStringLiteral("1");
    frameOnly.metadata.insert(QStringLiteral("sessionGroupId"), QStringLiteral("fourth"));
    QVERIFY(log->enqueueFrame(frameOnly));
    QTRY_COMPARE(groups->property("choices").toStringList().size(), 4);
    log->clearEvents();
    log->clearFrames();
    QTRY_VERIFY(!groups->isVisible());
    QVERIFY(log->sessionGroupOptions().isEmpty());
}

void CommunicationLogWorkflowTest::connectionStatusIsAvailableOnDemand_data()
{
    QTest::addColumn<QSize>("size");
    QTest::newRow("wide") << QSize(1280, 720);
    QTest::newRow("narrow") << QSize(760, 420);
}

void CommunicationLogWorkflowTest::connectionStatusIsAvailableOnDemand()
{
    QFETCH(QSize, size);
    PanelFixture fixture;
    QVERIFY2(fixture.panel, qPrintable(fixture.component.errorString()));
    QSignalSpy warnings(&fixture.engine, &QQmlEngine::warnings);
    fixture.window.resize(size);
    fixture.panel->setSize(size);
    QVERIFY(QTest::qWaitForWindowExposed(&fixture.window));
    auto *log = fixture.controller();
    QVERIFY(log);
    log->setBufferingLimits(20, 20, 1);
    QVERIFY(log->enqueueEvent(eventRecord(QStringLiteral("retained-event"))));
    QVERIFY(log->enqueueFrame(frameRecord()));
    QTRY_COMPARE(log->eventCount(), 1);
    QTRY_COMPARE(log->frameCount(), 1);
    log->selectEventRow(0);
    log->setPaused(true);
    const auto selected = log->selectedEventData();
    auto *events = qobject_cast<QQuickItem *>(fixture.find("lsv_communicationlog_events"));
    auto *frames = qobject_cast<QQuickItem *>(fixture.find("lsv_communicationlog_frames"));
    auto *statusText = qobject_cast<QQuickItem *>(fixture.find("txb_communicationlog_connectionstatus"));
    auto *dialog = fixture.find("dlg_communicationlog_connectionstatus");
    auto *more = fixture.find("btn_communicationlog_more");
    auto *entry = fixture.find("btn_communicationlog_connectionstatus");
    QVERIFY(events && frames && statusText && dialog && more && entry);
    QTRY_VERIFY(events->height() > 0);
    const qreal eventHeight = events->height();
    const qreal frameHeight = frames->height();
    QVERIFY(!entry->property("visible").toBool());
    fixture.panel->setProperty("connectionSummary", QStringLiteral("当前监听 · 已停止 · TCP 连接 0 · STARTDT 已激活 0"));
    fixture.panel->setProperty("connectionSummaryDetail", QStringLiteral("监听 0.0.0.0:2404 · 全部在线会话，历史日志筛选不改变实时状态"));
    QCoreApplication::processEvents();
    QVERIFY(!dialog->property("visible").toBool());
    QVERIFY(!statusText->isVisible());
    // 仅提供连接状态时，列表可用高度不能缩小；全屏日志也不恢复常驻状态行。
    QCOMPARE(events->height(), eventHeight);
    QCOMPARE(frames->height(), frameHeight);
    fixture.panel->setProperty("expanded", true);
    QVERIFY(!statusText->isVisible());
    for (int repeat = 0; repeat < 2; ++repeat) {
        QVERIFY(QMetaObject::invokeMethod(more, "clicked"));
        QTRY_VERIFY(entry->property("visible").toBool());
        QVERIFY(QMetaObject::invokeMethod(entry, "triggered"));
        QTRY_VERIFY(dialog->property("visible").toBool());
        QTRY_VERIFY(statusText->isVisible());
        QVERIFY(statusText->property("text").toString().contains(QStringLiteral("TCP 连接 0")));
        QVERIFY(statusText->property("text").toString().contains(QStringLiteral("0.0.0.0:2404")));
        fixture.panel->setProperty("connectionSummaryDetail", QStringLiteral("监听 0.0.0.0:2404 · 状态实时更新"));
        QTRY_VERIFY(statusText->property("text").toString().contains(QStringLiteral("状态实时更新")));
        if (repeat == 0)
            QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
        else
            fixture.panel->setProperty("active", false);
        QTRY_VERIFY(!dialog->property("visible").toBool());
        QTRY_VERIFY(!statusText->isVisible());
        fixture.panel->setProperty("active", true);
        QCOMPARE(log->selectedEventData(), selected);
        QVERIFY(log->paused());
        QCOMPARE(log->eventCount(), 1);
        QCOMPARE(log->frameCount(), 1);
    }
    QCOMPARE(warnings.count(), 0);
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

void CommunicationLogWorkflowTest::snapshotPreservesUnsavedRecordsAndOpensSavedFile()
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
    QVERIFY(controller->snapshotUnsaved());
    QTRY_VERIFY(dialog->property("visible").toBool());
    auto *summary = fixture.find("lbl_communicationlog_snapshot");
    QVERIFY(summary && !summary->property("text").toString().isEmpty());
    QVERIFY(controller->enqueueEvent(eventRecord(QStringLiteral("after-capture"))));

    // 关闭保存窗口不会丢弃已冻结的证据，重新进入仍保存原快照。
    const QString initialSummary = controller->snapshotSummary();
    QVERIFY(QMetaObject::invokeMethod(save, "rejected"));
    QVERIFY(controller->snapshotUnsaved());
    QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
    QCOMPARE(controller->snapshotSummary(), initialSummary);

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString missingPath = directory.filePath(QStringLiteral("missing/snapshot.json"));
    QVERIFY(save->setProperty("selectedFile", QUrl::fromLocalFile(missingPath)));
    QVERIFY(QMetaObject::invokeMethod(save, "accepted"));
    QTRY_VERIFY_WITH_TIMEOUT(!controller->exporting(), 5000);
    QVERIFY(!controller->errorMessage().isEmpty());
    QVERIFY(controller->snapshotUnsaved());
    auto *followup = fixture.find("btn_communicationlog_snapshotfollowup");
    QVERIFY(followup);
    QVERIFY(followup->property("visible").toBool());
    QCOMPARE(followup->property("text").toString(), QStringLiteral("继续保存"));
    QVERIFY(QMetaObject::invokeMethod(followup, "clicked"));
    QCOMPARE(controller->snapshotSummary(), initialSummary);
    const QString filePath = directory.filePath(QStringLiteral("snapshot.json"));
    QVERIFY(save->setProperty("selectedFile", QUrl::fromLocalFile(filePath)));
    QVERIFY(QMetaObject::invokeMethod(save, "accepted"));
    QTRY_VERIFY_WITH_TIMEOUT(!controller->exporting(), 5000);
    QFile exported(filePath);
    QVERIFY(exported.open(QIODevice::ReadOnly));
    const QByteArray content = exported.readAll();
    QVERIFY(content.contains("before-capture"));
    QVERIFY(!content.contains("after-capture"));
    QVERIFY(!controller->snapshotUnsaved());
    QCOMPARE(controller->savedSnapshotUrl(), QUrl::fromLocalFile(filePath));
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
    QVERIFY(controller->snapshotAvailable());
    QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
    QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
    QVERIFY(controller->snapshotUnsaved());
    QVERIFY(QMetaObject::invokeMethod(save, "rejected"));
    QVERIFY(controller->snapshotUnsaved());
    const QString secondSummary = controller->snapshotSummary();
    auto *replace = fixture.find("btn_communicationlog_replacesnapshot");
    auto *confirm = fixture.find("dlg_communicationlog_replacesnapshot");
    QVERIFY(replace && confirm);
    QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
    QVERIFY(QMetaObject::invokeMethod(replace, "clicked"));
    QTRY_VERIFY(confirm->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(confirm, "rejected"));
    QCOMPARE(controller->snapshotSummary(), secondSummary);
    QVERIFY(QMetaObject::invokeMethod(confirm, "close"));
    QVERIFY(QMetaObject::invokeMethod(replace, "clicked"));
    QVERIFY(QMetaObject::invokeMethod(confirm, "accepted"));
    QVERIFY(controller->snapshotUnsaved());
    QVERIFY(controller->snapshotAvailable());
    QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
    auto *discard = fixture.find("btn_communicationlog_discardsnapshot");
    QVERIFY(discard);
    QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
    QVERIFY(QMetaObject::invokeMethod(discard, "clicked"));
    QVERIFY(QMetaObject::invokeMethod(confirm, "accepted"));
    QVERIFY(!controller->snapshotAvailable());
    auto *openSaved = fixture.find("btn_communicationlog_snapshotfollowup");
    QVERIFY(openSaved);
    QVERIFY(QMetaObject::invokeMethod(openSaved, "clicked"));
    QTRY_VERIFY(fixture.find("archive_communicationlog"));
    auto *archive = fixture.find("archive_communicationlog");
    QTRY_COMPARE(archive->property("sourcePath").toString(), filePath);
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

void CommunicationLogWorkflowTest::retainedLimitsAndExportDirectoryPersist()
{
    CommunicationLogController controller;
    // 各用例共用测试模式下的设置文件：先归位到默认偏好，再验证本轮写入的值。
    controller.setRetainedEventLimit(1000);
    controller.setRetainedFrameLimit(500);
    controller.setExportDirectory(QUrl());
    QCOMPARE(controller.retainedEventLimit(), 1000);
    QCOMPARE(controller.retainedFrameLimit(), 500);
    QVERIFY(controller.exportDirectory().isEmpty());

    controller.setRetainedEventLimit(250);
    controller.setRetainedFrameLimit(300);
    QCOMPARE(controller.retainedEventLimit(), 250);
    QCOMPARE(controller.retainedFrameLimit(), 300);
    // 超出允许范围的设置收敛到边界，而不是静默拒绝或写入非法值。
    controller.setRetainedEventLimit(10);
    QCOMPARE(controller.retainedEventLimit(), 200);
    controller.setRetainedEventLimit(50000);
    QCOMPARE(controller.retainedEventLimit(), 20000);
    controller.setRetainedEventLimit(250);

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString expectedDirectory = QDir::cleanPath(directory.path());
    controller.setExportDirectory(QUrl::fromLocalFile(directory.path()));
    QCOMPARE(controller.exportDirectory().toLocalFile(), expectedDirectory);
    // 不存在的目录不覆盖已保存的位置。
    controller.setExportDirectory(
        QUrl::fromLocalFile(directory.filePath(QStringLiteral("missing"))));
    QCOMPARE(controller.exportDirectory().toLocalFile(), expectedDirectory);

    // 同一进程内重建日志控制器后偏好仍然生效。
    CommunicationLogController restored;
    QCOMPARE(restored.retainedEventLimit(), 250);
    QCOMPARE(restored.retainedFrameLimit(), 300);
    QCOMPARE(restored.exportDirectory().toLocalFile(), expectedDirectory);

    // 降低保留上限立即裁剪已保留记录，不等下一次入队。
    CommunicationLogController trimming;
    trimming.setRetainedEventLimit(200);
    trimming.setBufferingLimits(50, 50, 1);
    for (int index = 0; index < 260; ++index) {
        QVERIFY(trimming.enqueueEvent(
            eventRecord(QStringLiteral("retained-%1").arg(index))));
    }
    QTRY_VERIFY_WITH_TIMEOUT(trimming.eventCount() > 0, 3000);
    QVERIFY(trimming.eventCount() <= 200);

    trimming.setRetainedEventLimit(1000);
    trimming.setRetainedFrameLimit(500);
    trimming.setExportDirectory(QUrl());
    QVERIFY(trimming.exportDirectory().isEmpty());
}

void CommunicationLogWorkflowTest::logSettingsDialogAppliesRetainedLimits()
{
    PanelFixture fixture;
    QVERIFY2(fixture.panel, qPrintable(fixture.component.errorString()));
    auto *log = fixture.controller();
    QVERIFY(log);
    log->setRetainedEventLimit(1000);
    log->setRetainedFrameLimit(500);

    auto *openSettings = fixture.find("btn_communicationlog_logsettings");
    QVERIFY(openSettings);
    QVERIFY(QMetaObject::invokeMethod(openSettings, "triggered"));

    QObject *dialog = fixture.find("dlg_communicationlog_logsettings");
    QVERIFY(dialog);
    QTRY_VERIFY(dialog->property("visible").toBool());
    auto *eventLimit = fixture.find("spb_communicationlog_eventlimit");
    auto *frameLimit = fixture.find("spb_communicationlog_framelimit");
    auto *directoryLabel = fixture.find("lbl_communicationlog_exportdir");
    QVERIFY(eventLimit);
    QVERIFY(frameLimit);
    QVERIFY(directoryLabel);
    // 打开时按当前偏好回填，而不是显示模型默认值。
    QCOMPARE(eventLimit->property("value").toInt(), 1000);
    QCOMPARE(frameLimit->property("value").toInt(), 500);

    eventLimit->setProperty("value", 400);
    frameLimit->setProperty("value", 600);
    QVERIFY(QMetaObject::invokeMethod(dialog, "accepted"));
    QCOMPARE(log->retainedEventLimit(), 400);
    QCOMPARE(log->retainedFrameLimit(), 600);

    log->setRetainedEventLimit(1000);
    log->setRetainedFrameLimit(500);
}

int main(int argc, char **argv)
{
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommTests"));
    QCoreApplication::setApplicationName(QStringLiteral("CommunicationLogWorkflowTest"));
    QTemporaryDir settings;
    if (!settings.isValid()) return 1;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
    CommunicationLogWorkflowTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstcommunicationlogworkflow.moc"
