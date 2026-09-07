#include "browsertablemodel.h"

BrowserTableModel::BrowserTableModel(QObject *parent) : QAbstractTableModel(parent) {}

int BrowserTableModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

int BrowserTableModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_keys.size();
}

QVariant BrowserTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size()
        || index.column() < 0 || index.column() >= m_keys.size())
        return {};
    const QVariantMap &row = m_rows.at(index.row());
    if (role == Qt::DisplayRole)
        return row.value(m_keys.at(index.column()));
    if (role == RowDataRole)
        return row;
    if (role == StatusRole)
        return row.value(QStringLiteral("status"));
    return {};
}

QHash<int, QByteArray> BrowserTableModel::roleNames() const
{
    return {{Qt::DisplayRole, "display"}, {RowDataRole, "rowData"},
            {StatusRole, "status"}};
}

void BrowserTableModel::setContent(const QVariantList &columns, const QVariantList &rows)
{
    beginResetModel();
    m_keys.clear();
    for (const QVariant &entry : columns)
        m_keys.append(entry.toMap().value(QStringLiteral("key")).toString());
    m_rows.clear();
    m_rows.reserve(rows.size());
    for (const QVariant &entry : rows)
        m_rows.append(entry.toMap());
    endResetModel();
}

const QVariantMap *BrowserTableModel::rowAt(int row) const
{
    return row >= 0 && row < m_rows.size() ? &m_rows.at(row) : nullptr;
}

