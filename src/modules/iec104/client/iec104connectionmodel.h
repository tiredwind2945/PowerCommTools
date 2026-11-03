#pragma once

#include "iec104connectiondraftmodel.h"
#include <QAbstractListModel>

// Owns persistent client sessions; selecting a row changes presentation only.
class Iec104ConnectionModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(Iec104ClientController *activeController READ activeController NOTIFY activeChanged)
    Q_PROPERTY(int activeIndex READ activeIndex NOTIFY activeChanged)
    Q_PROPERTY(QString activeName READ activeName NOTIFY activeChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorChanged)
    Q_PROPERTY(Iec104ConnectionDraftModel *drafts READ drafts CONSTANT)
    Q_PROPERTY(QVariantList logControllers READ logControllers NOTIFY countChanged)
public:
    enum Role { NameRole = Qt::UserRole + 1, AddressRole, PortRole, CommonAddressRole,
                StateRole, ConnectedRole, PointTableRole, ImportingRole, ErrorRole };
    explicit Iec104ConnectionModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const { return m_connections.size(); }
    int activeIndex() const { return m_activeIndex; }
    QString activeName() const;
    Iec104ClientController *activeController() const;
    QString errorText() const { return m_error; }
    Iec104ConnectionDraftModel *drafts() { return &m_drafts; }
    QVariantList logControllers() const;
    Q_INVOKABLE bool selectConnection(int row);
    Q_INVOKABLE bool addConnection(const QString &name, const QString &address, int port, int commonAddress);
    Q_INVOKABLE bool renameConnection(int row, const QString &name);
    Q_INVOKABLE bool configureConnection(int row, const QString &name, const QString &address, int port);
    Q_INVOKABLE bool removeConnection(int row);
    Q_INVOKABLE bool beginImport(const QList<QUrl> &files, const QString &encoding);
    Q_INVOKABLE bool commitImport();
signals:
    void activeChanged();
    void countChanged();
    void errorChanged();
private:
    struct Connection { QString id; QString name; Iec104ClientController *controller; };
    void append(const QString &id, const QString &name, Iec104ClientController *controller);
    bool persist();
    bool fail(const QString &error);
    QString validate(const QString &name, const QString &address, int port, int ca) const;
    QList<Connection> m_connections;
    int m_activeIndex = 0;
    QString m_error;
    Iec104ConnectionDraftModel m_drafts;
};
