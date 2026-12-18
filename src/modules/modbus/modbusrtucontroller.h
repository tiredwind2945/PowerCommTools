#pragma once

#include "communicationlogcontroller.h"
#include "modbusrtuserialadapter.h"

#include <powercomm/modbus/modbusrtu.h>

#include <QObject>
#include <QTimer>
#include <QVariantList>

class ModbusRtuController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool connected READ connected NOTIFY stateChanged)
    Q_PROPERTY(bool sending READ sending NOTIFY stateChanged)
    Q_PROPERTY(int selectedRequestIndex READ selectedRequestIndex NOTIFY selectionChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY stateChanged)
    Q_PROPERTY(QVariantList requests READ requests NOTIFY requestsChanged)
    Q_PROPERTY(QVariantMap selectedRequest READ selectedRequest NOTIFY selectionChanged)
    Q_PROPERTY(QVariantList responseRows READ responseRows NOTIFY responseChanged)
    Q_PROPERTY(QStringList availablePorts READ availablePorts NOTIFY portsChanged)
    Q_PROPERTY(QString portName READ portName WRITE setPortName NOTIFY configurationChanged)
    Q_PROPERTY(int baudRate READ baudRate WRITE setBaudRate NOTIFY configurationChanged)
    Q_PROPERTY(QString frameFormat READ frameFormat WRITE setFrameFormat NOTIFY configurationChanged)
    Q_PROPERTY(bool rs485Mode READ rs485Mode WRITE setRs485Mode NOTIFY configurationChanged)
    Q_PROPERTY(QString lastReceivedHex READ lastReceivedHex NOTIFY transportDataChanged)
    Q_PROPERTY(int sentFrameCount READ sentFrameCount NOTIFY transportDataChanged)
    Q_PROPERTY(int receivedFrameCount READ receivedFrameCount NOTIFY transportDataChanged)
    Q_PROPERTY(bool pollingReady READ pollingReady NOTIFY pollingChanged)
    Q_PROPERTY(QString pollingRequestName READ pollingRequestName NOTIFY pollingChanged)
    Q_PROPERTY(CommunicationLogController *logController READ logController CONSTANT)

public:
    explicit ModbusRtuController(QObject *parent = nullptr);

    bool connected() const { return m_connected; }
    bool sending() const { return m_sending; }
    int selectedRequestIndex() const { return m_selectedRequestIndex; }
    QString statusText() const { return m_statusText; }
    QVariantList requests() const { return m_requests; }
    QVariantMap selectedRequest() const;
    QVariantList responseRows() const { return m_responseRows; }
    QStringList availablePorts() const { return m_serial.availablePorts(); }
    QString portName() const { return m_serial.portName(); }
    int baudRate() const { return m_serial.baudRate(); }
    QString frameFormat() const { return m_serial.frameFormat(); }
    bool rs485Mode() const { return m_serial.rs485Mode(); }
    QString lastReceivedHex() const { return m_lastReceivedHex; }
    int sentFrameCount() const { return m_sentFrameCount; }
    int receivedFrameCount() const { return m_receivedFrameCount; }
    bool pollingReady() const { return !m_pollingRequest.isEmpty(); }
    QString pollingRequestName() const;
    CommunicationLogController *logController() { return &m_log; }

    Q_INVOKABLE void selectRequestByName(const QString &name);
    Q_INVOKABLE void toggleConnection();
    Q_INVOKABLE void sendRequest();
    Q_INVOKABLE QString prepareWrite();
    Q_INVOKABLE void sendPreparedWrite();
    Q_INVOKABLE void cancelWrite();
    Q_INVOKABLE bool saveRequests(const QString &name);
    Q_INVOKABLE bool configureRequest(int slave, const QString &functionCode,
                                      const QString &startAddress, int quantity,
                                      const QString &valuesText, bool reference,
                                      const QString &dataType, const QString &order,
                                      double scale);
    Q_INVOKABLE void sendPollingRequest();
    Q_INVOKABLE bool addSelectedRequestToPolling();
    Q_INVOKABLE bool updateSelectedRequest(int slave, const QString &functionCode,
                                           const QString &startAddress, int quantity,
                                           const QString &valuesText);
    Q_INVOKABLE QString requestPreviewHex(int slave, const QString &functionCode,
                                          const QString &startAddress, int quantity,
                                          const QString &valuesText) const;
    Q_INVOKABLE void loadBuiltInTemplates();
    Q_INVOKABLE void refreshPorts();
    Q_INVOKABLE void setPortName(const QString &name);
    Q_INVOKABLE void setBaudRate(int rate);
    Q_INVOKABLE void setFrameFormat(const QString &format);
    /// 半双工 RS-485 收发方向控制：发送前拉高 RTS，发完释放。
    Q_INVOKABLE void setRs485Mode(bool enabled);
    Q_INVOKABLE void addRequest();
    Q_INVOKABLE void deleteSelectedRequest();

signals:
    void stateChanged();
    void selectionChanged();
    void requestsChanged();
    void responseChanged();
    void portsChanged();
    void configurationChanged();
    void transportDataChanged();
    void pollingChanged();

private:
    friend class ModbusRtuControllerTest;

    void createDefaultRequests();
    void restoreRequests();
    // 串口参数变化或连接成功后刷新日志用的通道/端点快照，避免首次连接日志缺字段。
    void syncEndpoints();
    void updateTransportState(bool open);
    bool buildRequest(const QVariantMap &requestData,
                      PowerComm::Modbus::RtuRequest *request,
                      QByteArray *encoded, QString *errorText) const;
    void sendRequestData(const QVariantMap &requestData);
    void handleSerialBytes(const QByteArray &bytes);
    void handleResponseFrame(const QByteArray &frameBytes);
    void applyDecodedResponse(const PowerComm::Modbus::RtuResponse &response);
    void appendConnectionEvent(const QString &summary,
                               const QString &severity = QStringLiteral("info"));
    void appendRequestLog(const QVariantMap &request, const QByteArray &bytes,
                          const QString &correlationId);
    void appendResponseLog(const QByteArray &bytes, const QString &summary,
                           const QString &parseState, const QString &severity,
                           const QString &correlationId);

    bool m_connected = false;
    bool m_sending = false;
    int m_selectedRequestIndex = 0;
    int m_exchangeSequence = 1;
    int m_newRequestSequence = 1;
    QString m_statusText;
    QVariantList m_requests;
    QVariantList m_responseRows;
    QVariantMap m_pendingRequest;
    QVariantMap m_confirmedWrite;
    QString m_confirmedSession;
    QVariantMap m_pollingRequest;
    QString m_pendingCorrelationId;
    QString m_logSessionId;
    CommunicationLogController m_log;
    ModbusRtuSerialAdapter m_serial;
    PowerComm::Modbus::RtuStreamParser m_streamParser;
    QTimer m_responseTimer;
    QString m_lastReceivedHex;
    int m_sentFrameCount = 0;
    int m_receivedFrameCount = 0;
    QString m_protocolDisplayName = QStringLiteral("Modbus RTU");
    QString m_channelId;
    QString m_localEndpoint;
    QString m_remoteEndpoint = QStringLiteral("从站 1");
};
