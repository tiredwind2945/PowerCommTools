#include "iec104datamodel.h"

#include "iec104corecontract.h"
#include "iec104languagenotifier.h"
#include "iec104qualityflags.h"

#include <QStringList>

#include <limits>

Iec104DataModel::Iec104DataModel(QObject *parent)
    : QAbstractListModel(parent)
{
    // 语言切换由共享通知源驱动，避免每条连接的点表模型各装一个全局事件过滤器。
    if (auto *notifier = Iec104Shared::LanguageNotifier::instance()) {
        connect(notifier, &Iec104Shared::LanguageNotifier::languageChanged, this, [this] {
            if (m_rows.isEmpty())
                return;
            // ValueRole also carries translated status text for 遥信/遥控 rows,
            // so it must be refreshed together with the other text roles.
            emit dataChanged(index(0), index(m_rows.size() - 1),
                             {TypeRole, NameRole, ValueRole, QualityRole, TimestampRole,
                              TypeDetailRole, QualityDetailRole});
        });
    }
}

int Iec104DataModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QStringList Iec104DataModel::pointKindKeys()
{
    return {QStringLiteral("yx"), QStringLiteral("yc"),
            QStringLiteral("yk"), QStringLiteral("yt"), QStringLiteral("counter")};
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
        if (row.kind == PointKind::Counter)
            return tr("累计量");
        // 四遥名称取共享层映射（PointKind 数值与协议类型编号一致）；
        // 具体 TypeID 与 COT 不占列，放在“类型”列的悬浮说明里。
        return Iec104Shared::pointTypeText(static_cast<int>(row.kind));
    case PointKindRole:
        switch (row.kind) {
        case PointKind::Yx: return QStringLiteral("yx");
        case PointKind::Yc: return QStringLiteral("yc");
        case PointKind::Yk: return QStringLiteral("yk");
        case PointKind::Yt: return QStringLiteral("yt");
        case PointKind::Counter: return QStringLiteral("counter");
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
        if (row.kind == PointKind::Yx || row.kind == PointKind::Yk) {
            // 双点 0/3 是异常态；Core 保留的是 IEC 原始 DPI，不是布尔值。
            if (row.hasDoublePoint) {
                const QString text = Iec104Shared::doublePointText(row.doublePoint);
                if (!text.isEmpty())
                    return text;
            }
            return row.value == QStringLiteral("1") ? tr("合") : tr("分");
        }
        return row.value;
    case ValueOnRole:
        if (row.kind != PointKind::Yx && row.kind != PointKind::Yk)
            return false;
        return row.hasDoublePoint ? row.doublePoint == 2
                                  : row.value == QStringLiteral("1");
    case ValueUncertainRole:
        return row.hasDoublePoint && (row.doublePoint == 0 || row.doublePoint == 3);
    case QualityRole:
        return row.timestamp.isValid() ? (row.kind == PointKind::Counter
                                             ? Iec104Shared::counterQualityText(row.quality)
                                             : Iec104Shared::qualityText(row.quality))
                                       : tr("待接收");
    case QualityGoodRole:
        return row.timestamp.isValid()
            && (row.kind == PointKind::Counter ? !(row.quality & 0x80) : row.quality == 0);
    case QualityRawRole:
        return row.quality;
    case TimestampRole:
        return timestampText(row.timestamp, row.typeId);
    case TypeDetailRole:
        return typeDetailText(row);
    case QualityDetailRole:
        return qualityDetailText(row);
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
            {PointNoRole, "pointNo"},
            {TypeDetailRole, "typeDetail"},
            {QualityDetailRole, "qualityDetail"},
            {ValueUncertainRole, "valueUncertain"}};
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

bool Iec104DataModel::updateSample(const PowerComm::Iec104::PointSample &sample)
{
    // TEST 位置位的样本属于链路核对，不能覆盖实时值（与兼容接口的行为一致）。
    if (sample.test)
        return false;
    const int typeId = sample.typeId;
    // BCR 值为有符号 32 位整数，不能经 float 或作为普通遥测/QDS 展示。
    if (typeId == 15 || typeId == 16 || typeId == 37) {
        bool valid = false;
        const qint64 value = sample.value.toLongLong(&valid);
        if (!valid || value < std::numeric_limits<qint32>::min()
            || value > std::numeric_limits<qint32>::max())
            return false;
        updatePoint(PointKind::Counter, sample.ioa, QString::number(value), sample.quality,
                    Iec104Shared::sampleTimestamp(sample.timestamp), &sample);
        return true;
    }
    // 否定确认的 ASDU 由 Core 在发布样本前丢弃，这里不再重复判断。

    const QDateTime timestamp = Iec104Shared::sampleTimestamp(sample.timestamp);
    if (Iec104Shared::isStatusTypeId(typeId)) {
        const bool doublePoint = Iec104Shared::isDoublePointTypeId(typeId);
        const quint8 raw = doublePoint ? sample.doublePoint : quint8(0);
        const bool on = doublePoint ? raw == 2 : sample.singlePoint;
        const QString pointValue = on ? QStringLiteral("1") : QStringLiteral("0");
        // 遥控点与同 IOA 的遥信反馈点共用地址：没有独立遥信定义时写遥控行，
        // 两者都存在时同时更新，与兼容接口保持一致。
        const bool commandFeedback = hasDefinition(PointKind::Yk, sample.ioa);
        if (!commandFeedback || hasDefinition(PointKind::Yx, sample.ioa))
            updatePoint(PointKind::Yx, sample.ioa, pointValue, sample.quality,
                        timestamp, &sample, doublePoint, raw);
        if (commandFeedback)
            updatePoint(PointKind::Yk, sample.ioa, pointValue, sample.quality,
                        timestamp, &sample, doublePoint, raw);
        return true;
    }

    const QString pointValue = QString::number(sample.measurement, 'g', 7);
    const bool commandFeedback = hasDefinition(PointKind::Yt, sample.ioa);
    if (!commandFeedback || hasDefinition(PointKind::Yc, sample.ioa))
        updatePoint(PointKind::Yc, sample.ioa, pointValue, sample.quality,
                    timestamp, &sample);
    if (commandFeedback)
        updatePoint(PointKind::Yt, sample.ioa, pointValue, sample.quality,
                    timestamp, &sample);
    return true;
}

void Iec104DataModel::clear()
{
    beginResetModel();
    m_rows.clear();
    m_rowByKey.clear();
    m_nextSequence = 1;
    m_receivedCount = 0;
    m_receivedByKind = {};
    m_typeCounters = {};
    for (const auto &point : m_definitions) {
        const auto kind = static_cast<PointKind>(point.type);
        m_rowByKey.insert(pointKey(kind, point.ioa), m_rows.size());
        m_rows.append({m_nextSequence++, ++m_typeCounters[int(kind)],
                       quint32(point.ioa), kind, {}, 0x80, {}});
    }
    endResetModel();
}

void Iec104DataModel::setPointDefinitions(const QVector<Iec104PointDefinition> &points, bool keepSamples)
{
    const auto previousRows = keepSamples ? m_rows : QVector<Row>{};
    const auto previousIndex = keepSamples ? m_rowByKey : QHash<quint64, int>{};
    beginResetModel();
    m_definitions = points;
    m_definitionByKey.clear();
    m_definitionByKind = {};
    m_rows.clear();
    m_rowByKey.clear();
    m_nextSequence = 1;
    m_receivedCount = 0;
    m_receivedByKind = {};
    m_typeCounters = {};
    for (const auto &point : points) {
        const auto kind = static_cast<PointKind>(point.type);
        const auto key = pointKey(kind, point.ioa);
        m_definitionByKey.insert(key, point);
        const int typeSequence = ++m_typeCounters[int(kind)];
        ++m_definitionByKind[int(kind)];
        Row row{m_nextSequence++, typeSequence, quint32(point.ioa), kind, {}, 0x80, {}};
        if (previousIndex.contains(key)) {
            row = previousRows.at(previousIndex.value(key));
            row.sequence = m_nextSequence - 1;
            row.typeSequence = typeSequence;
        }
        m_rowByKey.insert(key, m_rows.size());
        m_rows.append(row);
        if (row.timestamp.isValid()) {
            ++m_receivedCount;
            ++m_receivedByKind[int(row.kind)];
        }
    }
    for (auto row : previousRows) {
        const auto key = pointKey(row.kind, row.ioa);
        if (!row.timestamp.isValid() || m_rowByKey.contains(key) || m_rows.size() >= MaximumRows) continue;
        row.sequence = m_nextSequence++;
        row.typeSequence = ++m_typeCounters[int(row.kind)];
        m_rowByKey.insert(key, m_rows.size());
        m_rows.append(row);
        ++m_receivedCount;
        ++m_receivedByKind[int(row.kind)];
    }
    endResetModel();
}

bool Iec104DataModel::hasDefinition(PointKind kind, quint32 ioa) const
{
    return m_definitionByKey.contains(pointKey(kind, ioa));
}

QString Iec104DataModel::statusName(quint32 ioa) const
{
    const auto yx = m_definitionByKey.constFind(pointKey(PointKind::Yx, ioa));
    if (yx != m_definitionByKey.cend())
        return yx->name;
    const auto yk = m_definitionByKey.constFind(pointKey(PointKind::Yk, ioa));
    return yk == m_definitionByKey.cend() ? QString() : yk->name;
}

void Iec104DataModel::updatePoint(PointKind kind, quint32 ioa,
                                  const QString &value, quint8 quality,
                                  const QDateTime &timestamp,
                                  const PowerComm::Iec104::PointSample *sample,
                                  bool hasDoublePoint, quint8 doublePoint)
{
    using namespace PowerComm::Iec104;
    // 总召快照只刷新数据。逐点判断，保留总召期间穿插的自发上送。
    const bool follow = !sample
        || sample->causeOfTransmission != toValue(CauseOfTransmission::InterrogatedByStation);
    const quint64 key = pointKey(kind, ioa);
    const QDateTime effectiveTimestamp = timestamp.isValid()
        ? timestamp : QDateTime::currentDateTime();
    const QDateTime receivedAt = QDateTime::currentDateTime();
    const auto existing = m_rowByKey.constFind(key);
    if (existing != m_rowByKey.cend()) {
        Row &row = m_rows[*existing];
        if (!row.timestamp.isValid()) {
            ++m_receivedCount;
            ++m_receivedByKind[int(kind)];
        }
        row.value = value;
        row.quality = quality;
        row.timestamp = effectiveTimestamp;
        row.receivedAt = receivedAt;
        if (sample) {
            row.typeId = sample->typeId;
            row.cause = sample->causeOfTransmission;
            row.commonAddress = sample->commonAddress;
            row.hasDoublePoint = hasDoublePoint;
            row.doublePoint = doublePoint;
        }
        const QModelIndex changed = index(*existing);
        emit dataChanged(changed, changed,
                         {ValueRole, ValueOnRole, ValueUncertainRole, QualityRole,
                          QualityGoodRole, TimestampRole, TypeDetailRole,
                          QualityDetailRole});
        if (follow)
            emit autoScrollRequested(changed);
        return;
    }

    if (m_rows.size() >= MaximumRows)
        trimOldestRows();

    const int rowIndex = m_rows.size();
    beginInsertRows({}, rowIndex, rowIndex);
    Row row{m_nextSequence++, ++m_typeCounters[int(kind)], ioa, kind, value,
            quality, effectiveTimestamp};
    row.receivedAt = receivedAt;
    row.hasDoublePoint = hasDoublePoint;
    row.doublePoint = doublePoint;
    if (sample) {
        row.typeId = sample->typeId;
        row.cause = sample->causeOfTransmission;
        row.commonAddress = sample->commonAddress;
    }
    m_rows.append(row);
    ++m_receivedCount;
    ++m_receivedByKind[int(kind)];
    m_rowByKey.insert(key, rowIndex);
    endInsertRows();
    if (follow)
        emit autoScrollRequested(index(rowIndex));
}

void Iec104DataModel::trimOldestRows()
{
    beginRemoveRows({}, 0, TrimRows - 1);
    for (int i = 0; i < TrimRows; ++i) {
        if (m_rows.at(i).timestamp.isValid()) {
            --m_receivedCount;
            --m_receivedByKind[int(m_rows.at(i).kind)];
        }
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

QString Iec104DataModel::timestampKindText(int typeId)
{
    switch (typeId) {
    case 30: case 31: case 32: case 33: case 34: case 35: case 36: case 37:
        return QStringLiteral("CP56Time2a");
    case 2: case 4: case 6: case 8: case 10: case 12: case 14: case 16:
        return QStringLiteral("CP24Time2a");
    default:
        return {};
    }
}

QString Iec104DataModel::typeDetailText(const Row &row) const
{
    if (row.typeId == 0)
        return {};
    const QString name = Iec104Shared::typeIdName(row.typeId);
    const QString timestampKind = timestampKindText(row.typeId);
    QStringList lines;
    lines << (name.isEmpty() ? tr("TypeID %1").arg(row.typeId)
                             : tr("%1（TypeID %2）").arg(name).arg(row.typeId));
    // COT 是“最近一次更新的原因”，不是当前状态：总召结束后会一直停在 20。
    lines << tr("时标 %1 · 最近更新 COT %2 %3")
                 .arg(timestampKind.isEmpty() ? tr("无时标") : timestampKind)
                 .arg(row.cause)
                 .arg(Iec104Shared::causeOfTransmissionText(row.cause));
    lines << tr("公共地址 %1").arg(row.commonAddress);
    if (row.receivedAt.isValid()) {
        lines << tr("本机接收 %1").arg(
            row.receivedAt.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")));
    }
    return lines.join(QLatin1Char('\n'));
}

QString Iec104DataModel::qualityDetailText(const Row &row) const
{
    if (!row.timestamp.isValid())
        return tr("尚未收到该点数据");
    const QString code = QStringLiteral("0x")
        + QString::number(row.quality, 16).rightJustified(2, QLatin1Char('0')).toUpper();
    const QString flags = row.kind == PointKind::Counter
        ? Iec104Shared::counterQualityFlagText(row.quality)
        : Iec104Shared::qualityFlagText(row.quality);
    QStringList lines;
    lines << (row.kind == PointKind::Counter
        ? tr("BCR %1 · %2").arg(code, flags)
        : tr("质量码 %1 · %2").arg(code, flags.isEmpty() ? tr("无标志位") : flags));
    lines << tr("最后更新 %1").arg(timestampText(row.timestamp, row.typeId));
    return lines.join(QLatin1Char('\n'));
}

QString Iec104DataModel::timestampText(const QDateTime &timestamp, int typeId)
{
    if (!timestamp.isValid())
        return {};

    // CP24Time2a 只含分/秒/毫秒，Core 以哨兵日期与 0 时保留原始时标
    // （契约见 Iec104Shared::isCp24Timestamp）；哨兵值不是装置上送的真实
    // 日期与小时，不能按普通时标展示。
    // 有 TypeID 时先区分源格式，避免真实的 2000-01-01 00 时 CP56 被当作 CP24 哨兵。
    if (Iec104Shared::isCp24Timestamp(timestamp)
        && (typeId == 0 || timestampKindText(typeId) == QStringLiteral("CP24Time2a"))) {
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
QString Iec104DataFilterModel::columnFilter(int column) const
{
    return column >= 0 && column < m_columnFilters.size() ? m_columnFilters.at(column) : QString();
}
