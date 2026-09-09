#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QHash>
#include <QSortFilterProxyModel>
#include <QStringList>
#include <QVariantMap>
#include <powercomm/iec104/iec104server.h>

struct Iec104ServerPoint
{
    int ioa = 0;
    int type = 1;
    QString name;
    double value = 0;
    QString unit;
    quint8 quality = 0;
    bool selected = false;
    bool pending = true;
    QDateTime submittedAt;
};

class Iec104ServerPointModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role { IoaRole = Qt::UserRole + 1, TypeRole, NameRole, ValueRole,
                UnitRole, QualityRole, SelectedRole, PendingRole, TimeRole };
    explicit Iec104ServerPointModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    const Iec104ServerPoint *point(int ioa) const;
    bool upsert(const Iec104ServerPoint &point);
    void select(int ioa, bool selected);
    QList<int> selectedIoas() const;
    void markSubmitted(int ioa);
    QVariantMap pointMap(int ioa) const;
    static constexpr int MaximumPoints = PowerComm::Iec104::Iec104Server::MaximumPointCount;
private:
    QList<Iec104ServerPoint> m_points;
    QHash<int, int> m_rows;
};

struct Iec104ServerControl
{
    int ioa = 0;
    int type = 3;
    QString name;
    int feedbackIoa = 0;
};

class Iec104ServerControlModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role { IoaRole = Qt::UserRole + 1, TypeRole, NameRole, FeedbackIoaRole, MappedRole };
    explicit Iec104ServerControlModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    const Iec104ServerControl *control(int ioa, int type) const;
    bool upsert(const Iec104ServerControl &control);
    QList<QPair<int, int>> invalidateFeedback(int feedbackIoa, int actualPointType);
    QVariantMap controlMapAt(int row) const;
    int unmappedCount() const;
    static constexpr int MaximumControls = 10000;
private:
    QList<Iec104ServerControl> m_controls;
    QHash<quint64, int> m_rows;
};

class Iec104ServerPointFilter : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit Iec104ServerPointFilter(QObject *parent = nullptr);
    void setSearch(const QString &search);
    void setType(int type);
    void setColumnFilter(int column, const QString &text);
protected:
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override;
private:
    QString m_search;
    int m_type = 0;
    QStringList m_columnFilters = QStringList(7);
};

class Iec104ServerSessionModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role { SessionKeyRole = Qt::UserRole + 1, EndpointRole, ActiveRole };
    explicit Iec104ServerSessionModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    void add(quint64 id, const QString &endpoint);
    void remove(quint64 id);
    void setActive(quint64 id, bool active);
    void clear();
    int activeCount() const;
    bool isActive(quint64 id) const;
    QVariantList targets() const;
private:
    struct Session { quint64 id; QString endpoint; bool active = false; };
    QList<Session> m_sessions;
};
