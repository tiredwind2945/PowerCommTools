#include "communicationlogmodels.h"

#include <QRegularExpression>

#include <algorithm>

namespace {
QString timestampText(const QDateTime &utc)
{
    if (!utc.isValid())
        return QStringLiteral("--:--:--.---");
    return utc.toLocalTime().toString(QStringLiteral("HH:mm:ss.zzz"));
}

bool contains(const QString &value, const QString &needle)
{
    return value.contains(needle, Qt::CaseInsensitive);
}

template<typename Record, typename Key, typename Label>
QVariantMap optionLabels(const QVector<Record> &records, Key key, Label label)
{
    QVariantMap result;
    for (const auto &record : records) {
        const QString id = key(record);
        if (!id.isEmpty())
            result.insert(id, label(record).isEmpty() ? id : label(record));
    }
    return result;
}

template<typename Record>
QVariantMap sessionLabelsFor(const QVector<Record> &records, const QString &channel)
{
    QVariantMap result;
    for (const auto &record : records) {
        if (record.sessionId.isEmpty() || (!channel.isEmpty() && channel != record.channelId))
            continue;
        const QString label = record.remoteEndpoint.isEmpty()
            ? record.sessionId : record.remoteEndpoint + QStringLiteral(" · ") + record.sessionId;
        // Events may omit endpoints; don't replace a useful frame endpoint with a bare ID.
        if (!result.contains(record.sessionId) || !record.remoteEndpoint.isEmpty())
            result.insert(record.sessionId, label);
    }
    return result;
}

template<typename Record, typename Value>
QStringList distinctOptions(const QVector<Record> &records, Value value)
{
    QSet<QString> seen;
    QStringList options;
    for (const Record &record : records) {
        const QString item = value(record).trimmed();
        if (!item.isEmpty() && !seen.contains(item)) {
            seen.insert(item);
            options.append(item);
        }
    }
    options.sort(Qt::CaseInsensitive);
    return options;
}
}

CommunicationEventModel::CommunicationEventModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

QVariantMap CommunicationEventModel::categoryLabels() const
{
    return optionLabels(m_records, [](const auto &r) { return r.categoryKey; },
                        [](const auto &r) { return r.categoryLabel; });
}

QVariantMap CommunicationEventModel::sessionLabels(const QString &channelId) const
{
    return sessionLabelsFor(m_records, channelId);
}

QVariantMap ProtocolFrameModel::layerLabels() const
{
    return optionLabels(m_records, [](const auto &r) { return r.layerKey; },
                        [](const auto &r) { return r.layerLabel; });
}

QVariantMap ProtocolFrameModel::functionLabels() const
{
    return optionLabels(m_records, [](const auto &r) { return r.functionKey; },
                        [](const auto &r) { return r.functionLabel; });
}

QVariantMap ProtocolFrameModel::sessionLabels(const QString &channelId) const
{
    return sessionLabelsFor(m_records, channelId);
}

int CommunicationEventModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_visibleRows.size();
}

QVariant CommunicationEventModel::data(const QModelIndex &index, int role) const
{
    const CommunicationEventRecord *record = recordAt(index.row());
    if (!record || index.column() != 0)
        return {};
    switch (role) {
    case SequenceRole: return QVariant::fromValue(record->sequence);
    case TimestampTextRole: return timestampText(record->observedAtUtc);
    case MonotonicOffsetRole: return record->monotonicOffsetUs;
    case ProtocolRole: return record->protocol;
    case ChannelIdRole: return record->channelId;
    case SessionIdRole: return record->sessionId;
    case LocalEndpointRole: return record->localEndpoint;
    case RemoteEndpointRole: return record->remoteEndpoint;
    case SeverityRole: return record->severity;
    case CategoryKeyRole: return record->categoryKey;
    case CategoryLabelRole: return record->categoryLabel;
    case SummaryRole: return record->summary;
    case DetailRole: return record->detail;
    case SourceTextRole: return record->sourceText;
    case CorrelationIdRole: return record->correlationId;
    case HasRelatedFramesRole: return !record->relatedFrameIds.isEmpty()
        || !record->correlationId.isEmpty();
    case SelectedRole: return m_selectedSequences.contains(record->sequence);
    default: return {};
    }
}

