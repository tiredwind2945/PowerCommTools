#pragma once

#include "iec104clientcontroller.h"
#include <QAbstractListModel>

// Only draft metadata is exposed to QML; parsed points stay in each controller's model.
class Iec104ConnectionDraftModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY statusChanged)
    Q_PROPERTY(int readyCount READ readyCount NOTIFY statusChanged)
public:
    enum Role { NameRole = Qt::UserRole + 1, AddressRole, PortRole, CommonAddressRole,
                FileNameRole, StatusRole, ReadyRole };
    struct Draft {
        QString name;
        QString address;
        QString port = QStringLiteral("2404");
        QString commonAddress = QStringLiteral("1");
        QUrl file;
        Iec104ClientController *controller = nullptr;
        bool finished = false;
        bool ready = false;
    };
    explicit Iec104ConnectionDraftModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    bool busy() const;
    int readyCount() const;
    void start(const QList<QUrl> &files, const QString &encoding);
    Q_INVOKABLE void clear();
    Q_INVOKABLE void update(int row, const QString &field, const QString &value);
    Q_INVOKABLE void remove(int row);
    const QList<Draft> &drafts() const { return m_drafts; }
    // Adopted controllers are reparented before clear(), so their data survives.
signals:
    void statusChanged();
private:
    void importNext();
    QList<Draft> m_drafts;
    QString m_encoding;
};
