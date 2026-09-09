#pragma once

#include <QAbstractListModel>
#include <QDateTime>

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
