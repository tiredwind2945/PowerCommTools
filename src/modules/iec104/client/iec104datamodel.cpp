#include "iec104datamodel.h"

#include <QStringList>

Iec104DataModel::Iec104DataModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int Iec104DataModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant Iec104DataModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size())
        return {};

    const Row &row = m_rows.at(index.row());
    switch (role) {
    case SequenceRole:
        return row.sequence;
    case IoaRole:
        return row.ioa;
    case TypeRole:
        return row.kind == PointKind::Yx ? tr("遥信") : tr("遥测");
    case PointKindRole:
        return row.kind == PointKind::Yx ? QStringLiteral("yx")
                                         : QStringLiteral("yc");
    case NameRole:
        return tr("未命名点");
    case ValueRole:
        return row.value;
    case QualityRole:
        return qualityText(row.quality);
    case QualityGoodRole:
        return row.quality == 0;
    case TimestampRole:
        return row.timestamp.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"));
    default:
        return {};
    }
}

QHash<int, QByteArray> Iec104DataModel::roleNames() const
{
    return {{SequenceRole, "sequence"},
            {IoaRole, "ioa"},
            {TypeRole, "typeName"},
            {PointKindRole, "pointKind"},
            {NameRole, "pointName"},
            {ValueRole, "pointValue"},
            {QualityRole, "qualityText"},
            {QualityGoodRole, "qualityGood"},
            {TimestampRole, "timestampText"}};
}

void Iec104DataModel::updateYx(quint32 ioa, bool value, quint8 quality,
                               const QDateTime &timestamp)
{
    updatePoint(PointKind::Yx, ioa, value ? QStringLiteral("1") : QStringLiteral("0"),
                quality, timestamp);
}

void Iec104DataModel::updateYc(quint32 ioa, float value, quint8 quality,
                               const QDateTime &timestamp)
{
    updatePoint(PointKind::Yc, ioa, QString::number(value, 'g', 7), quality,
                timestamp);
}

void Iec104DataModel::clear()
{
    if (m_rows.isEmpty())
        return;

    beginResetModel();
    m_rows.clear();
    m_rowByKey.clear();
    m_nextSequence = 1;
    endResetModel();
}

void Iec104DataModel::updatePoint(PointKind kind, quint32 ioa,
                                  const QString &value, quint8 quality,
                                  const QDateTime &timestamp)
{
    const quint64 key = pointKey(kind, ioa);
    const QDateTime effectiveTimestamp = timestamp.isValid()
        ? timestamp : QDateTime::currentDateTime();
    const auto existing = m_rowByKey.constFind(key);
    if (existing != m_rowByKey.cend()) {
        Row &row = m_rows[*existing];
        row.value = value;
        row.quality = quality;
        row.timestamp = effectiveTimestamp;
        const QModelIndex changed = index(*existing);
        emit dataChanged(changed, changed,
                         {ValueRole, QualityRole, QualityGoodRole, TimestampRole});
        return;
    }

    if (m_rows.size() >= MaximumRows)
        trimOldestRows();

    const int rowIndex = m_rows.size();
    beginInsertRows({}, rowIndex, rowIndex);
    m_rows.append({m_nextSequence++, ioa, kind, value, quality,
                   effectiveTimestamp});
    m_rowByKey.insert(key, rowIndex);
    endInsertRows();
}

void Iec104DataModel::trimOldestRows()
{
    beginRemoveRows({}, 0, TrimRows - 1);
    m_rows.remove(0, TrimRows);
    m_rowByKey.clear();
    for (int index = 0; index < m_rows.size(); ++index)
        m_rowByKey.insert(pointKey(m_rows.at(index).kind, m_rows.at(index).ioa),
                          index);
    endRemoveRows();
}

quint64 Iec104DataModel::pointKey(PointKind kind, quint32 ioa)
{
    return (static_cast<quint64>(kind) << 32) | ioa;
}

QString Iec104DataModel::qualityText(quint8 quality)
{
    if (quality == 0)
        return tr("有效");

    QStringList states;
    if (quality & 0x80)
        states.append(tr("无效"));
    if (quality & 0x40)
        states.append(tr("非当前值"));
    if (quality & 0x20)
        states.append(tr("被替代"));
    if (quality & 0x10)
        states.append(tr("被封锁"));
    if (quality & 0x01)
        states.append(tr("溢出"));
    if (states.isEmpty())
        states.append(tr("质量码 0x%1").arg(quality, 2, 16, QLatin1Char('0')));
    return states.join(QStringLiteral("、"));
}

Iec104DataFilterModel::Iec104DataFilterModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
}

void Iec104DataFilterModel::setSearchText(const QString &text)
{
    const QString normalized = text.trimmed();
    if (m_searchText == normalized)
        return;
    m_searchText = normalized;
    invalidateRowsFilter();
}

void Iec104DataFilterModel::setTypeFilter(const QString &type)
{
    const QString normalized = type.trimmed().toLower();
    if (m_typeFilter == normalized)
        return;
    m_typeFilter = normalized;
    invalidateRowsFilter();
}

bool Iec104DataFilterModel::filterAcceptsRow(
    int sourceRow, const QModelIndex &sourceParent) const
{
    const QModelIndex row = sourceModel()->index(sourceRow, 0, sourceParent);
    if (!m_typeFilter.isEmpty()
        && sourceModel()->data(row, Iec104DataModel::PointKindRole).toString()
            != m_typeFilter) {
        return false;
    }
    if (m_searchText.isEmpty())
        return true;

    for (const int role : {Iec104DataModel::IoaRole, Iec104DataModel::TypeRole,
                           Iec104DataModel::NameRole, Iec104DataModel::ValueRole,
                           Iec104DataModel::QualityRole,
                           Iec104DataModel::TimestampRole}) {
        if (sourceModel()->data(row, role).toString().contains(
                m_searchText, Qt::CaseInsensitive)) {
            return true;
        }
    }
    return false;
}
