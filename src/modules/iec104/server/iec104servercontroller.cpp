#include "iec104servercontroller.h"

#include "iec104clipboard.h"
#include "iec104connectionvalidation.h"
#include "iec104logrecords.h"
#include "iec104settings.h"

#include <QCoreApplication>
#include <QEvent>
#include <QFileInfo>
#include <QTimer>

using PowerComm::Iec104::Iec104Server;

// PointType::YK / PointType::YX come from <powercomm/common/pointtype.h> (global namespace).

namespace {
/// 命令关联窗口：覆盖一次命令往返，超时后不再给原始 APDU 打关联号。
constexpr int commandCaptureWindowMs = 2000;
/// 反馈联动到达后的宽限期，用于收齐命令确认与反馈 APDU。
constexpr int commandCaptureGraceMs = 300;

/// Core 在 commandReceived 的 desc 中拼接协议阶段词（撤销/预置/执行），不是本地化
/// 文案。产品层只做显式解码，且识别失败时回退为中性描述，不谎报为"预置"。
enum class CommandStageKind { Select, Execute, Cancel, Unknown };

CommandStageKind commandStageFromDescription(const QString &description)
{
    if (description.contains(QStringLiteral("撤销")))
        return CommandStageKind::Cancel;
    if (description.contains(QStringLiteral("执行")))
        return CommandStageKind::Execute;
    if (description.contains(QStringLiteral("预置")))
        return CommandStageKind::Select;
    return CommandStageKind::Unknown;
}

}

