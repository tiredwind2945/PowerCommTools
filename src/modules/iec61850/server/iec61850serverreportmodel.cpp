#include "iec61850serverreportmodel.h"

#include <utility>

namespace {
enum Role {
    AssociationIdRole = Qt::UserRole + 1, RemoteIpRole, AccessPointRole,
    ReferenceRole, KnownRole, EnabledRole, ChangedAtRole
};
}

Iec61850ServerReportModel::Iec61850ServerReportModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int Iec61850ServerReportModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant Iec61850ServerReportModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size())
        return {};
    const Row &row = m_rows.at(index.row());
    switch (role) {
    case AssociationIdRole: return QString::number(row.association.associationId);
    case RemoteIpRole: return row.association.remoteIp;
    case AccessPointRole: return row.association.accessPoint;
    case ReferenceRole: return row.reference;
    case KnownRole: return row.known;
    case EnabledRole: return row.enabled;
    case ChangedAtRole: return row.changedAt.isValid()
        ? row.changedAt.toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")) : QString();
    default: return {};
    }
}

QHash<int, QByteArray> Iec61850ServerReportModel::roleNames() const
{
    return {{AssociationIdRole, "associationId"}, {RemoteIpRole, "remoteIp"},
            {AccessPointRole, "accessPoint"}, {ReferenceRole, "reportReference"},
            {KnownRole, "stateKnown"}, {EnabledRole, "reportEnabled"},
            {ChangedAtRole, "changedAt"}};
}

void Iec61850ServerReportModel::setIedName(const QString &iedName)
{
    if (m_iedName == iedName)
        return;
    m_iedName = iedName;
    rebuild();
}

void Iec61850ServerReportModel::addAssociation(
    const PowerComm::Iec61850::AssociationInfo &association)
{
    if (!association.associationId || m_associations.contains(association.associationId))
        return;
    m_associations.insert(association.associationId, {association, {}});
    rebuild();
}

void Iec61850ServerReportModel::removeAssociation(quint64 associationId)
{
    if (m_associations.remove(associationId))
        rebuild();
}

void Iec61850ServerReportModel::updateReport(
    const PowerComm::Iec61850::ReportControlState &state)
{
    auto it = m_associations.find(state.association.associationId);
    if (it == m_associations.end() || state.reportReference.isEmpty()
        || state.association.iedName != it->info.iedName
        || state.association.accessPoint != it->info.accessPoint)
        return;
    it->reports.insert(state.reportReference, state);
    rebuild();
}

void Iec61850ServerReportModel::clear()
{
    if (m_associations.isEmpty())
        return;
    m_associations.clear();
    rebuild();
}

void Iec61850ServerReportModel::rebuild()
{
    beginResetModel();
    m_rows.clear();
    for (const Association &association : std::as_const(m_associations)) {
        if (association.info.iedName != m_iedName || m_iedName.isEmpty())
            continue;
        if (association.reports.isEmpty()) {
            m_rows.append({association.info, {}, false, false, {}});
            continue;
        }
        for (const auto &report : association.reports)
            m_rows.append({association.info, report.reportReference, true,
                           report.reportEnabled, report.changedAt});
    }
    endResetModel();
}
