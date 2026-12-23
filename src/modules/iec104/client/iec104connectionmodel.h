#pragma once

#include "iec104clientcontroller.h"
#include <QAbstractListModel>

// Owns persistent client sessions; selecting a row changes presentation only.
class Iec104ConnectionModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(Iec104ClientController *activeController READ activeController NOTIFY activeChanged)
    Q_PROPERTY(int activeIndex READ activeIndex NOTIFY activeChanged)
    Q_PROPERTY(QString activeName READ activeName NOTIFY activeChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int maximumCount READ maximumCount CONSTANT)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorChanged)
    Q_PROPERTY(QVariantList logControllers READ logControllers NOTIFY countChanged)
public:
    enum Role { NameRole = Qt::UserRole + 1, AddressRole, PortRole, CommonAddressRole,
                StateRole, ConnectedRole, PointTableRole, ImportingRole, ErrorRole,
                // 点表导入/自动恢复结果：非激活连接也要能看到失败原因。
                ImportMessageRole };
    explicit Iec104ConnectionModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const { return m_connections.size(); }
    /// 允许保存的连接数上限；界面据此禁用“新建连接”，不再各自硬编码。
    int maximumCount() const;
    int activeIndex() const { return m_activeIndex; }
    QString activeName() const;
    Iec104ClientController *activeController() const;
    QString errorText() const { return m_error; }
    QVariantList logControllers() const;
    Q_INVOKABLE bool initializeFirstConnection();
    Q_INVOKABLE bool selectConnection(int row);
    Q_INVOKABLE bool addConnection(const QString &name, const QString &address, int port, int commonAddress);
    Q_INVOKABLE bool renameConnection(int row, const QString &name);
    Q_INVOKABLE bool configureConnection(int row, const QString &name, const QString &address, int port);
    Q_INVOKABLE bool removeConnection(int row);
    /// 新建连接的默认名称：取最小的未使用序号，避免删除后再次新建时重名。
    Q_INVOKABLE QString suggestedName() const;
signals:
    void activeChanged();
    void countChanged();
    void errorChanged();
private:
    struct Connection { QString id; QString name; Iec104ClientController *controller; };
    void append(const QString &id, const QString &name, Iec104ClientController *controller);
    bool persist();
    bool fail(const QString &error);
    QString endpointConflict(const QString &address, int port, int ca,
                             const Iec104ClientController *except = nullptr) const;
    QString validateName(const QString &name, int ignoreRow) const;
    QString validate(const QString &name, const QString &address, int port, int ca,
                     int ignoreRow = -1) const;
    QList<Connection> m_connections;
    int m_activeIndex = 0;
    QString m_error;
};