QHash<int, QByteArray> CommunicationEventModel::roleNames() const
{
    return {{SequenceRole, "sequence"}, {TimestampTextRole, "timestampText"},
            {MonotonicOffsetRole, "monotonicOffsetUs"}, {ProtocolRole, "protocol"},
            {ChannelIdRole, "channelId"}, {SessionIdRole, "sessionId"},
            {LocalEndpointRole, "localEndpoint"}, {RemoteEndpointRole, "remoteEndpoint"},
            {SeverityRole, "severity"}, {CategoryKeyRole, "categoryKey"},
            {CategoryLabelRole, "categoryLabel"}, {SummaryRole, "summary"},
            {DetailRole, "detail"}, {SourceTextRole, "sourceText"},
            {CorrelationIdRole, "correlationId"},
            {HasRelatedFramesRole, "hasRelatedFrames"}, {SelectedRole, "selected"}};
}

void CommunicationEventModel::appendBatch(QVector<CommunicationEventRecord> records)
{
    if (records.isEmpty())
        return;
    const int oldTotal = m_records.size();
    m_records += std::move(records);
    bool selectionWasDiscarded = false;
    if (m_records.size() > m_maximumRows) {
        const int discard = m_records.size() - m_trimmedRows;
        for (int i = 0; i < discard; ++i)
            selectionWasDiscarded |= m_selectedSequences.remove(m_records.at(i).sequence);
        m_records.erase(m_records.begin(), m_records.begin() + discard);
        m_discardedCount += quint64(discard);
        emit discardedCountChanged();
    }
    rebuildVisible();
    if (m_records.size() != oldTotal)
        emit totalCountChanged();
    if (selectionWasDiscarded)
        emit selectionChanged();
    emit optionsChanged();
}

void CommunicationEventModel::clear()
{
    if (m_records.isEmpty() && m_discardedCount == 0)
        return;
    beginResetModel();
    m_records.clear();
    m_visibleRows.clear();
    m_selectedSequences.clear();
    m_selectionAnchor = -1;
    m_discardedCount = 0;
    endResetModel();
    emit countChanged();
    emit totalCountChanged();
    emit selectionChanged();
    emit discardedCountChanged();
    emit optionsChanged();
}

void CommunicationEventModel::setCapacity(int maximumRows, int trimmedRows)
{
    maximumRows = qMax(1, maximumRows);
    trimmedRows = qBound(1, trimmedRows, maximumRows);
    m_maximumRows = maximumRows;
    m_trimmedRows = trimmedRows;
    if (m_records.size() > m_maximumRows) {
        const int discard = m_records.size() - m_trimmedRows;
        bool selectionWasDiscarded = false;
        for (int i = 0; i < discard; ++i)
            selectionWasDiscarded |= m_selectedSequences.remove(m_records.at(i).sequence);
        m_records.erase(m_records.begin(), m_records.begin() + discard);
        m_discardedCount += quint64(discard);
        emit discardedCountChanged();
        emit totalCountChanged();
        rebuildVisible();
        if (selectionWasDiscarded)
            emit selectionChanged();
    }
}

void CommunicationEventModel::setScopeFilter(const QString &channelId,
                                              const QString &sessionId)
{
    if (m_channelFilter == channelId && m_sessionFilter == sessionId)
        return;
    m_channelFilter = channelId;
    m_sessionFilter = sessionId;
    rebuildVisible();
}

void CommunicationEventModel::setSearchText(const QString &text)
{
    const QString normalized = text.trimmed();
    if (m_searchText == normalized)
        return;
    m_searchText = normalized;
    rebuildVisible();
}

void CommunicationEventModel::setSeverityFilter(const QString &severity)
{
    if (m_severityFilter == severity)
        return;
    m_severityFilter = severity;
    rebuildVisible();
}

