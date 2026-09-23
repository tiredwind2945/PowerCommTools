#include "iec104conformancematrix.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace {
struct CatalogEntry { int typeId; const char *code; const char *group; };
constexpr CatalogEntry catalog[] = {
    {1,"M_SP_NA_1","monitoring"}, {3,"M_DP_NA_1","monitoring"},
    {5,"M_ST_NA_1","monitoring"}, {7,"M_BO_NA_1","monitoring"},
    {9,"M_ME_NA_1","monitoring"}, {11,"M_ME_NB_1","monitoring"},
    {13,"M_ME_NC_1","monitoring"}, {15,"M_IT_NA_1","monitoring"},
    {20,"M_PS_NA_1","monitoring"}, {21,"M_ME_ND_1","monitoring"},
    {30,"M_SP_TB_1","monitoring"}, {31,"M_DP_TB_1","monitoring"},
    {45,"C_SC_NA_1","command"}, {46,"C_DC_NA_1","command"},
    {47,"C_RC_NA_1","command"}, {48,"C_SE_NA_1","command"},
    {49,"C_SE_NB_1","command"}, {50,"C_SE_NC_1","command"},
    {51,"C_BO_NA_1","command"}, {58,"C_SC_TA_1","command"},
    {59,"C_DC_TA_1","command"}, {60,"C_RC_TA_1","command"},
    {61,"C_SE_TA_1","command"}, {62,"C_SE_TB_1","command"},
    {63,"C_SE_TC_1","command"}, {64,"C_BO_TA_1","command"},
    {70,"M_EI_NA_1","system"}, {100,"C_IC_NA_1","interrogation"},
    {101,"C_CI_NA_1","system"}, {102,"C_RD_NA_1","system"},
    {103,"C_CS_NA_1","system"}, {105,"C_RP_NA_1","system"},
    {107,"C_TS_TA_1","system"}, {110,"P_ME_NA_1","parameter"},
    {111,"P_ME_NB_1","parameter"}, {112,"P_ME_NC_1","parameter"},
    {113,"P_AC_NA_1","parameter"}, {120,"F_FR_NA_1","file"},
    {121,"F_SR_NA_1","file"}, {122,"F_SC_NA_1","file"},
    {123,"F_LS_NA_1","file"}, {124,"F_AF_NA_1","file"},
    {125,"F_SG_NA_1","file"}, {126,"F_DR_TA_1","file"},
    {127,"F_SC_NB_1","file"}
};

QString utcText(const QDateTime &value)
{
    return value.isValid() ? value.toUTC().toString(Qt::ISODateWithMs) : QString();
}

QByteArray jsonBytes(const QVariant &value)
{
    return QJsonDocument::fromVariant(value).toJson(QJsonDocument::Indented);
}

bool writeFile(const QString &path, const QByteArray &bytes)
{
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
}

QString sha256(const QByteArray &bytes)
{
    return QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
}

int feedbackTypeForCommand(int typeId)
{
    const int base = typeId >= 58 && typeId <= 64 ? typeId - 13 : typeId;
    switch (base) {
    case 45: return 1; case 46: return 3; case 47: return 5;
    case 48: return 9; case 49: return 11; case 50: return 13;
    case 51: return 7; default: return 0;
    }
}
}

