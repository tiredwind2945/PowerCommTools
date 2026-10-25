#include "iec104clientcontroller.h"

#include "iec104clipboard.h"
#include "iec104connectionvalidation.h"
#include "iec104corecontract.h"
#include "iec104logrecords.h"
#include "iec104qualityflags.h"
#include "iec104settings.h"

#include <powercomm/common/error.h>
#include <powercomm/iec104/iec104monitor.h>

#include <QHostAddress>
#include <QCoreApplication>
#include <QEvent>
#include <QFileInfo>
#include <QTimer>
#include <QVariantMap>

#include <cmath>

Iec104ClientController::Iec104ClientController(QObject *parent)
    : QObject(parent)
    , m_importer(this)
    , m_client(this)
    , m_dataModel(this)
    , m_filterModel(this)
    , m_log(this)
{
    connect(&m_importer, &Iec104PointImporter::loadingChanged, this, &Iec104ClientController::importChanged);
    connect(&m_importer, &Iec104PointImporter::completed, this, [this](const Iec104PointImportResult &result) {
        if (!result.error.isEmpty()) {
            m_importMessage = result.error;
            if (m_restoringPointTable) {
                // 自动恢复失败不是用户这次操作的错误：只在状态行说明，不写错误事件。
                updateStatusDetail(tr("上次点表恢复失败：%1").arg(result.error));
            } else {
                setErrorText(result.error, false);
            }
        } else {
            QVector<Iec104PointDefinition> definitions = result.points;
            definitions += result.controls;
            m_dataModel.setPointDefinitions(definitions);
            m_pointTableName = m_pendingPointTableName;
            setErrorText({});
            m_importMessage = tr("已导入 %1 个遥信/遥测点、%2 个遥控/遥调点；未回读点显示为待接收。")
                .arg(result.points.size()).arg(result.controls.size());
            if (result.skippedRows > 0)
                m_importMessage += tr(" 已跳过 %1 行无效数据。").arg(result.skippedRows);
            if (result.overwrittenRows > 0)
                m_importMessage += tr(" %1 个重复地址采用文件中最后一条。").arg(result.overwrittenRows);
            if (!result.baseSummary.isEmpty())
                m_importMessage += tr(" %1").arg(result.baseSummary);
            if (m_restoringPointTable)
                m_importMessage = tr("已自动恢复上次点表。%1").arg(m_importMessage);
            // 记住这次成功导入的路径，下次启动直接恢复。
            m_savedPointTablePath = m_pendingPointTablePath;
            Iec104Shared::saveClientPointTablePath(m_savedPointTablePath);
            updateStatusDetail(m_importMessage);
        }
        m_restoringPointTable = false;
        m_pendingPointTableName.clear();
        m_pendingPointTablePath.clear();
        emit importChanged();
    });
    loadConfiguration();
    m_client.setAutoReconnect(m_autoReconnect);
    m_client.setReconnectIntervalMs(m_reconnectIntervalMs);
    // 构造期间 QML 尚未绑定，恢复点表放到事件循环首轮，避免信号早于界面。
    QTimer::singleShot(0, this, [this] { restoreLastPointTable(); });
    QCoreApplication::instance()->installEventFilter(this);
    m_log.setProtocolDisplayName(tr("IEC104 客户端通信"));
    m_filterModel.setSourceModel(&m_dataModel);
    connect(this, &Iec104ClientController::connectionStateChanged,
            this, &Iec104ClientController::connectionSummaryChanged);
    connect(this, &Iec104ClientController::configurationChanged,
            this, &Iec104ClientController::connectionSummaryChanged);
    connect(&m_log, &CommunicationLogController::scopeFilterChanged,
            this, &Iec104ClientController::connectionSummaryChanged);

    connect(&m_client, &PowerComm::Iec104::Iec104Client::stateChanged,
            this, [this](PowerComm::Iec104::Iec104Client::ConnState state) {
        if (state == PowerComm::Iec104::Iec104Client::Connecting) {
            m_retryPending = false;
            ++m_logSession;
            ++m_connectionAttempt;
            m_linkConfirmed = false;
            m_interrogationPending = false;
            m_interrogationCompleted = false;
            m_interrogationFailed = false;
            m_connectionError.clear();
        } else if (state == PowerComm::Iec104::Iec104Client::Connected) {
            m_retryPending = false;
            m_linkConfirmed = true;
            m_connectionError.clear();
        } else {
            m_retryPending = !m_manualDisconnectRequested;
            m_interrogationPending = false;
        }
        logEvent(stateText(), QStringLiteral("info"), QStringLiteral("connection"), tr("连接状态"));
        if (state == PowerComm::Iec104::Iec104Client::Connected) {
            setErrorText({});
            m_statisticsTimer.start();
            QTimer::singleShot(0, this, [this] {
                // 自动总召走同一确定性接口：完成提示只在 generalInterrogationFinished
                // 的报告点给出一次，避免与上一会话的遗留提示叠加。
                if (connected())
                    submitGeneralInterrogation();
            });
        } else {
            m_statisticsTimer.stop();
            m_bitsPerSecond = 0;
            invalidateCommandOnDisconnect();
        }
        emit connectionStateChanged();
        emit statisticsChanged();
    });
    connect(&m_client, &PowerComm::Iec104::Iec104Client::errorOccurred,
            this, [this](const PowerComm::Error &error) {
        if (!error.isError())
            return;
        const QString summary = error.message.isEmpty()
            ? tr("IEC104 错误（错误码 %1）").arg(int(error.code)) : error.message;
        m_connectionError = summary;
        logEvent(summary, QStringLiteral("error"), QStringLiteral("error"), tr("错误"), true, {}, &error);
        updateErrorText(summary);
        emit connectionSummaryChanged();
    });
    // 总召的确定性结果：超时、被对端否定或断链都会带回 Error；成功为空 Error。
    // 之前只依赖 Core 的事件文本，失败时界面上看不出总召没完成。
    connect(&m_client, &PowerComm::Iec104::Iec104Client::generalInterrogationFinished,
            this, [this](quint64 requestId, const PowerComm::Error &error) {
        auto context = m_interrogationLogContexts.find(requestId);
        if (context == m_interrogationLogContexts.end())
            return;
        auto record = std::move(context.value());
        m_interrogationLogContexts.erase(context);
        // Core 先通知断线再完成旧请求；同步状态回调可能已发起新连接。
        // 旧结果仍归入原会话日志，但不能覆盖新连接的界面状态。
        const bool currentSession = record.sessionId == QString::number(m_logSession);
        if (currentSession) {
            m_interrogationPending = false;
            m_interrogationFailed = error.isError();
            if (error.isError()) {
                if (!m_manualDisconnectRequested)
                    m_connectionError = tr("总召失败：%1").arg(error.message);
            } else {
                m_interrogationCompleted = true;
                m_connectionError.clear();
            }
            emit connectionSummaryChanged();
        }
        if (error.isError()) {
            record.summary = tr("总召失败：%1").arg(error.message);
            record.metadata.insert(QStringLiteral("requestState"), tr("失败"));
            record.detail = error.message;
            Iec104Shared::appendErrorMetadata(record, error);
            const QString message = record.summary;
            m_log.enqueueEvent(std::move(record));
            if (currentSession)
                updateErrorText(message);
            return;
        }
        record.severity = QStringLiteral("info");
        record.categoryKey = QStringLiteral("interrogation");
        record.categoryLabel = tr("总召");
        record.summary = tr("总召完成");
        record.metadata.insert(QStringLiteral("requestState"), tr("完成"));
        m_log.enqueueEvent(std::move(record));
        if (!currentSession)
            return;
        setErrorText({});
        updateStatusDetail(tr("总召完成，已接收实时数据 %1 点。").arg(receivedDataCount()));
        emit generalInterrogationCompleted(receivedDataCount());
    });
    connect(&m_client, &PowerComm::Iec104::Iec104Client::diagnosticOccurred,
            this, [this](const PowerComm::Iec104::ProtocolDiagnostic &diagnostic) {
        updateStatusDetail(diagnostic.message);
        auto record = Iec104Shared::makeDiagnosticRecord(
            Iec104Shared::LogEndpoint::client(m_logSession ? QString::number(m_logSession) : QString(),
                diagnostic.endpoint.isEmpty() ? m_logRemoteEndpoint : diagnostic.endpoint, m_logLocalEndpoint),
            diagnostic);
        record.metadata.insert(QStringLiteral("connectionState"), stateText() + tr("（事件时刻）"));
        appendConnectionMetadata(record.metadata);
        m_log.enqueueEvent(std::move(record));
    });
    connect(&m_client, &PowerComm::Iec104::Iec104Client::frameObservedDetailed,
            this, [this](const PowerComm::Iec104::FrameObservation &frame) {
        logFrame(frame);
        m_bytesSinceLastTick += static_cast<quint64>(frame.rawBytes.size());
    });
    // Core 在兼容计数通知之前发布详细帧；等待计数已更新再刷新页面统计。
    connect(&m_client, &PowerComm::Iec104::Iec104Client::frameReceived,
            this, [this] { emit statisticsChanged(); });
    connect(&m_client, &PowerComm::Iec104::Iec104Client::frameSent,
            this, [this] { emit statisticsChanged(); });
    connect(&m_client, &PowerComm::Iec104::Iec104Client::yxDataReceived,
            this, [this](quint32 ioa, bool value, quint8 quality,
                         const QDateTime &timestamp) {
        m_dataModel.updateYx(ioa, value, quality, timestamp);
    });
    connect(&m_client, &PowerComm::Iec104::Iec104Client::ycDataReceived,
            this, [this](quint32 ioa, float value, quint8 quality,
                         const QDateTime &timestamp) {
        m_dataModel.updateYc(ioa, value, quality, timestamp);
    });
    connect(&m_client, &PowerComm::Iec104::Iec104Client::commandFinished,
            this, [this](quint8 type, quint32 ioa, bool ok,
                         const QString &description, bool sequenced) {
        const int pointType = type == PowerComm::Iec104::toValue(
                                      PowerComm::Iec104::TypeId::SingleCommand) ? 3
                            : type == PowerComm::Iec104::toValue(
                                      PowerComm::Iec104::TypeId::ShortFloatSetpoint) ? 4 : 0;
        if (int(ioa) != m_commandIoa || pointType != m_commandPointType)
            return;
        // sequenced 仅是 Core 用于标识“本类自动串联的多步命令”的元数据，
        // UI 侧不应据此判成败；ok=false 已经覆盖了否定确认/超时/中断。
        Q_UNUSED(sequenced);
        finishCommand(ok, description);
    });

    for (const auto signal : {&QAbstractItemModel::rowsInserted,
                              &QAbstractItemModel::rowsRemoved}) {
        connect(&m_dataModel, signal, this,
                [this] { emit dataCountChanged(); });
        connect(&m_filterModel, signal, this,
                [this] { emit dataCountChanged(); });
    }
    connect(&m_dataModel, &QAbstractItemModel::modelReset,
            this, &Iec104ClientController::dataCountChanged);
    connect(&m_dataModel, &QAbstractItemModel::dataChanged,
            this, [this] { emit dataCountChanged(); });
    connect(&m_filterModel, &QAbstractItemModel::modelReset,
            this, &Iec104ClientController::dataCountChanged);
    connect(&m_dataModel, &QAbstractItemModel::rowsInserted,
            this, [this] { emit dataArrived(); });

    m_statisticsTimer.setInterval(1000);
    connect(&m_statisticsTimer, &QTimer::timeout, this, [this] {
        m_bitsPerSecond = m_bytesSinceLastTick * 8;
        m_bytesSinceLastTick = 0;
        emit statisticsChanged();
    });
}

