#pragma once

#include "iec103mapping.h"

#include <QAbstractListModel>
#include <QHash>
#include <QTime>
#include <QVector>

class Iec103ReadModel final : public QAbstractListModel
{
public:
    struct Row {
        int function = 0;
        int information = 0;
        int typeId = 0;
        int cause = 0;
        int measurementIndex = -1;
        QString value;
        QString quality;
        QTime deviceTime;
        QTime receivedTime;
        QString frameReference;
    };

    explicit Iec103ReadModel(bool history = false);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    void store(Row row);
    void setMapping(const QHash<int, Iec103Mapping::Record> &mapping);
    void clear();

private:
    enum Role {
        Function = Qt::UserRole + 1, Information, TypeId, Cause, MeasurementIndex,
        Value, Quality, DeviceTime, ReceivedTime, PointName, EngineeringValue, FrameReference
    };
    const bool m_history;
    QVector<Row> m_rows;
    QHash<int, int> m_byAddress;
    QHash<int, Iec103Mapping::Record> m_mapping;
};