Iec104ConformanceMatrix::Iec104ConformanceMatrix(QObject *parent) : QObject(parent)
{
    m_linkTimer.setSingleShot(true);
    connect(&m_linkTimer, &QTimer::timeout, this, [this] {
        if (m_currentIndex < 0 || m_cases.at(m_currentIndex).group != QStringLiteral("link")
            || m_cases.at(m_currentIndex).status != QStringLiteral("running")) return;
        addEvent(QStringLiteral("linkTimeout"), {{QStringLiteral("disconnected"), m_linkDisconnected}});
        setStatus(QStringLiteral("fail"), m_linkDisconnected
            ? tr("原会话已断开，但新会话未在时限内进入 STARTDT 传输状态")
            : tr("目标会话未在时限内断开"));
    });
    for (const auto &item : catalog) {
        Case entry;
        entry.typeId = item.typeId;
        entry.caseId = QStringLiteral("TI-%1").arg(item.typeId, 3, 10, QLatin1Char('0'));
        entry.code = QString::fromLatin1(item.code);
        entry.group = QString::fromLatin1(item.group);
        entry.automatic = entry.group == QStringLiteral("monitoring")
            || entry.group == QStringLiteral("command")
            || entry.group == QStringLiteral("interrogation");
        entry.precondition = entry.group == QStringLiteral("monitoring")
            ? tr("监听且主站已进入 STARTDT 传输状态；已设置测试 IOA 与值")
            : entry.group == QStringLiteral("command")
                ? tr("已配置命令 IOA、反馈 IOA 和执行模式；主站已进入 STARTDT 传输状态")
                : tr("监听且主站已进入 STARTDT 传输状态");
        entry.stimulus = entry.group == QStringLiteral("monitoring")
            ? tr("在页面上发起该类型的自发上送")
            : entry.group == QStringLiteral("command")
                ? tr("实验室主站下发该类型的控制命令")
                : entry.group == QStringLiteral("interrogation")
                    ? tr("实验室主站发起 QOI=20 总召")
                    : tr("实验室主站按互操作表执行对应流程");
        entry.rule = entry.group == QStringLiteral("monitoring")
            ? tr("匹配 TI/IOA 的本地自发上送请求由 Core 接受")
            : entry.group == QStringLiteral("command")
                ? tr("匹配 TI/IOA 的命令确认、执行及反馈由 Core 报告成功")
                : entry.group == QStringLiteral("interrogation")
                    ? tr("匹配 CA、QOI=20 的总召应答由 Core 全部提交")
                    : tr("保留 APDU 供实验室按互操作表核验");
        m_cases.append(entry);
    }
    Case beforeStart;
    beforeStart.typeId = LinkBeforeStart;
    beforeStart.caseId = QStringLiteral("LINK-01");
    beforeStart.code = QStringLiteral("TCP/STARTDT");
    beforeStart.group = QStringLiteral("link");
    beforeStart.automatic = true;
    beforeStart.precondition = tr("恰有一个 TCP 会话，尚未进入 STARTDT 传输状态");
    beforeStart.stimulus = tr("测试工具按会话强制断开 TCP 连接");
    beforeStart.rule = tr("目标会话在时限内关闭，服务端继续监听");
    m_cases.append(beforeStart);

    Case reconnect;
    reconnect.typeId = LinkReconnect;
    reconnect.caseId = QStringLiteral("LINK-02");
    reconnect.code = QStringLiteral("断链/重连");
    reconnect.group = QStringLiteral("link");
    reconnect.automatic = true;
    reconnect.precondition = tr("恰有一个 STARTDT 活动会话");
    reconnect.stimulus = tr("测试工具强制断开目标会话；实验室主站重新连接并发送 STARTDT");
    reconnect.rule = tr("原会话关闭且服务继续监听；限时内不同会话进入 STARTDT 传输状态");
    m_cases.append(reconnect);
}

int Iec104ConformanceMatrix::caseIndex(int typeId) const
{
    for (int i = 0; i < m_cases.size(); ++i)
        if (m_cases.at(i).typeId == typeId) return i;
    return -1;
}

QVariantMap Iec104ConformanceMatrix::caseMap(const Case &entry) const
{
    return {{QStringLiteral("caseId"), entry.caseId},
            {QStringLiteral("typeId"), entry.typeId}, {QStringLiteral("code"), entry.code},
            {QStringLiteral("group"), entry.group}, {QStringLiteral("rule"), entry.rule},
            {QStringLiteral("precondition"), entry.precondition},
            {QStringLiteral("stimulus"), entry.stimulus},
            {QStringLiteral("automatic"), entry.automatic},
            {QStringLiteral("status"), entry.status}, {QStringLiteral("reason"), entry.reason}};
}

QVariantList Iec104ConformanceMatrix::cases() const
{
    QVariantList result;
    for (const auto &entry : m_cases) result.append(caseMap(entry));
    return result;
}

QVariantMap Iec104ConformanceMatrix::caseFor(int typeId) const
{
    const int index = caseIndex(typeId);
    return index >= 0 ? caseMap(m_cases.at(index)) : QVariantMap{};
}

QVariantMap Iec104ConformanceMatrix::currentCase() const
{
    return m_currentIndex >= 0 ? caseMap(m_cases.at(m_currentIndex)) : QVariantMap{};
}

