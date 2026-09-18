#include "iec104servermodels.h"

#include <QCoreApplication>
#include <QEvent>

namespace {
QString pointTypeText(int type)
{
    switch (type) {
    case PointType::YX: return Iec104ServerPointModel::tr("遥信");
    case PointType::YC: return Iec104ServerPointModel::tr("遥测");
    case PointType::YK: return Iec104ServerPointModel::tr("遥控");
    case PointType::YT: return Iec104ServerPointModel::tr("遥调");
    default: return Iec104ServerPointModel::tr("未知类型");
    }
}
}

Iec104ServerPointModel::Iec104ServerPointModel(QObject *parent) : QAbstractListModel(parent)
{
    // QualityTextRole is produced by tr(); without this the visible table keeps the
    // previous language until each point happens to be updated again.
    if (auto *application = QCoreApplication::instance())
        application->installEventFilter(this);
}
bool Iec104ServerPointModel::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == QCoreApplication::instance() && event->type() == QEvent::LanguageChange
        && !m_points.isEmpty())
        emit dataChanged(index(0), index(m_points.size() - 1), {QualityTextRole});
    return QAbstractListModel::eventFilter(watched, event);
}
QString Iec104ServerPointModel::qualityText(quint8 quality)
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
        states.append(tr("未知品质（0x%1）").arg(quality, 2, 16, QLatin1Char('0')));
    return states.join(QStringLiteral("、"));
}
int Iec104ServerPointModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_points.size();
}
QVariant Iec104ServerPointModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_points.size()) return {};
    const auto &p = m_points.at(index.row());
    switch (role) {
    case IoaRole: return p.ioa;
    case TypeRole: return p.type;
    case NameRole: return p.name;
    case ValueRole: return QString::number(p.value, 'g', 8);
    case UnitRole: return p.unit;
    case QualityRole: return p.quality;
    case SelectedRole: return p.selected;
    case PendingRole: return p.pending;
    case TimeRole: return p.submittedAt.isValid() ? p.submittedAt.toLocalTime().toString("HH:mm:ss.zzz") : QStringLiteral("—");
    case QualityTextRole: return qualityText(p.quality);
    case QualityGoodRole: return p.quality == 0;
    default: return {};
    }
}
QHash<int, QByteArray> Iec104ServerPointModel::roleNames() const
{
    return {{IoaRole, "ioa"}, {TypeRole, "pointType"}, {NameRole, "pointName"},
            {ValueRole, "pointValue"}, {UnitRole, "unit"}, {QualityRole, "quality"},
            {SelectedRole, "pointSelected"}, {PendingRole, "pending"}, {TimeRole, "submittedTime"},
            {QualityTextRole, "qualityText"}, {QualityGoodRole, "qualityGood"}};
}
const Iec104ServerPoint *Iec104ServerPointModel::point(int ioa) const
{
    const auto it = m_rows.constFind(ioa);
    return it == m_rows.cend() ? nullptr : &m_points.at(it.value());
}
bool Iec104ServerPointModel::upsert(const Iec104ServerPoint &p)
{
    const auto it = m_rows.constFind(p.ioa);
    if (it != m_rows.cend()) {
        m_points[it.value()] = p;
        emit dataChanged(index(it.value()), index(it.value()));
    } else {
        if (m_points.size() >= MaximumPoints) return false;
        const int row = m_points.size();
        beginInsertRows({}, row, row);
        m_rows.insert(p.ioa, row);
        m_points.append(p);
        endInsertRows();
    }
    return true;
}
void Iec104ServerPointModel::clear()
{
    if (m_points.isEmpty()) return;
    beginResetModel();
    m_points.clear();
    m_rows.clear();
    endResetModel();
}
QList<int> Iec104ServerPointModel::ioas() const
{
    return m_rows.keys();
}
void Iec104ServerPointModel::select(int ioa, bool selected)
{
    if (const auto *p = point(ioa)) {
        auto updated = *p;
        updated.selected = selected;
        upsert(updated);
    }
}
QList<int> Iec104ServerPointModel::selectedIoas() const
{
    QList<int> result;
    for (const auto &p : m_points) if (p.selected) result.append(p.ioa);
    return result;
}
void Iec104ServerPointModel::markSubmitted(int ioa)
{
    if (const auto *p = point(ioa)) {
        auto updated = *p;
        updated.pending = false;
        updated.submittedAt = QDateTime::currentDateTimeUtc();
        upsert(updated);
    }
}
QVariantMap Iec104ServerPointModel::pointMap(int ioa) const
{
    const auto *p = point(ioa);
    if (!p) return {};
    return {{"ioa", p->ioa}, {"type", p->type}, {"name", p->name},
            {"value", QString::number(p->value, 'g', 8)}, {"unit", p->unit}, {"quality", p->quality}};
}

