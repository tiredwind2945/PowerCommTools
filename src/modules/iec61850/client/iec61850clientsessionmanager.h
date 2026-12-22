#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>

class Iec61850ClientController;

class Iec61850ClientSessionManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(Iec61850ClientController *activeController READ activeController NOTIFY activeChanged)
    Q_PROPERTY(QVariantMap iedStates READ iedStates NOTIFY sessionsChanged)
    Q_PROPERTY(QVariantList directSessions READ directSessions NOTIFY sessionsChanged)
    Q_PROPERTY(QVariantList logControllers READ logControllers NOTIFY sessionsChanged)
    Q_PROPERTY(int activeSessionIndex READ activeSessionIndex NOTIFY activeChanged)
    Q_PROPERTY(int activeConnectionCount READ activeConnectionCount NOTIFY sessionsChanged)
    Q_PROPERTY(bool modelReplacementAllowed READ modelReplacementAllowed NOTIFY sessionsChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorChanged)

public:
    explicit Iec61850ClientSessionManager(QObject *parent = nullptr);
    Iec61850ClientController *activeController() const { return m_active; }
    QVariantMap iedStates() const;
    QVariantList directSessions() const;
    QVariantList logControllers() const;
    int activeSessionIndex() const;
    int activeConnectionCount() const;
    bool modelReplacementAllowed() const;
    QString errorText() const { return m_errorText; }

    Q_INVOKABLE bool selectIed(int visibleRow);
    Q_INVOKABLE void setIedSearchText(const QString &text);
    Q_INVOKABLE void clearError();
    Q_INVOKABLE bool addDirectSession();
    Q_INVOKABLE bool selectDirectSession(int index);
    Q_INVOKABLE bool removeDirectSession();
    Q_INVOKABLE bool requestClose();

signals:
    void activeChanged();
    void sessionsChanged();
    void errorChanged();

private:
    static constexpr int MaximumConnections = 10;
    Iec61850ClientController *createController();
    bool canSwitch() const;
    void setActive(Iec61850ClientController *controller);
    bool fail(const QString &message);
    void resetOtherSessions(Iec61850ClientController *keeper);

    QVector<Iec61850ClientController *> m_sessions;
    Iec61850ClientController *m_active = nullptr;
    QString m_errorText;
    QString m_iedSearchText;
};
