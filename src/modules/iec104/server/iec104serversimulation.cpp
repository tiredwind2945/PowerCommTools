#include "iec104serversimulation.h"

#include "iec104corecontract.h"
#include "settingsservice.h"

#include <QtConcurrentRun>
#include <algorithm>
#include <cmath>
#include <numeric>

namespace {
const QString settingsGroup = QStringLiteral("protocols/iec104/server/simulation");
constexpr int statusType = int(Iec104Shared::PointType::Yx);
constexpr int measurementType = int(Iec104Shared::PointType::Yc);
}

QVariantMap Iec104ServerSimulationOptions::toMap() const
{
    return {{QStringLiteral("minimum"), minimum}, {QStringLiteral("maximum"), maximum},
            {QStringLiteral("measurementIntervalMs"), measurementIntervalMs},
            {QStringLiteral("statusChangeIntervalMs"), statusChangeIntervalMs}};
}

bool Iec104ServerSimulationOptions::fromMap(
    const QVariantMap &values, Iec104ServerSimulationOptions *options)
{
    Iec104ServerSimulationOptions result;
    bool lowOk = false, highOk = false, measurementOk = false, statusOk = false;
    result.minimum = values.value(QStringLiteral("minimum"), result.minimum).toDouble(&lowOk);
    result.maximum = values.value(QStringLiteral("maximum"), result.maximum).toDouble(&highOk);
    const double measurementInterval = values.value(QStringLiteral("measurementIntervalMs"),
        result.measurementIntervalMs).toDouble(&measurementOk);
    const double statusInterval = values.value(QStringLiteral("statusChangeIntervalMs"),
        result.statusChangeIntervalMs).toDouble(&statusOk);
    if (!lowOk || !highOk || !measurementOk || !statusOk
        || !std::isfinite(float(result.minimum)) || !std::isfinite(float(result.maximum))
        || result.minimum > result.maximum
        || !std::isfinite(measurementInterval) || measurementInterval < 1000
        || measurementInterval > 60000 || std::trunc(measurementInterval) != measurementInterval
        || !std::isfinite(statusInterval) || statusInterval < 1000 || statusInterval > 3600000
        || std::trunc(statusInterval) != statusInterval)
        return false;
    // 模拟值采用线上实际短浮点值，防止 Model 显示值与总召解码值不一致。
    result.minimum = float(result.minimum);
    result.maximum = float(result.maximum);
    result.measurementIntervalMs = int(measurementInterval);
    result.statusChangeIntervalMs = int(statusInterval);
    if (options) *options = result;
    return true;
}

Iec104ServerSimulationOptions Iec104ServerSimulationOptions::load()
{
    Iec104ServerSimulationOptions options;
    fromMap(SettingsService::readVersionedGroup(settingsGroup, 1), &options);
    return options;
}

bool Iec104ServerSimulationOptions::save() const
{
    return SettingsService::writeVersionedGroup(settingsGroup, 1, toMap());
}

Iec104ServerSimulation::Iec104ServerSimulation(QObject *parent, Clock clock)
    : QObject(parent), m_clock(std::move(clock)), m_timer(this), m_watcher(this),
      m_random(QRandomGenerator::global()->generate())
{
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &Iec104ServerSimulation::tick);
    connect(&m_watcher, &QFutureWatcher<Result>::finished, this, [this] {
        m_computing = false;
        Result result;
        try { result = m_watcher.result(); }
        catch (...) {
            stop();
            emit calculationFailed(tr("模拟数据计算失败，已停止模拟。"));
            return;
        }
        if (result.generation != m_generation || m_state == Stopping) {
            finishStop();
            return;
        }
        if (result.preparation) {
            m_points = std::move(result.points);
            m_measurements = std::move(result.measurements);
            m_statuses = std::move(result.statuses);
            m_roundRows.resize(m_points.size());
            std::iota(m_roundRows.begin(), m_roundRows.end(), 0);
            m_roundActive = true;
            m_cursor = 0;
            QTimer::singleShot(0, this, &Iec104ServerSimulation::continueRound);
            return;
        }
        for (int i = 0; i < result.points.size(); ++i)
            m_points[m_batchRows.at(i)] = result.points.at(i);
        m_batchActive = true;
        emit batchReady(result.points);
    });
}

qint64 Iec104ServerSimulation::now() const
{
    return m_clock ? m_clock() : m_elapsed.elapsed();
}

void Iec104ServerSimulation::setState(State state)
{
    if (m_state == state) return;
    m_state = state;
    emit stateChanged();
}

