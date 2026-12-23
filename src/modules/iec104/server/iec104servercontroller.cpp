#include "iec104servercontroller.h"

#include "iec104clipboard.h"
#include "iec104connectionvalidation.h"
#include "iec104corecontract.h"
#include "iec104languagenotifier.h"
#include "iec104logrecords.h"
#include "iec104settings.h"

#include <powercomm/iec104/iec104monitor.h>

#include <QFileInfo>
#include <QTimer>

#include <cmath>

using PowerComm::Iec104::Iec104Server;

namespace {
// 四遥类型编号在控制器内以 int 参与比较，取值统一来自共享层的具名常量。
constexpr int pointYx = Iec104Shared::toValue(Iec104Shared::PointType::Yx);
constexpr int pointYc = Iec104Shared::toValue(Iec104Shared::PointType::Yc);
constexpr int pointYk = Iec104Shared::toValue(Iec104Shared::PointType::Yk);
constexpr int pointYt = Iec104Shared::toValue(Iec104Shared::PointType::Yt);
constexpr int pointCounter = Iec104Shared::toValue(Iec104Shared::PointType::Counter);

// 写回 Core 点快照用的是 104 数据点 TypeId，与产品侧四遥编号不是同一套取值：
// 遥信 M_SP_NA_1 = 1，遥测 M_ME_NC_1 = 13。
constexpr quint8 coreTypeStatus = PowerComm::Iec104::toValue(PowerComm::Iec104::TypeId::SinglePoint);
constexpr quint8 coreTypeMeasurement =
    PowerComm::Iec104::toValue(PowerComm::Iec104::TypeId::ShortFloatMeasured);
constexpr quint8 coreTypeTimedStatus =
    PowerComm::Iec104::toValue(PowerComm::Iec104::TypeId::SinglePointWithCp56);

int commandPointTypeForTypeId(int typeId)
{
    const int base = typeId >= 58 && typeId <= 64 ? typeId - 13 : typeId;
    return base >= 47 && base <= 50 ? pointYt : pointYk;
}

bool isKnownBusinessDataType(int typeId)
{
    // Core 公共枚举未覆盖所有过程信息类型；未列出的类型保守地不作结论。
    using PowerComm::Iec104::TypeId;
    switch (typeId) {
    case int(TypeId::SinglePoint): case int(TypeId::DoublePoint):
    case int(TypeId::StepPosition): case int(TypeId::BitString):
    case int(TypeId::NormalizedMeasured): case int(TypeId::ScaledMeasured):
    case int(TypeId::ShortFloatMeasured): case int(TypeId::IntegratedTotals):
    case int(TypeId::IntegratedTotalsWithCp24): case int(TypeId::PackedStatus):
    case int(TypeId::NormalizedWithoutQuality): case int(TypeId::SinglePointWithCp56):
    case int(TypeId::DoublePointWithCp56): case int(TypeId::ShortFloatMeasuredWithCp56):
    case int(TypeId::IntegratedTotalsWithCp56):
        return true;
    default:
        return false;
    }
}
}

Iec104ServerController::Iec104ServerController(QObject *parent)
    : Iec104ServerController(QString(), parent)
{
}

