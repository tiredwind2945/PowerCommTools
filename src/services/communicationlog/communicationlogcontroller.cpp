#include "communicationlogcontroller.h"

#include "communicationlogexporter.h"

#include <QClipboard>
#include <QDir>
#include <QGuiApplication>

#include <algorithm>

namespace {
QStringList mergedOptions(QStringList first, const QStringList &second)
{
    for (const QString &item : second) {
        if (!first.contains(item))
            first.append(item);
    }
    first.sort(Qt::CaseInsensitive);
    return first;
}

QDateTime normalizedUtc(const QDateTime &value)
{
    return value.isValid() ? value.toUTC() : QDateTime::currentDateTimeUtc();
}

QString displayValue(const QString &value)
{
    return value.isEmpty() ? QStringLiteral("-") : value;
}
}

CommunicationLogController::CommunicationLogController(QObject *parent)
    : QObject(parent)
{
    m_clock.start();
    m_flushTimer.setSingleShot(true);
    m_flushTimer.setInterval(100);
    connect(&m_flushTimer, &QTimer::timeout,
            this, &CommunicationLogController::flushPending);
    connect(&m_eventModel, &CommunicationEventModel::countChanged,
            this, &CommunicationLogController::countsChanged);
    connect(&m_eventModel, &CommunicationEventModel::totalCountChanged,
            this, &CommunicationLogController::countsChanged);
    connect(&m_frameModel, &ProtocolFrameModel::countChanged,
            this, &CommunicationLogController::countsChanged);
    connect(&m_frameModel, &ProtocolFrameModel::totalCountChanged,
            this, &CommunicationLogController::countsChanged);
    connect(&m_eventModel, &CommunicationEventModel::totalCountChanged, this, [this] {
        // 记录插入后内容不再变化：选中记录仍然存在时，每批刷新无需重新通知详情。
        if (m_selectedEventSequence == 0
            || m_eventModel.recordBySequence(m_selectedEventSequence)) {
            return;
        }
        m_selectedEventSequence = 0;
        emit selectedEventChanged();
    });
    connect(&m_frameModel, &ProtocolFrameModel::totalCountChanged, this, [this] {
        const auto *record = m_frameModel.recordBySequence(m_selectedFrameSequence);
        if (m_selectedFrameSequence == 0 || record)
            return;
        // 只有选中的报文被容量裁剪淘汰时才需要清空选择与字段模型。
        m_selectedFrameSequence = 0;
        m_fieldModel.setFields({});
        emit selectedFrameChanged();
    });
    connect(&m_eventModel, &CommunicationEventModel::selectionChanged,
            this, &CommunicationLogController::selectionChanged);
    connect(&m_frameModel, &ProtocolFrameModel::selectionChanged,
            this, &CommunicationLogController::selectionChanged);
    connect(&m_eventModel, &CommunicationEventModel::optionsChanged,
            this, &CommunicationLogController::optionsChanged);
    connect(&m_frameModel, &ProtocolFrameModel::optionsChanged,
            this, &CommunicationLogController::optionsChanged);
    connect(&m_eventModel, &CommunicationEventModel::discardedCountChanged,
            this, &CommunicationLogController::pendingStateChanged);
    connect(&m_frameModel, &ProtocolFrameModel::discardedCountChanged,
            this, &CommunicationLogController::pendingStateChanged);
    connect(this, &CommunicationLogController::selectedEventChanged,
            this, &CommunicationLogController::updateRelatedFrameFilter);
    connect(&m_exportCoordinator, &CommunicationLogExportCoordinator::exportingChanged,
            this, &CommunicationLogController::exportingChanged);
    connect(&m_exportCoordinator, &CommunicationLogExportCoordinator::finished, this,
            [this](bool success, const QString &failure, const QString &path) {
        if (success) {
            setErrorMessage({});
            setStatusMessage(tr("已导出当前筛选结果：%1")
                                 .arg(QDir::toNativeSeparators(path)));
        } else {
            setErrorMessage(failure);
        }
    });
}

