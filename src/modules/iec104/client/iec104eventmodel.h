#pragma once

#include <powercomm/iec104/iec104types.h>

#include <QAbstractListModel>
#include <QDateTime>
#include <QHash>
#include <QQueue>
#include <QSortFilterProxyModel>
#include <QVector>

// 一条记录对应一个已接收的遥信样本；接收顺序与装置事件时标分开保存。
class Iec104EventModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role {
        SequenceRole = Qt::UserRole + 1,
        SessionRole,
        CommonAddressRole,
        IoaRole,
        IoaTextRole,
        NameRole,
        PreviousValueRole,
        ValueRole,
        QualityRole,
        TypeRole,
        CauseRole,
        CauseTextRole,
        DeviceTimeRole,
        ReceivedTimeRole
    };

    struct Status {
        bool valid = false;
        bool doublePoint = false;
        quint8 value = 0;
    };

    struct Entry {
        quint64 sequence = 0;
        quint64 session = 0;
        quint16 commonAddress = 0;
        quint32 ioa = 0;
        QString name;
        quint8 typeId = 0;
        quint8 cause = 0;
        quint8 quality = 0;
        Status previous;
        Status current;
        PowerComm::Iec104::Timestamp deviceTime;
        QDateTime receivedAtUtc;
    };

    explicit Iec104EventModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool appendSample(const PowerComm::Iec104::PointSample &sample, quint64 session,
                      const QString &name, const QDateTime &receivedAtUtc);
    void clear();
    quint64 droppedCount() const { return m_droppedCount; }
    QVector<Entry> snapshot() const { return m_rows; }
    /// 在后台线程写入已冻结的快照；空字符串表示保存成功。
    static QString writeCsv(const QVector<Entry> &rows, const QString &path);

private:
    static constexpr int MaximumRows = 10000;
    static constexpr int TrimRows = 1000;
    static constexpr int MaximumBaselines = 50000;

    static QString statusText(const Status &status);
    static QString deviceTimeText(const PowerComm::Iec104::Timestamp &timestamp);

    QVector<Entry> m_rows;
    QHash<quint64, Status> m_baselines;
    QQueue<quint64> m_baselineOrder;
    quint64 m_session = 0;
    bool m_hasSession = false;
    quint64 m_nextSequence = 1;
    quint64 m_droppedCount = 0;
};

class Iec104EventFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    explicit Iec104EventFilterModel(QObject *parent = nullptr);
    void setSpontaneousOnly(bool enabled);
    void setSearchText(const QString &text);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    bool m_spontaneousOnly = false;
    QString m_searchText;
};
