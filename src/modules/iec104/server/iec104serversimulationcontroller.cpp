#include "iec104servercontroller.h"

#include "iec104corecontract.h"

using PowerComm::Iec104::Iec104Server;

QString Iec104ServerController::simulationStatus() const
{
    using Simulation = Iec104ServerSimulation;
    QString state;
    switch (m_simulation.state()) {
    case Simulation::Stopped: state = tr("数据模拟已停止"); break;
    case Simulation::Initializing: state = tr("正在初始化模拟数据"); break;
    case Simulation::Stopping: state = tr("正在停止数据模拟"); break;
    case Simulation::Running:
        state = activeClientCount() ? tr("数据模拟运行中") : tr("数据模拟运行中 · 等待主站");
        break;
    }
    return tr("%1 · 已更新 %2 点次 · 本地提交 %3 点次 · 失败 %4 点次")
        .arg(state).arg(m_simulationUpdatedCount).arg(m_simulationSubmittedCount)
        .arg(m_simulationFailedCount);
}

void Iec104ServerController::initializeSimulation()
{
    m_simulationOptions = Iec104ServerSimulationOptions::load(m_instanceId);
    m_simulationSendTimer.setSingleShot(true);
    connect(&m_simulationSendTimer, &QTimer::timeout,
            this, &Iec104ServerController::sendNextSimulationPoint);
    connect(this, &Iec104ServerController::sessionsChanged,
            this, &Iec104ServerController::simulationChanged);
    connect(&m_simulation, &Iec104ServerSimulation::stateChanged, this, [this] {
        emit simulationChanged();
        if (m_simulation.state() != Iec104ServerSimulation::Stopped) return;
        event(tr("数据模拟已停止：本地提交 %1 点次，失败 %2 点次。")
                  .arg(m_simulationSubmittedCount).arg(m_simulationFailedCount));
        if (m_stopListenerAfterSimulation) {
            m_stopListenerAfterSimulation = false;
            m_server.stop();
        }
    });
    connect(&m_simulation, &Iec104ServerSimulation::calculationFailed, this,
            [this](const QString &message) { fail(message); });
    connect(&m_simulation, &Iec104ServerSimulation::batchReady,
            this, &Iec104ServerController::beginSimulationBatch);
    connect(&m_server, &Iec104Server::pointUpdateFinished, this,
            [this](quint64 requestId, const PowerComm::Error &error) {
        const auto it = m_simulationUpdates.find(requestId);
        if (it == m_simulationUpdates.end()) return;
        const auto point = m_simulationBatch.at(it.value());
        m_simulationUpdates.erase(it);
        if (error) {
            ++m_simulationFailedCount;
            m_simulationUpdateFailed = true;
            m_simulationBatchError = error.message;
        } else {
            m_simulationValues.insert(point.ioa, point.value);
            ++m_simulationUpdatedCount;
        }
        if (m_simulationUpdates.isEmpty()) finishSimulationUpdates();
    });
    connect(&m_server, &Iec104Server::pointSubmitted, this,
            [this](int ioa, quint64 sessionId, const PowerComm::Error &error) {
        if (sessionId != 0 || !m_simulationSubmissions.remove(ioa)) return;
        if (error) {
            ++m_simulationFailedCount;
            m_simulationBackoffUntil = m_simulationClock.elapsed() + 1000;
            m_simulationBatchError = error.message;
        } else {
            m_simulationSubmitted.insert(ioa);
            ++m_simulationSubmittedCount;
        }
        if (m_simulationSendCursor >= m_simulationSendQueue.size()
            || m_simulation.state() == Iec104ServerSimulation::Stopping) {
            finishSimulationBatch();
        } else {
            // Core 的即时发送受 APCI 窗口约束；每次结算后让出协议 tick 与确认时间，
            // 而不是在同一事件循环把整批挤入发送窗口。
            m_simulationSendTimer.start(error ? 1000 : 10);
        }
    });
    // 非正常停止也必须释放在途批次：Core 的代次过滤可能不再交付其旧回调。
    connect(&m_server, &Iec104Server::stopped, this, [this] {
        m_stopListenerAfterSimulation = false;
        m_simulationUpdates.clear();
        m_simulationSubmissions.clear();
        m_simulationBatch.clear();
        m_simulationSendQueue.clear();
        m_simulationSendTimer.stop();
        m_simulation.stop();
        m_simulation.completeBatch();
    });
}

bool Iec104ServerController::saveSimulationOptions(const QVariantMap &options)
{
    if (simulationActive()) return fail(tr("数据模拟正在运行或停止中。"));
    Iec104ServerSimulationOptions parsed;
    if (!Iec104ServerSimulationOptions::fromMap(options, &parsed))
        return fail(tr("请检查模拟范围和周期：上下限须为有限短浮点数且下限不大于上限，"
                       "遥测周期为 1–60 秒，遥信间隔为 1–3600 秒，变化比例为 1–100% 的整数，"
                       "遥测波动幅度为量程的 0–100%。"));
    if (!parsed.save(m_instanceId)) return fail(tr("模拟参数保存失败，请检查设置存储是否可写。"));
    clearError();
    m_simulationOptions = parsed;
    emit simulationChanged();
    return true;
}