bool Iec104ClientController::connected() const
{
    return m_client.isConnected();
}

bool Iec104ClientController::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == QCoreApplication::instance() && event->type() == QEvent::LanguageChange) {
        m_log.setProtocolDisplayName(tr("IEC104 客户端通信"));
        emit connectionStateChanged();
        emit statisticsChanged();
        emit commandStateChanged();
    }
    return QObject::eventFilter(watched, event);
}

bool Iec104ClientController::connecting() const
{
    return m_client.state() == PowerComm::Iec104::Iec104Client::Connecting;
}

QString Iec104ClientController::connectionSummary() const
{
    QString stage;
    if (connecting())
        stage = tr("连接中：建立 TCP / 等待 STARTDT");
    else if (connected()) {
        if (m_interrogationPending)
            stage = tr("总召进行中，等待确认 / 结束");
        else if (m_interrogationFailed)
            stage = tr("总召失败，链路仍已连接");
        else if (m_interrogationCompleted)
            stage = tr("总召已完成");
        else
            stage = tr("STARTDT 已确认");
    } else if (retryPending())
        stage = tr("等待自动重连");
    else
        stage = m_logSession ? tr("已断开") : tr("尚未连接");
    return m_logSession
        ? tr("当前连接 · 连接组 %1 · 第 %2 次尝试 · 会话 %3 · %4")
            .arg(m_connectionGroup).arg(m_connectionAttempt).arg(m_logSession).arg(stage)
        : tr("当前连接 · %1").arg(stage);
}