void CommunicationEventModel::setCategoryFilter(const QString &categoryKey)
{
    if (m_categoryFilter == categoryKey)
        return;
    m_categoryFilter = categoryKey;
    rebuildVisible();
}

void CommunicationEventModel::setCorrelationFilter(const QString &correlationId)
{
    if (m_correlationFilter == correlationId)
        return;
    m_correlationFilter = correlationId;
    rebuildVisible();
}

void CommunicationEventModel::selectRow(int visibleRow, SelectionMode mode)
{
    const CommunicationEventRecord *record = recordAt(visibleRow);
    if (!record)
        return;
    if (mode == ReplaceSelection) {
        m_selectedSequences = {record->sequence};
        m_selectionAnchor = visibleRow;
    } else if (mode == ToggleSelection) {
        if (m_selectedSequences.contains(record->sequence))
            m_selectedSequences.remove(record->sequence);
        else
            m_selectedSequences.insert(record->sequence);
        m_selectionAnchor = visibleRow;
    } else {
        const int anchor = m_selectionAnchor < 0 ? visibleRow : m_selectionAnchor;
        m_selectedSequences.clear();
        for (int row = qMin(anchor, visibleRow); row <= qMax(anchor, visibleRow); ++row)
            m_selectedSequences.insert(recordAt(row)->sequence);
    }
    notifySelectionChanged();
}

void CommunicationEventModel::clearSelection()
{
    if (m_selectedSequences.isEmpty())
        return;
    m_selectedSequences.clear();
    m_selectionAnchor = -1;
    notifySelectionChanged();
}

const CommunicationEventRecord *CommunicationEventModel::recordAt(int visibleRow) const
{
    if (visibleRow < 0 || visibleRow >= m_visibleRows.size())
        return nullptr;
    return &m_records.at(m_visibleRows.at(visibleRow));
}

const CommunicationEventRecord *CommunicationEventModel::recordBySequence(
    quint64 sequence) const
{
    const auto found = std::find_if(m_records.cbegin(), m_records.cend(),
                                    [sequence](const auto &record) {
        return record.sequence == sequence;
    });
    return found == m_records.cend() ? nullptr : &*found;
}

QVector<CommunicationEventRecord> CommunicationEventModel::visibleRecords() const
{
    QVector<CommunicationEventRecord> result;
    result.reserve(m_visibleRows.size());
    for (int row : m_visibleRows)
        result.append(m_records.at(row));
    return result;
}

QVector<CommunicationEventRecord> CommunicationEventModel::selectedRecords() const
{
    QVector<CommunicationEventRecord> result;
    for (const CommunicationEventRecord &record : m_records) {
        if (m_selectedSequences.contains(record.sequence))
            result.append(record);
    }
    return result;
}

QStringList CommunicationEventModel::channelOptions() const
{
    return distinctOptions(m_records, [](const auto &record) { return record.channelId; });
}

QStringList CommunicationEventModel::sessionOptions(const QString &channelId) const
{
    QVector<CommunicationEventRecord> scoped;
    for (const auto &record : m_records) {
        if (channelId.isEmpty() || record.channelId == channelId)
            scoped.append(record);
    }
    return distinctOptions(scoped, [](const auto &record) { return record.sessionId; });
}

QStringList CommunicationEventModel::severityOptions() const
{
    return distinctOptions(m_records, [](const auto &record) { return record.severity; });
}

QStringList CommunicationEventModel::categoryOptions() const
{
    return distinctOptions(m_records, [](const auto &record) { return record.categoryKey; });
}

