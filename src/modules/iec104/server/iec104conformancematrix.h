#pragma once

#include <powercomm/iec104/iec104types.h>
#include <QDateTime>
#include <QObject>
#include <QTimer>
#include <QUrl>
#include <QVariantList>

// Product-side test bookkeeping. Protocol interpretation remains in PowerCommCore.
class Iec104ConformanceMatrix final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList cases READ cases NOTIFY casesChanged)
    Q_PROPERTY(QVariantMap currentCase READ currentCase NOTIFY casesChanged)
    Q_PROPERTY(QString exportMessage READ exportMessage NOTIFY exportMessageChanged)
public:
    static constexpr int LinkBeforeStart = -1;
    static constexpr int LinkReconnect = -2;
    explicit Iec104ConformanceMatrix(QObject *parent = nullptr);

    QVariantList cases() const;
    QVariantMap currentCase() const;
    QString exportMessage() const { return m_exportMessage; }
    Q_INVOKABLE QVariantMap caseFor(int typeId) const;
    Q_INVOKABLE bool beginCase(int typeId, const QVariantMap &configuration);
    Q_INVOKABLE void finishCase();
    Q_INVOKABLE bool exportEvidence(const QUrl &directoryUrl);

    void observeFrame(quint64 sessionId, const QString &endpoint, const QByteArray &raw, bool sent);
    void observeSession(quint64 sessionId, bool active);
    void observeSessionClosed(quint64 sessionId, bool listenerRunning);
    bool markLinkFaultRequested(quint64 sessionId, int timeoutMs);
    void observeSubmission(int typeId, int ioa, bool success, const QString &reason);
    void observeCommandReceived(const PowerComm::Iec104::ServerCommand &command);
    void observeCommandCompleted(const PowerComm::Iec104::ServerCommandResult &result);
    void observeCommandApplied(const PowerComm::Iec104::ServerCommandResult &result);
    void observeInterrogation(const PowerComm::Iec104::ServerInterrogationEvent &event);

signals:
    void casesChanged();
    void exportMessageChanged();

private:
    struct Case {
        int typeId = 0;
        QString caseId;
        QString code;
        QString group;
        QString precondition;
        QString stimulus;
        QString rule;
        QString status = QStringLiteral("not_run");
        QString reason;
        bool automatic = false;
    };
    QVariantMap caseMap(const Case &entry) const;
    int caseIndex(int typeId) const;
    void setStatus(const QString &status, const QString &reason);
    void addEvent(const QString &kind, const QVariantMap &details);
    bool matchingCommand(quint8 typeId, quint32 ioa, quint64 sessionId) const;
    void setExportMessage(const QString &message);

    QList<Case> m_cases;
    int m_currentIndex = -1;
    bool m_caseFinished = false;
    QVariantMap m_configuration;
    QDateTime m_startedUtc;
    QDateTime m_finishedUtc;
    quint64 m_sessionId = 0;
    bool m_linkFaultRequested = false;
    bool m_linkDisconnected = false;
    QTimer m_linkTimer;
    bool m_selectConfirmed = false;
    bool m_executeConfirmed = false;
    bool m_commandReceived = false;
    bool m_selectReceived = false;
    bool m_executeReceived = false;
    quint64 m_interrogationRequestId = 0;
    QVariantList m_events;
    QVariantList m_frames;
    quint64 m_omittedFrames = 0;
    quint64 m_omittedEvents = 0;
    QString m_exportMessage;
};