QString Iec104ClientController::connectionSummaryDetail() const
{
    const QString endpoint = m_logSession ? m_logRemoteEndpoint
        : QHostAddress(m_serverAddress).protocol() == QAbstractSocket::IPv6Protocol
            ? QStringLiteral("[%1]:%2").arg(m_serverAddress).arg(m_serverPort)
            : QStringLiteral("%1:%2").arg(m_serverAddress).arg(m_serverPort);
    const QString lastSuccess = m_interrogationCompleted ? tr("总召完成")
        : m_linkConfirmed ? tr("STARTDT 确认") : tr("尚无已确认阶段");
    QString detail = tr("目标 %1 · 最近成功：%2").arg(endpoint, lastSuccess);
    if (!m_connectionError.isEmpty())
        detail += tr(" · 最近异常：%1").arg(m_connectionError);
    return detail;
}

QString Iec104ClientController::emptyFrameHint() const
{
    if ((!m_log.channelFilter().isEmpty() && m_log.channelFilter() != QString::fromLatin1(Iec104Shared::ClientChannelId))
        || (!m_log.sessionGroupFilter().isEmpty()
            && m_log.sessionGroupFilter() != QStringLiteral("iec104-client-%1").arg(m_connectionGroup))
        || (!m_log.sessionFilter().isEmpty() && m_log.sessionFilter() != QString::number(m_logSession)))
        return {};
    if (connecting())
        return tr("当前缓存没有 IEC104 APDU；正在建立 TCP / 等待 STARTDT，请查看连接事件。");
    if (retryPending())
        return tr("当前缓存没有 IEC104 APDU；正在等待自动重连，可定位最近异常查看本次连接结果。");
    if (connected())
        return tr("STARTDT 已确认，当前缓存没有 IEC104 APDU；后续收发将在此显示，清空日志不影响连接。");
    return m_logSession
        ? tr("当前连接已断开，缓存中没有 IEC104 APDU；可查看连接事件或重新连接。")
        : tr("尚未发起连接；连接后记录实际收发的 IEC104 APDU。");
}

QString Iec104ClientController::stateText() const
{
    if (connected())
        return tr("已连接");
    if (connecting())
        return tr("连接中");
    if (retryPending())
        return tr("等待自动重连");
    return tr("未连接");
}

QString Iec104ClientController::statusDetail() const
{
    return m_statusDetail;
}

QString Iec104ClientController::errorText() const
{
    return m_errorText;
}

QString Iec104ClientController::onlineTimeText() const
{
    return connected() ? formatDuration(m_client.onlineSeconds())
                       : QStringLiteral("--:--:--");
}

quint32 Iec104ClientController::receiveCount() const
{
    return m_client.rxCount();
}

quint32 Iec104ClientController::sendCount() const
{
    return m_client.txCount();
}

QString Iec104ClientController::dataRateText() const
{
    if (m_bitsPerSecond < 1000)
        return tr("%1 bit/s").arg(m_bitsPerSecond);
    return tr("%1 Kbit/s").arg(m_bitsPerSecond / 1000.0, 0, 'f', 1);
}

int Iec104ClientController::totalDataCount() const
{
    return m_dataModel.rowCount();
}

int Iec104ClientController::receivedDataCount() const
{
    return m_dataModel.receivedDataCount();
}

