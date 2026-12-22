#include "iec61850servercontroller.h"

#include "iec61850modelmapping.h"
#include "settingsservice.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEvent>
#include <QFile>
#include <QJsonDocument>
#include <powercomm/common/logcategories.h>
#include <QFileInfo>
#include <QHostAddress>
#include <QNetworkAddressEntry>
#include <QNetworkInterface>
#include <QSet>
#include <QTcpServer>
#include <QtConcurrentRun>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

#include <powercomm/data/parser/scdparser.h>

using PowerComm::Data::SclDataAttributeInfo;
using PowerComm::Data::SclDataObjectInfo;
using PowerComm::Data::SclIedModel;
using PowerComm::Iec61850::AssociationInfo;
using PowerComm::Iec61850::Iec61850Server;
using PowerComm::Iec61850::TrafficFrameFunction;
using PowerComm::Iec61850::TrafficFramePreview;
using PowerCommTools::Iec61850::categoryOf;
using PowerCommTools::Iec61850::isPrimaryPointAttribute;
using PowerCommTools::Iec61850::logicalDeviceDomain;
using PowerCommTools::Iec61850::logicalNodeName;
using PowerCommTools::Iec61850::pathWithSeparator;

namespace {

constexpr auto settingsGroup = "protocols/iec61850/server";
constexpr auto legacySettingsGroup = "iec61850server";
constexpr int settingsSchemaVersion = 1;

QString pointName(const QString &logicalNode,
                  const SclDataObjectInfo &object,
                  const SclDataAttributeInfo &attribute)
{
    QString name = object.desc.trimmed();
    if (name.isEmpty())
        name = logicalNode + QLatin1Char('.') + object.name;
    const QString leaf = attribute.path.section(QLatin1Char('.'), -1);
    if (!attribute.desc.trimmed().isEmpty()
        && attribute.desc.trimmed().compare(name, Qt::CaseInsensitive) != 0) {
        name += QStringLiteral(" · ") + attribute.desc.trimmed();
    } else if (!QStringList{QStringLiteral("stVal"), QStringLiteral("general"),
                            QStringLiteral("f"), QStringLiteral("i"),
                            QStringLiteral("ctlVal"), QStringLiteral("setVal")}
                    .contains(leaf)) {
        name += QStringLiteral(" · ") + leaf;
    }
    return name;
}

QString categoryLabel(int category)
{
    switch (category) {
    case Iec61850PointRow::Telemetry: return QObject::tr("遥测");
    case Iec61850PointRow::TeleControl: return QObject::tr("遥控");
    case Iec61850PointRow::TeleAdjust: return QObject::tr("遥调");
    default: return QObject::tr("遥信");
    }
}

// IEC 61850 基本整数类型范围：模拟值越界必须拒绝，不能依赖 Core 侧截断。
struct IntegerRange
{
    qlonglong minimum = 0;
    qlonglong maximum = 0;
    bool valid = false;
};

IntegerRange integerRange(const QString &basicType)
{
    const QString type = basicType.trimmed().toUpper();
    if (type == QLatin1String("INT8"))
        return {-128, 127, true};
    if (type == QLatin1String("INT16"))
        return {-32768, 32767, true};
    if (type == QLatin1String("INT32"))
        return {std::numeric_limits<qint32>::min(), std::numeric_limits<qint32>::max(), true};
    if (type == QLatin1String("INT8U"))
        return {0, 255, true};
    if (type == QLatin1String("INT16U"))
        return {0, 65535, true};
    if (type == QLatin1String("INT24U"))
        return {0, 16777215, true};
    if (type == QLatin1String("INT32U"))
        return {0, 4294967295LL, true};
    // ENUM 在 MMS 上按整数传输，具体有效值由 SCL EnumType 决定，这里只拦明显越界。
    if (type == QLatin1String("ENUM"))
        return {std::numeric_limits<qint32>::min(), std::numeric_limits<qint32>::max(), true};
    if (type == QLatin1String("CODEDENUM") || type == QLatin1String("DBPOS"))
        return {0, 255, true};
    return {};
}

QString updateResultText(Iec61850Server::DataUpdateResult result)
{
    switch (result) {
    case Iec61850Server::DataUpdateResult::Updated: return QObject::tr("已更新");
    case Iec61850Server::DataUpdateResult::Cancelled: return QObject::tr("已取消");
    case Iec61850Server::DataUpdateResult::TimedOut: return QObject::tr("已超时");
    case Iec61850Server::DataUpdateResult::Rejected: return QObject::tr("已拒绝");
    }
    return QObject::tr("未知结果");
}

QPair<QString, QString> trafficFunctionText(TrafficFrameFunction function)
{
    switch (function) {
    case TrafficFrameFunction::Association:
        return {QStringLiteral("association"), QObject::tr("关联")};
    case TrafficFrameFunction::ModelQuery:
        return {QStringLiteral("model"), QObject::tr("模型查询")};
    case TrafficFrameFunction::Read:
        return {QStringLiteral("read"), QObject::tr("读取")};
    case TrafficFrameFunction::Write:
        return {QStringLiteral("write"), QObject::tr("写入")};
    case TrafficFrameFunction::ReportControl:
        return {QStringLiteral("report-control"), QObject::tr("报告控制")};
    case TrafficFrameFunction::Control:
        return {QStringLiteral("control"), QObject::tr("遥控")};
    case TrafficFrameFunction::DataChange:
        return {QStringLiteral("data-change"), QObject::tr("数据变化")};
    case TrafficFrameFunction::GeneralInterrogation:
        return {QStringLiteral("gi"), QObject::tr("总召")};
    case TrafficFrameFunction::Unknown:
        return {QStringLiteral("raw"), QObject::tr("原始报文")};
    }
    return {QStringLiteral("raw"), QObject::tr("原始报文")};
}

} // namespace

