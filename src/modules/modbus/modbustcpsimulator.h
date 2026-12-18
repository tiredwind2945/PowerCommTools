#pragma once

#include "communicationlogcontroller.h"

#include <powercomm/modbus/modbustcpserver.h>
#include <QHash>
#include <QTimer>
#include <QVariantList>
#include <array>

class ModbusTcpSimulator : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool running READ running NOTIFY listenerChanged)
    Q_PROPERTY(int port READ port NOTIFY listenerChanged)
    Q_PROPERTY(int unitId READ unitId NOTIFY listenerChanged)
    Q_PROPERTY(int connectedClients READ connectedClients NOTIFY clientsChanged)
    Q_PROPERTY(bool periodic READ periodic NOTIFY periodicChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QVariantList points READ points NOTIFY pointsChanged)
    Q_PROPERTY(CommunicationLogController *logController READ logController CONSTANT)

public:
    explicit ModbusTcpSimulator(QObject *parent = nullptr);
    ~ModbusTcpSimulator() override;

    bool running() const noexcept { return m_server.isRunning(); }
    int port() const noexcept { return m_port; }
    int unitId() const noexcept { return m_unitId; }
    int connectedClients() const noexcept { return m_server.clientCount(); }
    bool periodic() const noexcept { return m_timer.isActive(); }
    QString status() const { return m_status; }
    QVariantList points() const;
    CommunicationLogController *logController() { return &m_log; }

    Q_INVOKABLE bool start(const QString &port, const QString &unitId, bool allowWrites);
    Q_INVOKABLE void stop();
    Q_INVOKABLE bool setPeriodic(bool enabled);
    Q_INVOKABLE bool editPoint(int index, const QString &text);
    Q_INVOKABLE void resetTemplate();
    Q_INVOKABLE bool saveTemplate(const QString &port, const QString &unitId);

signals:
    void listenerChanged();
    void clientsChanged();
    void statusChanged();
    void pointsChanged();
    void periodicChanged();

private:
    void handleRequest(quint64 session, const PowerComm::Modbus::TcpRequest &request);
    void setStatus(const QString &status);
    void logEvent(quint64 session, const QString &category, const QString &label,
                  const QString &summary, const QString &severity, const QString &correlation = {});
    void logFrame(quint64 session, const QByteArray &bytes, bool sent,
                  const QString &function, const QString &summary, const QString &correlation);
    bool validateConnection(const QString &port, const QString &unitId,
                            int &parsedPort, int &parsedUnitId);
    void loadTemplate();
    float voltage() const;
    void setVoltage(float value);
    QString endpoint() const;
    QString sessionLabel(quint64 session) const;

    CommunicationLogController m_log;
    PowerComm::Modbus::TcpServer m_server;
    QTimer m_timer;
    QHash<quint64, QString> m_peers;
    std::array<QVector<quint16>, 4> m_banks;
    QString m_status;
    QString m_outboundFunction;
    QString m_outboundSummary;
    QString m_outboundCorrelation;
    int m_port = 1502;
    int m_unitId = 1;
    quint64 m_requestSequence = 0;
    quint64 m_runSequence = 0;
    bool m_allowWrites = false;
};
