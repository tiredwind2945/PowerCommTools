#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QHash>
#include <QSet>
#include <QSortFilterProxyModel>
#include <QStringList>
#include <array>
#include <powercomm/iec104/iec104server.h>

struct Iec104ServerPoint
{
    int ioa = 0;
    int type = 1;
    /// 原始点表点号；-1 表示来源只提供绝对 IOA。
    int pointNo = -1;
    QString name;
    double value = 0;
    QString unit;
    quint8 quality = 0;
    bool selected = false;
    bool imported = false;
    bool pending = true;
    QDateTime submittedAt;
};

class Iec104ServerPointModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Role { IoaRole = Qt::UserRole + 1, IoaTextRole, PointNoRole, TypeRole, NameRole, ValueRole,
                UnitRole, QualityRole, SelectedRole, PendingRole, TimeRole,
                QualityTextRole, QualityGoodRole,
                /// 遥信/遥控行的原始布尔值（其余类型无布尔语义，恒为 false），
                /// 供赋值弹窗不依赖显示文本取默认点值。
                ValueOnRole, ImportedRole };
    explicit Iec104ServerPointModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    const Iec104ServerPoint *point(int ioa) const;
    bool upsert(const Iec104ServerPoint &point);
    bool remove(int ioa);
    void clear();
    QList<int> ioas() const;
    bool select(int ioa, bool selected);
    int selectMany(const QList<int> &ioas, bool selected);
    int selectedCount() const { return m_selectedCount; }
    QList<int> selectedIoas() const;
    void markSubmitted(int ioa);
    QList<Iec104ServerPoint> snapshot() const { return m_points; }
    void applySimulationValues(const QHash<int, double> &values);
    void markSubmitted(const QSet<int> &ioas);
    /// 四遥类型显示文本：表格过滤与页面复制文本共用同一份映射。
    static QString pointTypeText(int type);
    /// 单一类别的点数（type 1..5）：数据区页签据此置灰。
    int typeCount(int type) const
    {
        return type >= 1 && type < int(m_countByType.size()) ? m_countByType[type] : 0;
    }
    static constexpr int MaximumPoints = PowerComm::Iec104::Iec104Server::MaximumPointCount;
private:
    void changeTypeCount(int type, int delta);
    void notifyRows(QList<int> rows, const QList<int> &roles);
    QList<Iec104ServerPoint> m_points;
    QHash<int, int> m_rows;
    int m_selectedCount = 0;
    /// 各类别的点数（下标 1..5），与点集合同步维护。
    std::array<int, 6> m_countByType = {};
};

class Iec104ServerPointFilter : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit Iec104ServerPointFilter(QObject *parent = nullptr);
    void setType(int type);
    void setColumnFilter(int column, const QString &text);
    QString columnFilter(int column) const { return m_columnFilters.value(column); }
protected:
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override;
private:
    int m_type = 0;
    QStringList m_columnFilters = QStringList(9);
};

class Iec104ServerFeedbackFilter : public QSortFilterProxyModel
{
public:
    explicit Iec104ServerFeedbackFilter(QObject *parent = nullptr);
    void setCriteria(int pointType, const QString &text);
protected:
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override;
private:
    int m_type = 0;
    QString m_text;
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
