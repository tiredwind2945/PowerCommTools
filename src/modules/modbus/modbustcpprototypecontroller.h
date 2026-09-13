#pragma once

#include "communicationlogcontroller.h"

#include <QObject>
#include <QTimer>
#include <QVariantList>

class ModbusTcpPrototypeController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool connected READ connected NOTIFY stateChanged)
    Q_PROPERTY(bool sending READ sending NOTIFY stateChanged)
    Q_PROPERTY(bool prototypeMode READ prototypeMode CONSTANT)
    Q_PROPERTY(QString host READ host WRITE setHost NOTIFY configurationChanged)
    Q_PROPERTY(int port READ port WRITE setPort NOTIFY configurationChanged)
    Q_PROPERTY(int unitId READ unitId WRITE setUnitId NOTIFY configurationChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY stateChanged)
    Q_PROPERTY(QVariantList requests READ requests NOTIFY requestsChanged)
    Q_PROPERTY(QVariantMap selectedRequest READ selectedRequest NOTIFY selectionChanged)
    Q_PROPERTY(QVariantList responseRows READ responseRows NOTIFY selectionChanged)
    Q_PROPERTY(QVariantMap transactionDetail READ transactionDetail NOTIFY transactionChanged)
    Q_PROPERTY(int requestCount READ requestCount NOTIFY statisticsChanged)
    Q_PROPERTY(int exceptionCount READ exceptionCount NOTIFY statisticsChanged)
    Q_PROPERTY(CommunicationLogController *logController READ logController CONSTANT)

public:
    explicit ModbusTcpPrototypeController(QObject *parent = nullptr);

    bool connected() const { return m_connected; }
    bool sending() const { return m_sending; }
    bool prototypeMode() const { return true; }
    QString host() const { return m_host; }
    int port() const { return m_port; }
    int unitId() const { return m_unitId; }
    QString statusText() const { return m_statusText; }
    QVariantList requests() const { return m_requests; }
    QVariantMap selectedRequest() const;
    QVariantList responseRows() const;
    QVariantMap transactionDetail() const { return m_transactionDetail; }
    int requestCount() const { return m_requestCount; }
    int exceptionCount() const { return m_exceptionCount; }
    CommunicationLogController *logController() { return &m_log; }

    void setHost(const QString &host);
    void setPort(int port);
    void setUnitId(int unitId);

    Q_INVOKABLE void selectRequestByName(const QString &name);
    Q_INVOKABLE void toggleConnection();
    Q_INVOKABLE void sendRequest();
    Q_INVOKABLE void addRequest();
    Q_INVOKABLE void deleteSelectedRequest();
    Q_INVOKABLE void saveConfiguration();
    Q_INVOKABLE void saveSelectedRequest(const QString &functionCode,
                                         const QString &logicalAddress,
                                         int quantity);
    static int protocolOffset(const QString &functionCode, int logicalAddress);

signals:
    void stateChanged();
    void configurationChanged();
    void requestsChanged();
    void selectionChanged();
    void transactionChanged();
    void statisticsChanged();

private:
    void updateTransaction(bool hasResponse);
    void appendConnectionEvent(const QString &summary,
                               const QString &severity = QStringLiteral("info"));
    void appendExchange(const QVariantMap &request);
    bool m_connected = false;
    bool m_sending = false;
    QString m_host = QStringLiteral("192.168.1.50");
    int m_port = 502;
    int m_unitId = 1;
    int m_selectedRequestIndex = 0;
    int m_exchangeSequence = 1;
    int m_newRequestSequence = 1;
    int m_requestCount = 0;
    int m_exceptionCount = 0;
    quint16 m_transactionId = 0x1A3B;
    qint64 m_mockTimeOffsetMs = 0;
    QString m_statusText;
    QVariantList m_requests;
    QVariantMap m_transactionDetail;
    CommunicationLogController m_log;
    QTimer m_responseTimer;
};
