#include "iec61850pointmodels.h"

#include <QCoreApplication>
#include <QMetaType>

#include <algorithm>

Iec61850IedModel::Iec61850IedModel(QObject *parent) : QAbstractListModel(parent) {}

int Iec61850IedModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant Iec61850IedModel::data(const QModelIndex &index, int role) const
{
    const auto *item = row(index.row());
    if (!item)
        return {};
    switch (role) {
    case NameRole: return item->name;
    case DescriptionRole: return item->description;
    case ManufacturerRole: return item->manufacturer;
    case AddressRole: return item->address;
    default: return {};
    }
}

QHash<int, QByteArray> Iec61850IedModel::roleNames() const
{
    return {{NameRole, "iedName"}, {DescriptionRole, "iedDescription"},
            {ManufacturerRole, "manufacturer"}, {AddressRole, "iedAddress"}};
}

void Iec61850IedModel::setRows(QVector<Iec61850IedRow> rows)
{
    beginResetModel();
    m_rows = std::move(rows);
    endResetModel();
}

const Iec61850IedRow *Iec61850IedModel::row(int index) const
{
    return index >= 0 && index < m_rows.size() ? &m_rows.at(index) : nullptr;
}

Iec61850IedFilterModel::Iec61850IedFilterModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
}

void Iec61850IedFilterModel::setSearchText(const QString &text)
{
    const QString normalized = text.trimmed();
    if (m_searchText == normalized)
        return;
    m_searchText = normalized;
    invalidateFilter();
}

bool Iec61850IedFilterModel::filterAcceptsRow(int sourceRow,
                                               const QModelIndex &sourceParent) const
{
    if (m_searchText.isEmpty())
        return true;
    const QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
    for (int role : {Iec61850IedModel::NameRole, Iec61850IedModel::DescriptionRole,
                     Iec61850IedModel::ManufacturerRole, Iec61850IedModel::AddressRole}) {
        if (index.data(role).toString().contains(m_searchText, Qt::CaseInsensitive))
            return true;
    }
    return false;
}

Iec61850PointModel::Iec61850PointModel(QObject *parent) : QAbstractListModel(parent) {}

int Iec61850PointModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant Iec61850PointModel::data(const QModelIndex &index, int role) const
{
    const auto *item = row(index.row());
    if (!item)
        return {};
    switch (role) {
    case NameRole: return item->name;
    case ReferenceRole: return item->displayReference;
    case AccessPointRole: return item->accessPoint;
    case FcRole: return item->fc;
    case CdcRole: return item->cdc;
    case TypeRole: return item->basicType;
    case ValueRole: return valueText(item->value, m_signalBinaryPresentation && item->category == Iec61850PointRow::TeleSignal);
    case UnitRole: return item->unit;
    case QualityRole:
        return m_readStatePresentation ? readStateText(item->quality)
                                       : qualityText(item->quality);
    case TimeRole:
        return item->updatedAt.isValid()
            ? item->updatedAt.toLocalTime().toString(QStringLiteral("HH:mm:ss.zzz"))
            : QStringLiteral("—");
    case CategoryRole: return item->category;
    case EditableRole:
        return item->category == Iec61850PointRow::TeleSignal
            || item->category == Iec61850PointRow::Telemetry;
    case EditorKindRole: return editorKind(item->basicType);
    case PendingRole: return item->pending;
    case QualityStateRole: return int(item->quality);
    case AttributeRole:
        return (item->category == Iec61850PointRow::TeleSignal
                || item->category == Iec61850PointRow::Telemetry)
            ? tr("模拟可改") : tr("客户端请求");
    case EnumOptionsRole: {
        // 按 ord 排序后交给页面：页面只按标签显示，写回时用 ord。
        QList<int> ordinals = item->enumValues.keys();
        std::sort(ordinals.begin(), ordinals.end());
        QVariantList options;
        options.reserve(ordinals.size());
        for (int ordinal : std::as_const(ordinals)) {
            options.append(QVariantMap{{QStringLiteral("ord"), ordinal},
                                       {QStringLiteral("label"), item->enumValues.value(ordinal)}});
        }
        return options;
    }
    case ChangeCountRole: return item->changeCount;
    case LastChangeRole:
        return item->lastChangeAt.isValid()
            ? item->lastChangeAt.toLocalTime().toString(QStringLiteral("HH:mm:ss.zzz"))
            : QStringLiteral("—");
    case PreviousValueRole: return valueText(item->previousValue, m_signalBinaryPresentation && item->category == Iec61850PointRow::TeleSignal);
    case DeviceQualityRole: return deviceQualityText(item->deviceQuality);
    case DeviceQualityStateRole: return deviceQualityState(item->deviceQuality);
    case DeviceTimeRole: return deviceTimeText(item->deviceTime);
    case DeviceTimeWarningRole: return deviceTimeWarning(item->deviceTime);
    case PresetValueRole: return valueText(item->presetValue);
    case HasPresetRole: return item->presetValue.isValid();
    default: return {};
    }
}