void CommunicationLogController::setFollowSelectedEvent(bool enabled)
{
    if (m_followSelectedEvent == enabled)
        return;
    m_followSelectedEvent = enabled;
    if (enabled) {
        updateRelatedFrameFilter();
    } else {
        m_frameModel.setAssociationScope({}, {}, {});
        m_frameCorrelationFilter.clear();
        m_frameModel.setCorrelationFilter({});
        m_frameModel.setSequenceFilter({});
        clearFrameSelection();
        emit frameFilterChanged();
    }
    emit followSelectedEventChanged();
}

void CommunicationLogController::updateRelatedFrameFilter()
{
    if (!m_followSelectedEvent)
        return;
    const auto *event = m_eventModel.recordBySequence(m_selectedEventSequence);
    m_frameModel.setAssociationScope(event ? event->protocol : QString(),
                                    event ? event->channelId : QString(),
                                    event ? event->sessionId : QString());
    m_frameCorrelationFilter = event ? event->correlationId : QString();
    m_frameModel.setCorrelationFilter(m_frameCorrelationFilter);
    QSet<quint64> sequences;
    if (m_frameCorrelationFilter.isEmpty()) {
        if (event)
            sequences = QSet<quint64>(event->relatedFrameIds.cbegin(), event->relatedFrameIds.cend());
        // Assigned record sequences start at one. A missing association must match nothing.
        if (sequences.isEmpty())
            sequences.insert(0);
    }
    m_frameModel.setSequenceFilter(sequences);
    bool selectionVisible = false;
    for (int row = 0; row < m_frameModel.rowCount(); ++row) {
        if (m_frameModel.recordAt(row)->sequence == m_selectedFrameSequence) {
            selectionVisible = true;
            break;
        }
    }
    if (!selectionVisible)
        clearFrameSelection();
    emit frameFilterChanged();
}

void CommunicationLogController::setProtocolDisplayName(const QString &name)
{
    const QString normalized = name.trimmed().isEmpty()
        ? QStringLiteral("通信监视") : name.trimmed();
    if (m_protocolDisplayName == normalized)
        return;
    m_protocolDisplayName = normalized;
    emit protocolDisplayNameChanged();
}

QStringList CommunicationLogController::channelOptions() const
{
    return mergedOptions(m_eventModel.channelOptions(), m_frameModel.channelOptions());
}

QStringList CommunicationLogController::sessionOptions() const
{
    return mergedOptions(m_eventModel.sessionOptions(m_channelFilter),
                         m_frameModel.sessionOptions(m_channelFilter));
}

QVariantMap CommunicationLogController::sessionLabels() const
{
    auto labels = m_eventModel.sessionLabels(m_channelFilter);
    const auto frames = m_frameModel.sessionLabels(m_channelFilter);
    for (auto it = frames.cbegin(); it != frames.cend(); ++it) {
        if (!labels.contains(it.key()) || it.value().toString() != it.key())
            labels.insert(it.key(), it.value());
    }
    return labels;
}

void CommunicationLogController::setChannelFilter(const QString &channelId)
{
    if (m_channelFilter == channelId)
        return;
    m_channelFilter = channelId;
    if (!m_sessionFilter.isEmpty() && !sessionOptions().contains(m_sessionFilter))
        m_sessionFilter.clear();
    updateScopeFilters();
    emit scopeFilterChanged();
    emit optionsChanged();
}

void CommunicationLogController::setSessionFilter(const QString &sessionId)
{
    if (m_sessionFilter == sessionId)
        return;
    m_sessionFilter = sessionId;
    updateScopeFilters();
    emit scopeFilterChanged();
}

void CommunicationLogController::setEventSearchText(const QString &text)
{
    if (m_eventSearchText == text)
        return;
    m_eventSearchText = text;
    m_eventModel.setSearchText(text);
    emit eventFilterChanged();
}

void CommunicationLogController::setEventSeverityFilter(const QString &severity)
{
    if (m_eventSeverityFilter == severity)
        return;
    m_eventSeverityFilter = severity;
    m_eventModel.setSeverityFilter(severity);
    emit eventFilterChanged();
}