Iec104ServerController::Iec104ServerController(QObject *parent)
    : QObject(parent), m_importer(this), m_server(this), m_points(this), m_filter(this),
      m_sessions(this), m_log(this)
{
    m_filter.setSourceModel(&m_points);
    QCoreApplication::instance()->installEventFilter(this);
    connect(&m_importer, &Iec104PointImporter::loadingChanged, this, &Iec104ServerController::importChanged);
    connect(&m_importer, &Iec104PointImporter::completed, this, [this](const Iec104PointImportResult &result) {
        QString error = result.error;
        if (error.isEmpty()) {
            QSet<int> importedIoas;
            for (const auto &point : result.points)
                importedIoas.insert(point.ioa);
            for (const auto &control : result.controls)
                importedIoas.insert(control.ioa);
            if (importedIoas.size() > Iec104ServerPointModel::MaximumPoints)
                error = tr("导入后超过 10000 点，原表未修改。");
        }
        if (!error.isEmpty()) {
            m_importMessage = error;
            m_pendingPointTableName.clear();
            fail(error);
            emit importChanged();
            return;
        }
        m_importApplying = true;
        m_importPoints = result.points;
        m_importControls = result.controls;
        m_importSkippedRows = result.skippedRows;
        m_importOverwrittenRows = result.overwrittenRows;
        m_importOffset = 0;
        m_importControlOffset = 0;
        for (auto it = m_controlTypes.cbegin(); it != m_controlTypes.cend(); ++it)
            m_server.removeCommandMapping(it.key(), it.value());
        for (int ioa : m_points.ioas())
            m_server.removePoint(ioa);
        m_controlTypes.clear();
        m_points.clear();
        emit pointsChanged();
        clearError();
        applyImportBatch();
    });
    m_log.setProtocolDisplayName(tr("IEC104 服务端通信"));
    m_commandCaptureTimer.setSingleShot(true);
    connect(&m_commandCaptureTimer, &QTimer::timeout, this, [this] {
        m_commandCaptureActive = false;
    });
    // 无持久化配置时保留成员默认值，不触发一次多余校验。
    if (Iec104Shared::hasStoredServerOptions()) {
        const Iec104Shared::ServerOptions options = Iec104Shared::loadServerOptions();
        applyConfiguration(options.address, QString::number(options.port),
                           QString::number(options.commonAddress),
                           QString::number(options.maximumClients));
        m_interrogation = options.automaticInterrogation;
        m_clockSync = options.clockSync;
    }
    connect(&m_server, &Iec104Server::stateChanged, this, [this](bool running) {
        if (running && m_phase == Starting) setPhase(Listening);
    });
    connect(&m_server, &Iec104Server::startFailed, this, [this](const PowerComm::Error &error) {
        setPhase(Stopped);
        fail(error.message);
    });
    connect(&m_server, &Iec104Server::stopped, this, [this] {
        m_sessions.clear();
        m_pendingSubmissions.clear();
        setPhase(Stopped);
        emit sessionsChanged();
        emit pointsChanged();
        dismissCommand();
    });
    connect(&m_server, &Iec104Server::sessionOpened, this, [this](quint64 id, const QString &endpoint) {
        m_sessions.add(id, endpoint);
        emit sessionsChanged();
    });
    connect(&m_server, &Iec104Server::sessionClosed, this, [this](quint64 id) {
        m_sessions.remove(id);
        emit sessionsChanged();
    });
    connect(&m_server, &Iec104Server::sessionActiveChanged, this, [this](quint64 id, bool active) {
        m_sessions.setActive(id, active);
        emit sessionsChanged();
    });
    connect(&m_server, &Iec104Server::eventOccurred, this, &Iec104ServerController::event);
    connect(&m_server, &Iec104Server::frameSent, this, [this] { emit statisticsChanged(); });
    connect(&m_server, &Iec104Server::frameReceived, this, [this] { emit statisticsChanged(); });
    connect(&m_server, &Iec104Server::frameObserved, this,
            [this](quint64 id, const QString &endpoint, const QByteArray &raw, bool sent) {
        m_log.enqueueFrame(Iec104Shared::makeRawFrameRecord(
            Iec104Shared::LogEndpoint::server(
                QString::number(id), endpoint,
                QStringLiteral("%1:%2").arg(m_address).arg(m_port)),
            raw, sent, tr("原始报文"),
            tr("%1 · %2 字节").arg(endpoint).arg(raw.size()),
            m_commandCaptureActive ? m_commandCorrelationId : QString()));
    });
    connect(&m_server, &Iec104Server::commandReceived, this,
            [this](quint8 type, quint32 ioa, const QString &description,
                   const QByteArray &commandFrame) {
        m_commandVisible = true;
        m_commandApplied = false;
        m_commandRejected = false;
        m_commandAwaitingFeedback = false;
        m_commandCaptureActive = true;
        m_commandCaptureTimer.start(commandCaptureWindowMs);
        m_commandIoa = int(ioa);
        m_commandPointType = type == PowerComm::Iec104::toValue(
                                 PowerComm::Iec104::TypeId::ShortFloatSetpoint) ? PointType::YT
                                                                              : PointType::YK;
        m_commandTypeText = m_commandPointType == PointType::YT ? tr("遥调") : tr("遥控");
        const auto *point = m_points.point(m_commandIoa);
        m_commandPointName = point ? point->name : tr("未配置点位");
        m_commandDescription = description;
        m_commandKnown = m_controlTypes.contains(m_commandIoa)
            && m_controlTypes.value(m_commandIoa) == m_commandPointType;
        if (!m_commandKnown) {
            m_commandStateText = tr("地址未配置，服务端将返回否定确认");
        } else {
            switch (commandStageFromDescription(description)) {
            case CommandStageKind::Execute:
                m_commandStateText = tr("已收到执行，等待反馈值更新");
                break;
            case CommandStageKind::Cancel:
                m_commandStateText = tr("已收到撤销，正在返回确认");
                break;
            case CommandStageKind::Select:
                m_commandStateText = tr("已收到预置，正在返回确认");
                break;
            case CommandStageKind::Unknown:
                m_commandStateText = tr("已收到命令，正在返回确认");
                break;
            }
        }
        m_commandCorrelationId = QStringLiteral("SRV-%1-%2")
            .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMddhhmmsszzz")))
            .arg(++m_commandSequence);
        m_log.enqueueEvent(Iec104Shared::makeEventRecord(
            Iec104Shared::LogEndpoint::server(), QStringLiteral("info"),
            QStringLiteral("command"), tr("控制命令"), description,
            m_commandCorrelationId));
        // 命令帧先于本事件入队且当时还没有关联号：按原始字节补挂到该帧上。
        m_log.attachCorrelationToLastFrame(m_commandCorrelationId, commandFrame);
        emit commandStateChanged();
    });
    connect(&m_server, &Iec104Server::commandCompleted, this,
            [this](quint8 type, quint32 ioa, bool accepted, const QString &reason) {
        if (!m_commandVisible) return;
        // 终态始终对应最近一条命令；用类型与 IOA 过滤迟到的旧命令回报，
        // 非法帧无法解析 IOA 时（ioa=0）按类型匹配。
        const int completedPointType = type == PowerComm::Iec104::toValue(
            PowerComm::Iec104::TypeId::ShortFloatSetpoint) ? PointType::YT : PointType::YK;
        if (ioa != 0 && ioa != quint32(m_commandIoa)) return;
        if (ioa == 0 && completedPointType != m_commandPointType) return;
        if (!accepted) {
            m_commandApplied = false;
            m_commandRejected = true;
            m_commandAwaitingFeedback = false;
            m_commandStateText = reason.isEmpty() ? tr("命令已被服务端拒绝")
                                                  : tr("已拒绝：%1").arg(reason);
        } else {
            switch (commandStageFromDescription(m_commandDescription)) {
            case CommandStageKind::Execute:
                m_commandStateText = tr("执行确认已返回，等待反馈值更新");
                m_commandAwaitingFeedback = true;
                break;
            case CommandStageKind::Cancel:
                m_commandStateText = tr("撤销确认已返回");
                break;
            case CommandStageKind::Select:
                m_commandStateText = tr("预置确认已返回，等待执行");
                break;
            case CommandStageKind::Unknown:
                m_commandStateText = tr("确认已返回");
                break;
            }
        }
        m_log.enqueueEvent(Iec104Shared::makeEventRecord(
            Iec104Shared::LogEndpoint::server(), accepted ? QStringLiteral("info")
                                                          : QStringLiteral("error"),
            QStringLiteral("command"), tr("控制命令"), m_commandStateText,
            m_commandCorrelationId));
        if (m_commandCaptureActive)
            m_commandCaptureTimer.start(commandCaptureGraceMs);
        emit commandStateChanged();
        if (accepted && completedPointType == m_commandPointType
            && commandStageFromDescription(m_commandDescription) == CommandStageKind::Cancel)
            emit commandAutoDismissRequested();
    });
    connect(&m_server, &Iec104Server::pointSubmitted, this,
            [this](int ioa, quint64, const PowerComm::Error &error) {
        if (!m_pendingSubmissions.remove(ioa)) return;
        if (error) fail(tr("IOA %1：%2").arg(ioa).arg(error.message));
        else {
            m_points.markSubmitted(ioa);
            event(tr("IOA %1 已提交协议发送队列（不代表对端确认）").arg(ioa));
        }
        emit pointsChanged();
    });
    connect(&m_server, &Iec104Server::pointUpdated, this,
            [this](int ioa, int type, bool on, float value, quint8 quality) {
        const auto *existing = m_points.point(ioa);
        const bool controlFeedback = existing && m_controlTypes.contains(ioa)
            && ((existing->type == PointType::YK && type == PointType::YX)
                || (existing->type == PointType::YT && type == PointType::YC));
        // Core must not send YK-typed pointUpdated for feedback IOAs;
        // doing so would strip the YK type and break command mapping.
        Q_ASSERT(!m_controlTypes.contains(ioa)
                 || (type != PointType::YK && type != PointType::YT));
        if (existing && existing->type != type && !controlFeedback)
            invalidateControlMappingForFeedback(ioa, type);
        auto point = existing ? *existing : Iec104ServerPoint{};
        point.ioa = ioa;
        // 反馈更新只是改值：控制点类型必须保留（YK 行仍为遥控、YT 行仍为遥调），
        // 否则遥调执行一次后行类型翻成遥控，第二次执行的反馈不再被识别。
        point.type = controlFeedback ? existing->type : type;
        point.value = type == 2 ? double(value) : double(on);
        point.quality = quality;
        point.pending = true;
        if (point.name.isEmpty()) point.name = tr("未命名点");
        if (!m_points.upsert(point)) {
            m_server.removePoint(ioa);
            fail(tr("点表已达到 10000 点上限，已拒绝接收该点"));
        }
        emit pointsChanged();
        if (controlFeedback && m_commandAwaitingFeedback && m_commandVisible
            && m_commandIoa == ioa) {
            m_commandApplied = true;
            m_commandStateText = tr("命令已应用，反馈值已更新");
            m_log.enqueueEvent(Iec104Shared::makeEventRecord(
                Iec104Shared::LogEndpoint::server(), QStringLiteral("info"),
                QStringLiteral("command"), tr("控制命令"), m_commandStateText,
                m_commandCorrelationId));
            emit commandStateChanged();
            emit commandAutoDismissRequested();
            // 反馈联动已到达，命令交互结束：保留一段宽限期收齐尾部 APDU。
            if (m_commandCaptureActive)
                m_commandCaptureTimer.start(commandCaptureGraceMs);
        }
    });
}

