#include "iec104clientcontroller.h"

#include "iec104clipboard.h"
#include "iec104connectionvalidation.h"
#include "iec104corecontract.h"
#include "iec104logrecords.h"
#include "iec104qualityflags.h"
#include "iec104settings.h"

#include <powercomm/common/error.h>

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
            setErrorText(result.error, false);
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
            updateStatusDetail(m_importMessage);
        }
        m_pendingPointTableName.clear();
        emit importChanged();
    });
    loadConfiguration();
    QCoreApplication::instance()->installEventFilter(this);
    m_log.setProtocolDisplayName(tr("IEC104 客户端通信"));
    m_filterModel.setSourceModel(&m_dataModel);

    connect(&m_client, &PowerComm::Iec104::Iec104Client::stateChanged,
            this, [this](PowerComm::Iec104::Iec104Client::ConnState state) {
        if (state == PowerComm::Iec104::Iec104Client::Connecting) {
            m_retryPending = false;
            ++m_logSession;
        } else if (state == PowerComm::Iec104::Iec104Client::Connected) {
            m_retryPending = false;
        } else {
            m_retryPending = !m_manualDisconnectRequested;
        }
        logEvent(stateText(), QStringLiteral("info"), QStringLiteral("connection"), tr("连接状态"));
        if (state == PowerComm::Iec104::Iec104Client::Connected) {
            setErrorText({});
            m_statisticsTimer.start();
            QTimer::singleShot(0, this, [this] {
                // 自动总召走同一确定性接口，结果由 generalInterrogationFinished
                // 汇报；此处不重复弹提示，避免与上一会话的遗留提示叠加。
                if (connected())
                    m_client.requestGeneralInterrogation();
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
        setErrorText(error.message);
    });
    // 总召的确定性结果：超时、被对端否定或断链都会带回 Error；成功为空 Error。
    // 之前只依赖 Core 的事件文本，失败时界面上看不出总召没完成。
    connect(&m_client, &PowerComm::Iec104::Iec104Client::generalInterrogationFinished,
            this, [this](quint64 requestId, const PowerComm::Error &error) {
        Q_UNUSED(requestId)
        if (error.isError()) {
            setErrorText(tr("总召失败：%1").arg(error.message), false);
            return;
        }
        setErrorText({});
        updateStatusDetail(tr("总召完成，已接收实时数据 %1 点。").arg(receivedDataCount()));
    });
    connect(&m_client, &PowerComm::Iec104::Iec104Client::eventOccurred,
            this, [this](const QString &message) {
        updateStatusDetail(message);
        logEvent(message, QStringLiteral("info"), QStringLiteral("protocol"), tr("协议事件"));
    });
    connect(&m_client, &PowerComm::Iec104::Iec104Client::frameReceived,
            this, [this](const QByteArray &frame) {
        logFrame(frame, false);
        m_bytesSinceLastTick += static_cast<quint64>(frame.size());
        emit statisticsChanged();
    });
    connect(&m_client, &PowerComm::Iec104::Iec104Client::frameSent,
            this, [this](const QByteArray &frame) {
        logFrame(frame, true);
        m_bytesSinceLastTick += static_cast<quint64>(frame.size());
        emit statisticsChanged();
    });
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
    m_commandCorrelationId = QStringLiteral("CMD-%1-%2")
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
    if (!connected()) {
        setCommandFailure(FailureDisconnectedBeforeSend);
        return false;
    }
    if (commandBusy())
        return false;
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
    setRetryPending(false);
    setErrorText({});
    m_bytesSinceLastTick = 0;
    m_bitsPerSecond = 0;
    // 发起连接即持久化“最后使用”的连接参数，重启后无需重新填写；
    // 写失败不阻断连接，仅给出可见提示。保存配置按钮保留，用于不连接时预存。
    // 公共地址与本地绑定 IP 不持久化，仅在当前会话内经高级设置生效。
    if (!Iec104Shared::saveClientConnectionSettings({m_serverAddress, m_serverPort}))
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

    if (!Iec104Shared::saveClientConnectionSettings({m_serverAddress, m_serverPort})) {
        setErrorText(tr("配置保存失败，请检查当前用户的配置写入权限。"), false);
        return false;
    }
    setErrorText({});
    updateStatusDetail(tr("连接配置已保存"));
    return true;
}

QString Iec104ClientController::applyAdvancedSettings(int commonAddress,
                                                      const QString &localAddress)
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

    const bool changed = m_commonAddress != commonAddress || m_localAddress != local;
    m_commonAddress = commonAddress;
    m_localAddress = local;
    if (changed)
        emit configurationChanged();
    setErrorText({});
    return {};
}

bool Iec104ClientController::requestGeneralInterrogation()
{
    if (!connected()) {
        setErrorText(tr("请先连接服务端，再发送总召。"), false);
        return false;
    }
    // Core 的确定性接口：非零请求编号恰好回调一次 generalInterrogationFinished；
    // 返回 0 表示本地没有提交成功（已有总召在执行或发送失败）。
    if (m_client.requestGeneralInterrogation() == 0) {
        setErrorText(tr("总召未发出：已有总召正在执行或发送失败。"), false);
        return false;
    }
    setErrorText({});
    updateStatusDetail(tr("已发送总召，等待装置上送。"));
    return true;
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
    // 公共地址与本地绑定 IP 不持久化：保持成员默认值（CA 1、系统自动选路），
    // 当前会话内经高级设置弹窗修改。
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
                                      bool sessionScoped, const QString &correlationId)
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
    if (categoryKey == QStringLiteral("command") && !correlationId.isEmpty()
        && correlationId == m_commandCorrelationId) {
        record.metadata.insert(QStringLiteral("requestParameters"),
            tr("公共地址 %1 · IOA %2").arg(m_commonAddress).arg(m_commandIoa));
        record.metadata.insert(QStringLiteral("requestState"), commandStateText());
        record.metadata.insert(QStringLiteral("frameAssociationNote"),
            tr("Core 未提供帧级命令身份；收发帧仅作为同会话上下文"));
        if (!m_commandFailureDetail.isEmpty()) record.detail = m_commandFailureDetail;
    }
    m_log.enqueueEvent(std::move(record));
}

void Iec104ClientController::logFrame(const QByteArray &frame, bool sent)
{
    m_log.enqueueFrame(Iec104Shared::makeRawFrameRecord(
        Iec104Shared::LogEndpoint::client(QString::number(m_logSession),
                                          m_logRemoteEndpoint, m_logLocalEndpoint),
        frame, sent, tr("原始报文"),
        tr("%1 · %2 字节").arg(m_logRemoteEndpoint).arg(frame.size())));
}

bool Iec104ClientController::importPointTable(const QUrl &url, const QString &encoding)
{
    if (importing()) return false;
    m_importMessage = tr("正在解析点表…");
    m_pendingPointTableName = QFileInfo(url.toLocalFile()).fileName();
    const bool started = m_importer.load(url, encoding, 50000, false, true);
    if (!started)
        m_pendingPointTableName.clear();
    return started;
}