void CommunicationLogController::setEventCategoryFilter(const QString &categoryKey)
{
    if (m_eventCategoryFilter == categoryKey)
        return;
    m_eventCategoryFilter = categoryKey;
    m_eventModel.setCategoryFilter(categoryKey);
    emit eventFilterChanged();
}

void CommunicationLogController::setFrameSearchText(const QString &text)
{
    if (m_frameSearchText == text)
        return;
    m_frameSearchText = text;
    m_frameModel.setSearchText(text);
    emit frameFilterChanged();
}

void CommunicationLogController::setFrameDirectionFilter(const QString &direction)
{
    const QString normalized = direction.trimmed().toUpper();
    if (m_frameDirectionFilter == normalized)
        return;
    m_frameDirectionFilter = normalized;
    m_frameModel.setDirectionFilter(normalized);
    emit frameFilterChanged();
}

void CommunicationLogController::setFrameLayerFilter(const QString &layerKey)
{
    if (m_frameLayerFilter == layerKey)
        return;
    m_frameLayerFilter = layerKey;
    m_frameModel.setLayerFilter(layerKey);
    emit frameFilterChanged();
}

void CommunicationLogController::setFrameFunctionFilter(const QString &functionKey)
{
    if (m_frameFunctionFilter == functionKey)
        return;
    m_frameFunctionFilter = functionKey;
    m_frameModel.setFunctionFilter(functionKey);
    emit frameFilterChanged();
}

void CommunicationLogController::setPaused(bool paused)
{
    if (m_paused == paused)
        return;
    m_paused = paused;
    if (m_paused)
        m_flushTimer.stop();
    else
        scheduleFlush();
    emit pausedChanged();
    setStatusMessage(m_paused ? tr("已暂停显示，通信采集继续")
                              : tr("已恢复显示"));
}

void CommunicationLogController::setPreviewByteLimit(int bytes)
{
    const int previous = m_frameModel.previewByteLimit();
    m_frameModel.setPreviewByteLimit(bytes);
    if (previous != m_frameModel.previewByteLimit())
        emit previewByteLimitChanged();
}

quint64 CommunicationLogController::omittedEventCount() const
{
    return m_queueOmittedEvents + m_eventModel.discardedCount();
}

quint64 CommunicationLogController::omittedFrameCount() const
{
    return m_queueOmittedFrames + m_frameModel.discardedCount();
}

QString CommunicationLogController::selectedEventSummary() const
{
    const auto *record = m_eventModel.recordBySequence(m_selectedEventSequence);
    return record ? record->summary : QString();
}

QString CommunicationLogController::selectedEventDetail() const
{
    const auto *record = m_eventModel.recordBySequence(m_selectedEventSequence);
    return record ? record->detail : QString();
}

QString CommunicationLogController::selectedEventCorrelationId() const
{
    const auto *record = m_eventModel.recordBySequence(m_selectedEventSequence);
    return record ? record->correlationId : QString();
}

QString CommunicationLogController::selectedEventContext() const
{
    const auto *record = m_eventModel.recordBySequence(m_selectedEventSequence);
    if (!record)
        return {};
    return tr("协议：%1 · 通道：%2 · 会话：%3\n本地：%4\n对端：%5\n来源：%6")
        .arg(displayValue(record->protocol), displayValue(record->channelId),
             displayValue(record->sessionId), displayValue(record->localEndpoint),
             displayValue(record->remoteEndpoint), displayValue(record->sourceText));
}

QVariantMap CommunicationLogController::selectedEventData() const
{
    const auto *record = m_eventModel.recordBySequence(m_selectedEventSequence);
    if (!record)
        return {};
    return {{QStringLiteral("remoteEndpoint"), record->remoteEndpoint},
            {QStringLiteral("localEndpoint"), record->localEndpoint},
            {QStringLiteral("timestamp"), record->observedAtUtc.toLocalTime().toString(QStringLiteral("HH:mm:ss.zzz"))},
            {QStringLiteral("category"), record->categoryLabel},
            {QStringLiteral("summary"), record->summary},
            {QStringLiteral("detail"), record->detail},
            {QStringLiteral("session"), record->sessionId}};
}