bool Iec104ServerSimulation::start(const QList<Iec104ServerPoint> &snapshot,
                                  const Iec104ServerSimulationOptions &options)
{
    if (active() || !Iec104ServerSimulationOptions::fromMap(options.toMap(), &m_options))
        return false;
    m_elapsed.start();
    const quint64 generation = ++m_generation;
    m_statusDue = false;
    m_computing = true;
    setState(Initializing);
    // 点表快照为隐式共享值；筛选和大集合的建立均留在后台，任务不捕获 QObject。
    m_watcher.setFuture(QtConcurrent::run([snapshot, generation] {
        Result result;
        result.generation = generation;
        result.preparation = true;
        for (const auto &point : snapshot) {
            if (point.type != statusType && point.type != measurementType) continue;
            const int row = result.points.size();
            result.points.append({point.ioa, point.type, point.value, false});
            if (point.type == statusType) result.statuses.append(row);
            else result.measurements.append(row);
        }
        return result;
    }));
    return true;
}

QVector<Iec104ServerSimulationPoint> Iec104ServerSimulation::generateBatch(
    QVector<Iec104ServerSimulationPoint> points,
    const Iec104ServerSimulationOptions &options, bool initializing, quint32 seed)
{
    QRandomGenerator random(seed);
    const double width = options.maximum - options.minimum;
    for (auto &point : points) {
        if (point.type == measurementType) {
            const double value = initializing ? options.minimum + random.generateDouble() * width
                : point.value + (random.generateDouble() * 2 - 1) * width * 0.01;
            point.value = float(std::clamp(value, options.minimum, options.maximum));
            point.transmit = true;
        } else if (point.type == statusType) {
            if (!initializing) point.value = point.value == 1 ? 0 : 1;
            point.transmit = !initializing;
        }
    }
    return points;
}

void Iec104ServerSimulation::continueRound()
{
    if (m_state == Stopped || m_state == Stopping || m_computing || m_batchActive) return;
    if (m_cursor >= m_roundRows.size()) {
        m_roundActive = false;
        if (m_state == Initializing) {
            m_nextMeasurement = now() + m_options.measurementIntervalMs;
            m_nextStatus = now() + m_options.statusChangeIntervalMs;
            setState(Running);
        }
        tick();
        return;
    }
    m_batchRows = m_roundRows.mid(m_cursor, BatchSize);
    m_cursor += m_batchRows.size();
    QVector<Iec104ServerSimulationPoint> points;
    points.reserve(m_batchRows.size());
    for (int row : m_batchRows) points.append(m_points.at(row));
    const auto options = m_options;
    const bool initializing = m_state == Initializing;
    const quint64 generation = m_generation;
    const quint32 seed = m_random.generate();
    m_computing = true;
    m_watcher.setFuture(QtConcurrent::run([points = std::move(points), options,
                                          initializing, generation, seed]() mutable {
        Result result;
        result.generation = generation;
        result.points = generateBatch(std::move(points), options, initializing, seed);
        return result;
    }));
}

void Iec104ServerSimulation::tick()
{
    if (m_state != Running || m_roundActive || m_computing || m_batchActive) return;
    const qint64 time = now();
    if (time >= m_nextStatus) {
        m_statusDue = true;
        m_nextStatus = time + m_options.statusChangeIntervalMs;
    }
    if (m_statusDue && !m_statuses.isEmpty()) {
        m_roundRows = {m_statuses.at(m_random.bounded(int(m_statuses.size())))};
        m_statusDue = false;
    } else if (time >= m_nextMeasurement && !m_measurements.isEmpty()) {
        m_roundRows = m_measurements;
        m_nextMeasurement = time + m_options.measurementIntervalMs;
    } else {
        if (m_measurements.isEmpty()) m_nextMeasurement = time + m_options.measurementIntervalMs;
        if (m_statuses.isEmpty()) m_statusDue = false;
        m_timer.start(int(qMax<qint64>(1, qMin(m_nextMeasurement, m_nextStatus) - time)));
        return;
    }
    m_cursor = 0;
    m_roundActive = true;
    continueRound();
}

void Iec104ServerSimulation::completeBatch()
{
    m_batchActive = false;
    if (m_state == Stopping) finishStop();
    else QTimer::singleShot(0, this, &Iec104ServerSimulation::continueRound);
}

void Iec104ServerSimulation::stop()
{
    if (m_state == Stopped || m_state == Stopping) return;
    ++m_generation;
    m_timer.stop();
    setState(Stopping);
    finishStop();
}

void Iec104ServerSimulation::finishStop()
{
    if (m_state != Stopping || m_computing || m_batchActive) return;
    m_roundActive = false;
    m_points.clear();
    m_measurements.clear();
    m_statuses.clear();
    m_roundRows.clear();
    m_batchRows.clear();
    setState(Stopped);
}