bool CommunicationEventModel::matches(const CommunicationEventRecord &record) const
{
    if (!m_channelFilter.isEmpty() && record.channelId != m_channelFilter)
        return false;
    if (!m_sessionFilter.isEmpty() && record.sessionId != m_sessionFilter)
        return false;
    if (!m_severityFilter.isEmpty()
        && record.severity.compare(m_severityFilter, Qt::CaseInsensitive) != 0)
        return false;
    if (!m_categoryFilter.isEmpty() && record.categoryKey != m_categoryFilter)
        return false;
    if (!m_correlationFilter.isEmpty() && record.correlationId != m_correlationFilter)
        return false;
    if (m_searchText.isEmpty())
        return true;
    return contains(timestampText(record.observedAtUtc), m_searchText)
        || contains(record.protocol, m_searchText)
        || contains(record.channelId, m_searchText)
        || contains(record.sessionId, m_searchText)
        || contains(record.localEndpoint, m_searchText)
        || contains(record.remoteEndpoint, m_searchText)
        || contains(record.categoryLabel, m_searchText)
        || contains(record.summary, m_searchText)
        || contains(record.detail, m_searchText)
        || contains(record.sourceText, m_searchText)
        || contains(record.correlationId, m_searchText);
}

void CommunicationEventModel::rebuildVisible()
{
    beginResetModel();
    m_visibleRows.clear();
    for (int row = 0; row < m_records.size(); ++row) {
        if (matches(m_records.at(row)))
            m_visibleRows.append(row);
    }
    endResetModel();
    emit countChanged();
}

void CommunicationEventModel::notifySelectionChanged()
{
    if (!m_visibleRows.isEmpty())
        emit dataChanged(index(0), index(m_visibleRows.size() - 1), {SelectedRole});
    emit selectionChanged();
}

ProtocolFrameModel::ProtocolFrameModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int ProtocolFrameModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_visibleRows.size();
}

QVariant ProtocolFrameModel::data(const QModelIndex &index, int role) const
{
    const ProtocolFrameRecord *record = recordAt(index.row());
    if (!record || index.column() != 0)
        return {};
    switch (role) {
    case SequenceRole: return QVariant::fromValue(record->sequence);
    case TimestampTextRole: return timestampText(record->observedAtUtc);
    case MonotonicOffsetRole: return record->monotonicOffsetUs;
    case ProtocolRole: return record->protocol;
    case ChannelIdRole: return record->channelId;
    case SessionIdRole: return record->sessionId;
    case LocalEndpointRole: return record->localEndpoint;
    case RemoteEndpointRole: return record->remoteEndpoint;
    case DirectionRole: return record->direction;
    case LayerKeyRole: return record->layerKey;
    case LayerLabelRole: return record->layerLabel;
    case FunctionKeyRole: return record->functionKey;
    case FunctionLabelRole: return record->functionLabel;
    case SummaryRole: return record->summary;
    case OriginalByteCountRole: return record->originalByteCount;
    case PreviewHexRole: return previewHex(*record);
    case PreviewTruncatedRole:
        return m_previewByteLimit <= 0
            ? !record->rawBytes.isEmpty()
            : record->originalByteCount > qMin(m_previewByteLimit, record->rawBytes.size());
    case FullDataAvailableRole: return record->fullDataAvailable;
    case CorrelationIdRole: return record->correlationId;
    case ParseStateRole: return record->parseState;
    case ParseErrorRole: return record->parseError;
    case SelectedRole: return m_selectedSequences.contains(record->sequence);
    default: return {};
    }
}

QHash<int, QByteArray> ProtocolFrameModel::roleNames() const
{
    return {{SequenceRole, "sequence"}, {TimestampTextRole, "timestampText"},
            {MonotonicOffsetRole, "monotonicOffsetUs"}, {ProtocolRole, "protocol"},
            {ChannelIdRole, "channelId"}, {SessionIdRole, "sessionId"},
            {LocalEndpointRole, "localEndpoint"}, {RemoteEndpointRole, "remoteEndpoint"},
            {DirectionRole, "direction"}, {LayerKeyRole, "layerKey"},
            {LayerLabelRole, "layerLabel"}, {FunctionKeyRole, "functionKey"},
            {FunctionLabelRole, "functionLabel"}, {SummaryRole, "summary"},
            {OriginalByteCountRole, "originalByteCount"}, {PreviewHexRole, "previewHex"},
            {PreviewTruncatedRole, "previewTruncated"},
            {FullDataAvailableRole, "fullDataAvailable"},
            {CorrelationIdRole, "correlationId"}, {ParseStateRole, "parseState"},
            {ParseErrorRole, "parseError"}, {SelectedRole, "selected"}};
}

