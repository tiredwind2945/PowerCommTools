#pragma once

#include <QAbstractListModel>
#include <QVariant>
#include <powercomm/data/model/scdmodel.h>

class SclComparisonModel final : public QAbstractListModel
{
public:
    struct Row {
        QString category;
        QString status;
        QString identity;
        QString oldValue;
        QString newValue;
        QString oldPath;
        QString newPath;
    };
    using Communications = QHash<QString, QVariantList>;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    void setRows(QVector<Row> rows);
    static QVector<Row> compare(const PowerComm::Data::SclModel &oldModel,
                                const Communications &oldCommunication,
                                const PowerComm::Data::SclModel &newModel,
                                const Communications &newCommunication);

private:
    QVector<Row> m_rows;
};