Iec104ServerController::Iec104ServerController(const QString &instanceId, QObject *parent)
    : QObject(parent), m_instanceId(instanceId), m_importer(this),
      m_server(this), m_points(this), m_filter(this),
      m_sessions(this), m_log(this), m_conformanceMatrix(this), m_simulation(this)
{
    m_filter.setSourceModel(&m_points);
    m_feedbackFilter.setSourceModel(&m_points);
    // 后台站也会收到命令，收起时机不能依赖当前页面绑定的抽屉。
    m_commandDismissTimer.setSingleShot(true);
    m_commandDismissTimer.setInterval(1500);
    connect(&m_commandDismissTimer, &QTimer::timeout, this, &Iec104ServerController::dismissCommand);
    initializeSimulation();
    // 语言切换走共享通知源，避免每端各装一个全局事件过滤器。
    if (auto *notifier = Iec104Shared::LanguageNotifier::instance()) {
        connect(notifier, &Iec104Shared::LanguageNotifier::languageChanged, this, [this] {
            updateLogDisplayName();
            emit stateChanged();
            emit commandStateChanged();
            emit pointsChanged();
        });
    }
    // 排查结论依赖监听状态、会话、点表与上送计数：任一变化都重新判定。
    connect(this, &Iec104ServerController::stateChanged,
            this, [this] { refreshTriage(); });
    connect(this, &Iec104ServerController::sessionsChanged,
            this, [this] {
        // 指定会话消失后必须重新选择，不能因行号重排而改发其他会话或广播。
        if (m_sendTargetKey != QStringLiteral("0") && !m_sessions.isActive(m_sendTargetKey.toULongLong()))
            setSendTargetKey({});
        refreshTriage();
    });
    connect(this, &Iec104ServerController::pointsChanged,
            this, [this] { refreshTriage(); });
    connect(this, &Iec104ServerController::statisticsChanged,
            this, [this] { refreshTriage(); });
    connect(&m_importer, &Iec104PointImporter::loadingChanged, this, &Iec104ServerController::importChanged);
    connect(&m_importer, &Iec104PointImporter::exampleSaved,
            this, &Iec104ServerController::examplePointTableSaved);
    connect(&m_importer, &Iec104PointImporter::completed, this, [this](const Iec104PointImportResult &result) {
        if (m_restoringPointTable && result.sourceMissing) {
            // 自动恢复找不到文件时静默保留空表，手工导入同一路径仍报告错误。
            m_restoringPointTable = false;
            m_pendingPointTablePath.clear();
            m_importMessage.clear();
            return;
        }
        if (!m_restoringPointTable && !result.encodingWarning.isEmpty())
            emit importEncodingWarning(result.encodingWarning);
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
            // 自动恢复失败不是用户这次操作的错误：不写错误事件，
            // 原因保留在导入消息里，随点表字段的悬浮说明呈现。
            if (!m_restoringPointTable)
                fail(error);
            m_restoringPointTable = false;
            m_pendingPointTablePath.clear();
            emit importChanged();
            emit importFinished(false);
            return;
        }
        m_importApplying = true;
        m_importPoints = result.points;
        m_importControls = result.controls;
        m_importSkippedRows = result.skippedRows;
        m_importOverwrittenRows = result.overwrittenRows;
        m_importBaseSummary = result.baseSummary;
        m_pendingPointTableDigest = result.fileDigest;
        if (!result.generatedPath.isEmpty())
            m_pendingPointTablePath = result.generatedPath;
        const auto previousDigest = Iec104Shared::loadServerPointTableDigest(m_instanceId);
        m_previousFeedbackNotApplied = m_savedPointTablePath == m_pendingPointTablePath
            && !previousDigest.isEmpty() && previousDigest != result.fileDigest
            && !Iec104Shared::loadServerFeedbackMappings(previousDigest, m_instanceId).isEmpty()
            && Iec104Shared::loadServerFeedbackMappings(result.fileDigest, m_instanceId).isEmpty();
        m_importOffset = 0;
        m_importControlOffset = 0;
        resetPointData();
        applyImportBatch();
    });
    updateLogDisplayName();
    connect(this, &Iec104ServerController::stateChanged,
            this, &Iec104ServerController::connectionSummaryChanged);
    connect(this, &Iec104ServerController::sessionsChanged,
            this, &Iec104ServerController::connectionSummaryChanged);
    connect(this, &Iec104ServerController::configurationChanged,
            this, &Iec104ServerController::connectionSummaryChanged);
    connect(&m_log, &CommunicationLogController::scopeFilterChanged,
            this, &Iec104ServerController::connectionSummaryChanged);
    // 无持久化配置时保留成员默认值，不触发一次多余校验。
    // 监听 IP 与公共地址不持久化：保持默认（0.0.0.0 / CA 1），当前会话内经高级配置修改。
    if (Iec104Shared::hasStoredServerOptions(m_instanceId)) {
        const auto options = Iec104Shared::loadServerOptions(m_instanceId);
        if (validateConfiguration(options.port, options.maximumClients)) {
            applyConfiguration(options.port, options.maximumClients);
        } else if (!m_instanceId.isEmpty()) {
            // 保留托管站的异常配置供编辑修复，不能悄悄改用其他站可能已占用的默认端口。
            m_port = options.port;
            m_maximum = options.maximumClients;
        }
        m_interrogation = options.automaticInterrogation;
        m_clockSync = options.clockSync;
    }
    // 设置里只记点表路径：模拟点表数据仍由文件承载，重启后按同一文件重建。
    m_savedPointTablePath = Iec104Shared::loadServerPointTablePath(m_instanceId);
    // 构造期间 QML 尚未绑定，恢复点表放到事件循环首轮，避免信号早于界面。
    if (!m_savedPointTablePath.isEmpty())
        QTimer::singleShot(0, this, &Iec104ServerController::restoreLastPointTable);
    connect(&m_server, &Iec104Server::stateChanged, this, [this](bool running) {
        if (!running || m_phase != Starting) return;
        // Core 的 APDU 计数是对象级累计值：每次开始监听重新取基线，
        // 页面上的“接收/发送 APDU”才是本次监听的收发量。
        m_rxBaseline = m_server.rxCount();
        m_txBaseline = m_server.txCount();
        // 真正进入监听才清掉上一次的启动失败记录。
        m_startError.clear();
        setPhase(Listening);
    });
    connect(&m_server, &Iec104Server::startFailed, this, [this](const PowerComm::Error &error) {
        if (!error.isError())
            return;
        m_conformanceMatrix.finishCase();
        m_listenerError = error.message.isEmpty()
            ? tr("IEC104 错误（错误码 %1）").arg(int(error.code)) : error.message;
        setPhase(Stopped);
        // 只有启动动作本身的失败才进入排查的第 1 步结论。
        m_startError = m_listenerError;
        fail(m_listenerError, &error);
    });
    connect(&m_server, &Iec104Server::stopped, this, [this] {
        m_conformanceMatrix.finishCase();
        // stopped 是本地监听关闭的确认；仅补齐尚在模型中的会话，
        // 不把旧代次回调过滤造成的空白误写成对端主动断开。
        for (int row = 0; row < m_sessions.rowCount(); ++row) {
            const auto index = m_sessions.index(row, 0);
            logSessionEvent(index.data(Iec104ServerSessionModel::SessionKeyRole).toULongLong(),
                index.data(Iec104ServerSessionModel::EndpointRole).toString(),
                QStringLiteral("closed"), tr("本地已停止监听，会话已关闭"),
                QStringLiteral("listenerStopped"));
        }
        m_sessions.clear();
        m_sessionsWithBusinessData.clear();
        m_pendingSubmissions.clear();
        setPhase(Stopped);
        emit sessionsChanged();
        emit pointsChanged();
        dismissCommand();
    });
    connect(&m_server, &Iec104Server::sessionOpened, this, [this](quint64 id, const QString &endpoint) {
        m_sessionsWithBusinessData.remove(id);
        m_sessions.add(id, endpoint);
        logSessionEvent(id, endpoint, QStringLiteral("connected"), tr("客户端 TCP 连接已建立"));
        emit sessionsChanged();
    });
    connect(&m_server, &Iec104Server::sessionClosed, this, [this](quint64 id) {
        const QString endpoint = sessionEndpoint(id);
        m_conformanceMatrix.observeSession(id, false);
        m_conformanceMatrix.observeSessionClosed(id, running());
        m_sessions.remove(id);
        m_sessionsWithBusinessData.remove(id);
        m_commandCaptures.remove(id);
        logSessionEvent(id, endpoint, QStringLiteral("closed"), tr("客户端 TCP 连接已断开"));
        emit sessionsChanged();
    });
    connect(&m_server, &Iec104Server::sessionActiveChanged, this, [this](quint64 id, bool active) {
        m_conformanceMatrix.observeSession(id, active);
        m_sessions.setActive(id, active);
        if (!active)
            m_sessionsWithBusinessData.remove(id);
        logSessionEvent(id, sessionEndpoint(id),
                        active ? QStringLiteral("active") : QStringLiteral("inactive"),
                        active ? tr("链路激活（STARTDT 确认）") : tr("链路去激活（STOPDT）"));
        emit sessionsChanged();
    });
    connect(&m_server, &Iec104Server::diagnosticOccurred, this,
            [this](const PowerComm::Iec104::ProtocolDiagnostic &diagnostic) {
        using Reason = PowerComm::Iec104::DiagnosticReason;
        // 同一事实已有带身份的专用回调；按协议枚举去重，不能匹配描述文字。
        switch (diagnostic.reason) {
        case Reason::SessionOpened:
        case Reason::SessionClosed:
        case Reason::SessionActiveChanged:
        case Reason::InterrogationStatus:
        case Reason::CommandStatus:
            return;
        case Reason::ExchangeStarted: {
            const auto kind = static_cast<PowerComm::Iec104::ExchangeKind>(
                diagnostic.context.value(QStringLiteral("exchangeKind")).toInt());
            if (kind == PowerComm::Iec104::ExchangeKind::Command
                || kind == PowerComm::Iec104::ExchangeKind::GeneralInterrogation)
                return;
            break;
        }
        default: break;
        }
        m_status = diagnostic.message;
        m_log.enqueueEvent(Iec104Shared::makeDiagnosticRecord(
            Iec104Shared::LogEndpoint::server(
                diagnostic.sessionId ? QString::number(diagnostic.sessionId) : QString(),
                diagnostic.endpoint, tr("配置监听 %1:%2").arg(m_address).arg(m_port)), diagnostic));
        emit messageChanged();
    });
    connect(&m_server, &Iec104Server::connectionRejected, this,
            [this](const QString &endpoint, const QString &reason) {
        auto record = Iec104Shared::makeEventRecord(
            Iec104Shared::LogEndpoint::server({}, endpoint,
                tr("配置监听 %1:%2").arg(m_address).arg(m_port)),
            QStringLiteral("warning"), QStringLiteral("connection"), tr("连接状态"),
            tr("连接被拒绝：%1").arg(reason));
        record.sourceText = tr("IEC104 Core 连接策略");
        record.detail = reason;
        record.metadata.insert(QStringLiteral("errorSource"), reason);
        m_log.enqueueEvent(std::move(record));
    });
    connect(&m_server, &Iec104Server::iFrameAckTimeout, this,
            [this](quint64 id, const QString &endpoint, int t1Seconds, bool connectionRetained) {
        auto record = Iec104Shared::makeEventRecord(
            Iec104Shared::LogEndpoint::server(id ? QString::number(id) : QString(), endpoint,
                tr("配置监听 %1:%2").arg(m_address).arg(m_port)),
            QStringLiteral("warning"), QStringLiteral("connection"), tr("连接状态"),
            tr("I 帧在 T1（%1 秒）内未收到确认；%2")
                .arg(t1Seconds).arg(connectionRetained ? tr("连接保留") : tr("按策略断开连接")));
        record.sourceText = tr("IEC104 Core I 帧确认超时");
        record.detail = tr("本地发送的 I 帧未在 T1 内收到 IEC104 确认；不能据此判定远端故障。");
        record.metadata.insert(QStringLiteral("t1Seconds"), t1Seconds);
        record.metadata.insert(QStringLiteral("connectionRetained"), connectionRetained);
        m_log.enqueueEvent(std::move(record));
    });
    connect(&m_server, &Iec104Server::interrogationEvent, this, &Iec104ServerController::logInterrogation);
    connect(&m_server, &Iec104Server::frameSent, this, [this] { emit statisticsChanged(); });
    connect(&m_server, &Iec104Server::frameReceived, this, [this] { emit statisticsChanged(); });
    connect(&m_server, &Iec104Server::frameObservedDetailed, this,
            [this](const PowerComm::Iec104::FrameObservation &frame) {
        m_conformanceMatrix.observeFrame(frame.sessionId, frame.endpoint, frame.rawBytes, frame.sent);
        // Core 已解析的过程信息帧才作为本会话发送业务数据的证据。
        // 控制帧、未知类型、未解析帧和已关闭/非活动会话均不能证明上送。
        const auto &description = frame.description;
        if (frame.sent && frame.sessionId && m_sessions.isActive(frame.sessionId)
            && description.format == PowerComm::Iec104::ApduFormat::I
            && description.parseState == PowerComm::Iec104::FrameParseState::Parsed
            && isKnownBusinessDataType(description.typeId)
            && !description.test && !description.negative
            && !description.ioas.isEmpty()
            && !m_sessionsWithBusinessData.contains(frame.sessionId)) {
            m_sessionsWithBusinessData.insert(frame.sessionId);
            refreshTriage();
        }
        // 只使用 Core 精确匹配的交换身份；没有身份的帧保持独立。
        m_log.enqueueFrame(Iec104Shared::makeObservedFrameRecord(
            Iec104Shared::LogEndpoint::server(
                frame.sessionId ? QString::number(frame.sessionId) : QString(), frame.endpoint,
                QStringLiteral("%1:%2").arg(m_address).arg(m_port)),
            frame));
    });
    connect(&m_server, &Iec104Server::commandReceivedDetailed, this,
            [this](const PowerComm::Iec104::ServerCommand &command) {
        m_conformanceMatrix.observeCommandReceived(command);
        m_commandDismissTimer.stop();
        m_commandVisible = true;
        m_commandApplied = false;
        m_commandRejected = false;
        m_commandIoa = int(command.ioa);
        m_commandTypeId = command.typeId;
        m_commandPointType = commandPointTypeForTypeId(command.typeId);
        const auto *point = m_points.point(m_commandIoa);
        m_commandPointName = point ? point->name : QString();
        m_commandValue = command.value;
        m_commandQualifier = command.qualifier;
        m_commandTimestamp = command.timestamp;
        m_commandProtocolStage = command.stage;
        m_commandFailure = PowerComm::Iec104::CommandFailureReason::None;
        m_commandFailureDetail.clear();
        m_commandSessionId = command.sessionId;
        m_commandEndpoint = command.endpoint;
        m_commandKnown = m_controlTypes.contains(m_commandIoa)
            && m_controlTypes.value(m_commandIoa) == m_commandPointType;
        if (!m_commandKnown) {
            m_commandDisplayState = CommandRejectedState;
        } else {
            switch (command.stage) {
            case PowerComm::Iec104::CommandStage::Execute: m_commandDisplayState = CommandReceivedExecute; break;
            case PowerComm::Iec104::CommandStage::Cancel: m_commandDisplayState = CommandReceivedCancel; break;
            case PowerComm::Iec104::CommandStage::Select: m_commandDisplayState = CommandReceivedSelect; break;
            default: m_commandDisplayState = CommandReceivedUnknown; break;
            }
        }
        const auto endpoint = Iec104Shared::LogEndpoint::server(
            QString::number(command.sessionId), command.endpoint,
            QStringLiteral("%1:%2").arg(m_address).arg(m_port));
        m_commandCorrelationId = Iec104Shared::exchangeCorrelationId(
            endpoint, PowerComm::Iec104::ExchangeKind::Command, command.exchangeId);
        if (m_commandCorrelationId.isEmpty())
            m_commandCorrelationId = QStringLiteral("SRV-%1-%2")
                .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMddhhmmsszzz")))
                .arg(++m_commandSequence);
        m_commandCaptures.insert(command.sessionId,
            {m_commandCorrelationId, command.ioa, command.typeId, command.stage, command.exchangeId});
        auto record = Iec104Shared::makeEventRecord(
            endpoint, QStringLiteral("info"),
            QStringLiteral("command"), tr("控制命令"), commandDescription(),
            m_commandCorrelationId);
        record.sourceText = tr("IEC104 服务端命令回调");
        record.metadata.insert(QStringLiteral("requestParameters"),
            tr("IOA %1 · 类型 %2 · 限定词 %3")
                .arg(command.ioa).arg(command.typeId).arg(command.qualifier));
        if (command.timestamp.kind == PowerComm::Iec104::TimestampKind::Cp56Time2a)
            record.metadata.insert(QStringLiteral("commandTimestamp"),
                QDateTime(command.timestamp.date, command.timestamp.time).toString(Qt::ISODateWithMs));
        record.metadata.insert(QStringLiteral("requestState"), tr("收到命令"));
        record.metadata.insert(QStringLiteral("frameAssociationNote"),
            command.exchangeId ? tr("Core 交换身份关联请求及匹配响应")
                               : tr("仅原始请求帧精确关联；缺少交换身份的发送帧保持独立"));
        m_log.enqueueEvent(std::move(record));
        // 兼容没有 monitor 身份的结构化来源，仅回填确切的 RX 请求字节。
        if (!command.exchangeId)
            m_log.attachCorrelationToLastFrame(m_commandCorrelationId, command.frame,
                QStringLiteral("IEC104"), endpoint.channelId, endpoint.sessionId);
        emit commandStateChanged();
    });
    connect(&m_server, &Iec104Server::commandCompletedDetailed, this,
            [this](const PowerComm::Iec104::ServerCommandResult &result) {
        m_conformanceMatrix.observeCommandCompleted(result);
        auto capture = m_commandCaptures.find(result.sessionId);
        const bool attributable = capture != m_commandCaptures.end()
            && commandCaptureMatches(*capture, result);
        const auto endpoint = Iec104Shared::LogEndpoint::server(
            QString::number(result.sessionId), result.endpoint,
            QStringLiteral("%1:%2").arg(m_address).arg(m_port));
        const QString correlation = result.exchangeId
            ? Iec104Shared::exchangeCorrelationId(endpoint, PowerComm::Iec104::ExchangeKind::Command, result.exchangeId)
            : attributable ? capture->correlationId : QString();
        auto record = Iec104Shared::makeEventRecord(
            endpoint, result.accepted ? QStringLiteral("info") : QStringLiteral("error"),
            QStringLiteral("command"), tr("控制命令"), commandCompletionText(result),
            correlation);
        record.sourceText = tr("IEC104 服务端命令结果回调");
        if (attributable
            || (result.failure != PowerComm::Iec104::CommandFailureReason::InvalidCause
                && result.failure != PowerComm::Iec104::CommandFailureReason::InvalidFrame))
            record.metadata.insert(QStringLiteral("requestParameters"),
                tr("IOA %1 · 类型 %2").arg(result.ioa).arg(result.typeId));
        record.metadata.insert(QStringLiteral("requestState"), result.accepted ? tr("已接受") : tr("已拒绝"));
        record.metadata.insert(QStringLiteral("frameAssociationNote"),
            result.exchangeId ? tr("Core 交换身份关联请求及匹配响应")
                              : tr("命令结果来自 Core 结构化回调；缺少交换身份的发送帧保持独立"));
        record.detail = result.reason;
        m_log.enqueueEvent(std::move(record));
        // 长度、公共地址、测试位或传输原因非法的帧不产生“收到命令”事件，
        // 其 IOA 只是载荷前缀的猜测：不得据此改写抽屉中其它命令的状态。
        if (!attributable
            && (result.failure == PowerComm::Iec104::CommandFailureReason::InvalidCause
                || result.failure == PowerComm::Iec104::CommandFailureReason::InvalidFrame))
            return;
        if (!m_commandVisible || result.sessionId != m_commandSessionId) return;
        const int completedPointType = commandPointTypeForTypeId(result.typeId);
        if (result.ioa != 0 && result.ioa != quint32(m_commandIoa)) return;
        if (result.ioa == 0 && completedPointType != m_commandPointType) return;
        if (!result.accepted) {
            m_commandApplied = false;
            m_commandRejected = true;
            m_commandFailure = result.failure;
            m_commandFailureDetail = result.reason;
            m_commandDisplayState = CommandRejectedState;
        } else {
            switch (result.stage) {
            case PowerComm::Iec104::CommandStage::Execute:
                m_commandDisplayState = CommandExecuteConfirmed;
                break;
            case PowerComm::Iec104::CommandStage::Cancel:
                m_commandDisplayState = CommandCancelConfirmed;
                break;
            case PowerComm::Iec104::CommandStage::Select:
                m_commandDisplayState = CommandSelectConfirmed;
                break;
            default:
                m_commandDisplayState = CommandConfirmed;
                break;
            }
        }
        emit commandStateChanged();
        if (result.accepted && completedPointType == m_commandPointType
            && result.stage == PowerComm::Iec104::CommandStage::Cancel)
            m_commandDismissTimer.start();
    });
    connect(&m_server, &Iec104Server::commandAppliedDetailed, this,
            [this](const PowerComm::Iec104::ServerCommandResult &result) {
        m_conformanceMatrix.observeCommandApplied(result);
        auto capture = m_commandCaptures.find(result.sessionId);
        const bool attributable = capture != m_commandCaptures.end()
            && commandCaptureMatches(*capture, result);
        const auto endpoint = Iec104Shared::LogEndpoint::server(
            QString::number(result.sessionId), result.endpoint,
            QStringLiteral("%1:%2").arg(m_address).arg(m_port));
        const QString correlationId = result.exchangeId
            ? Iec104Shared::exchangeCorrelationId(endpoint, PowerComm::Iec104::ExchangeKind::Command, result.exchangeId)
            : attributable ? capture->correlationId : QString();
        m_log.enqueueEvent(Iec104Shared::makeEventRecord(
            endpoint, QStringLiteral("info"), QStringLiteral("command"),
            tr("控制命令"), tr("命令已应用，反馈值已更新"), correlationId));
        if (attributable) m_commandCaptures.erase(capture); // 命令闭环，捕获结束
        if (result.stage == PowerComm::Iec104::CommandStage::Execute
            && result.ioa == quint32(m_conformanceCommandIoa)) {
            if (result.feedbackValue.isValid()) {
                m_conformanceFeedbackValue = result.feedbackValue.toDouble();
                m_conformanceFeedbackQuality = 0;
                const auto *existing = m_points.point(m_conformanceFeedbackIoa);
                if (existing) {
                    auto point = *existing;
                    point.value = m_conformanceFeedbackValue;
                    point.quality = 0;
                    point.pending = true;
                    m_points.upsert(point);
                    emit pointsChanged();
                }
            }
            m_conformanceFeedbackSubmitted = true;
            m_conformanceFeedbackUpdatedAt = QDateTime::currentDateTime()
                                                 .toString(QStringLiteral("HH:mm:ss.zzz"));
            emit conformanceFeedbackChanged();
        }
        if (!m_commandVisible || result.sessionId != m_commandSessionId
            || result.ioa != quint32(m_commandIoa)
            || result.stage != PowerComm::Iec104::CommandStage::Execute)
            return;
        m_commandApplied = true;
        m_commandDisplayState = CommandAppliedState;
        emit commandStateChanged();
        m_commandDismissTimer.start();
    });
    connect(&m_server, &Iec104Server::pointSubmitted, this,
            [this](int ioa, quint64 sessionId, const PowerComm::Error &error) {
        const auto pending = m_pendingSubmissions.find(ioa);
        if (pending == m_pendingSubmissions.end() || pending->sessionId != sessionId)
            return;
        const QString endpoint = pending->endpoint;
        m_pendingSubmissions.erase(pending);
        const QString message = error
            ? tr("IOA %1：%2").arg(ioa).arg(error.message)
            : tr("IOA %1 已提交协议发送队列（不代表对端确认）").arg(ioa);
        if (error)
            m_error = message;
        else
            m_points.markSubmitted(ioa);
        auto record = Iec104Shared::makeEventRecord(
            Iec104Shared::LogEndpoint::server(sessionId ? QString::number(sessionId) : QString(),
                endpoint, tr("配置监听 %1:%2").arg(m_address).arg(m_port)),
            error ? QStringLiteral("error") : QStringLiteral("info"),
            QStringLiteral("submission"), tr("点值上送"), message);
        record.sourceText = tr("IEC104 Core 点值提交结果");
        record.detail = error.message;
        record.metadata.insert(QStringLiteral("ioa"), ioa);
        record.metadata.insert(QStringLiteral("targetScope"),
            sessionId ? QStringLiteral("session") : QStringLiteral("allActiveSessions"));
        record.metadata.insert(QStringLiteral("requestState"), error ? tr("提交失败") : tr("已提交协议发送队列"));
        Iec104Shared::appendErrorMetadata(record, error);
        m_log.enqueueEvent(std::move(record));
        m_status = message;
        emit messageChanged();
        emit pointsChanged();
    });
    connect(&m_server, &Iec104Server::pointUpdateFinished, this,
            [this](quint64 requestId, const PowerComm::Error &error) {
        const auto evidenceAssignment = m_pendingAssignments.constFind(requestId);
        if (evidenceAssignment != m_pendingAssignments.cend() && requestId == m_manualRequest)
            m_conformanceMatrix.observeSubmission(evidenceAssignment->coreType,
                evidenceAssignment->ioa, !error, error.message);
        const bool manual = requestId == m_manualRequest;
        if (manual) {
            m_manualRequest = 0;
            emit manualTestSubmissionFinished(!error);
            if (m_drainingTestEvents) {
                m_drainingTestEvents = false;
                if (!error && !m_cachedTestEvents.isEmpty()) {
                    m_cachedTestEvents.removeFirst();
                    emit cachedTestEventsChanged();
                    if (!m_cachedTestEvents.isEmpty())
                        QTimer::singleShot(0, this, [this] { sendCachedTestEvents(); });
                }
            }
        }
        const auto it = m_pendingAssignments.find(requestId);
        if (it == m_pendingAssignments.end()) return;
        const PendingAssignment assignment = it.value();
        m_pendingAssignments.erase(it);
        emit pointsChanged();
        if (error) {
            fail(tr("IOA %1 赋值上送失败：%2").arg(assignment.ioa).arg(error.message), &error);
            return;
        }
        applyAssignedValue(assignment.ioa, assignment.yxOn, assignment.ycValue,
                           assignment.coreType, assignment.quality, true);
        event(manual ? tr("已提交协议发送队列（不代表对端确认），等待实验室判定") : assignment.test
                  ? tr("IOA %1 已赋值并以测试位（T=1）变位上送").arg(assignment.ioa)
                  : tr("IOA %1 已赋值并立即变位上送").arg(assignment.ioa));
    });
    connect(&m_server, &Iec104Server::pointUpdated, this,
            [this](int ioa, int type, bool on, float value, quint8 quality) {
        const auto *existing = m_points.point(ioa);
        const bool sameAddressControlFeedback = existing && m_controlTypes.contains(ioa)
            && ((existing->type == pointYk && type == pointYx)
                || (existing->type == pointYt && type == pointYc));
        const bool conformanceFeedback = m_conformanceFeedbackIoa > 0
            && ioa == m_conformanceFeedbackIoa
            && ((m_conformanceCommandType == pointYk && type == pointYx)
                || (m_conformanceCommandType == pointYt && type == pointYc));
        if (conformanceFeedback) {
            m_conformanceFeedbackValue = type == pointYc ? double(value) : (on ? 1.0 : 0.0);
            m_conformanceFeedbackQuality = quality;
            m_conformanceFeedbackSubmitted = false;
            emit conformanceFeedbackChanged();
        }
        // Core must not send YK-typed pointUpdated for feedback IOAs;
        // doing so would strip the YK type and break command mapping.
        Q_ASSERT(!m_controlTypes.contains(ioa)
                 || (type != pointYk && type != pointYt));
        if (existing && existing->type != type && !sameAddressControlFeedback
            && !conformanceFeedback)
            invalidateControlMappingForFeedback(ioa, type);
        auto point = existing ? *existing : Iec104ServerPoint{};
        point.ioa = ioa;
        // 反馈更新只是改值：控制点类型必须保留（YK 行仍为遥控、YT 行仍为遥调），
        // 否则遥调执行一次后行类型翻成遥控，第二次执行的反馈不再被识别。
        point.type = sameAddressControlFeedback ? existing->type : type;
        point.value = type == pointYc ? double(value) : double(on);
        point.quality = quality;
        point.pending = true;
        // 点名保持为空：主站上送产生的新点由模型按当前语言给出“未命名点”，
        // 不把翻译文本固化进点数据。
        if (!m_points.upsert(point)) {
            m_server.removePoint(ioa);
            fail(tr("点表已达到 10000 点上限，已拒绝接收该点"));
        }
        syncControlFeedbackValues(ioa);
        emit pointsChanged();
    });
}

