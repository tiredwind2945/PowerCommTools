#pragma once

#include "validationissuemodel.h"

#include <QAbstractTableModel>
#include <QFutureWatcher>
#include <QHash>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class BrowserTableModel final : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Role {
        RowDataRole = Qt::UserRole + 1,
        StatusRole
    };

    explicit BrowserTableModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setContent(const QVariantList &columns, const QVariantList &rows);
    const QVariantMap *rowAt(int row) const;

private:
    QStringList m_keys;
    QVector<QVariantMap> m_rows;
};

class FileBrowserController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(bool hasDocument READ hasDocument NOTIFY documentChanged)
    Q_PROPERTY(QString viewerKind READ viewerKind NOTIFY documentChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(QString fileName READ fileName NOTIFY documentChanged)
    Q_PROPERTY(QString filePath READ filePath NOTIFY documentChanged)
    Q_PROPERTY(QString fileType READ fileType NOTIFY documentChanged)
    Q_PROPERTY(QString fileSize READ fileSize NOTIFY documentChanged)
    Q_PROPERTY(QString modifiedTime READ modifiedTime NOTIFY documentChanged)
    Q_PROPERTY(QString documentTitle READ documentTitle NOTIFY documentChanged)
    Q_PROPERTY(QString currentSectionTitle READ currentSectionTitle NOTIFY viewChanged)
    Q_PROPERTY(QString selectedSection READ selectedSection NOTIFY viewChanged)
    Q_PROPERTY(QString searchText READ searchText NOTIFY viewChanged)
    Q_PROPERTY(QString statusFilter READ statusFilter NOTIFY viewChanged)
    Q_PROPERTY(int selectedRow READ selectedRow NOTIFY selectionChanged)
    Q_PROPERTY(int rowCount READ rowCount NOTIFY viewChanged)
    Q_PROPERTY(QVariantList navigationItems READ navigationItems NOTIFY documentChanged)
    Q_PROPERTY(QVariantList columns READ columns NOTIFY viewChanged)
    Q_PROPERTY(QVariantList detailRows READ detailRows NOTIFY selectionChanged)
    Q_PROPERTY(QVariantList sourceRows READ sourceRows NOTIFY selectionChanged)
    Q_PROPERTY(QVariantList fieldMappings READ fieldMappings NOTIFY viewChanged)
    Q_PROPERTY(QVariantList diagnostics READ diagnostics NOTIFY documentChanged)
    Q_PROPERTY(QVariantMap summary READ summary NOTIFY documentChanged)
    Q_PROPERTY(QAbstractItemModel *tableModel READ tableModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *validationModel READ validationModel CONSTANT)
    Q_PROPERTY(QVariantMap validationSummary READ validationSummary NOTIFY validationChanged)

public:
    explicit FileBrowserController(QObject *parent = nullptr);

    bool loading() const;
    bool hasDocument() const;
    QString viewerKind() const;
    QString errorMessage() const;
    QString statusMessage() const;
    QString fileName() const;
    QString filePath() const;
    QString fileType() const;
    QString fileSize() const;
    QString modifiedTime() const;
    QString documentTitle() const;
    QString currentSectionTitle() const;
    QString selectedSection() const;
    QString searchText() const;
    QString statusFilter() const;
    int selectedRow() const;
    int rowCount() const;
    QVariantList navigationItems() const;
    QVariantList columns() const;
    QVariantList detailRows() const;
    QVariantList sourceRows() const;
    QVariantList fieldMappings() const;
    QVariantList diagnostics() const;
    QVariantMap summary() const;
    QAbstractItemModel *tableModel();
    QAbstractItemModel *validationModel();
    QVariantMap validationSummary() const;

    Q_INVOKABLE void openFile(const QUrl &fileUrl);
    Q_INVOKABLE void reload();
    Q_INVOKABLE void closeFile();
    Q_INVOKABLE void setSearchText(const QString &searchText);
    Q_INVOKABLE void setStatusFilter(const QString &statusFilter);
    Q_INVOKABLE void resetFilters();
    Q_INVOKABLE void selectSection(const QString &sectionId);
    Q_INVOKABLE void selectRow(int row);
    Q_INVOKABLE void validateCurrentFile();
    Q_INVOKABLE void setValidationSeverityFilter(const QString &severity);
    Q_INVOKABLE void setValidationTextFilter(const QString &text);
    Q_INVOKABLE bool locateValidationIssue(int row);

signals:
    void loadingChanged();
    void documentChanged();
    void errorMessageChanged();
    void statusMessageChanged();
    void viewChanged();
    void selectionChanged();
    void validationChanged();

public:
    struct BrowserDocument {
        QString viewerKind;
        QString fileType;
        QString title;
        QString defaultSection;
        QVariantList navigationItems;
        QVariantMap summary;
        QVariantList diagnostics;
        QHash<QString, QVariantList> rowsBySection;
        QHash<QString, QVariantList> columnsBySection;
        QHash<QString, QVariantList> fieldMappingsBySection;
        QHash<QString, QString> sectionTitles;
    };

private:
    struct LoadResult {
        QString path;
        QString error;
        QString size;
        QString modifiedTime;
        BrowserDocument document;
    };

    void applyLoadResult(LoadResult result);
    void refreshRows();
    void clearSelection();

    QFutureWatcher<LoadResult> m_loadWatcher;
    BrowserTableModel m_tableModel;
    ValidationIssueModel m_validationIssueModel;
    BrowserDocument m_document;
    QVariantList m_allRows;
    QVariantList m_columns;
    QVariantList m_fieldMappings;
    QVariantList m_detailRows;
    QVariantList m_sourceRows;
    QString m_pendingPath;
    QString m_filePath;
    QString m_fileSize;
    QString m_modifiedTime;
    QString m_requestedKind;
    QString m_errorMessage;
    QString m_statusMessage;
    QString m_selectedSection;
    QString m_searchText;
    QString m_statusFilter;
    int m_selectedRow = -1;
};
