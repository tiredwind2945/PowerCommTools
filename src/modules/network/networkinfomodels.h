#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QVector>

struct NetworkAdapterInfo
{
    QString id;
    QString systemName;
    QString name;
    QString description;
    bool enabled = false;
    bool connected = false;
    QString ipv4Address;
    QString subnetMask;
    QString gateway;
    QString macAddress;
    QStringList dnsServers;
    qint64 linkSpeed = -1;
    int interfaceIndex = 0;
    bool dhcpKnown = false;
    bool dhcpEnabled = false;
    int metric = 0;
};

struct NetworkRouteInfo
{
    QString destination;
    int prefixLength = 0;
    QString subnetMask;
    QString gateway;
    QString interfaceId;
    QString interfaceName;
    QString sourceAddress;
    int interfaceIndex = 0;
    int metric = 0;
    QString type;
};

struct NetworkEventInfo
{
    QDateTime time;
    QString level;
    QString interfaceName;
    QString message;
};

class NetworkAdapterModel final : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        NameRole,
        DescriptionRole,
        EnabledRole,
        ConnectedRole,
        StateTextRole,
        Ipv4AddressRole,
        SubnetMaskRole,
        GatewayRole,
        MacAddressRole,
        PrimaryDnsRole,
        SecondaryDnsRole,
        LinkSpeedRole,
        InterfaceIndexRole,
        DhcpTextRole,
        MetricRole,
        TestableRole
    };
    Q_ENUM(Role)

    explicit NetworkAdapterModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    void setRows(QVector<NetworkAdapterInfo> rows);
    const QVector<NetworkAdapterInfo> &rows() const;
    const NetworkAdapterInfo *find(const QString &id) const;
    void refreshTranslations();

private:
    QVector<NetworkAdapterInfo> m_rows;
};

class RouteTableModel final : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role {
        DestinationRole = Qt::UserRole + 1,
        PrefixLengthRole,
        SubnetMaskRole,
        GatewayRole,
        InterfaceIdRole,
        InterfaceNameRole,
        SourceAddressRole,
        MetricRole,
        TypeRole,
        CidrRole
    };
    Q_ENUM(Role)

    explicit RouteTableModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    void setRows(QVector<NetworkRouteInfo> rows);
    void setFilter(const QString &interfaceId, const QString &searchText);
    const QVector<NetworkRouteInfo> &allRows() const;
    void refreshTranslations();

private:
    void rebuildVisibleRows();
    QVector<NetworkRouteInfo> m_allRows;
    QVector<NetworkRouteInfo> m_visibleRows;
    QString m_interfaceFilter;
    QString m_searchText;
};

class NetworkEventModel final : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        TimeRole = Qt::UserRole + 1,
        LevelRole,
        InterfaceNameRole,
        MessageRole
    };
    Q_ENUM(Role)

    explicit NetworkEventModel(QObject *parent = nullptr);
    int count() const { return m_rows.size(); }
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    void append(const NetworkEventInfo &event);
    Q_INVOKABLE void clear();

signals:
    void countChanged();

private:
    QVector<NetworkEventInfo> m_rows;
};
