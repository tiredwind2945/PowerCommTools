#pragma once
#include <QObject>
#include <QProcess>
#include <QTcpSocket>
#include <QTimer>
#include <QElapsedTimer>
#include <QHostInfo>

// One asynchronous probe, including DNS and source binding, per instance.
class NetworkProbeAdapter : public QObject
{
    Q_OBJECT
public:
    explicit NetworkProbeAdapter(QObject *parent = nullptr);
    ~NetworkProbeAdapter() override;
    void start(bool tcp, const QString &target, int port, int timeout, const QString &source, bool ipv6);
    void cancel();
signals:
    void resolvedAddress(const QHostAddress &address);
    void connectedSource(const QHostAddress &address);
    void finished(const QString &status, double latency, const QString &reason, const QString &failureCategory);
    void log(const QString &message);
private:
    void resolved(const QHostAddress &address);
    void finish(const QString &status, double latency, const QString &reason, const QString &failureCategory = {});
    bool m_active = false;
    bool m_transportStarted = false;
    bool m_tcp = false;
    bool m_ipv6 = false;
    int m_port = 0;
    int m_timeout = 1000;
    int m_lookup = -1;
    quint64 m_generation = 0;
    QString m_source;
    QProcess m_process;
    QTcpSocket m_socket;
    QTimer m_deadline;
    QElapsedTimer m_elapsed;
    QByteArray m_output;
};