int Iec104ClientController::visibleDataCount() const
{
    return m_filterModel.rowCount();
}

int Iec104ClientController::pointDefinitionCount() const
{
    return m_dataModel.pointDefinitionCount();
}

QAbstractItemModel *Iec104ClientController::realTimeDataModel()
{
    return &m_filterModel;
}

QString Iec104ClientController::serverAddress() const
{
    return m_serverAddress;
}

int Iec104ClientController::serverPort() const
{
    return m_serverPort;
}

QString Iec104ClientController::localAddress() const
{
    return m_localAddress;
}

int Iec104ClientController::commonAddress() const
{
    return m_commonAddress;
}

QString Iec104ClientController::typeFilter() const
{
    return m_typeFilter;
}

void Iec104ClientController::setTypeFilter(const QString &type)
{
    if (m_typeFilter == type)
        return;
    m_typeFilter = type;
    m_filterModel.setTypeFilter(type);
    emit typeFilterChanged();
}

void Iec104ClientController::setDataColumnFilter(int column, const QString &text)
{
    m_filterModel.setColumnFilter(column, text);
    emit dataCountChanged();
}

QStringList Iec104ClientController::pointKindKeys() const
{
    return Iec104DataModel::pointKindKeys();
}

bool Iec104ClientController::commandBusy() const
{
    return m_commandStage == CommandWaitingSelect
        || m_commandStage == CommandWaitingExecute
        || m_commandStage == CommandWaitingCancel;
}

QString Iec104ClientController::commandStateText() const
{
    switch (m_commandStage) {
    case CommandWaitingSelect: return tr("正在等待预置确认");
    case CommandSelected: return tr("预置已确认，可以发送执行");
    case CommandWaitingExecute: return tr("正在等待执行确认");
    case CommandWaitingCancel: return tr("正在等待撤销确认");
    case CommandSucceeded:
        return m_commandCancelStep ? tr("撤销确认：已接收") : tr("激活确认：已接收");
    case CommandFailed: return tr("命令未完成");
    default: return tr("等待操作");
    }
}

QString Iec104ClientController::commandResultText() const
{
    switch (m_commandResultKind) {
    case RemoteSelectSent:
        return tr("发送遥控预置：IOA %1，命令值 %2")
            .arg(m_commandIoa).arg(m_commandCloseValue ? tr("合") : tr("分"));
    case RemoteExecuteSent:
        return tr("发送遥控执行：IOA %1，命令值 %2")
            .arg(m_commandIoa).arg(m_commandCloseValue ? tr("合") : tr("分"));
    case SetpointSelectSent:
        return tr("发送遥调预置：IOA %1，设定值 %2")
            .arg(m_commandIoa).arg(m_commandSetpointValue, 0, 'g', 8);
    case SetpointExecuteSent:
        return tr("发送遥调执行：IOA %1，设定值 %2")
            .arg(m_commandIoa).arg(m_commandSetpointValue, 0, 'g', 8);
    case CancelSent:
        return tr("发送命令撤销：IOA %1").arg(m_commandIoa);
    case SelectConfirmed:
        return tr("激活确认：已接收。请核对命令值后发送执行。");
    case ExecuteConfirmed:
        return tr("激活确认：已接收；设备状态：等待遥信或遥测回读。");
    case CancelConfirmed:
        return tr("撤销确认：已接收。");
    case FailureResult:
        switch (m_commandFailureKind) {
        case FailureDisconnectedBeforeSend: return tr("连接已断开，无法发送命令。");
        case FailureChannelBusy: return tr("命令通道繁忙，未发送。");
        case FailureNegativeOrTimeout: return tr("设备返回否定确认或命令超时。");
        case FailureSelectionInvalidated: return tr("连接已断开，原预置状态已失效。");
        case FailureExternal: return m_commandFailureDetail;
        default: return QString();
        }
    default:
        return QString();
    }
}

bool Iec104ClientController::prepareCommand(int ioa, int pointType)
{
    if (!connected()) {
        setErrorText(tr("请先连接服务端，再执行遥控或遥调。"), false);
        return false;
    }
    if (ioa < Iec104Shared::MinimumIoa || ioa > Iec104Shared::MaximumIoa
        || (pointType != 3 && pointType != 4)) {
        setErrorText(tr("只能操作有效的遥控或遥调点。"), false);
        return false;
    }
    if (commandBusy() || m_commandStage == CommandSelected) {
        setErrorText(tr("请先完成或撤销当前命令。"), false);
        return false;
    }
    m_commandIoa = ioa;
    m_commandPointType = pointType;
    m_commandStage = CommandIdle;
    m_commandCloseValue = false;
    m_commandSetpointValue = 0.0f;
    m_commandCancelStep = false;
    m_commandResultKind = ResultNone;
    m_commandFailureKind = FailureNone;
    m_commandFailureDetail.clear();
    m_commandCorrelationId.clear();
    m_commandRequestId = 0;
    m_commandOperationId = QStringLiteral("CMD-%1-%2")
        .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMddhhmmsszzz")))
        .arg(++m_commandSequence);
    setErrorText({});
    emit commandStateChanged();
    return true;
}

