#include "iec61850clientmodels.h"

Iec61850ClientReportModel::Iec61850ClientReportModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int Iec61850ClientReportModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant Iec61850ClientReportModel::data(const QModelIndex &index, int role) const
{
    const auto *item = row(index.row());
    if (!item)
        return {};
    switch (role) {
    case ReferenceRole: return item->displayReference;
    case KindRole: return item->kind;
    case DatasetRole: return item->dataset;
    case TriggerRole: return item->triggerOptions;
    case StateRole: return item->enabled ? tr("已订阅") : tr("未订阅");
    case EnabledRole: return item->enabled;
    case UpdatedRole:
        return item->updatedAt.isValid()
            ? item->updatedAt.toLocalTime().toString(QStringLiteral("HH:mm:ss"))
            : QStringLiteral("—");
    default: return {};
    }
}

QHash<int, QByteArray> Iec61850ClientReportModel::roleNames() const
{
    return {{ReferenceRole, "rcb"}, {KindRole, "kind"},
            {DatasetRole, "dataset"}, {TriggerRole, "trigger"},
            {StateRole, "state"}, {EnabledRole, "subscribed"},
            {UpdatedRole, "updated"}};
}

void Iec61850ClientReportModel::setRows(QVector<Iec61850ClientReportRow> rows)
{
    beginResetModel();
    m_rows = std::move(rows);
    endResetModel();
}

const Iec61850ClientReportRow *Iec61850ClientReportModel::row(int index) const
{
    return index >= 0 && index < m_rows.size() ? &m_rows.at(index) : nullptr;
}

void Iec61850ClientReportModel::setEnabled(const QString &domain,
                                           const QString &reference, bool enabled)
{
    for (int index = 0; index < m_rows.size(); ++index) {
        auto &row = m_rows[index];
        if (row.domain != domain || row.reference != reference)
            continue;
        row.enabled = enabled;
        emit dataChanged(this->index(index), this->index(index),
                         {StateRole, EnabledRole});
        return;
    }
}

void Iec61850ClientReportModel::clearEnabled()
{
    bool changed = false;
    for (auto &row : m_rows) {
        if (!row.enabled)
            continue;
        row.enabled = false;
        changed = true;
    }
    if (changed && !m_rows.isEmpty())
        emit dataChanged(index(0), index(m_rows.size() - 1), {StateRole, EnabledRole});
}

void Iec61850ClientReportModel::refreshTranslations()
{
    if (!m_rows.isEmpty())
        emit dataChanged(index(0), index(m_rows.size() - 1), {StateRole});
}

Iec61850ClientReportFilterModel::Iec61850ClientReportFilterModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
}

void Iec61850ClientReportFilterModel::setSearchText(const QString &text)
{
    const QString normalized = text.trimmed();
    if (m_searchText == normalized)
        return;
    m_searchText = normalized;
    invalidateFilter();
}

bool Iec61850ClientReportFilterModel::filterAcceptsRow(int sourceRow,
                                                       const QModelIndex &sourceParent) const
{
    if (m_searchText.isEmpty())
        return true;
    const QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
    for (int role : {Iec61850ClientReportModel::ReferenceRole,
                     Iec61850ClientReportModel::KindRole,
                     Iec61850ClientReportModel::DatasetRole,
                     Iec61850ClientReportModel::TriggerRole}) {
        if (index.data(role).toString().contains(m_searchText, Qt::CaseInsensitive))
            return true;
    }
    return false;
}

void Iec61850ClientReportModel::markUpdated(const QString &reportId,
                                            const QDateTime &updatedAt)
{
    if (reportId.isEmpty())
        return;
    for (int index = 0; index < m_rows.size(); ++index) {
        auto &row = m_rows[index];
        const QString objectReference = row.domain + QLatin1Char('/') + row.reference;
        if (row.reportId != reportId && objectReference != reportId)
            continue;
        row.updatedAt = updatedAt;
        emit dataChanged(this->index(index), this->index(index), {UpdatedRole});
    }
}

Iec61850ReportEntryModel::Iec61850ReportEntryModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int Iec61850ReportEntryModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant Iec61850ReportEntryModel::data(const QModelIndex &index, int role) const
{
    const auto *item = row(index.row());
    if (!item)
        return {};
    switch (role) {
    // 日期不能省：SOE 经常跨天核对，只给时分秒无法判断是哪一天的上送。
    case DeviceTimeRole:
        return item->deviceTime.isValid()
            ? item->deviceTime.toLocalTime().toString(QStringLiteral("MM-dd HH:mm:ss.zzz"))
            : QStringLiteral("—");
    case ReceivedTimeRole:
        return item->receivedAt.isValid()
            ? item->receivedAt.toLocalTime().toString(QStringLiteral("MM-dd HH:mm:ss.zzz"))
            : QStringLiteral("—");
    case ReferenceRole: return item->reference;
    case ValueRole: return item->value;
    case ReasonRole: return reasonText(item->reasonCode);
    case SequenceRole:
        return item->hasSequenceNumber ? QString::number(item->sequenceNumber)
                                       : QStringLiteral("—");
    case OverflowRole: return item->bufferOverflow;
    default: return {};
    }
}

QHash<int, QByteArray> Iec61850ReportEntryModel::roleNames() const
{
    return {{DeviceTimeRole, "deviceTime"}, {ReceivedTimeRole, "receivedTime"},
            {ReferenceRole, "entryReference"}, {ValueRole, "entryValue"},
            {ReasonRole, "entryReason"}, {SequenceRole, "entrySequence"},
            {OverflowRole, "bufferOverflow"}};
}

void Iec61850ReportEntryModel::append(const QVector<Iec61850ReportEntryRow> &rows)
{
    if (rows.isEmpty())
        return;
    // 超出上限时从最旧的一端成批移除，保留“最近发生”的现场证据。
    const int overflow = m_rows.size() + rows.size() - MaxEntries;
    if (overflow > 0) {
        const int removeCount = qMin(overflow, m_rows.size());
        if (removeCount > 0) {
            beginRemoveRows({}, 0, removeCount - 1);
            m_rows.remove(0, removeCount);
            endRemoveRows();
        }
    }
    const int start = m_rows.size();
    beginInsertRows({}, start, start + rows.size() - 1);
    m_rows.append(rows);
    endInsertRows();
}

void Iec61850ReportEntryModel::clear()
{
    if (m_rows.isEmpty())
        return;
    beginResetModel();
    m_rows.clear();
    endResetModel();
}

const Iec61850ReportEntryRow *Iec61850ReportEntryModel::row(int index) const
{
    return index >= 0 && index < m_rows.size() ? &m_rows.at(index) : nullptr;
}

QString Iec61850ReportEntryModel::reasonText(quint8 bits)
{
    // IEC 61850-7-2 ReasonForInclusion：bit0..bit5。多位同时置位时逐一列出，
    // 不合并成“其它”，否则现场无法区分变位与总召。
    QStringList parts;
    if (bits & 0x01)
        parts.append(tr("变位"));
    if (bits & 0x02)
        parts.append(tr("品质变化"));
    if (bits & 0x04)
        parts.append(tr("数据更新"));
    if (bits & 0x08)
        parts.append(tr("周期/完整性"));
    if (bits & 0x10)
        parts.append(tr("总召"));
    if (bits & 0x20)
        parts.append(tr("应用触发"));
    return parts.join(QStringLiteral(" / "));
}
