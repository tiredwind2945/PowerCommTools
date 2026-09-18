#include "iec104datamodel.h"

#include <QStringList>
#include <QCoreApplication>
#include <QEvent>

Iec104DataModel::Iec104DataModel(QObject *parent)
    : QAbstractListModel(parent)
{
    QCoreApplication::instance()->installEventFilter(this);
}

bool Iec104DataModel::eventFilter(QObject *watched, QEvent *event)
{
    // ValueRole also carries translated text (合/分) for 遥信/遥控 rows, so it must
    // be refreshed together with the other text roles.
    if (watched == QCoreApplication::instance() && event->type() == QEvent::LanguageChange
        && !m_rows.isEmpty())
        emit dataChanged(index(0), index(m_rows.size() - 1),
                         {TypeRole, NameRole, ValueRole, QualityRole, TimestampRole});
    return QAbstractListModel::eventFilter(watched, event);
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
        switch (row.kind) {
        case PointKind::Yx: return tr("遥信");
        case PointKind::Yc: return tr("遥测");
        case PointKind::Yk: return tr("遥控");
        case PointKind::Yt: return tr("遥调");
        }
        return {};
    case PointKindRole:
        switch (row.kind) {
        case PointKind::Yx: return QStringLiteral("yx");
        case PointKind::Yc: return QStringLiteral("yc");
        case PointKind::Yk: return QStringLiteral("yk");
        case PointKind::Yt: return QStringLiteral("yt");
        }
        return {};
    case NameRole:
        return m_definitionByKey.value(pointKey(row.kind, row.ioa)).name.isEmpty()
            ? tr("未命名点") : m_definitionByKey.value(pointKey(row.kind, row.ioa)).name;
    case UnitRole:
        return m_definitionByKey.value(pointKey(row.kind, row.ioa)).unit;
    case ValueRole:
        if (!row.timestamp.isValid())
            return QStringLiteral("—");
        if (row.kind == PointKind::Yx || row.kind == PointKind::Yk)
            return row.value == QStringLiteral("1") ? tr("合") : tr("分");
        return row.value;
    case QualityRole:
        return row.timestamp.isValid() ? qualityText(row.quality) : tr("待接收");
    case QualityGoodRole:
        return row.timestamp.isValid() && row.quality == 0;
    case TimestampRole:
        return timestampText(row.timestamp);
    case QualityRawRole:
        return row.quality;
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
            {TimestampRole, "timestampText"},
            {UnitRole, "pointUnit"},
            {QualityRawRole, "qualityRaw"}};
}

void Iec104DataModel::updateYx(quint32 ioa, bool value, quint8 quality,
                               const QDateTime &timestamp)
{
    const QString pointValue = value ? QStringLiteral("1") : QStringLiteral("0");
    const bool commandFeedback = hasDefinition(PointKind::Yk, ioa);
    if (!commandFeedback || hasDefinition(PointKind::Yx, ioa))
        updatePoint(PointKind::Yx, ioa, pointValue, quality, timestamp);
    if (commandFeedback)
        updatePoint(PointKind::Yk, ioa, pointValue, quality, timestamp);
}

void Iec104DataModel::updateYc(quint32 ioa, float value, quint8 quality,
                               const QDateTime &timestamp)
{
    const QString pointValue = QString::number(value, 'g', 7);
    const bool commandFeedback = hasDefinition(PointKind::Yt, ioa);
    if (!commandFeedback || hasDefinition(PointKind::Yc, ioa))
        updatePoint(PointKind::Yc, ioa, pointValue, quality, timestamp);
    if (commandFeedback)
        updatePoint(PointKind::Yt, ioa, pointValue, quality, timestamp);
}

void Iec104DataModel::clear()
{
    beginResetModel();
    m_rows.clear();
    m_rowByKey.clear();
    m_nextSequence = 1;
    for (const auto &point : m_definitions) {
        const auto kind = static_cast<PointKind>(point.type);
        m_rowByKey.insert(pointKey(kind, point.ioa), m_rows.size());
        m_rows.append({m_nextSequence++, quint32(point.ioa), kind, {}, 0x80, {}});
    }
    endResetModel();
}

