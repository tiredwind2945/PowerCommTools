#pragma once

#include "communicationlogcontroller.h"
#include "modbusrtuserialadapter.h"

#include <QObject>
#include <QTimer>
#include <QVariantList>

class ModbusRtuPrototypeController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool connected READ connected NOTIFY stateChanged)
    Q_PROPERTY(bool sending READ sending NOTIFY stateChanged)
    Q_PROPERTY(int selectedRequestIndex READ selectedRequestIndex NOTIFY selectionChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY stateChanged)
    Q_PROPERTY(QVariantList requests READ requests NOTIFY requestsChanged)
    Q_PROPERTY(QVariantMap selectedRequest READ selectedRequest NOTIFY selectionChanged)
    Q_PROPERTY(QVariantList responseRows READ responseRows NOTIFY selectionChanged)
    Q_PROPERTY(QStringList availablePorts READ availablePorts NOTIFY portsChanged)
    Q_PROPERTY(QString portName READ portName WRITE setPortName NOTIFY configurationChanged)
    Q_PROPERTY(int baudRate READ baudRate WRITE setBaudRate NOTIFY configurationChanged)
    Q_PROPERTY(QString frameFormat READ frameFormat WRITE setFrameFormat NOTIFY configurationChanged)
    Q_PROPERTY(QString lastReceivedHex READ lastReceivedHex NOTIFY transportDataChanged)
    Q_PROPERTY(int sentFrameCount READ sentFrameCount NOTIFY transportDataChanged)
    Q_PROPERTY(int receivedFrameCount READ receivedFrameCount NOTIFY transportDataChanged)
    Q_PROPERTY(CommunicationLogController *logController READ logController CONSTANT)

public:
    explicit ModbusRtuPrototypeController(QObject *parent = nullptr);

    bool connected() const { return m_connected; }
    bool sending() const { return m_sending; }
    int selectedRequestIndex() const { return m_selectedRequestIndex; }
    QString statusText() const { return m_statusText; }
    QVariantList requests() const { return m_requests; }
    QVariantMap selectedRequest() const;
    QVariantList responseRows() const;
    QStringList availablePorts() const { return m_serial.availablePorts(); }
    QString portName() const { return m_serial.portName(); }
    int baudRate() const { return m_serial.baudRate(); }
    QString frameFormat() const { return m_serial.frameFormat(); }
    QString lastReceivedHex() const { return m_lastReceivedHex; }
    int sentFrameCount() const { return m_sentFrameCount; }
    int receivedFrameCount() const { return m_receivedFrameCount; }
    CommunicationLogController *logController() { return &m_log; }

    Q_INVOKABLE void selectRequestByName(const QString &name);
    Q_INVOKABLE void toggleConnection();
    Q_INVOKABLE void sendRequest();
    Q_INVOKABLE void refreshPorts();
    Q_INVOKABLE void setPortName(const QString &name);
    Q_INVOKABLE void setBaudRate(int rate);
    Q_INVOKABLE void setFrameFormat(const QString &format);
    Q_INVOKABLE void addRequest();
    Q_INVOKABLE void deleteSelectedRequest();
    Q_INVOKABLE void configureProtocol(const QString &protocolDisplayName,
                                       const QString &channelId,
                                       const QString &localEndpoint,
                                       const QString &remoteEndpoint);

signals:
    void stateChanged();
    void selectionChanged();
    void requestsChanged();
    void portsChanged();
    void configurationChanged();
    void transportDataChanged();

private:
    void appendConnectionEvent(const QString &summary, const QString &severity = QStringLiteral("info"));
    void appendExchange(const QVariantMap &request, bool seedData = false);
    void appendReceivedFrame(const QByteArray &bytes);

    bool m_connected = false;
    bool m_realTransport = true;
    bool m_sending = false;
    int m_selectedRequestIndex = 0;
    int m_exchangeSequence = 1;
    int m_newRequestSequence = 1;
    qint64 m_mockTimeOffsetMs = 0;
    QString m_statusText;
    QVariantList m_requests;
    CommunicationLogController m_log;
    ModbusRtuSerialAdapter m_serial;
    QTimer m_responseTimer;
    QString m_lastReceivedHex;
    int m_sentFrameCount = 0;
    int m_receivedFrameCount = 0;
    QString m_protocolDisplayName = QStringLiteral("Modbus RTU");
    QString m_channelId = QStringLiteral("COM3");
    QString m_localEndpoint = QStringLiteral("COM3 / 9600 / 8-N-1");
    QString m_remoteEndpoint = QStringLiteral("从站 1");
};