Iec61850ServerController::Iec61850ServerController(QObject *parent)
    : QObject(parent)
    , m_loadWatcher(this)
    , m_networkWatcher(this)
    , m_ieds(this)
    , m_iedFilter(this)
    , m_points(this)
    , m_pointFilter(this)
    , m_reportStates(this)
    , m_networkAdapters(this)
    , m_networkIeds(this)
    , m_server(this)
    , m_log(this)
    , m_refreshTimer(this)
    , m_networkMonitorTimer(this)
{
    QCoreApplication::instance()->installEventFilter(this);
    m_points.setReadStatePresentation(true);
    m_iedFilter.setSourceModel(&m_ieds);
    m_pointFilter.setSourceModel(&m_points);
    connect(this, &Iec61850ServerController::selectionChanged, this, [this] {
        m_reportStates.setIedName(currentIedName());
    });
    m_log.setProtocolDisplayName(tr("IEC 61850 服务端通信"));
    // 0 间隔只在事件循环空闲时续跑，配合 refreshValueBatch 的时间预算，
    // 避免依赖 1 ms 定时器在 Windows 上并不存在的精度。
    m_refreshTimer.setInterval(0);
    connect(&m_refreshTimer, &QTimer::timeout,
            this, &Iec61850ServerController::refreshValueBatch);
    m_networkMonitorTimer.setInterval(2000);
    connect(&m_networkMonitorTimer, &QTimer::timeout,
            this, &Iec61850ServerController::checkNetworkHealth);

    const QVariantMap settings = SettingsService::readVersionedGroup(
        QString::fromLatin1(settingsGroup), settingsSchemaVersion,
        {QString::fromLatin1(legacySettingsGroup)});
    m_listenAddress = settings.value(QStringLiteral("address"), m_listenAddress).toString();
    m_listenPort = settings.value(QStringLiteral("port"), m_listenPort).toInt();
    m_maxMmsConnections = qBound(1, settings.value(QStringLiteral("maxMmsConnections"), 5).toInt(), 64);
    m_useBNetwork = settings.value(QStringLiteral("useBNetwork"), false).toBool();
    m_cleanupNetworkOnStop = settings.value(QStringLiteral("cleanupNetworkOnStop"), true).toBool();

    connect(&m_loadWatcher, &QFutureWatcher<LoadResult>::finished, this, [this] {
        applyLoadResult(m_loadWatcher.result());
        m_loading = false;
        emit loadingChanged();
    });
    connect(&m_networkWatcher, &QFutureWatcher<Iec61850NetworkOperationResult>::finished,
            this, &Iec61850ServerController::finishNetworkOperation);
    connect(&m_server, &Iec61850Server::stateChanged, this,
            [this](Iec61850Server::ServerState state) {
        if (state == Iec61850Server::Running) {
            m_networkHealthy = true;
            m_networkFailureCount = 0;
            if (!m_activeNetworkOperation.addresses.isEmpty()) {
                checkNetworkHealth();
                m_networkMonitorTimer.start();
            }
            if (m_startClock.isValid()) {
                const qint64 total = m_startClock.elapsed();
                const qint64 network = m_networkPhaseMs < 0 ? 0 : m_networkPhaseMs;
                logStartupTiming(tr("启动完成 · 地址配置 %1 ms · 协议栈 %2 ms · 合计 %3 ms")
                                     .arg(network).arg(total - network).arg(total));
                m_startClock.invalidate();
                m_networkPhaseMs = -1;
            }
            setStatus(m_activeIedNames.size() > 1
                          ? tr("%1 个 IED 服务已启动 · 端口 %2")
                                .arg(m_activeIedNames.size()).arg(m_listenPort)
                          : tr("%1 已在 %2:%3 启动")
                                .arg(currentIedName(), m_listenAddress)
                                .arg(m_listenPort));
            startValueRefresh();
            // 未启动时设置的预设值在服务可用后统一提交，避免客户端看到中间状态。
            applyPresets();
        } else if (state == Iec61850Server::Stopped) {
            m_reportStates.clear();
            m_refreshTimer.stop();
            m_pendingReads.clear();
            m_networkMonitorTimer.stop();
            m_points.markAllStale();
            m_activeIedNames.clear();
            m_iedSessionCounts.clear();
            m_networkHealthy = true;
            m_networkFailureCount = 0;
            for (const PendingUpdate &pending : std::as_const(m_pendingUpdates)) {
                if (pending.iedName == currentIedName())
                    m_points.setPending(pending.accessPoint, pending.domain, pending.reference, false);
                if (pending.preset) {
                    appendEvent(QStringLiteral("simulation"), tr("模拟"),
                                tr("%1 · 服务停止，预设未确认，已保留").arg(pending.displayReference),
                                QStringLiteral("warning"), {}, {}, {}, pending.iedName);
                }
            }
            m_pendingUpdates.clear();
            emit pointsChanged();
            if (!m_appliedNetworkOperation.addresses.isEmpty() && m_cleanupNetworkOnStop
                && !m_networkBusy) {
                beginNetworkCleanup();
            } else if (!m_cleanupNetworkOnStop) {
                m_appliedNetworkOperation = {};
                m_activeNetworkOperation = {};
                m_activeIedNames.clear();
                setStatus(tr("服务已停止，辅助 IP 按设置保留"));
                finishPendingClose();
            } else {
                m_activeNetworkOperation = {};
                m_activeIedNames.clear();
                setStatus(tr("服务已停止"));
                finishPendingClose();
            }
        }
        emit stateChanged();
        emit sessionsChanged();
    });
    connect(&m_server, &Iec61850Server::associationConnected, this,
            [this](const AssociationInfo &association) {
        m_reportStates.addAssociation(association);
        ++m_activeAssociationCount;
        m_lastAssociationId = association.associationId;
        if (!association.iedName.isEmpty())
            ++m_iedSessionCounts[association.iedName];
        appendEvent(QStringLiteral("connection"), tr("连接"),
                    tr("MMS 会话已建立 · %1").arg(association.iedName),
                    QStringLiteral("info"), {}, association.remoteIp,
                    QString::number(association.associationId), association.iedName);
        emit sessionsChanged();
    });
    connect(&m_server, &Iec61850Server::associationDisconnected, this,
            [this](const AssociationInfo &association) {
        m_reportStates.removeAssociation(association.associationId);
        m_activeAssociationCount = qMax(0, m_activeAssociationCount - 1);
        const auto count = m_iedSessionCounts.value(association.iedName);
        if (count <= 1)
            m_iedSessionCounts.remove(association.iedName);
        else
            m_iedSessionCounts[association.iedName] = count - 1;
        appendEvent(QStringLiteral("connection"), tr("连接"),
                    tr("MMS 会话已断开 · %1").arg(association.iedName),
                    QStringLiteral("info"), {}, association.remoteIp,
                    QString::number(association.associationId), association.iedName);
        emit sessionsChanged();
    });
    connect(&m_server, &Iec61850Server::frameSent, this,
            [this](const QByteArray &raw) { appendFrame(raw, true); });
    connect(&m_server, &Iec61850Server::frameReceived, this,
            [this](const QByteArray &raw) { appendFrame(raw, false); });
    connect(&m_server, &Iec61850Server::trafficSnapshot, this,
            [this](const PowerComm::Iec61850::ServerTrafficSnapshot &snapshot) {
        for (const TrafficFramePreview &preview : snapshot.frames)
            appendFramePreview(preview);
        // Core 每个刷新窗口只保留有限条预览；累计省略数并定期提示，避免静默丢帧。
        if (snapshot.omittedPreviews > 0) {
            m_omittedPreviews += snapshot.omittedPreviews;
            const qint64 now = QDateTime::currentMSecsSinceEpoch();
            if (m_omittedPreviewLoggedMs == 0 || now - m_omittedPreviewLoggedMs >= 5000) {
                appendEvent(QStringLiteral("transport"), tr("传输"),
                            tr("流量高于监控上限，已省略 %1 条报文预览").arg(m_omittedPreviews),
                            QStringLiteral("warning"));
                m_omittedPreviews = 0;
                m_omittedPreviewLoggedMs = now;
            }
        }
        for (const auto &summary : snapshot.reports) {
            appendEvent(QStringLiteral("report"), tr("报告"),
                        tr("本批已提交 %1 份报告").arg(summary.submittedCount),
                        QStringLiteral("info"), {}, summary.association.remoteIp,
                        QString::number(summary.association.associationId),
                        summary.association.iedName);
        }
    });
    connect(&m_server, &Iec61850Server::eventOccurred, this,
            [this](const QString &message) {
        appendEvent(QStringLiteral("server"), tr("服务"), message);
    });
    connect(&m_server, &Iec61850Server::dataReadFinished, this,
            [this](quint64 id, bool found, const QVariant &value) {
        const auto it = m_pendingReads.find(id);
        if (it == m_pendingReads.end())
            return; // 旧 IED / 停止前的读取不能回填到新点表。
        const auto point = it.value();
        m_pendingReads.erase(it);
        if (running() && m_networkHealthy) {
            if (found)
                m_points.setValue(point.accessPoint, point.domain, point.reference, value,
                                  QDateTime::currentDateTimeUtc());
            else
                m_points.setReadFailed(point.accessPoint, point.domain, point.reference);
            // 刷新读取可能早于更新完成；读取结果不能取消正在执行的更新状态。
            for (const PendingUpdate &pending : std::as_const(m_pendingUpdates)) {
                if (pending.iedName == point.iedName && pending.accessPoint == point.accessPoint
                    && pending.reference == point.reference) {
                    m_points.setPending(point.accessPoint, point.domain, point.reference, true);
                    break;
                }
            }
        }
        if (m_pendingReads.isEmpty()) {
            if (running() && m_refreshRow < m_points.rowCount())
                m_refreshTimer.start();
            else
                emit pointsChanged();
        }
    });
    connect(&m_server, &Iec61850Server::errorOccurred, this,
            [this](const PowerComm::Error &error) { setError(error); });
    connect(&m_server, &Iec61850Server::writeRequestedAtAccessPoint, this,
            [this](const QString &iedName, const QString &accessPoint,
                   const QString &reference, const QVariant &value) {
        appendEvent(QStringLiteral("write"), tr("写入"),
                    tr("客户端写入 %1/%2 · %3 = %4")
                        .arg(iedName, accessPoint, reference,
                             Iec61850PointModel::valueText(value)),
                    QStringLiteral("info"), {}, {}, {}, iedName);
        if (iedName == currentIedName()) {
            // 引用形如 域/LN$FC$DO$DA；写入点表的行按 AccessPoint + 域 + 引用匹配。
            const int separator = reference.indexOf(QLatin1Char('/'));
            m_points.setValue(accessPoint,
                              separator > 0 ? reference.left(separator) : QString(),
                              reference, value, QDateTime::currentDateTimeUtc());
            emit pointsChanged();
        }
    });
    connect(&m_server, &Iec61850Server::reportSubmitted, this,
            [this](const PowerComm::Iec61850::ReportDispatchInfo &dispatch) {
        appendEvent(QStringLiteral("report"), tr("报告"),
                    tr("报告已提交 · %1").arg(dispatch.reportReference),
                    QStringLiteral("info"),
                    tr("已交给协议发送路径，不代表对端业务已处理。"),
                    dispatch.association.remoteIp,
                    QString::number(dispatch.association.associationId),
                    dispatch.association.iedName);
    });
    connect(&m_server, &Iec61850Server::reportControlStateChanged, this,
            [this](const PowerComm::Iec61850::ReportControlState &state) {
        m_reportStates.updateReport(state);
        appendEvent(QStringLiteral("report"), tr("报告"),
                    tr("%1 · %2").arg(state.reportReference,
                        state.reportEnabled ? tr("已启用") : tr("已停用")),
                    QStringLiteral("info"), {}, state.association.remoteIp,
                    QString::number(state.association.associationId),
                    state.association.iedName);
    });
    connect(&m_server, &Iec61850Server::generalInterrogationStarted, this,
            [this](const QString &reference, int itemCount) {
        m_activeCorrelationId = nextCorrelationId(QStringLiteral("GI"));
        appendEvent(QStringLiteral("report"), tr("报告"),
                    tr("GI 开始 · %1 · %2 项").arg(reference).arg(itemCount),
                    QStringLiteral("info"), {}, {}, {}, {}, m_activeCorrelationId);
    });
    connect(&m_server, &Iec61850Server::generalInterrogationFinished, this,
            [this](const QString &reference, int segments, int items, qint64 elapsedMs) {
        appendEvent(QStringLiteral("report"), tr("报告"),
                    tr("GI 完成 · %1 · %2 项/%3 段 · %4 ms")
                        .arg(reference).arg(items).arg(segments).arg(elapsedMs),
                    QStringLiteral("info"), {}, {}, {}, {}, m_activeCorrelationId);
        // 总召期间到达的报文已归入该编号；结束即释放，避免后续报文被误关联。
        m_activeCorrelationId.clear();
    });
    connect(&m_server, &Iec61850Server::dataUpdateFinished, this,
            [this](quint64 requestId, Iec61850Server::DataUpdateResult result) {
        const auto pending = m_pendingUpdates.take(requestId);
        if (pending.reference.isEmpty())
            return;
        const bool currentModel = pending.iedName == currentIedName();
        if (currentModel)
            m_points.setPending(pending.accessPoint, pending.domain, pending.reference,
                                false);
        const bool success = result == Iec61850Server::DataUpdateResult::Updated;
        if (success) {
            m_presets.remove(presetKey(pending.iedName, pending.accessPoint, pending.reference));
            if (currentModel) {
                m_points.setPresetValue(pending.accessPoint, pending.domain, pending.reference, {});
                // 同普通刷新一样异步回读，避免在 GUI 线程等待 Core 工作线程。
                const quint64 readId = m_server.requestDataRead(
                    pending.iedName, pending.accessPoint, pending.reference);
                if (readId) {
                    Iec61850PointRow point;
                    point.iedName = pending.iedName;
                    point.accessPoint = pending.accessPoint;
                    point.domain = pending.domain;
                    point.reference = pending.reference;
                    m_pendingReads.insert(readId, point);
                } else {
                    m_points.setReadFailed(pending.accessPoint, pending.domain, pending.reference);
                }
            }
        }
        appendEvent(QStringLiteral("simulation"), tr("模拟"),
                    tr("%1 · %2").arg(pending.displayReference,
                                      updateResultText(result)),
                    success ? QStringLiteral("info") : QStringLiteral("error"),
                    {}, {}, {}, pending.iedName);
        if (pending.preset && success)
            setStatus(tr("预设模拟值已应用：%1").arg(pending.displayReference));
        if (!success)
            m_errorText = tr("%1：%2").arg(pending.displayReference,
                                             updateResultText(result));
        if (pending.preset && !success)
            setStatus(tr("预设模拟值应用失败：%1，已保留预设").arg(pending.displayReference));
        emit messageChanged();
        emit pointsChanged();
    });
}