void ProtocolFrameModel::appendBatch(QVector<ProtocolFrameRecord> records)
{
    if (records.isEmpty())
        return;
    const int oldTotal = m_records.size();
    m_records += std::move(records);
    bool selectionWasDiscarded = false;
    if (m_records.size() > m_maximumRows) {
        const int discard = m_records.size() - m_trimmedRows;
        for (int i = 0; i < discard; ++i)
            selectionWasDiscarded |= m_selectedSequences.remove(m_records.at(i).sequence);
        m_records.erase(m_records.begin(), m_records.begin() + discard);
        m_discardedCount += quint64(discard);
        emit discardedCountChanged();
    }
    rebuildVisible();
    if (m_records.size() != oldTotal)
        emit totalCountChanged();
    if (selectionWasDiscarded)
        emit selectionChanged();
    emit optionsChanged();
}

void ProtocolFrameModel::clear()
{
    if (m_records.isEmpty() && m_discardedCount == 0)
        return;
    beginResetModel();
    m_records.clear();
    m_visibleRows.clear();
    m_selectedSequences.clear();
    m_selectionAnchor = -1;
    m_discardedCount = 0;
    endResetModel();
    emit countChanged();
    emit totalCountChanged();
    emit selectionChanged();
    emit discardedCountChanged();
    emit optionsChanged();
}

void ProtocolFrameModel::setCapacity(int maximumRows, int trimmedRows)
{
    maximumRows = qMax(1, maximumRows);
    trimmedRows = qBound(1, trimmedRows, maximumRows);
    m_maximumRows = maximumRows;
    m_trimmedRows = trimmedRows;
    if (m_records.size() > m_maximumRows) {
        const int discard = m_records.size() - m_trimmedRows;
        bool selectionWasDiscarded = false;
        for (int i = 0; i < discard; ++i)
            selectionWasDiscarded |= m_selectedSequences.remove(m_records.at(i).sequence);
        m_records.erase(m_records.begin(), m_records.begin() + discard);
        m_discardedCount += quint64(discard);
        emit discardedCountChanged();
        emit totalCountChanged();
        rebuildVisible();
        if (selectionWasDiscarded)
            emit selectionChanged();
    }
}

void ProtocolFrameModel::setPreviewByteLimit(int bytes)
{
    bytes = qBound(0, bytes, 1024 * 1024);
    if (m_previewByteLimit == bytes)
        return;
    m_previewByteLimit = bytes;
    if (!m_visibleRows.isEmpty()) {
        emit dataChanged(index(0), index(m_visibleRows.size() - 1),
                         {PreviewHexRole, PreviewTruncatedRole});
    }
    emit previewByteLimitChanged();
}

void ProtocolFrameModel::setAssociationScope(const QString &protocol, const QString &channel,
                                              const QString &session)
{
    if (m_associationProtocol == protocol && m_associationChannel == channel
        && m_associationSession == session)
        return;
    m_associationProtocol = protocol;
    m_associationChannel = channel;
    m_associationSession = session;
    rebuildVisible();
}

void ProtocolFrameModel::setScopeFilter(const QString &channelId, const QString &sessionId)
{
    if (m_channelFilter == channelId && m_sessionFilter == sessionId)
        return;
    m_channelFilter = channelId;
    m_sessionFilter = sessionId;
    rebuildVisible();
}

void ProtocolFrameModel::setSearchText(const QString &text)
{
    QString normalized = text.trimmed();
    if (normalized.contains(QRegularExpression(QStringLiteral("^[0-9A-Fa-f\\s]+$"))))
        normalized.remove(QRegularExpression(QStringLiteral("\\s+")));
    if (m_searchText == normalized)
        return;
    m_searchText = normalized;
    rebuildVisible();
}

void ProtocolFrameModel::setDirectionFilter(const QString &direction)
{
    if (m_directionFilter == direction)
        return;
    m_directionFilter = direction;
    rebuildVisible();
}

