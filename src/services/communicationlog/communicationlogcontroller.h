#pragma once

#include "communicationlogmodels.h"

#include <QQueue>
#include <QTimer>
#include <QUrl>

class CommunicationLogController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QAbstractItemModel *eventModel READ eventModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *frameModel READ frameModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *fieldModel READ fieldModel CONSTANT)
    Q_PROPERTY(QString protocolDisplayName READ protocolDisplayName WRITE setProtocolDisplayName NOTIFY protocolDisplayNameChanged)
    Q_PROPERTY(QStringList channelOptions READ channelOptions NOTIFY optionsChanged)
    Q_PROPERTY(QStringList sessionOptions READ sessionOptions NOTIFY optionsChanged)
    Q_PROPERTY(QStringList eventSeverityOptions READ eventSeverityOptions NOTIFY optionsChanged)
    Q_PROPERTY(QStringList eventCategoryOptions READ eventCategoryOptions NOTIFY optionsChanged)
    Q_PROPERTY(QStringList frameLayerOptions READ frameLayerOptions NOTIFY optionsChanged)
    Q_PROPERTY(QStringList frameFunctionOptions READ frameFunctionOptions NOTIFY optionsChanged)
    Q_PROPERTY(QVariantMap eventCategoryLabels READ eventCategoryLabels NOTIFY optionsChanged)
    Q_PROPERTY(QVariantMap frameLayerLabels READ frameLayerLabels NOTIFY optionsChanged)
    Q_PROPERTY(QVariantMap frameFunctionLabels READ frameFunctionLabels NOTIFY optionsChanged)
    Q_PROPERTY(QVariantMap sessionLabels READ sessionLabels NOTIFY optionsChanged)
    Q_PROPERTY(QString channelFilter READ channelFilter WRITE setChannelFilter NOTIFY scopeFilterChanged)
    Q_PROPERTY(QString sessionFilter READ sessionFilter WRITE setSessionFilter NOTIFY scopeFilterChanged)
    Q_PROPERTY(QString eventSearchText READ eventSearchText WRITE setEventSearchText NOTIFY eventFilterChanged)
    Q_PROPERTY(QString eventSeverityFilter READ eventSeverityFilter WRITE setEventSeverityFilter NOTIFY eventFilterChanged)
    Q_PROPERTY(QString eventCategoryFilter READ eventCategoryFilter WRITE setEventCategoryFilter NOTIFY eventFilterChanged)
    Q_PROPERTY(QString frameSearchText READ frameSearchText WRITE setFrameSearchText NOTIFY frameFilterChanged)
    Q_PROPERTY(QString frameDirectionFilter READ frameDirectionFilter WRITE setFrameDirectionFilter NOTIFY frameFilterChanged)
    Q_PROPERTY(QString frameLayerFilter READ frameLayerFilter WRITE setFrameLayerFilter NOTIFY frameFilterChanged)
    Q_PROPERTY(QString frameFunctionFilter READ frameFunctionFilter WRITE setFrameFunctionFilter NOTIFY frameFilterChanged)
    Q_PROPERTY(bool paused READ paused WRITE setPaused NOTIFY pausedChanged)
    Q_PROPERTY(bool followSelectedEvent READ followSelectedEvent WRITE setFollowSelectedEvent NOTIFY followSelectedEventChanged)
    Q_PROPERTY(bool relatedEventsOnly READ relatedEventsOnly NOTIFY eventFilterChanged)
    Q_PROPERTY(int previewByteLimit READ previewByteLimit WRITE setPreviewByteLimit NOTIFY previewByteLimitChanged)
    Q_PROPERTY(int eventCount READ eventCount NOTIFY countsChanged)
    Q_PROPERTY(int eventTotalCount READ eventTotalCount NOTIFY countsChanged)
    Q_PROPERTY(int frameCount READ frameCount NOTIFY countsChanged)
    Q_PROPERTY(int frameTotalCount READ frameTotalCount NOTIFY countsChanged)
    Q_PROPERTY(int selectedEventCount READ selectedEventCount NOTIFY selectionChanged)
    Q_PROPERTY(int selectedFrameCount READ selectedFrameCount NOTIFY selectionChanged)
    Q_PROPERTY(quint64 newEventCount READ newEventCount NOTIFY pendingStateChanged)
    Q_PROPERTY(quint64 newFrameCount READ newFrameCount NOTIFY pendingStateChanged)
    Q_PROPERTY(quint64 omittedEventCount READ omittedEventCount NOTIFY pendingStateChanged)
    Q_PROPERTY(quint64 omittedFrameCount READ omittedFrameCount NOTIFY pendingStateChanged)
    Q_PROPERTY(int pendingEventCount READ pendingEventCount NOTIFY pendingStateChanged)
    Q_PROPERTY(int pendingFrameCount READ pendingFrameCount NOTIFY pendingStateChanged)
    Q_PROPERTY(QString selectedEventSummary READ selectedEventSummary NOTIFY selectedEventChanged)
    Q_PROPERTY(QString selectedEventDetail READ selectedEventDetail NOTIFY selectedEventChanged)
    Q_PROPERTY(QString selectedEventContext READ selectedEventContext NOTIFY selectedEventChanged)
    Q_PROPERTY(QVariantMap selectedEventData READ selectedEventData NOTIFY selectedEventChanged)
    Q_PROPERTY(QVariantMap selectedFrameData READ selectedFrameData NOTIFY selectedFrameChanged)
    Q_PROPERTY(QString selectedEventCorrelationId READ selectedEventCorrelationId NOTIFY selectedEventChanged)
    Q_PROPERTY(bool selectedEventHasRelatedFrames READ selectedEventHasRelatedFrames NOTIFY selectedEventChanged)
    Q_PROPERTY(QString selectedFrameSummary READ selectedFrameSummary NOTIFY selectedFrameChanged)
    Q_PROPERTY(QString selectedFrameHex READ selectedFrameHex NOTIFY selectedFrameChanged)
    Q_PROPERTY(QString selectedFrameAscii READ selectedFrameAscii NOTIFY selectedFrameChanged)
    Q_PROPERTY(QString selectedFrameContext READ selectedFrameContext NOTIFY selectedFrameChanged)
    Q_PROPERTY(QString selectedFrameCorrelationId READ selectedFrameCorrelationId NOTIFY selectedFrameChanged)
    Q_PROPERTY(QString selectedFrameParseState READ selectedFrameParseState NOTIFY selectedFrameChanged)
    Q_PROPERTY(QString selectedFrameParseError READ selectedFrameParseError NOTIFY selectedFrameChanged)
    Q_PROPERTY(int selectedFrameByteCount READ selectedFrameByteCount NOTIFY selectedFrameChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)