QHash<int, QByteArray> Iec61850PointModel::roleNames() const
{
    return {{NameRole, "pointName"}, {ReferenceRole, "pointReference"},
            {AccessPointRole, "accessPoint"},
            {FcRole, "functionalConstraint"}, {CdcRole, "commonDataClass"},
            {TypeRole, "basicType"},
            {ValueRole, "pointValue"}, {UnitRole, "unit"},
            {QualityRole, "qualityText"}, {TimeRole, "updatedTime"},
            {CategoryRole, "pointCategory"}, {EditableRole, "editable"},
            {EditorKindRole, "editorKind"}, {PendingRole, "pending"},
            {QualityStateRole, "qualityState"},
            {AttributeRole, "attributeText"},
            {EnumOptionsRole, "enumOptions"},
            {ChangeCountRole, "changeCount"},
            {LastChangeRole, "lastChangeTime"},
            {PreviousValueRole, "previousValue"},
            {DeviceQualityRole, "deviceQualityText"},
            {DeviceQualityStateRole, "deviceQualityState"},
            {DeviceTimeRole, "deviceTimeText"},
            {DeviceTimeWarningRole, "deviceTimeWarning"},
            {PresetValueRole, "presetValue"}, {HasPresetRole, "hasPreset"}};
}

void Iec61850PointModel::setRows(QVector<Iec61850PointRow> rows)
{
    beginResetModel();
    m_rows = std::move(rows);
    m_referenceRows.clear();
    m_categoryCounts.fill(0);
    for (int row = 0; row < m_rows.size(); ++row) {
        const auto &point = m_rows.at(row);
        m_referenceRows[point.reference].append(row);
        if (int(point.category) >= 0 && int(point.category) < int(m_categoryCounts.size()))
            ++m_categoryCounts[int(point.category)];
    }
    endResetModel();
}

const Iec61850PointRow *Iec61850PointModel::row(int index) const
{
    return index >= 0 && index < m_rows.size() ? &m_rows.at(index) : nullptr;
}

bool Iec61850PointModel::matchesRow(const Iec61850PointRow &item,
                                    const QString &accessPoint, const QString &domain,
                                    const QString &reference) const
{
    if (item.reference != reference || item.domain != domain)
        return false;
    return accessPoint.isEmpty() || item.accessPoint.isEmpty()
        || item.accessPoint == accessPoint;
}

void Iec61850PointModel::setValue(
    const QString &accessPoint, const QString &domain, const QString &reference,
    const QVariant &value, const QDateTime &updatedAt,
    const std::optional<PowerComm::Iec61850::Quality> &deviceQuality,
    const std::optional<PowerComm::Iec61850::UtcTime> &deviceTime)
{
    for (int index : m_referenceRows.value(reference)) {
        if (!matchesRow(m_rows.at(index), accessPoint, domain, reference))
            continue;
        setValueAtRow(index, value, updatedAt, deviceQuality, deviceTime);
    }
}