QString Iec104ServerController::stateText() const
{
    switch (m_phase) {
    case Starting: return tr("启动中");
    case Listening: return tr("监听中");
    case Stopping: return tr("停止中");
    default: return tr("已停止");
    }
}

bool Iec104ServerController::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == QCoreApplication::instance() && event->type() == QEvent::LanguageChange) {
        m_log.setProtocolDisplayName(tr("IEC104 服务端通信"));
        emit stateChanged();
    }
    return QObject::eventFilter(watched, event);
}
void Iec104ServerController::setPhase(Phase phase)
{
    m_phase = phase;
    emit stateChanged();
}
bool Iec104ServerController::fail(const QString &message)
{
    m_error = message;
    logMessage(message, QStringLiteral("error"));
    return false;
}
void Iec104ServerController::clearError()
{
    m_error.clear();
    emit messageChanged();
}

void Iec104ServerController::dismissCommand()
{
    m_commandCaptureActive = false;
    m_commandCaptureTimer.stop();
    if (!m_commandVisible && m_commandIoa == 0)
        return;
    m_commandVisible = false;
    m_commandApplied = false;
    m_commandRejected = false;
    m_commandKnown = false;
    m_commandAwaitingFeedback = false;
    m_commandCaptureActive = false;
    m_commandIoa = 0;
    m_commandPointType = 0;
    m_commandTypeText.clear();
    m_commandPointName.clear();
    m_commandDescription.clear();
    m_commandStateText.clear();
    m_commandCorrelationId.clear();
    emit commandStateChanged();
}