Iec104ServerPointFilter::Iec104ServerPointFilter(QObject *parent) : QSortFilterProxyModel(parent) {}
void Iec104ServerPointFilter::setSearch(const QString &search)
{
    m_search = search.trimmed();
    invalidateFilter();
}
void Iec104ServerPointFilter::setType(int type)
{
    m_type = type;
    invalidateFilter();
}
void Iec104ServerPointFilter::setColumnFilter(int column, const QString &text)
{
    if (column < 0 || column >= m_columnFilters.size()) return;
    const QString normalized = text.trimmed();
    if (m_columnFilters.at(column) == normalized) return;
    m_columnFilters[column] = normalized;
    invalidateFilter();
}
bool Iec104ServerPointFilter::filterAcceptsRow(int row, const QModelIndex &parent) const
{
    const auto idx = sourceModel()->index(row, 0, parent);
    if (m_type && idx.data(Iec104ServerPointModel::TypeRole).toInt() != m_type) return false;
    if (!m_search.isEmpty()) {
        bool matched = false;
        for (int role : {Iec104ServerPointModel::IoaRole, Iec104ServerPointModel::NameRole,
                         Iec104ServerPointModel::ValueRole}) {
            if (idx.data(role).toString().contains(m_search, Qt::CaseInsensitive)) {
                matched = true;
                break;
            }
        }
        if (!matched) return false;
    }

    const auto roleMatches = [&idx](int role, const QString &filter) {
        return idx.data(role).toString().contains(filter, Qt::CaseInsensitive);
    };
    for (int column = 1; column < m_columnFilters.size(); ++column) {
        const QString &filter = m_columnFilters.at(column);
        if (filter.isEmpty()) continue;
        bool matched = true;
        switch (column) {
        case 1: matched = roleMatches(Iec104ServerPointModel::IoaRole, filter); break;
        case 2: {
            const int type = idx.data(Iec104ServerPointModel::TypeRole).toInt();
            matched = pointTypeText(type).contains(filter, Qt::CaseInsensitive);
            break;
        }
        case 3: matched = roleMatches(Iec104ServerPointModel::NameRole, filter); break;
        case 4: matched = roleMatches(Iec104ServerPointModel::ValueRole, filter)
                || roleMatches(Iec104ServerPointModel::UnitRole, filter); break;
        case 5: matched = roleMatches(Iec104ServerPointModel::QualityTextRole, filter); break;
        case 6: matched = roleMatches(Iec104ServerPointModel::TimeRole, filter); break;
        }
        if (!matched) return false;
    }
    return true;
}
Iec104ServerSessionModel::Iec104ServerSessionModel(QObject *parent) : QAbstractListModel(parent) {}
int Iec104ServerSessionModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_sessions.size();
}
QVariant Iec104ServerSessionModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_sessions.size()) return {};
    const auto &s = m_sessions.at(index.row());
    switch (role) {
    case SessionKeyRole: return QString::number(s.id);
    case EndpointRole: return s.endpoint;
    case ActiveRole: return s.active;
    default: return {};
    }
}
QHash<int, QByteArray> Iec104ServerSessionModel::roleNames() const
{
    return {{SessionKeyRole, "sessionKey"}, {EndpointRole, "endpoint"}, {ActiveRole, "sessionActive"}};
}
void Iec104ServerSessionModel::add(quint64 id, const QString &endpoint)
{
    for (const auto &s : m_sessions) if (s.id == id) return;
    beginInsertRows({}, m_sessions.size(), m_sessions.size());
    m_sessions.append({id, endpoint, false});
    endInsertRows();
}
void Iec104ServerSessionModel::remove(quint64 id)
{
    for (int row = 0; row < m_sessions.size(); ++row) {
        if (m_sessions.at(row).id != id) continue;
        beginRemoveRows({}, row, row);
        m_sessions.removeAt(row);
        endRemoveRows();
        return;
    }
}
void Iec104ServerSessionModel::setActive(quint64 id, bool active)
{
    for (int row = 0; row < m_sessions.size(); ++row) {
        if (m_sessions.at(row).id != id) continue;
        m_sessions[row].active = active;
        emit dataChanged(index(row), index(row));
        return;
    }
}
void Iec104ServerSessionModel::clear()
{
    beginResetModel(); m_sessions.clear(); endResetModel();
}
int Iec104ServerSessionModel::activeCount() const
{
    int count = 0;
    for (const auto &s : m_sessions) if (s.active) ++count;
    return count;
}
bool Iec104ServerSessionModel::isActive(quint64 id) const
{
    for (const auto &s : m_sessions) if (s.id == id) return s.active;
    return false;
}
QVariantList Iec104ServerSessionModel::targets() const
{
    // The QML combo translates this source label without replacing its selected target.
    QVariantList result{QVariantMap{{"key", "0"},
        {"text", QString::fromUtf8(QT_TR_NOOP("全部传输中客户端"))}}};
    for (const auto &s : m_sessions)
        if (s.active) result.append(QVariantMap{{"key", QString::number(s.id)}, {"text", s.endpoint}});
    return result;
}