QVariantMap CommunicationLogController::selectedFrameData() const
{
    const auto *record = m_frameModel.recordBySequence(m_selectedFrameSequence);
    if (!record)
        return {};
    return {{QStringLiteral("remoteEndpoint"), record->remoteEndpoint},
            {QStringLiteral("localEndpoint"), record->localEndpoint},
            {QStringLiteral("timestamp"), record->observedAtUtc.toLocalTime().toString(QStringLiteral("HH:mm:ss.zzz"))},
            {QStringLiteral("direction"), record->direction.toLower()},
            {QStringLiteral("function"), record->functionLabel},
            {QStringLiteral("summary"), record->summary},
            {QStringLiteral("byteCount"), record->originalByteCount}};
}

bool CommunicationLogController::selectedEventHasRelatedFrames() const
{
    const auto *record = m_eventModel.recordBySequence(m_selectedEventSequence);
    return record && (!record->correlationId.isEmpty() || !record->relatedFrameIds.isEmpty());
}

QString CommunicationLogController::selectedFrameSummary() const
{
    const auto *record = m_frameModel.recordBySequence(m_selectedFrameSequence);
    return record ? record->summary : QString();
}

QString CommunicationLogController::selectedFrameHex() const
{
    const auto *record = m_frameModel.recordBySequence(m_selectedFrameSequence);
    return record ? CommunicationLogText::frameHexText(record->rawBytes) : QString();
}

QString CommunicationLogController::selectedFrameAscii() const
{
    const auto *record = m_frameModel.recordBySequence(m_selectedFrameSequence);
    return record ? CommunicationLogText::frameAsciiText(record->rawBytes) : QString();
}

QString CommunicationLogController::selectedFrameContext() const
{
    const auto *record = m_frameModel.recordBySequence(m_selectedFrameSequence);
    if (!record)
        return {};
    return tr("协议：%1\n通道：%2\n会话：%3\n本地：%4\n远端：%5\n方向：%6\n原始长度：%7 B\n关联编号：%8")
        .arg(displayValue(record->protocol), displayValue(record->channelId),
             displayValue(record->sessionId), displayValue(record->localEndpoint),
             displayValue(record->remoteEndpoint), displayValue(record->direction))
        .arg(record->originalByteCount)
        .arg(displayValue(record->correlationId));
}

QString CommunicationLogController::selectedFrameCorrelationId() const
{
    const auto *record = m_frameModel.recordBySequence(m_selectedFrameSequence);
    return record ? record->correlationId : QString();
}

QString CommunicationLogController::selectedFrameParseState() const
{
    const auto *record = m_frameModel.recordBySequence(m_selectedFrameSequence);
    return record ? record->parseState : QString();
}

QString CommunicationLogController::selectedFrameParseError() const
{
    const auto *record = m_frameModel.recordBySequence(m_selectedFrameSequence);
    return record ? record->parseError : QString();
}

int CommunicationLogController::selectedFrameByteCount() const
{
    const auto *record = m_frameModel.recordBySequence(m_selectedFrameSequence);
    return record ? record->originalByteCount : 0;
}

int CommunicationLogController::selectedFrameCapturedBytes() const
{
    const auto *record = m_frameModel.recordBySequence(m_selectedFrameSequence);
    return record ? record->rawBytes.size() : 0;
}

bool CommunicationLogController::selectedFrameFullDataAvailable() const
{
    const auto *record = m_frameModel.recordBySequence(m_selectedFrameSequence);
    return record ? record->fullDataAvailable : true;
}

qint64 CommunicationLogController::selectedFrameIntervalUs() const
{
    return m_frameModel.intervalToPreviousVisible(m_selectedFrameSequence);
}