void Iec104ServerController::copyToClipboard(const QString &text) const
{
    Iec104Shared::copyTextToClipboard(text);
}

QString Iec104ServerController::pointTypeText(int type) const
{
    return Iec104ServerPointModel::pointTypeText(type);
}

void Iec104ServerController::event(const QString &message)
{
    // Core 自己描述的事件按信息记录；产品侧判定的失败统一经 fail() 记为错误级别，
    // 不再用"文本等于当前错误"反推级别。
    logMessage(message, QStringLiteral("info"));
}

void Iec104ServerController::logMessage(const QString &message, const QString &severity)
{
    m_status = message;
    m_log.enqueueEvent(Iec104Shared::makeEventRecord(
        Iec104Shared::LogEndpoint::server(), severity, QStringLiteral("server"),
        tr("服务端"), message));
    emit messageChanged();
}
bool Iec104ServerController::applyConfiguration(const QString &address, const QString &port,
                                               const QString &ca, const QString &maximum)
{
    if (m_phase != Stopped) return fail(tr("请先停止监听再修改参数"));
    QHostAddress host;
    bool portOk = false, caOk = false, maxOk = false;
    const int nextPort = port.toInt(&portOk), nextCa = ca.toInt(&caOk), nextMax = maximum.toInt(&maxOk);
    if (!Iec104Shared::parseListenAddress(address, &host))
        return fail(tr("请输入有效的监听 IPv4 地址"));
    if (!portOk || !Iec104Shared::isValidPort(nextPort)) return fail(tr("端口必须为 1–65535"));
    if (!caOk || !Iec104Shared::isValidCommonAddress(nextCa)) return fail(tr("公共地址必须为 0–65535"));
    if (!maxOk || nextMax < 1 || nextMax > 10) return fail(tr("客户端数必须为 1–10"));
    m_address = host.toString(); m_port = nextPort; m_ca = nextCa; m_maximum = nextMax;
    clearError();
    emit configurationChanged();
    return true;
}
bool Iec104ServerController::start(const QString &address, const QString &port,
                                  const QString &ca, const QString &maximum)
{
    if (m_phase != Stopped || importing()) return false;
    if (!applyConfiguration(address, port, ca, maximum)) return false;
    if (m_points.rowCount() == 0)
        return fail(tr("请先导入点表，再启动监听"));
    // 启动监听即持久化“最后使用”的监听参数；写失败不阻断启动，仅记录错误提示。
    // 保存配置按钮保留，用于不启动监听时预存。
    if (!Iec104Shared::saveServerOptions({m_address, m_port, m_ca, m_maximum,
                                          m_interrogation, m_clockSync}))
        fail(tr("监听参数自动保存失败，请检查配置写入权限。"));
    m_server.setServerOptions(m_maximum, true);
    m_server.setResponseOptions(m_interrogation, m_clockSync);
    setPhase(Starting);
    m_server.start(m_address, m_port, quint16(m_ca));
    return true;
}
void Iec104ServerController::stop()
{
    if (m_phase == Stopped || m_phase == Stopping) return;
    setPhase(Stopping);
    m_pendingSubmissions.clear();
    emit pointsChanged();
    m_server.stop();
}
bool Iec104ServerController::saveConfiguration(const QString &address, const QString &port,
                                              const QString &ca, const QString &maximum)
{
    if (!applyConfiguration(address, port, ca, maximum)) return false;
    const Iec104Shared::ServerOptions options{m_address, m_port, m_ca, m_maximum,
                                             m_interrogation, m_clockSync};
    if (!Iec104Shared::saveServerOptions(options)) {
        return fail(tr("配置保存失败，请检查当前用户的配置写入权限。"));
    }
    event(tr("监听配置已保存"));
    return true;
}
void Iec104ServerController::setAutomaticInterrogation(bool enabled)
{
    m_interrogation = enabled;
    m_server.setResponseOptions(m_interrogation, m_clockSync);
    emit configurationChanged();
}
void Iec104ServerController::setClockSyncResponse(bool enabled)
{
    m_clockSync = enabled;
    m_server.setResponseOptions(m_interrogation, m_clockSync);
    emit configurationChanged();
}
void Iec104ServerController::disconnectClient(const QString &key)
{
    bool ok = false;
    const quint64 id = key.toULongLong(&ok);
    if (running() && ok && id != 0) m_server.disconnectSession(id);
}
void Iec104ServerController::invalidateControlMappingForFeedback(int feedbackIoa,
                                                                 int actualPointType)
{
    const auto it = m_controlTypes.constFind(feedbackIoa);
    if (it == m_controlTypes.cend()) return;
    const int requiredFeedbackType = it.value() == PointType::YT ? PointType::YC : PointType::YX;
    if (actualPointType == requiredFeedbackType) return;
    m_server.removeCommandMapping(feedbackIoa, it.value());
    m_controlTypes.remove(feedbackIoa);
}
void Iec104ServerController::selectPoint(int ioa, bool selected)
{
    m_points.select(ioa, selected);
    emit pointsChanged();
}
void Iec104ServerController::selectVisible(bool selected)
{
    QList<int> ioas;
    for (int row = 0; row < m_filter.rowCount(); ++row)
        ioas.append(m_filter.index(row, 0).data(Iec104ServerPointModel::IoaRole).toInt());
    for (int ioa : ioas) m_points.select(ioa, selected);
    emit pointsChanged();
}
void Iec104ServerController::filterPoints(int type)
{
    m_filter.setType(type);
    emit pointsChanged();
}
void Iec104ServerController::setPointColumnFilter(int column, const QString &text)
{
    m_filter.setColumnFilter(column, text);
    emit pointsChanged();
}
bool Iec104ServerController::sendSelected(const QString &targetKey)
{
    if (sending()) return false;
    bool ok = false;
    const quint64 id = targetKey.toULongLong(&ok);
    if (!running() || !ok || (id ? !m_sessions.isActive(id) : !activeClientCount()))
        return fail(tr("没有可传输的目标客户端"));
    const auto ioas = m_points.selectedIoas();
    if (ioas.isEmpty() || ioas.size() > 100) return fail(tr("每次请选择 1–100 点上送"));
    clearError();
    for (int ioa : ioas) m_pendingSubmissions.insert(ioa);
    emit pointsChanged();
    for (int ioa : ioas) m_server.sendPoint(ioa, id);
    return true;
}

