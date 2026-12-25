#include "iec104clientcontroller.h"

#include "iec104clipboard.h"
#include "iec104connectionvalidation.h"
#include "iec104corecontract.h"
#include "iec104languagenotifier.h"
#include "iec104logrecords.h"
#include "iec104qualityflags.h"
#include "iec104settings.h"

#include <powercomm/common/error.h>
#include <powercomm/iec104/iec104monitor.h>

#include <QHostAddress>
#include <QFileInfo>
#include <QTimer>
#include <QVariantMap>
#include <QtConcurrentRun>

#include <cmath>
#include <limits>
#include <utility>

namespace {

using PointKind = Iec104DataModel::PointKind;

// Only point-table telemetry categories with a supported process ASDU participate.
// Integrated totals have a separate interrogation; step/bit string do not have
// a corresponding point-table category in this workspace.
PointKind stationInterrogationKind(quint8 typeId)
{
    if (Iec104Shared::isStatusTypeId(typeId))
        return PointKind::Yx;
    switch (typeId) {
    case 9: case 10: case 11: case 12: case 13: case 14:
    case 21: case 34: case 35: case 36:
        return PointKind::Yc;
    default:
        return PointKind{};
    }
}

quint64 interrogationPointKey(quint16 commonAddress, PointKind kind, quint32 ioa)
{
    return (quint64(commonAddress) << 32) | (quint64(kind) << 24) | ioa;
}

} // namespace

Iec104ClientController::Iec104ClientController(QObject *parent)
    : Iec104ClientController(parent, nullptr)
{
}

Iec104ClientController::Iec104ClientController(
    const Iec104Shared::ClientConnectionSettings &settings, QObject *parent)
    : Iec104ClientController(parent, &settings)
{
}

