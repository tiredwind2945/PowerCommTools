#pragma once

#include "iec104servercontroller.h"
#include <QAbstractListModel>

// 每个模拟站独占控制器。切换当前站只改变工作区绑定，不改变后台监听状态。
class Iec104ServerInstanceModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(Iec104ServerController *activeController READ activeController NOTIFY activeChanged)
    Q_PROPERTY(int activeIndex READ activeIndex NOTIFY activeChanged)
    Q_PROPERTY(QString activeName READ activeName NOTIFY activeChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int maximumCount READ maximumCount CONSTANT)
    Q_PROPERTY(QVariantList logControllers READ logControllers NOTIFY countChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorChanged)
public:
    explicit Iec104ServerInstanceModel(QObject *parent = nullptr);
    enum Role { NameRole = Qt::UserRole + 1, PortRole, CommonAddressRole, StateRole,
                RunningRole, BusyRole, ClientCountRole, PointTableRole, ImportingRole,
                ImportMessageRole, ErrorRole, SimulationRole };
    int rowCount(const QModelIndex &parent = {}) const override;
    QHash<int, QByteArray> roleNames() const override;
    QVariant data(const QModelIndex &index, int role) const override;
    int count() const { return m_instances.size(); }
    int maximumCount() const { return 8; }
    int activeIndex() const { return m_activeIndex; }
    Iec104ServerController *activeController() const;
    QString activeName() const;
    QVariantList logControllers() const;
    QString errorText() const { return m_error; }
    Q_INVOKABLE QString suggestedName() const;
    Q_INVOKABLE int suggestedPort() const;
    Q_INVOKABLE bool selectInstance(int row);
    Q_INVOKABLE bool addInstance(const QString &name, int port, int maximumClients = 5);
    Q_INVOKABLE bool copyInstance(int row, const QString &name, int port);
    Q_INVOKABLE bool configureInstance(int row, const QString &name, int port, int maximumClients);
    Q_INVOKABLE bool removeInstance(int row);
signals:
    void countChanged();
    void activeChanged();
    void errorChanged();
private:
    struct Instance {
        QString id;
        QString name;
        Iec104ServerController *controller;
    };
    bool validRow(int row) const { return row >= 0 && row < count(); }
    bool setError(const QString &message);
    QString portError(int port, const Iec104ServerController *except = nullptr) const;
    bool validate(const QString &name, int port, int maximumClients, int except = -1);
    bool create(const QString &name, int port, int maximumClients, Iec104ServerController *source);
    void append(const Instance &instance);
    bool saveList(const QList<Instance> &instances, int activeIndex);
    QList<Instance> m_instances;
    int m_activeIndex = 0;
    QString m_error;
};
