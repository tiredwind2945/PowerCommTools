#pragma once

#include "iec104servermodels.h"

#include <QElapsedTimer>
#include <QFutureWatcher>
#include <QRandomGenerator>
#include <QTimer>
#include <QVariantMap>
#include <functional>

struct Iec104ServerSimulationOptions
{
    double minimum = 0;
    double maximum = 100;
    int measurementIntervalMs = 2000;
    int measurementChangePercent = 100;
    double measurementAmplitudePercent = 1;
    int statusChangeIntervalMs = 1000;
    int statusChangePercent = 20;

    QVariantMap toMap() const;
    static bool fromMap(const QVariantMap &values, Iec104ServerSimulationOptions *options);
    static Iec104ServerSimulationOptions load(const QString &instanceId = {});
    bool save(const QString &instanceId = {}) const;
};

struct Iec104ServerSimulationPoint
{
    int ioa = 0;
    int type = 0;
    double value = 0;
    bool transmit = false;
};

// 只编排值计算和周期，不访问协议或 GUI Model。一个批次被调用方结算后才生成下一批。
class Iec104ServerSimulation : public QObject
{
    Q_OBJECT
public:
    enum State { Stopped, Initializing, Running, Stopping };
    Q_ENUM(State)
    using Clock = std::function<qint64()>;
    static constexpr int BatchSize = 100;

    explicit Iec104ServerSimulation(QObject *parent = nullptr, Clock clock = {});
    State state() const { return m_state; }
    bool active() const { return m_state != Stopped; }
    int pointCount() const { return m_points.size(); }
    bool start(const QList<Iec104ServerPoint> &snapshot,
               const Iec104ServerSimulationOptions &options);
    void stop();
    void completeBatch();

    static QVector<Iec104ServerSimulationPoint> generateBatch(
        QVector<Iec104ServerSimulationPoint> points,
        const Iec104ServerSimulationOptions &options, bool initializing, quint32 seed);
signals:
    void stateChanged();
    void batchReady(const QVector<Iec104ServerSimulationPoint> &points);
    void calculationFailed(const QString &message);
private slots:
    void tick();
private:
    struct Result {
        quint64 generation = 0;
        bool preparation = false;
        QVector<Iec104ServerSimulationPoint> points;
        QVector<int> measurements;
        QVector<int> statuses;
    };
    void continueRound();
    void finishStop();
    void setState(State state);
    qint64 now() const;

    QElapsedTimer m_elapsed;
    Clock m_clock;
    QTimer m_timer;
    QFutureWatcher<Result> m_watcher;
    QRandomGenerator m_random;
    Iec104ServerSimulationOptions m_options;
    State m_state = Stopped;
    quint64 m_generation = 0;
    bool m_computing = false;
    bool m_batchActive = false;
    bool m_roundActive = false;
    QVector<Iec104ServerSimulationPoint> m_points;
    QVector<int> m_measurements;
    QVector<int> m_statuses;
    QVector<int> m_roundRows;
    QVector<int> m_batchRows;
    int m_cursor = 0;
    qint64 m_nextMeasurement = 0;
    qint64 m_nextStatus = 0;
};