bool CommunicationLogController::selectAdjacentAnomaly(bool forward)
{
    const int rows = m_eventModel.rowCount();
    if (rows == 0) {
        setErrorMessage(tr("当前筛选结果没有可定位的事件"));
        return false;
    }
    int start = -1;
    for (int row = 0; row < rows; ++row) {
        const auto *record = m_eventModel.recordAt(row);
        if (record && record->sequence == m_selectedEventSequence) {
            start = row;
            break;
        }
    }
    const auto isAnomaly = [this](int row) {
        const auto *record = m_eventModel.recordAt(row);
        return record != nullptr
            && (record->severity.compare(QStringLiteral("warning"), Qt::CaseInsensitive) == 0
                || record->severity.compare(QStringLiteral("error"), Qt::CaseInsensitive) == 0);
    };
    for (int step = 1; step <= rows; ++step) {
        // 无选中时：向后从头开始，向前从尾部开始。命中边界即停止，不回绕。
        const int row = forward ? start + step : (start < 0 ? rows - step : start - step);
        if (row < 0 || row >= rows) {
            if (start >= 0)
                break;
            continue;
        }
        if (!isAnomaly(row))
            continue;
        selectEventRow(row);
        emit eventRowRequested(row);
        setErrorMessage({});
        setStatusMessage(tr("已定位到异常：%1")
                             .arg(m_eventModel.recordAt(row)->summary));
        return true;
    }
    setStatusMessage(tr("当前筛选结果没有异常事件"));
    return false;
}

bool CommunicationLogController::enqueueEvent(CommunicationEventRecord record)
{
    QString error;
    if (!validateEvent(record, &error)) {
        setErrorMessage(error);
        return false;
    }
    if (record.sequence == 0)
        record.sequence = m_nextEventSequence++;
    else
        m_nextEventSequence = qMax(m_nextEventSequence, record.sequence + 1);
    record.observedAtUtc = normalizedUtc(record.observedAtUtc);
    if (record.monotonicOffsetUs < 0)
        record.monotonicOffsetUs = m_clock.nsecsElapsed() / 1000;
    if (m_pendingEvents.size() >= m_pendingLimit) {
        m_pendingEvents.dequeue();
        ++m_queueOmittedEvents;
    }
    m_pendingEvents.enqueue(std::move(record));
    // 新增数一直累加，直到面板自动跟随到最新记录或用户主动跳到最新后确认计数；
    // 这样“暂停显示”和“向上滚动暂停跟随”都能提示有 N 条新消息。
    ++m_newEventCount;
    emit pendingStateChanged();
    setErrorMessage({});
    scheduleFlush();
    return true;
}

bool CommunicationLogController::attachCorrelationToLastFrame(
    const QString &correlationId, const QByteArray &frameBytes)
{
    if (correlationId.isEmpty() || frameBytes.isEmpty()) return false;
    // 命令接收帧总是先于“收到命令”事件入队：若它落在上一命令的捕获窗口内，
    // 入队时会被打上过期的旧关联号，因此按字节精确匹配后直接覆盖。
    for (auto it = m_pendingFrames.rbegin(); it != m_pendingFrames.rend(); ++it) {
        if (it->rawBytes == frameBytes && it->direction == QStringLiteral("RX")) {
            it->correlationId = correlationId;
            return true;
        }
    }
    // 批量刷新定时器可能已把命令帧落入模型：兜底直接在模型中覆盖。
    return m_frameModel.attachCorrelationToFrame(correlationId, frameBytes);
}

bool CommunicationLogController::enqueueFrame(ProtocolFrameRecord record)
{
    QString error;
    if (!validateFrame(record, &error)) {
        setErrorMessage(error);
        return false;
    }
    if (record.sequence == 0)
        record.sequence = m_nextFrameSequence++;
    else
        m_nextFrameSequence = qMax(m_nextFrameSequence, record.sequence + 1);
    record.observedAtUtc = normalizedUtc(record.observedAtUtc);
    if (record.monotonicOffsetUs < 0)
        record.monotonicOffsetUs = m_clock.nsecsElapsed() / 1000;
    if (record.originalByteCount <= 0)
        record.originalByteCount = record.rawBytes.size();
    if (m_pendingFrames.size() >= m_pendingLimit) {
        m_pendingFrames.dequeue();
        ++m_queueOmittedFrames;
    }
    m_pendingFrames.enqueue(std::move(record));
    ++m_newFrameCount;
    emit pendingStateChanged();
    setErrorMessage({});
    scheduleFlush();
    return true;
}