void Iec104ConformanceMatrix::setStatus(const QString &status, const QString &reason)
{
    if (m_currentIndex < 0) return;
    auto &entry = m_cases[m_currentIndex];
    if (entry.status == status && entry.reason == reason) return;
    entry.status = status;
    entry.reason = reason;
    if (status != QStringLiteral("running")) {
        m_finishedUtc = QDateTime::currentDateTimeUtc();
        m_linkTimer.stop();
    }
    emit casesChanged();
}

void Iec104ConformanceMatrix::addEvent(const QString &kind, const QVariantMap &details)
{
    if (m_currentIndex < 0) return;
    if (m_events.size() >= 512) {
        ++m_omittedEvents;
        return;
    }
    QVariantMap event = details;
    event.insert(QStringLiteral("kind"), kind);
    event.insert(QStringLiteral("observedAtUtc"), utcText(QDateTime::currentDateTimeUtc()));
    m_events.append(event);
}

bool Iec104ConformanceMatrix::beginCase(int typeId, const QVariantMap &configuration)
{
    const int index = caseIndex(typeId);
    if (index < 0) return false;
    finishCase();
    m_currentIndex = index;
    m_caseFinished = false;
    m_configuration = configuration;
    m_configuration.insert(QStringLiteral("typeId"), typeId);
    m_startedUtc = QDateTime::currentDateTimeUtc();
    m_finishedUtc = {};
    m_sessionId = m_cases.at(index).group == QStringLiteral("link")
        ? configuration.value(QStringLiteral("sessionId")).toULongLong() : 0;
    m_linkFaultRequested = false;
    m_linkDisconnected = false;
    m_linkTimer.stop();
    m_selectConfirmed = false;
    m_executeConfirmed = false;
    m_commandReceived = false;
    m_selectReceived = false;
    m_executeReceived = false;
    m_interrogationRequestId = 0;
    m_events.clear();
    m_frames.clear();
    m_omittedEvents = 0;
    m_omittedFrames = 0;
    if (!m_exportMessage.isEmpty()) setExportMessage({});
    setStatus(m_cases.at(index).automatic ? QStringLiteral("running")
                                          : QStringLiteral("needs_review"),
              m_cases.at(index).automatic ? tr("等待与本用例匹配的 Core 事件")
                                          : tr("此流程需要实验室结合原始 APDU 判定"));
    addEvent(QStringLiteral("caseStarted"), m_configuration);
    emit casesChanged();
    return true;
}

void Iec104ConformanceMatrix::finishCase()
{
    if (m_currentIndex < 0 || m_caseFinished) return;
    if (m_cases.at(m_currentIndex).status == QStringLiteral("running"))
        setStatus(QStringLiteral("incomplete"), tr("未观察到足够证据，不能判为通过"));
    addEvent(QStringLiteral("caseFinished"), {{QStringLiteral("status"), m_cases.at(m_currentIndex).status}});
    if (!m_finishedUtc.isValid()) m_finishedUtc = QDateTime::currentDateTimeUtc();
    m_caseFinished = true;
}

void Iec104ConformanceMatrix::observeFrame(quint64 sessionId, const QString &endpoint,
                                            const QByteArray &raw, bool sent)
{
    if (m_currentIndex < 0 || raw.isEmpty()) return;
    if (m_sessionId && sessionId != m_sessionId
        && !(m_cases.at(m_currentIndex).typeId == LinkReconnect && m_linkDisconnected)) return;
    if (m_frames.size() >= 512) {
        ++m_omittedFrames;
        return;
    }
    m_frames.append(QVariantMap{{QStringLiteral("observedAtUtc"), utcText(QDateTime::currentDateTimeUtc())},
        {QStringLiteral("sessionId"), QString::number(sessionId)},
        {QStringLiteral("endpoint"), endpoint},
        {QStringLiteral("direction"), sent ? QStringLiteral("TX") : QStringLiteral("RX")},
        {QStringLiteral("rawApduHex"), QString::fromLatin1(raw.toHex().toUpper())},
        {QStringLiteral("sha256"), sha256(raw)}});
}