Iec104ClientController::Iec104ClientController(
    QObject *parent, const Iec104Shared::ClientConnectionSettings *settings)
    : QObject(parent)
    , m_managedSettings(settings != nullptr)
    , m_importer(this)
    , m_client(this)
    , m_dataModel(this)
    , m_filterModel(this)
    , m_eventModel(this)
    , m_eventFilterModel(this)
    , m_eventExportWatcher(this)
    , m_log(this)
{
    connect(&m_importer, &Iec104PointImporter::loadingChanged, this, &Iec104ClientController::importChanged);
    connect(&m_importer, &Iec104PointImporter::exampleSaved,
            this, &Iec104ClientController::examplePointTableSaved);
    connect(this, &Iec104ClientController::importChanged,
            this, &Iec104ClientController::exampleNeedsConfirmationChanged);
    connect(this, &Iec104ClientController::configurationChanged,
            this, &Iec104ClientController::exampleNeedsConfirmationChanged);
    connect(&m_importer, &Iec104PointImporter::completed, this, [this](const Iec104PointImportResult &result) {
        if (!m_restoringPointTable && !result.encodingWarning.isEmpty())
            emit importEncodingWarning(result.encodingWarning);
        if (!result.error.isEmpty()) {
            m_importMessage = result.error;
            // 自动恢复失败不是用户这次操作的错误：不写错误事件，
            // 原因保留在导入消息里，随点表字段的悬浮说明呈现。
            if (!m_restoringPointTable)
                setErrorText(result.error, false);
        } else {
            QVector<Iec104PointDefinition> definitions = result.points;
            definitions += result.controls;
            const QString path = result.generatedPath.isEmpty()
                ? m_pendingPointTablePath : result.generatedPath;
            // 仅普通文件间导入保留已收样本，示例与新生成的点表不沿用旧站的控制反馈。
            const bool example = path == Iec104PointImporter::examplePath();
            const bool keepSamples = result.generatedPath.isEmpty() && !example && !examplePointTable();
            if (!keepSamples)
                resetCommand();
            m_dataModel.setPointDefinitions(definitions, keepSamples);
            m_savedPointTablePath = path;
            m_pointTableName = example ? Iec104PointImporter::exampleName() : QFileInfo(path).fileName();
            setErrorText({});
            const int counters = m_dataModel.definitionCount(Iec104DataModel::PointKind::Counter);
            m_importMessage = tr("已导入 %1 个遥信/遥测点、%2 个遥控/遥调点；未回读点显示为待接收。")
                .arg(result.points.size() - counters).arg(result.controls.size());
            if (counters > 0)
                m_importMessage += tr(" 遥脉 %1 点。").arg(counters);
            if (result.skippedRows > 0)
                m_importMessage += tr(" 已跳过 %1 行无效数据。").arg(result.skippedRows);
            if (result.overwrittenRows > 0)
                m_importMessage += tr(" %1 个重复地址采用文件中最后一条。").arg(result.overwrittenRows);
            if (!result.baseSummary.isEmpty())
                m_importMessage += tr(" %1").arg(result.baseSummary);
            // 记住这次成功导入的路径，下次启动直接恢复。
            if (!persistClientSettings())
                setErrorText(tr("点表已导入，但连接配置保存失败。"), false);
        }
        const bool succeeded = result.error.isEmpty();
        m_restoringPointTable = false;
        m_pendingPointTablePath.clear();
        emit importChanged();
        // 成功与否分开通知：对话框在成功时关闭，失败时必须留在原地显示原因。
        emit importFinished(succeeded);
    });
    loadConfiguration(settings ? *settings : Iec104Shared::loadClientConnectionSettings());
    loadDisplaySettings();
    m_client.setAutoReconnect(m_autoReconnect);
    m_client.setReconnectIntervalMs(m_reconnectIntervalMs);
    // 构造期间 QML 尚未绑定，恢复点表放到事件循环首轮，避免信号早于界面。
    QTimer::singleShot(0, this, [this] { restoreLastPointTable(); });
    // 语言切换走共享通知源：连接数上限 64，不再为每条连接各装一个全局事件过滤器。
    if (auto *notifier = Iec104Shared::LanguageNotifier::instance()) {
        connect(notifier, &Iec104Shared::LanguageNotifier::languageChanged, this, [this] {
            updateLogDisplayName();
            emit connectionStateChanged();
            emit statisticsChanged();
            emit commandStateChanged();
            // 排查结论是切换语言时由 evaluate() 重新构建的，必须重发才能刷新窗口里的旧语言文案。
            refreshTriage();
        });
    }
    updateLogDisplayName();
    m_filterModel.setSourceModel(&m_dataModel);
    connect(&m_dataModel, &Iec104DataModel::autoScrollRequested,
            this, [this](const QModelIndex &sourceIndex) {
        const QModelIndex visibleIndex = m_filterModel.mapFromSource(sourceIndex);
        if (visibleIndex.isValid())
            emit dataAutoScrollRequested(visibleIndex);
    });
    m_eventFilterModel.setSourceModel(&m_eventModel);
    connect(&m_eventExportWatcher, &QFutureWatcher<QString>::finished, this, [this] {
        QString error;
        try { error = m_eventExportWatcher.result(); }
        catch (...) { error = tr("保存事件历史时发生异常。"); }
        m_eventExporting = false;
        m_eventExportMessage = error.isEmpty()
            ? tr("已导出 %1 条事件。").arg(m_eventExportedRows) : error;
        emit eventExportChanged();
    });
    connect(this, &Iec104ClientController::connectionStateChanged,
            this, &Iec104ClientController::connectionSummaryChanged);
    // 变位/SOE 页签的可用性依赖保留事件数：事件变化时同步刷新页签置灰状态。
    connect(this, &Iec104ClientController::eventHistoryChanged,
            this, &Iec104ClientController::dataCountChanged);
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
            m_coreSession = 0;
            m_triageInterrogationRequest = 0;
            m_interrogationConfirmation = Iec104Triage::InterrogationConfirmation::Unknown;
            m_linkConfirmed = false;
            m_interrogationPending = false;
            m_interrogationCompleted = false;
            m_interrogationFailed = false;
            m_interrogationError.clear();
            m_interrogationTimedOut = false;
            m_interrogationStartedAtUtc = {};
            resetInterrogationWindow();
            m_connectionError.clear();
            // 排查用事实：一次连接尝试从这里开始计时、重新计帧。
            m_attemptTimer.start();
            m_attemptFrames = 0;
            m_attemptFailed = false;
            m_attemptDurationMs = -1;
            // 新会话不继承上一会话的收点与"最近数据时间"：
            // 否则重连后没收到任何数据也会被判成"已收到 N 点"或"变位不上送"。
            m_sessionIoas.clear();
            m_lastDataAtUtc = {};
            // 关联号只在同一会话内有效：新会话不能沿用上一会话的总召证据。
            m_lastInterrogationCorrelationId.clear();
            // 新会话开始，上一会话的命令失败不再作为排查结论。
            m_lastCommandFailed = false;
            m_lastCommandFailure.clear();
            setTriageCommandCorrelation({});
            refreshTriage();
        } else if (state == PowerComm::Iec104::Iec104Client::Connected) {
            m_retryPending = false;
            m_linkConfirmed = true;
            m_connectionError.clear();
            m_attemptFailed = false;
        } else {
            // 只有"连上之后又断"才算一次断链；首次建连失败不计入抖动统计。
            if (m_linkConfirmed && !m_manualDisconnectRequested)
                ++m_disconnectCount;
            m_attemptDurationMs = m_attemptTimer.isValid() ? m_attemptTimer.elapsed() : -1;
            // 手动断开/取消连接不是失败：标记为失败会让排查窗口把一次正常结束
            // 判成"连接无响应"或"STARTDT 未确认"。
            m_attemptFailed = !m_manualDisconnectRequested;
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
        // 连接阶段是排查结论的主输入：每次阶段变化都要重算一次。
        refreshTriage();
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
        refreshTriage();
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
        const bool currentSession = record.sessionId == QString::number(m_logSession)
            && requestId == m_triageInterrogationRequest;
        if (currentSession) {
            m_interrogationPending = false;
            m_interrogationFailed = error.isError();
            // 超时与"被否定/被拒绝"要分开：前者是中断，后者是请求被拒。
            m_interrogationTimedOut = error.isError()
                && error.code == PowerComm::ErrorCode::Timeout;
            if (error.isError()) {
                m_giExpectedDefinitions.clear();
                m_interrogationError = error.message.isEmpty()
                    ? tr("IEC104 错误（错误码 %1）").arg(int(error.code)) : error.message;
            } else {
                m_interrogationCompleted = true;
                m_interrogationError.clear();
                // 总召成功结束才结算完整性/质量，并开始观察自发上送。
                finishInterrogationWindow();
            }
            // 结算完成后再判定：提前发结论会先用空的总召窗口数据报一次"未发现异常"。
            refreshTriage();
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
        if (currentSession) {
            record.metadata.insert(QStringLiteral("giReceivedPoints"), int(m_giPoints.size()));
            record.metadata.insert(QStringLiteral("giSpontaneousPoints"), int(m_giSpontaneousPoints.size()));
            record.metadata.insert(QStringLiteral("giCoverageCompared"), m_giDefinedPoints > 0);
            record.metadata.insert(QStringLiteral("giExpectedPoints"), m_giDefinedPoints);
            record.metadata.insert(QStringLiteral("giMatchedPoints"), m_giDefinedPoints - m_giMissingPoints);
        }
        m_log.enqueueEvent(std::move(record));
        if (!currentSession)
            return;
        setErrorText({});
        emit generalInterrogationCompleted(int(m_giPoints.size()));
    });
    connect(&m_client, &PowerComm::Iec104::Iec104Client::diagnosticOccurred,
            this, [this](const PowerComm::Iec104::ProtocolDiagnostic &diagnostic) {
        // Core 会过滤旧 Worker 回调；额外以单调代次保护产品侧状态，
        // 避免重连后使用上一连接的 TCP 观察。
        if (diagnostic.reason == PowerComm::Iec104::DiagnosticReason::ClientTcpOpened
            && connecting() && !m_manualDisconnectRequested && diagnostic.sessionId != 0
            && diagnostic.sessionId > m_lastCoreSession) {
            m_coreSession = diagnostic.sessionId;
            m_lastCoreSession = diagnostic.sessionId;
            refreshTriage();
        }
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
        using namespace PowerComm::Iec104;
        const auto &description = frame.description;
        if (connected() && m_coreSession != 0 && frame.sessionId == m_coreSession
            && m_interrogationPending && m_triageInterrogationRequest != 0
            && frame.requestId == m_triageInterrogationRequest && !frame.sent
            && frame.exchangeKind == ExchangeKind::GeneralInterrogation
            && description.format == ApduFormat::I && description.parseState == FrameParseState::Parsed
            && description.typeId == 100 && description.cause == 7 && !description.test) {
            m_interrogationConfirmation = description.negative
                ? Iec104Triage::InterrogationConfirmation::Negative
                : Iec104Triage::InterrogationConfirmation::Positive;
            refreshTriage();
        }
        logFrame(frame);
        m_bytesSinceLastTick += static_cast<quint64>(frame.rawBytes.size());
    });
    // Core 在兼容计数通知之前发布详细帧；等待计数已更新再刷新页面统计。
    connect(&m_client, &PowerComm::Iec104::Iec104Client::frameReceived,
            this, [this] {
        // 本次尝试是否收到过对端帧，只能自己累计：Core 通知失败状态前已经清零 rxCount。
        ++m_attemptFrames;
        emit statisticsChanged();
    });
    connect(&m_client, &PowerComm::Iec104::Iec104Client::frameSent,
            this, [this] { emit statisticsChanged(); });
    // 逐点使用 Core 的完整样本：TypeID、COT、公共地址与双点原值都在这里保留下来，
    // 表格的“类型/质量”悬浮说明因此不需要回查报文。
    // 兼容的 yx/ycDataReceived 不带类型信息，也无法表达双点的中间态和不确定态。
    connect(&m_client, &PowerComm::Iec104::Iec104Client::pointSampleReceived,
            this, [this](const PowerComm::Iec104::PointSample &sample) {
        if (Iec104Shared::isStatusTypeId(sample.typeId) && !sample.test && !sample.negative) {
            m_eventModel.appendSample(sample, m_logSession, m_dataModel.statusName(sample.ioa),
                                      QDateTime::currentDateTimeUtc());
        }
        // 实时数据表跨会话保留，不能用它的行数判断"本次会话是否收到数据"。
        const bool firstData = m_sessionIoas.isEmpty();
        m_sessionIoas.insert(sample.ioa);
        m_dataModel.updateSample(sample);

        // --- 排查用的会话事实：只记录，不判断（判断在 Iec104Triage）---
        using PowerComm::Iec104::CauseOfTransmission;
        using PowerComm::Iec104::toValue;
        const bool spontaneous = sample.causeOfTransmission == toValue(CauseOfTransmission::Spontaneous);
        const bool forStation = m_giBroadcast || sample.commonAddress == m_giCommonAddress;
        if (!sample.test && !sample.negative && forStation) {
            if (m_interrogationPending) {
                const PointKind kind = stationInterrogationKind(sample.typeId);
                if (kind != PointKind{}) {
                    const quint64 key = interrogationPointKey(sample.commonAddress, kind, sample.ioa);
                    if (sample.causeOfTransmission == toValue(CauseOfTransmission::InterrogatedByStation)) {
                        m_giPoints.insert(key);
                        if (sample.qualityPresent) {
                            if (sample.quality == 0)
                                ++m_giValidQuality;
                            else
                                ++m_giInvalidQuality;
                        }
                    } else if (spontaneous) {
                        m_giSpontaneousPoints.insert(key);
                    }
                }
            } else if (m_giCompletedAtUtc.isValid() && spontaneous) {
                ++m_spontaneousSinceGi;
            }
        }
        // CP24 缺少日期和小时，无法与当前时间比较；无效时标也不能沿用上一条。
        m_lastDeviceTimestamp = sample.timestamp.kind == PowerComm::Iec104::TimestampKind::Cp56Time2a
            ? Iec104Shared::sampleTimestamp(sample.timestamp) : QDateTime();
        m_timestampFromDevice = m_lastDeviceTimestamp.isValid();

        // 最近一帧业务数据的到达时间必须按帧推进：时标新鲜度要用它判断
        // "报文是否仍在到达"，只在会话首帧记一次会让该判定在 2 分钟后永远不成立。
        m_lastDataAtUtc = QDateTime::currentDateTimeUtc();
        // 排查只看"本次会话首次收到业务数据"这个转折点，不按每帧刷新结论。
        if (firstData)
            refreshTriage();
    });
    connect(&m_client, &PowerComm::Iec104::Iec104Client::commandFinished,
            this, [this](quint8 type, quint32 ioa, bool ok,
                         const QString &description, bool sequenced) {
        if (int(ioa) != m_commandIoa || int(type) != m_commandTypeId)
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
    for (const auto signal : {&QAbstractItemModel::rowsInserted,
                              &QAbstractItemModel::rowsRemoved}) {
        connect(&m_eventModel, signal, this, [this] { emit eventHistoryChanged(); });
        connect(&m_eventFilterModel, signal, this, [this] { emit eventHistoryChanged(); });
    }
    connect(&m_eventModel, &QAbstractItemModel::modelReset,
            this, &Iec104ClientController::eventHistoryChanged);
    connect(&m_eventFilterModel, &QAbstractItemModel::modelReset,
            this, &Iec104ClientController::eventHistoryChanged);

    m_statisticsTimer.setInterval(1000);
    connect(&m_statisticsTimer, &QTimer::timeout, this, [this] {
        m_bitsPerSecond = m_bytesSinceLastTick * 8;
        m_bytesSinceLastTick = 0;
        emit statisticsChanged();
        // 总召静默 15s、自发观察窗 60s、时标陈旧 5min 等排查场景依赖时间流逝，
        // 但这些时刻本身不产生任何事件；用统计定时器的节拍让时间型结论按时出现，
        // 时长文案也持续刷新。只在结论内容真正变化时通知，避免界面每秒整批重建。
        refreshTriage();
    });
}

bool Iec104ClientController::connected() const
{
    return m_client.isConnected();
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
            && m_log.sessionGroupFilter() != sessionGroupId())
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

int Iec104ClientController::activeTabReceivedCount() const
{
    // 页签键与 PointKind 顺序一致（yx/yc/yk/yt/counter）；无匹配时回退全部。
    const int kind = Iec104DataModel::pointKindKeys().indexOf(m_typeFilter) + 1;
    if (kind <= 0)
        return m_dataModel.receivedDataCount();
    return m_dataModel.receivedDataCount(static_cast<Iec104DataModel::PointKind>(kind));
}

QVariantList Iec104ClientController::tabAvailability() const
{
    // 遥信是锚点页签，始终可用；其余类别在点表无定义且无已接收数据时置灰。
    const auto available = [this](Iec104DataModel::PointKind kind) {
        return m_dataModel.receivedDataCount(kind) > 0
            || m_dataModel.definitionCount(kind) > 0;
    };
    return QVariantList{
        true,
        available(Iec104DataModel::PointKind::Yc),
        available(Iec104DataModel::PointKind::Yk),
        available(Iec104DataModel::PointKind::Yt),
        available(Iec104DataModel::PointKind::Counter),
        // 变位/SOE 由遥信产生：点表无遥信点且没有保留事件时置灰。
        available(Iec104DataModel::PointKind::Yx) || m_eventModel.rowCount() > 0};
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
    // 数据区标题按当前页签显示已接收点数，页签切换时同步刷新。
    emit dataCountChanged();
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

void Iec104ClientController::setEventSpontaneousOnly(bool enabled)
{
    if (m_eventSpontaneousOnly == enabled)
        return;
    m_eventSpontaneousOnly = enabled;
    m_eventFilterModel.setSpontaneousOnly(enabled);
    emit eventHistoryChanged();
}

void Iec104ClientController::setEventSearchText(const QString &text)
{
    if (m_eventSearchText == text)
        return;
    m_eventSearchText = text;
    m_eventFilterModel.setSearchText(text);
    emit eventHistoryChanged();
}

void Iec104ClientController::clearEventHistory()
{
    m_eventModel.clear();
}

bool Iec104ClientController::exportEventHistory(const QUrl &url)
{
    if (m_eventExporting)
        return false;
    if (!url.isLocalFile() || url.toLocalFile().isEmpty() || m_eventModel.rowCount() == 0) {
        m_eventExportMessage = tr("请选择本地文件，且事件历史不能为空。");
        emit eventExportChanged();
        return false;
    }
    const auto rows = m_eventModel.snapshot();
    const QString path = url.toLocalFile();
    m_eventExportedRows = rows.size();
    m_eventExporting = true;
    m_eventExportMessage = tr("正在导出事件历史…");
    m_eventExportWatcher.setFuture(QtConcurrent::run([rows, path] {
        return Iec104EventModel::writeCsv(rows, path);
    }));
    emit eventExportChanged();
    return true;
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
    const QString remoteValue = m_commandTypeId == 47
        ? (m_commandCloseValue ? tr("升") : tr("降"))
        : (m_commandCloseValue ? tr("合") : tr("分"));
    switch (m_commandResultKind) {
    case RemoteSelectSent:
        return tr("发送遥控预置：IOA %1，命令值 %2")
            .arg(m_commandIoa).arg(remoteValue);
    case RemoteExecuteSent:
        return tr("发送遥控执行：IOA %1，命令值 %2")
            .arg(m_commandIoa).arg(remoteValue);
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
    m_commandTypeId = 0;
    m_commandValue = 0;
    m_commandStage = CommandIdle;
    m_commandCloseValue = false;
    m_commandSetpointValue = 0.0f;
    m_commandCancelStep = false;
    m_commandResultKind = ResultNone;
    m_commandFailureKind = FailureNone;
    m_commandFailureDetail.clear();
    m_commandCorrelationId.clear();
    m_commandRequestId = 0;
    m_commandSession = 0;
    setTriageCommandCorrelation({});
    // 新命令开始准备：上一次的命令失败不再作为排查结论。
    m_lastCommandFailed = false;
    m_lastCommandFailure.clear();
    refreshTriage();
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
    m_commandSession = 0;
    m_commandCorrelationId.clear();
    setTriageCommandCorrelation({});
    // 新命令提交即覆盖旧结论；若随后失败会重新记录。
    m_lastCommandFailed = false;
    m_lastCommandFailure.clear();
    refreshTriage();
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
    m_commandSession = m_logSession;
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
    return sendTypedSelect(45, close ? 1 : 0);
}

bool Iec104ClientController::sendRemoteExecute(bool close)
{
    return sendTypedExecute(45, close ? 1 : 0, false);
}

bool Iec104ClientController::sendSetpointSelect(double value)
{
    return sendTypedSelect(50, value);
}

bool Iec104ClientController::sendSetpointExecute(double value)
{
    return sendTypedExecute(50, value, false);
}

bool Iec104ClientController::validateTypedCommand(int typeId, double value)
{
    const int pointType = typeId >= 45 && typeId <= 47 ? 3
        : typeId >= 48 && typeId <= 50 ? 4 : 0;
    if (m_commandIoa < 1 || pointType == 0 || m_commandPointType != pointType)
        return false;
    if (!std::isfinite(value)) {
        setErrorText(tr("命令值必须是有限数。"), false);
        return false;
    }
    if ((typeId == 45 && value != 0 && value != 1)
        || ((typeId == 46 || typeId == 47) && value != 1 && value != 2)) {
        setErrorText(tr("遥控命令值无效。"), false);
        return false;
    }
    if (typeId == 48 && (value < -1 || value > 1)) {
        setErrorText(tr("归一化设定值必须在 -1 到 1 之间。"), false);
        return false;
    }
    if (typeId == 49 && (value < -32768 || value > 32767 || std::trunc(value) != value)) {
        setErrorText(tr("标度化设定值必须是 -32768 到 32767 的整数。"), false);
        return false;
    }
    if (typeId == 50 && (value < -std::numeric_limits<float>::max()
                          || value > std::numeric_limits<float>::max())) {
        setErrorText(tr("设定值超出短浮点表示范围。"), false);
        return false;
    }
    return true;
}

bool Iec104ClientController::sendTypedSelect(int typeId, double value)
{
    if ((m_commandStage != CommandIdle && m_commandStage != CommandFailed)
        || !validateTypedCommand(typeId, value))
        return false;
    m_commandTypeId = typeId;
    m_commandValue = typeId == 50 ? double(float(value)) : value;
    m_commandCloseValue = typeId == 45 ? value == 1 : value == 2;
    m_commandSetpointValue = typeId >= 48 ? float(value) : 0.0f;
    m_commandCancelStep = false;
    return beginCommandStep(CommandWaitingSelect,
                            m_commandPointType == 3 ? RemoteSelectSent : SetpointSelectSent,
                            [this] { return m_client.sendTypedCommand(
                                m_commandIoa, quint8(m_commandTypeId), m_commandValue, true); });
}

bool Iec104ClientController::sendTypedExecute(int typeId, double value, bool direct)
{
    if (!validateTypedCommand(typeId, value))
        return false;
    const double commandValue = typeId == 50 ? double(float(value)) : value;
    if (direct) {
        if (m_commandStage != CommandIdle && m_commandStage != CommandFailed)
            return false;
        m_commandTypeId = typeId;
        m_commandValue = commandValue;
        m_commandCloseValue = typeId == 45 ? value == 1 : value == 2;
        m_commandSetpointValue = typeId >= 48 ? float(value) : 0.0f;
        m_commandCancelStep = false;
    } else if (m_commandStage != CommandSelected || typeId != m_commandTypeId
               || commandValue != m_commandValue) {
        return false;
    }
    return beginCommandStep(CommandWaitingExecute,
                            m_commandPointType == 3 ? RemoteExecuteSent : SetpointExecuteSent,
                            [this] { return m_client.sendTypedCommand(
                                m_commandIoa, quint8(m_commandTypeId), m_commandValue, false); });
}

bool Iec104ClientController::cancelCommand()
{
    if (m_commandIoa < 1 || (m_commandPointType != 3 && m_commandPointType != 4)
        // 撤销只对已预置的命令有意义；在途命令仍由 beginCommandStep 拒绝重入。
        || (!commandBusy() && m_commandStage != CommandSelected))
        return false;
    const quint8 type = quint8(m_commandTypeId);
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
    m_commandTypeId = 0;
    m_commandValue = 0;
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
    // 排查联动：命令失败作为会话事实进入问题排查；healthy 之前单独成场景。
    m_lastCommandFailed = true;
    m_lastCommandFailure = commandResultText();
    setTriageCommandCorrelation(m_commandRequestId && m_commandSession == m_logSession
                                    ? m_commandCorrelationId : QString());
    refreshTriage();
    emit commandStateChanged();
}

bool Iec104ClientController::connectToServer(const QString &serverAddress,
                                             int serverPort)
{
    if (connected() || connecting() || importing())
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

    // 重连等待期间 Core 冻结长度；此时所选长度必然与当前长度一致。
    if (m_client.commonAddressSize() != m_commonAddressSize
        && !m_client.setCommonAddressSize(m_commonAddressSize)) {
        setErrorText(tr("无法设置公共地址长度，请断开连接后重试。"), false);
        return false;
    }

    m_manualDisconnectRequested = false;
    ++m_connectionGroup;
    m_connectionAttempt = 0;
    // 手动建连开启新一轮观测：断链次数属于上一段会话，
    // 带进来会把"连上又断"判成新会话的事实。
    m_disconnectCount = 0;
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
    if (!applyServerEndpoint(serverAddress, serverPort))
        return false;

    if (!persistClientSettings()) {
        setErrorText(tr("配置保存失败，请检查当前用户的配置写入权限。"), false);
        return false;
    }
    setErrorText({});
    return true;
}

bool Iec104ClientController::applyServerEndpoint(const QString &serverAddress, int serverPort,
                                                bool validateEndpoint)
{
    if (connected() || connecting()) {
        setErrorText(tr("连接中不能修改配置。"), false);
        return false;
    }

    QString error;
    if (!applyConfiguration(serverAddress, serverPort, &error, validateEndpoint)) {
        setErrorText(error, false);
        return false;
    }

    // Core owns the reconnect timer and snapshots its target at connect time.
    // Cancel a pending retry so a newly saved target cannot be displayed while
    // Core is still reconnecting to the previous endpoint and CA.
    if (retryPending())
        disconnectFromServer();
    return true;
}

QString Iec104ClientController::applyConnectionOptions(int commonAddress,
                                                       const QString &localAddress,
                                                       bool autoReconnect,
                                                       int reconnectIntervalMs,
                                                       int commonAddressSize)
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
    if (commonAddressSize != 1 && commonAddressSize != 2)
        return reject(tr("公共地址长度必须为 1 或 2 字节。"));
    if (commonAddressSize == 1 && (commonAddress < 1 || commonAddress > 254))
        return reject(tr("1 字节公共地址的站地址必须为 1–254。"));
    const QString local = localAddress.trimmed();
    if (!local.isEmpty() && !Iec104Shared::parseRemoteAddress(local, nullptr))
        return reject(tr("本地 IP 无效；留空时由系统自动选择。"));
    if (reconnectIntervalMs < Iec104Shared::MinimumReconnectIntervalMs
        || reconnectIntervalMs > Iec104Shared::MaximumReconnectIntervalMs)
        return reject(tr("自动重连间隔必须在 1–300 秒之间。"));

    if (m_validateEndpoint) {
        const auto conflict = m_validateEndpoint(m_serverAddress, m_serverPort, commonAddress);
        if (!conflict.isEmpty()) return reject(conflict);
    }
    const auto previous = connectionSettings();
    const bool changed = m_commonAddress != commonAddress || m_commonAddressSize != commonAddressSize
        || m_localAddress != local
        || m_autoReconnect != autoReconnect
        || m_reconnectIntervalMs != reconnectIntervalMs;
    m_commonAddress = commonAddress;
    m_commonAddressSize = commonAddressSize;
    m_localAddress = local;
    m_autoReconnect = autoReconnect;
    m_reconnectIntervalMs = reconnectIntervalMs;
    if (!persistClientSettings()) {
        loadConfiguration(previous);
        return reject(tr("配置保存失败，请检查当前用户的配置写入权限。"));
    }
    m_client.setAutoReconnect(m_autoReconnect);
    m_client.setReconnectIntervalMs(m_reconnectIntervalMs);
    if (changed)
        emit configurationChanged();
    setErrorText({});
    return {};
}

QString Iec104ClientController::applyAdvancedSettings(int commonAddress,
                                                      const QString &localAddress)
{
    return applyConnectionOptions(commonAddress, localAddress, m_autoReconnect,
                                  m_reconnectIntervalMs, m_commonAddressSize);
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
        // 关联号在移入日志前先留存：移出后 submitted 已为空，取不到值。
        m_lastInterrogationCorrelationId = record.correlationId;
        m_log.enqueueEvent(std::move(submitted));
        m_interrogationLogContexts.insert(requestId, std::move(record));
        m_interrogationPending = true;
        m_interrogationCompleted = false;
        m_triageInterrogationRequest = requestId;
        m_interrogationConfirmation = Iec104Triage::InterrogationConfirmation::Unknown;
        m_interrogationFailed = false;
        m_interrogationError.clear();
        m_interrogationTimedOut = false;
        m_interrogationStartedAtUtc = QDateTime::currentDateTimeUtc();
        resetInterrogationWindow();
        m_giCommonAddress = quint16(m_commonAddress);
        m_giBroadcast = m_commonAddress == (m_commonAddressSize == 1 ? 255 : 65535);
        if (!m_giBroadcast)
            m_giExpectedDefinitions = m_dataModel.definitions();
        emit connectionSummaryChanged();
        refreshTriage();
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

QString Iec104ClientController::counterQualityFlagText(int quality) const
{
    return Iec104Shared::counterQualityFlagText(quint8(quality));
}

bool Iec104ClientController::applyConfiguration(
    const QString &serverAddress, int serverPort, QString *error, bool validateEndpoint)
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

    if (validateEndpoint && m_validateEndpoint) {
        *error = m_validateEndpoint(remote, serverPort, m_commonAddress);
        if (!error->isEmpty()) return false;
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

void Iec104ClientController::loadDisplaySettings()
{
    m_dataToolTips = Iec104Shared::loadDisplaySettings().dataToolTips;
}

void Iec104ClientController::setDataToolTips(bool enabled)
{
    if (m_dataToolTips == enabled)
        return;
    m_dataToolTips = enabled;
    if (!Iec104Shared::saveDisplaySettings({m_dataToolTips}))
        setErrorText(tr("显示设置保存失败，请检查配置写入权限。"), false);
    emit dataToolTipsChanged();
}

void Iec104ClientController::loadConfiguration(const Iec104Shared::ClientConnectionSettings &settings)
{
    m_serverAddress = settings.serverAddress;
    m_serverPort = settings.serverPort;
    m_commonAddress = settings.commonAddress;
    m_commonAddressSize = settings.commonAddressSize;
    m_localAddress = settings.localAddress;
    m_autoReconnect = settings.autoReconnect;
    m_reconnectIntervalMs = settings.reconnectIntervalMs;
    m_savedPointTablePath = settings.pointTablePath;
}

bool Iec104ClientController::persistClientSettings()
{
    if (m_managedSettings)
        return !m_settingsWriter || m_settingsWriter();
    return Iec104Shared::saveClientConnectionSettings(connectionSettings());
}

Iec104Shared::ClientConnectionSettings Iec104ClientController::connectionSettings() const
{
    Iec104Shared::ClientConnectionSettings settings;
    settings.serverAddress = m_serverAddress;
    settings.serverPort = m_serverPort;
    settings.commonAddress = m_commonAddress;
    settings.commonAddressSize = m_commonAddressSize;
    settings.localAddress = m_localAddress;
    settings.autoReconnect = m_autoReconnect;
    settings.reconnectIntervalMs = m_reconnectIntervalMs;
    settings.pointTablePath = m_savedPointTablePath;
    return settings;
}

void Iec104ClientController::restoreLastPointTable()
{
    if (m_savedPointTablePath.isEmpty() || importing()
        || m_dataModel.pointDefinitionCount() > 0)
        return;
    if (m_savedPointTablePath == Iec104PointImporter::examplePath()) {
        m_restoringPointTable = true;
        if (!loadExamplePointTable())
            m_restoringPointTable = false;
        return;
    }
    // 文件被移动或删除时保持空点表：用户手动选择即可，不把它当成启动错误；
    // 但原因要留在点表状态上，供连接卡片直接显示。
    if (!QFileInfo::exists(m_savedPointTablePath)) {
        m_importMessage = tr("点表文件不存在：%1").arg(m_savedPointTablePath);
        emit importChanged();
        return;
    }
    m_restoringPointTable = true;
    if (!importPointTable(QUrl::fromLocalFile(m_savedPointTablePath)))
        m_restoringPointTable = false;
}

void Iec104ClientController::resetInterrogationWindow()
{
    m_giExpectedDefinitions.clear();
    m_giPoints.clear();
    m_giSpontaneousPoints.clear();
    m_giCommonAddress = 0;
    m_giBroadcast = false;
    m_giValidQuality = 0;
    m_giInvalidQuality = 0;
    m_giDefinedPoints = 0;
    m_giMissingPoints = 0;
    m_giMissingExamples.clear();
    m_giCompletedAtUtc = {};
    m_spontaneousSinceGi = 0;
}

void Iec104ClientController::finishInterrogationWindow()
{
    m_giCompletedAtUtc = QDateTime::currentDateTimeUtc();
    m_spontaneousSinceGi = 0;

    // The point list belongs to one station and has no per-row common address.
    // A broadcast may receive multiple stations; it is not a coverage baseline.
    if (m_giBroadcast)
        return;

    int defined = 0;
    int missing = 0;
    QStringList examples;
    for (const Iec104PointDefinition &point : std::as_const(m_giExpectedDefinitions)) {
        const auto kind = static_cast<PointKind>(point.type);
        if (kind != PointKind::Yx && kind != PointKind::Yc)
            continue;
        ++defined;
        if (m_giPoints.contains(interrogationPointKey(m_giCommonAddress, kind, quint32(point.ioa))))
            continue;
        ++missing;
        // 结论正文只引用前 3 个，其余留给界面清单，避免把整表塞进一句话。
        if (examples.size() < 50) {
            const QString name = point.name.isEmpty() ? tr("未命名点") : point.name;
            examples.append(QStringLiteral("%1 · %2 %3")
                                .arg(kind == PointKind::Yx ? tr("遥信") : tr("遥测"),
                                     Iec104Shared::formatIoa(quint32(point.ioa)), name));
        }
    }
    m_giExpectedDefinitions.clear();
    m_giDefinedPoints = defined;
    m_giMissingPoints = missing;
    m_giMissingExamples = examples;
}

Iec104Triage::Input Iec104ClientController::triageInput() const
{
    Iec104Triage::Input input;
    input.connecting = connecting();
    input.connected = connected();
    input.retryPending = retryPending();
    input.manualDisconnect = m_manualDisconnectRequested;
    input.attemptFailed = m_attemptFailed;
    input.tcpOpened = m_coreSession != 0;
    // 会话曾经建立、现在已断开：这是"掉线"，不是"连接尝试失败"。
    input.linkLost = m_linkConfirmed && !input.connected && !input.manualDisconnect;
    if (m_attemptFailed) {
        input.attemptDurationMs = m_attemptDurationMs;
    } else if (m_attemptTimer.isValid()) {
        input.attemptDurationMs = m_attemptTimer.elapsed();
    }
    input.attemptReceivedFrames = m_attemptFrames;
    input.interrogationPending = m_interrogationPending;
    input.interrogationCompleted = m_interrogationCompleted;
    input.interrogationFailed = m_interrogationFailed;
    input.interrogationTimedOut = m_interrogationTimedOut;
    input.interrogationError = m_interrogationError;
    input.interrogationConfirmation = m_interrogationConfirmation;
    if (m_interrogationStartedAtUtc.isValid()) {
        input.interrogationElapsedMs = m_interrogationStartedAtUtc.msecsTo(
            QDateTime::currentDateTimeUtc());
    }
    // 只统计本次会话收到过的点：结论里的"已收到 N 点"必须与会话一致。
    input.receivedDataCount = int(m_sessionIoas.size());
    if (m_lastDataAtUtc.isValid()) {
        input.lastDataAgeMs = m_lastDataAtUtc.msecsTo(QDateTime::currentDateTimeUtc());
    }
    input.pointDefinitionCount = pointDefinitionCount();
    input.disconnectCount = m_disconnectCount;
    input.lastError = m_connectionError;
    input.lastCommandFailed = m_lastCommandFailed;
    input.lastCommandFailure = m_lastCommandFailure;
    input.giReceivedPoints = int(m_giPoints.size());
    input.giDefinedPoints = m_giDefinedPoints;
    input.giMissingPoints = m_giMissingPoints;
    input.giMissingExamples = m_giMissingExamples;
    input.giValidQuality = m_giValidQuality;
    input.giInvalidQuality = m_giInvalidQuality;
    input.timestampFromDevice = m_timestampFromDevice;
    if (m_timestampFromDevice && m_lastDeviceTimestamp.isValid()) {
        // 装置时标与本机时间的差：整小时附近按"时区/时钟"解释，否则按"数据未刷新"解释。
        input.lastTimestampAgeMs = m_lastDeviceTimestamp.msecsTo(
            QDateTime::currentDateTimeUtc());
    }
    if (m_giCompletedAtUtc.isValid()) {
        input.giCompletedAgeMs = m_giCompletedAtUtc.msecsTo(
            QDateTime::currentDateTimeUtc());
    }
    input.spontaneousSinceGi = m_spontaneousSinceGi;
    return input;
}

QVariantMap Iec104ClientController::triageToMap(const Iec104Triage::Verdict &verdict) const
{
    const auto applicabilityText = [](Iec104Triage::Applicability value) {
        switch (value) {
        case Iec104Triage::Applicability::Holds: return QStringLiteral("holds");
        case Iec104Triage::Applicability::DoesNotHold: return QStringLiteral("doesNotHold");
        case Iec104Triage::Applicability::Insufficient: return QStringLiteral("insufficient");
        }
        return QStringLiteral("insufficient");
    };
    const auto severityText = [](Iec104Triage::Severity value) {
        switch (value) {
        case Iec104Triage::Severity::Ok: return QStringLiteral("ok");
        case Iec104Triage::Severity::Warning: return QStringLiteral("warning");
        case Iec104Triage::Severity::Critical: return QStringLiteral("critical");
        }
        return QStringLiteral("ok");
    };
    const auto stepStateText = [](Iec104Triage::StepState value) {
        switch (value) {
        case Iec104Triage::StepState::Done: return QStringLiteral("done");
        case Iec104Triage::StepState::Failed: return QStringLiteral("failed");
        case Iec104Triage::StepState::Running: return QStringLiteral("running");
        case Iec104Triage::StepState::Skipped: return QStringLiteral("skipped");
        }
        return QStringLiteral("skipped");
    };

    // 步骤名称属于产品用语，放在控制器这一层，判定引擎只负责状态。
    static const QStringList stepNames{tr("TCP 建立"), tr("STARTDT"),
                                       tr("总召请求"), tr("总召过程"),
                                       tr("数据更新")};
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

    QVariantMap map;
    map.insert(QStringLiteral("sceneKey"), verdict.sceneKey);
    map.insert(QStringLiteral("title"), Iec104Triage::sceneTitle(verdict.sceneKey));
    map.insert(QStringLiteral("applicability"), applicabilityText(verdict.applicability));
    map.insert(QStringLiteral("severity"), severityText(verdict.severity));
    map.insert(QStringLiteral("where"), verdict.where);
    map.insert(QStringLiteral("headline"), verdict.headline);
    map.insert(QStringLiteral("reason"), verdict.reason);
    map.insert(QStringLiteral("actions"), verdict.actions);
    map.insert(QStringLiteral("excluded"), excluded);
    map.insert(QStringLiteral("steps"), steps);
    map.insert(QStringLiteral("boundary"), verdict.boundary);
    return map;
}

QVariantMap Iec104ClientController::triage() const
{
    return triageToMap(Iec104Triage::evaluate(triageInput()));
}

void Iec104ClientController::refreshTriage()
{
    const QVariantMap current = triage();
    const QVariantMap details = triageDetails();
    if (current == m_publishedTriage && details == m_publishedTriageDetails)
        return;
    m_publishedTriage = current;
    m_publishedTriageDetails = details;
    emit triageChanged();
}

QString Iec104ClientController::triageSceneKey() const
{
    return Iec104Triage::evaluate(triageInput()).sceneKey;
}

QVariantMap Iec104ClientController::triageDetails() const
{
    QVariantList missing;
    missing.reserve(m_giMissingExamples.size());
    for (const QString &example : m_giMissingExamples)
        missing.append(example);

    QVariantMap details;
    details.insert(QStringLiteral("interrogationCompleted"), m_interrogationCompleted);
    details.insert(QStringLiteral("definedCount"), m_giDefinedPoints);
    details.insert(QStringLiteral("matchedCount"), m_giDefinedPoints - m_giMissingPoints);
    details.insert(QStringLiteral("windowSpontaneousCount"), int(m_giSpontaneousPoints.size()));
    details.insert(QStringLiteral("receivedCount"), int(m_giPoints.size()));
    details.insert(QStringLiteral("missingCount"), m_giMissingPoints);
    details.insert(QStringLiteral("missingExamples"), missing);
    details.insert(QStringLiteral("qualityValid"), m_giValidQuality);
    details.insert(QStringLiteral("qualityInvalid"), m_giInvalidQuality);
    details.insert(QStringLiteral("spontaneousCount"), m_spontaneousSinceGi);
    return details;
}

QVariantList Iec104ClientController::triageEvidence() const
{
    QVariantList items;
    // 关联号在建链时清空，非空即代表"本次会话最近一次总召"；
    // 断链之后仍可回看这组报文，因此不再按场景过滤。
    if (!m_lastInterrogationCorrelationId.isEmpty()) {
        items.append(QVariantMap{
            {QStringLiteral("summary"), tr("最近一次总召请求及其应答")},
            {QStringLiteral("detail"), tr("按关联号定位，只显示本次总召相关的报文")},
            {QStringLiteral("kind"), QStringLiteral("correlation")},
            {QStringLiteral("anchor"), m_lastInterrogationCorrelationId}});
    }
    return items;
}

void Iec104ClientController::setTriageCommandCorrelation(const QString &correlation)
{
    if (m_triageCommandCorrelationId == correlation)
        return;
    m_triageCommandCorrelationId = correlation;
    emit triageCommandEvidenceChanged();
}

QVariantList Iec104ClientController::triageCommandEvidence() const
{
    if (!m_lastCommandFailed || m_triageCommandCorrelationId.isEmpty())
        return {};
    return {QVariantMap{
        {QStringLiteral("summary"), tr("最近一次命令请求及其应答")},
        {QStringLiteral("detail"), tr("按关联号定位本次命令请求相关的报文")},
        {QStringLiteral("kind"), QStringLiteral("correlation")},
        {QStringLiteral("anchor"), m_triageCommandCorrelationId}}};
}

bool Iec104ClientController::locateTriageCommandEvidence(int index)
{
    const QVariantList items = triageCommandEvidence();
    if (index < 0 || index >= items.size())
        return false;
    return m_log.navigateToRelatedFrames(
               QStringLiteral("IEC104"), QString::fromLatin1(Iec104Shared::ClientChannelId),
               QString::number(m_logSession), items.at(index).toMap().value(QStringLiteral("anchor")).toString())
        && m_log.frameCount() > 0;
}

bool Iec104ClientController::locateTriageEvidence(int index)
{
    const QVariantList items = triageEvidence();
    if (index < 0 || index >= items.size())
        return false;
    const QVariantMap item = items.at(index).toMap();
    if (item.value(QStringLiteral("kind")).toString() != QLatin1String("correlation"))
        return false;
    return m_log.navigateToRelatedFrames(
               QStringLiteral("IEC104"),
               QString::fromLatin1(Iec104Shared::ClientChannelId),
               QString::number(m_logSession),
               item.value(QStringLiteral("anchor")).toString())
        && m_log.frameCount() > 0;
}

bool Iec104ClientController::copyTriageMissingList()
{
    if (m_giMissingExamples.isEmpty())
        return false;
    QStringList lines;
    lines.reserve(m_giMissingExamples.size() + 1);
    lines.append(tr("本次总召应收 %1 点，匹配 %2 点，缺 %3 点（前 %4 个）：")
                     .arg(m_giDefinedPoints)
                     .arg(m_giDefinedPoints - m_giMissingPoints)
                     .arg(m_giMissingPoints)
                     .arg(m_giMissingExamples.size()));
    lines.append(m_giMissingExamples);
    Iec104Shared::copyTextToClipboard(lines.join(QLatin1Char('\n')));
    return true;
}

QVariantMap Iec104ClientController::triageScene(const QString &sceneKey) const
{
    return triageToMap(Iec104Triage::evaluateScene(sceneKey, triageInput()));
}

QVariantList Iec104ClientController::triageScenes() const
{
    QVariantList scenes;
    for (const QString &key : Iec104Triage::sceneKeys()) {
        scenes.append(QVariantMap{{QStringLiteral("sceneKey"), key},
                                  {QStringLiteral("title"), Iec104Triage::sceneTitle(key)}});
    }
    return scenes;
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
            tr("公共地址 %1 · IOA %2 · TI %3")
                .arg(m_commonAddress).arg(m_commandIoa).arg(m_commandTypeId));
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
    metadata.insert(QStringLiteral("sessionGroupId"), sessionGroupId());
    // 组标签带连接名：多条连接各自的连接组编号都会从 1 开始，只靠编号无法区分。
    QString groupLabel = tr("连接组 %1 · %2").arg(m_connectionGroup).arg(m_logRemoteEndpoint);
    if (!m_connectionName.isEmpty())
        groupLabel = m_connectionName + QStringLiteral(" · ") + groupLabel;
    metadata.insert(QStringLiteral("sessionGroupLabel"), groupLabel);
    metadata.insert(QStringLiteral("connectionAttempt"), m_connectionAttempt);
    metadata.insert(QStringLiteral("sessionLabel"), tr("组 %1 · 尝试 %2 · 会话 %3 · %4")
        .arg(m_connectionGroup).arg(m_connectionAttempt).arg(m_logSession).arg(m_logRemoteEndpoint));
}

QString Iec104ClientController::sessionGroupId() const
{
    // 连接 id 只在连接列表托管时存在；未托管连接（单连接兼容与测试）
    // 保持旧格式，既有日志筛选与诊断契约不变。
    return m_connectionId.isEmpty()
        ? QStringLiteral("iec104-client-%1").arg(m_connectionGroup)
        : QStringLiteral("iec104-client-%1-%2").arg(m_connectionId).arg(m_connectionGroup);
}

void Iec104ClientController::setConnectionIdentity(const QString &id, const QString &name)
{
    const QString normalizedId = id.trimmed();
    const QString normalizedName = name.trimmed();
    if (m_connectionId == normalizedId && m_connectionName == normalizedName)
        return;
    m_connectionId = normalizedId;
    m_connectionName = normalizedName;
    updateLogDisplayName();
}

void Iec104ClientController::updateLogDisplayName()
{
    // 日志面板标题与诊断包清单的来源名：追加连接名后，多条客户端连接可区分。
    const QString base = tr("IEC104 客户端通信");
    m_log.setProtocolDisplayName(m_connectionName.isEmpty()
        ? base : base + QStringLiteral(" · ") + m_connectionName);
}

QUrl Iec104ClientController::pointTableFolder() const
{
    const QString directory = Iec104Shared::loadPointTableDirectory();
    return directory.isEmpty() ? QUrl() : QUrl::fromLocalFile(directory);
}

bool Iec104ClientController::examplePointTable() const
{
    return pointDefinitionCount() > 0 && m_savedPointTablePath == Iec104PointImporter::examplePath();
}

bool Iec104ClientController::exampleNeedsConfirmation() const
{
    return examplePointTable() && !QHostAddress(m_serverAddress).isLoopback();
}

bool Iec104ClientController::canReplacePointTableOffline() const
{
    return !importing() && !connected() && !connecting() && !retryPending()
        && !commandBusy() && !commandSelected();
}

bool Iec104ClientController::importPointTable(const QUrl &url, const QString &encoding)
{
    if (importing() || commandBusy() || commandSelected()) return false;
    m_importMessage = tr("正在解析点表…");
    const QFileInfo fileInfo(url.toLocalFile());
    m_pendingPointTablePath = fileInfo.absoluteFilePath();
    const bool started = m_importer.load(url, encoding, Iec104DataModel::MaximumRows, false, true);
    if (!started) {
        m_pendingPointTablePath.clear();
        return false;
    }
    // 记下本次点表所在目录，下次“选择点表”直接回到该位置。
    Iec104Shared::savePointTableDirectory(fileInfo.absolutePath());
    return true;
}

bool Iec104ClientController::generatePointTable(int statusCount, int measurementCount, int counterCount)
{
    if (!canReplacePointTableOffline())
        return false;
    m_importMessage = tr("正在生成点表…");
    return m_importer.generate(statusCount, measurementCount, counterCount);
}

bool Iec104ClientController::loadExamplePointTable()
{
    if (!canReplacePointTableOffline())
        return false;
    m_importMessage = tr("正在解析点表…");
    m_pendingPointTablePath = Iec104PointImporter::examplePath();
    return m_importer.loadExample(Iec104DataModel::MaximumRows, false);
}

bool Iec104ClientController::clearPointTable()
{
    if (!canReplacePointTableOffline())
        return false;
    const QString previousPath = m_savedPointTablePath;
    m_savedPointTablePath.clear();
    if (!persistClientSettings()) {
        m_savedPointTablePath = previousPath;
        setErrorText(tr("连接配置保存失败，原点表已保留。"), false);
        return false;
    }
    resetCommand();
    m_dataModel.setPointDefinitions({}, false);
    m_pointTableName.clear();
    m_importMessage.clear();
    setErrorText({});
    emit importChanged();
    return true;
}

bool Iec104ClientController::saveExamplePointTable(const QUrl &url)
{
    return m_importer.saveExample(url);
}