public:
    explicit CommunicationLogController(QObject *parent = nullptr);

    QAbstractItemModel *eventModel() { return &m_eventModel; }
    QAbstractItemModel *frameModel() { return &m_frameModel; }
    QAbstractItemModel *fieldModel() { return &m_fieldModel; }
    CommunicationEventModel *eventModelObject() { return &m_eventModel; }
    ProtocolFrameModel *frameModelObject() { return &m_frameModel; }

    QString protocolDisplayName() const { return m_protocolDisplayName; }
    void setProtocolDisplayName(const QString &name);
    QStringList channelOptions() const;
    QStringList sessionOptions() const;
    QStringList eventSeverityOptions() const { return m_eventModel.severityOptions(); }
    QStringList eventCategoryOptions() const { return m_eventModel.categoryOptions(); }
    QStringList frameLayerOptions() const { return m_frameModel.layerOptions(); }
    QStringList frameFunctionOptions() const { return m_frameModel.functionOptions(); }
    QVariantMap eventCategoryLabels() const { return m_eventModel.categoryLabels(); }
    QVariantMap frameLayerLabels() const { return m_frameModel.layerLabels(); }
    QVariantMap frameFunctionLabels() const { return m_frameModel.functionLabels(); }
    QVariantMap sessionLabels() const;

    QString channelFilter() const { return m_channelFilter; }
    void setChannelFilter(const QString &channelId);
    QString sessionFilter() const { return m_sessionFilter; }
    void setSessionFilter(const QString &sessionId);
    QString eventSearchText() const { return m_eventSearchText; }
    void setEventSearchText(const QString &text);
    QString eventSeverityFilter() const { return m_eventSeverityFilter; }
    void setEventSeverityFilter(const QString &severity);
    QString eventCategoryFilter() const { return m_eventCategoryFilter; }
    void setEventCategoryFilter(const QString &categoryKey);
    QString frameSearchText() const { return m_frameSearchText; }
    void setFrameSearchText(const QString &text);
    QString frameDirectionFilter() const { return m_frameDirectionFilter; }
    void setFrameDirectionFilter(const QString &direction);
    QString frameLayerFilter() const { return m_frameLayerFilter; }
    void setFrameLayerFilter(const QString &layerKey);
    QString frameFunctionFilter() const { return m_frameFunctionFilter; }
    void setFrameFunctionFilter(const QString &functionKey);

    bool paused() const { return m_paused; }
    bool followSelectedEvent() const { return m_followSelectedEvent; }
    bool relatedEventsOnly() const { return !m_eventCorrelationFilter.isEmpty(); }
    void setFollowSelectedEvent(bool enabled);
    void setPaused(bool paused);
    int previewByteLimit() const { return m_frameModel.previewByteLimit(); }
    void setPreviewByteLimit(int bytes);

    int eventCount() const { return m_eventModel.rowCount(); }
    int eventTotalCount() const { return m_eventModel.totalCount(); }
    int frameCount() const { return m_frameModel.rowCount(); }
    int frameTotalCount() const { return m_frameModel.totalCount(); }
    int selectedEventCount() const { return m_eventModel.selectedCount(); }
    int selectedFrameCount() const { return m_frameModel.selectedCount(); }
    quint64 newEventCount() const { return m_newEventCount; }
    quint64 newFrameCount() const { return m_newFrameCount; }
    quint64 omittedEventCount() const;
    quint64 omittedFrameCount() const;
    int pendingEventCount() const { return m_pendingEvents.size(); }
    int pendingFrameCount() const { return m_pendingFrames.size(); }

    QString selectedEventSummary() const;
    QString selectedEventDetail() const;
    QString selectedEventContext() const;
    QVariantMap selectedEventData() const;
    QVariantMap selectedFrameData() const;
    QString selectedEventCorrelationId() const;
    bool selectedEventHasRelatedFrames() const;
    QString selectedFrameSummary() const;
    QString selectedFrameHex() const;
    QString selectedFrameAscii() const;
    QString selectedFrameContext() const;
    QString selectedFrameCorrelationId() const;
    QString selectedFrameParseState() const;
    QString selectedFrameParseError() const;
    int selectedFrameByteCount() const;
    QString statusMessage() const { return m_statusMessage; }
    QString errorMessage() const { return m_errorMessage; }

    bool enqueueEvent(CommunicationEventRecord record);
    bool enqueueFrame(ProtocolFrameRecord record);
    void setBufferingLimits(int pendingLimit, int batchSize, int refreshIntervalMs);

    Q_INVOKABLE void selectEventRow(int visibleRow, int selectionMode = 0);
    Q_INVOKABLE void selectFrameRow(int visibleRow, int selectionMode = 0);
    Q_INVOKABLE void clearEventSelection();
    Q_INVOKABLE void clearFrameSelection();
    Q_INVOKABLE bool copySelectedEvents();
    Q_INVOKABLE bool copySelectedFrames();
    Q_INVOKABLE void clearEvents();
    Q_INVOKABLE void clearFrames();
    Q_INVOKABLE void resetFilters();
    Q_INVOKABLE void showRelatedFrames();
    Q_INVOKABLE void showRelatedEvents();
    Q_INVOKABLE void clearCorrelationFilter();
    Q_INVOKABLE void acknowledgePendingCounts();
    Q_INVOKABLE bool exportCurrent(const QString &recordKind, const QUrl &fileUrl,
                                   const QString &formatName);

