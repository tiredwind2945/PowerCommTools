#include "scdviewmodels.h"

#include <QSet>
#include <QRegularExpression>

#include <algorithm>
#include <functional>

using namespace PowerComm::Data;

namespace {

QString kindName(ScdTreeModel::NodeKind kind)
{
    switch (kind) {
    case ScdTreeModel::NodeKind::Ied: return QStringLiteral("IED");
    case ScdTreeModel::NodeKind::AccessPoint: return QStringLiteral("AccessPoint");
    case ScdTreeModel::NodeKind::LogicalDevice: return QStringLiteral("LD");
    case ScdTreeModel::NodeKind::LogicalNode: return QStringLiteral("LN");
    case ScdTreeModel::NodeKind::DataObject: return QStringLiteral("DO");
    case ScdTreeModel::NodeKind::DataSetGroup: return QStringLiteral("DataSetGroup");
    case ScdTreeModel::NodeKind::DataSet: return QStringLiteral("DataSet");
    case ScdTreeModel::NodeKind::ReportGroup: return QStringLiteral("ReportGroup");
    case ScdTreeModel::NodeKind::Report: return QStringLiteral("Report");
    case ScdTreeModel::NodeKind::Root: return QStringLiteral("Root");
    }
    return {};
}

QString iconName(ScdTreeModel::NodeKind kind)
{
    switch (kind) {
    case ScdTreeModel::NodeKind::Ied: return QStringLiteral("computer");
    case ScdTreeModel::NodeKind::AccessPoint: return QStringLiteral("cube");
    case ScdTreeModel::NodeKind::LogicalDevice:
    case ScdTreeModel::NodeKind::DataSetGroup: return QStringLiteral("folder");
    case ScdTreeModel::NodeKind::DataSet: return QStringLiteral("database");
    case ScdTreeModel::NodeKind::ReportGroup:
    case ScdTreeModel::NodeKind::Report: return QStringLiteral("report");
    case ScdTreeModel::NodeKind::LogicalNode:
    case ScdTreeModel::NodeKind::DataObject: return QStringLiteral("document");
    case ScdTreeModel::NodeKind::Root: return QStringLiteral("tree");
    }
    return QStringLiteral("document");
}

QString logicalNodeName(const SclLogicalNodeInfo &node)
{
    return node.prefix + node.lnClass + node.inst;
}

} // namespace

ScdTreeModel::ScdTreeModel(QObject *parent)
    : QAbstractItemModel(parent)
    , m_root(std::make_unique<Node>())
{
}

QModelIndex ScdTreeModel::index(int row, int column, const QModelIndex &parentIndex) const
{
    if (column != 0 || row < 0)
        return {};
    Node *parentNode = parentIndex.isValid()
        ? static_cast<Node *>(parentIndex.internalPointer()) : m_root.get();
    if (!parentNode || row >= static_cast<int>(parentNode->children.size()))
        return {};
    return createIndex(row, column, parentNode->children.at(row).get());
}

QModelIndex ScdTreeModel::parent(const QModelIndex &child) const
{
    if (!child.isValid())
        return {};
    const Node *node = static_cast<const Node *>(child.internalPointer());
    const Node *parentNode = node ? node->parent : nullptr;
    if (!parentNode || parentNode == m_root.get() || !parentNode->parent)
        return {};
    const auto &siblings = parentNode->parent->children;
    for (int row = 0; row < siblings.size(); ++row) {
        if (siblings.at(row).get() == parentNode)
            return createIndex(row, 0, const_cast<Node *>(parentNode));
    }
    return {};
}

int ScdTreeModel::rowCount(const QModelIndex &parentIndex) const
{
    if (parentIndex.column() > 0)
        return 0;
    const Node *node = parentIndex.isValid()
        ? static_cast<const Node *>(parentIndex.internalPointer()) : m_root.get();
    return node ? static_cast<int>(node->children.size()) : 0;
}

int ScdTreeModel::columnCount(const QModelIndex &) const
{
    return 1;
}

QVariant ScdTreeModel::data(const QModelIndex &modelIndex, int role) const
{
    const Node *node = nodeForIndex(modelIndex);
    if (!node)
        return {};
    switch (role) {
    case Qt::DisplayRole:
    case NodeNameRole: return node->name;
    case KindRole: return kindName(node->kind);
    case IconRole: return iconName(node->kind);
    case DescriptionRole: return node->description;
    case PathRole: return node->path;
    default: return {};
    }
}

QHash<int, QByteArray> ScdTreeModel::roleNames() const
{
    return {{Qt::DisplayRole, "display"},
            {NodeNameRole, "nodeName"},
            {KindRole, "nodeKind"},
            {IconRole, "nodeIcon"},
            {DescriptionRole, "nodeDescription"},
            {PathRole, "nodePath"}};
}

void ScdTreeModel::setDocument(const SclModel &document)
{
    m_document = document;
    rebuild();
}

void ScdTreeModel::setSearchText(const QString &searchText)
{
    const QString normalized = searchText.trimmed();
    if (m_searchText == normalized)
        return;
    m_searchText = normalized;
    rebuild();
}

