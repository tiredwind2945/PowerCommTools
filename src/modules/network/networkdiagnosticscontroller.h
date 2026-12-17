#pragma once
#include "detectionresultmodel.h"
#include "networkprobeadapter.h"
#include "networkrunevidence.h"
#include <QElapsedTimer>
#include <QFutureWatcher>
#include <QUrl>
#include <QSortFilterProxyModel>

class NetworkDiagnosticsController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(QVariantMap runSummary READ runSummary NOTIFY runSummaryChanged)
    Q_PROPERTY(bool exporting READ exporting NOTIFY exportingChanged)
    Q_PROPERTY(QString logs READ logs NOTIFY logsChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(QVariantMap configuration READ configuration CONSTANT)
    Q_PROPERTY(QVariantList interfaces READ interfaces NOTIFY interfacesChanged)
    Q_PROPERTY(QVariantList presets READ presets NOTIFY presetsChanged)
    Q_PROPERTY(QAbstractItemModel* results READ results CONSTANT)
    Q_PROPERTY(QAbstractItemModel* currentResults READ currentResults CONSTANT)
public:
    explicit NetworkDiagnosticsController(QObject *parent = nullptr);
    ~NetworkDiagnosticsController() override;
    QString state() const { return m_state; }
    QVariantMap runSummary() const { return m_runSummary; }
    QString logs() const { return m_logs.join('\n'); }
    QString error() const { return m_error; }
    QVariantMap configuration() const { return m_configuration; }
    QVariantList interfaces() const { return m_interfaces; }
    QVariantList presets() const { return m_presets; }
    QAbstractItemModel *results() { return &m_results; }
    QAbstractItemModel *currentResults() { return &m_currentResults; }
    Q_INVOKABLE void start(const QVariantMap &options);
    Q_INVOKABLE QString targetError(const QString &target) const;
    Q_INVOKABLE void stop();
    Q_INVOKABLE void refreshInterfaces();
    Q_INVOKABLE void clearResults();
    Q_INVOKABLE void clearLogs();
    bool exporting() const { return m_exporting; }
    Q_INVOKABLE void saveEvidence(const QUrl &url);
    Q_INVOKABLE void saveLogs(const QUrl &url);
    Q_INVOKABLE void copyLogs();
    Q_INVOKABLE void saveConfiguration(const QVariantMap &options);
    Q_INVOKABLE void addPreset(const QString &name, int port);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void stateChanged();
    void runSummaryChanged();
    void logsChanged();
    void exportingChanged();
    void errorChanged();
    void interfacesChanged();
    void presetsChanged();
private:
    void nextPing();
    void nextTcp();
    void refreshTrend();
    void complete(bool tcp, const QString &status, double latency, const QString &reason,
                  const QString &failureCategory);
    void settle();
    void log(const QString &message);
    void setError(const QString &message);
    DetectionResultModel m_results;
    QSortFilterProxyModel m_currentResults;
    NetworkProbeAdapter m_ping;
    NetworkProbeAdapter m_tcp;
    QTimer m_interval;
    QTimer m_tcpInterval;
    NetworkRunEvidence m_evidence;
    QElapsedTimer m_runElapsed;
    QFutureWatcher<QString> m_export;
    QVariantMap m_observedTcpSource;
    QString m_pingResolvedTarget;
    QString m_tcpResolvedTarget;
    bool m_tcpRepeat = false;
    bool m_captureLog = false;
    bool m_exporting = false;
    QString m_state = "Idle";
    QString m_error;
    QStringList m_logs;
    QVariantMap m_configuration;
    QVariantMap m_options;
    QVariantMap m_runSummary;
    quint64 m_runNumber = 0;
    QVariantList m_interfaces;
    QVariantList m_presets;
    int m_remaining = 0;
    bool m_pingPending = false;
    bool m_tcpPending = false;
    quint64 m_pingRow = 0;
    quint64 m_tcpRow = 0;
};