Iec61850ServerController::~Iec61850ServerController()
{
    m_refreshTimer.stop();
    m_networkMonitorTimer.stop();
    m_server.shutdownAndWait();
}

bool Iec61850ServerController::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == QCoreApplication::instance() && event->type() == QEvent::LanguageChange) {
        m_points.refreshTranslations();
        m_networkAdapters.refreshTranslations();
        m_networkIeds.refreshTranslations();
        emit stateChanged();
    }
    return QObject::eventFilter(watched, event);
}

bool Iec61850ServerController::running() const
{
    return m_server.state() == Iec61850Server::Running;
}

bool Iec61850ServerController::busy() const
{
    return m_networkBusy || m_server.state() == Iec61850Server::Starting
        || m_server.state() == Iec61850Server::Stopping;
}

QString Iec61850ServerController::stateText() const
{
    if (m_networkBusy)
        return m_networkCleanupOperation ? tr("清理网络中") : tr("配置网络中");
    switch (m_server.state()) {
    case Iec61850Server::Starting: return tr("启动中");
    case Iec61850Server::Running:
        return m_networkHealthy ? tr("运行中") : tr("网络中断");
    case Iec61850Server::Stopping: return tr("停止中");
    case Iec61850Server::Stopped: return tr("已停止");
    }
    return tr("已停止");
}

QString Iec61850ServerController::selectedAdapterName() const
{
    const auto *row = m_networkAdapters.row(m_selectedNetworkAdapter);
    return row ? row->displayName : QString();
}

QString Iec61850ServerController::selectedAdapterAddress() const
{
    const auto *row = m_networkAdapters.row(m_selectedNetworkAdapter);
    return row ? row->primaryAddress : QString();
}

QString Iec61850ServerController::selectedAdapterNetmask() const
{
    const auto *row = m_networkAdapters.row(m_selectedNetworkAdapter);
    return row ? row->netmask : QString();
}

QString Iec61850ServerController::fileName() const
{
    return QFileInfo(m_filePath).fileName();
}

QString Iec61850ServerController::currentIedName() const
{
    return m_selectedIed >= 0 && m_selectedIed < m_document.ieds.size()
        ? m_document.ieds.at(m_selectedIed).name : QString();
}

QString Iec61850ServerController::currentIedDescription() const
{
    if (m_selectedIed < 0 || m_selectedIed >= m_document.ieds.size())
        return {};
    const auto &ied = m_document.ieds.at(m_selectedIed);
    return ied.desc.isEmpty() ? ied.type : ied.desc;
}

QVariantList Iec61850ServerController::activeServiceAddresses() const
{
    QVariantList result;
    result.reserve(m_appliedNetworkOperation.addresses.size());
    for (const QString &address : m_appliedNetworkOperation.addresses)
        result.append(address);
    return result;
}

QString Iec61850ServerController::activeServiceAdapter() const
{
    return m_appliedNetworkOperation.displayName;
}

QVariantMap Iec61850ServerController::iedSessionCounts() const
{
    QVariantMap counts;
    for (auto it = m_iedSessionCounts.cbegin(); it != m_iedSessionCounts.cend(); ++it)
        counts.insert(it.key(), it.value());
    return counts;
}

QVariantList Iec61850ServerController::categoryCounts() const
{
    return {m_points.categoryCount(Iec61850PointRow::TeleSignal),
            m_points.categoryCount(Iec61850PointRow::Telemetry),
            m_points.categoryCount(Iec61850PointRow::TeleControl),
            m_points.categoryCount(Iec61850PointRow::TeleAdjust)};
}

QVariantList Iec61850ServerController::modelTreeRows() const
{
    if (m_treeRowsDirty)
        rebuildModelTreeRows();
    return m_modelTreeRows;
}

void Iec61850ServerController::rebuildModelTreeRows() const
{
    m_treeRowsDirty = false;
    m_modelTreeRows.clear();
    if (currentIedName().isEmpty())
        return;
    m_modelTreeRows.append(QVariantMap{{QStringLiteral("depth"), 0},
                                       {QStringLiteral("label"), currentIedName()},
                                       {QStringLiteral("expanded"), true},
                                       {QStringLiteral("icon"), QStringLiteral("cube")}});
    QSet<QString> domains;
    QSet<QString> logicalNodes;
    for (int index = 0; index < m_points.rowCount(); ++index) {
        const auto *point = m_points.row(index);
        if (!point)
            continue;
        const int separator = point->reference.indexOf(QLatin1Char('/'));
        if (separator <= 0)
            continue;
        const QString domain = point->reference.left(separator);
        const QStringList parts = point->reference.mid(separator + 1).split(QLatin1Char('$'));
        if (!domains.contains(domain)) {
            domains.insert(domain);
            m_modelTreeRows.append(QVariantMap{{QStringLiteral("depth"), 1},
                                               {QStringLiteral("label"), domain},
                                               {QStringLiteral("expanded"), true},
                                               {QStringLiteral("icon"), QStringLiteral("folder")}});
        }
        if (parts.isEmpty())
            continue;
        const QString logicalNodeKey = domain + QLatin1Char('/') + parts.first();
        if (!logicalNodes.contains(logicalNodeKey)) {
            logicalNodes.insert(logicalNodeKey);
            m_modelTreeRows.append(QVariantMap{{QStringLiteral("depth"), 2},
                                               {QStringLiteral("label"), parts.first()},
                                               {QStringLiteral("expanded"), true},
                                               {QStringLiteral("icon"), QStringLiteral("layers")}});
        }
        m_modelTreeRows.append(QVariantMap{{QStringLiteral("depth"), 3},
                                           {QStringLiteral("label"),
                                            parts.mid(2).join(QLatin1Char('.'))
                                                + QStringLiteral(" · ") + point->name},
                                           {QStringLiteral("expanded"), false},
                                           {QStringLiteral("icon"), QStringLiteral("document")}});
    }
}

void Iec61850ServerController::setCategory(int category)
{
    if (category < Iec61850PointRow::TeleSignal
        || category > Iec61850PointRow::TeleAdjust || m_category == category) {
        return;
    }
    m_category = category;
    m_pointFilter.setCategory(category);
    emit filterChanged();
}

void Iec61850ServerController::setUseBNetwork(bool useBNetwork)
{
    if (!m_dualNetworkAvailable)
        useBNetwork = false;
    if (m_useBNetwork == useBNetwork)
        return;
    m_useBNetwork = useBNetwork;
    m_networkIeds.setUseBNetwork(m_useBNetwork);
    alignSelectionWithIedNames(m_networkIeds.selectedIedNames());
    const QVariantMap settings = SettingsService::readVersionedGroup(
        QString::fromLatin1(settingsGroup), settingsSchemaVersion,
        {QString::fromLatin1(legacySettingsGroup)});
    const QString savedName = settings.value(m_useBNetwork ? QStringLiteral("networkAdapterB")
                                                           : QStringLiteral("networkAdapterA"))
                                  .toString();
    m_selectedNetworkAdapter = -1;
    for (int row = 0; row < m_networkAdapters.rowCount(); ++row) {
        const auto *adapter = m_networkAdapters.row(row);
        if (adapter && adapter->systemName == savedName) {
            m_selectedNetworkAdapter = row;
            break;
        }
    }
    if (m_selectedNetworkAdapter < 0) {
        for (int row = 0; row < m_networkAdapters.rowCount(); ++row) {
            const auto *adapter = m_networkAdapters.row(row);
            if (adapter && adapter->up && !adapter->primaryAddress.isEmpty()) {
                m_selectedNetworkAdapter = row;
                break;
            }
        }
    }
    if (!SettingsService::writeVersionedGroup(
            QString::fromLatin1(settingsGroup), settingsSchemaVersion,
            {{QStringLiteral("useBNetwork"), m_useBNetwork}})) {
        setError(tr("配置保存失败，请检查当前用户的配置写入权限。"));
    }
    clearStartPrecheckError();
    emit networkConfigurationChanged();
}

void Iec61850ServerController::setMaxMmsConnections(int count)
{
    if (busy() || running() || count < 1 || count > 64 || count == m_maxMmsConnections)
        return;
    if (!SettingsService::writeVersionedGroup(QString::fromLatin1(settingsGroup), settingsSchemaVersion,
            {{QStringLiteral("maxMmsConnections"), count}})) {
        setError(tr("配置保存失败，请检查当前用户的配置写入权限。"));
        return;
    }
    m_maxMmsConnections = count;
    emit configurationChanged();
}