void Iec104ConformanceMatrix::observeSession(quint64 sessionId, bool active)
{
    if (m_currentIndex < 0) return;
    if (m_cases.at(m_currentIndex).typeId == LinkReconnect && m_linkDisconnected
        && active && sessionId != m_sessionId) {
        addEvent(QStringLiteral("reconnectedStartdtActive"),
                 {{QStringLiteral("sessionId"), QString::number(sessionId)}});
        if (m_cases.at(m_currentIndex).status == QStringLiteral("running"))
            setStatus(QStringLiteral("local_pass"), tr("原会话已断开，新会话进入 STARTDT 传输状态"));
        return;
    }
    if (active && !m_sessionId) m_sessionId = sessionId;
    if (m_sessionId != sessionId) return;
    addEvent(active ? QStringLiteral("startdtActive") : QStringLiteral("startdtInactive"),
             {{QStringLiteral("sessionId"), QString::number(sessionId)}});
    if (!active && m_cases.at(m_currentIndex).status == QStringLiteral("running")
        && m_cases.at(m_currentIndex).group != QStringLiteral("link"))
        setStatus(QStringLiteral("incomplete"), tr("传输状态结束，尚无充分判定证据"));
}

bool Iec104ConformanceMatrix::markLinkFaultRequested(quint64 sessionId, int timeoutMs)
{
    if (m_currentIndex < 0 || m_cases.at(m_currentIndex).group != QStringLiteral("link")
        || m_cases.at(m_currentIndex).status != QStringLiteral("running")
        || m_sessionId != sessionId || sessionId == 0 || timeoutMs < 10 || timeoutMs > 60000)
        return false;
    m_linkFaultRequested = true;
    addEvent(QStringLiteral("forcedDisconnectRequested"),
             {{QStringLiteral("sessionId"), QString::number(sessionId)},
              {QStringLiteral("timeoutMs"), timeoutMs}});
    m_linkTimer.start(timeoutMs);
    return true;
}

void Iec104ConformanceMatrix::observeSessionClosed(quint64 sessionId, bool listenerRunning)
{
    if (m_currentIndex < 0 || m_cases.at(m_currentIndex).group != QStringLiteral("link")
        || !m_linkFaultRequested || sessionId != m_sessionId) return;
    m_linkDisconnected = true;
    addEvent(QStringLiteral("targetSessionClosed"),
             {{QStringLiteral("sessionId"), QString::number(sessionId)},
              {QStringLiteral("listenerRunning"), listenerRunning}});
    if (m_cases.at(m_currentIndex).status != QStringLiteral("running")) return;
    if (!listenerRunning) {
        setStatus(QStringLiteral("fail"), tr("目标会话断开时服务端未继续监听"));
    } else if (m_cases.at(m_currentIndex).typeId == LinkBeforeStart) {
        setStatus(QStringLiteral("local_pass"), tr("未进入 STARTDT 的会话已断开，服务端仍在监听"));
    }
}

void Iec104ConformanceMatrix::observeSubmission(int typeId, int ioa, bool success,
                                                const QString &reason)
{
    if (m_currentIndex < 0 || m_cases.at(m_currentIndex).group != QStringLiteral("monitoring")
        || typeId != m_cases.at(m_currentIndex).typeId
        || ioa != m_configuration.value(QStringLiteral("ioa")).toInt()) return;
    addEvent(QStringLiteral("pointUpdateFinished"), {{QStringLiteral("typeId"), typeId},
        {QStringLiteral("ioa"), ioa}, {QStringLiteral("accepted"), success},
        {QStringLiteral("reason"), reason}});
    setStatus(success ? QStringLiteral("local_pass") : QStringLiteral("fail"),
              success ? tr("Core 已接受本地自发上送；对端接收仍需实验室核验") : reason);
}

bool Iec104ConformanceMatrix::matchingCommand(quint8 typeId, quint32 ioa, quint64 sessionId) const
{
    return m_currentIndex >= 0 && m_cases.at(m_currentIndex).group == QStringLiteral("command")
        && typeId == m_cases.at(m_currentIndex).typeId
        && ioa == m_configuration.value(QStringLiteral("ioa")).toUInt()
        && (!m_sessionId || m_sessionId == sessionId);
}

void Iec104ConformanceMatrix::observeCommandReceived(const PowerComm::Iec104::ServerCommand &command)
{
    if (!matchingCommand(command.typeId, command.ioa, command.sessionId)) return;
    if (!m_sessionId) m_sessionId = command.sessionId;
    m_commandReceived = true;
    if (command.stage == PowerComm::Iec104::CommandStage::Select) m_selectReceived = true;
    if (command.stage == PowerComm::Iec104::CommandStage::Execute) m_executeReceived = true;
    addEvent(QStringLiteral("commandReceived"), {{QStringLiteral("sessionId"), QString::number(command.sessionId)},
        {QStringLiteral("typeId"), command.typeId}, {QStringLiteral("ioa"), command.ioa},
        {QStringLiteral("stage"), int(command.stage)}, {QStringLiteral("qualifier"), command.qualifier}});
}