bool Iec104ClientController::beginCommandStep(
    CommandStage waitingStage, CommandResultKind resultKind,
    const std::function<bool()> &sender)
{
    if (commandBusy())
        return false;
    m_commandRequestId = 0;
    m_commandCorrelationId.clear();
    if (!connected()) {
        setCommandFailure(FailureDisconnectedBeforeSend);
        return false;
    }
    m_commandStage = waitingStage;
    m_commandResultKind = resultKind;
    m_commandFailureKind = FailureNone;
    m_commandFailureDetail.clear();
    const QString summary = commandResultText();
    setErrorText({});
    if (!sender()) {
        if (m_commandStage == waitingStage)
            setCommandFailure(FailureChannelBusy);
        return false;
    }
    m_commandRequestId = m_client.currentCommandRequestId();
    m_commandCorrelationId = Iec104Shared::clientRequestCorrelationId(
        Iec104Shared::LogEndpoint::client(QString::number(m_logSession)), m_commandRequestId);
    logEvent(summary, QStringLiteral("info"), QStringLiteral("command"),
             tr("控制命令"), true, m_commandCorrelationId);
    if (m_commandStage == waitingStage) {
        emit commandStateChanged();
    }
    return true;
}

bool Iec104ClientController::sendRemoteSelect(bool close)
{
    if (m_commandPointType != 3 || m_commandIoa < 1
        || (m_commandStage != CommandIdle && m_commandStage != CommandFailed))
        return false;
    m_commandCloseValue = close;
    m_commandCancelStep = false;
    return beginCommandStep(CommandWaitingSelect, RemoteSelectSent,
                            [this, close] { return m_client.sendRemoteSelect(m_commandIoa, close); });
}

bool Iec104ClientController::sendRemoteExecute(bool close)
{
    if (m_commandPointType != 3 || m_commandIoa < 1
        || m_commandStage != CommandSelected || close != m_commandCloseValue)
        return false;
    return beginCommandStep(CommandWaitingExecute, RemoteExecuteSent,
                            [this, close] { return m_client.sendRemoteExecute(m_commandIoa, close); });
}

bool Iec104ClientController::sendSetpointSelect(double value)
{
    if (m_commandPointType != 4 || m_commandIoa < 1
        || (m_commandStage != CommandIdle && m_commandStage != CommandFailed))
        return false;
    // double 有限不代表能装入 C_SE_NC_1 的短浮点：溢出值会被原样发上链路。
    if (!std::isfinite(float(value))) {
        setErrorText(tr("设定值超出短浮点表示范围。"), false);
        return false;
    }
    m_commandSetpointValue = float(value);
    m_commandCancelStep = false;
    return beginCommandStep(CommandWaitingSelect, SetpointSelectSent,
                            [this] { return m_client.sendSetpointCommand(
                                m_commandIoa, m_commandSetpointValue, true); });
}

bool Iec104ClientController::sendSetpointExecute(double value)
{
    if (m_commandPointType != 4 || m_commandIoa < 1
        || m_commandStage != CommandSelected || !std::isfinite(value)
        || float(value) != m_commandSetpointValue)
        return false;
    return beginCommandStep(CommandWaitingExecute, SetpointExecuteSent,
                            [this] { return m_client.sendSetpointCommand(
                                m_commandIoa, m_commandSetpointValue, false); });
}

bool Iec104ClientController::cancelCommand()
{
    if (m_commandIoa < 1 || (m_commandPointType != 3 && m_commandPointType != 4)
        // 撤销只对已预置的命令有意义；在途命令仍由 beginCommandStep 拒绝重入。
        || (!commandBusy() && m_commandStage != CommandSelected))
        return false;
    const quint8 type = m_commandPointType == 3
        ? PowerComm::Iec104::toValue(PowerComm::Iec104::TypeId::SingleCommand)
        : PowerComm::Iec104::toValue(PowerComm::Iec104::TypeId::ShortFloatSetpoint);
    const bool started = beginCommandStep(CommandWaitingCancel, CancelSent,
                            [this, type] { return m_client.sendRemoteCancel(m_commandIoa, type); });
    // 仅在撤销确实发出后置位，避免抢占失败时污染在途命令的成功文案。
    if (started)
        m_commandCancelStep = true;
    return started;
}

bool Iec104ClientController::resetCommand()
{
    if (commandBusy() || m_commandStage == CommandSelected)
        return false;
    m_commandStage = CommandIdle;
    m_commandIoa = 0;
    m_commandPointType = 0;
    m_commandResultKind = ResultNone;
    m_commandFailureKind = FailureNone;
    m_commandFailureDetail.clear();
    m_commandCorrelationId.clear();
    m_commandOperationId.clear();
    m_commandRequestId = 0;
    emit commandStateChanged();
    return true;
}

void Iec104ClientController::finishCommand(bool ok, const QString &description)
{
    const CommandStage completedStage = m_commandStage;
    if (!commandBusy())
        return;
    if (!ok) {
        setCommandFailure(description.isEmpty() ? FailureNegativeOrTimeout : FailureExternal,
                          description);
        return;
    }

    if (completedStage == CommandWaitingSelect) {
        m_commandStage = CommandSelected;
        m_commandResultKind = SelectConfirmed;
        logEvent(commandResultText(), QStringLiteral("info"), QStringLiteral("command"),
                 tr("控制命令"), true, m_commandCorrelationId);
        emit commandStateChanged();
        return;
    }

    m_commandStage = CommandSucceeded;
    m_commandResultKind = completedStage == CommandWaitingCancel ? CancelConfirmed
                                                                 : ExecuteConfirmed;
    logEvent(commandResultText(), QStringLiteral("info"), QStringLiteral("command"),
             tr("控制命令"), true, m_commandCorrelationId);
    emit commandStateChanged();
    emit commandAutoDismissRequested();
}