void Iec61850ServerController::setCleanupNetworkOnStop(bool cleanup)
{
    if (m_cleanupNetworkOnStop == cleanup)
        return;
    m_cleanupNetworkOnStop = cleanup;
    if (!SettingsService::writeVersionedGroup(
            QString::fromLatin1(settingsGroup), settingsSchemaVersion,
            {{QStringLiteral("cleanupNetworkOnStop"), cleanup}})) {
        setError(tr("配置保存失败，请检查当前用户的配置写入权限。"));
    }
    emit networkConfigurationChanged();
}

bool Iec61850ServerController::restoreLastModel()
{
    const QVariantMap settings = SettingsService::readVersionedGroup(
        QString::fromLatin1(settingsGroup), settingsSchemaVersion,
        {QString::fromLatin1(legacySettingsGroup)});
    const QString path = settings.value(QStringLiteral("lastModelPath")).toString();
    if (path.isEmpty())
        return false;
    openModel(QUrl::fromLocalFile(path));
    return true;
}

void Iec61850ServerController::openModel(const QUrl &fileUrl)
{
    if (m_loading || running() || busy()) {
        setStatus(running() || busy() ? tr("请先停止服务再加载模型")
                                      : tr("正在加载模型，请稍候"));
        return;
    }
    if (!fileUrl.isLocalFile()) {
        setError(tr("请选择本地 SCD、ICD 或 CID 文件"));
        return;
    }
    const QString path = QFileInfo(fileUrl.toLocalFile()).absoluteFilePath();
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (!QStringList{QStringLiteral("scd"), QStringLiteral("icd"),
                     QStringLiteral("cid")}.contains(suffix)) {
        setError(tr("仅支持 SCD、ICD 和 CID 文件"));
        return;
    }
    m_loading = true;
    m_errorText.clear();
    setStatus(tr("正在解析 %1…").arg(QFileInfo(path).fileName()));
    emit loadingChanged();
    m_loadWatcher.setFuture(QtConcurrent::run([path] {
        LoadResult result;
        result.path = path;
        // 展示和协议栈使用同一份不可变文件，原始 SCD 被删除或覆盖不改变运行模型。
        result.snapshot = std::make_shared<QTemporaryDir>();
        QFile source(path);
        QFile snapshot(result.snapshot->filePath(QStringLiteral("model.scd")));
        if (!source.open(QIODevice::ReadOnly)) {
            result.error = QObject::tr("无法读取模型文件 %1：%2").arg(path, source.errorString());
            return result;
        }
        if (!result.snapshot->isValid() || !snapshot.open(QIODevice::WriteOnly)) {
            result.error = QObject::tr("无法建立工程模型快照");
            return result;
        }
        const QByteArray bytes = source.readAll();
        if (source.error() != QFileDevice::NoError || snapshot.write(bytes) != bytes.size()) {
            result.error = QObject::tr("无法完整读取工程模型文件");
            return result;
        }
        snapshot.close();
        PowerComm::Data::ScdParser parser;
        const PowerComm::Status status = parser.parse(snapshot.fileName());
        if (!status) {
            result.error = status.error().message;
            return result;
        }
        result.model = parser.model();
        result.iedAddresses = parser.getIED();
        if (result.model.ieds.isEmpty())
            result.error = QObject::tr("文件中没有可用的 IED");
        return result;
    }));
}

void Iec61850ServerController::applyLoadResult(LoadResult result)
{
    if (!result.error.isEmpty()) {
        setError(result.error);
        return;
    }
    m_modelSnapshot = std::move(result.snapshot);
    m_filePath = result.path;
    m_document = std::move(result.model);
    m_engineeringPointCache.clear();
    m_engineeringPointCacheOrder.clear();
    // 换模型后旧的预设值与新点表不再对应。
    m_presets.clear();
    QVector<Iec61850ServiceAddressRow> addressRows;
    QHash<QString, QStringList> treeAddresses;
    for (const auto &ied : result.iedAddresses) {
        for (const auto &accessPoint : ied.accessPoints) {
            if (accessPoint.ip.isEmpty() && accessPoint.ipB.isEmpty())
                continue;
            auto &addresses = treeAddresses[ied.name];
            for (const QString &address : {accessPoint.ip, accessPoint.ipB}) {
                if (!address.isEmpty() && !addresses.contains(address))
                    addresses.append(address);
            }
            addressRows.append({ied.name, accessPoint.name, accessPoint.ip,
                                accessPoint.ipB, true});
        }
    }
    QVector<Iec61850IedRow> rows;
    rows.reserve(m_document.ieds.size());
    for (const auto &ied : m_document.ieds) {
        rows.append({ied.name, ied.desc.isEmpty() ? ied.type : ied.desc,
                     ied.manufacturer, treeAddresses.value(ied.name).join(QStringLiteral(" / "))});
    }
    m_ieds.setRows(std::move(rows));
    m_dualNetworkAvailable = std::any_of(
        addressRows.cbegin(), addressRows.cend(), [](const auto &row) {
            return !row.ipB.isEmpty();
        });
    if (!m_dualNetworkAvailable)
        m_useBNetwork = false;
    m_networkIeds.setRows(std::move(addressRows));
    m_networkIeds.setUseBNetwork(m_useBNetwork);
    m_selectedIed = m_document.ieds.isEmpty() ? -1 : 0;
    rebuildPoints();
    alignSelectionWithIedNames(m_networkIeds.selectedIedNames());
    m_errorText.clear();
    setStatus(tr("已加载 %1 · %2 个 IED").arg(fileName()).arg(iedCount()));
    appendEvent(QStringLiteral("model"), tr("模型"), m_statusText);
    emit modelChanged();
    emit selectionChanged();
    emit networkConfigurationChanged();
    emit messageChanged();
    if (!SettingsService::writeVersionedGroup(
            QString::fromLatin1(settingsGroup), settingsSchemaVersion,
            {{QStringLiteral("lastModelPath"), m_filePath}})) {
        setError(tr("模型已加载，但无法保存文件路径，请检查当前用户的配置写入权限。"));
    }
}

bool Iec61850ServerController::selectIed(int visibleRow)
{
    if (busy()) {
        setStatus(tr("当前操作完成后再切换 IED"));
        return false;
    }
    const QModelIndex proxyIndex = m_iedFilter.index(visibleRow, 0);
    if (!proxyIndex.isValid())
        return false;
    const int sourceRow = m_iedFilter.mapToSource(proxyIndex).row();
    if (sourceRow < 0 || sourceRow >= m_document.ieds.size())
        return false;
    if (running() && !m_activeIedNames.contains(m_document.ieds.at(sourceRow).name)) {
        setStatus(tr("该 IED 未在本次服务中启动"));
        return false;
    }
    m_selectedIed = sourceRow;
    rebuildPoints();
    if (running())
        startValueRefresh();
    setStatus(tr("已选择 %1，四遥数据已切换").arg(currentIedName()));
    emit selectionChanged();
    return true;
}

bool Iec61850ServerController::prepareNetworkConfiguration()
{
    if (m_loading || running() || busy() || !hasModel()) {
        setError(!hasModel() ? tr("请先加载 SCD、ICD 或 CID 模型")
                             : tr("当前状态不能配置网络"));
        return false;
    }
    if (m_networkIeds.rowCount() == 0) {
        setError(tr("模型的 Communication 节中没有可用的 MMS IED 地址"));
        return false;
    }
    refreshNetworkAdapters();
    if (m_networkAdapters.rowCount() == 0) {
        setError(tr("未发现可用的物理网卡"));
        return false;
    }
    m_errorText.clear();
    m_startPrecheckError = false;
    setStatus(tr("请选择承载网卡和要模拟的 IED 地址"));
    emit messageChanged();
    return true;
}

void Iec61850ServerController::refreshNetworkAdapters()
{
    const QVariantMap settings = SettingsService::readVersionedGroup(
        QString::fromLatin1(settingsGroup), settingsSchemaVersion,
        {QString::fromLatin1(legacySettingsGroup)});
    const QString savedName = settings.value(m_useBNetwork ? QStringLiteral("networkAdapterB")
                                                           : QStringLiteral("networkAdapterA"))
                                  .toString();
    QVector<Iec61850NetworkAdapterRow> rows;
    for (const QNetworkInterface &interface : QNetworkInterface::allInterfaces()) {
        if (!interface.isValid() || interface.flags().testFlag(QNetworkInterface::IsLoopBack)
            || (interface.type() != QNetworkInterface::Ethernet
                && interface.type() != QNetworkInterface::Wifi)
            || isVirtualNetworkInterface(interface)) {
            continue;
        }
        Iec61850NetworkAdapterRow row;
        row.interfaceIndex = interface.index();
        row.systemName = interface.name();
        row.displayName = interface.humanReadableName().isEmpty()
            ? interface.name() : interface.humanReadableName();
        row.up = interface.flags().testFlag(QNetworkInterface::IsUp)
            && interface.flags().testFlag(QNetworkInterface::IsRunning);
        for (const QNetworkAddressEntry &entry : interface.addressEntries()) {
            if (entry.ip().protocol() != QAbstractSocket::IPv4Protocol
                || entry.ip().isLoopback()) {
                continue;
            }
            row.ipv4Addresses.append(entry.ip().toString());
            QHostAddress currentPrimary(row.primaryAddress);
            if (row.primaryAddress.isEmpty()
                || (currentPrimary.isLinkLocal() && !entry.ip().isLinkLocal())) {
                row.primaryAddress = entry.ip().toString();
                row.netmask = entry.netmask().toString();
            }
        }
        rows.append(std::move(row));
    }
    std::sort(rows.begin(), rows.end(), [](const auto &left, const auto &right) {
        const int leftRank = (left.up ? 0 : 2) + (left.primaryAddress.isEmpty() ? 1 : 0);
        const int rightRank = (right.up ? 0 : 2) + (right.primaryAddress.isEmpty() ? 1 : 0);
        return leftRank == rightRank ? left.displayName < right.displayName
                                     : leftRank < rightRank;
    });
    m_networkAdapters.setRows(std::move(rows));
    m_selectedNetworkAdapter = -1;
    for (int row = 0; row < m_networkAdapters.rowCount(); ++row) {
        const auto *adapter = m_networkAdapters.row(row);
        if (adapter && adapter->systemName == savedName) {
            m_selectedNetworkAdapter = row;
            break;
        }
    }
    if (m_selectedNetworkAdapter < 0) {
        for (int row = 0; row < m_networkAdapters.rowCount(); ++row) {
            const auto *adapter = m_networkAdapters.row(row);
            if (adapter && adapter->up && !adapter->primaryAddress.isEmpty()) {
                m_selectedNetworkAdapter = row;
                break;
            }
        }
    }
    emit networkConfigurationChanged();
}