void CommunicationLogController::setBufferingLimits(int pendingLimit, int batchSize,
                                                     int refreshIntervalMs)
{
    m_pendingLimit = qBound(1, pendingLimit, 100000);
    m_batchSize = qBound(1, batchSize, 10000);
    m_flushTimer.setInterval(qBound(1, refreshIntervalMs, 60000));
    while (m_pendingEvents.size() > m_pendingLimit) {
        m_pendingEvents.dequeue();
        ++m_queueOmittedEvents;
    }
    while (m_pendingFrames.size() > m_pendingLimit) {
        m_pendingFrames.dequeue();
        ++m_queueOmittedFrames;
    }
    emit pendingStateChanged();
}

void CommunicationLogController::selectEventRow(int visibleRow, int selectionMode)
{
    const auto mode = static_cast<CommunicationEventModel::SelectionMode>(
        qBound(0, selectionMode, 2));
    m_eventModel.selectRow(visibleRow, mode);
    const auto *record = m_eventModel.recordAt(visibleRow);
    m_selectedEventSequence = record ? record->sequence : 0;
    emit selectedEventChanged();
}

void CommunicationLogController::selectFrameRow(int visibleRow, int selectionMode)
{
    const auto mode = static_cast<ProtocolFrameModel::SelectionMode>(
        qBound(0, selectionMode, 2));
    m_frameModel.selectRow(visibleRow, mode);
    const auto *record = m_frameModel.recordAt(visibleRow);
    m_selectedFrameSequence = record ? record->sequence : 0;
    m_fieldModel.setFields(record ? record->fields : QVector<ProtocolFieldRecord>{});
    emit selectedFrameChanged();
}

void CommunicationLogController::clearEventSelection()
{
    m_eventModel.clearSelection();
    m_selectedEventSequence = 0;
    emit selectedEventChanged();
}

void CommunicationLogController::clearFrameSelection()
{
    m_frameModel.clearSelection();
    m_selectedFrameSequence = 0;
    m_fieldModel.clear();
    emit selectedFrameChanged();
}

bool CommunicationLogController::copySelectedEvents()
{
    const QString text = CommunicationLogText::combinedEventCopyText(
        m_eventModel.selectedRecords());
    if (text.isEmpty()) {
        setErrorMessage(tr("请先选择要复制的通信事件"));
        return false;
    }
    QGuiApplication::clipboard()->setText(text);
    setStatusMessage(tr("已复制 %1 条通信事件").arg(m_eventModel.selectedCount()));
    setErrorMessage({});
    return true;
}

bool CommunicationLogController::copySelectedFrames()
{
    const QString text = CommunicationLogText::combinedFrameCopyText(
        m_frameModel.selectedRecords());
    if (text.isEmpty()) {
        setErrorMessage(tr("请先选择要复制的报文"));
        return false;
    }
    QGuiApplication::clipboard()->setText(text);
    setStatusMessage(tr("已复制 %1 条报文").arg(m_frameModel.selectedCount()));
    setErrorMessage({});
    return true;
}

void CommunicationLogController::clearEvents()
{
    m_pendingEvents.clear();
    m_eventModel.clear();
    m_selectedEventSequence = 0;
    m_newEventCount = 0;
    m_queueOmittedEvents = 0;
    emit selectedEventChanged();
    emit pendingStateChanged();
    setStatusMessage(tr("通信事件已清空"));
}

void CommunicationLogController::clearFrames()
{
    m_pendingFrames.clear();
    m_frameModel.clear();
    m_fieldModel.clear();
    m_selectedFrameSequence = 0;
    m_newFrameCount = 0;
    m_queueOmittedFrames = 0;
    emit selectedFrameChanged();
    emit pendingStateChanged();
    setStatusMessage(tr("报文日志已清空"));
}