void Iec104ConformanceMatrix::observeCommandCompleted(const PowerComm::Iec104::ServerCommandResult &result)
{
    if (!matchingCommand(result.typeId, result.ioa, result.sessionId)) return;
    addEvent(QStringLiteral("commandCompleted"), {{QStringLiteral("sessionId"), QString::number(result.sessionId)},
        {QStringLiteral("typeId"), result.typeId}, {QStringLiteral("ioa"), result.ioa},
        {QStringLiteral("stage"), int(result.stage)}, {QStringLiteral("accepted"), result.accepted},
        {QStringLiteral("failure"), int(result.failure)}, {QStringLiteral("reason"), result.reason}});
    if (m_cases.at(m_currentIndex).status != QStringLiteral("running") || !m_commandReceived) return;
    if (result.stage == PowerComm::Iec104::CommandStage::Select && !m_selectReceived) return;
    if (result.stage == PowerComm::Iec104::CommandStage::Execute && !m_executeReceived) return;
    if (result.stage != PowerComm::Iec104::CommandStage::Select
        && result.stage != PowerComm::Iec104::CommandStage::Execute) return;
    if (!result.accepted) {
        setStatus(QStringLiteral("fail"), result.reason.isEmpty() ? tr("Core 拒绝预期的正向命令") : result.reason);
    } else if (result.stage == PowerComm::Iec104::CommandStage::Select) {
        if (m_selectReceived) m_selectConfirmed = true;
    } else if (result.stage == PowerComm::Iec104::CommandStage::Execute) {
        if (m_configuration.value(QStringLiteral("requireSelect")).toBool() && !m_selectConfirmed)
            setStatus(QStringLiteral("fail"), tr("执行前未观察到本用例的预置确认"));
        else m_executeConfirmed = true;
    }
}

void Iec104ConformanceMatrix::observeCommandApplied(const PowerComm::Iec104::ServerCommandResult &result)
{
    if (!matchingCommand(result.typeId, result.ioa, result.sessionId)) return;
    addEvent(QStringLiteral("commandApplied"), {{QStringLiteral("sessionId"), QString::number(result.sessionId)},
        {QStringLiteral("feedbackIoa"), result.feedbackIoa},
        {QStringLiteral("feedbackTypeId"), result.feedbackTypeId},
        {QStringLiteral("feedbackValue"), result.feedbackValue}});
    if (m_cases.at(m_currentIndex).status != QStringLiteral("running")
        || !m_commandReceived || !m_executeConfirmed) return;
    if (result.feedbackIoa != m_configuration.value(QStringLiteral("feedbackIoa")).toUInt())
        setStatus(QStringLiteral("fail"), tr("反馈 IOA 与用例配置不符"));
    else if (result.feedbackTypeId != feedbackTypeForCommand(m_cases.at(m_currentIndex).typeId))
        setStatus(QStringLiteral("fail"), tr("反馈类型与用例命令类型不符"));
    else if (!result.feedbackValue.isValid())
        setStatus(QStringLiteral("fail"), tr("执行成功但未提供反馈值"));
    else setStatus(QStringLiteral("local_pass"),
                   tr("命令确认与反馈由 Core 报告成功；对端接收仍需实验室核验"));
}

void Iec104ConformanceMatrix::observeInterrogation(
    const PowerComm::Iec104::ServerInterrogationEvent &event)
{
    if (m_currentIndex < 0 || m_cases.at(m_currentIndex).typeId != 100
        || event.commonAddress != m_configuration.value(QStringLiteral("commonAddress")).toUInt()
        || event.qoi != 20 || (m_sessionId && m_sessionId != event.sessionId)) return;
    if (event.stage == PowerComm::Iec104::InterrogationStage::Received) {
        if (!m_sessionId) m_sessionId = event.sessionId;
        m_interrogationRequestId = event.requestId;
    }
    addEvent(QStringLiteral("interrogation"), {{QStringLiteral("sessionId"), QString::number(event.sessionId)},
        {QStringLiteral("requestId"), QString::number(event.requestId)},
        {QStringLiteral("stage"), int(event.stage)}, {QStringLiteral("qoi"), event.qoi},
        {QStringLiteral("plannedAsdus"), event.plannedAsdus},
        {QStringLiteral("submittedAsdus"), event.submittedAsdus},
        {QStringLiteral("reason"), event.reason}});
    if (m_cases.at(m_currentIndex).status != QStringLiteral("running")
        || !m_interrogationRequestId || event.requestId != m_interrogationRequestId) return;
    using Stage = PowerComm::Iec104::InterrogationStage;
    if (event.stage == Stage::Submitted && event.plannedAsdus > 0
        && event.submittedAsdus == event.plannedAsdus)
        setStatus(QStringLiteral("local_pass"), tr("总召应答已全部提交 Core 发送队列；对端接收仍需核验"));
    else if (event.stage == Stage::Rejected || event.stage == Stage::TimedOut || event.stage == Stage::Aborted)
        setStatus(QStringLiteral("fail"), event.reason.isEmpty() ? tr("总召未完成") : event.reason);
}

