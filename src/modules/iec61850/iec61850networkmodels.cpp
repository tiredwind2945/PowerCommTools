#include "iec61850networkmodels.h"

#include <QSet>

Iec61850NetworkAdapterModel::Iec61850NetworkAdapterModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int Iec61850NetworkAdapterModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant Iec61850NetworkAdapterModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size())
        return {};
    const auto &row = m_rows.at(index.row());
    switch (role) {
    case InterfaceIndexRole: return row.interfaceIndex;
    case SystemNameRole: return row.systemName;
    case DisplayNameRole: return row.displayName;
    case PrimaryAddressRole: return row.primaryAddress;
    case NetmaskRole: return row.netmask;
    case StateTextRole:
        return row.up ? (row.primaryAddress.isEmpty() ? tr("已连接 · 无 IPv4")
                                                     : tr("已连接"))
                      : tr("未连接");
    case UpRole: return row.up;
    default: return {};
    }
}

QHash<int, QByteArray> Iec61850NetworkAdapterModel::roleNames() const
{
    return {{InterfaceIndexRole, "interfaceIndex"}, {SystemNameRole, "systemName"},
            {DisplayNameRole, "displayName"}, {PrimaryAddressRole, "primaryAddress"},
            {NetmaskRole, "netmask"}, {StateTextRole, "stateText"}, {UpRole, "up"}};
}

void Iec61850NetworkAdapterModel::setRows(QVector<Iec61850NetworkAdapterRow> rows)
{
    beginResetModel();
    m_rows = std::move(rows);
    endResetModel();
}

const Iec61850NetworkAdapterRow *Iec61850NetworkAdapterModel::row(int index) const
{
    return index >= 0 && index < m_rows.size() ? &m_rows.at(index) : nullptr;
}

void Iec61850NetworkAdapterModel::refreshTranslations()
{
    if (!m_rows.isEmpty())
        emit dataChanged(index(0), index(m_rows.size() - 1), {StateTextRole});
}

Iec61850ServiceAddressModel::Iec61850ServiceAddressModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int Iec61850ServiceAddressModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QString Iec61850ServiceAddressModel::address(const Iec61850ServiceAddressRow &row) const
{
    return m_useBNetwork ? row.ipB : row.ipA;
}

QVariant Iec61850ServiceAddressModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size())
        return {};
    const auto &row = m_rows.at(index.row());
    const QString currentAddress = address(row);
    switch (role) {
    case IedNameRole: return row.iedName;
    case AccessPointRole: return row.accessPoint;
    case AddressRole: return currentAddress.isEmpty() ? tr("未配置") : currentAddress;
    case SelectedRole: return row.selected;
    case AvailableRole: return !currentAddress.isEmpty();
    case StatusTextRole: return currentAddress.isEmpty() ? tr("缺少地址") : tr("待配置");
    default: return {};
    }
}

QHash<int, QByteArray> Iec61850ServiceAddressModel::roleNames() const
{
    return {{IedNameRole, "iedName"}, {AccessPointRole, "accessPoint"},
            {AddressRole, "serviceAddress"}, {SelectedRole, "selected"},
            {AvailableRole, "available"}, {StatusTextRole, "statusText"}};
}

void Iec61850ServiceAddressModel::setRows(QVector<Iec61850ServiceAddressRow> rows)
{
    beginResetModel();
    m_rows = std::move(rows);
    endResetModel();
}

void Iec61850ServiceAddressModel::setUseBNetwork(bool useBNetwork)
{
    if (m_useBNetwork == useBNetwork)
        return;
    m_useBNetwork = useBNetwork;
    if (!m_rows.isEmpty())
        emit dataChanged(index(0, 0), index(m_rows.size() - 1, 0),
                         {AddressRole, AvailableRole, StatusTextRole});
}

bool Iec61850ServiceAddressModel::setSelected(int rowIndex, bool selected)
{
    if (rowIndex < 0 || rowIndex >= m_rows.size())
        return false;
    auto &row = m_rows[rowIndex];
    if (row.selected == selected)
        return true;
    row.selected = selected;
    emit dataChanged(index(rowIndex, 0), index(rowIndex, 0), {SelectedRole});
    return true;
}

void Iec61850ServiceAddressModel::selectAll(bool selected)
{
    bool changed = false;
    for (auto &row : m_rows) {
        const bool next = selected && !address(row).isEmpty();
        if (row.selected != next) {
            row.selected = next;
            changed = true;
        }
    }
    if (changed && !m_rows.isEmpty())
        emit dataChanged(index(0, 0), index(m_rows.size() - 1, 0), {SelectedRole});
}

void Iec61850ServiceAddressModel::refreshTranslations()
{
    if (!m_rows.isEmpty()) {
        emit dataChanged(index(0), index(m_rows.size() - 1),
                         {AddressRole, StatusTextRole});
    }
}

QStringList Iec61850ServiceAddressModel::selectedIedNames() const
{
    QStringList result;
    QSet<QString> seen;
    for (const auto &row : m_rows) {
        if (row.selected && !address(row).isEmpty() && !seen.contains(row.iedName)) {
            seen.insert(row.iedName);
            result.append(row.iedName);
        }
    }
    return result;
}

QStringList Iec61850ServiceAddressModel::selectedAddresses() const
{
    QStringList result;
    QSet<QString> seen;
    for (const auto &row : m_rows) {
        const QString value = address(row);
        if (row.selected && !value.isEmpty() && !seen.contains(value)) {
            seen.insert(value);
            result.append(value);
        }
    }
    return result;
}

QVector<Iec61850ServiceAddressRow> Iec61850ServiceAddressModel::selectedRows() const
{
    QVector<Iec61850ServiceAddressRow> result;
    for (const auto &row : m_rows) {
        if (row.selected && !address(row).isEmpty())
            result.append(row);
    }
    return result;
}

int Iec61850ServiceAddressModel::selectedCount() const
{
    int result = 0;
    for (const auto &row : m_rows)
        result += row.selected && !address(row).isEmpty();
    return result;
}

int Iec61850ServiceAddressModel::availableCount() const
{
    int result = 0;
    for (const auto &row : m_rows)
        result += !address(row).isEmpty();
    return result;
}
