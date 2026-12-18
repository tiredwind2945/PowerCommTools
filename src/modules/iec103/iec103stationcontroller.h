#pragma once

#include "communicationlogcontroller.h"

#include <powercomm/iec103/iec103diagnosticsimulator.h>

class Iec103StationController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList serialPorts READ serialPorts NOTIFY serialPortsChanged)
    Q_PROPERTY(bool serialOpen READ serialOpen NOTIFY stateChanged)
    Q_PROPERTY(bool linked READ linked NOTIFY stateChanged)
    Q_PROPERTY(bool breakerClosed READ breakerClosed NOTIFY valuesChanged)
    Q_PROPERTY(double measuredValue READ measuredValue NOTIFY valuesChanged)
    Q_PROPERTY(int pendingEvents READ pendingEvents NOTIFY valuesChanged)
    Q_PROPERTY(QString feedback READ feedback NOTIFY feedbackChanged)
    Q_PROPERTY(bool feedbackWarning READ feedbackWarning NOTIFY feedbackChanged)
    Q_PROPERTY(CommunicationLogController *logController READ logController CONSTANT)

public:
    explicit Iec103StationController(QObject *parent = nullptr);

    QStringList serialPorts() const { return m_serialPorts; }
    bool serialOpen() const { return m_station.isOpen(); }
    bool linked() const { return m_station.linked(); }
    bool breakerClosed() const { return m_station.breakerClosed(); }
    double measuredValue() const { return m_station.measuredValue(); }
    int pendingEvents() const { return m_station.pendingEvents(); }
    QString feedback() const { return m_feedback; }
    bool feedbackWarning() const { return m_feedbackWarning; }
    CommunicationLogController *logController() { return &m_log; }

    Q_INVOKABLE void refreshPorts();
    Q_INVOKABLE bool start(const QString &port, int baud, int parity, int stopBits,
                           const QString &linkAddress, const QString &commonAddress);
    Q_INVOKABLE void stop();
    Q_INVOKABLE bool editBreaker(bool closed);
    Q_INVOKABLE bool editMeasurement(const QString &text);

signals:
    void serialPortsChanged();
    void stateChanged();
    void valuesChanged();
    void feedbackChanged();

private:
    void setFeedback(const QString &message, bool warning = false);
    void logEvent(const QString &message, bool warning = false);

    CommunicationLogController m_log;
    PowerComm::Iec103::Iec103DiagnosticSimulator m_station;
    QStringList m_serialPorts;
    QString m_feedback;
    QString m_channel;
    QString m_stationName;
    int m_session = 0;
    bool m_feedbackWarning = false;
};