bool Iec61850ServerController::selectNetworkAdapter(int row)
{
    if (m_networkBusy || !m_networkAdapters.row(row))
        return false;
    m_selectedNetworkAdapter = row;
    const auto *adapter = m_networkAdapters.row(row);
    if (!SettingsService::writeVersionedGroup(
            QString::fromLatin1(settingsGroup), settingsSchemaVersion,
            {{m_useBNetwork ? QStringLiteral("networkAdapterB")
                            : QStringLiteral("networkAdapterA"), adapter->systemName}})) {
        setError(tr("配置保存失败，请检查当前用户的配置写入权限。"));
    }
    clearStartPrecheckError();
    emit networkConfigurationChanged();
    return true;
}

bool Iec61850ServerController::setNetworkIedSelected(int row, bool selected)
{
    if (m_networkBusy || !m_networkIeds.setSelected(row, selected))
        return false;
    alignSelectionWithIedNames(m_networkIeds.selectedIedNames());
    clearStartPrecheckError();
    emit networkConfigurationChanged();
    return true;
}

void Iec61850ServerController::selectAllNetworkIeds(bool selected)
{
    if (m_networkBusy)
        return;
    m_networkIeds.selectAll(selected);
    alignSelectionWithIedNames(m_networkIeds.selectedIedNames());
    clearStartPrecheckError();
    emit networkConfigurationChanged();
}

void Iec61850ServerController::setIedSearchText(const QString &text)
{
    m_iedFilter.setSearchText(text);
}

void Iec61850ServerController::setPointSearchText(const QString &text)
{
    m_pointFilter.setSearchText(text);
    emit filterChanged();
}

void Iec61850ServerController::setPointColumnFilter(int column, const QString &text)
{
    if (m_pointFilter.setColumnFilter(column, text))
        emit filterChanged();
}

int Iec61850ServerController::categoryCount(int category) const
{
    return m_points.categoryCount(category);
}

void Iec61850ServerController::rebuildPoints()
{
    QVector<Iec61850PointRow> rows;
    const auto cached = m_engineeringPointCache.constFind(m_selectedIed);
    if (cached != m_engineeringPointCache.cend()) {
        rows = *cached;
        m_engineeringPointCacheOrder.removeAll(m_selectedIed);
        m_engineeringPointCacheOrder.append(m_selectedIed);
    } else {
        if (m_selectedIed >= 0 && m_selectedIed < m_document.ieds.size()) {
            const SclIedModel &ied = m_document.ieds.at(m_selectedIed);
            for (const auto &accessPoint : ied.accessPoints) {
                for (const auto &logicalDevice : accessPoint.logicalDevices) {
                    const QString domain = logicalDeviceDomain(ied, logicalDevice);
                    for (const auto &logicalNode : logicalDevice.logicalNodes) {
                        const QString lnName = logicalNodeName(logicalNode);
                        for (const auto &object : logicalNode.dataObjects) {
                            for (const auto &attribute : object.attributes) {
                                const int category = categoryOf(attribute.fc, object.cdc);
                                if (category < 0 || !isPrimaryPointAttribute(category, attribute))
                                    continue;
                                Iec61850PointRow row;
                                row.iedName = ied.name;
                                row.accessPoint = accessPoint.name;
                                row.domain = domain;
                                row.name = pointName(lnName, object, attribute);
                                row.fc = attribute.fc;
                                row.basicType = attribute.basicType;
                                row.cdc = object.cdc;
                                row.unit = object.unit;
                                row.enumValues = attribute.enumValues;
                                row.category = Iec61850PointRow::Category(category);
                                const QString objectPath = pathWithSeparator(object.name, QLatin1Char('$'));
                                const QString attributePath = pathWithSeparator(attribute.path, QLatin1Char('$'));
                                row.reference = domain + QLatin1Char('/') + lnName + QLatin1Char('$')
                                    + attribute.fc + QLatin1Char('$') + objectPath + QLatin1Char('$')
                                    + attributePath;
                                row.displayReference = logicalDevice.inst + QLatin1Char('/') + lnName
                                    + QLatin1Char('.') + object.name + QLatin1Char('.') + attribute.path;
                                rows.append(std::move(row));
                            }
                        }
                    }
                }
            }
        }
        std::sort(rows.begin(), rows.end(), [](const auto &left, const auto &right) {
            if (left.category != right.category)
                return left.category < right.category;
            return left.displayReference < right.displayReference;
        });
        if (m_selectedIed >= 0 && m_selectedIed < m_document.ieds.size()) {
            if (m_engineeringPointCacheOrder.size() == 2)
                m_engineeringPointCache.remove(m_engineeringPointCacheOrder.takeFirst());
            m_engineeringPointCache.insert(m_selectedIed, rows);
            m_engineeringPointCacheOrder.append(m_selectedIed);
        }
    }
    if (!m_presets.isEmpty()) {
        for (auto &row : rows) {
            const auto preset = m_presets.constFind(
                presetKey(row.iedName, row.accessPoint, row.reference));
            if (preset != m_presets.cend()) {
                row.presetValue = preset->value;
                row.pending = true;
            }
        }
    }
    m_refreshTimer.stop();
    m_points.setRows(std::move(rows));
    m_treeRowsDirty = true;
    m_pointFilter.setCategory(m_category);
    emit pointsChanged();
    emit filterChanged();
}

void Iec61850ServerController::alignSelectionWithIedNames(
    const QStringList &iedNames)
{
    if (iedNames.isEmpty() || iedNames.contains(currentIedName()))
        return;
    if (m_aligningSelection)
        return;
    m_aligningSelection = true;
    for (int index = 0; index < m_document.ieds.size(); ++index) {
        if (!iedNames.contains(m_document.ieds.at(index).name))
            continue;
        m_selectedIed = index;
        rebuildPoints();
        emit selectionChanged();
        break;
    }
    m_aligningSelection = false;
}

bool Iec61850ServerController::applyConfiguration(const QString &address,
                                                   const QString &port)
{
    QHostAddress parsedAddress;
    bool portOk = false;
    const int parsedPort = port.toInt(&portOk);
    if (!parsedAddress.setAddress(address.trimmed())) {
        setError(tr("请输入有效的监听 IP 地址"));
        return false;
    }
    if (!portOk || parsedPort < 1 || parsedPort > 65535) {
        setError(tr("端口必须为 1–65535"));
        return false;
    }
    m_listenAddress = parsedAddress.toString();
    m_listenPort = parsedPort;
    if (!SettingsService::writeVersionedGroup(
            QString::fromLatin1(settingsGroup), settingsSchemaVersion,
            {{QStringLiteral("address"), m_listenAddress},
             {QStringLiteral("port"), m_listenPort}})) {
        setError(tr("配置保存失败，请检查当前用户的配置写入权限。"));
        return false;
    }
    emit configurationChanged();
    return true;
}

bool Iec61850ServerController::start(const QString &address, const QString &port)
{
    if (m_loading || !hasModel() || currentIedName().isEmpty()) {
        setError(tr("请先加载模型并选择 IED"));
        return false;
    }
    if (m_server.state() != Iec61850Server::Stopped || !applyConfiguration(address, port))
        return false;
    QVector<PowerComm::Iec61850::IedNetworkBinding> bindings;
    if (m_listenAddress != QLatin1String("0.0.0.0")) {
        bindings.append({m_listenAddress, currentIedName(), QString(), QString()});
    }
    if (!startConfiguredIeds({currentIedName()}, bindings))
        return false;
    emit stateChanged();
    return true;
}

bool Iec61850ServerController::startConfiguredIeds(
    const QStringList &iedNames,
    const QVector<PowerComm::Iec61850::IedNetworkBinding> &bindings)
{
    if (iedNames.isEmpty()) {
        setError(tr("请至少选择一个有服务地址的 IED"));
        return false;
    }
    alignSelectionWithIedNames(iedNames);
    m_server.setScdFile(m_modelSnapshot->filePath(QStringLiteral("model.scd")));
    m_server.setIedFilter(iedNames);
    m_server.setIedBindings(bindings);
    m_server.setBatchedMonitoringEnabled(true);
    PowerComm::Iec61850::ServerServiceOptions options;
    options.maxMmsConnections = m_maxMmsConnections;
    const PowerComm::Status optionStatus = m_server.setServiceOptions(options);
    if (!optionStatus) {
        setError(optionStatus.error().message);
        return false;
    }
    m_errorText.clear();
    emit messageChanged();
    // 地址配置完成后协议栈启动阶段没有任何网络提示，明确告知用户当前在等协议栈。
    setStatus(tr("正在启动 %1 个 IED 服务…").arg(iedNames.size()));
    const PowerComm::Status status = m_server.startServer(m_listenAddress, m_listenPort);
    if (!status) {
        setError(status.error().message);
        return false;
    }
    m_activeIedNames = iedNames;
    return true;
}