void Iec104ConformanceMatrix::setExportMessage(const QString &message)
{
    m_exportMessage = message;
    emit exportMessageChanged();
}

bool Iec104ConformanceMatrix::exportEvidence(const QUrl &directoryUrl)
{
    if (m_currentIndex < 0 || !directoryUrl.isLocalFile()) {
        setExportMessage(tr("请选择本地目录并先开始一个用例"));
        return false;
    }
    const QDir parent(directoryUrl.toLocalFile());
    if (!parent.exists()) {
        setExportMessage(tr("证据目录不存在"));
        return false;
    }
    const QString folder = QStringLiteral("iec104-evidence-%1-%2")
        .arg(m_cases.at(m_currentIndex).caseId.toLower())
        .arg(QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMddTHHmmsszzzZ")));
    if (!parent.mkdir(folder)) {
        setExportMessage(tr("无法建立证据目录"));
        return false;
    }
    const QDir output(parent.filePath(folder));
    const QByteArray events = jsonBytes(m_events);
    const QByteArray frames = jsonBytes(m_frames);
    const QByteArray matrix = jsonBytes(cases());
    if (!writeFile(output.filePath(QStringLiteral("events.json")), events)
        || !writeFile(output.filePath(QStringLiteral("frames.json")), frames)
        || !writeFile(output.filePath(QStringLiteral("matrix.json")), matrix)) {
        setExportMessage(tr("证据写入失败：%1").arg(output.absolutePath()));
        return false;
    }
    QVariantMap manifest{
        {QStringLiteral("schemaVersion"), 1},
        {QStringLiteral("tool"), QCoreApplication::applicationName()},
        {QStringLiteral("toolVersion"), QCoreApplication::applicationVersion()},
        {QStringLiteral("standards"), QStringList{
            QStringLiteral("IEC 60870-5-104:2006+A1:2016"),
            QStringLiteral("IEC 60870-5-6:2006"),
            QStringLiteral("IEC TS 60870-5-604:2016")}},
        {QStringLiteral("scope"), tr("本地协议行为判定；不构成 IEC 符合性认证或对端接收证明")},
        {QStringLiteral("case"), currentCase()},
        {QStringLiteral("configuration"), m_configuration},
        {QStringLiteral("startedAtUtc"), utcText(m_startedUtc)},
        {QStringLiteral("finishedAtUtc"), utcText(m_finishedUtc)},
        {QStringLiteral("exportedAtUtc"), utcText(QDateTime::currentDateTimeUtc())},
        {QStringLiteral("sessionId"), QString::number(m_sessionId)},
        {QStringLiteral("eventCount"), m_events.size()},
        {QStringLiteral("frameCount"), m_frames.size()},
        {QStringLiteral("omittedEvents"), QString::number(m_omittedEvents)},
        {QStringLiteral("omittedFrames"), QString::number(m_omittedFrames)},
        {QStringLiteral("files"), QVariantMap{
            {QStringLiteral("events.json"), sha256(events)},
            {QStringLiteral("frames.json"), sha256(frames)},
            {QStringLiteral("matrix.json"), sha256(matrix)}}}
    };
    if (!writeFile(output.filePath(QStringLiteral("manifest.json")), jsonBytes(manifest))) {
        setExportMessage(tr("证据清单写入失败：%1").arg(output.absolutePath()));
        return false;
    }
    setExportMessage(tr("证据包已保存：%1").arg(output.absolutePath()));
    return true;
}