void Iec61850PointModel::setValueAtRow(
    int row, const QVariant &value, const QDateTime &updatedAt,
    const std::optional<PowerComm::Iec61850::Quality> &deviceQuality,
    const std::optional<PowerComm::Iec61850::UtcTime> &deviceTime)
{
    if (row < 0 || row >= m_rows.size())
        return;
    auto &item = m_rows[row];
    // 变位只按“已有有效值且本次值不同”判定：首次读到值、断线重连后读到同一个值
    // 都不算变位，否则现场会把“重新读了一次”当成装置动作。
    const bool changed = item.value.isValid() && item.updatedAt.isValid()
        && item.value != value;
    if (changed) {
        ++item.changeCount;
        item.lastChangeAt = updatedAt;
        item.previousValue = item.value;
    }
    item.value = value;
    item.quality = Iec61850PointRow::Good;
    item.pending = false;
    item.updatedAt = updatedAt;
    // 普通读取/报告回填不带元数据：保留上一次已知的装置品质与时标，不能用空值覆盖。
    const bool metadataChanged = deviceQuality.has_value() || deviceTime.has_value();
    if (deviceQuality)
        item.deviceQuality = deviceQuality;
    if (deviceTime)
        item.deviceTime = deviceTime;
    // 只有真正变位时才通知变位相关角色：批量刷新每轮 512 点，多发的角色会让
    // 过滤模型对每一行重复求值，现场大点表下代价明显。
    QList<int> roles = {ValueRole, QualityRole, QualityStateRole, TimeRole, PendingRole};
    if (changed)
        roles << ChangeCountRole << LastChangeRole << PreviousValueRole;
    if (metadataChanged)
        roles << DeviceQualityRole << DeviceQualityStateRole << DeviceTimeRole
              << DeviceTimeWarningRole;
    emit dataChanged(index(row), index(row), roles);
}

void Iec61850PointModel::setDeviceMetadataAtRow(
    int row, const std::optional<PowerComm::Iec61850::Quality> &deviceQuality,
    const std::optional<PowerComm::Iec61850::UtcTime> &deviceTime)
{
    if (row < 0 || row >= m_rows.size())
        return;
    if (!deviceQuality && !deviceTime)
        return;
    auto &item = m_rows[row];
    bool changed = false;
    // 用线上编码比较：Quality/UtcTime 没有 operator==，编码一致即表示装置侧未变化。
    if (deviceQuality
        && (!item.deviceQuality || item.deviceQuality->encoded != deviceQuality->encoded)) {
        item.deviceQuality = deviceQuality;
        changed = true;
    }
    if (deviceTime
        && (!item.deviceTime || item.deviceTime->encoded != deviceTime->encoded)) {
        item.deviceTime = deviceTime;
        changed = true;
    }
    if (!changed)
        return;
    emit dataChanged(index(row), index(row),
                     {DeviceQualityRole, DeviceQualityStateRole, DeviceTimeRole,
                      DeviceTimeWarningRole});
}

int Iec61850PointModel::firstProbeRow() const
{
    for (int row = 0; row < m_rows.size(); ++row) {
        const auto category = m_rows.at(row).category;
        if (category == Iec61850PointRow::TeleSignal || category == Iec61850PointRow::Telemetry)
            return row;
    }
    return -1;
}

const Iec61850PointRow *Iec61850PointModel::rowForReference(const QString &reference) const
{
    const auto rows = m_referenceRows.value(reference);
    return rows.isEmpty() ? nullptr : row(rows.first());
}

void Iec61850PointModel::setReadFailed(const QString &accessPoint, const QString &domain,
                                       const QString &reference)
{
    for (int index : m_referenceRows.value(reference)) {
        auto &item = m_rows[index];
        if (!matchesRow(item, accessPoint, domain, reference))
            continue;
        item.quality = Iec61850PointRow::ReadFailed;
        item.pending = false;
        emit dataChanged(this->index(index), this->index(index),
                         {QualityRole, QualityStateRole, PendingRole});
    }
}