void Iec104ClientController::setCommandFailure(CommandFailureKind failure,
                                                const QString &detail)
{
    m_commandStage = CommandFailed;
    m_commandResultKind = FailureResult;
    m_commandFailureKind = failure;
    m_commandFailureDetail = detail;
    logEvent(commandResultText(), QStringLiteral("error"), QStringLiteral("command"),
             tr("控制命令"), true, m_commandCorrelationId);
    emit commandStateChanged();
}

bool Iec104ClientController::connectToServer(const QString &serverAddress,
                                             int serverPort)
{
    if (connected() || connecting())
        return false;

    QString error;
    if (!applyConfiguration(serverAddress, serverPort, &error)) {
        setErrorText(error, false);
        return false;
    }
    if (pointDefinitionCount() == 0) {
        setErrorText(tr("请先选择点表，再连接服务端。"), false);
        return false;
    }

    m_manualDisconnectRequested = false;
    ++m_connectionGroup;
    m_connectionAttempt = 0;
    setRetryPending(false);
    setErrorText({});
    m_bytesSinceLastTick = 0;
    m_bitsPerSecond = 0;
    // 发起连接即持久化完整连接配置（含公共地址、本端绑定与重连参数），
    // 重启后无需重新填写；写失败不阻断连接，仅给出可见提示。
    if (!persistClientSettings())
        setErrorText(tr("连接参数自动保存失败，请检查配置写入权限。"), false);
    // Snapshot the active connection; saving future settings must not relabel its logs.
    m_logRemoteEndpoint = QHostAddress(m_serverAddress).protocol() == QAbstractSocket::IPv6Protocol
        ? QStringLiteral("[%1]:%2").arg(m_serverAddress).arg(m_serverPort)
        : QStringLiteral("%1:%2").arg(m_serverAddress).arg(m_serverPort);
    m_logLocalEndpoint = m_localAddress;
    m_client.setLocalAddress(m_localAddress);
    m_client.setAsduAddr(static_cast<quint16>(m_commonAddress));
    m_client.connectTo(m_serverAddress, m_serverPort);
    return true;
}

void Iec104ClientController::disconnectFromServer()
{
    m_manualDisconnectRequested = true;
    m_client.disconnect();
    setRetryPending(false);
    invalidateCommandOnDisconnect();
}

void Iec104ClientController::invalidateCommandOnDisconnect()
{
    // Force any in-progress select/execute/cancel or pre-selected stage to a
    // failed state; waiting for an ACK that will not come leaves the operator
    // unable to start a new command or dismiss the existing dialog.
    if (commandBusy() || m_commandStage == CommandSelected)
        setCommandFailure(FailureSelectionInvalidated);
}

bool Iec104ClientController::saveConfiguration(const QString &serverAddress,
                                               int serverPort)
{
    if (connected() || connecting()) {
        setErrorText(tr("连接中不能修改配置。"), false);
        return false;
    }

    QString error;
    if (!applyConfiguration(serverAddress, serverPort, &error)) {
        setErrorText(error, false);
        return false;
    }

    // Core owns the reconnect timer and snapshots its target at connect time.
    // Cancel a pending retry so a newly saved target cannot be displayed while
    // Core is still reconnecting to the previous endpoint and CA.
    if (retryPending())
        disconnectFromServer();

    if (!persistClientSettings()) {
        setErrorText(tr("配置保存失败，请检查当前用户的配置写入权限。"), false);
        return false;
    }
    setErrorText({});
    updateStatusDetail(tr("连接配置已保存"));
    return true;
}

QString Iec104ClientController::applyConnectionOptions(int commonAddress,
                                                       const QString &localAddress,
                                                       bool autoReconnect,
                                                       int reconnectIntervalMs)
{
    // 校验失败时同时写入错误区与通信日志，并把消息返回给弹窗就地展示。
    const auto reject = [this](const QString &message) {
        setErrorText(message, false);
        return message;
    };
    if (connected() || connecting() || retryPending())
        return reject(tr("连接或重连期间不能修改高级设置。"));
    if (!Iec104Shared::isValidCommonAddress(commonAddress))
        return reject(tr("公共地址必须在 0–65535 之间。"));
    const QString local = localAddress.trimmed();
    if (!local.isEmpty() && !Iec104Shared::parseRemoteAddress(local, nullptr))
        return reject(tr("本地 IP 无效；留空时由系统自动选择。"));
    if (reconnectIntervalMs < Iec104Shared::MinimumReconnectIntervalMs
        || reconnectIntervalMs > Iec104Shared::MaximumReconnectIntervalMs)
        return reject(tr("自动重连间隔必须在 1–300 秒之间。"));

    const bool changed = m_commonAddress != commonAddress || m_localAddress != local
        || m_autoReconnect != autoReconnect
        || m_reconnectIntervalMs != reconnectIntervalMs;
    m_commonAddress = commonAddress;
    m_localAddress = local;
    m_autoReconnect = autoReconnect;
    m_reconnectIntervalMs = reconnectIntervalMs;
    m_client.setAutoReconnect(m_autoReconnect);
    m_client.setReconnectIntervalMs(m_reconnectIntervalMs);
    if (changed)
        emit configurationChanged();
    if (!persistClientSettings()) {
        const QString message = tr("配置保存失败，请检查当前用户的配置写入权限。");
        setErrorText(message, false);
        return message;
    }
    setErrorText({});
    return {};
}

QString Iec104ClientController::applyAdvancedSettings(int commonAddress,
                                                      const QString &localAddress)
{
    return applyConnectionOptions(commonAddress, localAddress, m_autoReconnect,
                                  m_reconnectIntervalMs);
}

