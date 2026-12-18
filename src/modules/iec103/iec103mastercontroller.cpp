#include "iec103mastercontroller.h"

#include "iec103framelog.h"

#include <QFileInfo>
#include <QSerialPortInfo>
#include <QtConcurrentRun>
#include <utility>

using namespace PowerComm::Iec103;

Iec103MasterController::Iec103MasterController(QObject *parent) : QObject(parent)
{
    m_log.setProtocolDisplayName(QStringLiteral("IEC 103"));
    connect(&m_master, &Iec103DiagnosticMaster::stateChanged, this, &Iec103MasterController::stateChanged);
    connect(&m_master, &Iec103DiagnosticMaster::diagnosticStatsChanged,
            this, &Iec103MasterController::diagnosticsChanged);
    connect(&m_master, &Iec103DiagnosticMaster::frameObserved, this, [this](bool outgoing, const QByteArray &bytes) {
        if (!outgoing)
            Iec103FrameLog::addRawReceive(m_log, m_channel, QStringLiteral("iec103-%1").arg(m_session),
                                        m_remote, bytes);
    });
    connect(&m_master, &Iec103DiagnosticMaster::detailedFrameObserved,
            this, [this](const Iec103DiagnosticFrame &frame) {
        Iec103FrameLog::addFrame(m_log, m_channel, QStringLiteral("iec103-%1").arg(m_session), m_remote, frame);
    });
    connect(&m_master, &Iec103DiagnosticMaster::pointReceived, this, &Iec103MasterController::acceptPoint);
    connect(&m_master, &Iec103DiagnosticMaster::diagnostic, this, [this](const QString &message) {
        setFeedback(message, true);
        logEvent(message, QStringLiteral("warning"));
    });
    connect(&m_master, &Iec103DiagnosticMaster::interrogationFinished, this,
            [this](bool completed, const QString &detail) {
        const QString message = detail.isEmpty()
            ? (completed ? tr("总召完成") : tr("总召未完成")) : detail;
        setFeedback(message, !completed);
        logEvent(message, completed ? QStringLiteral("info") : QStringLiteral("warning"));
    });
    connect(&m_mappingReader, &QFutureWatcher<Iec103Mapping::ReadResult>::finished, this, [this] {
        const auto result = m_mappingReader.result();
        m_mappingLoading = false;
        emit mappingLoadingChanged();
        if (m_mappingRequestStation != m_viewStation) {
            setFeedback(tr("导入期间已切换装置，请重新导入点表。"), true);
            return;
        }
        if (!result.error.isEmpty()) {
            setFeedback(result.error, true);
            return;
        }
        applyMapping(result.table, m_mappingRequestName);
        setFeedback(tr("已导入 %1 个点位。").arg(result.table.size()));
    });
    refreshPorts();
}

