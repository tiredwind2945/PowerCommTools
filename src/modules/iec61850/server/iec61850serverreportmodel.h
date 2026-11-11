#pragma once

#include <QAbstractListModel>
#include <QMap>
#include <powercomm/iec61850/iec61850server.h>

// 仅保存 Core 在当前会话中观察到的 RCB 状态，不从 SCL 定义推断运行状态。
class Iec61850ServerReportModel : public QAbstractListModel
{
    Q_OBJECT
public:
    explicit Iec61850ServerReportModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setIedName(const QString &iedName);
    void addAssociation(const PowerComm::Iec61850::AssociationInfo &association);
    void removeAssociation(quint64 associationId);
    void updateReport(const PowerComm::Iec61850::ReportControlState &state);
    void clear();

private:
    struct Association {
        PowerComm::Iec61850::AssociationInfo info;
        QMap<QString, PowerComm::Iec61850::ReportControlState> reports;
    };
    struct Row {
        PowerComm::Iec61850::AssociationInfo association;
        QString reference;
        bool known = false;
        bool enabled = false;
        QDateTime changedAt;
    };
    void rebuild();

    QString m_iedName;
    QMap<quint64, Association> m_associations;
    QVector<Row> m_rows;
};