QModelIndex ScdTreeModel::defaultIndex() const
{
    QModelIndex firstLogicalNode;
    for (const auto &ied : m_root->children) {
        for (const auto &ap : ied->children) {
            for (const auto &ld : ap->children) {
                for (int row = 0; row < static_cast<int>(ld->children.size()); ++row) {
                    const Node *node = ld->children.at(row).get();
                    if (node->kind != NodeKind::LogicalNode)
                        continue;
                    const QModelIndex modelIndex = createIndex(row, 0, node);
                    if (!node->children.empty())
                        return modelIndex;
                    if (!firstLogicalNode.isValid())
                        firstLogicalNode = modelIndex;
                }
            }
        }
    }
    if (firstLogicalNode.isValid())
        return firstLogicalNode;
    return rowCount() > 0 ? index(0, 0) : QModelIndex();
}

QModelIndex ScdTreeModel::exactIndexForPath(NodeKind kind, const QString &path) const
{
    QModelIndex match;
    int matches = 0;
    std::function<void(const QModelIndex &)> visit = [&](const QModelIndex &parentIndex) {
        for (int row = 0; row < rowCount(parentIndex) && matches < 2; ++row) {
            const auto child = index(row, 0, parentIndex);
            const auto *node = nodeForIndex(child);
            if (node && node->kind == kind && node->path == path) {
                match = child;
                ++matches;
            }
            visit(child);
        }
    };
    visit({});
    return matches == 1 ? match : QModelIndex();
}

QModelIndex ScdTreeModel::indexForIdentity(const QString &identity) const
{
    const QString needle = identity.trimmed();
    if (needle.isEmpty())
        return {};

    const QStringList tokens = needle.split(QRegularExpression(QStringLiteral("[/$\\.]")),
                                            Qt::SkipEmptyParts);
    QModelIndex bestIndex;
    int bestScore = 0;
    std::function<void(const QModelIndex &)> visit = [&](const QModelIndex &parentIndex) {
        for (int row = 0; row < rowCount(parentIndex); ++row) {
            const QModelIndex candidate = index(row, 0, parentIndex);
            const Node *node = nodeForIndex(candidate);
            if (!node)
                continue;

            int score = 0;
            if (node->path.compare(needle, Qt::CaseInsensitive) == 0)
                score = 1000;
            else if (node->name.compare(needle, Qt::CaseInsensitive) == 0
                     || node->name.contains(QStringLiteral("(%1)").arg(needle),
                                            Qt::CaseInsensitive))
                score = 900;
            else {
                const QString searchable = node->path + QLatin1Char('/') + node->name;
                for (const QString &token : tokens) {
                    if (searchable.contains(token, Qt::CaseInsensitive))
                        score += 10;
                }
                score += node->path.count(QLatin1Char('/'));
            }
            if (score > bestScore) {
                bestScore = score;
                bestIndex = candidate;
            }
            visit(candidate);
        }
    };
    visit({});
    return bestScore >= 10 ? bestIndex : QModelIndex();
}

const ScdTreeModel::Node *ScdTreeModel::nodeForIndex(const QModelIndex &modelIndex) const
{
    return modelIndex.isValid() ? static_cast<const Node *>(modelIndex.internalPointer()) : nullptr;
}

bool ScdTreeModel::nodeMatches(const Node &node) const
{
    return m_searchText.isEmpty()
        || node.name.contains(m_searchText, Qt::CaseInsensitive)
        || node.description.contains(m_searchText, Qt::CaseInsensitive)
        || node.path.contains(m_searchText, Qt::CaseInsensitive);
}

bool ScdTreeModel::keepMatchingChildren(Node &node) const
{
    for (auto iterator = node.children.begin(); iterator != node.children.end();) {
        if (!keepMatchingChildren(**iterator))
            iterator = node.children.erase(iterator);
        else
            ++iterator;
    }
    return nodeMatches(node) || !node.children.empty();
}

ScdTreeModel::Node *ScdTreeModel::appendNode(Node &parentNode, Node node)
{
    node.parent = &parentNode;
    parentNode.children.push_back(std::make_unique<Node>(std::move(node)));
    return parentNode.children.back().get();
}