void Iec61850PointModel::markAllStale()
{
    bool changed = false;
    for (auto &item : m_rows) {
        if (item.quality != Iec61850PointRow::Good)
            continue;
        item.quality = Iec61850PointRow::Stale;
        changed = true;
    }
    if (changed && !m_rows.isEmpty())
        emit dataChanged(index(0), index(m_rows.size() - 1), {QualityRole, QualityStateRole});
}

void Iec61850PointModel::setPending(const QString &accessPoint, const QString &domain,
                                    const QString &reference, bool pending)
{
    for (int index : m_referenceRows.value(reference)) {
        auto &item = m_rows[index];
        if (!matchesRow(item, accessPoint, domain, reference))
            continue;
        item.pending = pending;
        emit dataChanged(this->index(index), this->index(index), {PendingRole});
    }
}

void Iec61850PointModel::setPresetValue(const QString &accessPoint, const QString &domain,
                                        const QString &reference, const QVariant &value)
{
    for (int index : m_referenceRows.value(reference)) {
        auto &item = m_rows[index];
        if (!matchesRow(item, accessPoint, domain, reference))
            continue;
        item.presetValue = value;
        emit dataChanged(this->index(index), this->index(index),
                         {PresetValueRole, HasPresetRole});
    }
}

int Iec61850PointModel::categoryCount(int category) const
{
    return category >= 0 && category < int(m_categoryCounts.size())
        ? m_categoryCounts[category] : 0;
}

void Iec61850PointModel::refreshTranslations()
{
    if (!m_rows.isEmpty()) {
        emit dataChanged(index(0), index(m_rows.size() - 1),
                         {QualityRole, AttributeRole, DeviceQualityRole, DeviceTimeRole});
    }
}

QString Iec61850PointModel::valueText(const QVariant &value, bool signalBinary)
{
    if (!value.isValid() || value.isNull())
        return QStringLiteral("—");
    if (signalBinary && (value.toString() == QLatin1String("0") || value.toString() == QLatin1String("1")))
        return value.toString() == QLatin1String("1") ? QStringLiteral("true") : QStringLiteral("false");
    if (value.metaType().id() == QMetaType::Bool)
        return value.toBool() ? QStringLiteral("true") : QStringLiteral("false");
    if (value.metaType().id() == QMetaType::QByteArray)
        return QString::fromLatin1(value.toByteArray().toHex(' '));
    if (value.metaType().id() == QMetaType::QDateTime)
        return value.toDateTime().toLocalTime().toString(Qt::ISODateWithMs);
    if (value.metaType().id() == QMetaType::QVariantList) {
        QStringList parts;
        for (const QVariant &part : value.toList())
            parts.append(valueText(part));
        return QStringLiteral("{%1}").arg(parts.join(QStringLiteral(", ")));
    }
    if (value.canConvert<double>()
        && (value.metaType().id() == QMetaType::Double
            || value.metaType().id() == QMetaType::Float)) {
        return QString::number(value.toDouble(), 'g', 10);
    }
    return value.toString();
}

QString Iec61850PointModel::qualityText(Iec61850PointRow::QualityState quality)
{
    switch (quality) {
    case Iec61850PointRow::Good: return tr("良好");
    case Iec61850PointRow::Stale: return tr("已失效");
    case Iec61850PointRow::ReadFailed: return tr("读取失败");
    default: return tr("未读取");
    }
}

