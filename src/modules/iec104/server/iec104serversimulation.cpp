#include "iec104serversimulation.h"

#include "iec104corecontract.h"
#include "iec104settings.h"
#include "settingsservice.h"

#include <QtConcurrentRun>
#include <algorithm>
#include <cmath>
#include <numeric>

namespace {
constexpr int statusType = int(Iec104Shared::PointType::Yx);
constexpr int measurementType = int(Iec104Shared::PointType::Yc);

QVector<int> selectRows(QVector<int> &rows, int percent, QRandomGenerator &random)
{
    const int count = int(rows.size());
    const int selectedCount = int((qint64(count) * percent + 99) / 100);
    if (selectedCount == count) return rows;
    // 只抽取行号，部分洗牌保证同一轮不重复，点值计算仍按批次在后台完成。
    for (int i = 0; i < selectedCount; ++i)
        rows.swapItemsAt(i, i + random.bounded(count - i));
    return rows.mid(0, selectedCount);
}
}

QVariantMap Iec104ServerSimulationOptions::toMap() const
{
    return {{QStringLiteral("minimum"), minimum}, {QStringLiteral("maximum"), maximum},
            {QStringLiteral("measurementIntervalMs"), measurementIntervalMs},
            {QStringLiteral("measurementChangePercent"), measurementChangePercent},
            {QStringLiteral("measurementAmplitudePercent"), measurementAmplitudePercent},
            {QStringLiteral("statusChangeIntervalMs"), statusChangeIntervalMs},
            {QStringLiteral("statusChangePercent"), statusChangePercent}};
}

bool Iec104ServerSimulationOptions::fromMap(
    const QVariantMap &values, Iec104ServerSimulationOptions *options)
{
    Iec104ServerSimulationOptions result;
    bool lowOk = false, highOk = false, measurementOk = false, statusOk = false;
    bool percentOk = false, measurementPercentOk = false, amplitudeOk = false;
    result.minimum = values.value(QStringLiteral("minimum"), result.minimum).toDouble(&lowOk);
    result.maximum = values.value(QStringLiteral("maximum"), result.maximum).toDouble(&highOk);
    const double measurementInterval = values.value(QStringLiteral("measurementIntervalMs"),
        result.measurementIntervalMs).toDouble(&measurementOk);
    const double statusInterval = values.value(QStringLiteral("statusChangeIntervalMs"),
        result.statusChangeIntervalMs).toDouble(&statusOk);
    const double statusPercent = values.value(QStringLiteral("statusChangePercent"),
        result.statusChangePercent).toDouble(&percentOk);
    const double measurementPercent = values.value(QStringLiteral("measurementChangePercent"),
        result.measurementChangePercent).toDouble(&measurementPercentOk);
    result.measurementAmplitudePercent = values.value(QStringLiteral("measurementAmplitudePercent"),
        result.measurementAmplitudePercent).toDouble(&amplitudeOk);
    if (!lowOk || !highOk || !measurementOk || !statusOk || !percentOk || !measurementPercentOk || !amplitudeOk
        || !std::isfinite(float(result.minimum)) || !std::isfinite(float(result.maximum))
        || result.minimum > result.maximum
        || !std::isfinite(measurementInterval) || measurementInterval < 1000
        || measurementInterval > 60000 || std::trunc(measurementInterval) != measurementInterval
        || !std::isfinite(statusInterval) || statusInterval < 1000 || statusInterval > 3600000
        || std::trunc(statusInterval) != statusInterval
        || !std::isfinite(statusPercent) || statusPercent < 1 || statusPercent > 100
        || std::trunc(statusPercent) != statusPercent
        || !std::isfinite(measurementPercent) || measurementPercent < 1 || measurementPercent > 100
        || std::trunc(measurementPercent) != measurementPercent
        || !std::isfinite(result.measurementAmplitudePercent)
        || result.measurementAmplitudePercent < 0 || result.measurementAmplitudePercent > 100)
        return false;
    // 模拟值采用线上实际短浮点值，防止 Model 显示值与总召解码值不一致。
    result.minimum = float(result.minimum);
    result.maximum = float(result.maximum);
    result.measurementIntervalMs = int(measurementInterval);
    result.statusChangeIntervalMs = int(statusInterval);
    result.statusChangePercent = int(statusPercent);
    result.measurementChangePercent = int(measurementPercent);
    if (options) *options = result;
    return true;
}

Iec104ServerSimulationOptions Iec104ServerSimulationOptions::load(const QString &instanceId)
{
    Iec104ServerSimulationOptions options;
    const QString settingsGroup = Iec104Shared::serverSettingsGroup(instanceId) + QStringLiteral("/simulation");
    // 旧版本缺少的比例和幅度补用默认值，保留已保存参数，下一次保存写入版本 3。
    fromMap(SettingsService::readVersionedGroup(
                settingsGroup, Iec104Shared::ServerSimulationSettingsVersion), &options);
    return options;
}

bool Iec104ServerSimulationOptions::save(const QString &instanceId) const
{
    const QString settingsGroup = Iec104Shared::serverSettingsGroup(instanceId) + QStringLiteral("/simulation");
    return SettingsService::writeVersionedGroup(
        settingsGroup, Iec104Shared::ServerSimulationSettingsVersion, toMap());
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
                : point.value + (random.generateDouble() * 2 - 1) * width
                    * (options.measurementAmplitudePercent / 100.0);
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
    m_roundRows.clear();
    if (time >= m_nextStatus) {
        m_nextStatus = time + m_options.statusChangeIntervalMs;
        m_roundRows = selectRows(m_statuses, m_options.statusChangePercent, m_random);
    }
    if (time >= m_nextMeasurement) {
        // 同时到期的一并编排，避免遥信批次耗时较长时遥测一直得不到更新。
        m_roundRows += selectRows(m_measurements, m_options.measurementChangePercent, m_random);
        m_nextMeasurement = time + m_options.measurementIntervalMs;
    }
    if (m_roundRows.isEmpty()) {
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