Iec104ServerTriage::Input Iec104ServerController::triageInput() const
{
    Iec104ServerTriage::Input input;
    input.running = running();
    input.busy = busy();
    input.startError = m_startError;
    input.clientCount = clientCount();
    input.activeClientCount = activeClientCount();
    input.maximumClients = maximumClients();
    input.listenPort = listenPort();
    input.pointCount = pointCount();
    input.sentFrames = quint64(sendCount());
    input.receivedFrames = quint64(receiveCount());
    input.sessionsWithBusinessData = m_sessionsWithBusinessData.size();
    return input;
}

QVariantMap Iec104ServerController::triageToMap(
    const Iec104ServerTriage::Verdict &verdict) const
{
    const auto applicabilityText = [](Iec104ServerTriage::Applicability value) {
        switch (value) {
        case Iec104ServerTriage::Applicability::Holds: return QStringLiteral("holds");
        case Iec104ServerTriage::Applicability::DoesNotHold:
            return QStringLiteral("doesNotHold");
        case Iec104ServerTriage::Applicability::Insufficient:
            return QStringLiteral("insufficient");
        }
        return QStringLiteral("insufficient");
    };
    const auto severityText = [](Iec104ServerTriage::Severity value) {
        switch (value) {
        case Iec104ServerTriage::Severity::Ok: return QStringLiteral("ok");
        case Iec104ServerTriage::Severity::Warning: return QStringLiteral("warning");
        case Iec104ServerTriage::Severity::Critical: return QStringLiteral("critical");
        }
        return QStringLiteral("ok");
    };
    const auto stepStateText = [](Iec104ServerTriage::StepState value) {
        switch (value) {
        case Iec104ServerTriage::StepState::Done: return QStringLiteral("done");
        case Iec104ServerTriage::StepState::Failed: return QStringLiteral("failed");
        case Iec104ServerTriage::StepState::Running: return QStringLiteral("running");
        case Iec104ServerTriage::StepState::Skipped: return QStringLiteral("skipped");
        }
        return QStringLiteral("skipped");
    };

    // 服务端五步名称与客户端不同：子站是被动方，点表就绪在上送之前。
    static const QStringList stepNames{tr("监听建立"), tr("主站会话"), tr("数据传输"),
                                       tr("点表就绪"), tr("数据上送")};
    QVariantList steps;
    steps.reserve(verdict.steps.size());
    for (int index = 0; index < verdict.steps.size(); ++index) {
        const auto &step = verdict.steps.at(index);
        steps.append(QVariantMap{
            {QStringLiteral("index"), index},
            {QStringLiteral("name"), stepNames.value(index)},
            {QStringLiteral("state"), stepStateText(step.state)},
            {QStringLiteral("text"), step.text}});
    }

    QVariantList excluded;
    excluded.reserve(verdict.excluded.size());
    for (const auto &item : verdict.excluded) {
        excluded.append(QVariantMap{{QStringLiteral("text"), item.text},
                                    {QStringLiteral("passed"), item.passed}});
    }

    QVariantList sessionEvidence;
    sessionEvidence.reserve(m_sessions.rowCount());
    for (int row = 0; row < m_sessions.rowCount(); ++row) {
        const auto index = m_sessions.index(row, 0);
        const quint64 id = index.data(Iec104ServerSessionModel::SessionKeyRole).toULongLong();
        const bool active = index.data(Iec104ServerSessionModel::ActiveRole).toBool();
        sessionEvidence.append(QVariantMap{
            {QStringLiteral("sessionId"), QString::number(id)},
            {QStringLiteral("endpoint"), index.data(Iec104ServerSessionModel::EndpointRole)},
            {QStringLiteral("active"), active},
            {QStringLiteral("businessDataObserved"), active && m_sessionsWithBusinessData.contains(id)}});
    }

    QVariantMap map;
    map.insert(QStringLiteral("sceneKey"), verdict.sceneKey);
    map.insert(QStringLiteral("title"), Iec104ServerTriage::sceneTitle(verdict.sceneKey));
    map.insert(QStringLiteral("applicability"), applicabilityText(verdict.applicability));
    map.insert(QStringLiteral("severity"), severityText(verdict.severity));
    map.insert(QStringLiteral("where"), verdict.where);
    map.insert(QStringLiteral("headline"), verdict.headline);
    map.insert(QStringLiteral("reason"), verdict.reason);
    map.insert(QStringLiteral("actions"), verdict.actions);
    map.insert(QStringLiteral("excluded"), excluded);
    map.insert(QStringLiteral("steps"), steps);
    map.insert(QStringLiteral("sessionEvidence"), sessionEvidence);
    map.insert(QStringLiteral("boundary"), verdict.boundary);
    return map;
}