bool Iec61850ServerController::applyNetworkAndStart(const QString &port)
{
    if (m_loading || !hasModel() || running() || busy()) {
        setError(tr("当前状态不能启动服务"));
        return false;
    }
    if (!m_appliedNetworkOperation.addresses.isEmpty()) {
        setError(tr("检测到上次未完成清理的辅助 IP，正在先尝试安全清理；完成后请再次启动。"));
        beginNetworkCleanup();
        return false;
    }
    if (!applyConfiguration(QStringLiteral("0.0.0.0"), port))
        return false;
    const auto *adapter = m_networkAdapters.row(m_selectedNetworkAdapter);
    if (!adapter || !adapter->up || adapter->primaryAddress.isEmpty()) {
        setError(tr("请选择一张已连接且配置了 IPv4 的物理网卡"));
        return false;
    }
    const QStringList addresses = m_networkIeds.selectedAddresses();
    const QStringList iedNames = m_networkIeds.selectedIedNames();
    if (addresses.isEmpty() || iedNames.isEmpty()) {
        setError(tr("请至少选择一个有服务地址的 IED"));
        return false;
    }
    QSet<QString> uniqueAddresses;
    for (const auto &row : m_networkIeds.selectedRows()) {
        const QString address = m_useBNetwork ? row.ipB : row.ipA;
        if (uniqueAddresses.contains(address)) {
            setError(tr("所选 IED 存在重复服务地址：%1").arg(address));
            return false;
        }
        uniqueAddresses.insert(address);
    }
    // 提权前先判定服务地址能否使用：与本机地址重复、与承载网卡不同网段，都不是事后
    // 回滚能补齐的问题，直接在改网络前指出具体 IED 与网卡。
    Iec61850NetworkOperation addressProbe;
    addressProbe.interfaceIndex = adapter->interfaceIndex;
    addressProbe.systemName = adapter->systemName;
    addressProbe.addresses = addresses;
    const QVector<Iec61850AddressConflict> conflicts =
        iec61850LocalAddressConflicts(addressProbe);
    if (!conflicts.isEmpty()) {
        // 按类型汇总成一句，不逐个 IED 重复：现场只需要知道“网段不一样”。
        bool subnetMismatch = false;
        bool carrierWithoutSubnet = false;
        QString carrierSubnet;
        QStringList occupiedAddresses;
        for (const auto &conflict : conflicts) {
            switch (conflict.kind) {
            case Iec61850AddressConflictKind::SubnetMismatch:
                subnetMismatch = true;
                if (carrierSubnet.isEmpty())
                    carrierSubnet = conflict.detail;
                break;
            case Iec61850AddressConflictKind::CarrierWithoutSubnet:
                carrierWithoutSubnet = true;
                break;
            case Iec61850AddressConflictKind::OccupiedByLocalAddress:
                if (!occupiedAddresses.contains(conflict.address))
                    occupiedAddresses.append(conflict.address);
                break;
            }
        }
        QStringList messages;
        if (subnetMismatch) {
            messages.append(tr("所选 IED 的服务地址与承载网卡「%1」不同网段（承载网段 %2），"
                               "无法在同一链路上通信；请改选同网段地址或更换承载网卡。")
                                .arg(adapter->displayName, carrierSubnet));
        }
        if (carrierWithoutSubnet) {
            messages.append(tr("承载网卡「%1」没有可用的 IPv4 网段，无法承载服务地址。")
                                .arg(adapter->displayName));
        }
        if (!occupiedAddresses.isEmpty()) {
            messages.append(tr("服务地址 %1 已被本机占用，不能重复使用。")
                                .arg(occupiedAddresses.join(QStringLiteral("、"))));
        }
        m_startPrecheckError = true;
        setError(messages.join(QLatin1Char('\n')));
        return false;
    }
    m_startPrecheckError = false;
#ifdef Q_OS_LINUX
    if (m_listenPort < 1024) {
        QTcpServer permissionProbe;
        if (!permissionProbe.listen(QHostAddress::AnyIPv4, quint16(m_listenPort))) {
            setError(permissionProbe.serverError() == QAbstractSocket::SocketAccessError
                         ? tr("Linux 上监听 %1 端口需要 CAP_NET_BIND_SERVICE 或以 root 运行；网络尚未修改。")
                               .arg(m_listenPort)
                         : tr("端口 %1 当前不可用：%2；网络尚未修改。")
                               .arg(m_listenPort).arg(permissionProbe.errorString()));
            return false;
        }
        permissionProbe.close();
    }
#endif
    m_pendingIedNames = iedNames;
    m_pendingIedBindings.clear();
    for (const auto &row : m_networkIeds.selectedRows()) {
        PowerComm::Iec61850::IedNetworkBinding binding;
        binding.serviceIp = m_useBNetwork ? row.ipB : row.ipA;
        binding.iedName = row.iedName;
        binding.networkLeg = m_useBNetwork ? QStringLiteral("B") : QStringLiteral("A");
        binding.accessPoint = row.accessPoint;
        m_pendingIedBindings.append(std::move(binding));
    }
    m_networkCleanupOperation = false;
    m_networkBusy = true;
    // 新一次网络操作重新获得清理授权，避免上次“保留地址退出”的决定影响本次停止。
    m_closeKeepingNetworkAddresses = false;
    m_startClock.start();
    m_networkPhaseMs = -1;
    m_startPrecheckError = false;
    m_errorText.clear();
    setStatus(tr("正在申请管理员权限并配置 %1 个 IED 服务地址…").arg(addresses.size()));
    emit stateChanged();
    emit networkConfigurationChanged();
    Iec61850NetworkOperation operation;
    operation.interfaceIndex = adapter->interfaceIndex;
    operation.systemName = adapter->systemName;
    operation.displayName = adapter->displayName;
    operation.addresses = addresses;
    operation.retainAddresses = !m_cleanupNetworkOnStop;
    m_pendingNetworkOperation = operation;
    m_networkWatcher.setFuture(QtConcurrent::run([operation] {
        return executeIec61850NetworkOperation(operation);
    }));
    return true;
}

void Iec61850ServerController::finishNetworkOperation()
{
    applyNetworkOperationResult(m_networkWatcher.result());
}

void Iec61850ServerController::applyNetworkOperationResult(
    const Iec61850NetworkOperationResult &result)
{
    const bool wasCleanup = m_networkCleanupOperation;
    const Iec61850NetworkOperation pendingOperation = m_pendingNetworkOperation;
    m_networkBusy = false;
    m_networkCleanupOperation = false;
    if (!result.success) {
        m_pendingNetworkOperation = {};
        m_startClock.invalidate();
        m_networkPhaseMs = -1;
        if (wasCleanup) {
            // 关闭过程中清理失败不能让应用静默退出，也不能把用户困在“关不掉”的循环里：
            // 保留地址与恢复记录，交由页面让用户选择“保留退出”或“重试清理”。
            const bool closingRequested = m_shutdownRequested;
            setError(tr("服务已停止，但辅助 IP 清理失败：%1").arg(result.error));
            m_activeIedNames.clear();
            m_shutdownRequested = false;
            emit stateChanged();
            emit networkConfigurationChanged();
            emit networkConfigurationFinished(false);
            if (closingRequested)
                emit networkCleanupFailedOnClose(m_errorText);
            return;
        } else {
            if (!result.changedAddresses.isEmpty()) {
                m_appliedNetworkOperation = pendingOperation;
                m_appliedNetworkOperation.addresses = result.changedAddresses;
            }
            setError(result.error);
        }
        emit stateChanged();
        emit networkConfigurationChanged();
        emit networkConfigurationFinished(false);
        if (m_shutdownRequested && !wasCleanup) {
            if (!m_appliedNetworkOperation.addresses.isEmpty() && m_cleanupNetworkOnStop)
                beginNetworkCleanup();
            else
                finishPendingClose();
        }
        return;
    }
    if (wasCleanup) {
        m_appliedNetworkOperation = {};
        m_activeNetworkOperation = {};
        m_activeIedNames.clear();
        setStatus(tr("服务已停止，已移除本次添加的辅助 IP"));
        emit messageChanged();
        emit stateChanged();
        emit networkConfigurationChanged();
        finishPendingClose();
        return;
    }

    m_appliedNetworkOperation.interfaceIndex = m_pendingNetworkOperation.interfaceIndex;
    m_appliedNetworkOperation.systemName = m_pendingNetworkOperation.systemName;
    m_appliedNetworkOperation.displayName = m_pendingNetworkOperation.displayName;
    m_appliedNetworkOperation.addresses = result.changedAddresses;
    m_appliedNetworkOperation.remove = false;
    m_activeNetworkOperation = m_pendingNetworkOperation;
    m_pendingNetworkOperation = {};
    if (m_shutdownRequested) {
        m_pendingIedNames.clear();
        m_pendingIedBindings.clear();
        if (!m_appliedNetworkOperation.addresses.isEmpty() && m_cleanupNetworkOnStop)
            beginNetworkCleanup();
        else
            finishPendingClose();
        emit networkConfigurationFinished(false);
        return;
    }
    m_networkPhaseMs = m_startClock.isValid() ? m_startClock.elapsed() : -1;
    if (m_networkPhaseMs >= 0) {
        logStartupTiming(tr("辅助 IP 配置完成 · %1 个地址 · 耗时 %2 ms")
                             .arg(m_appliedNetworkOperation.addresses.size())
                             .arg(m_networkPhaseMs));
    }
    const bool started = startConfiguredIeds(m_pendingIedNames, m_pendingIedBindings);
    m_pendingIedNames.clear();
    m_pendingIedBindings.clear();
    if (!started && !m_appliedNetworkOperation.addresses.isEmpty()
        && m_cleanupNetworkOnStop) {
        beginNetworkCleanup();
    }
    if (!started) {
        m_startClock.invalidate();
        m_networkPhaseMs = -1;
    }
    emit stateChanged();
    emit networkConfigurationChanged();
    emit networkConfigurationFinished(started);
}