void ScdTreeModel::rebuild()
{
    beginResetModel();
    m_root = std::make_unique<Node>();
    for (int iedIndex = 0; iedIndex < m_document.ieds.size(); ++iedIndex) {
        const SclIedModel &ied = m_document.ieds.at(iedIndex);
        Node *iedNode = appendNode(*m_root, {NodeKind::Ied, QStringLiteral("IED (%1)").arg(ied.name),
                                            ied.desc, ied.name, iedIndex});
        for (int apIndex = 0; apIndex < ied.accessPoints.size(); ++apIndex) {
            const SclAccessPointModel &ap = ied.accessPoints.at(apIndex);
            Node *apNode = appendNode(*iedNode, {NodeKind::AccessPoint, ap.name, {},
                                                ied.name + QStringLiteral("/") + ap.name,
                                                iedIndex, apIndex});
            for (int ldIndex = 0; ldIndex < ap.logicalDevices.size(); ++ldIndex) {
                const SclLogicalDeviceInfo &ld = ap.logicalDevices.at(ldIndex);
                Node *ldNode = appendNode(*apNode, {NodeKind::LogicalDevice, ld.inst, ld.desc,
                                                   apNode->path + QStringLiteral("/") + ld.inst,
                                                   iedIndex, apIndex, ldIndex});
                for (int lnIndex = 0; lnIndex < ld.logicalNodes.size(); ++lnIndex) {
                    const SclLogicalNodeInfo &ln = ld.logicalNodes.at(lnIndex);
                    Node *lnNode = appendNode(*ldNode, {NodeKind::LogicalNode,
                                                       logicalNodeName(ln), ln.desc,
                                                       ldNode->path + QStringLiteral("/")
                                                           + logicalNodeName(ln),
                                                       iedIndex, apIndex, ldIndex, lnIndex});
                    for (int objectIndex = 0; objectIndex < ln.dataObjects.size(); ++objectIndex) {
                        const SclDataObjectInfo &object = ln.dataObjects.at(objectIndex);
                        appendNode(*lnNode, {NodeKind::DataObject, object.name, object.desc,
                                            lnNode->path + QStringLiteral(".") + object.name,
                                            iedIndex, apIndex, ldIndex, lnIndex, objectIndex});
                    }
                }
            }
        }
    }
    if (!m_document.dataSets.isEmpty()) {
        Node *group = appendNode(*m_root, {NodeKind::DataSetGroup, QStringLiteral("DataSet")});
        for (int dataSetIndex = 0; dataSetIndex < m_document.dataSets.size(); ++dataSetIndex) {
            const SclDataSetInfo &dataSet = m_document.dataSets.at(dataSetIndex);
            appendNode(*group, {NodeKind::DataSet, dataSet.name, dataSet.desc,
                                dataSet.iedName + QStringLiteral("/") + dataSet.ldInst
                                    + QStringLiteral("/") + dataSet.logicalNode
                                    + QStringLiteral(".") + dataSet.name,
                                -1, -1, -1, -1, -1, dataSetIndex});
        }
    }
    if (!m_document.reportControls.isEmpty()) {
        Node *group = appendNode(*m_root, {NodeKind::ReportGroup,
                                          QStringLiteral("ReportControl")});
        for (int reportIndex = 0; reportIndex < m_document.reportControls.size(); ++reportIndex) {
            const SclReportControlInfo &report = m_document.reportControls.at(reportIndex);
            appendNode(*group, {NodeKind::Report, report.name, report.desc,
                                report.iedName + QStringLiteral("/") + report.ldInst
                                    + QStringLiteral("/") + report.logicalNode
                                    + QStringLiteral(".") + report.name,
                                -1, -1, -1, -1, -1, -1, reportIndex});
        }
    }
    if (!m_searchText.isEmpty()) {
        for (auto iterator = m_root->children.begin(); iterator != m_root->children.end();) {
            if (!keepMatchingChildren(**iterator))
                iterator = m_root->children.erase(iterator);
            else
                ++iterator;
        }
    }
    endResetModel();
}

ScdDataObjectModel::ScdDataObjectModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

int ScdDataObjectModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

int ScdDataObjectModel::columnCount(const QModelIndex &) const
{
    return 7;
}

QVariant ScdDataObjectModel::data(const QModelIndex &modelIndex, int role) const
{
    if (!modelIndex.isValid() || modelIndex.row() < 0 || modelIndex.row() >= m_rows.size())
        return {};
    const Row &row = m_rows.at(modelIndex.row());
    switch (role) {
    case NameRole: return row.name;
    case CdcRole: return row.cdc;
    case FunctionalConstraintsRole: return row.functionalConstraints;
    case DataTypeRole: return row.dataType;
    case DescriptionRole: return row.description;
    case DataSetsRole: return row.dataSets;
    case MappingStatusRole: return row.mappingStatus;
    case Qt::DisplayRole:
        switch (modelIndex.column()) {
        case 0: return row.name;
        case 1: return row.cdc;
        case 2: return row.functionalConstraints;
        case 3: return row.dataType;
        case 4: return row.description;
        case 5: return row.dataSets;
        case 6: return row.mappingStatus;
        default: return {};
        }
    default: return {};
    }
}

QHash<int, QByteArray> ScdDataObjectModel::roleNames() const
{
    return {{Qt::DisplayRole, "display"},
            {NameRole, "name"},
            {CdcRole, "cdc"},
            {FunctionalConstraintsRole, "functionalConstraints"},
            {DataTypeRole, "dataType"},
            {DescriptionRole, "description"},
            {DataSetsRole, "dataSets"},
            {MappingStatusRole, "mappingStatus"}};
}

void ScdDataObjectModel::setRows(QVector<Row> rows)
{
    beginResetModel();
    m_rows = std::move(rows);
    endResetModel();
}
