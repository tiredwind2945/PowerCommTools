#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QHash>
#include <QSortFilterProxyModel>
#include <QStringList>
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
                ValueOnRole };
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
    /// 四遥类型显示文本：表格过滤与页面复制文本共用同一份映射。
    static QString pointTypeText(int type);
    static constexpr int MaximumPoints = PowerComm::Iec104::Iec104Server::MaximumPointCount;
private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    QList<Iec104ServerPoint> m_points;
    QHash<int, int> m_rows;
    int m_selectedCount = 0;
};

class Iec104ServerPointFilter : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit Iec104ServerPointFilter(QObject *parent = nullptr);
    void setType(int type);
    void setColumnFilter(int column, const QString &text);
protected:
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override;
private:
    int m_type = 0;
    QStringList m_columnFilters = QStringList(9);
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