void Iec61850ServerController::beginNetworkCleanup()
{
    if (m_networkBusy || m_appliedNetworkOperation.addresses.isEmpty())
        return;
    Iec61850NetworkOperation operation = m_appliedNetworkOperation;
    operation.remove = true;
    operation.retainAddresses = false;
    m_networkCleanupOperation = true;
    m_networkBusy = true;
    setStatus(tr("正在清理本次添加的辅助 IP…"));
    emit stateChanged();
    emit networkConfigurationChanged();
    m_networkWatcher.setFuture(QtConcurrent::run([operation] {
        return executeIec61850NetworkOperation(operation);
    }));
}

void Iec61850ServerController::stop()
{
    if (m_server.state() == Iec61850Server::Running
        || m_server.state() == Iec61850Server::Starting) {
        m_server.stopServer();
        emit stateChanged();
    }
}

bool Iec61850ServerController::requestClose()
{
    m_shutdownRequested = true;
    if (m_networkBusy)
        return false;
    if (m_server.state() == Iec61850Server::Running
        || m_server.state() == Iec61850Server::Starting) {
        m_server.stopServer();
        emit stateChanged();
        return false;
    }
    if (m_server.state() == Iec61850Server::Stopping)
        return false;
    if (!m_closeKeepingNetworkAddresses && !m_appliedNetworkOperation.addresses.isEmpty()
        && m_cleanupNetworkOnStop) {
        beginNetworkCleanup();
        return false;
    }
    m_shutdownRequested = false;
    return true;
}

void Iec61850ServerController::finishPendingClose()
{
    if (!m_shutdownRequested)
        return;
    // 窗口在最终检查快照时仍可取消关闭，后续启停不能沿用这次请求。
    m_shutdownRequested = false;
    emit closeReady();
}

void Iec61850ServerController::closeKeepingNetworkAddresses()
{
    if (m_closeKeepingNetworkAddresses)
        return;
    m_closeKeepingNetworkAddresses = true;
    m_shutdownRequested = true;
    // 地址留在系统里、管理员侧恢复记录保留，下次启动或手动清理仍可回收。
    setStatus(tr("服务已停止，辅助 IP 按设置保留"));
    finishPendingClose();
}

void Iec61850ServerController::retryNetworkCleanup()
{
    if (m_networkBusy || m_appliedNetworkOperation.addresses.isEmpty())
        return;
    m_shutdownRequested = true;
    beginNetworkCleanup();
}

void Iec61850ServerController::simulateCleanupFailureWhileClosing(const QString &message)
{
    m_appliedNetworkOperation = {};
    m_appliedNetworkOperation.systemName = QStringLiteral("test0");
    m_appliedNetworkOperation.addresses = {QStringLiteral("192.0.2.10")};
    m_networkCleanupOperation = true;
    m_shutdownRequested = true;
    Iec61850NetworkOperationResult result;
    result.success = false;
    result.error = message;
    applyNetworkOperationResult(result);
}

QVariant Iec61850ServerController::parsedValue(
    const Iec61850PointRow &point, const QString &text, bool *ok, QString *error) const
{
    *ok = true;
    error->clear();
    const QString value = text.trimmed();
    const QString kind = Iec61850PointModel::editorKind(point.basicType);
    if (kind == QLatin1String("boolean")) {
        if (value.compare(QLatin1String("true"), Qt::CaseInsensitive) == 0
            || value == QLatin1String("1") || value.compare(QLatin1String("on"), Qt::CaseInsensitive) == 0)
            return true;
        if (value.compare(QLatin1String("false"), Qt::CaseInsensitive) == 0
            || value == QLatin1String("0") || value.compare(QLatin1String("off"), Qt::CaseInsensitive) == 0)
            return false;
        *ok = false;
        *error = tr("BOOLEAN 仅接受 true、false、on、off、1 或 0");
        return {};
    }
    if (kind == QLatin1String("integer") || kind == QLatin1String("enum")) {
        bool converted = false;
        const qlonglong number = value.toLongLong(&converted);
        const IntegerRange range = integerRange(point.basicType);
        // 越界值必须在这里拒绝：交给 Core 截断会静默给出与输入不一致的模拟值。
        if (!converted || (range.valid
                           && (number < range.minimum || number > range.maximum))) {
            *ok = false;
            *error = range.valid
                ? tr("%1 的取值范围是 %2 到 %3")
                      .arg(point.basicType).arg(range.minimum).arg(range.maximum)
                : tr("%1 需要整数").arg(point.basicType);
            return {};
        }
        return kind == QLatin1String("enum") ? QVariant(int(number)) : QVariant(number);
    }
    if (kind == QLatin1String("number")) {
        bool converted = false;
        const double number = value.toDouble(&converted);
        converted = converted && std::isfinite(number);
        if (converted && point.basicType.compare(QLatin1String("FLOAT32"), Qt::CaseInsensitive) == 0
            && (std::abs(number) > std::numeric_limits<float>::max()
                || (number != 0 && std::abs(number) < std::numeric_limits<float>::denorm_min()))) {
            *ok = false;
            *error = tr("FLOAT32 数值超出可表示范围");
            return {};
        }
        *ok = converted;
        if (!converted)
            *error = tr("%1 需要数值").arg(point.basicType);
        return converted ? QVariant(number) : QVariant();
    }
    if (value.isEmpty()) {
        *ok = false;
        *error = tr("请输入模拟值");
        return {};
    }
    return value;
}

bool Iec61850ServerController::updatePoint(int visibleRow, const QString &valueText)
{
    const QModelIndex proxyIndex = m_pointFilter.index(visibleRow, 0);
    if (!proxyIndex.isValid())
        return false;
    const int sourceRow = m_pointFilter.mapToSource(proxyIndex).row();
    const auto *point = m_points.row(sourceRow);
    if (!point || (point->category != Iec61850PointRow::TeleSignal
                   && point->category != Iec61850PointRow::Telemetry)) {
        setError(tr("遥控和遥调值由客户端请求更新"));
        return false;
    }
    for (const PendingUpdate &pending : std::as_const(m_pendingUpdates)) {
        if (pending.iedName == point->iedName && pending.accessPoint == point->accessPoint
            && pending.reference == point->reference) {
            setError(tr("%1 的模拟值正在更新，请等待结果").arg(point->displayReference));
            return false;
        }
    }
    bool valueOk = false;
    QString valueError;
    const QVariant value = parsedValue(*point, valueText, &valueOk, &valueError);
    if (!valueOk) {
        setError(valueError.isEmpty()
                     ? tr("%1 的输入值与 %2 类型不匹配").arg(point->name, point->basicType)
                     : tr("%1：%2").arg(point->displayReference, valueError));
        return false;
    }
    if (!running()) {
        // 未启动时先记入预设，服务起来后统一应用，便于一次准备好整套测试场景。
        m_presets.insert(presetKey(point->iedName, point->accessPoint, point->reference),
                         {point->iedName, point->accessPoint, point->domain,
                          point->reference, point->displayReference, value});
        m_points.setPresetValue(point->accessPoint, point->domain, point->reference, value);
        m_points.setPending(point->accessPoint, point->domain, point->reference, true);
        setStatus(tr("已预设 %1 个模拟值，服务启动后自动应用").arg(m_presets.size()));
        emit pointsChanged();
        return true;
    }
    const quint64 requestId = m_server.requestDataUpdateAtAccessPoint(
        point->iedName, point->accessPoint, point->reference, value, 0,
        QDateTime::currentDateTimeUtc());
    if (requestId == 0) {
        setError(tr("无法提交模拟值更新"));
        return false;
    }
    m_pendingUpdates.insert(requestId,
                            {point->iedName, point->accessPoint, point->domain,
                             point->reference, point->displayReference});
    m_points.setPending(point->accessPoint, point->domain, point->reference, true);
    emit pointsChanged();
    return true;
}

QString Iec61850ServerController::presetKey(const QString &iedName, const QString &accessPoint,
                                            const QString &reference)
{
    return iedName + QLatin1Char('|') + accessPoint + QLatin1Char('|') + reference;
}