QVariantMap Iec104ServerController::triage() const
{
    return triageToMap(Iec104ServerTriage::evaluate(triageInput()));
}

void Iec104ServerController::refreshTriage()
{
    const QVariantMap current = triage();
    if (current == m_publishedTriage)
        return;
    m_publishedTriage = current;
    emit triageChanged();
}

QString Iec104ServerController::triageSceneKey() const
{
    return Iec104ServerTriage::evaluate(triageInput()).sceneKey;
}

QVariantMap Iec104ServerController::triageScene(const QString &sceneKey) const
{
    return triageToMap(Iec104ServerTriage::evaluateScene(sceneKey, triageInput()));
}

QVariantList Iec104ServerController::triageScenes() const
{
    QVariantList scenes;
    for (const QString &key : Iec104ServerTriage::sceneKeys()) {
        scenes.append(QVariantMap{{QStringLiteral("sceneKey"), key},
                                  {QStringLiteral("title"),
                                   Iec104ServerTriage::sceneTitle(key)}});
    }
    return scenes;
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

QString Iec104ServerController::connectionSummary() const
{
    return tr("当前监听 · %1 · TCP 连接 %2 · STARTDT 已激活 %3")
        .arg(stateText()).arg(clientCount()).arg(activeClientCount());
}

QString Iec104ServerController::connectionSummaryDetail() const
{
    QString detail = tr("监听 %1:%2 · 全部在线会话，历史日志筛选不改变实时状态")
        .arg(m_address).arg(m_port);
    if (running() && clientCount() == 0)
        detail += tr(" · 等待客户端 TCP 连接");
    else if (running() && activeClientCount() < clientCount())
        detail += tr(" · %1 个连接尚未激活 STARTDT").arg(clientCount() - activeClientCount());
    if (!m_listenerError.isEmpty())
        detail += tr(" · 监听失败：%1").arg(m_listenerError);
    return detail;
}

QString Iec104ServerController::emptyFrameHint() const
{
    if ((!m_log.channelFilter().isEmpty() && m_log.channelFilter() != QString::fromLatin1(Iec104Shared::ServerChannelId))
        || !m_log.sessionFilter().isEmpty())
        return {};
    if (busy())
        return tr("监听状态正在切换，当前缓存没有 IEC104 APDU；请查看监听事件。");
    if (!running())
        return tr("当前未监听，缓存中没有 IEC104 APDU；请检查监听状态和最近异常。");
    if (clientCount() == 0)
        return tr("监听已启动，正在等待客户端 TCP 连接；收到 IEC104 APDU 后将在此显示。");
    if (activeClientCount() == 0)
        return tr("已有 TCP 连接，尚无已激活的 STARTDT 会话；请查看客户端连接与激活事件。");
    return tr("已有 STARTDT 会话，当前缓存没有 IEC104 APDU；后续收发将在此显示，清空日志不影响监听。");
}

QString Iec104ServerController::commandTypeText() const
{
    switch (m_commandTypeId) {
    case 45: case 58: return tr("单点遥控");
    case 46: case 59: return tr("双点遥控");
    case 47: case 60: return tr("步调节");
    case 48: case 61: return tr("归一化遥调");
    case 49: case 62: return tr("标度化遥调");
    case 50: case 63: return tr("短浮点遥调");
    case 51: case 64: return tr("位串命令");
    default: return QString();
    }
}

QString Iec104ServerController::commandPointName() const
{
    return m_commandPointName.isEmpty() ? tr("未配置点位") : m_commandPointName;
}

QString Iec104ServerController::commandDescription() const
{
    QString stage;
    switch (m_commandProtocolStage) {
    case PowerComm::Iec104::CommandStage::Select: stage = tr("预置"); break;
    case PowerComm::Iec104::CommandStage::Execute: stage = tr("执行"); break;
    case PowerComm::Iec104::CommandStage::Cancel: stage = tr("撤销"); break;
    default: stage = tr("命令"); break;
    }
    const int base = m_commandTypeId >= 58 && m_commandTypeId <= 64
        ? m_commandTypeId - 13 : m_commandTypeId;
    QString value;
    if (base == 45)
        value = m_commandValue.toBool() ? tr("合") : tr("分");
    else if (base == 46)
        value = m_commandValue.toInt() == 2 ? tr("合（2）") : tr("分（1）");
    else if (base == 47)
        value = m_commandValue.toInt() == 2 ? tr("升（2）") : tr("降（1）");
    else if (base == 51)
        value = QStringLiteral("0x%1").arg(m_commandValue.toULongLong(), 8, 16, QLatin1Char('0')).toUpper();
    else
        value = QString::number(m_commandValue.toDouble(), 'g', 8);
    const QString time = m_commandTimestamp.kind == PowerComm::Iec104::TimestampKind::Cp56Time2a
        ? tr("，时标=%1").arg(QDateTime(m_commandTimestamp.date, m_commandTimestamp.time)
                                  .toString(Qt::ISODateWithMs)) : QString();
    return tr("%1%2 IOA=%3，值=%4，限定词=%5%6").arg(commandTypeText(), stage)
        .arg(m_commandIoa).arg(value).arg(m_commandQualifier).arg(time);
}

QString Iec104ServerController::commandFailureText() const
{
    return commandFailureText(m_commandFailure, m_commandFailureDetail);
}

QString Iec104ServerController::commandFailureText(
    PowerComm::Iec104::CommandFailureReason failure, const QString &detail) const
{
    switch (failure) {
    case PowerComm::Iec104::CommandFailureReason::InvalidCause:
        return tr("命令传输原因非法");
    case PowerComm::Iec104::CommandFailureReason::InvalidFrame:
        return tr("命令长度、公共地址或测试位非法");
    case PowerComm::Iec104::CommandFailureReason::NoMatchingSelection:
        return tr("未找到匹配的预置");
    case PowerComm::Iec104::CommandFailureReason::UnknownCommand:
        return tr("控制地址未配置或反馈点无效");
    default:
        return detail;
    }
}

QString Iec104ServerController::commandConfirmationText(
    PowerComm::Iec104::CommandStage stage) const
{
    switch (stage) {
    case PowerComm::Iec104::CommandStage::Select: return tr("预置确认已返回，等待执行");
    case PowerComm::Iec104::CommandStage::Execute: return tr("执行确认已返回，等待反馈值更新");
    case PowerComm::Iec104::CommandStage::Cancel: return tr("撤销确认已返回");
    default: return tr("确认已返回");
    }
}

QString Iec104ServerController::commandCompletionText(
    const PowerComm::Iec104::ServerCommandResult &result) const
{
    if (!result.accepted) {
        const QString reason = commandFailureText(result.failure, result.reason);
        return reason.isEmpty() ? tr("命令已被服务端拒绝") : tr("已拒绝：%1").arg(reason);
    }
    return commandConfirmationText(result.stage);
}

bool Iec104ServerController::commandCaptureMatches(
    const CommandCapture &capture,
    const PowerComm::Iec104::ServerCommandResult &result)
{
    // 优先验证 Core 交换身份，同时保留无 monitor 身份来源的严格匹配边界。
    return result.failure != PowerComm::Iec104::CommandFailureReason::InvalidFrame
        && result.failure != PowerComm::Iec104::CommandFailureReason::InvalidCause
        && (!(capture.exchangeId || result.exchangeId) || capture.exchangeId == result.exchangeId)
        && capture.ioa == result.ioa && capture.typeId == result.typeId
        && capture.stage == result.stage;
}

QString Iec104ServerController::commandStateText() const
{
    switch (m_commandDisplayState) {
    case CommandReceivedSelect: return tr("已收到预置，正在返回确认");
    case CommandReceivedExecute: return tr("已收到执行，等待反馈值更新");
    case CommandReceivedCancel: return tr("已收到撤销，正在返回确认");
    case CommandReceivedUnknown: return tr("已收到命令，正在返回确认");
    case CommandRejectedState: {
        const QString reason = commandFailureText();
        if (reason.isEmpty() && !m_commandKnown)
            return tr("地址未配置，服务端将返回否定确认");
        return reason.isEmpty() ? tr("命令已被服务端拒绝") : tr("已拒绝：%1").arg(reason);
    }
    case CommandSelectConfirmed:
        return commandConfirmationText(PowerComm::Iec104::CommandStage::Select);
    case CommandExecuteConfirmed:
        return commandConfirmationText(PowerComm::Iec104::CommandStage::Execute);
    case CommandCancelConfirmed:
        return commandConfirmationText(PowerComm::Iec104::CommandStage::Cancel);
    case CommandConfirmed:
        return commandConfirmationText(PowerComm::Iec104::CommandStage::Unknown);
    case CommandAppliedState: return tr("命令已应用，反馈值已更新");
    default: return QString();
    }
}

void Iec104ServerController::setPhase(Phase phase)
{
    m_phase = phase;
    emit stateChanged();
}
bool Iec104ServerController::fail(const QString &message, const PowerComm::Error *error)
{
    m_error = message;
    logMessage(message, QStringLiteral("error"), error);
    return false;
}
void Iec104ServerController::clearError()
{
    m_error.clear();
    // 用户已经改过参数/导入点表/重新操作：上一次启动失败的原因不再代表当前状态。
    m_startError.clear();
    emit messageChanged();
}

void Iec104ServerController::dismissCommand()
{
    m_commandDismissTimer.stop();
    m_commandCaptures.remove(m_commandSessionId);
    if (!m_commandVisible && m_commandIoa == 0)
        return;
    m_commandVisible = false;
    m_commandApplied = false;
    m_commandRejected = false;
    m_commandKnown = false;
    m_commandIoa = 0;
    m_commandPointType = 0;
    m_commandTypeId = 0;
    m_commandPointName.clear();
    m_commandValue.clear();
    m_commandQualifier = 0;
    m_commandTimestamp = {};
    m_commandProtocolStage = PowerComm::Iec104::CommandStage::Unknown;
    m_commandFailure = PowerComm::Iec104::CommandFailureReason::None;
    m_commandFailureDetail.clear();
    m_commandDisplayState = CommandStateNone;
    m_commandCorrelationId.clear();
    m_commandSessionId = 0;
    m_commandEndpoint.clear();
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
    // 产品操作自己的信息事件；Core 事件使用结构化诊断入口。
    logMessage(message, QStringLiteral("info"));
}

void Iec104ServerController::logInterrogation(const PowerComm::Iec104::ServerInterrogationEvent &event)
{
    m_conformanceMatrix.observeInterrogation(event);
    using Stage = PowerComm::Iec104::InterrogationStage;
    QString state;
    switch (event.stage) {
    case Stage::Received: state = tr("收到总召请求"); break;
    case Stage::Accepted: state = tr("总召请求已接受"); break;
    case Stage::Progress: state = tr("总召应答提交中"); break;
    case Stage::Submitted: state = tr("总召应答已全部提交（不代表对端已收到）"); break;
    case Stage::Rejected: state = tr("总召请求被拒绝"); break;
    case Stage::TimedOut: state = tr("总召应答提交超时"); break;
    case Stage::Aborted: state = tr("总召过程已中断"); break;
    }
    const bool failed = event.stage == Stage::Rejected || event.stage == Stage::TimedOut || event.stage == Stage::Aborted;
    const auto endpoint = Iec104Shared::LogEndpoint::server(event.sessionId ? QString::number(event.sessionId) : QString(), event.endpoint,
        tr("配置监听 %1:%2").arg(m_address).arg(m_port));
    const QString correlation = event.exchangeId
        ? Iec104Shared::exchangeCorrelationId(endpoint, PowerComm::Iec104::ExchangeKind::GeneralInterrogation, event.exchangeId)
        : QStringLiteral("GI-%1-%2").arg(event.sessionId).arg(event.requestId);
    auto record = Iec104Shared::makeEventRecord(endpoint, failed ? QStringLiteral("warning") : QStringLiteral("info"),
        QStringLiteral("interrogation"), tr("总召"), state, correlation);
    record.sourceText = tr("IEC104 Core 总召过程");
    record.detail = event.reason;
    record.metadata.insert(QStringLiteral("requestParameters"),
        tr("CA %1 · QOI %2 · COT %3 · TEST %4 · PN %5")
            .arg(event.commonAddress).arg(event.qoi).arg(event.cause).arg(event.test ? 1 : 0).arg(event.negative ? 1 : 0));
    record.metadata.insert(QStringLiteral("requestState"), state);
    record.metadata.insert(QStringLiteral("elapsedMs"), event.elapsedMs);
    if (event.plannedAsdus > 0) {
        record.metadata.insert(QStringLiteral("submissionProgress"),
            tr("%1 / %2 ASDU（含确认与结束，非网络送达）").arg(event.submittedAsdus).arg(event.plannedAsdus));
        record.metadata.insert(QStringLiteral("pointCount"), event.pointCount);
    }
    if (failed) record.metadata.insert(QStringLiteral("errorSource"), tr("Core 总召处理：%1").arg(event.reason));
    record.metadata.insert(QStringLiteral("frameAssociationNote"),
        event.exchangeId ? tr("Core 交换身份关联请求及匹配响应；提交数量不等于 TX 抓包数量")
                         : tr("仅请求原始帧可精确关联；应答数量来自 Core 提交队列，不等于 TX 抓包数量"));
    if (event.stage == Stage::Received && !event.exchangeId)
        m_log.attachCorrelationToLastFrame(correlation, event.requestFrame,
            QStringLiteral("IEC104"), endpoint.channelId, endpoint.sessionId);
    m_log.enqueueEvent(std::move(record));
    m_status = state;
    emit messageChanged();
}

void Iec104ServerController::logMessage(const QString &message, const QString &severity,
                                        const PowerComm::Error *error)
{
    m_status = message;
    auto record = Iec104Shared::makeEventRecord(
        Iec104Shared::LogEndpoint::server({}, {},
            tr("配置监听 %1:%2").arg(m_address).arg(m_port)), severity, QStringLiteral("server"),
        tr("服务端"), message);
    record.sourceText = tr("IEC104 服务端");
    if (error) {
        record.sourceText = QStringLiteral("IEC104 Core");
        record.detail = error->message;
        Iec104Shared::appendErrorMetadata(record, *error);
    }
    record.metadata.insert(QStringLiteral("connectionState"),
        tr("监听状态：%1（事件时刻，非客户端连接状态）").arg(stateText()));
    m_log.enqueueEvent(std::move(record));
    emit messageChanged();
}

QString Iec104ServerController::sessionEndpoint(quint64 sessionId) const
{
    for (int row = 0; row < m_sessions.rowCount(); ++row) {
        const auto index = m_sessions.index(row, 0);
        if (index.data(Iec104ServerSessionModel::SessionKeyRole).toULongLong() == sessionId)
            return index.data(Iec104ServerSessionModel::EndpointRole).toString();
    }
    return {};
}

void Iec104ServerController::logSessionEvent(quint64 sessionId, const QString &endpoint,
                                              const QString &state, const QString &message,
                                              const QString &closeReason)
{
    auto record = Iec104Shared::makeEventRecord(
        Iec104Shared::LogEndpoint::server(sessionId ? QString::number(sessionId) : QString(),
            endpoint, tr("配置监听 %1:%2").arg(m_address).arg(m_port)),
        QStringLiteral("info"), QStringLiteral("connection"), tr("连接状态"), message);
    record.sourceText = tr("IEC104 Core 会话状态");
    record.metadata.insert(QStringLiteral("sessionState"), state);
    record.metadata.insert(QStringLiteral("connectionState"), message);
    if (!closeReason.isEmpty())
        record.metadata.insert(QStringLiteral("sessionCloseReason"), closeReason);
    m_log.enqueueEvent(std::move(record));
    m_status = message;
    emit messageChanged();
}

void Iec104ServerController::setInstanceName(const QString &name)
{
    m_instanceName = name.trimmed();
    updateLogDisplayName();
}

void Iec104ServerController::updateLogDisplayName()
{
    const QString base = tr("IEC104 服务端通信");
    m_log.setProtocolDisplayName(m_instanceName.isEmpty()
        ? base : base + QStringLiteral(" · ") + m_instanceName);
}

bool Iec104ServerController::validateConfiguration(int port, int maximum)
{
    if (m_phase != Stopped) return fail(tr("请先停止监听再修改参数"));
    if (!Iec104Shared::isValidPort(port)) return fail(tr("端口必须为 1–65535"));
    if (maximum < 1 || maximum > 10) return fail(tr("客户端数必须为 1–10"));
    if (m_validatePort) {
        const QString error = m_validatePort(port);
        if (!error.isEmpty()) return fail(error);
    }
    return true;
}

void Iec104ServerController::applyConfiguration(int port, int maximum)
{
    m_port = port;
    m_maximum = maximum;
    clearError();
    emit configurationChanged();
}

bool Iec104ServerController::copySettingsFrom(const Iec104ServerController &source, int port)
{
    if (m_instanceId.isEmpty() || m_instanceId == QStringLiteral("default")
        || m_instanceId == source.m_instanceId || importing() || !m_savedPointTablePath.isEmpty())
        return fail(tr("只能向新建的服务端复制配置。"));
    if (source.importing()) return fail(tr("请等待源服务端点表导入完成后再复制。"));
    if (!validateConfiguration(port, source.m_maximum)) return false;

    // 新站的分组写完后才发布配置。复制关联时保留原摘要，重读文件后仍须经过内容和类型校验。
    const auto digest = source.m_pointTableDigest.isEmpty()
        ? Iec104Shared::loadServerPointTableDigest(source.m_instanceId) : source.m_pointTableDigest;
    const auto mappings = Iec104Shared::loadServerFeedbackMappings(digest, source.m_instanceId);
    const Iec104Shared::ServerOptions options{port, source.m_maximum,
                                             source.m_interrogation, source.m_clockSync};
    if (!Iec104Shared::saveServerCopy(m_instanceId, options, source.m_simulationOptions.toMap(),
                                     source.m_savedPointTablePath, digest, mappings))
        return fail(tr("配置保存失败，请检查当前用户的配置写入权限。"));
    m_port = port;
    m_maximum = source.m_maximum;
    m_interrogation = source.m_interrogation;
    m_clockSync = source.m_clockSync;
    m_address = source.m_address;
    m_ca = source.m_ca;
    m_caSize = source.m_caSize;
    m_soeEnabled = source.m_soeEnabled;
    m_simulationOptions = source.m_simulationOptions;
    m_savedPointTablePath = source.m_savedPointTablePath;
    clearError();
    emit configurationChanged();
    emit simulationChanged();
    restoreLastPointTable();
    return true;
}

QString Iec104ServerController::applyAdvancedSettings(const QString &listenAddress,
                                                     int commonAddress, int commonAddressSize)
{
    return applyAdvancedSettings(listenAddress, commonAddress, commonAddressSize, m_soeEnabled);
}

QString Iec104ServerController::applyAdvancedSettings(const QString &listenAddress,
                                                     int commonAddress, int commonAddressSize,
                                                     bool soeEnabled)
{
    if (m_phase != Stopped) return tr("请先停止监听，再修改高级参数。");
    QHostAddress host;
    if (!Iec104Shared::parseListenAddress(listenAddress.trimmed(), &host))
        return tr("请输入有效的监听 IPv4 地址；0.0.0.0 表示监听全部网卡。");
    if (!Iec104Shared::isValidCommonAddress(commonAddress))
        return tr("公共地址必须在 0–65535 之间。");
    if (commonAddressSize != 1 && commonAddressSize != 2)
        return tr("公共地址长度必须为 1 或 2 字节。");
    if (commonAddressSize == 1 && commonAddress > 254)
        return tr("1 字节公共地址的站地址必须为 0–254；255 为广播地址。");
    m_address = host.toString();
    m_ca = commonAddress;
    m_caSize = commonAddressSize;
    m_soeEnabled = soeEnabled;
    clearError();
    emit configurationChanged();
    return {};
}

bool Iec104ServerController::start(const QString &port, const QString &maximum)
{
    if (m_phase != Stopped || importing()) return false;
    const int portNumber = port.toInt(), clientLimit = maximum.toInt();
    if (!validateConfiguration(portNumber, clientLimit)) {
        // 排查窗口只认启动结果，这里单独留存。
        m_startError = m_error;
        return false;
    }
    if (!m_conformanceMode && m_points.rowCount() == 0) {
        m_startError = tr("请先导入点表，再启动监听");
        return fail(m_startError);
    }
    applyConfiguration(portNumber, clientLimit);
    // 启动监听即持久化“最后使用”的主参数（端口/客户端数/响应开关）；
    // 写失败不阻断启动，仅记录错误提示。高级配置不持久化。
    if (!Iec104Shared::saveServerOptions({m_port, m_maximum,
                                          m_interrogation, m_clockSync}, m_instanceId))
        fail(tr("监听参数自动保存失败，请检查配置写入权限。"));
    m_server.setServerOptions(m_maximum, true);
    m_server.setCommonAddressSize(m_caSize);
    m_server.setSinglePointEventTimestampEnabled(m_soeEnabled && !m_conformanceMode);
    m_server.setResponseOptions(m_interrogation, m_clockSync);
    m_listenerError.clear();
    setPhase(Starting);
    m_server.start(m_address, m_port, quint16(m_ca));
    return true;
}
void Iec104ServerController::stop()
{
    if (m_phase == Stopped || m_phase == Stopping) return;
    m_conformanceMatrix.finishCase();
    setPhase(Stopping);
    m_pendingSubmissions.clear();
    m_pendingAssignments.clear();
    m_manualRequest = 0;
    m_drainingTestEvents = false;
    m_commandCaptures.clear();
    emit pointsChanged();
    if (simulationActive()) {
        m_stopListenerAfterSimulation = true;
        stopSimulation();
    } else {
        m_server.stop();
    }
}
bool Iec104ServerController::saveConfiguration(const QString &port, const QString &maximum)
{
    const int portNumber = port.toInt(), clientLimit = maximum.toInt();
    if (!validateConfiguration(portNumber, clientLimit)) return false;
    if (!Iec104Shared::saveServerOptions(
            {portNumber, clientLimit, m_interrogation, m_clockSync}, m_instanceId))
        return fail(tr("配置保存失败，请检查当前用户的配置写入权限。"));
    applyConfiguration(portNumber, clientLimit);
    event(tr("监听配置已保存"));
    return true;
}
void Iec104ServerController::setAutomaticInterrogation(bool enabled)
{
    if (m_interrogation == enabled) return;
    m_interrogation = enabled;
    m_server.setResponseOptions(m_interrogation, m_clockSync);
    emit configurationChanged();
    if (!Iec104Shared::saveServerOptions({m_port, m_maximum,
                                          m_interrogation, m_clockSync}, m_instanceId))
        fail(tr("响应设置保存失败，请检查当前用户的配置写入权限。"));
}
void Iec104ServerController::setClockSyncResponse(bool enabled)
{
    if (m_clockSync == enabled) return;
    m_clockSync = enabled;
    m_server.setResponseOptions(m_interrogation, m_clockSync);
    emit configurationChanged();
    if (!Iec104Shared::saveServerOptions({m_port, m_maximum,
                                          m_interrogation, m_clockSync}, m_instanceId))
        fail(tr("响应设置保存失败，请检查当前用户的配置写入权限。"));
}
void Iec104ServerController::disconnectClient(const QString &key)
{
    bool ok = false;
    const quint64 id = key.toULongLong(&ok);
    if (running() && ok && id != 0) m_server.disconnectSession(id);
}

bool Iec104ServerController::showCommandRelatedFrames()
{
    return m_log.navigateToRelatedFrames(
        QStringLiteral("IEC104"), QString::fromLatin1(Iec104Shared::ServerChannelId),
        commandSessionKey(), m_commandCorrelationId);
}

bool Iec104ServerController::triggerConformanceLinkFault(int caseTypeId, int timeoutSeconds)
{
    if (!m_conformanceMode || !running() || busy() || sending())
        return fail(tr("请先启动规约测试监听并等待当前发送完成。"));
    if (caseTypeId != Iec104ConformanceMatrix::LinkBeforeStart
        && caseTypeId != Iec104ConformanceMatrix::LinkReconnect)
        return fail(tr("未知的异常链路用例。"));
    if (timeoutSeconds < 1 || timeoutSeconds > 60)
        return fail(tr("断链判定时限必须在 1–60 秒之间。"));
    if (m_sessions.rowCount() != 1)
        return fail(tr("异常链路测试要求恰好一个主站会话。"));
    const QModelIndex index = m_sessions.index(0, 0);
    const quint64 sessionId = index.data(Iec104ServerSessionModel::SessionKeyRole)
                                  .toString().toULongLong();
    const bool active = m_sessions.isActive(sessionId);
    if (!sessionId || (caseTypeId == Iec104ConformanceMatrix::LinkBeforeStart && active)
        || (caseTypeId == Iec104ConformanceMatrix::LinkReconnect && !active))
        return fail(tr("当前会话的 STARTDT 状态与所选异常链路用例不符。"));
    const QVariantMap configuration{
        {QStringLiteral("sessionId"), QString::number(sessionId)},
        {QStringLiteral("endpoint"), index.data(Iec104ServerSessionModel::EndpointRole).toString()},
        {QStringLiteral("listenAddress"), m_address},
        {QStringLiteral("listenPort"), m_port},
        {QStringLiteral("commonAddress"), m_ca},
        {QStringLiteral("timeoutMs"), timeoutSeconds * 1000}
    };
    if (!m_conformanceMatrix.beginCase(caseTypeId, configuration)
        || !m_conformanceMatrix.markLinkFaultRequested(sessionId, timeoutSeconds * 1000))
        return fail(tr("无法启动异常链路用例。"));
    clearError();
    event(tr("异常链路用例 %1：请求断开会话 %2，判定时限 %3 秒。")
              .arg(m_conformanceMatrix.currentCase().value(QStringLiteral("caseId")).toString())
              .arg(sessionId).arg(timeoutSeconds));
    m_server.disconnectSession(sessionId);
    return true;
}
void Iec104ServerController::invalidateControlMappingForFeedback(int feedbackIoa,
                                                                 int actualPointType)
{
    for (int commandIoa : m_feedbackCommands.values(feedbackIoa)) {
        const int type = m_controlTypes.value(commandIoa, 0);
        if (!type || actualPointType == (type == pointYt ? pointYc : pointYx)) continue;
        m_server.removeCommandMapping(commandIoa, type);
        m_controlTypes.remove(commandIoa);
        event(tr("反馈 IOA %1 的类型已变化，已撤销命令 IOA %2 的控制允许项。")
                  .arg(feedbackIoa).arg(commandIoa));
    }
    int commandIoa = feedbackIoa;
    int commandType = m_controlTypes.value(commandIoa, 0);
    if (feedbackIoa == m_conformanceFeedbackIoa && m_conformanceCommandIoa > 0) {
        commandIoa = m_conformanceCommandIoa;
        commandType = m_conformanceCommandType;
        const int required = m_conformanceFeedbackTypeId == 1 || m_conformanceFeedbackTypeId == 3
            ? pointYx : pointYc;
        if (actualPointType == required) return;
        m_server.removeTypedCommandMapping(commandIoa, quint8(m_conformanceCommandTypeId));
        m_controlTypes.remove(commandIoa);
        return;
    }
    if (commandType == 0) return;
    const int requiredFeedbackType = commandType == pointYt ? pointYc : pointYx;
    if (actualPointType == requiredFeedbackType) return;
    m_server.removeCommandMapping(commandIoa, commandType);
    m_controlTypes.remove(commandIoa);
    // 撤销必须留痕：否则现场只能看到遥控点悄悄变成遥信/遥测，
    // 主站随后下发会被判为“控制地址未配置”，却查不到原因。
    event(tr("反馈 IOA %1 的点类型为%2，与命令 IOA %3 的%4要求不符：已撤销该控制允许项")
              .arg(feedbackIoa)
              .arg(Iec104ServerPointModel::pointTypeText(actualPointType))
              .arg(commandIoa)
              .arg(commandType == pointYt ? tr("遥调") : tr("遥控")));
}
void Iec104ServerController::searchFeedbackPoints(int commandIoa, const QString &text)
{
    const auto *command = m_points.point(commandIoa);
    const int type = command ? command->type : 0;
    m_feedbackFilter.setCriteria(type == pointYk ? pointYx : type == pointYt ? pointYc : 0,
                                 text);
}

QVariantMap Iec104ServerController::feedbackMapping(int commandIoa) const
{
    const int feedbackIoa = m_feedbackMappings.value(commandIoa, commandIoa);
    const auto *feedback = m_points.point(feedbackIoa);
    const auto *command = m_points.point(commandIoa);
    const int type = command ? command->type : 0;
    const bool configured = m_feedbackMappings.contains(commandIoa);
    const bool valid = !configured || (feedback && feedback->imported && m_controlTypes.contains(commandIoa)
        && feedback->type == (type == pointYk ? pointYx : pointYc));
    return {{QStringLiteral("configured"), configured},
            {QStringLiteral("valid"), valid},
            {QStringLiteral("ioa"), feedbackIoa},
            {QStringLiteral("ioaText"), Iec104Shared::formatIoa(quint32(feedbackIoa))},
            {QStringLiteral("pointNo"), feedback ? feedback->pointNo : -1},
            {QStringLiteral("name"), feedback ? feedback->name : QString()},
            {QStringLiteral("value"), feedback ? feedback->value : 0.0}};
}

bool Iec104ServerController::persistFeedbackMappings(const QHash<int, int> &mappings)
{
    QVariantList entries;
    for (auto it = mappings.cbegin(); it != mappings.cend(); ++it)
        entries.append(QVariantMap{{QStringLiteral("commandIoa"), it.key()},
                                   {QStringLiteral("feedbackIoa"), it.value()}});
    return Iec104Shared::saveServerFeedbackMappings(m_pointTableDigest, entries, m_instanceId);
}

bool Iec104ServerController::setFeedbackMapping(int commandIoa, int feedbackIoa)
{
    const auto *command = m_points.point(commandIoa);
    const int type = command ? command->type : 0;
    if (importing() || !command || !command->imported || (type != pointYk && type != pointYt)
        || m_pointTableDigest.isEmpty())
        return fail(tr("当前控制点不可配置反馈关联。"));
    if (feedbackIoa != 0) {
        const auto *feedback = m_points.point(feedbackIoa);
        if (!feedback || !feedback->imported || feedback->type != (type == pointYk ? pointYx : pointYc))
            return fail(tr("请选择点表中类型匹配的反馈点。"));
    }
    auto mappings = m_feedbackMappings;
    if (feedbackIoa == 0) mappings.remove(commandIoa);
    else mappings.insert(commandIoa, feedbackIoa);
    if (!persistFeedbackMappings(mappings))
        return fail(tr("反馈关联保存失败，原关联未修改。"));
    m_feedbackMappings = mappings;
    m_feedbackCommands.clear();
    for (auto it = mappings.cbegin(); it != mappings.cend(); ++it)
        m_feedbackCommands.insert(it.value(), it.key());
    const int effectiveIoa = feedbackIoa ? feedbackIoa : commandIoa;
    if (!feedbackIoa)
        m_server.setPointValue(commandIoa, type == pointYk ? pointYx : pointYc,
                               command->value != 0, float(command->value), command->quality, false);
    m_controlTypes.insert(commandIoa, type);
    m_server.setCommandMapping(commandIoa, type, effectiveIoa);
    syncControlFeedbackValues(effectiveIoa);
    clearError();
    event(tr("命令 IOA %1 的反馈关联已设为 IOA %2。")
              .arg(commandIoa).arg(effectiveIoa));
    emit pointsChanged();
    return true;
}

void Iec104ServerController::restoreFeedbackMappings()
{
    int restored = 0;
    int invalid = 0;
    const auto entries = Iec104Shared::loadServerFeedbackMappings(m_pointTableDigest, m_instanceId);
    for (const auto &entry : entries) {
        const auto item = entry.toMap();
        const int commandIoa = item.value(QStringLiteral("commandIoa")).toInt();
        const int feedbackIoa = item.value(QStringLiteral("feedbackIoa")).toInt();
        if (m_feedbackMappings.contains(commandIoa)) {
            ++invalid;
            continue;
        }
        const int type = m_controlTypes.value(commandIoa, 0);
        const auto *command = m_points.point(commandIoa);
        const auto *feedback = m_points.point(feedbackIoa);
        if (!command || command->type != type || (type != pointYk && type != pointYt)
            || !feedback || !feedback->imported || feedback->type != (type == pointYk ? pointYx : pointYc)) {
            if (command && (type == pointYk || type == pointYt)) {
                m_feedbackMappings.insert(commandIoa, feedbackIoa);
                m_feedbackCommands.insert(feedbackIoa, commandIoa);
                m_server.removeCommandMapping(commandIoa, type);
                m_controlTypes.remove(commandIoa);
            }
            ++invalid;
            continue;
        }
        m_feedbackMappings.insert(commandIoa, feedbackIoa);
        m_feedbackCommands.insert(feedbackIoa, commandIoa);
        m_server.setCommandMapping(commandIoa, type, feedbackIoa);
        syncControlFeedbackValues(feedbackIoa);
        ++restored;
    }
    if (restored) event(tr("已恢复 %1 条点表反馈关联。").arg(restored));
    if (invalid) event(tr("%1 条反馈关联的点不存在或类型不匹配，未恢复。").arg(invalid));
}

void Iec104ServerController::syncControlFeedbackValues(int feedbackIoa)
{
    const auto *feedback = m_points.point(feedbackIoa);
    if (!feedback) return;
    const Iec104ServerPoint source = *feedback;
    for (int commandIoa : m_feedbackCommands.values(feedbackIoa)) {
        const auto *control = m_points.point(commandIoa);
        if (!control || !m_controlTypes.contains(commandIoa)
            || source.type != (control->type == pointYk ? pointYx : pointYc)) continue;
        Iec104ServerPoint updated = *control;
        updated.value = source.value;
        updated.quality = source.quality;
        updated.pending = source.pending;
        updated.submittedAt = source.submittedAt;
        m_points.upsert(updated);
    }
}

void Iec104ServerController::selectPoint(int ioa, bool selected)
{
    if (m_points.select(ioa, selected))
        emit pointsChanged();
}
void Iec104ServerController::selectVisible(bool selected)
{
    QList<int> ioas;
    for (int row = 0; row < m_filter.rowCount(); ++row)
        ioas.append(m_filter.index(row, 0).data(Iec104ServerPointModel::IoaRole).toInt());
    if (m_points.selectMany(ioas, selected) > 0)
        emit pointsChanged();
}
void Iec104ServerController::filterPoints(int type)
{
    m_pointFilterType = type;
    m_filter.setType(type);
    emit pointsChanged();
}
QVariantList Iec104ServerController::tabAvailability() const
{
    // 点表中没有该类点时页签置灰；悬浮说明由页面提供。
    return QVariantList{
        m_points.typeCount(1) > 0,
        m_points.typeCount(2) > 0,
        m_points.typeCount(3) > 0,
        m_points.typeCount(4) > 0,
        m_points.typeCount(pointCounter) > 0};
}
void Iec104ServerController::setPointColumnFilter(int column, const QString &text)
{
    m_filter.setColumnFilter(column, text);
    emit pointsChanged();
}
void Iec104ServerController::setSendTargetKey(const QString &key)
{
    if (key == m_sendTargetKey) return;
    if (!key.isEmpty() && key != QStringLiteral("0") && !m_sessions.isActive(key.toULongLong())) return;
    m_sendTargetKey = key;
    emit sendTargetKeyChanged();
}

bool Iec104ServerController::sendSelected(const QString &targetKey)
{
    if (simulationActive()) return fail(tr("请先停止数据模拟，再手工上送。"));
    if (sending()) return false;
    bool ok = false;
    const quint64 id = targetKey.toULongLong(&ok);
    if (!running() || !ok || (id ? !m_sessions.isActive(id) : !activeClientCount()))
        return fail(tr("没有可传输的目标客户端"));
    const auto ioas = m_points.selectedIoas();
    if (ioas.isEmpty() || ioas.size() > 100) return fail(tr("每次请选择 1–100 点上送"));
    return submitPointSnapshots(ioas, id, m_testSubmission);
}

bool Iec104ServerController::submitPointSnapshots(const QList<int> &ioas,
                                                  quint64 sessionId, bool test)
{
    clearError();
    // 提交结果可能晚于 sessionClosed；在受理时保存端点，不能借用之后活动会话的地址。
    const QString endpoint = sessionEndpoint(sessionId);
    for (int ioa : ioas)
        m_pendingSubmissions.insert(ioa, {sessionId, endpoint});
    emit pointsChanged();
    for (int ioa : ioas)
        m_server.sendPoint(ioa, sessionId, test);
    return true;
}

void Iec104ServerController::setTestSubmission(bool enabled)
{
    if (simulationActive()) return;
    if (m_testSubmission == enabled) return;
    m_testSubmission = enabled;
    emit submissionOptionsChanged();
}

bool Iec104ServerController::assignStatusValue(int ioa, bool on, int quality,
                                               bool spontaneous, bool test)
{
    const auto *point = m_points.point(ioa);
    if (!point) return fail(tr("IOA %1 不在点表中，无法赋值。").arg(ioa));
    if (simulationActive() && point->type == pointYx)
        return fail(tr("该点正在自动模拟，请先停止数据模拟再赋值。"));
    if (point->type != pointYx && point->type != pointYk)
        return fail(tr("IOA %1 不是遥信或遥控点，不能赋布尔值。").arg(ioa));
    if (point->type == pointYk) {
        if (!feedbackMapping(ioa).value(QStringLiteral("valid")).toBool())
            return fail(tr("反馈关联无效，请重新选择反馈点。"));
        if (simulationActive() && m_feedbackMappings.contains(ioa))
            return fail(tr("关联反馈点正在自动模拟，请先停止数据模拟再赋值。"));
        ioa = m_feedbackMappings.value(ioa, ioa);
    }
    return assignPointValue(ioa, coreTypeStatus, on, 0.0, quality, spontaneous, test);
}

bool Iec104ServerController::assignMeasurementValue(int ioa, double value, int quality,
                                                    bool spontaneous, bool test)
{
    const auto *point = m_points.point(ioa);
    if (!point) return fail(tr("IOA %1 不在点表中，无法赋值。").arg(ioa));
    if (simulationActive() && point->type == pointYc)
        return fail(tr("该点正在自动模拟，请先停止数据模拟再赋值。"));
    if (point->type != pointYc && point->type != pointYt)
        return fail(tr("IOA %1 不是遥测或遥调点，不能赋数值。").arg(ioa));
    // double 有限不代表能装入短浮点：溢出值会被原样编码进 M_ME_NC_1。
    if (!std::isfinite(float(value)))
        return fail(tr("点值超出短浮点表示范围。"));
    if (point->type == pointYt) {
        if (!feedbackMapping(ioa).value(QStringLiteral("valid")).toBool())
            return fail(tr("反馈关联无效，请重新选择反馈点。"));
        if (simulationActive() && m_feedbackMappings.contains(ioa))
            return fail(tr("关联反馈点正在自动模拟，请先停止数据模拟再赋值。"));
        ioa = m_feedbackMappings.value(ioa, ioa);
    }
    return assignPointValue(ioa, coreTypeMeasurement, false, value, quality, spontaneous, test);
}

bool Iec104ServerController::assignPointValue(int ioa, int coreType, bool yxOn, double ycValue,
                                              int quality, bool spontaneous, bool test)
{
    if (quality < 0 || quality > 0xFF)
        return fail(tr("质量码必须在 0–255 之间。"));
    if (spontaneous && !running())
        return fail(tr("请先启动监听，再立即变位上送。"));
    clearError();
    if (!spontaneous) {
        // 只更新总召数据源：不发报文，主站下次总召才看到该值。
        const int productType = coreType == coreTypeMeasurement ? pointYc : pointYx;
        m_server.setPointValue(ioa, productType, yxOn, float(ycValue), quint8(quality), false);
        applyAssignedValue(ioa, yxOn, ycValue, coreType, quint8(quality), false);
        event(tr("IOA %1 已赋值（未上送），下次总召应答返回该值").arg(ioa));
        return true;
    }
    PowerComm::Iec104::DataUpdate update;
    update.ioa = quint32(ioa);
    update.typeId = quint8(coreType);
    update.value = coreType == coreTypeMeasurement ? QVariant(ycValue) : QVariant(yxOn);
    update.quality = quint8(quality);
    update.test = test;
    const quint64 requestId = m_server.requestPointUpdate(update);
    if (requestId == 0) return fail(tr("赋值参数非法，未上送。"));
    m_pendingAssignments.insert(requestId, {ioa, coreType, yxOn, ycValue, quint8(quality), test});
    emit pointsChanged();
    return true;
}

void Iec104ServerController::applyAssignedValue(int ioa, bool yxOn, double ycValue, int coreType,
                                               quint8 quality, bool markSubmitted)
{
    const auto *existing = m_points.point(ioa);
    if (!existing) return;
    Iec104ServerPoint point = *existing;
    // 赋值只改值：遥控/遥调行保留自身类型，不改写控制允许项。
    point.value = coreType == coreTypeStatus || coreType == coreTypeTimedStatus
        ? double(yxOn) : ycValue;
    point.quality = quality;
    if (markSubmitted) {
        point.pending = false;
        point.submittedAt = QDateTime::currentDateTimeUtc();
    }
    m_points.upsert(point);
    syncControlFeedbackValues(ioa);
    emit pointsChanged();
}

QUrl Iec104ServerController::pointTableFolder() const
{
    const QString directory = Iec104Shared::loadPointTableDirectory();
    return directory.isEmpty() ? QUrl() : QUrl::fromLocalFile(directory);
}

bool Iec104ServerController::examplePointTable() const
{
    return !m_pointTableName.isEmpty() && m_savedPointTablePath == Iec104PointImporter::examplePath();
}

bool Iec104ServerController::canReplacePointTable() const
{
    return m_phase == Stopped && !importing() && !sending() && !simulationActive();
}

void Iec104ServerController::resetPointData()
{
    m_feedbackMappings.clear();
    m_feedbackCommands.clear();
    for (auto it = m_controlTypes.cbegin(); it != m_controlTypes.cend(); ++it)
        m_server.removeCommandMapping(it.key(), it.value());
    m_controlTypes.clear();
    for (int ioa : m_points.ioas())
        m_server.removePoint(ioa);
    // 连续测试数据在模型中只有首个 IOA，Core 还保留其余地址的快照。
    for (int index = 1; index < m_manualTestCount; ++index)
        m_server.removePoint(m_manualTestPointIoa + index);
    m_manualTestPointIoa = 0;
    m_manualTestCount = 0;
    m_pointTableDigest.clear();
    m_points.clear();
    emit pointsChanged();
    clearError();
}

bool Iec104ServerController::clearPointTable()
{
    if (!canReplacePointTable()) return false;
    if (!Iec104Shared::saveServerPointTable({}, {}, m_instanceId))
        return fail(tr("点表配置保存失败，原点表未清空。"));
    m_savedPointTablePath.clear();
    m_pointTableName.clear();
    m_importMessage.clear();
    resetPointData();
    event(tr("已清空点表。"));
    emit importChanged();
    return true;
}

bool Iec104ServerController::saveExamplePointTable(const QUrl &url)
{
    return m_importer.saveExample(url);
}

bool Iec104ServerController::loadExamplePointTable()
{
    if (!canReplacePointTable()) return false;
    m_importMessage = tr("正在解析点表…");
    m_pendingPointTablePath = Iec104PointImporter::examplePath();
    return m_importer.loadExample(Iec104ServerPointModel::MaximumPoints, true);
}

bool Iec104ServerController::importPointTable(const QUrl &url, const QString &encoding)
{
    if (importing()) return false;
    if (!canReplacePointTable()) {
        m_importMessage = tr("请先停止监听，再导入模拟点表。");
        emit importChanged();
        return false;
    }
    m_importMessage = tr("正在解析点表…");
    const QFileInfo fileInfo(url.toLocalFile());
    m_pendingPointTablePath = m_restoringPointTable ? m_savedPointTablePath : fileInfo.absoluteFilePath();
    const bool started = m_importer.load(url, encoding,
                                         Iec104ServerPointModel::MaximumPoints, true, true);
    if (!started) {
        m_pendingPointTablePath.clear();
        return false;
    }
    // 各站并发恢复时不覆盖用户最近一次手动选择的目录。
    if (!m_restoringPointTable)
        Iec104Shared::savePointTableDirectory(fileInfo.absolutePath());
    return true;
}

bool Iec104ServerController::generatePointTable(int statusCount, int measurementCount, int counterCount)
{
    if (!canReplacePointTable()) return false;
    m_importMessage = tr("正在生成点表…");
    return m_importer.generate(statusCount, measurementCount, counterCount);
}

void Iec104ServerController::restoreLastPointTable()
{
    if (m_savedPointTablePath.isEmpty() || importing() || m_points.rowCount() > 0)
        return;
    // 离线网络盘上的存在性检查也可能阻塞，由导入任务在后台判断。
    m_restoringPointTable = true;
    const bool started = m_savedPointTablePath == Iec104PointImporter::examplePath()
        ? loadExamplePointTable() : importPointTable(QUrl::fromLocalFile(m_savedPointTablePath));
    if (!started)
        m_restoringPointTable = false;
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
            point.pointNo = definition.pointNo;
            point.name = definition.name;
            point.unit = definition.unit;
            // 导入的模拟点初值即可用：质量位全清零，总召与自发上送都按有效上送，
            // 避免主站把模拟值一律判为 IV。需要演示无效品质时由赋值弹窗显式选择。
            point.quality = 0;
            point.imported = true;
            m_points.upsert(point);
            if (point.type == pointCounter) {
                // 写入类型化快照，后续启动请求在同一 Core 工作线程中排在点值之后。
                PowerComm::Iec104::DataUpdate update;
                update.ioa = quint32(point.ioa);
                update.typeId = PowerComm::Iec104::toValue(PowerComm::Iec104::TypeId::IntegratedTotals);
                update.value = 0;
                update.spontaneous = false;
                m_server.requestPointUpdate(update);
            } else {
                m_server.setPointValue(point.ioa, point.type, false, 0, 0, false);
            }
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
            point.pointNo = definition.pointNo;
            point.name = definition.name;
            point.unit = definition.unit;
            point.quality = 0;
            point.imported = true;
            if (m_points.point(point.ioa))
                m_server.removePoint(point.ioa);
            m_points.upsert(point);
            const int feedbackType = point.type == pointYt ? pointYc : pointYx;
            // 遥控/遥调行的反馈点同样以有效品质起步，与导入的遥信/遥测保持一致。
            m_server.setPointValue(point.ioa, feedbackType, false, 0, 0, false);
            m_controlTypes.insert(definition.ioa, point.type);
            m_server.setCommandMapping(definition.ioa, point.type, definition.ioa);
        }
        emit pointsChanged();
    }
    if (m_importControlOffset < m_importControls.size()) {
        QTimer::singleShot(0, this, &Iec104ServerController::applyImportBatch);
        return;
    }
    m_pointTableDigest = m_pendingPointTableDigest;
    m_pendingPointTableDigest.clear();
    restoreFeedbackMappings();
    const int importedControls = m_importControls.size();
    const int counters = m_points.typeCount(pointCounter);
    const int importedPoints = m_points.rowCount() - importedControls - counters;
    m_importMessage = tr("已替换点表：%1 个遥信/遥测，%2 个遥控/遥调；初值 0、质量有效。")
        .arg(importedPoints).arg(importedControls);
    if (counters > 0)
        m_importMessage += tr(" 遥脉 %1 点。").arg(counters);
    if (m_importSkippedRows > 0)
        m_importMessage += tr(" 已跳过 %1 行无效数据。").arg(m_importSkippedRows);
    if (m_importOverwrittenRows > 0)
        m_importMessage += tr(" %1 个重复地址采用文件中最后一条。").arg(m_importOverwrittenRows);
    if (!m_importBaseSummary.isEmpty())
        m_importMessage += tr(" %1").arg(m_importBaseSummary);
    if (m_previousFeedbackNotApplied)
        m_importMessage += tr(" 点表内容已变化，旧反馈关联未应用，请重新配置。");
    // 新点表可能没有当前筛选类别的点：回退到第一个非空类别，全部为空时回全部。
    if (m_pointFilterType >= 1 && m_points.typeCount(m_pointFilterType) == 0) {
        int fallback = 0;
        for (int type = 1; type <= pointCounter && fallback == 0; ++type) {
            if (m_points.typeCount(type) > 0)
                fallback = type;
        }
        m_pointFilterType = fallback;
        m_filter.setType(fallback);
        emit pointsChanged();
    }
    m_importPoints.clear();
    m_importControls.clear();
    m_pointTableName = m_pendingPointTablePath == Iec104PointImporter::examplePath()
        ? Iec104PointImporter::exampleName() : QFileInfo(m_pendingPointTablePath).fileName();
    // 整表生效后才记录路径：重启时按同一文件恢复模拟点表。
    m_savedPointTablePath = m_pendingPointTablePath;
    const bool needsSave = !m_restoringPointTable
        || Iec104Shared::loadServerPointTableDigest(m_instanceId) != m_pointTableDigest;
    if (needsSave && !Iec104Shared::saveServerPointTable(
            m_savedPointTablePath, m_pointTableDigest, m_instanceId))
        m_importMessage += tr(" 点表路径保存失败，重启后可能无法恢复当前点表。");
    m_restoringPointTable = false;
    m_pendingPointTablePath.clear();
    m_importApplying = false;
    event(m_importMessage);
    emit importChanged();
    // 分批提交在这里才真正结束：对话框必须在整表生效后再关闭。
    emit importFinished(true);
}