void CommunicationLogController::resetFilters()
{
    // 统一走各筛选的 setter，避免控制器缓存与模型状态出现两套真相。
    setFollowSelectedEvent(false);
    setChannelFilter({});
    setSessionFilter({});
    setEventSearchText({});
    setEventSeverityFilter({});
    setEventCategoryFilter({});
    setFrameSearchText({});
    setFrameDirectionFilter({});
    setFrameLayerFilter({});
    setFrameFunctionFilter({});
    m_eventCorrelationFilter.clear();
    m_frameCorrelationFilter.clear();
    m_eventModel.setCorrelationFilter({});
    m_frameModel.setCorrelationFilter({});
    m_frameModel.setSequenceFilter({});
    emit eventFilterChanged();
    emit frameFilterChanged();
    // 会话选项按当前通道生成，通道被重置后必须重新求值。
    emit optionsChanged();
    setStatusMessage(tr("筛选条件已重置"));
}

void CommunicationLogController::showRelatedFrames()
{
    const auto *event = m_eventModel.recordBySequence(m_selectedEventSequence);
    if (!event || (event->correlationId.isEmpty() && event->relatedFrameIds.isEmpty())) {
        setErrorMessage(tr("当前事件没有可定位的关联编号"));
        return;
    }
    setFollowSelectedEvent(true);
    updateRelatedFrameFilter();
    emit viewRequested(1);
    setStatusMessage(event->correlationId.isEmpty()
        ? tr("正在显示 %1 条指定关联报文").arg(event->relatedFrameIds.size())
        : tr("正在显示关联报文：%1").arg(event->correlationId));
}

void CommunicationLogController::showRelatedEvents()
{
    const QString correlation = selectedFrameCorrelationId();
    if (correlation.isEmpty()) {
        setErrorMessage(tr("当前报文没有可定位的关联编号"));
        return;
    }
    m_eventCorrelationFilter = correlation;
    m_eventModel.setCorrelationFilter(correlation);
    emit eventFilterChanged();
    emit viewRequested(0);
    setStatusMessage(tr("正在显示关联事件：%1").arg(correlation));
}

void CommunicationLogController::clearCorrelationFilter()
{
    setFollowSelectedEvent(false);
    m_eventCorrelationFilter.clear();
    m_frameCorrelationFilter.clear();
    m_eventModel.setCorrelationFilter({});
    m_frameModel.setCorrelationFilter({});
    m_frameModel.setSequenceFilter({});
    emit eventFilterChanged();
    emit frameFilterChanged();
    setStatusMessage(tr("关联筛选已清除"));
}

void CommunicationLogController::acknowledgePendingCounts()
{
    if (m_newEventCount == 0 && m_newFrameCount == 0)
        return;
    m_newEventCount = 0;
    m_newFrameCount = 0;
    emit pendingStateChanged();
}

bool CommunicationLogController::exportCurrent(const QString &recordKind,
                                                const QUrl &fileUrl,
                                                const QString &formatName)
{
    if (m_exportCoordinator.exporting()) {
        setErrorMessage(tr("已有导出任务正在进行"));
        return false;
    }
    CommunicationLogExporter::Format format;
    if (!CommunicationLogExporter::formatFromName(formatName, &format)) {
        setErrorMessage(tr("不支持的导出格式：%1").arg(formatName));
        return false;
    }
    const bool events = recordKind.compare(QStringLiteral("events"), Qt::CaseInsensitive) == 0;
    const bool frames = recordKind.compare(QStringLiteral("frames"), Qt::CaseInsensitive) == 0;
    if (!events && !frames) {
        setErrorMessage(tr("不支持的记录类型：%1").arg(recordKind));
        return false;
    }
    const QString path = fileUrl.isLocalFile() ? fileUrl.toLocalFile() : fileUrl.toString();

    // 记录快照按值进入后台任务：导出期间的新记录、筛选变化和清空都不影响本次结果。
    // 校验使用已本地化的用户文案，在 GUI 线程完成；编码与写盘交给导出协调器。
    setErrorMessage({});
    setStatusMessage(tr("正在导出当前筛选结果…"));
    QString error;
    if (events) {
        QVector<CommunicationEventRecord> eventRecords = m_eventModel.visibleRecords();
        if (!CommunicationLogExporter::validateEvents(eventRecords, path, format, &error)) {
            setErrorMessage(error);
            return false;
        }
        m_exportCoordinator.startEventExport(std::move(eventRecords), path, format);
    } else {
        QVector<ProtocolFrameRecord> frameRecords = m_frameModel.visibleRecords();
        if (!CommunicationLogExporter::validateFrames(frameRecords, path, format, &error)) {
            setErrorMessage(error);
            return false;
        }
        m_exportCoordinator.startFrameExport(std::move(frameRecords), path, format);
    }
    return true;
}