bool Iec104ClientController::requestGeneralInterrogation()
{
    if (!connected()) {
        setErrorText(tr("请先连接服务端，再发送总召。"), false);
        return false;
    }
    // Core 的确定性接口：非零请求编号恰好回调一次 generalInterrogationFinished；
    // 返回 0 表示本地没有提交成功（已有总召在执行或发送失败）。
    if (submitGeneralInterrogation() == 0) {
        setErrorText(tr("总召未发出：已有总召正在执行或发送失败。"), false);
        return false;
    }
    setErrorText({});
    updateStatusDetail(tr("已发送总召，等待装置上送。"));
    return true;
}

quint64 Iec104ClientController::submitGeneralInterrogation()
{
    auto record = Iec104Shared::makeEventRecord(
        Iec104Shared::LogEndpoint::client(QString::number(m_logSession),
                                          m_logRemoteEndpoint, m_logLocalEndpoint),
        QStringLiteral("error"), QStringLiteral("error"), tr("错误"), {});
    record.sourceText = tr("IEC104 Core 总召结果");
    record.metadata.insert(QStringLiteral("connectionState"), stateText() + tr("（请求时刻）"));
    record.metadata.insert(QStringLiteral("requestParameters"), tr("公共地址 %1").arg(m_commonAddress));
    appendConnectionMetadata(record.metadata);
    const quint64 requestId = m_client.requestGeneralInterrogation();
    if (requestId != 0) {
        record.metadata.insert(QStringLiteral("requestId"), QString::number(requestId));
        record.correlationId = Iec104Shared::clientRequestCorrelationId(
            Iec104Shared::LogEndpoint::client(record.sessionId), requestId);
        auto submitted = record;
        submitted.severity = QStringLiteral("info");
        submitted.categoryKey = QStringLiteral("interrogation");
        submitted.categoryLabel = tr("总召");
        submitted.summary = tr("已提交总召请求，等待协议收发");
        submitted.metadata.insert(QStringLiteral("requestState"), tr("已提交"));
        m_log.enqueueEvent(std::move(submitted));
        m_interrogationLogContexts.insert(requestId, std::move(record));
        m_interrogationPending = true;
        m_interrogationFailed = false;
        emit connectionSummaryChanged();
    }
    return requestId;
}

bool Iec104ClientController::sendTestFrame()
{
    if (!connected()) {
        setErrorText(tr("请先连接服务端，再测试链路。"), false);
        return false;
    }
    m_client.sendTestFrame();
    // 测试帧的收/发结果由 Core 的事件（“发送测试帧”“收到测试帧确认”）补充。
    updateStatusDetail(tr("已发送链路测试帧，等待 TESTFR_CON。"));
    return true;
}

void Iec104ClientController::clearData()
{
    m_dataModel.clear();
}

void Iec104ClientController::copyToClipboard(const QString &text) const
{
    Iec104Shared::copyTextToClipboard(text);
}

QString Iec104ClientController::qualityFlagText(int quality) const
{
    return Iec104Shared::qualityFlagText(quint8(quality));
}

bool Iec104ClientController::applyConfiguration(
    const QString &serverAddress, int serverPort, QString *error)
{
    const QString remote = serverAddress.trimmed();
    if (!Iec104Shared::parseRemoteAddress(remote, nullptr)) {
        *error = tr("请输入有效的服务器 IP 地址。");
        return false;
    }
    if (!Iec104Shared::isValidPort(serverPort)) {
        *error = tr("端口必须在 1–65535 之间。");
        return false;
    }

    const bool changed = m_serverAddress != remote || m_serverPort != serverPort;
    m_serverAddress = remote;
    m_serverPort = serverPort;
    if (changed)
        emit configurationChanged();
    return true;
}

void Iec104ClientController::setErrorText(const QString &error, bool sessionScoped)
{
    if (!error.isEmpty())
        logEvent(error, QStringLiteral("error"), QStringLiteral("error"), tr("错误"),
                 sessionScoped);
    updateErrorText(error);
}

void Iec104ClientController::updateErrorText(const QString &error)
{
    if (m_errorText == error)
        return;
    m_errorText = error;
    emit errorTextChanged();
}

void Iec104ClientController::setRetryPending(bool pending)
{
    if (m_retryPending == pending)
        return;
    m_retryPending = pending;
    emit connectionStateChanged();
}

void Iec104ClientController::loadConfiguration()
{
    const Iec104Shared::ClientConnectionSettings settings =
        Iec104Shared::loadClientConnectionSettings();
    m_serverAddress = settings.serverAddress;
    m_serverPort = settings.serverPort;
    m_commonAddress = settings.commonAddress;
    m_localAddress = settings.localAddress;
    m_autoReconnect = settings.autoReconnect;
    m_reconnectIntervalMs = settings.reconnectIntervalMs;
    m_savedPointTablePath = settings.pointTablePath;
}

bool Iec104ClientController::persistClientSettings()
{
    Iec104Shared::ClientConnectionSettings settings;
    settings.serverAddress = m_serverAddress;
    settings.serverPort = m_serverPort;
    settings.commonAddress = m_commonAddress;
    settings.localAddress = m_localAddress;
    settings.autoReconnect = m_autoReconnect;
    settings.reconnectIntervalMs = m_reconnectIntervalMs;
    settings.pointTablePath = m_savedPointTablePath;
    return Iec104Shared::saveClientConnectionSettings(settings);
}

