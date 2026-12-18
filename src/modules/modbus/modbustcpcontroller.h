#pragma once

#include "communicationlogcontroller.h"

#include <powercomm/modbus/modbustcp.h>

#include <QElapsedTimer>
#include <QObject>
#include <QVariantList>

namespace PowerComm::Modbus {
class TcpClient;
}

// Modbus TCP 主站调试控制器：连接、请求编排、响应展示与通信日志适配。
// 报文编解码、事务 ID 分配、分帧和请求超时全部由 PowerComm::Modbus::TcpClient 提供，
// 本类只负责产品侧的请求编辑、展示映射与日志记录。
class ModbusTcpController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool connected READ connected NOTIFY stateChanged)
    Q_PROPERTY(bool connecting READ connecting NOTIFY stateChanged)
    Q_PROPERTY(bool sending READ sending NOTIFY stateChanged)
    Q_PROPERTY(bool meterTrial READ meterTrial NOTIFY selectionChanged)
    Q_PROPERTY(QString connectionSession READ connectionSession NOTIFY stateChanged)
    Q_PROPERTY(QString host READ host WRITE setHost NOTIFY configurationChanged)
    Q_PROPERTY(int port READ port WRITE setPort NOTIFY configurationChanged)
    Q_PROPERTY(int unitId READ unitId WRITE setUnitId NOTIFY configurationChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY stateChanged)
    Q_PROPERTY(QVariantList requests READ requests NOTIFY requestsChanged)
    Q_PROPERTY(QVariantMap selectedRequest READ selectedRequest NOTIFY selectionChanged)
    Q_PROPERTY(QVariantList responseRows READ responseRows NOTIFY responseChanged)
    Q_PROPERTY(QVariantMap transactionDetail READ transactionDetail NOTIFY transactionChanged)
    Q_PROPERTY(int requestCount READ requestCount NOTIFY statisticsChanged)
    Q_PROPERTY(int exceptionCount READ exceptionCount NOTIFY statisticsChanged)
    Q_PROPERTY(CommunicationLogController *logController READ logController CONSTANT)

public:
    explicit ModbusTcpController(QObject *parent = nullptr);

    bool connected() const;
    bool connecting() const;
    bool sending() const { return m_sending; }
    bool meterTrial() const { return !m_meterRequest.isEmpty(); }
    QString connectionSession() const { return connected() ? m_logSessionId : QString(); }
    QString host() const { return m_host; }
    int port() const { return m_port; }
    int unitId() const { return m_unitId; }
    QString statusText() const { return m_statusText; }
    QVariantList requests() const { return m_requests; }
    QVariantMap selectedRequest() const;
    QVariantList responseRows() const { return m_responseRows; }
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
    Q_INVOKABLE bool prepareMeterTrial(int port, int unitId);
    Q_INVOKABLE bool endMeterTrial();
    /// 自动轮询入口：只有 03/04 读取请求会被下发；返回 false 表示轮询必须停止。
    Q_INVOKABLE bool sendPollingRequest();
    Q_INVOKABLE void addRequest();
    Q_INVOKABLE void deleteSelectedRequest();
    Q_INVOKABLE bool saveConfiguration();
    Q_INVOKABLE bool applyConnectionFields(const QString &host, const QString &port,
                                           const QString &unitId);
    Q_INVOKABLE bool applyRequestEditor(const QString &functionCode, const QString &address,
                                        const QString &quantity, const QString &values,
                                        bool reference, const QString &type, const QString &order,
                                        const QString &scale);
    Q_INVOKABLE bool saveRequestTemplates();
    Q_INVOKABLE int previewOffset(const QString &functionCode, const QString &address,
                                  bool reference) const;
    Q_INVOKABLE bool saveSelectedRequest(const QString &functionCode,
                                        const QString &logicalAddress,
                                        int quantity,
                                        const QString &valuesText);

signals:
    void stateChanged();
    void configurationChanged();
    void requestsChanged();
    void selectionChanged();
    void responseChanged();
    void transactionChanged();
    void statisticsChanged();

private:
    friend class ModbusTcpControllerTest;

    void createDefaultRequests();
    void loadRequestTemplates();
    bool buildRequest(const QVariantMap &requestData,
                      PowerComm::Modbus::TcpRequest *request,
                      QString *errorText) const;
    QVariantList buildResponseRows(const PowerComm::Modbus::TcpResponse &response,
                                   const QVariantMap &requestData) const;
    void resetExchangeState();
    void updateTransactionDetail();
    void applySentFrame(const QByteArray &frameBytes);
    void finishExchange(quint64 requestId,
                        const PowerComm::Modbus::TcpResponse &response,
                        const PowerComm::Error &error);
    QString channelId() const;
    void appendConnectionEvent(const QString &summary,
                               const QString &severity = QStringLiteral("info"));
    void appendRequestLog(const QVariantMap &requestData, const QByteArray &frameBytes,
                          const QString &correlationId);
    void appendResponseLog(const QByteArray &frameBytes, const QString &summary,
                           const QString &parseState, const QString &severity,
                           const QString &correlationId);

    bool m_sending = false;
    QString m_host = QStringLiteral("192.168.1.50");
    int m_port = 502;
    int m_unitId = 1;
    int m_selectedRequestIndex = 0;
    int m_exchangeSequence = 1;
    int m_newRequestSequence = 1;
    int m_requestCount = 0;
    int m_exceptionCount = 0;
    QString m_statusText;
    QVariantList m_requests;
    QVariantMap m_meterRequest;
    QString m_previousHost;
    int m_previousPort = 0;
    int m_previousUnit = 0;
    QVariantList m_responseRows;
    QVariantMap m_pendingRequest;
    QVariantMap m_transactionDetail;
    QString m_pendingCorrelationId;
    QString m_logSessionId;
    quint64 m_pendingRequestId = 0;
    // 实际收发的完整 ADU；为空表示当前展示的是尚未发送的预览。
    QByteArray m_txFrame;
    QByteArray m_rxFrame;
    QString m_transactionIdText;
    QString m_exceptionText;
    int m_elapsedMs = -1;
    QElapsedTimer m_exchangeTimer;
    CommunicationLogController m_log;
    QString m_protocolDisplayName = QStringLiteral("Modbus TCP");
    PowerComm::Modbus::TcpClient *m_client = nullptr;
};
