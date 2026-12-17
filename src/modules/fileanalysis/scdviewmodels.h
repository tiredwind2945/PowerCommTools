#pragma once

#include <QAbstractItemModel>
#include <QAbstractTableModel>

#include <memory>
#include <vector>

#include <powercomm/data/model/scdmodel.h>

class ScdTreeModel final : public QAbstractItemModel
{
    Q_OBJECT

public:
    enum class NodeKind {
        Root,
        Ied,
        AccessPoint,
        LogicalDevice,
        LogicalNode,
        DataObject,
        DataSetGroup,
        DataSet,
        ReportGroup,
        Report
    };

    struct Node {
        NodeKind kind = NodeKind::Root;
        QString name;
        QString description;
        QString path;
        int ied = -1;
        int accessPoint = -1;
        int logicalDevice = -1;
        int logicalNode = -1;
        int dataObject = -1;
        int dataSet = -1;
        int report = -1;
        Node *parent = nullptr;
        std::vector<std::unique_ptr<Node>> children;
    };

    enum Role {
        NodeNameRole = Qt::UserRole + 1,
        KindRole,
        IconRole,
        DescriptionRole,
        PathRole
    };

    explicit ScdTreeModel(QObject *parent = nullptr);

    QModelIndex index(int row, int column,
                      const QModelIndex &parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex &child) const override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setDocument(const PowerComm::Data::SclModel &document);
    void setSearchText(const QString &searchText);
    QModelIndex defaultIndex() const;
    QModelIndex exactIndexForPath(NodeKind kind, const QString &path) const;
    QModelIndex indexForIdentity(const QString &identity) const;
    const Node *nodeForIndex(const QModelIndex &index) const;

private:
    bool nodeMatches(const Node &node) const;
    bool keepMatchingChildren(Node &node) const;
    void rebuild();
    Node *appendNode(Node &parent, Node node);

    PowerComm::Data::SclModel m_document;
    std::unique_ptr<Node> m_root;
    QString m_searchText;
};

class ScdDataObjectModel final : public QAbstractTableModel
{
    Q_OBJECT

public:
    struct Row {
        QString name;
        QString cdc;
        QString functionalConstraints;
        QString dataType;
        QString description;
        QString dataSets;
        QString mappingStatus;
    };

    enum Role {
        NameRole = Qt::UserRole + 1,
        CdcRole,
        FunctionalConstraintsRole,
        DataTypeRole,
        DescriptionRole,
        DataSetsRole,
        MappingStatusRole
    };

    explicit ScdDataObjectModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    void setRows(QVector<Row> rows);

private:
    QVector<Row> m_rows;
};
