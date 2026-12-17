#pragma once

#include "scdviewmodels.h"
#include "sclcomparisonmodel.h"
#include "validationissuemodel.h"

#include <QFutureWatcher>
#include <QHash>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

class ScdViewerController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(bool hasDocument READ hasDocument NOTIFY documentChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(QString fileName READ fileName NOTIFY documentChanged)
    Q_PROPERTY(QString filePath READ filePath NOTIFY documentChanged)
    Q_PROPERTY(QString fileType READ fileType NOTIFY documentChanged)
    Q_PROPERTY(QString fileSize READ fileSize NOTIFY documentChanged)
    Q_PROPERTY(QString modifiedTime READ modifiedTime NOTIFY documentChanged)
    Q_PROPERTY(QString sclEdition READ sclEdition NOTIFY documentChanged)
    Q_PROPERTY(QVariantMap documentSummary READ documentSummary NOTIFY documentChanged)
    Q_PROPERTY(QString selectionTitle READ selectionTitle NOTIFY selectionChanged)
    Q_PROPERTY(QString selectionSubtitle READ selectionSubtitle NOTIFY selectionChanged)
    Q_PROPERTY(QString selectionKind READ selectionKind NOTIFY selectionChanged)
    Q_PROPERTY(QString currentLocation READ currentLocation NOTIFY selectionChanged)
    Q_PROPERTY(QVariantList detailRows READ detailRows NOTIFY selectionChanged)
    Q_PROPERTY(QVariantMap dataSetSummary READ dataSetSummary NOTIFY selectionChanged)
    Q_PROPERTY(QVariantMap reportSummary READ reportSummary NOTIFY selectionChanged)
    Q_PROPERTY(QVariantMap communicationSummary READ communicationSummary NOTIFY selectionChanged)
    Q_PROPERTY(QVariantList communicationAddresses READ communicationAddresses NOTIFY selectionChanged)
    Q_PROPERTY(QAbstractItemModel *treeModel READ treeModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *dataObjectModel READ dataObjectModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *validationModel READ validationModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *comparisonModel READ comparisonModel CONSTANT)
    Q_PROPERTY(bool comparisonBusy READ comparisonBusy NOTIFY comparisonChanged)
    Q_PROPERTY(QVariantMap validationSummary READ validationSummary NOTIFY validationChanged)

public:
    explicit ScdViewerController(QObject *parent = nullptr);

    bool loading() const;
    bool hasDocument() const;
    QString errorMessage() const;
    QString statusMessage() const;
    QString fileName() const;
    QString filePath() const;
    QString fileType() const;
    QString fileSize() const;
    QString modifiedTime() const;
    QString sclEdition() const;
    QVariantMap documentSummary() const;
    QString selectionTitle() const;
    QString selectionSubtitle() const;
    QString selectionKind() const;
    QString currentLocation() const;
    QVariantList detailRows() const;
    QVariantMap dataSetSummary() const;
    QVariantMap reportSummary() const;
    QVariantMap communicationSummary() const;
    QVariantList communicationAddresses() const;
    QAbstractItemModel *treeModel();
    QAbstractItemModel *dataObjectModel();
    QAbstractItemModel *validationModel();
    QVariantMap validationSummary() const;
    QAbstractItemModel *comparisonModel() { return &m_comparisonModel; }
    bool comparisonBusy() const { return m_comparisonBusy; }
    Q_INVOKABLE bool compareWith(QObject *newDocument);
    Q_INVOKABLE QModelIndex locateComparisonObject(const QString &category, const QString &path);

    Q_INVOKABLE void openFile(const QUrl &fileUrl);
    Q_INVOKABLE void reload();
    Q_INVOKABLE void closeFile();
    Q_INVOKABLE void setSearchText(const QString &searchText);
    Q_INVOKABLE void selectNode(const QModelIndex &index);
    Q_INVOKABLE void validateCurrentFile();
    Q_INVOKABLE void dismissStatusMessage();
    Q_INVOKABLE void setValidationSeverityFilter(const QString &severity);
    Q_INVOKABLE void setValidationTextFilter(const QString &text);
    Q_INVOKABLE bool locateValidationIssue(int row);
    Q_INVOKABLE void copyText(const QString &text);

signals:
    void loadingChanged();
    void documentChanged();
    void errorMessageChanged();
    void statusMessageChanged();
    void selectionChanged();
    void validationChanged();
    void comparisonChanged();

private:
    struct LoadResult {
        QString path;
        QString error;
        QString size;
        QString modifiedTime;
        QString edition;
        PowerComm::Data::SclModel model;
        QHash<QString, QVariantList> communicationByIed;
        QVector<ValidationIssueModel::Issue> validationIssues;
    };

    const PowerComm::Data::SclIedModel *iedForNode(const ScdTreeModel::Node &node) const;
    const PowerComm::Data::SclAccessPointModel *accessPointForNode(
        const ScdTreeModel::Node &node) const;
    const PowerComm::Data::SclLogicalDeviceInfo *logicalDeviceForNode(
        const ScdTreeModel::Node &node) const;
    const PowerComm::Data::SclLogicalNodeInfo *logicalNodeForNode(
        const ScdTreeModel::Node &node) const;
    const PowerComm::Data::SclDataObjectInfo *dataObjectForNode(
        const ScdTreeModel::Node &node) const;
    void applyLoadResult(LoadResult result);
    void clearSelection();
    void updateSelection(const ScdTreeModel::Node &node);
    void appendObjects(const PowerComm::Data::SclLogicalNodeInfo &node,
                       const QString &path, QVector<ScdDataObjectModel::Row> &rows) const;
    void updateAssociationSummaries(const ScdTreeModel::Node &node);

    QFutureWatcher<LoadResult> m_loadWatcher;
    SclComparisonModel m_comparisonModel;
    QFutureWatcher<QVector<SclComparisonModel::Row>> m_comparisonWatcher;
    bool m_comparisonBusy = false;
    bool m_loading = false;
    ScdTreeModel m_treeModel;
    ScdDataObjectModel m_dataObjectModel;
    ValidationIssueModel m_validationIssueModel;
    PowerComm::Data::SclModel m_document;
    QHash<QString, QVariantList> m_communicationByIed;
    QString m_pendingPath;
    QString m_filePath;
    QString m_fileSize;
    QString m_modifiedTime;
    QString m_sclEdition;
    QString m_errorMessage;
    QString m_statusMessage;
    QString m_selectionTitle;
    QString m_selectionSubtitle;
    QString m_selectionKind;
    QString m_currentLocation;
    QVariantList m_detailRows;
    QVariantMap m_dataSetSummary;
    QVariantMap m_reportSummary;
    QVariantMap m_communicationSummary;
    QVariantList m_communicationAddresses;
};
