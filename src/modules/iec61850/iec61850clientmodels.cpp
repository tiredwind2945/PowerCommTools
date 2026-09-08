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
            {StateRole, "state"}, {UpdatedRole, "updated"}};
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
        emit dataChanged(this->index(index), this->index(index), {StateRole});
        return;
    }
}

void Iec61850ClientReportModel::markUpdated(const QString &domain,
                                            const QString &reference,
                                            const QDateTime &updatedAt)
{
    for (int index = 0; index < m_rows.size(); ++index) {
        auto &row = m_rows[index];
        if (row.domain != domain || !reference.contains(row.reference))
            continue;
        row.updatedAt = updatedAt;
        emit dataChanged(this->index(index), this->index(index), {UpdatedRole});
    }
}