void Iec104ClientController::restoreLastPointTable()
{
    if (m_savedPointTablePath.isEmpty() || importing()
        || m_dataModel.pointDefinitionCount() > 0)
        return;
    // 文件被移动或删除时保持空点表：用户手动选择即可，不把它当成启动错误。
    if (!QFileInfo::exists(m_savedPointTablePath))
        return;
    m_restoringPointTable = true;
    if (!importPointTable(QUrl::fromLocalFile(m_savedPointTablePath)))
        m_restoringPointTable = false;
}

void Iec104ClientController::updateStatusDetail(const QString &detail)
{
    if (m_statusDetail == detail)
        return;
    m_statusDetail = detail;
    emit statusDetailChanged();
}

QString Iec104ClientController::formatDuration(qint64 seconds)
{
    const qint64 hours = seconds / 3600;
    const qint64 minutes = (seconds % 3600) / 60;
    const qint64 remainingSeconds = seconds % 60;
    return QStringLiteral("%1:%2:%3")
        .arg(hours, 2, 10, QLatin1Char('0'))
        .arg(minutes, 2, 10, QLatin1Char('0'))
        .arg(remainingSeconds, 2, 10, QLatin1Char('0'));
}

void Iec104ClientController::logEvent(const QString &summary, const QString &severity,
                                      const QString &categoryKey, const QString &categoryLabel,
                                      bool sessionScoped, const QString &correlationId,
                                      const PowerComm::Error *error)
{
    // 非会话级记录不带会话号与端点，但通道标识必须保留。
    const Iec104Shared::LogEndpoint endpoint = sessionScoped
        ? Iec104Shared::LogEndpoint::client(
              m_logSession ? QString::number(m_logSession) : QString(),
              m_logRemoteEndpoint, m_logLocalEndpoint)
        : Iec104Shared::LogEndpoint::client();
    auto record = Iec104Shared::makeEventRecord(
        endpoint, severity, categoryKey, categoryLabel, summary, correlationId);
    record.sourceText = tr("IEC104 客户端");
    record.metadata.insert(QStringLiteral("connectionState"), stateText() + tr("（事件时刻）"));
    if (sessionScoped)
        appendConnectionMetadata(record.metadata);
    if (error) {
        record.sourceText = QStringLiteral("IEC104 Core");
        record.detail = error->message;
        Iec104Shared::appendErrorMetadata(record, *error);
    }
    if (categoryKey == QStringLiteral("command") && !m_commandOperationId.isEmpty()) {
        record.metadata.insert(QStringLiteral("operationId"), m_commandOperationId);
        if (m_commandRequestId)
            record.metadata.insert(QStringLiteral("requestId"), QString::number(m_commandRequestId));
        record.metadata.insert(QStringLiteral("requestParameters"),
            tr("公共地址 %1 · IOA %2").arg(m_commonAddress).arg(m_commandIoa));
        record.metadata.insert(QStringLiteral("requestState"), commandStateText());
        record.metadata.insert(QStringLiteral("frameAssociationNote"),
            tr("请求编号由 Core 随实际提交传递；仅关联明确匹配的报文，重复请求的应答可能无法归属"));
        if (!m_commandFailureDetail.isEmpty()) record.detail = m_commandFailureDetail;
    }
    m_log.enqueueEvent(std::move(record));
}

void Iec104ClientController::logFrame(const PowerComm::Iec104::FrameObservation &frame)
{
    auto record = Iec104Shared::makeObservedFrameRecord(
        Iec104Shared::LogEndpoint::client(m_logSession ? QString::number(m_logSession) : QString(),
            frame.endpoint.isEmpty() ? m_logRemoteEndpoint : frame.endpoint, m_logLocalEndpoint), frame);
    appendConnectionMetadata(record.metadata);
    m_log.enqueueFrame(std::move(record));
}

void Iec104ClientController::appendConnectionMetadata(QVariantMap &metadata) const
{
    if (!m_connectionGroup || !m_logSession) return;
    metadata.insert(QStringLiteral("sessionGroupId"), QStringLiteral("iec104-client-%1").arg(m_connectionGroup));
    metadata.insert(QStringLiteral("sessionGroupLabel"), tr("连接组 %1 · %2").arg(m_connectionGroup).arg(m_logRemoteEndpoint));
    metadata.insert(QStringLiteral("connectionAttempt"), m_connectionAttempt);
    metadata.insert(QStringLiteral("sessionLabel"), tr("组 %1 · 尝试 %2 · 会话 %3 · %4")
        .arg(m_connectionGroup).arg(m_connectionAttempt).arg(m_logSession).arg(m_logRemoteEndpoint));
}

QUrl Iec104ClientController::pointTableFolder() const
{
    const QString directory = Iec104Shared::loadPointTableDirectory();
    return directory.isEmpty() ? QUrl() : QUrl::fromLocalFile(directory);
}

bool Iec104ClientController::importPointTable(const QUrl &url, const QString &encoding)
{
    if (importing()) return false;
    m_importMessage = tr("正在解析点表…");
    const QFileInfo fileInfo(url.toLocalFile());
    m_pendingPointTableName = fileInfo.fileName();
    m_pendingPointTablePath = fileInfo.absoluteFilePath();
    const bool started = m_importer.load(url, encoding, 50000, false, true);
    if (!started) {
        m_pendingPointTableName.clear();
        m_pendingPointTablePath.clear();
        return false;
    }
    // 记下本次点表所在目录，下次“选择点表”直接回到该位置。
    Iec104Shared::savePointTableDirectory(fileInfo.absolutePath());
    return true;
}