void Iec104DataModel::setPointDefinitions(const QVector<Iec104PointDefinition> &points)
{
    // Keep samples already received; importing descriptions never manufactures data.
    const auto previousRows = m_rows;
    const auto previousIndex = m_rowByKey;
    beginResetModel();
    m_definitions = points;
    m_definitionByKey.clear();
    m_rows.clear();
    m_rowByKey.clear();
    m_nextSequence = 1;
    for (const auto &point : points) {
        const auto kind = static_cast<PointKind>(point.type);
        const auto key = pointKey(kind, point.ioa);
        m_definitionByKey.insert(key, point);
        Row row{m_nextSequence++, quint32(point.ioa), kind, {}, 0x80, {}};
        if (previousIndex.contains(key)) {
            row = previousRows.at(previousIndex.value(key));
            row.sequence = m_nextSequence - 1;
        }
        m_rowByKey.insert(key, m_rows.size());
        m_rows.append(row);
    }
    for (auto row : previousRows) {
        const auto key = pointKey(row.kind, row.ioa);
        if (!row.timestamp.isValid() || m_rowByKey.contains(key) || m_rows.size() >= MaximumRows) continue;
        row.sequence = m_nextSequence++;
        m_rowByKey.insert(key, m_rows.size());
        m_rows.append(row);
    }
    endResetModel();
}

bool Iec104DataModel::hasDefinition(PointKind kind, quint32 ioa) const
{
    return m_definitionByKey.contains(pointKey(kind, ioa));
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
    for (int i = 0; i < TrimRows; ++i)
        m_rowByKey.remove(pointKey(m_rows.at(i).kind, m_rows.at(i).ioa));
    m_rows.remove(0, TrimRows);
    for (auto it = m_rowByKey.begin(); it != m_rowByKey.end(); ++it)
        it.value() -= TrimRows;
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

QString Iec104DataModel::timestampText(const QDateTime &timestamp)
{
    if (!timestamp.isValid())
        return {};

    // PowerCommCore preserves CP24Time2a as a valid QDateTime using this
    // documented sentinel. CP24 has minute/second/millisecond only, so do not
    // present the sentinel date or hour as if they came from the device.
    if (timestamp.date() == QDate(2000, 1, 1)
        && timestamp.time().hour() == 0) {
        return tr("CP24 · %1:%2.%3（无日期/小时）")
            .arg(timestamp.time().minute(), 2, 10, QLatin1Char('0'))
            .arg(timestamp.time().second(), 2, 10, QLatin1Char('0'))
            .arg(timestamp.time().msec(), 3, 10, QLatin1Char('0'));
    }
    return timestamp.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"));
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

void Iec104DataFilterModel::setColumnFilter(int column, const QString &text)
{
    if (column < 0 || column >= m_columnFilters.size())
        return;
    const QString normalized = text.trimmed();
    if (m_columnFilters.at(column) == normalized)
        return;
    m_columnFilters[column] = normalized;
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
    if (!m_searchText.isEmpty()) {
        bool matched = false;
        for (const int role : {Iec104DataModel::IoaRole, Iec104DataModel::TypeRole,
                               Iec104DataModel::NameRole, Iec104DataModel::UnitRole,
                               Iec104DataModel::ValueRole, Iec104DataModel::QualityRole,
                               Iec104DataModel::TimestampRole}) {
            if (sourceModel()->data(row, role).toString().contains(
                    m_searchText, Qt::CaseInsensitive)) {
                matched = true;
                break;
            }
        }
        if (!matched)
            return false;
    }

    const auto roleMatches = [this, &row](int role, const QString &filter) {
        return sourceModel()->data(row, role).toString().contains(filter, Qt::CaseInsensitive);
    };
    for (int column = 0; column < m_columnFilters.size(); ++column) {
        const QString &filter = m_columnFilters.at(column);
        if (filter.isEmpty())
            continue;
        bool matched = true;
        switch (column) {
        case 0: matched = roleMatches(Iec104DataModel::SequenceRole, filter); break;
        case 1: matched = roleMatches(Iec104DataModel::IoaRole, filter); break;
        case 2: matched = roleMatches(Iec104DataModel::TypeRole, filter); break;
        case 3: matched = roleMatches(Iec104DataModel::NameRole, filter); break;
        case 4: matched = roleMatches(Iec104DataModel::ValueRole, filter)
                || roleMatches(Iec104DataModel::UnitRole, filter); break;
        case 5: matched = roleMatches(Iec104DataModel::QualityRole, filter); break;
        case 6: matched = roleMatches(Iec104DataModel::TimestampRole, filter); break;
        }
        if (!matched)
            return false;
    }
    return true;
}