void ProtocolFrameModel::setLayerFilter(const QString &layerKey)
{
    if (m_layerFilter == layerKey)
        return;
    m_layerFilter = layerKey;
    rebuildVisible();
}

void ProtocolFrameModel::setFunctionFilter(const QString &functionKey)
{
    if (m_functionFilter == functionKey)
        return;
    m_functionFilter = functionKey;
    rebuildVisible();
}

void ProtocolFrameModel::setCorrelationFilter(const QString &correlationId)
{
    if (m_correlationFilter == correlationId)
        return;
    m_correlationFilter = correlationId;
    rebuildVisible();
}

void ProtocolFrameModel::setSequenceFilter(const QSet<quint64> &sequences)
{
    if (m_sequenceFilter == sequences)
        return;
    m_sequenceFilter = sequences;
    rebuildVisible();
}

void ProtocolFrameModel::selectRow(int visibleRow, SelectionMode mode)
{
    const ProtocolFrameRecord *record = recordAt(visibleRow);
    if (!record)
        return;
    if (mode == ReplaceSelection) {
        m_selectedSequences = {record->sequence};
        m_selectionAnchor = visibleRow;
    } else if (mode == ToggleSelection) {
        if (m_selectedSequences.contains(record->sequence))
            m_selectedSequences.remove(record->sequence);
        else
            m_selectedSequences.insert(record->sequence);
        m_selectionAnchor = visibleRow;
    } else {
        const int anchor = m_selectionAnchor < 0 ? visibleRow : m_selectionAnchor;
        m_selectedSequences.clear();
        for (int row = qMin(anchor, visibleRow); row <= qMax(anchor, visibleRow); ++row)
            m_selectedSequences.insert(recordAt(row)->sequence);
    }
    notifySelectionChanged();
}

void ProtocolFrameModel::clearSelection()
{
    if (m_selectedSequences.isEmpty())
        return;
    m_selectedSequences.clear();
    m_selectionAnchor = -1;
    notifySelectionChanged();
}

const ProtocolFrameRecord *ProtocolFrameModel::recordAt(int visibleRow) const
{
    if (visibleRow < 0 || visibleRow >= m_visibleRows.size())
        return nullptr;
    return &m_records.at(m_visibleRows.at(visibleRow));
}

const ProtocolFrameRecord *ProtocolFrameModel::recordBySequence(quint64 sequence) const
{
    const auto found = std::find_if(m_records.cbegin(), m_records.cend(),
                                    [sequence](const auto &record) {
        return record.sequence == sequence;
    });
    return found == m_records.cend() ? nullptr : &*found;
}

QVector<ProtocolFrameRecord> ProtocolFrameModel::visibleRecords() const
{
    QVector<ProtocolFrameRecord> result;
    result.reserve(m_visibleRows.size());
    for (int row : m_visibleRows)
        result.append(m_records.at(row));
    return result;
}

QVector<ProtocolFrameRecord> ProtocolFrameModel::selectedRecords() const
{
    QVector<ProtocolFrameRecord> result;
    for (const ProtocolFrameRecord &record : m_records) {
        if (m_selectedSequences.contains(record.sequence))
            result.append(record);
    }
    return result;
}

QStringList ProtocolFrameModel::channelOptions() const
{
    return distinctOptions(m_records, [](const auto &record) { return record.channelId; });
}

QStringList ProtocolFrameModel::sessionOptions(const QString &channelId) const
{
    QVector<ProtocolFrameRecord> scoped;
    for (const auto &record : m_records) {
        if (channelId.isEmpty() || record.channelId == channelId)
            scoped.append(record);
    }
    return distinctOptions(scoped, [](const auto &record) { return record.sessionId; });
}

QStringList ProtocolFrameModel::directionOptions() const
{
    return distinctOptions(m_records, [](const auto &record) { return record.direction; });
}

QStringList ProtocolFrameModel::layerOptions() const
{
    return distinctOptions(m_records, [](const auto &record) { return record.layerKey; });
}

QStringList ProtocolFrameModel::functionOptions() const
{
    return distinctOptions(m_records, [](const auto &record) { return record.functionKey; });
}

