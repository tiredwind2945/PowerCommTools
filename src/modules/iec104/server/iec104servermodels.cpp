#include "iec104servermodels.h"

#include "iec104corecontract.h"
#include "iec104languagenotifier.h"
#include "iec104qualityflags.h"

#include <algorithm>

Iec104ServerFeedbackFilter::Iec104ServerFeedbackFilter(QObject *parent)
    : QSortFilterProxyModel(parent) {}

void Iec104ServerFeedbackFilter::setCriteria(int pointType, const QString &text)
{
    m_type = pointType;
    m_text = text.trimmed();
    invalidateFilter();
}

bool Iec104ServerFeedbackFilter::filterAcceptsRow(int row, const QModelIndex &parent) const
{
    const QModelIndex i = sourceModel()->index(row, 0, parent);
    if (!i.data(Iec104ServerPointModel::ImportedRole).toBool()
        || i.data(Iec104ServerPointModel::TypeRole).toInt() != m_type) return false;
    if (m_text.isEmpty()) return true;
    const int number = i.data(Iec104ServerPointModel::PointNoRole).toInt();
    return i.data(Iec104ServerPointModel::NameRole).toString().contains(m_text, Qt::CaseInsensitive)
        || i.data(Iec104ServerPointModel::IoaTextRole).toString().contains(m_text, Qt::CaseInsensitive)
        || QString::number(i.data(Iec104ServerPointModel::IoaRole).toInt()).contains(m_text)
        || (number >= 0 && QString::number(number).contains(m_text));
}

namespace {
// 四遥类型编号取值统一来自共享层的具名常量，不再引用全局 PointType。
constexpr int pointYx = Iec104Shared::toValue(Iec104Shared::PointType::Yx);
constexpr int pointYk = Iec104Shared::toValue(Iec104Shared::PointType::Yk);
constexpr int pointCounter = Iec104Shared::toValue(Iec104Shared::PointType::Counter);

/// “当前值”列的显示文本：遥信/遥控显示合/分，其余显示数值。
/// 显示、过滤与整行复制都取这一份文本，避免显示“合”却只能按 0/1 过滤。
QString pointValueText(int type, double value)
{
    if (type == pointYx || type == pointYk)
        return value == 1 ? Iec104ServerPointModel::tr("合") : Iec104ServerPointModel::tr("分");
    if (type == pointCounter)
        return QString::number(qint32(value));
    return QString::number(value, 'g', 8);
}
}

