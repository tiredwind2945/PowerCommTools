#pragma once

#include "communicationlogcontroller.h"
#include "iec103readmodel.h"

#include <powercomm/iec103/iec103diagnosticmaster.h>

#include <QFutureWatcher>

class Iec103MasterController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList serialPorts READ serialPorts NOTIFY serialPortsChanged)
    Q_PROPERTY(bool serialOpen READ serialOpen NOTIFY stateChanged)
    Q_PROPERTY(bool linkReady READ linkReady NOTIFY stateChanged)
    Q_PROPERTY(bool scanning READ scanning NOTIFY stateChanged)
    Q_PROPERTY(QString feedback READ feedback NOTIFY feedbackChanged)
    Q_PROPERTY(QVariantMap diagnostics READ diagnostics NOTIFY diagnosticsChanged)
    Q_PROPERTY(bool feedbackWarning READ feedbackWarning NOTIFY feedbackChanged)
    Q_PROPERTY(QAbstractItemModel *indications READ indications CONSTANT)
    Q_PROPERTY(QAbstractItemModel *measurements READ measurements CONSTANT)
    Q_PROPERTY(QAbstractItemModel *events READ events CONSTANT)
    Q_PROPERTY(QString mappingName READ mappingName NOTIFY mappingChanged)
    Q_PROPERTY(int mappingCount READ mappingCount NOTIFY mappingChanged)
    Q_PROPERTY(bool mappingLoading READ mappingLoading NOTIFY mappingLoadingChanged)
    Q_PROPERTY(CommunicationLogController *logController READ logController CONSTANT)

public:
    explicit Iec103MasterController(QObject *parent = nullptr);

    QStringList serialPorts() const { return m_serialPorts; }
    bool serialOpen() const { return m_master.isOpen(); }
    bool linkReady() const { return m_master.isReady(); }
    bool scanning() const { return m_master.isInterrogating(); }
    QString feedback() const { return m_feedback; }
    QVariantMap diagnostics() const;
    bool feedbackWarning() const { return m_feedbackWarning; }
    QAbstractItemModel *indications() { return &m_indications; }
    QAbstractItemModel *measurements() { return &m_measurements; }
    QAbstractItemModel *events() { return &m_events; }
    QString mappingName() const { return m_mappingName; }
    int mappingCount() const { return m_mappingCount; }
    bool mappingLoading() const { return m_mappingLoading; }
    CommunicationLogController *logController() { return &m_log; }

    Q_INVOKABLE void refreshPorts();
    Q_INVOKABLE bool connectSerial(const QString &port, int baud, int parity, int stopBits,
                                  const QString &linkAddress, const QString &commonAddress);
    Q_INVOKABLE void disconnectSerial();
    Q_INVOKABLE bool interrogate();
    Q_INVOKABLE bool loadMapping(const QUrl &csv);
    Q_INVOKABLE void clearMapping();
    Q_INVOKABLE bool showEventFrame(const QString &reference);

signals:
    void serialPortsChanged();
    void stateChanged();
    void feedbackChanged();
    void diagnosticsChanged();
    void mappingChanged();
    void mappingLoadingChanged();

private:
    void setFeedback(const QString &message, bool warning = false);
    void logEvent(const QString &message, const QString &severity);
    void applyMapping(const QHash<int, Iec103Mapping::Record> &table, const QString &name);
    void acceptPoint(const PowerComm::Iec103::Iec103DiagnosticPoint &point);

    CommunicationLogController m_log;
    Iec103ReadModel m_indications;
    Iec103ReadModel m_measurements;
    Iec103ReadModel m_events{true};
    PowerComm::Iec103::Iec103DiagnosticMaster m_master;
    QStringList m_serialPorts;
    QString m_feedback;
    QString m_channel;
    QString m_remote;
    int m_session = 0;
    bool m_feedbackWarning = false;
    QFutureWatcher<Iec103Mapping::ReadResult> m_mappingReader;
    QString m_mappingRequestName;
    QString m_mappingRequestStation;
    QString m_viewStation;
    QString m_viewChannel;
    QString m_viewSession;
    QString m_mappingName;
    int m_mappingCount = 0;
    bool m_mappingLoading = false;
};