signals:
    void protocolDisplayNameChanged();
    void optionsChanged();
    void scopeFilterChanged();
    void eventFilterChanged();
    void frameFilterChanged();
    void pausedChanged();
    void followSelectedEventChanged();
    void previewByteLimitChanged();
    void countsChanged();
    void selectionChanged();
    void pendingStateChanged();
    void selectedEventChanged();
    void selectedFrameChanged();
    void statusMessageChanged();
    void errorMessageChanged();
    void viewRequested(int tabIndex);

private:
    void scheduleFlush();
    void flushPending();
    void updateScopeFilters();
    void updateRelatedFrameFilter();
    void setStatusMessage(const QString &message);
    void setErrorMessage(const QString &message);
    bool validateEvent(const CommunicationEventRecord &record, QString *error) const;
    bool validateFrame(const ProtocolFrameRecord &record, QString *error) const;
    static QString combinedCopyText(const QVector<CommunicationEventRecord> &records);
    static QString combinedCopyText(const QVector<ProtocolFrameRecord> &records);

    CommunicationEventModel m_eventModel;
    ProtocolFrameModel m_frameModel;
    ProtocolFieldModel m_fieldModel;
    QQueue<CommunicationEventRecord> m_pendingEvents;
    QQueue<ProtocolFrameRecord> m_pendingFrames;
    QTimer m_flushTimer;
    int m_pendingLimit = 500;
    int m_batchSize = 64;
    bool m_paused = false;
    bool m_followSelectedEvent = false;
    quint64 m_nextEventSequence = 1;
    quint64 m_nextFrameSequence = 1;
    quint64 m_queueOmittedEvents = 0;
    quint64 m_queueOmittedFrames = 0;
    quint64 m_newEventCount = 0;
    quint64 m_newFrameCount = 0;
    QString m_protocolDisplayName = QStringLiteral("通信监视");
    QString m_channelFilter;
    QString m_sessionFilter;
    QString m_eventSearchText;
    QString m_eventSeverityFilter;
    QString m_eventCategoryFilter;
    QString m_frameSearchText;
    QString m_frameDirectionFilter;
    QString m_frameLayerFilter;
    QString m_frameFunctionFilter;
    QString m_eventCorrelationFilter;
    QString m_frameCorrelationFilter;
    quint64 m_selectedEventSequence = 0;
    quint64 m_selectedFrameSequence = 0;
    QString m_statusMessage;
    QString m_errorMessage;
};