QString Iec61850PointModel::deviceQualityText(
    const std::optional<PowerComm::Iec61850::Quality> &quality)
{
    if (!quality)
        return QStringLiteral("—");
    QStringList parts;
    switch (quality->validity) {
    case PowerComm::Iec61850::QualityValidity::Good: parts.append(tr("良好")); break;
    case PowerComm::Iec61850::QualityValidity::Invalid: parts.append(tr("无效")); break;
    case PowerComm::Iec61850::QualityValidity::Questionable: parts.append(tr("可疑")); break;
    default: parts.append(tr("保留")); break;
    }
    // 现场最关心“这个值还能不能信”：只列会影响判断的标志，不把 13 位全部铺开。
    if (quality->test) parts.append(tr("试验"));
    if (quality->operatorBlocked) parts.append(tr("封锁"));
    if (quality->substituted) parts.append(tr("取代"));
    if (quality->oldData) parts.append(tr("旧数据"));
    if (quality->inconsistent) parts.append(tr("不一致"));
    if (quality->inaccurate) parts.append(tr("不精确"));
    if (quality->failure) parts.append(tr("故障"));
    if (quality->overflow) parts.append(tr("溢出"));
    if (quality->outOfRange) parts.append(tr("越限"));
    if (quality->badReference) parts.append(tr("基准失效"));
    if (quality->oscillatory) parts.append(tr("抖动"));
    return parts.join(QStringLiteral("·"));
}

int Iec61850PointModel::deviceQualityState(
    const std::optional<PowerComm::Iec61850::Quality> &quality)
{
    if (!quality)
        return 0;
    if (quality->validity != PowerComm::Iec61850::QualityValidity::Good)
        return 2;
    if (quality->test || quality->operatorBlocked || quality->substituted
        || quality->failure || quality->oldData || quality->inconsistent)
        return 3;
    return 1;
}

QString Iec61850PointModel::deviceTimeText(
    const std::optional<PowerComm::Iec61850::UtcTime> &time)
{
    if (!time || !time->absoluteUtc.isValid())
        return QStringLiteral("—");
    // 装置时标是 UTC：统一按本机时区显示，并带日期，跨天 SOE 才能核对。
    return time->absoluteUtc.toLocalTime().toString(QStringLiteral("MM-dd HH:mm:ss.zzz"));
}

bool Iec61850PointModel::deviceTimeWarning(
    const std::optional<PowerComm::Iec61850::UtcTime> &time)
{
    return time && (time->clockFailure || time->clockNotSynchronized);
}

QString Iec61850PointModel::readStateText(Iec61850PointRow::QualityState quality)
{
    switch (quality) {
    case Iec61850PointRow::Good: return tr("已读取");
    case Iec61850PointRow::Stale: return tr("数据陈旧");
    case Iec61850PointRow::ReadFailed: return tr("读取失败");
    default: return tr("未读取");
    }
}

QString Iec61850PointModel::editorKind(const QString &basicType)
{
    const QString type = basicType.toUpper();
    if (type == QLatin1String("BOOLEAN"))
        return QStringLiteral("boolean");
    // Dbpos 是 IEC 61850 编码枚举（分/合/中间态），按枚举编辑而不是自由文本。
    if (type == QLatin1String("ENUM") || type == QLatin1String("CODEDENUM")
        || type == QLatin1String("DBPOS"))
        return QStringLiteral("enum");
    if (type.startsWith(QLatin1String("INT")))
        return QStringLiteral("integer");
    if (type.startsWith(QLatin1String("FLOAT")))
        return QStringLiteral("number");
    return QStringLiteral("text");
}

Iec61850PointFilterModel::Iec61850PointFilterModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
}

void Iec61850PointFilterModel::setCategory(int category)
{
    if (m_category == category)
        return;
    m_category = category;
    invalidateFilter();
}

void Iec61850PointFilterModel::setSearchText(const QString &text)
{
    const QString normalized = text.trimmed();
    if (m_searchText == normalized)
        return;
    m_searchText = normalized;
    invalidateFilter();
}