Iec104ServerPointModel::Iec104ServerPointModel(QObject *parent) : QAbstractListModel(parent)
{
    // QualityTextRole is produced by tr(); without this the visible table keeps the
    // previous language until each point happens to be updated again.
    if (auto *notifier = Iec104Shared::LanguageNotifier::instance()) {
        connect(notifier, &Iec104Shared::LanguageNotifier::languageChanged, this, [this] {
            if (m_points.isEmpty())
                return;
            emit dataChanged(index(0), index(m_points.size() - 1),
                             {TypeRole, NameRole, ValueRole, QualityTextRole});
        });
    }
}
QString Iec104ServerPointModel::pointTypeText(int type)
{
    // 四遥名称统一取共享层映射；只有未知编号使用点表自己的兜底文案。
    const QString text = Iec104Shared::pointTypeText(type);
    return text.isEmpty() ? tr("未知类型") : text;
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
    case IoaTextRole: return Iec104Shared::formatIoa(quint32(p.ioa));
    case PointNoRole: return p.pointNo;
    case TypeRole: return p.type;
    case NameRole: return p.name.isEmpty() ? tr("未命名点") : p.name;
    case ValueRole: return pointValueText(p.type, p.value);
    case UnitRole: return p.unit;
    case QualityRole: return p.quality;
    case SelectedRole: return p.selected;
    case PendingRole: return p.pending;
    case TimeRole: return p.submittedAt.isValid() ? p.submittedAt.toLocalTime().toString("HH:mm:ss.zzz") : QStringLiteral("—");
    case QualityTextRole: return p.type == pointCounter
        ? Iec104Shared::counterQualityText(p.quality) : Iec104Shared::qualityText(p.quality);
    case QualityGoodRole: return p.type == pointCounter ? !(p.quality & 0x80) : p.quality == 0;
    case ValueOnRole: return (p.type == pointYx || p.type == pointYk) && p.value == 1;
    case ImportedRole: return p.imported;
    default: return {};
    }
}
QHash<int, QByteArray> Iec104ServerPointModel::roleNames() const
{
    return {{IoaRole, "ioa"}, {IoaTextRole, "ioaText"}, {PointNoRole, "pointNo"},
            {TypeRole, "pointType"}, {NameRole, "pointName"},
            {ValueRole, "pointValue"}, {UnitRole, "unit"}, {QualityRole, "quality"},
            {SelectedRole, "pointSelected"}, {PendingRole, "pending"}, {TimeRole, "submittedTime"},
            {QualityTextRole, "qualityText"}, {QualityGoodRole, "qualityGood"},
            {ValueOnRole, "valueOn"}, {ImportedRole, "imported"}};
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
        const auto &previous = m_points.at(it.value());
        if (previous.selected != p.selected)
            m_selectedCount += p.selected ? 1 : -1;
        if (previous.type != p.type) {
            changeTypeCount(previous.type, -1);
            changeTypeCount(p.type, 1);
        }
        m_points[it.value()] = p;
        emit dataChanged(index(it.value()), index(it.value()));
    } else {
        if (m_points.size() >= MaximumPoints) return false;
        const int row = m_points.size();
        beginInsertRows({}, row, row);
        m_rows.insert(p.ioa, row);
        m_points.append(p);
        if (p.selected)
            ++m_selectedCount;
        changeTypeCount(p.type, 1);
        endInsertRows();
    }
    return true;
}
bool Iec104ServerPointModel::remove(int ioa)
{
    const auto it = m_rows.constFind(ioa);
    if (it == m_rows.cend()) return false;
    const int row = it.value();
    beginRemoveRows({}, row, row);
    if (m_points.at(row).selected)
        --m_selectedCount;
    changeTypeCount(m_points.at(row).type, -1);
    m_points.removeAt(row);
    m_rows.remove(ioa);
    for (int index = row; index < m_points.size(); ++index)
        m_rows[m_points.at(index).ioa] = index;
    endRemoveRows();
    return true;
}
void Iec104ServerPointModel::clear()
{
    if (m_points.isEmpty()) return;
    beginResetModel();
    m_points.clear();
    m_rows.clear();
    m_selectedCount = 0;
    m_countByType = {};
    endResetModel();
}
void Iec104ServerPointModel::changeTypeCount(int type, int delta)
{
    if (type >= 1 && type < int(m_countByType.size()))
        m_countByType[type] += delta;
}
QList<int> Iec104ServerPointModel::ioas() const
{
    return m_rows.keys();
}
bool Iec104ServerPointModel::select(int ioa, bool selected)
{
    const auto it = m_rows.constFind(ioa);
    if (it == m_rows.cend() || m_points.at(it.value()).selected == selected)
        return false;
    m_points[it.value()].selected = selected;
    m_selectedCount += selected ? 1 : -1;
    emit dataChanged(index(it.value()), index(it.value()), {SelectedRole});
    return true;
}
int Iec104ServerPointModel::selectMany(const QList<int> &ioas, bool selected)
{
    QList<int> changedRows;
    changedRows.reserve(ioas.size());
    for (int ioa : ioas) {
        const auto it = m_rows.constFind(ioa);
        if (it == m_rows.cend() || m_points.at(it.value()).selected == selected)
            continue;
        m_points[it.value()].selected = selected;
        m_selectedCount += selected ? 1 : -1;
        changedRows.append(it.value());
    }
    if (changedRows.isEmpty())
        return 0;

    std::sort(changedRows.begin(), changedRows.end());
    int first = changedRows.constFirst();
    int last = first;
    for (qsizetype i = 1; i < changedRows.size(); ++i) {
        const int row = changedRows.at(i);
        if (row == last) // 防御重复 IOA，避免重复发出同一行范围。
            continue;
        if (row != last + 1) {
            emit dataChanged(index(first), index(last), {SelectedRole});
            first = row;
        }
        last = row;
    }
    emit dataChanged(index(first), index(last), {SelectedRole});
    return changedRows.size();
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

void Iec104ServerPointModel::notifyRows(QList<int> rows, const QList<int> &roles)
{
    if (rows.isEmpty()) return;
    std::sort(rows.begin(), rows.end());
    int first = rows.first(), last = first;
    for (int row : rows) {
        if (row > last + 1) {
            emit dataChanged(index(first), index(last), roles);
            first = row;
        }
        last = row;
    }
    emit dataChanged(index(first), index(last), roles);
}

void Iec104ServerPointModel::applySimulationValues(const QHash<int, double> &values)
{
    QList<int> rows;
    for (auto it = values.cbegin(); it != values.cend(); ++it) {
        const auto row = m_rows.constFind(it.key());
        if (row == m_rows.cend()) continue;
        auto &point = m_points[*row];
        point.value = it.value();
        point.quality = 0;
        point.pending = true;
        rows.append(*row);
    }
    notifyRows(rows, {ValueRole, ValueOnRole, QualityRole, QualityTextRole,
                      QualityGoodRole, PendingRole});
}

void Iec104ServerPointModel::markSubmitted(const QSet<int> &ioas)
{
    QList<int> rows;
    const auto time = QDateTime::currentDateTimeUtc();
    for (int ioa : ioas) {
        const auto row = m_rows.constFind(ioa);
        if (row == m_rows.cend()) continue;
        auto &point = m_points[*row];
        point.pending = false;
        point.submittedAt = time;
        rows.append(*row);
    }
    notifyRows(rows, {PendingRole, TimeRole});
}

Iec104ServerPointFilter::Iec104ServerPointFilter(QObject *parent) : QSortFilterProxyModel(parent) {}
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

    const auto roleMatches = [&idx](int role, const QString &filter) {
        return idx.data(role).toString().contains(filter, Qt::CaseInsensitive);
    };
    for (int column = 2; column < m_columnFilters.size(); ++column) {
        const QString &filter = m_columnFilters.at(column);
        if (filter.isEmpty()) continue;
        bool matched = true;
        switch (column) {
        case 2: {
            const int pointNo = idx.data(Iec104ServerPointModel::PointNoRole).toInt();
            matched = pointNo >= 0
                && QString::number(pointNo).contains(filter, Qt::CaseInsensitive);
            break;
        }
        case 3: {
            const quint32 ioa = idx.data(Iec104ServerPointModel::IoaRole).toUInt();
            matched = Iec104Shared::ioaMatchesFilter(ioa, filter);
            break;
        }
        case 4: {
            const int type = idx.data(Iec104ServerPointModel::TypeRole).toInt();
            matched = Iec104ServerPointModel::pointTypeText(type)
                .contains(filter, Qt::CaseInsensitive);
            break;
        }
        case 5: matched = roleMatches(Iec104ServerPointModel::NameRole, filter); break;
        case 6: matched = roleMatches(Iec104ServerPointModel::ValueRole, filter)
                || roleMatches(Iec104ServerPointModel::UnitRole, filter); break;
        case 7: matched = roleMatches(Iec104ServerPointModel::QualityTextRole, filter); break;
        case 8: matched = roleMatches(Iec104ServerPointModel::TimeRole, filter); break;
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