bool Iec104ServerController::importPointTable(const QUrl &url, int addressRule,
                                              const QString &encoding, int pointNoBase)
{
    if (importing()) return false;
    if (m_phase != Stopped || sending()) {
        m_importMessage = tr("请先停止监听，再导入模拟点表。");
        emit importChanged();
        return false;
    }
    m_importMessage = tr("正在解析点表…");
    m_pendingPointTableName = QFileInfo(url.toLocalFile()).fileName();
    const bool started = m_importer.load(url, AddressRule(addressRule), pointNoBase,
                                         encoding,
                                         Iec104ServerPointModel::MaximumPoints, true, true);
    if (!started)
        m_pendingPointTableName.clear();
    return started;
}

void Iec104ServerController::applyImportBatch()
{
    // Bounded GUI commits keep controls responsive while an imported table is applied.
    if (m_importOffset < m_importPoints.size()) {
        const int end = qMin(m_importOffset + 200, int(m_importPoints.size()));
        for (; m_importOffset < end; ++m_importOffset) {
            const auto &definition = m_importPoints.at(m_importOffset);
            Iec104ServerPoint point;
            point.ioa = definition.ioa;
            point.type = definition.type;
            point.name = definition.name;
            point.unit = definition.unit;
            point.quality = 0x80;
            m_points.upsert(point);
            m_server.setPointValue(point.ioa, point.type, false, 0, 0x80, false);
        }
        emit pointsChanged();
    }
    if (m_importOffset < m_importPoints.size()) {
        QTimer::singleShot(0, this, &Iec104ServerController::applyImportBatch);
        return;
    }
    if (m_importControlOffset < m_importControls.size()) {
        const int end = qMin(m_importControlOffset + 200, int(m_importControls.size()));
        for (; m_importControlOffset < end; ++m_importControlOffset) {
            const auto &definition = m_importControls.at(m_importControlOffset);
            Iec104ServerPoint point;
            point.ioa = definition.ioa;
            point.type = definition.type;
            point.name = definition.name;
            point.unit = definition.unit;
            point.quality = 0x80;
            if (m_points.point(point.ioa))
                m_server.removePoint(point.ioa);
            m_points.upsert(point);
            const int feedbackType = point.type == PointType::YT ? PointType::YC : PointType::YX;
            m_server.setPointValue(point.ioa, feedbackType, false, 0, 0x80, false);
            m_controlTypes.insert(definition.ioa, point.type);
            m_server.setCommandMapping(definition.ioa, point.type, definition.ioa);
        }
        emit pointsChanged();
    }
    if (m_importControlOffset < m_importControls.size()) {
        QTimer::singleShot(0, this, &Iec104ServerController::applyImportBatch);
        return;
    }
    const int importedControls = m_controlTypes.size();
    const int importedPoints = m_points.rowCount() - importedControls;
    m_importMessage = tr("已替换点表：%1 个遥信/遥测，%2 个遥控/遥调；初值 0、质量 IV。")
        .arg(importedPoints).arg(importedControls);
    if (m_importSkippedRows > 0)
        m_importMessage += tr(" 已跳过 %1 行无效或零号数据。").arg(m_importSkippedRows);
    if (m_importOverwrittenRows > 0)
        m_importMessage += tr(" %1 个重复地址采用文件中最后一条。").arg(m_importOverwrittenRows);
    m_importPoints.clear();
    m_importControls.clear();
    m_pointTableName = m_pendingPointTableName;
    m_pendingPointTableName.clear();
    m_importApplying = false;
    event(m_importMessage);
    emit importChanged();
}