bool Iec61850PointFilterModel::setColumnFilter(int column, const QString &text)
{
    if (column < 0 || column >= FilterColumnCount)
        return false;
    const QString normalized = text.trimmed();
    if (m_columnFilters.at(column) == normalized)
        return false;
    m_columnFilters.at(column) = normalized;
    m_hasColumnFilters = std::any_of(m_columnFilters.cbegin(), m_columnFilters.cend(),
                                    [](const QString &filter) { return !filter.isEmpty(); });
    invalidateFilter();
    return true;
}

void Iec61850PointFilterModel::setColumnFiltersEnabled(bool enabled)
{
    if (m_columnFiltersEnabled == enabled)
        return;
    m_columnFiltersEnabled = enabled;
    invalidateFilter();
}

bool Iec61850PointFilterModel::filterAcceptsRow(
    int sourceRow, const QModelIndex &sourceParent) const
{
    const auto *points = qobject_cast<const Iec61850PointModel *>(sourceModel());
    const auto *point = points && !sourceParent.isValid() ? points->row(sourceRow) : nullptr;
    if (point) {
        if (point->category != m_category)
            return false;
        if (m_searchText.isEmpty() && (!m_columnFiltersEnabled || !m_hasColumnFilters))
            return true;
    }
    const QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
    if (!point && index.data(Iec61850PointModel::CategoryRole).toInt() != m_category)
        return false;
    const auto displayValueRole = index.data(Iec61850PointModel::HasPresetRole).toBool()
        ? Iec61850PointModel::PresetValueRole : Iec61850PointModel::ValueRole;
    if (!m_searchText.isEmpty()) {
        bool matches = false;
        for (int role : {Iec61850PointModel::NameRole,
                         Iec61850PointModel::ReferenceRole,
                         Iec61850PointModel::FcRole,
                         Iec61850PointModel::CdcRole,
                         Iec61850PointModel::TypeRole,
                         displayValueRole}) {
            if (index.data(role).toString().contains(m_searchText, Qt::CaseInsensitive)) {
                matches = true;
                break;
            }
        }
        if (!matches)
            return false;
    }

    for (int column = 0; m_columnFiltersEnabled && column < FilterColumnCount; ++column) {
        const QString &filter = m_columnFilters.at(column);
        if (filter.isEmpty())
            continue;

        QString value;
        switch (column) {
        case NameColumn: value = index.data(Iec61850PointModel::NameRole).toString(); break;
        case ReferenceColumn: value = index.data(Iec61850PointModel::ReferenceRole).toString(); break;
        case AccessPointColumn: value = index.data(Iec61850PointModel::AccessPointRole).toString(); break;
        case FcColumn: value = index.data(Iec61850PointModel::FcRole).toString(); break;
        case TypeColumn: value = index.data(Iec61850PointModel::TypeRole).toString(); break;
        case ValueColumn:
            value = index.data(displayValueRole).toString()
                + QLatin1Char(' ') + index.data(Iec61850PointModel::UnitRole).toString();
            break;
        case QualityColumn:
            value = index.data(Iec61850PointModel::HasPresetRole).toBool()
                ? QCoreApplication::translate("Iec61850ServerPage", "预设待应用")
                : index.data(Iec61850PointModel::QualityRole).toString();
            break;
        case TimeColumn: value = index.data(Iec61850PointModel::TimeRole).toString(); break;
        case AttributeColumn: value = index.data(Iec61850PointModel::AttributeRole).toString(); break;
        case CdcColumn: value = index.data(Iec61850PointModel::CdcRole).toString(); break;
        case DeviceQualityColumn:
            value = index.data(Iec61850PointModel::DeviceQualityRole).toString();
            break;
        case DeviceTimeColumn:
            value = index.data(Iec61850PointModel::DeviceTimeRole).toString();
            if (index.data(Iec61850PointModel::DeviceTimeWarningRole).toBool())
                value += QStringLiteral(" 时钟异常");
            break;
        default: break;
        }
        if (!value.contains(filter, Qt::CaseInsensitive))
            return false;
    }
    return true;
}