void CommunicationLogController::scheduleFlush()
{
    if (!m_paused && !m_flushTimer.isActive()
        && (!m_pendingEvents.isEmpty() || !m_pendingFrames.isEmpty())) {
        m_flushTimer.start();
    }
}

void CommunicationLogController::flushPending()
{
    QVector<CommunicationEventRecord> events;
    QVector<ProtocolFrameRecord> frames;
    events.reserve(qMin(m_batchSize, m_pendingEvents.size()));
    frames.reserve(qMin(m_batchSize, m_pendingFrames.size()));
    for (int i = 0; i < m_batchSize && !m_pendingEvents.isEmpty(); ++i)
        events.append(m_pendingEvents.dequeue());
    for (int i = 0; i < m_batchSize && !m_pendingFrames.isEmpty(); ++i)
        frames.append(m_pendingFrames.dequeue());
    m_eventModel.appendBatch(std::move(events));
    m_frameModel.appendBatch(std::move(frames));
    emit pendingStateChanged();
    if (!m_pendingEvents.isEmpty() || !m_pendingFrames.isEmpty())
        scheduleFlush();
}

void CommunicationLogController::updateScopeFilters()
{
    m_eventModel.setScopeFilter(m_channelFilter, m_sessionFilter);
    m_frameModel.setScopeFilter(m_channelFilter, m_sessionFilter);
}

void CommunicationLogController::setStatusMessage(const QString &message)
{
    if (m_statusMessage == message)
        return;
    m_statusMessage = message;
    emit statusMessageChanged();
}

void CommunicationLogController::setErrorMessage(const QString &message)
{
    if (m_errorMessage == message)
        return;
    m_errorMessage = message;
    emit errorMessageChanged();
}

bool CommunicationLogController::validateEvent(const CommunicationEventRecord &record,
                                               QString *error) const
{
    if (record.protocol.trimmed().isEmpty())
        *error = tr("通信事件缺少协议标识");
    else if (record.channelId.trimmed().isEmpty())
        *error = tr("通信事件缺少通道标识");
    else if (record.severity.trimmed().isEmpty())
        *error = tr("通信事件缺少严重级别");
    else if (record.categoryKey.trimmed().isEmpty())
        *error = tr("通信事件缺少分类键");
    else if (record.summary.trimmed().isEmpty())
        *error = tr("通信事件摘要为空");
    else
        return true;
    return false;
}

bool CommunicationLogController::validateFrame(const ProtocolFrameRecord &record,
                                               QString *error) const
{
    if (record.protocol.trimmed().isEmpty())
        *error = tr("报文记录缺少协议标识");
    else if (record.channelId.trimmed().isEmpty())
        *error = tr("报文记录缺少通道标识");
    else if (record.direction.compare(QStringLiteral("RX"), Qt::CaseInsensitive) != 0
             && record.direction.compare(QStringLiteral("TX"), Qt::CaseInsensitive) != 0
             && record.direction.compare(QStringLiteral("Unknown"), Qt::CaseInsensitive) != 0)
        *error = tr("报文方向必须是 RX、TX 或 Unknown");
    else if (record.layerKey.trimmed().isEmpty())
        *error = tr("报文记录缺少协议层标识");
    else if (record.functionKey.trimmed().isEmpty())
        *error = tr("报文记录缺少消息类型键");
    else if (record.rawBytes.isEmpty() && record.fullDataAvailable)
        *error = tr("完整原始报文不能为空");
    else
        return true;
    return false;
}
