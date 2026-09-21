#include "iec104datamodel.h"

#include "iec104corecontract.h"
#include "iec104qualityflags.h"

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

QStringList Iec104DataModel::pointKindKeys()
{
    return {QStringLiteral("yx"), QStringLiteral("yc"),
            QStringLiteral("yk"), QStringLiteral("yt")};
}

QVariant Iec104DataModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size())
        return {};

    const Row &row = m_rows.at(index.row());
    switch (role) {
    case SequenceRole:
        return row.sequence;
    case TypeSequenceRole:
        return row.typeSequence;
    case PointNoRole:
        return m_definitionByKey.value(pointKey(row.kind, row.ioa)).pointNo;
    case IoaRole:
        return row.ioa;
    case IoaTextRole:
        return Iec104Shared::formatIoa(row.ioa);
    case TypeRole:
        // 四遥名称取共享层映射（PointKind 数值与协议类型编号一致）。
        return Iec104Shared::pointTypeText(static_cast<int>(row.kind));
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
    case ValueOnRole:
        return row.kind == PointKind::Yx || row.kind == PointKind::Yk
            ? row.value == QStringLiteral("1") : false;
    case QualityRole:
        return row.timestamp.isValid() ? Iec104Shared::qualityText(row.quality)
                                       : tr("待接收");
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
            {IoaTextRole, "ioaText"},
            {TypeRole, "typeName"},
            {PointKindRole, "pointKind"},
            {NameRole, "pointName"},
            {ValueRole, "pointValue"},
            {QualityRole, "qualityText"},
            {QualityGoodRole, "qualityGood"},
            {TimestampRole, "timestampText"},
            {UnitRole, "pointUnit"},
            {QualityRawRole, "qualityRaw"},
            {ValueOnRole, "valueOn"},
            {TypeSequenceRole, "typeSequence"},
            {PointNoRole, "pointNo"}};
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
    m_receivedCount = 0;
    m_typeCounters = {};
    for (const auto &point : m_definitions) {
        const auto kind = static_cast<PointKind>(point.type);
        m_rowByKey.insert(pointKey(kind, point.ioa), m_rows.size());
        m_rows.append({m_nextSequence++, ++m_typeCounters[int(kind)],
                       quint32(point.ioa), kind, {}, 0x80, {}});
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
    m_receivedCount = 0;
    m_typeCounters = {};
    for (const auto &point : points) {
        const auto kind = static_cast<PointKind>(point.type);
        const auto key = pointKey(kind, point.ioa);
        m_definitionByKey.insert(key, point);
        const int typeSequence = ++m_typeCounters[int(kind)];
        Row row{m_nextSequence++, typeSequence, quint32(point.ioa), kind, {}, 0x80, {}};
        if (previousIndex.contains(key)) {
            row = previousRows.at(previousIndex.value(key));
            row.sequence = m_nextSequence - 1;
            row.typeSequence = typeSequence;
        }
        m_rowByKey.insert(key, m_rows.size());
        m_rows.append(row);
        if (row.timestamp.isValid())
            ++m_receivedCount;
    }
    for (auto row : previousRows) {
        const auto key = pointKey(row.kind, row.ioa);
        if (!row.timestamp.isValid() || m_rowByKey.contains(key) || m_rows.size() >= MaximumRows) continue;
        row.sequence = m_nextSequence++;
        row.typeSequence = ++m_typeCounters[int(row.kind)];
        m_rowByKey.insert(key, m_rows.size());
        m_rows.append(row);
        ++m_receivedCount;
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
        if (!row.timestamp.isValid())
            ++m_receivedCount;
        row.value = value;
        row.quality = quality;
        row.timestamp = effectiveTimestamp;
        const QModelIndex changed = index(*existing);
        emit dataChanged(changed, changed,
                         {ValueRole, ValueOnRole, QualityRole, QualityGoodRole, TimestampRole});
        return;
    }

    if (m_rows.size() >= MaximumRows)
        trimOldestRows();

    const int rowIndex = m_rows.size();
    beginInsertRows({}, rowIndex, rowIndex);
    m_rows.append({m_nextSequence++, ++m_typeCounters[int(kind)], ioa, kind,
                   value, quality, effectiveTimestamp});
    ++m_receivedCount;
    m_rowByKey.insert(key, rowIndex);
    endInsertRows();
}

void Iec104DataModel::trimOldestRows()
{
    beginRemoveRows({}, 0, TrimRows - 1);
    for (int i = 0; i < TrimRows; ++i) {
        if (m_rows.at(i).timestamp.isValid())
            --m_receivedCount;
        m_rowByKey.remove(pointKey(m_rows.at(i).kind, m_rows.at(i).ioa));
    }
    m_rows.remove(0, TrimRows);
    for (auto it = m_rowByKey.begin(); it != m_rowByKey.end(); ++it)
        it.value() -= TrimRows;
    endRemoveRows();
    // 头部裁剪会使同类型内序号前移：按当前顺序整体重编并通知界面刷新。
    m_typeCounters = {};
    for (int i = 0; i < m_rows.size(); ++i)
        m_rows[i].typeSequence = ++m_typeCounters[int(m_rows.at(i).kind)];
    if (!m_rows.isEmpty())
        emit dataChanged(index(0), index(m_rows.size() - 1), {TypeSequenceRole});
}

quint64 Iec104DataModel::pointKey(PointKind kind, quint32 ioa)
{
    return (static_cast<quint64>(kind) << 32) | ioa;
}

QString Iec104DataModel::timestampText(const QDateTime &timestamp)
{
    if (!timestamp.isValid())
        return {};

    // CP24Time2a 只含分/秒/毫秒，Core 以哨兵日期与 0 时保留原始时标
    // （契约见 Iec104Shared::isCp24Timestamp）；哨兵值不是装置上送的真实
    // 日期与小时，不能按普通时标展示。
    if (Iec104Shared::isCp24Timestamp(timestamp)) {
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

    const auto roleMatches = [this, &row](int role, const QString &filter) {
        return sourceModel()->data(row, role).toString().contains(filter, Qt::CaseInsensitive);
    };
    for (int column = 0; column < m_columnFilters.size(); ++column) {
        const QString &filter = m_columnFilters.at(column);
        if (filter.isEmpty())
            continue;
        bool matched = true;
        switch (column) {
        case 0: matched = roleMatches(Iec104DataModel::TypeSequenceRole, filter); break;
        case 1: {
            const int pointNo = sourceModel()->data(row, Iec104DataModel::PointNoRole).toInt();
            matched = pointNo >= 0
                && QString::number(pointNo).contains(filter, Qt::CaseInsensitive);
            break;
        }
        case 2: {
            const quint32 ioa = sourceModel()->data(row, Iec104DataModel::IoaRole).toUInt();
            matched = Iec104Shared::ioaMatchesFilter(ioa, filter);
            break;
        }
        case 3: matched = roleMatches(Iec104DataModel::TypeRole, filter); break;
        case 4: matched = roleMatches(Iec104DataModel::NameRole, filter); break;
        case 5: matched = roleMatches(Iec104DataModel::ValueRole, filter)
                || roleMatches(Iec104DataModel::UnitRole, filter); break;
        case 6: matched = roleMatches(Iec104DataModel::QualityRole, filter); break;
        case 7: matched = roleMatches(Iec104DataModel::TimestampRole, filter); break;
        }
        if (!matched)
            return false;
    }
    return true;
}
