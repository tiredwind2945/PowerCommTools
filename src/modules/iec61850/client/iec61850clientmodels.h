#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QSortFilterProxyModel>

struct Iec61850ClientReportRow
{
    QString domain;
    QString reference;
    QString displayReference;
    QString kind;
    QString dataset;
    QString triggerOptions;
    QString reportId;
    bool reservationSupported = false;
    bool enabled = false;
    QDateTime updatedAt;
};

class Iec61850ClientReportModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role {
        ReferenceRole = Qt::UserRole + 1,
        KindRole,
        DatasetRole,
        TriggerRole,
        StateRole,
        EnabledRole,
        UpdatedRole
    };

    explicit Iec61850ClientReportModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    void setRows(QVector<Iec61850ClientReportRow> rows);
    const Iec61850ClientReportRow *row(int index) const;
    void setEnabled(const QString &domain, const QString &reference, bool enabled);
    void clearEnabled();
    void markUpdated(const QString &reportId, const QDateTime &updatedAt);
    void refreshTranslations();

private:
    QVector<Iec61850ClientReportRow> m_rows;
};

/// 报告控制块的关键字过滤：只在展示层收敛列表，不影响订阅与 GI 的目标解析。
class Iec61850ClientReportFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit Iec61850ClientReportFilterModel(QObject *parent = nullptr);
    void setSearchText(const QString &text);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    QString m_searchText;
};