void Iec61850ServerController::applyPresets()
{
    if (m_presets.isEmpty())
        return;
    int submitted = 0;
    int skipped = 0;
    const auto presets = m_presets;
    for (const PresetValue &preset : presets) {
        // 只应用本次真正启动的 IED；未启动的 IED 预设直接丢弃并记事件，
        // 避免旧预设在下一次启动时突然生效。
        if (!m_activeIedNames.contains(preset.iedName)) {
            m_presets.remove(presetKey(preset.iedName, preset.accessPoint, preset.reference));
            if (preset.iedName == currentIedName())
                m_points.setPresetValue(preset.accessPoint, preset.domain, preset.reference, {});
            if (preset.iedName == currentIedName())
                m_points.setPending(preset.accessPoint, preset.domain, preset.reference, false);
            ++skipped;
            continue;
        }
        const quint64 requestId = m_server.requestDataUpdateAtAccessPoint(
            preset.iedName, preset.accessPoint, preset.reference, preset.value, 0,
            QDateTime::currentDateTimeUtc());
        if (requestId == 0) {
            if (preset.iedName == currentIedName())
                m_points.setPending(preset.accessPoint, preset.domain, preset.reference, false);
            appendEvent(QStringLiteral("simulation"), tr("模拟"),
                        tr("%1 · 无法提交预设，已保留").arg(preset.displayReference),
                        QStringLiteral("error"), {}, {}, {}, preset.iedName);
            setError(tr("%1：无法提交预设，已保留").arg(preset.displayReference));
            continue;
        }
        m_pendingUpdates.insert(requestId,
                                {preset.iedName, preset.accessPoint, preset.domain,
                                 preset.reference, preset.displayReference, true});
        ++submitted;
    }
    if (submitted > 0)
        setStatus(tr("已提交 %1 个预设模拟值，等待应用结果").arg(submitted));
    if (skipped > 0) {
        appendEvent(QStringLiteral("simulation"), tr("模拟"),
                    tr("%1 个预设模拟值未应用：对应 IED 未在本次服务中启动").arg(skipped),
                    QStringLiteral("warning"));
    }
}

void Iec61850ServerController::startValueRefresh()
{
    m_pendingReads.clear();
    m_refreshRow = 0;
    if (!m_refreshTimer.isActive())
        m_refreshTimer.start();
}

void Iec61850ServerController::refreshValueBatch()
{
    m_refreshTimer.stop();
    if (!running() || !m_networkHealthy)
        return;
    // 协议读取全部排到 Core 工作线程；GUI 每批最多接收 48 个值副本。
    constexpr int BatchSize = 48;
    int queued = 0;
    while (m_refreshRow < m_points.rowCount() && queued < BatchSize) {
        const auto *point = m_points.row(m_refreshRow);
        const quint64 id = m_server.requestDataRead(point->iedName, point->accessPoint,
                                                    point->reference);
        if (!id) {
            if (m_pendingReads.isEmpty())
                m_refreshTimer.start(); // Core 的在途上限暂满，后续事件循环重试。
            break;
        }
        m_pendingReads.insert(id, *point);
        ++m_refreshRow;
        ++queued;
    }
    if (m_refreshRow >= m_points.rowCount() && m_pendingReads.isEmpty())
        emit pointsChanged();
}

void Iec61850ServerController::checkNetworkHealth()
{
    if (!running() || m_activeNetworkOperation.addresses.isEmpty())
        return;
    const QNetworkInterface networkInterface =
        QNetworkInterface::interfaceFromIndex(m_activeNetworkOperation.interfaceIndex);
    bool healthy = networkInterface.isValid()
        && networkInterface.name() == m_activeNetworkOperation.systemName
        && networkInterface.flags().testFlag(QNetworkInterface::IsUp)
        && networkInterface.flags().testFlag(QNetworkInterface::IsRunning);
    QSet<QString> currentAddresses;
    if (healthy) {
        for (const QNetworkAddressEntry &entry : networkInterface.addressEntries()) {
            if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol)
                currentAddresses.insert(entry.ip().toString());
        }
        for (const QString &address : m_activeNetworkOperation.addresses) {
            if (!currentAddresses.contains(address)) {
                healthy = false;
                break;
            }
        }
    }
    if (!healthy) {
        if (++m_networkFailureCount < 2 || !m_networkHealthy)
            return;
        m_networkHealthy = false;
        m_points.markAllStale();
        setStatus(tr("承载网卡断开或服务 IP 已丢失，IEC 61850 网络中断"));
        appendEvent(QStringLiteral("network"), tr("网络"), m_statusText,
                    QStringLiteral("error"));
        emit stateChanged();
        return;
    }
    m_networkFailureCount = 0;
    if (!m_networkHealthy) {
        m_networkHealthy = true;
        startValueRefresh();
        setStatus(tr("承载网卡和服务 IP 已恢复"));
        appendEvent(QStringLiteral("network"), tr("网络"), m_statusText);
        emit stateChanged();
    }
}

void Iec61850ServerController::appendEvent(
    const QString &categoryKey, const QString &categoryLabel,
    const QString &summary, const QString &severity, const QString &detail,
    const QString &remoteEndpoint, const QString &sessionId,
    const QString &channelId, const QString &correlationId)
{
    CommunicationEventRecord record;
    record.observedAtUtc = QDateTime::currentDateTimeUtc();
    record.protocol = QStringLiteral("IEC61850");
    record.channelId = channelId.isEmpty() ? QStringLiteral("server") : channelId;
    record.sessionId = sessionId;
    record.localEndpoint = QStringLiteral("%1:%2").arg(m_listenAddress).arg(m_listenPort);
    record.remoteEndpoint = remoteEndpoint;
    record.severity = severity;
    record.categoryKey = categoryKey;
    record.categoryLabel = categoryLabel;
    record.summary = summary;
    record.detail = detail;
    record.correlationId = correlationId;
    const QString diagnostic = QStringLiteral("IEC61850 %1 session=%2 channel=%3 remote=%4 correlation=%5: %6 %7")
        .arg(categoryKey, record.sessionId, record.channelId, record.remoteEndpoint,
             record.correlationId, summary, detail);
    if (severity == QLatin1String("error") || severity == QLatin1String("warning"))
        qCWarning(PowerComm::Logging::communicationCategory).noquote() << diagnostic;
    else
        qCInfo(PowerComm::Logging::communicationCategory).noquote() << diagnostic;
    m_log.enqueueEvent(std::move(record));
}

QString Iec61850ServerController::nextCorrelationId(const QString &kind)
{
    return QStringLiteral("IEC61850-%1-%2").arg(kind).arg(++m_correlationSequence);
}

void Iec61850ServerController::appendFrame(const QByteArray &raw, bool sent)
{
    ProtocolFrameRecord record;
    record.observedAtUtc = QDateTime::currentDateTimeUtc();
    record.protocol = QStringLiteral("IEC61850");
    record.channelId = QStringLiteral("server");
    // 原始报文回调不提供连接身份，保持未知，避免把迟到批次挂到其它连接。
    record.localEndpoint = QStringLiteral("%1:%2").arg(m_listenAddress).arg(m_listenPort);
    record.direction = sent ? QStringLiteral("TX") : QStringLiteral("RX");
    record.layerKey = QStringLiteral("mms");
    record.layerLabel = QStringLiteral("MMS");
    record.functionKey = QStringLiteral("raw");
    record.functionLabel = tr("原始报文");
    record.summary = tr("%1 · %2 字节").arg(sent ? tr("发送") : tr("接收")).arg(raw.size());
    record.rawBytes = raw;
    record.originalByteCount = raw.size();
    m_log.enqueueFrame(std::move(record));
}

void Iec61850ServerController::appendFramePreview(const TrafficFramePreview &preview)
{
    ProtocolFrameRecord record;
    record.observedAtUtc = preview.observedAt.isValid()
        ? preview.observedAt.toUTC() : QDateTime::currentDateTimeUtc();
    record.protocol = QStringLiteral("IEC61850");
    record.channelId = QStringLiteral("server");
    // 原始报文回调不提供连接身份，保持未知，避免把迟到批次挂到其它连接。
    record.localEndpoint = QStringLiteral("%1:%2").arg(m_listenAddress).arg(m_listenPort);
    record.direction = preview.sent ? QStringLiteral("TX") : QStringLiteral("RX");
    record.layerKey = QStringLiteral("mms");
    record.layerLabel = QStringLiteral("MMS");
    const auto function = trafficFunctionText(preview.function);
    record.functionKey = function.first;
    record.functionLabel = function.second;
    record.originalByteCount = qMax(preview.originalBytes, int(preview.data.size()));
    record.rawBytes = preview.data;
    record.fullDataAvailable = preview.data.size() >= record.originalByteCount;
    record.summary = tr("%1 · %2 · %3 字节")
        .arg(preview.sent ? tr("发送") : tr("接收"), function.second)
        .arg(record.originalByteCount);
    m_log.enqueueFrame(std::move(record));
}

void Iec61850ServerController::setError(const PowerComm::Error &error)
{
    m_errorText = error.message;
    QVariantMap diagnostic = error.context;
    diagnostic.insert(QStringLiteral("errorCode"), int(error.code));
    diagnostic.insert(QStringLiteral("errorDomain"), int(error.domain));
    const QString detail = QString::fromUtf8(QJsonDocument::fromVariant(diagnostic).toJson(QJsonDocument::Compact));
    appendEvent(QStringLiteral("error"), tr("异常"), error.message,
                QStringLiteral("error"), detail);
    emit messageChanged();
}

void Iec61850ServerController::setError(const QString &message)
{
    m_errorText = message;
    appendEvent(QStringLiteral("error"), tr("异常"), message,
                QStringLiteral("error"));
    emit messageChanged();
}

void Iec61850ServerController::setStatus(const QString &message)
{
    m_statusText = message;
    emit messageChanged();
}

void Iec61850ServerController::clearStartPrecheckError()
{
    if (!m_startPrecheckError || m_loading || running() || m_networkBusy)
        return;
    m_startPrecheckError = false;
    m_errorText.clear();
    setStatus(tr("请选择承载网卡和要模拟的 IED 地址"));
    emit messageChanged();
}

void Iec61850ServerController::logStartupTiming(const QString &summary)
{
    // 与 appendEvent 相同的日志前缀，便于和协议事件按时间线对齐；不进入页面事件列表。
    const QString diagnostic =
        QStringLiteral("IEC61850 startup session= channel=server remote= correlation=: %1")
            .arg(summary);
    qCInfo(PowerComm::Logging::communicationCategory).noquote() << diagnostic;
}