bool Iec104ServerController::startSimulation(const QVariantMap &options)
{
    if (simulationActive()) return fail(tr("数据模拟正在运行或停止中。"));
    if (!running() || busy() || importing() || sending() || m_conformanceMode)
        return fail(tr("请先在模拟服务端启动监听，并等待当前操作完成。"));
    if (m_points.typeCount(int(Iec104Shared::PointType::Yx)) == 0
        && m_points.typeCount(int(Iec104Shared::PointType::Yc)) == 0)
        return fail(tr("当前点表没有可模拟的遥信或遥测点。"));
    Iec104ServerSimulationOptions parsed;
    if (!Iec104ServerSimulationOptions::fromMap(options, &parsed))
        return fail(tr("请检查模拟范围和周期：上下限须为有限短浮点数且下限不大于上限，"
                       "遥测周期为 1–60 秒，遥信间隔为 1–3600 秒，变化比例为 1–100% 的整数，"
                       "遥测波动幅度为量程的 0–100%。"));
    clearError();
    m_simulationOptions = parsed;
    m_simulationTest = m_testSubmission;
    m_simulationUpdatedCount = m_simulationSubmittedCount = m_simulationFailedCount = 0;
    m_simulationBackoffUntil = 0;
    m_simulationClock.start();
    m_simulationSummaryClock.start();
    if (!parsed.save(m_instanceId))
        fail(tr("模拟参数保存失败，本次模拟继续运行。"));
    event(tr("开始全点表数据模拟，向所有活动主站上送（COT=3，T=%1）。")
              .arg(m_simulationTest ? 1 : 0));
    return m_simulation.start(m_points.snapshot(), parsed);
}

void Iec104ServerController::stopSimulation()
{
    m_simulation.stop();
    if (!m_simulationBatch.isEmpty() && m_simulationUpdates.isEmpty()
        && m_simulationSubmissions.isEmpty()) {
        m_simulationSendTimer.stop();
        finishSimulationBatch();
    }
}

void Iec104ServerController::beginSimulationBatch(
    const QVector<Iec104ServerSimulationPoint> &points)
{
    m_simulationBatch = points;
    m_simulationValues.clear();
    m_simulationSubmitted.clear();
    m_simulationBatchError.clear();
    m_simulationUpdateFailed = false;
    m_simulationSendQueue.clear();
    m_simulationSendCursor = 0;
    for (int i = 0; i < points.size(); ++i) {
        const auto &point = points.at(i);
        const auto *current = m_points.point(point.ioa);
        if (!current || current->type != point.type) {
            m_simulationUpdateFailed = true;
            m_simulationBatchError = tr("模拟点表发生变化，请重新启动数据模拟。");
            ++m_simulationFailedCount;
            continue;
        }
        PowerComm::Iec104::DataUpdate update;
        update.ioa = quint32(point.ioa);
        update.typeId = point.type == int(Iec104Shared::PointType::Yx)
            ? PowerComm::Iec104::toValue(PowerComm::Iec104::TypeId::SinglePoint)
            : PowerComm::Iec104::toValue(PowerComm::Iec104::TypeId::ShortFloatMeasured);
        update.value = point.type == int(Iec104Shared::PointType::Yx)
            ? QVariant(point.value == 1) : QVariant(point.value);
        update.spontaneous = false;
        const quint64 requestId = m_server.requestPointUpdate(update);
        if (requestId) m_simulationUpdates.insert(requestId, i);
        else {
            m_simulationUpdateFailed = true;
            m_simulationBatchError = tr("模拟点值未被 Core 受理。");
            ++m_simulationFailedCount;
        }
    }
    if (m_simulationUpdates.isEmpty()) finishSimulationUpdates();
}

void Iec104ServerController::finishSimulationUpdates()
{
    m_points.applySimulationValues(m_simulationValues);
    for (auto it = m_simulationValues.cbegin(); it != m_simulationValues.cend(); ++it)
        syncControlFeedbackValues(it.key());
    emit pointsChanged();
    if (m_simulationUpdateFailed) m_simulation.stop();
    if (running() && m_simulation.state() != Iec104ServerSimulation::Stopping
        && activeClientCount() > 0) {
        for (const auto &point : m_simulationBatch) {
            if (point.transmit && m_simulationValues.contains(point.ioa))
                m_simulationSendQueue.append(point.ioa);
        }
    }
    sendNextSimulationPoint();
}

void Iec104ServerController::sendNextSimulationPoint()
{
    if (!running() || activeClientCount() == 0
        || m_simulation.state() == Iec104ServerSimulation::Stopping
        || m_simulationSendCursor >= m_simulationSendQueue.size()) {
        finishSimulationBatch();
        return;
    }
    const qint64 wait = m_simulationBackoffUntil - m_simulationClock.elapsed();
    if (wait > 0) {
        m_simulationSendTimer.start(int(wait));
        return;
    }
    const int ioa = m_simulationSendQueue.at(m_simulationSendCursor++);
    m_simulationSubmissions.insert(ioa);
    m_server.sendPoint(ioa, 0, m_simulationTest);
}

void Iec104ServerController::finishSimulationBatch()
{
    m_points.markSubmitted(m_simulationSubmitted);
    if (!m_simulationSubmitted.isEmpty()) emit pointsChanged();
    if (!m_simulationBatchError.isEmpty()) {
        fail(tr("数据模拟：%1；已更新的点值保留。").arg(m_simulationBatchError));
    } else if (m_simulationSummaryClock.elapsed() >= 30000) {
        event(simulationStatus());
        m_simulationSummaryClock.restart();
    }
    m_simulationBatch.clear();
    m_simulationSendQueue.clear();
    m_simulationSendTimer.stop();
    m_simulationValues.clear();
    m_simulationSubmitted.clear();
    emit simulationChanged();
    m_simulation.completeBatch();
}
