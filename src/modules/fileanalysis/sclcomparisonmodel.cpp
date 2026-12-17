#include "sclcomparisonmodel.h"

#include <QCoreApplication>
#include <QMap>
#include <QSet>

namespace {
enum Roles { Category = Qt::UserRole + 1, Status, Identity, OldValue, NewValue, OldPath, NewPath };
struct Item { QString path; QMap<QString, QString> fields; QStringList memberOrder; };
using Index = QMap<QPair<QString, QString>, QVector<Item>>;

QString text(const char *source) { return QCoreApplication::translate("SclComparison", source); }

void insert(Index &out, const QString &category, const QString &identity, const QString &path,
            const QMap<QString, QString> &fields)
{
    out[{category, identity}].append({path, fields});
}

Index indexModel(const PowerComm::Data::SclModel &model,
                 const SclComparisonModel::Communications &communication)
{
    Index out;
    const auto slash = QLatin1Char('/');
    for (const auto &ied : model.ieds) {
        insert(out, QStringLiteral("ied"), ied.name, ied.name,
               {{QStringLiteral("manufacturer"), ied.manufacturer},
                {QStringLiteral("type"), ied.type},
                {QStringLiteral("configVersion"), ied.configVersion},
                {QStringLiteral("desc"), ied.desc}});
        for (const auto &ap : ied.accessPoints) {
            const QString apPath = ied.name + slash + ap.name;
            insert(out, QStringLiteral("access"), apPath, apPath, {});
            for (const auto &ld : ap.logicalDevices) {
                for (const auto &ln : ld.logicalNodes) {
                    const QString path = apPath + slash + ld.inst + slash + ln.prefix
                                         + ln.lnClass + ln.inst;
                    for (const auto &object : ln.dataObjects) {
                        const QString objectPath = path + QLatin1Char('.') + object.name;
                        insert(out, QStringLiteral("point"), objectPath, objectPath,
                               {{QStringLiteral("CDC"), object.cdc}, {QStringLiteral("unit"), object.unit},
                                {QStringLiteral("desc"), object.desc}, {QStringLiteral("type"), object.type},
                                {QStringLiteral("ldName"), ld.name}});
                        for (const auto &attribute : object.attributes) {
                            QMap<QString, QString> fields{{QStringLiteral("FC"), attribute.fc},
                                {QStringLiteral("bType"), attribute.basicType},
                                {QStringLiteral("type"), attribute.type},
                                {QStringLiteral("desc"), attribute.desc}};
                            for (auto it = attribute.enumValues.cbegin(); it != attribute.enumValues.cend(); ++it)
                                fields.insert(QStringLiteral("Enum[%1]").arg(it.key()), it.value());
                            insert(out, QStringLiteral("point"),
                                   objectPath + QLatin1Char('.') + attribute.path, objectPath, fields);
                        }
                    }
                }
            }
        }
    }
    for (auto it = communication.cbegin(); it != communication.cend(); ++it) {
        for (const auto &entry : it.value()) {
            const auto fields = entry.toMap();
            const QString ap = fields.value(QStringLiteral("accessPoint")).toString();
            const QString path = ap.isEmpty() ? it.key() : it.key() + slash + ap;
            insert(out, QStringLiteral("endpoint"),
                   path + slash + fields.value(QStringLiteral("subNetwork")).toString(), path,
                   {{QStringLiteral("IP"), fields.value(QStringLiteral("ip")).toString()},
                    {QStringLiteral("IP-SUBNET"), fields.value(QStringLiteral("subnet")).toString()},
                    {QStringLiteral("IP-GATEWAY"), fields.value(QStringLiteral("gateway")).toString()},
                    {QStringLiteral("MAC"), fields.value(QStringLiteral("mac")).toString()}});
        }
    }
    for (const auto &set : model.dataSets) {
        const QString id = set.iedName + slash + set.ldInst + slash + set.logicalNode
                           + QLatin1Char('.') + set.name;
        QMap<QString, QString> fields{{QStringLiteral("desc"), set.desc}};
        QMap<QString, int> members;
        QStringList memberOrder;
        memberOrder.reserve(set.members.size());
        for (const auto &m : set.members) {
            const QString reference = QStringList{m.iedName, m.ldInst, m.prefix + m.lnClass + m.lnInst,
                                                m.doName, m.daName, m.fc}.join(slash);
            ++members[reference];
            memberOrder.append(reference);
        }
        for (auto it = members.cbegin(); it != members.cend(); ++it)
            fields.insert(it.key(), QString::number(it.value()));
        out[{QStringLiteral("dataset"), id}].append({id, fields, std::move(memberOrder)});
    }
    for (const auto &report : model.reportControls) {
        const QString id = report.iedName + slash + report.ldInst + slash + report.logicalNode
                           + QLatin1Char('.') + report.name;
        const auto indexing = report.indexing == PowerComm::Data::SclReportIndexing::Enabled
            ? QStringLiteral("true")
            : report.indexing == PowerComm::Data::SclReportIndexing::Disabled ? QStringLiteral("false")
            : report.indexing == PowerComm::Data::SclReportIndexing::Invalid ? text("无效值") : QString{};
        insert(out, QStringLiteral("report"), id, id,
               {{QStringLiteral("rptID"), report.reportId}, {QStringLiteral("datSet"), report.dataSet},
                {QStringLiteral("TrgOps"), report.triggerOptions},
                {QStringLiteral("OptFields"), report.optionalFields},
                {QStringLiteral("buffered"), report.buffered ? QStringLiteral("true") : QStringLiteral("false")},
                {QStringLiteral("bufTime"), QString::number(report.bufferTime)},
                {QStringLiteral("intgPd"), QString::number(report.integrityPeriod)},
                {QStringLiteral("confRev"), QString::number(report.configRevision)},
                {QStringLiteral("accessPoint"), report.accessPoint},
                {QStringLiteral("ldName"), report.ldName},
                {QStringLiteral("RptEnabled.max"), QString::number(report.reportInstanceCount)},
                {QStringLiteral("indexed"), indexing},
                {QStringLiteral("desc"), report.desc}});
    }
    return out;
}

QString memberOrderSummary(const QStringList &members, const QStringList &other)
{
    // FCDA order is part of the positional report contract. Show changed positions,
    // not every member of a potentially large DataSet.
    QStringList lines{text("成员顺序变化")};
    int differing = 0;
    for (qsizetype i = 0; i < members.size(); ++i) {
        if (members.at(i) != other.at(i) && ++differing <= 8)
            lines.append(QStringLiteral("%1. %2").arg(i + 1).arg(members.at(i)));
    }
    if (differing > 8)
        lines.append(text("另有 %1 个位置变化").arg(differing - 8));
    return lines.join(QLatin1Char('\n'));
}

QString present(const QMap<QString, QString> &fields, const QSet<QString> &keys = {})
{
    QStringList formatted;
    for (auto it = fields.cbegin(); it != fields.cend(); ++it) {
        if (!it.value().isEmpty() && (keys.isEmpty() || keys.contains(it.key())))
            formatted.append(it.key() + QStringLiteral(": ") + it.value());
    }
    return formatted.isEmpty() ? QStringLiteral("—") : formatted.join(QLatin1Char('\n'));
}
}

int SclComparisonModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant SclComparisonModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size())
        return {};
    const Row &row = m_rows.at(index.row());
    switch (role) {
    case Category: return row.category;
    case Status: return row.status;
    case Identity: return row.identity;
    case OldValue: return row.oldValue;
    case NewValue: return row.newValue;
    case OldPath: return row.oldPath;
    case NewPath: return row.newPath;
    default: return {};
    }
}

QHash<int, QByteArray> SclComparisonModel::roleNames() const
{
    return {{Category, "category"}, {Status, "difference"}, {Identity, "identity"},
            {OldValue, "oldValue"}, {NewValue, "newValue"}, {OldPath, "oldPath"}, {NewPath, "newPath"}};
}

void SclComparisonModel::setRows(QVector<Row> rows)
{
    beginResetModel();
    m_rows = std::move(rows);
    endResetModel();
}

QVector<SclComparisonModel::Row> SclComparisonModel::compare(
    const PowerComm::Data::SclModel &oldModel, const Communications &oldCommunication,
    const PowerComm::Data::SclModel &newModel, const Communications &newCommunication)
{
    const auto left = indexModel(oldModel, oldCommunication);
    const auto right = indexModel(newModel, newCommunication);
    QVector<Row> rows;
    const QVector<Item> empty;
    auto add = [&](const auto &key, const QVector<Item> &a, const QVector<Item> &b) {
        const auto type = key.first;
        const auto id = key.second;
        if (a.size() > 1 || b.size() > 1) {
            rows.append({type, QStringLiteral("ambiguous"), id,
                         text("%1 个同标识对象").arg(a.size()), text("%1 个同标识对象").arg(b.size()), {}, {}});
        } else if (a.isEmpty()) {
            rows.append({type, QStringLiteral("added"), id, {}, present(b.first().fields), {}, b.first().path});
        } else if (b.isEmpty()) {
            rows.append({type, QStringLiteral("removed"), id, present(a.first().fields), {}, a.first().path, {}});
        } else if (a.first().fields != b.first().fields || a.first().memberOrder != b.first().memberOrder) {
            const auto &old = a.first().fields;
            const auto &now = b.first().fields;
            QSet<QString> changed;
            for (auto it = old.cbegin(); it != old.cend(); ++it)
                if (it.value() != now.value(it.key()) || !now.contains(it.key()))
                    changed.insert(it.key());
            for (auto it = now.cbegin(); it != now.cend(); ++it)
                if (!old.contains(it.key()))
                    changed.insert(it.key());
            QString oldText = present(old, changed);
            QString newText = present(now, changed);
            if (a.first().memberOrder != b.first().memberOrder
                && a.first().memberOrder.size() == b.first().memberOrder.size()
                && (changed.isEmpty() || (changed.size() == 1 && changed.contains(QStringLiteral("desc"))))) {
                const auto oldOrder = memberOrderSummary(a.first().memberOrder, b.first().memberOrder);
                const auto newOrder = memberOrderSummary(b.first().memberOrder, a.first().memberOrder);
                oldText = changed.isEmpty() ? oldOrder : oldText + QLatin1Char('\n') + oldOrder;
                newText = changed.isEmpty() ? newOrder : newText + QLatin1Char('\n') + newOrder;
            }
            rows.append({type, QStringLiteral("changed"), id,
                         oldText, newText, a.first().path, b.first().path});
        }
    };
    auto a = left.cbegin(), b = right.cbegin();
    while (a != left.cend() || b != right.cend()) {
        if (b == right.cend() || (a != left.cend() && a.key() < b.key())) {
            add(a.key(), a.value(), empty);
            ++a;
        } else if (a == left.cend() || b.key() < a.key()) {
            add(b.key(), empty, b.value());
            ++b;
        } else {
            add(a.key(), a.value(), b.value());
            ++a;
            ++b;
        }
    }
    return rows;
}
