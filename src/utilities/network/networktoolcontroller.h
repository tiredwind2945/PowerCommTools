#pragma once

#include <QObject>
#include <QProcess>
#include <QTcpSocket>
#include <QTimer>
#include <QElapsedTimer>
#include <QStringList>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class NetworkToolController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool tcpRunning READ tcpRunning NOTIFY tcpChanged)
    Q_PROPERTY(QString tcpResult READ tcpResult NOTIFY tcpChanged)

    Q_PROPERTY(bool pingRunning READ pingRunning NOTIFY pingRunningChanged)
    Q_PROPERTY(QString pingOutput READ pingOutput NOTIFY pingOutputChanged)
    Q_PROPERTY(QStringList interfaceChoices READ interfaceChoices
                   NOTIFY networkInformationChanged)
    Q_PROPERTY(QVariantList adapterRows READ adapterRows NOTIFY networkInformationChanged)
    Q_PROPERTY(QVariantList routeRows READ routeRows NOTIFY networkInformationChanged)
    Q_PROPERTY(QVariantList pingHistory READ pingHistory NOTIFY pingHistoryChanged)
    Q_PROPERTY(QString localAddress READ localAddress NOTIFY networkInformationChanged)
    Q_PROPERTY(QString systemDescription READ systemDescription CONSTANT)
    Q_PROPERTY(QString lastRefreshTime READ lastRefreshTime
                   NOTIFY networkInformationChanged)

public:
    bool tcpRunning() const { return m_tcpRunning; }
    QString tcpResult() const { return m_tcpResult; }
    Q_INVOKABLE void startTcp(const QString &target, int port, int timeoutMs);
    Q_INVOKABLE void stopTcp();
    explicit NetworkToolController(QObject *parent = nullptr);
    ~NetworkToolController() override;

    bool pingRunning() const;
    QString pingOutput() const;
    QStringList interfaceChoices() const;
    QVariantList adapterRows() const;
    QVariantList routeRows() const;
    QVariantList pingHistory() const;
    QString localAddress() const;
    QString systemDescription() const;
    QString lastRefreshTime() const;

    Q_INVOKABLE void startPing(const QString &target, int packetCount, int timeoutMs,
                               bool continuous, int interfaceChoiceIndex);
    Q_INVOKABLE void stopPing();
    Q_INVOKABLE void clearPingOutput();
    Q_INVOKABLE void clearPingHistory();
    Q_INVOKABLE bool savePingOutput(const QUrl &fileUrl);
    Q_INVOKABLE void refreshNetworkInformation();

signals:
    void tcpChanged();
    void pingRunningChanged();
    void pingOutputChanged();
    void pingHistoryChanged();
    void networkInformationChanged();

private:
    struct InterfaceEntry
    {
        QString name;
        QString address;
        QString netmask;
        int index = 0;
        bool enabled = false;
        bool running = false;
    };

    void appendPingOutput(const QString &text);
    void setPingRunning(bool running);
    void finishPing(int exitCode, QProcess::ExitStatus exitStatus);
    void addHistoryEntry(bool successful, int exitCode);
    void refreshRoutes();
    QString sourceForChoice(int choiceIndex) const;

    QProcess m_pingProcess;
    QTimer m_stopTimer;
    QTcpSocket m_tcpSocket;
    QTimer m_tcpTimer;
    QElapsedTimer m_tcpElapsed;
    bool m_tcpRunning = false;
    QString m_tcpResult;
    void finishTcp(const QString &result);
    bool m_pingRunning = false;
    bool m_stopRequested = false;
    QString m_pingOutput;
    QString m_currentTarget;
    int m_currentPacketCount = 4;
    bool m_continuous = false;
    QVariantList m_adapterRows;
    QVariantList m_routeRows;
    QVariantList m_pingHistory;
    QStringList m_interfaceChoices;
    QList<InterfaceEntry> m_interfaces;
    QString m_localAddress;
    QString m_lastRefreshTime;
};