QVariantMap Iec103MasterController::diagnostics() const
{
    using Stage = Iec103DiagnosticStage;
    using Issue = Iec103DiagnosticIssue;
    const auto stats = m_master.diagnosticStats();
    const auto stage = [](Stage value) {
        switch (value) {
        case Stage::Idle: return QStringLiteral("idle");
        case Stage::Pending: return QStringLiteral("pending");
        case Stage::Succeeded: return QStringLiteral("succeeded");
        case Stage::Failed: return QStringLiteral("failed");
        case Stage::Canceled: return QStringLiteral("canceled");
        }
        return QStringLiteral("idle");
    };

    QString issue;
    switch (stats.latestIssue) {
    case Issue::None: break;
    case Issue::InvalidConfiguration: issue = tr("连接参数未通过校验。"); break;
    case Issue::SerialOpenFailed: issue = tr("未能打开串口。"); break;
    case Issue::SerialIoError: issue = tr("串口报告读写错误。"); break;
    case Issue::SerialDisconnected: issue = tr("串口已断开。"); break;
    case Issue::LinkInitializationTimeout: issue = tr("握手阶段未收到符合当前请求的应答。"); break;
    case Issue::PollTimeout: issue = tr("轮询阶段未收到符合当前请求的应答。"); break;
    case Issue::InterrogationAckTimeout: issue = tr("总召请求未收到确认。"); break;
    case Issue::InterrogationEndTimeout: issue = tr("未收到匹配本次扫描序号的总召结束报文。"); break;
    case Issue::LinkRejected: issue = tr("装置回复拒绝或不支持当前链路请求。"); break;
    case Issue::DataFlowBlocked: issue = tr("装置回复暂不能接收数据（DFC）。"); break;
    case Issue::ChecksumMismatch: issue = tr("收到校验不符的 FT1.2 帧。"); break;
    case Issue::LinkAddressMismatch: issue = tr("收到链路地址不匹配的帧。"); break;
    case Issue::CommonAddressMismatch: issue = tr("收到公共地址不匹配的 ASDU。"); break;
    case Issue::MalformedAsdu: issue = tr("收到的 ASDU 长度或结构不符合预期。"); break;
    }
    QString mismatch;
    if (stats.lastAddressMismatch == Issue::LinkAddressMismatch)
        mismatch = tr("链路地址：收到 %1，配置 %2。").arg(stats.receivedAddress).arg(stats.expectedAddress);
    else if (stats.lastAddressMismatch == Issue::CommonAddressMismatch)
        mismatch = tr("公共地址：收到 %1，配置 %2。").arg(stats.receivedAddress).arg(stats.expectedAddress);
    return {
        {QStringLiteral("serial"), stage(stats.serial)},
        {QStringLiteral("handshake"), stage(stats.handshake)},
        {QStringLiteral("polling"), stage(stats.polling)},
        {QStringLiteral("interrogation"), stage(stats.interrogation)},
        {QStringLiteral("lastAcceptedResponse"), stats.lastAcceptedResponseAt.toLocalTime().toString(
             QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"))},
        {QStringLiteral("timeouts"), QVariant::fromValue(stats.timeouts)},
        {QStringLiteral("retries"), QVariant::fromValue(stats.retries)},
        {QStringLiteral("checksumFailures"), QVariant::fromValue(stats.checksumFailures)},
        {QStringLiteral("addressMismatches"), QVariant::fromValue(stats.addressMismatches)},
        {QStringLiteral("lastIssue"), issue},
        {QStringLiteral("lastAddressMismatch"), mismatch}
    };
}

void Iec103MasterController::refreshPorts()
{
    QStringList ports;
    for (const auto &port : QSerialPortInfo::availablePorts())
        ports.append(port.portName());
    ports.removeDuplicates();
    ports.sort(Qt::CaseInsensitive);
    if (ports != m_serialPorts) {
        m_serialPorts = std::move(ports);
        emit serialPortsChanged();
    }
}

bool Iec103MasterController::connectSerial(const QString &port, int baud, int parity, int stopBits,
                                           const QString &linkAddress, const QString &commonAddress)
{
    if (serialOpen())
        return false;
    bool linkOk = false;
    bool commonOk = false;
    const int link = linkAddress.toInt(&linkOk);
    const int common = commonAddress.toInt(&commonOk);
    if (port.trimmed().isEmpty() || (baud != 9600 && baud != 19200)
        || parity < 0 || parity > 2 || (stopBits != 1 && stopBits != 2)
        || !linkOk || !commonOk || link < 0 || link > 254 || common < 0 || common > 254) {
        setFeedback(tr("请选择串口并填写 0–254 的链路地址和公共地址。"), true);
        return false;
    }

    m_channel = port.trimmed();
    m_remote = tr("链路 %1 · 公共地址 %2").arg(link).arg(common);
    ++m_session;
    setFeedback({});
    Iec103SerialConfig config;
    config.portName = m_channel;
    config.baudRate = baud;
    config.parity = parity;
    config.stopBits = stopBits;
    if (!m_master.open(config, quint8(link), quint8(common))) {
        if (m_feedback.isEmpty())
            setFeedback(tr("串口未能打开。"), true);
        return false;
    }

    m_indications.clear();
    m_measurements.clear();
    m_events.clear();
    const QString stationKey = QStringLiteral("%1/%2/%3").arg(m_channel).arg(link).arg(common);
    if (!m_viewStation.isEmpty() && stationKey != m_viewStation && m_mappingCount > 0) {
        applyMapping({}, {});
        setFeedback(tr("已切换装置，原点表已卸载。请导入此装置的点表。"));
    }
    m_viewStation = stationKey;
    m_viewChannel = m_channel;
    m_viewSession = QStringLiteral("iec103-%1").arg(m_session);
    logEvent(tr("串口已打开，正在建立链路。"), QStringLiteral("info"));
    return true;
}

void Iec103MasterController::disconnectSerial()
{
    m_master.close();
    setFeedback(tr("已断开串口。"));
    logEvent(m_feedback, QStringLiteral("info"));
}

bool Iec103MasterController::interrogate()
{
    if (!linkReady() || scanning())
        return false;
    setFeedback({});
    if (!m_master.interrogate())
        return false;
    logEvent(tr("启动总召"), QStringLiteral("info"));
    return true;
}

bool Iec103MasterController::loadMapping(const QUrl &csv)
{
    if (m_mappingLoading)
        return false;
    if (!csv.isLocalFile() || csv.toLocalFile().isEmpty()) {
        setFeedback(tr("请选择本地 CSV 点表。"), true);
        return false;
    }
    m_mappingRequestName = QFileInfo(csv.toLocalFile()).fileName();
    m_mappingRequestStation = m_viewStation;
    m_mappingLoading = true;
    emit mappingLoadingChanged();
    m_mappingReader.setFuture(QtConcurrent::run([csv] { return Iec103Mapping::read(csv); }));
    return true;
}

void Iec103MasterController::clearMapping()
{
    if (!m_mappingLoading) {
        applyMapping({}, {});
        setFeedback(tr("已卸载点表，保留原始点值。"));
    }
}

void Iec103MasterController::applyMapping(const QHash<int, Iec103Mapping::Record> &table, const QString &name)
{
    m_indications.setMapping(table);
    m_measurements.setMapping(table);
    m_events.setMapping(table);
    m_mappingCount = table.size();
    m_mappingName = name;
    emit mappingChanged();
}

bool Iec103MasterController::showEventFrame(const QString &reference)
{
    if (reference.isEmpty())
        return false;
    if (!m_log.navigateToRelatedFrames(QStringLiteral("IEC 103"), m_viewChannel, m_viewSession, reference)
        || m_log.selectedFrameCorrelationId() != reference) {
        setFeedback(tr("对应报文目前不在可查看的日志中，请检查暂停或保留范围。"), true);
        return false;
    }
    return true;
}

void Iec103MasterController::setFeedback(const QString &message, bool warning)
{
    if (m_feedback == message && m_feedbackWarning == warning)
        return;
    m_feedback = message;
    m_feedbackWarning = warning;
    emit feedbackChanged();
}

void Iec103MasterController::logEvent(const QString &message, const QString &severity)
{
    CommunicationEventRecord record;
    record.protocol = QStringLiteral("IEC 103");
    record.channelId = m_channel;
    record.sessionId = QStringLiteral("iec103-%1").arg(m_session);
    record.localEndpoint = m_channel;
    record.remoteEndpoint = m_remote;
    record.categoryKey = QStringLiteral("link");
    record.categoryLabel = tr("串口与链路");
    record.summary = message;
    record.severity = severity;
    m_log.enqueueEvent(std::move(record));
}

void Iec103MasterController::acceptPoint(const Iec103DiagnosticPoint &point)
{
    const bool measured = point.typeId == 3 || point.typeId == 9;
    const Iec103ReadModel::Row row{point.function, point.information, point.typeId, point.cause,
                                 measured ? int(point.measurementIndex) : -1,
                                 point.value, point.quality, point.deviceTime, QTime::currentTime(),
                                 point.frameId != 0 ? QString::number(point.frameId) : QString{}};
    if (measured)
        m_measurements.store(row);
    else
        m_indications.store(row);
    if (point.event) {
        m_events.store(row);
        if (!row.frameReference.isEmpty()) {
            CommunicationEventRecord record;
            record.protocol = QStringLiteral("IEC 103");
            record.channelId = m_channel;
            record.sessionId = QStringLiteral("iec103-%1").arg(m_session);
            record.localEndpoint = m_channel;
            record.remoteEndpoint = m_remote;
            record.categoryKey = QStringLiteral("soe");
            record.categoryLabel = QStringLiteral("SOE");
            record.summary = tr("FUN %1 / INF %2 · %3").arg(point.function).arg(point.information).arg(point.value);
            record.severity = QStringLiteral("info");
            record.correlationId = row.frameReference;
            m_log.enqueueEvent(std::move(record));
        }
    }
}