bool ProtocolFrameModel::matches(const ProtocolFrameRecord &record) const
{
    if (!m_associationProtocol.isEmpty() && record.protocol != m_associationProtocol)
        return false;
    if (!m_associationChannel.isEmpty() && record.channelId != m_associationChannel)
        return false;
    if (!m_associationSession.isEmpty() && record.sessionId != m_associationSession)
        return false;
    if (!m_channelFilter.isEmpty() && record.channelId != m_channelFilter)
        return false;
    if (!m_sessionFilter.isEmpty() && record.sessionId != m_sessionFilter)
        return false;
    if (!m_directionFilter.isEmpty()
        && record.direction.compare(m_directionFilter, Qt::CaseInsensitive) != 0)
        return false;
    if (!m_layerFilter.isEmpty() && record.layerKey != m_layerFilter)
        return false;
    if (!m_functionFilter.isEmpty() && record.functionKey != m_functionFilter)
        return false;
    if (!m_correlationFilter.isEmpty() && record.correlationId != m_correlationFilter)
        return false;
    if (!m_sequenceFilter.isEmpty() && !m_sequenceFilter.contains(record.sequence))
        return false;
    if (m_searchText.isEmpty())
        return true;
    QString normalizedHex = QString::fromLatin1(record.rawBytes.toHex());
    return contains(timestampText(record.observedAtUtc), m_searchText)
        || contains(record.protocol, m_searchText)
        || contains(record.channelId, m_searchText)
        || contains(record.sessionId, m_searchText)
        || contains(record.localEndpoint, m_searchText)
        || contains(record.remoteEndpoint, m_searchText)
        || contains(record.direction, m_searchText)
        || contains(record.layerKey, m_searchText)
        || contains(record.layerLabel, m_searchText)
        || contains(record.functionKey, m_searchText)
        || contains(record.functionLabel, m_searchText)
        || contains(record.summary, m_searchText)
        || contains(record.correlationId, m_searchText)
        || contains(normalizedHex, m_searchText);
}

void ProtocolFrameModel::rebuildVisible()
{
    beginResetModel();
    m_visibleRows.clear();
    for (int row = 0; row < m_records.size(); ++row) {
        if (matches(m_records.at(row)))
            m_visibleRows.append(row);
    }
    endResetModel();
    emit countChanged();
}

void ProtocolFrameModel::notifySelectionChanged()
{
    if (!m_visibleRows.isEmpty())
        emit dataChanged(index(0), index(m_visibleRows.size() - 1), {SelectedRole});
    emit selectionChanged();
}

QString ProtocolFrameModel::previewHex(const ProtocolFrameRecord &record) const
{
    if (m_previewByteLimit <= 0)
        return {};
    return QString::fromLatin1(record.rawBytes.left(m_previewByteLimit).toHex(' ').toUpper());
}

ProtocolFieldModel::ProtocolFieldModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int ProtocolFieldModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_fields.size();
}

QVariant ProtocolFieldModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_fields.size())
        return {};
    const ProtocolFieldRecord &field = m_fields.at(index.row());
    switch (role) {
    case NameRole: return field.name;
    case ValueRole: return field.value;
    case DescriptionRole: return field.description;
    case DepthRole: return field.depth;
    case ByteOffsetRole: return field.byteOffset;
    case ByteLengthRole: return field.byteLength;
    case ValidRole: return field.valid;
    default: return {};
    }
}

QHash<int, QByteArray> ProtocolFieldModel::roleNames() const
{
    return {{NameRole, "name"}, {ValueRole, "value"},
            {DescriptionRole, "description"}, {DepthRole, "depth"},
            {ByteOffsetRole, "byteOffset"}, {ByteLengthRole, "byteLength"},
            {ValidRole, "valid"}};
}

void ProtocolFieldModel::setFields(QVector<ProtocolFieldRecord> fields)
{
    beginResetModel();
    m_fields = std::move(fields);
    endResetModel();
    emit countChanged();
}

void ProtocolFieldModel::clear()
{
    setFields({});
}
