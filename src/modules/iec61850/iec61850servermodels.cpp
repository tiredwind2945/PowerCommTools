#include "iec61850servermodels.h"

#include <QMetaType>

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
    default: return {};
    }
}

QHash<int, QByteArray> Iec61850IedModel::roleNames() const
{
    return {{NameRole, "iedName"}, {DescriptionRole, "iedDescription"},
            {ManufacturerRole, "manufacturer"}};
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
                     Iec61850IedModel::ManufacturerRole}) {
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
    case FcRole: return item->fc;
    case TypeRole: return item->basicType;
    case ValueRole: return valueText(item->value);
    case UnitRole: return item->unit;
    case QualityRole: return item->readable ? tr("良好") : tr("未读取");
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
    default: return {};
    }
}

QHash<int, QByteArray> Iec61850PointModel::roleNames() const
{
    return {{NameRole, "pointName"}, {ReferenceRole, "pointReference"},
            {FcRole, "functionalConstraint"}, {TypeRole, "basicType"},
            {ValueRole, "pointValue"}, {UnitRole, "unit"},
            {QualityRole, "qualityText"}, {TimeRole, "updatedTime"},
            {CategoryRole, "pointCategory"}, {EditableRole, "editable"},
            {EditorKindRole, "editorKind"}, {PendingRole, "pending"}};
}

void Iec61850PointModel::setRows(QVector<Iec61850PointRow> rows)
{
    beginResetModel();
    m_rows = std::move(rows);
    endResetModel();
}

const Iec61850PointRow *Iec61850PointModel::row(int index) const
{
    return index >= 0 && index < m_rows.size() ? &m_rows.at(index) : nullptr;
}

void Iec61850PointModel::setValue(const QString &accessPoint, const QString &reference,
                                  const QVariant &value, const QDateTime &updatedAt)
{
    for (int index = 0; index < m_rows.size(); ++index) {
        auto &item = m_rows[index];
        if (item.accessPoint != accessPoint || item.reference != reference)
            continue;
        item.value = value;
        item.readable = true;
        item.pending = false;
        item.updatedAt = updatedAt;
        emit dataChanged(this->index(index), this->index(index),
                         {ValueRole, QualityRole, TimeRole, PendingRole});
        return;
    }
}

void Iec61850PointModel::setPending(const QString &accessPoint,
                                    const QString &reference, bool pending)
{
    for (int index = 0; index < m_rows.size(); ++index) {
        auto &item = m_rows[index];
        if (item.accessPoint != accessPoint || item.reference != reference)
            continue;
        item.pending = pending;
        emit dataChanged(this->index(index), this->index(index), {PendingRole});
        return;
    }
}

int Iec61850PointModel::categoryCount(int category) const
{
    int count = 0;
    for (const auto &item : m_rows) {
        if (int(item.category) == category)
            ++count;
    }
    return count;
}

QString Iec61850PointModel::valueText(const QVariant &value)
{
    if (!value.isValid() || value.isNull())
        return QStringLiteral("—");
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

QString Iec61850PointModel::editorKind(const QString &basicType)
{
    const QString type = basicType.toUpper();
    if (type == QLatin1String("BOOLEAN"))
        return QStringLiteral("boolean");
    if (type == QLatin1String("ENUM") || type == QLatin1String("CODEDENUM"))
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

bool Iec61850PointFilterModel::filterAcceptsRow(
    int sourceRow, const QModelIndex &sourceParent) const
{
    const QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
    if (index.data(Iec61850PointModel::CategoryRole).toInt() != m_category)
        return false;
    if (m_searchText.isEmpty())
        return true;
    for (int role : {Iec61850PointModel::NameRole,
                     Iec61850PointModel::ReferenceRole,
                     Iec61850PointModel::FcRole,
                     Iec61850PointModel::TypeRole,
                     Iec61850PointModel::ValueRole}) {
        if (index.data(role).toString().contains(m_searchText, Qt::CaseInsensitive))
            return true;
    }
    return false;
}
