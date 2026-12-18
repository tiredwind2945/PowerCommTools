#include "iec103readmodel.h"

#include <cmath>
#include <utility>

Iec103ReadModel::Iec103ReadModel(bool history) : m_history(history) {}

int Iec103ReadModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QHash<int, QByteArray> Iec103ReadModel::roleNames() const
{
    return {{Function, "fun"}, {Information, "inf"}, {TypeId, "typeId"}, {Cause, "cause"},
            {MeasurementIndex, "measurementIndex"}, {Value, "valueText"}, {Quality, "qualityText"},
            {DeviceTime, "deviceTimeText"}, {ReceivedTime, "receivedTimeText"},
            {PointName, "pointName"}, {EngineeringValue, "engineeringValue"},
            {FrameReference, "frameReference"}};
}

QVariant Iec103ReadModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size())
        return {};
    const Row &row = m_rows.at(index.row());
    switch (role) {
    case Function: return row.function;
    case Information: return row.information;
    case TypeId: return row.typeId;
    case Cause: return row.cause;
    case MeasurementIndex: return row.measurementIndex;
    case Value: return row.value;
    case Quality: return row.quality;
    case DeviceTime: return row.deviceTime.isValid()
            ? row.deviceTime.toString(QStringLiteral("HH:mm:ss.zzz")) : QString{};
    case ReceivedTime: return row.receivedTime.toString(QStringLiteral("HH:mm:ss.zzz"));
    case FrameReference: return row.frameReference;
    case PointName:
    case EngineeringValue: {
        const auto definition = m_mapping.constFind(
            Iec103Mapping::key(row.function, row.information, row.measurementIndex));
        if (definition == m_mapping.cend())
            return QString{};
        if (role == PointName)
            return definition->name;
        bool numeric = false;
        const double value = row.value.toDouble(&numeric) * definition->scale;
        if (row.measurementIndex < 0 || !numeric || !std::isfinite(value))
            return QString{};
        const QString text = QString::number(value, 'g', 10);
        return definition->unit.isEmpty() ? text : text + QLatin1Char(' ') + definition->unit;
    }
    default: return {};
    }
}

void Iec103ReadModel::store(Row row)
{
    const int key = Iec103Mapping::key(row.function, row.information, row.measurementIndex);
    if (!m_history) {
        const auto existing = m_byAddress.constFind(key);
        if (existing != m_byAddress.cend()) {
            m_rows[*existing] = std::move(row);
            const auto changed = index(*existing, 0);
            emit dataChanged(changed, changed);
            return;
        }
    } else if (m_rows.size() >= 2000) {
        const int last = m_rows.size() - 1;
        beginRemoveRows({}, last, last);
        m_rows.removeLast();
        endRemoveRows();
    }

    const int position = m_history ? 0 : m_rows.size();
    beginInsertRows({}, position, position);
    m_rows.insert(position, std::move(row));
    if (!m_history)
        m_byAddress.insert(key, position);
    endInsertRows();
}

void Iec103ReadModel::clear()
{
    if (m_rows.isEmpty())
        return;
    beginResetModel();
    m_rows.clear();
    m_byAddress.clear();
    endResetModel();
}

void Iec103ReadModel::setMapping(const QHash<int, Iec103Mapping::Record> &mapping)
{
    m_mapping = mapping;
    if (!m_rows.isEmpty())
        emit dataChanged(index(0, 0), index(m_rows.size() - 1, 0), {PointName, EngineeringValue});
}
