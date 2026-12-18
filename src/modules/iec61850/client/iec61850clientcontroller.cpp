#include "iec61850clientcontroller.h"

#include "iec61850modelmapping.h"
#include "settingsservice.h"

#include <QClipboard>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QEvent>
#include <QFile>
#include <QGuiApplication>
#include <QJsonDocument>
#include <powercomm/common/logcategories.h>
#include <QFileInfo>
#include <QHostAddress>
#include <QNetworkInterface>
#include <QSaveFile>
#include <QSet>
#include <QStringConverter>
#include <QTextStream>
#include <QtConcurrentRun>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

#include <powercomm/data/parser/scdparser.h>

using PowerComm::Data::SclDataAttributeInfo;
using PowerComm::Data::SclDataObjectInfo;
using PowerComm::Data::SclIedModel;
using PowerComm::Iec61850::Iec61850Client;
using PowerCommTools::Iec61850::categoryOf;
using PowerCommTools::Iec61850::isPrimaryPointAttribute;
using PowerCommTools::Iec61850::logicalDeviceDomain;
using PowerCommTools::Iec61850::logicalNodeName;
using PowerCommTools::Iec61850::mapReportMember;
using PowerCommTools::Iec61850::pathWithSeparator;
using PowerCommTools::Iec61850::ReportMemberPlan;
using PowerCommTools::Iec61850::ReportMemberResolver;
using PowerCommTools::Iec61850::ReportMemberUpdate;
using PowerCommTools::Iec61850::reportMemberValueText;

namespace {

// 遥控来源参数：确认框展示的来源必须与命令编码使用同一份取值。
constexpr quint8 ControlOriginCategory = 3; // IEC 61850 orCat：3 = remote-control
constexpr auto ControlOriginIdentifier = "PowerCommTools";

constexpr auto settingsGroup = "protocols/iec61850/client";
constexpr int settingsSchemaVersion = 1;

QString pointDescription(const QString &logicalNode, const SclDataObjectInfo &object,
                         const SclDataAttributeInfo &attribute)
{
    QString description = object.desc.trimmed();
    if (description.isEmpty())
        description = logicalNode + QLatin1Char('.') + object.name;
    const QString attributeDescription = attribute.desc.trimmed();
    if (!attributeDescription.isEmpty()
        && attributeDescription.compare(description, Qt::CaseInsensitive) != 0) {
        description += QStringLiteral(" · ") + attributeDescription;
    }
    return description;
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

QString displayReference(const QString &domain, const QString &item)
{
    const QStringList parts = item.split(QLatin1Char('$'));
    if (parts.size() < 3)
        return domain + QLatin1Char('/') + item;
    QStringList path = parts.mid(2);
    return domain + QLatin1Char('/') + parts.first() + QLatin1Char('.')
        + path.join(QLatin1Char('.'));
}

/// 差异摘要里的清单最多列 8 项，避免大工程把提示撑成一页。
QString joinLimited(const QStringList &values, int limit = 8)
{
    if (values.size() <= limit)
        return values.join(QStringLiteral(", "));
    return values.mid(0, limit).join(QStringLiteral(", "))
        + QObject::tr(" 等 %1 个").arg(values.size());
}

QString errorDetail(const PowerComm::Error &error)
{
    QVariantMap diagnostic = error.context;
    diagnostic.insert(QStringLiteral("errorCode"), int(error.code));
    diagnostic.insert(QStringLiteral("errorDomain"), int(error.domain));
    return QString::fromUtf8(QJsonDocument::fromVariant(diagnostic).toJson(QJsonDocument::Compact));
}

} // namespace

Iec61850ClientController::Iec61850ClientController(QObject *parent)
    : QObject(parent), m_iedFilter(this), m_pointFilter(this), m_reportFilter(this), m_log(this)
{
    QCoreApplication::instance()->installEventFilter(this);
    m_iedFilter.setSourceModel(&m_ieds);
    m_points.setReadStatePresentation(true);
    m_points.setSignalBinaryPresentation(true);
    m_pointFilter.setSourceModel(&m_points);
    connect(&m_points, &QAbstractItemModel::dataChanged, this,
            [this](const QModelIndex &first, const QModelIndex &last, const QList<int> &roles) {
        if (!roles.isEmpty() && !roles.contains(Iec61850PointModel::ValueRole))
            return;
        for (int row = first.row(); row <= last.row(); ++row) {
            const QModelIndex visible = m_pointFilter.mapFromSource(m_points.index(row, 0));
            if (visible.isValid())
                emit pointValueReceived(visible.row());
        }
    });
    m_reportFilter.setSourceModel(&m_reports);
    const auto updateControlContext = [this] {
        ++m_controlContextRevision;
        emit controlContextChanged();
    };
    connect(&m_points, &QAbstractItemModel::modelReset, this, updateControlContext);
    connect(&m_pointFilter, &QAbstractItemModel::rowsInserted, this, updateControlContext);
    connect(&m_pointFilter, &QAbstractItemModel::rowsRemoved, this, updateControlContext);
    connect(&m_pointFilter, &QAbstractItemModel::layoutChanged, this, updateControlContext);
    connect(this, &Iec61850ClientController::filterChanged, this, updateControlContext);
    connect(this, &Iec61850ClientController::filterChanged, this, [this] { m_refreshOffset = 0; });
    connect(this, &Iec61850ClientController::selectionChanged, this, updateControlContext);
    connect(this, &Iec61850ClientController::selectionChanged,
            this, &Iec61850ClientController::accessPointOptionsChanged);
    connect(&m_client, &Iec61850Client::stateChanged, this, updateControlContext);
    m_pointFilter.setCategory(m_category);
    m_log.setProtocolDisplayName(tr("IEC 61850 客户端通信"));
    m_client.setDisconnectOnRequestTimeout(true);
    m_refreshTimer.setInterval(1000);
    m_controlSelectionTimer.setSingleShot(true);
    connect(&m_controlSelectionTimer, &QTimer::timeout, this, [this] {
        const auto now = QDateTime::currentDateTime();
        for (auto it = m_selectedControls.begin(); it != m_selectedControls.end();) {
            if (it->expiresAt <= now)
                it = m_selectedControls.erase(it);
            else
                ++it;
        }
        if (!m_selectedControls.isEmpty()) {
            const qint64 remaining = now.msecsTo(m_selectedControls.cbegin()->expiresAt);
            m_controlSelectionTimer.start(int(qBound(qint64(1), remaining, qint64(10000))));
        }
        emit stateChanged();
    });
    // 报告按窗口聚合，避免高频报告逐条挤占事件列表。
    m_reportFlushTimer.setInterval(1000);
    connect(&m_reportFlushTimer, &QTimer::timeout,
            this, &Iec61850ClientController::flushReportWindows);

    // 用户配置经统一 Settings Service 读写；端口与本地网卡沿用上次成功选择。
    // 客户端此前不持久化任何设置，因此没有需要迁移的旧分组。
    const QVariantMap settings = SettingsService::readVersionedGroup(
        QString::fromLatin1(settingsGroup), settingsSchemaVersion);
    m_lastAddress = settings.value(QStringLiteral("address")).toString().trimmed();
    // 地址输入框的初始值来自上次成功连接；加载模型或切换 IED 后由 SCL 地址覆盖。
    m_addressText = m_lastAddress;
    bool portOk = false;
    const int savedPort = settings.value(QStringLiteral("port")).toString().toInt(&portOk);
    if (portOk && savedPort >= 1 && savedPort <= 65535)
        m_portText = QString::number(savedPort);
    m_localAddress = settings.value(QStringLiteral("localAddress")).toString().trimmed();
    // 自动刷新开关随配置恢复；刷新定时器仍只在关联成功后启动。
    m_autoRefresh = settings.value(QStringLiteral("autoRefresh"), false).toBool();
    refreshLocalAddressOptions();

    connect(&m_loadWatcher, &QFutureWatcher<LoadResult>::finished, this, [this] {
        clearBusyFlag(BusyLoading);
        applyLoadResult(m_loadWatcher.result());
        emit loadingChanged();
        emit stateChanged();
    });
    connect(&m_refreshTimer, &QTimer::timeout, this, [this] {
        if (!connected() || busy())
            return;
        if (m_autoRefresh && !m_autoRefreshSuspended) {
            readVisiblePointsInternal(true);
        } else if (m_lastReceivedAt.msecsTo(QDateTime::currentDateTimeUtc()) >= 10000) {
            // 只探测遥信/遥测点：遥控与遥调对象不保证支持 Read，用它们探测会把正常空闲
            // 误判成断链。没有可读点时按文档只依赖 TCP/关联超时。
            const auto *point = m_points.row(m_points.firstProbeRow());
            if (!point)
                return;
            const int separator = point->reference.indexOf(QLatin1Char('/'));
            if (separator <= 0)
                return;
            m_activeCorrelationId = nextCorrelationId(QStringLiteral("HEALTH"));
            queueRead(point->domain, point->reference.mid(separator + 1));
            startNextRead();
        }
    });
    connect(&m_client, &Iec61850Client::stateChanged, this,
            [this](Iec61850Client::State state) {
        if (state == Iec61850Client::Associated) {
            m_wasAssociated = true;
            m_errorText.clear();
            setStatus(tr("MMS 关联成功，正在浏览远端模型…"));
            appendEvent(QStringLiteral("association"), tr("关联"), m_statusText,
                        QStringLiteral("info"), {}, m_associationCorrelationId);
            startOnlineDiscovery();
        } else if (state == Iec61850Client::Disconnected) {
            flushReportWindows();
            if (m_reportOperationsActive) {
                const QString reason = tr("连接断开，报告操作未完成");
                m_reports.setFailure(m_activeReportOperation.domain,
                                     m_activeReportOperation.reference, reason);
                for (const auto &operation : std::as_const(m_reportOperations))
                    m_reports.setFailure(operation.domain, operation.reference, reason);
            }
            m_reportOperations.clear();
            m_reportOperationsActive = false;
            m_reportRestoreInitialRead = false;
            m_modelMatchesRemote = false;
            clearBusyFlag(BusyDiscovering);
            m_onlineDiscoveryComplete = false;
            clearBusyFlag(BusyCommandPending);
            m_activeCorrelationId.clear();
            m_pendingDomains.clear();
            clearReadQueue();
            clearControlState();
            m_reports.clearEnabled();
            m_points.markAllStale();
            m_refreshTimer.stop();
            // 文案按关联结果判定，不按状态文本反推。
            setStatus(m_wasAssociated ? tr("连接已断开，保留最后一次模型快照")
                                      : tr("连接未建立，请检查地址、端口和网络"));
            m_wasAssociated = false;
        }
        emit stateChanged();
    });
    connect(&m_client, &Iec61850Client::errorOccurred, this,
            [this](const PowerComm::Error &error) { setError(error); });
    connect(&m_client, &Iec61850Client::responseFramesReceived, this,
            [this](const QVector<QByteArray> &frames) {
        for (const auto &frame : frames)
            m_log.attachCorrelationToLastFrame(m_activeCorrelationId, frame,
                QStringLiteral("IEC61850"),
                currentIedName().isEmpty() ? m_connectedAddress : currentIedName(),
                QString::number(m_logSession));
    });
    connect(&m_client, &Iec61850Client::eventOccurred, this,
             [this](const QString &event) {
        // Core 的协议文本事件不含级别：产品层不按文本反推级别
        // （见 docs/internationalization.md）。真正的错误由各操作结果携带的
        // PowerComm::Error 经 setError() 记为 error 级别。
        appendEvent(QStringLiteral("protocol"), tr("协议"), event);
    });
    connect(&m_client, &Iec61850Client::nameListReceived, this,
            [this](const QString &domain, const QStringList &names,
                   const PowerComm::Error &error) {
        if (error) {
            clearBusyFlag(BusyDiscovering);
            setError(error);
            // 失败的浏览不再持有编号，避免后续报文被归入已经结束的操作。
            m_activeCorrelationId.clear();
            emit stateChanged();
            return;
        }
        if (domain.isEmpty()) {
            m_pendingDomains = names;
            if (m_pendingDomains.isEmpty()) {
                clearBusyFlag(BusyDiscovering);
                setError(tr("远端没有返回可浏览的逻辑设备"));
                emit stateChanged();
                return;
            }
        } else {
            appendDiscoveredPoints(domain, names);
        }
        requestNextDomain();
    });
    // 普通读取与带品质读取共用一套结果处理：差别只在是否携带装置 q/t。
    const auto applyReadResult =
        [this](const QString &domain, const QString &item, const QVariant &value,
               const std::optional<PowerComm::Iec61850::Quality> &deviceQuality,
               const std::optional<PowerComm::Iec61850::UtcTime> &deviceTime,
               const PowerComm::Error &error) {
        const QString reference = domain + QLatin1Char('/') + item;
        const bool batching = m_readBatchTotal > 0;
        if (reference == m_writeReadbackReference) {
            bool numericValue = false;
            const double actual = value.toDouble(&numericValue);
            const int actualType = value.metaType().id();
            const bool expectedBoolean = m_writeReadbackExpected.metaType().id() == QMetaType::Bool;
            const bool compatibleType = expectedBoolean ? actualType == QMetaType::Bool
                : actualType == QMetaType::Int || actualType == QMetaType::UInt
                    || actualType == QMetaType::LongLong || actualType == QMetaType::ULongLong
                    || actualType == QMetaType::Float || actualType == QMetaType::Double;
            const bool matches = numericValue && compatibleType
                && actual == m_writeReadbackExpected.toDouble();
            if (error) {
                m_writeReadbackResult = tr("写入 %1 已受理，但回读失败：%2")
                    .arg(reference, error.message);
            } else if (matches) {
                m_writeReadbackResult = tr("写入 %1 已受理，回读一致：%2")
                    .arg(reference, Iec61850PointModel::valueText(value));
            } else {
                m_writeReadbackResult = tr("写入 %1 已受理，回读不一致：设定 %2，回读 %3")
                    .arg(reference, Iec61850PointModel::valueText(m_writeReadbackExpected),
                         Iec61850PointModel::valueText(value));
            }
            appendEvent(QStringLiteral("write"), tr("写入"), m_writeReadbackResult,
                        error || !matches
                            ? QStringLiteral("warning") : QStringLiteral("info"),
                        {}, m_activeCorrelationId);
        }
        if (error) {
            m_points.setReadFailed(m_accessPointFilter, domain, reference);
            if (batching)
                ++m_readBatchFailed;
            ++m_readRunFailed;
            // 单点读取失败必须反映到结束语；批量读取只用它汇总，避免逐条改写状态栏。
            m_readRunFailureText = tr("读取 %1 失败：%2").arg(reference, error.message);
            // 批量读取只累计失败数，但异常本身仍逐条记录，便于定位具体点。
            appendEvent(QStringLiteral("read"), tr("读取"),
                        m_readRunFailureText,
                        QStringLiteral("error"), errorDetail(error), m_activeCorrelationId);
        } else {
            m_points.setValue(m_accessPointFilter, domain, reference, value,
                              QDateTime::currentDateTimeUtc(), deviceQuality, deviceTime);
            if (!batching) {
                QString summary = tr("读取 %1 = %2").arg(reference,
                                    Iec61850PointModel::valueText(value));
                if (deviceQuality)
                    summary += tr(" · 品质 %1")
                        .arg(Iec61850PointModel::deviceQualityText(deviceQuality));
                if (deviceTime)
                    summary += tr(" · 时标 %1")
                        .arg(Iec61850PointModel::deviceTimeText(deviceTime));
                appendEvent(QStringLiteral("read"), tr("读取"), summary,
                            QStringLiteral("info"), {}, m_activeCorrelationId);
            }
        }
        emit pointsChanged();
        m_activeReadReference.clear();
        startNextRead();
    };
    connect(&m_client, &Iec61850Client::valueRead, this,
            [applyReadResult](const QString &domain, const QString &item,
                              const QVariant &value, const PowerComm::Error &error) {
        applyReadResult(domain, item, value, std::nullopt, std::nullopt, error);
    });
    connect(&m_client, &Iec61850Client::valueReadWithQuality, this,
            [applyReadResult](const QString &domain, const QString &item,
                              const QVariant &value,
                              const PowerComm::Iec61850::ValueMetadata &metadata,
                              const PowerComm::Error &error) {
        const std::optional<PowerComm::Iec61850::Quality> quality =
            metadata.hasQuality ? std::optional<PowerComm::Iec61850::Quality>(metadata.quality)
                                : std::nullopt;
        const std::optional<PowerComm::Iec61850::UtcTime> time =
            metadata.hasTimestamp ? std::optional<PowerComm::Iec61850::UtcTime>(metadata.utcTime)
                                  : std::nullopt;
        applyReadResult(domain, item, value, quality, time, error);
    });
    connect(&m_client, &Iec61850Client::writeFinished, this,
            [this](const QString &domain, const QString &item,
                   const PowerComm::Error &error) {
        clearBusyFlag(BusyCommandPending);
        if (error) {
            setError(error, tr("写入 %1/%2 失败：%3").arg(domain, item, error.message));
            m_writeReadbackReference.clear();
            m_writeReadbackExpected.clear();
            m_writeReadbackResult.clear();
            // 写入流程结束即释放编号，避免后续报文继续挂在已结束的操作上。
            m_activeCorrelationId.clear();
        } else {
            m_errorText.clear();
            setStatus(tr("写入 %1/%2 已受理，正在回读确认").arg(domain, item));
            queueRead(domain, item);
            startNextRead();
        }
        emit stateChanged();
    });
    connect(&m_client, &Iec61850Client::controlFinished, this,
             [this](const QString &domain, const QString &object,
                    Iec61850Client::ControlAction action, const PowerComm::Error &error) {
        const QString key = domain + QLatin1Char('/') + object;
        if (error) {
            if (action == Iec61850Client::ControlAction::Select)
                m_selectedControls.remove(key);
            clearBusyFlag(BusyCommandPending);
            m_pendingControl = {};
            setError(error, action == Iec61850Client::ControlAction::Cancel
                ? tr("取消 %1/%2 失败：%3；选择有效期内可重试，或等待超时")
                      .arg(domain, object, error.message)
                : tr("控制 %1/%2 失败：%3").arg(domain, object, error.message));
            m_activeCorrelationId.clear();
        } else if (action == Iec61850Client::ControlAction::Select) {
            m_errorText.clear();
            m_selectedControls.insert(key, {m_pendingControl.command,
                                           m_pendingControl.selectMode,
                                           QDateTime::currentDateTime().addSecs(10)});
            m_controlSelectionTimer.start(10000);
            if (m_pendingControl.operateAfterSelect) {
                const auto command = m_pendingControl.command;
                const auto selectMode = m_pendingControl.selectMode;
                m_pendingControl.operateAfterSelect = false;
                if (!m_client.controlExact(domain, object,
                                      Iec61850Client::ControlAction::Operate,
                                      command, selectMode)) {
                    clearBusyFlag(BusyCommandPending);
                    m_pendingControl = {};
                    setError(tr("Select 成功，但无法提交 Operate 请求"));
                } else {
                    setStatus(tr("Select 成功，正在执行 %1/%2…").arg(domain, object));
                }
            } else {
                clearBusyFlag(BusyCommandPending);
                m_pendingControl = {};
                setStatus(tr("已选择 %1/%2，请在 10 秒内执行").arg(domain, object));
                // 仅选择流程结束；随后的 Operate 会使用自己的编号。
                m_activeCorrelationId.clear();
            }
        } else if (action == Iec61850Client::ControlAction::Cancel) {
            m_errorText.clear();
            clearBusyFlag(BusyCommandPending);
            m_pendingControl = {};
            m_selectedControls.remove(key);
            if (m_selectedControls.isEmpty())
                m_controlSelectionTimer.stop();
            setStatus(tr("已取消对 %1/%2 的选择").arg(domain, object));
            appendEvent(QStringLiteral("control"), tr("控制"), m_statusText,
                        QStringLiteral("info"), {}, m_activeCorrelationId);
            m_activeCorrelationId.clear();
        } else {
            m_errorText.clear();
            if (action == Iec61850Client::ControlAction::Operate)
                m_selectedControls.remove(key);
            if (m_selectedControls.isEmpty())
                m_controlSelectionTimer.stop();
            clearBusyFlag(BusyCommandPending);
            m_pendingControl = {};
            setStatus(tr("控制 %1/%2 已由设备受理").arg(domain, object));
            appendEvent(QStringLiteral("control"), tr("控制"), m_statusText,
                        QStringLiteral("info"), {}, m_activeCorrelationId);
            m_activeCorrelationId.clear();
            // 受理不等于已动作：同一数据对象的 stVal 是最直接的结果反馈，主动读一次。
            requestControlStatusRead(domain, object);
        }
        emit stateChanged();
    });
    connect(&m_client, &Iec61850Client::reportControlFinished, this,
            [this](const QString &domain, const QString &reference,
                   Iec61850Client::ReportControlAction action,
                   const PowerComm::Error &error) {
        if (m_reportOperationsActive
            && action != Iec61850Client::ReportControlAction::GeneralInterrogation) {
            if (error) {
                ++m_reportOperationsFailed;
                const QString reason = error.message.isEmpty() ? tr("请求失败") : error.message;
                m_reports.setFailure(domain, reference, reason);
                setError(error, tr("报告控制 %1/%2 失败：%3").arg(domain, reference, reason));
            } else {
                ++m_reportOperationsSucceeded;
                const bool enabled = action == Iec61850Client::ReportControlAction::Enable;
                m_reports.setEnabled(domain, reference, enabled);
                if (enabled)
                    disableAutoRefreshForReport();
                const QString key = domain + QLatin1Char('/') + reference;
                if (enabled && m_autoRestoreReports && !m_savedReportReferences.contains(key))
                    m_savedReportReferences.append(key);
                if (!enabled)
                    m_savedReportReferences.removeAll(key);
                persistReportPreferences();
                appendEvent(QStringLiteral("report"), tr("报告"),
                            tr("报告订阅状态已更新：%1").arg(key),
                            QStringLiteral("info"), {}, m_activeCorrelationId);
            }
            m_activeCorrelationId.clear();
            emit reportsChanged();
            startNextReportOperation();
            return;
        }
        clearBusyFlag(BusyCommandPending);
        if (error) {
            setError(error, tr("报告控制 %1/%2 失败：%3").arg(domain, reference, error.message));
        } else {
            m_errorText.clear();
            if (action == Iec61850Client::ReportControlAction::Enable
                || action == Iec61850Client::ReportControlAction::Disable) {
                m_reports.setEnabled(domain, reference,
                                     action == Iec61850Client::ReportControlAction::Enable);
            }
            setStatus(action == Iec61850Client::ReportControlAction::GeneralInterrogation
                ? tr("已触发 %1 的完整性扫描").arg(reference)
                : tr("报告订阅状态已更新：%1").arg(reference));
            appendEvent(QStringLiteral("report"), tr("报告"), m_statusText,
                        QStringLiteral("info"), {}, m_activeCorrelationId);
            emit reportsChanged();
        }
        // 报告控制流程结束即释放编号：随后到达的报告由报告窗口自己的编号接管，
        // 报告事件与报告报文因此能互相定位（编号不再长期挂在一个已结束的操作上）。
        m_activeCorrelationId.clear();
        emit stateChanged();
    });
    connect(&m_client, &Iec61850Client::reportReceived, this,
            [this](const QString &dataset,
                   const QVector<PowerComm::Iec61850::ReportItem> &items,
                   const PowerComm::Iec61850::ReportMetadata &metadata) {
        const QDateTime receivedAt = QDateTime::currentDateTimeUtc();
        QVector<Iec61850ReportEntryRow> entries;
        entries.reserve(items.size());
        for (const auto &item : items) {
            Iec61850ReportEntryRow entry;
            entry.receivedAt = receivedAt;
            if (metadata.hasEntryTime)
                entry.deviceTime = metadata.entryTime;
            entry.reference = item.ref.isEmpty() ? tr("（未提供成员引用）") : item.ref;
            entry.reasonCode = item.reasonForInclusion;
            entry.hasSequenceNumber = metadata.hasSequenceNumber;
            entry.sequenceNumber = metadata.sequenceNumber;
            entry.bufferOverflow = metadata.hasBufferOverflow && metadata.bufferOverflow;
            const int separator = item.ref.indexOf(QLatin1Char('/'));
            QString unmappedReason;
            if (!item.ok)
                unmappedReason = tr("成员值解码失败");
            else if (item.ref.isEmpty())
                unmappedReason = tr("报告未提供成员引用");
            else if (separator <= 0 || separator == item.ref.size() - 1)
                unmappedReason = tr("成员引用格式无效");
            if (!unmappedReason.isEmpty()) {
                entry.value = item.ok
                    ? tr("%1（未落地：%2）")
                          .arg(Iec61850PointModel::valueText(item.value), unmappedReason)
                    : tr("未落地：%1").arg(unmappedReason);
                const QString identity = item.ref.isEmpty()
                    ? tr("数据集 %1 的匿名成员").arg(dataset) : item.ref;
                noteUnmappedReportMember(identity, unmappedReason);
            } else {
                // 结构化成员需要按 SCL 顺序拆分；q/t 成员归并到所属数据对象。
                applyReportMember(item.ref.left(separator), item.ref.mid(separator + 1), item,
                                  receivedAt, &entry.value, &entry.deviceTime);
            }
            entries.append(std::move(entry));
        }
        if (!entries.isEmpty()) {
            m_reportEntries.append(entries);
            emit reportsChanged();
        }
        m_reports.markUpdated(metadata.reportId, receivedAt);
        // 报告按 reportId 聚合到刷新窗口：高频报告不应逐条挤占事件列表。
        const QString windowKey = metadata.reportId.isEmpty() ? dataset : metadata.reportId;
        ReportWindow &window = m_reportWindows[windowKey];
        if (window.reports == 0) {
            window.dataset = dataset;
            window.correlationId = nextCorrelationId(QStringLiteral("REPORT"));
        }
        for (const auto &frame : metadata.rawFrames)
            m_log.attachCorrelationToLastFrame(window.correlationId, frame,
                QStringLiteral("IEC61850"),
                currentIedName().isEmpty() ? m_connectedAddress : currentIedName(),
                QString::number(m_logSession));
        ++window.reports;
        window.items += quint64(items.size());
        if (metadata.hasSequenceNumber)
            window.lastSequenceNumber = metadata.sequenceNumber;
        window.bufferOverflow = window.bufferOverflow
            || (metadata.hasBufferOverflow && metadata.bufferOverflow);
        if (!m_reportFlushTimer.isActive())
            m_reportFlushTimer.start();
        emit pointsChanged();
        emit reportsChanged();
    });
    connect(&m_client, &Iec61850Client::frameSent, this,
            [this](const QByteArray &raw) { appendFrame(raw, true); });
    connect(&m_client, &Iec61850Client::frameReceived, this,
            [this](const QByteArray &raw) {
        m_lastReceivedAt = QDateTime::currentDateTimeUtc();
        appendFrame(raw, false);
    });
}

Iec61850ClientController::~Iec61850ClientController()
{
    m_loadWatcher.cancel();
    m_client.disconnect();
}

bool Iec61850ClientController::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == QCoreApplication::instance() && event->type() == QEvent::LanguageChange) {
        m_points.refreshTranslations();
        m_reports.refreshTranslations();
        emit accessPointOptionsChanged();
        emit stateChanged();
        emit modelChanged();
    }
    return QObject::eventFilter(watched, event);
}

bool Iec61850ClientController::connected() const
{
    return m_client.state() == Iec61850Client::Associated;
}

bool Iec61850ClientController::connecting() const
{
    return m_client.state() == Iec61850Client::Connecting;
}

bool Iec61850ClientController::busy() const
{
    return connecting() || m_busyFlags != 0
        || !m_activeReadReference.isEmpty() || !m_readQueue.isEmpty();
}

QString Iec61850ClientController::stateText() const
{
    if (connected())
        return tr("已连接");
    if (connecting())
        return tr("正在连接");
    return tr("未连接");
}

QString Iec61850ClientController::fileName() const
{
    return QFileInfo(m_filePath).fileName();
}

QString Iec61850ClientController::currentIedName() const
{
    const auto *row = m_ieds.row(m_selectedIed);
    return row ? row->name : QString();
}

QString Iec61850ClientController::currentIedAddress() const
{
    return m_addressText;
}

void Iec61850ClientController::setAddressText(const QString &text)
{
    if (m_addressText == text)
        return;
    m_addressText = text;
    emit addressTextChanged();
}

void Iec61850ClientController::setPortText(const QString &text)
{
    if (m_portText == text)
        return;
    m_portText = text;
    emit configurationChanged();
}

void Iec61850ClientController::setLocalAddressIndex(int index)
{
    if (index < 0 || index >= m_localAddressOptions.size())
        return;
    // 0 为“自动选择出口网卡”，其余项直接使用列表中的地址。
    const QString address = index == 0 ? QString() : m_localAddressOptions.at(index);
    if (address == m_localAddress)
        return;
    m_localAddress = address;
    emit localAddressSelectionChanged();
    // 与连接时保持一致：本地网卡选择同样属于连接配置。
    persistConfiguration();
}

void Iec61850ClientController::syncAddressTextFromSelection()
{
    // 优先级与旧实现一致：SCL 地址 → 最近一次连接地址 → 上次配置地址。
    QString address = m_iedAddresses.value(currentIedName());
    if (address.isEmpty())
        address = m_connectedAddress;
    if (address.isEmpty())
        address = m_lastAddress;
    if (address == m_addressText)
        return;
    m_addressText = address;
    emit addressTextChanged();
}

QStringList Iec61850ClientController::accessPointOptions() const
{
    const auto options = m_iedAccessPoints.value(currentIedName());
    QStringList result;
    result.reserve(options.size());
    for (const auto &option : options) {
        result.append(option.networkLeg.isEmpty()
            ? QStringLiteral("%1 · %2").arg(option.accessPoint, option.address)
            : tr("%1 · %2（%3 网）")
                  .arg(option.accessPoint, option.address, option.networkLeg));
    }
    return result;
}

void Iec61850ClientController::setAccessPointIndex(int index)
{
    const auto options = m_iedAccessPoints.value(currentIedName());
    if (options.isEmpty())
        return;
    if (connected() || connecting()) {
        setStatus(tr("请先断开连接再切换访问点"));
        return;
    }
    const int bounded = qBound(0, index, options.size() - 1);
    if (m_accessPointIndex == bounded && !m_accessPointFilter.isEmpty())
        return;
    updateAccessPointSelection(bounded);
    if (!currentIedName().isEmpty())
        m_iedAddresses.insert(currentIedName(), options.at(bounded).address);
    syncAddressTextFromSelection();
    m_treeRowsDirty = true;
    if (hasModel()) {
        rebuildPoints();
        rebuildReports();
    }
    setStatus(tr("已选择 %1 · %2")
                  .arg(options.at(bounded).accessPoint, options.at(bounded).address));
    emit selectionChanged();
}

void Iec61850ClientController::updateAccessPointSelection(int index)
{
    const auto options = m_iedAccessPoints.value(currentIedName());
    if (options.isEmpty()) {
        m_accessPointIndex = 0;
        m_accessPointFilter.clear();
        return;
    }
    const int bounded = qBound(0, index, options.size() - 1);
    m_accessPointIndex = bounded;
    m_accessPointFilter = options.at(bounded).accessPoint;
}

QString Iec61850ClientController::accessPointAddress(const QString &iedName, int index) const
{
    const auto options = m_iedAccessPoints.value(iedName);
    if (options.isEmpty() || index < 0 || index >= options.size())
        return {};
    return options.at(index).address;
}

int Iec61850ClientController::localAddressIndex() const
{
    if (m_localAddress.isEmpty())
        return 0; // 0 为“自动选择出口网卡”
    const int index = m_localAddressOptions.indexOf(m_localAddress);
    return index > 0 ? index : 0;
}

void Iec61850ClientController::refreshLocalAddressOptions()
{
    QStringList options;
    options.append(QString::fromUtf8(QT_TR_NOOP("自动选择出口网卡")));
    for (const QNetworkInterface &networkInterface : QNetworkInterface::allInterfaces()) {
        if (!networkInterface.flags().testFlag(QNetworkInterface::IsUp)
            || networkInterface.flags().testFlag(QNetworkInterface::IsLoopBack)) {
            continue;
        }
        for (const QNetworkAddressEntry &entry : networkInterface.addressEntries()) {
            if (entry.ip().protocol() != QAbstractSocket::IPv4Protocol)
                continue;
            const QString address = entry.ip().toString();
            if (!options.contains(address))
                options.append(address);
        }
    }
    if (options == m_localAddressOptions)
        return;
    m_localAddressOptions = std::move(options);
    emit localAddressOptionsChanged();
    // 列表重建后下标可能变化（原地址消失时回落到“自动”），页面据此重新同步选择。
    emit localAddressSelectionChanged();
}

void Iec61850ClientController::persistConfiguration()
{
    if (!SettingsService::writeVersionedGroup(
            QString::fromLatin1(settingsGroup), settingsSchemaVersion,
            {{QStringLiteral("address"), m_lastAddress},
             {QStringLiteral("port"), m_portText},
             {QStringLiteral("localAddress"), m_localAddress},
             {QStringLiteral("autoRefresh"), m_autoRefresh}})) {
        setError(tr("配置保存失败，请检查当前用户的配置写入权限。"));
    }
    emit configurationChanged();
}

QVariantList Iec61850ClientController::iedTreeRows() const
{
    if (m_treeRowsDirty)
        rebuildTreeRows();
    return m_iedTreeRows;
}

QVariantList Iec61850ClientController::modelTreeRows() const
{
    if (m_treeRowsDirty)
        rebuildTreeRows();
    return m_modelTreeRows;
}

void Iec61850ClientController::rebuildTreeRows() const
{
    m_treeRowsDirty = false;
    m_iedTreeRows.clear();
    m_iedTreeRows.append(QVariantMap{{QStringLiteral("depth"), 0},
                                     {QStringLiteral("label"), tr("MMS 远端设备")},
                                     {QStringLiteral("expanded"), true},
                                     {QStringLiteral("icon"), QStringLiteral("computer")}});
    for (int index = 0; index < m_ieds.rowCount(); ++index) {
        const auto *row = m_ieds.row(index);
        if (!row)
            continue;
        QString label = row->name;
        const QString address = m_iedAddresses.value(row->name);
        if (!address.isEmpty())
            label += QStringLiteral("  ·  ") + address;
        m_iedTreeRows.append(QVariantMap{{QStringLiteral("depth"), 1},
                                         {QStringLiteral("label"), label},
                                         {QStringLiteral("expanded"), false},
                                         {QStringLiteral("icon"), QStringLiteral("cube")}});
    }

    m_modelTreeRows.clear();
    if (!currentIedName().isEmpty())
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

QVariantList Iec61850ClientController::categoryCounts() const
{
    QVariantList result;
    for (int category = Iec61850PointRow::TeleSignal;
         category <= Iec61850PointRow::TeleAdjust; ++category) {
        result.append(m_points.categoryCount(category));
    }
    return result;
}

QStringList Iec61850ClientController::visiblePointOptions() const
{
    QStringList result;
    result.reserve(m_pointFilter.rowCount());
    for (int row = 0; row < m_pointFilter.rowCount(); ++row) {
        const auto *point = visiblePoint(row);
        if (point)
            result.append(point->displayReference + QStringLiteral(" · ") + point->name);
    }
    return result;
}

void Iec61850ClientController::setCategory(int category)
{
    if (category < Iec61850PointRow::TeleSignal || category > Iec61850PointRow::TeleAdjust
        || m_category == category) {
        return;
    }
    m_category = category;
    m_pointFilter.setColumnFiltersEnabled(category < Iec61850PointRow::TeleControl);
    m_pointFilter.setCategory(category);
    emit filterChanged();
}

void Iec61850ClientController::setAutoRefresh(bool enabled)
{
    if (m_autoRefresh == enabled)
        return;
    m_autoRefresh = enabled;
    if (connected() && m_onlineDiscoveryComplete)
        m_refreshTimer.start();
    else
        m_refreshTimer.stop();
    persistConfiguration();
    emit autoRefreshChanged();
}

void Iec61850ClientController::setAutoRefreshSuspended(bool suspended)
{
    if (m_autoRefreshSuspended == suspended)
        return;
    m_autoRefreshSuspended = suspended;
    if (suspended && m_automaticRead) {
        // Core 同一时刻只有一个在途请求：暂停刷新时只丢弃尚未提交的排队读取，
        // 在途请求仍等回调结束，既不改写用户保存的开关，也让控制类操作尽快可用。
        if (!m_readQueue.isEmpty()) {
            m_cancelledAutomaticReads = m_readQueue.size();
            m_readQueue.clear();
        }
    }
    emit autoRefreshSuspendedChanged();
    emit stateChanged();
}

void Iec61850ClientController::openModel(const QUrl &fileUrl)
{
    if (m_modelReplacementAllowed && !m_modelReplacementAllowed()) {
        setError(tr("请先断开所有 IED，再更换工程模型"));
        return;
    }
    if (hasBusyFlag(BusyLoading) || connected() || connecting()) {
        setStatus(tr("请先断开连接再加载工程模型"));
        return;
    }
    if (!fileUrl.isLocalFile()) {
        setError(tr("请选择本地 SCD、ICD 或 CID 文件"));
        return;
    }
    const QString path = QFileInfo(fileUrl.toLocalFile()).absoluteFilePath();
    if (!QStringList{QStringLiteral("scd"), QStringLiteral("icd"),
                     QStringLiteral("cid")}.contains(QFileInfo(path).suffix().toLower())) {
        setError(tr("仅支持 SCD、ICD 和 CID 文件"));
        return;
    }
    setBusyFlag(BusyLoading);
    m_errorText.clear();
    setStatus(tr("正在解析 %1…").arg(QFileInfo(path).fileName()));
    emit loadingChanged();
    emit stateChanged();
    m_loadWatcher.setFuture(QtConcurrent::run([path] {
        LoadResult result;
        result.path = path;
        PowerComm::Data::ScdParser parser;
        const PowerComm::Status status = parser.parse(path);
        if (!status) {
            result.error = status.error().message;
            return result;
        }
        result.model = parser.model();
        result.addresses = parser.getIED();
        if (result.model.ieds.isEmpty())
            result.error = QObject::tr("文件中没有可用的 IED");
        return result;
    }));
}

void Iec61850ClientController::applyLoadResult(LoadResult result)
{
    if (!result.error.isEmpty()) {
        setError(result.error);
        return;
    }
    m_filePath = result.path;
    m_document = std::move(result.model);
    m_engineeringPointCache.clear();
    m_engineeringPointCacheOrder.clear();
    m_onlineVariables.clear();
    m_onlineDiscoveryComplete = false;
    m_modelMatchesRemote = true;
    m_iedAccessPoints.clear();
    m_iedAddresses.clear();
    for (const auto &ied : result.addresses) {
        QVector<IedAccessPoint> options;
        for (const auto &accessPoint : ied.accessPoints) {
            // A 网与 B 网分别作为可选项：一次关联只使用其中一个地址。
            if (!accessPoint.ip.isEmpty())
                options.append({accessPoint.name, accessPoint.ip, QString()});
            if (!accessPoint.ipB.isEmpty())
                options.append({accessPoint.name, accessPoint.ipB, QStringLiteral("B")});
        }
        if (!options.isEmpty())
            m_iedAccessPoints.insert(ied.name, std::move(options));
        m_iedAddresses.insert(ied.name, accessPointAddress(ied.name, 0));
    }
    QVector<Iec61850IedRow> rows;
    rows.reserve(m_document.ieds.size());
    for (const auto &ied : m_document.ieds) {
        rows.append({ied.name, ied.desc.isEmpty() ? ied.type : ied.desc,
                     ied.manufacturer, m_iedAddresses.value(ied.name)});
    }
    m_ieds.setRows(std::move(rows));
    m_selectedIed = m_document.ieds.isEmpty() ? -1 : 0;
    updateAccessPointSelection(0);
    syncAddressTextFromSelection();
    rebuildPoints();
    rebuildReports();
    m_errorText.clear();
    setStatus(tr("已加载 %1 · %2 个 IED").arg(fileName()).arg(iedCount()));
    appendEvent(QStringLiteral("model"), tr("模型"), m_statusText);
    emit modelChanged();
    emit selectionChanged();
    emit messageChanged();
    emit modelLoaded();
}

void Iec61850ClientController::copyEngineeringModelFrom(
    const Iec61850ClientController &source, int selectedIed)
{
    m_filePath = source.m_filePath;
    m_document = source.m_document;
    m_engineeringPointCache.clear();
    m_engineeringPointCacheOrder.clear();
    m_iedAccessPoints = source.m_iedAccessPoints;
    m_iedAddresses = source.m_iedAddresses;
    QVector<Iec61850IedRow> rows;
    rows.reserve(source.m_ieds.rowCount());
    for (int i = 0; i < source.m_ieds.rowCount(); ++i)
        rows.append(*source.m_ieds.row(i));
    m_ieds.setRows(std::move(rows));
    m_selectedIed = selectedIed;
    m_modelMatchesRemote = true;
    updateAccessPointSelection(0);
    syncAddressTextFromSelection();
    if (m_iedAddresses.value(currentIedName()).isEmpty())
        setAddressText({});
    rebuildPoints();
    rebuildReports();
    emit modelChanged();
    emit selectionChanged();
}

bool Iec61850ClientController::hasPendingControlOperation() const
{
    return hasBusyFlag(BusyCommandPending) || hasSelectedControl();
}

bool Iec61850ClientController::selectIed(int visibleRow)
{
    if (connected() || connecting()) {
        setStatus(tr("请先断开当前 IED 再切换"));
        return false;
    }
    const QModelIndex proxyIndex = m_iedFilter.index(visibleRow, 0);
    if (!proxyIndex.isValid())
        return false;
    const int sourceRow = m_iedFilter.mapToSource(proxyIndex).row();
    if (!m_ieds.row(sourceRow))
        return false;
    m_selectedIed = sourceRow;
    updateAccessPointSelection(0);
    syncAddressTextFromSelection();
    if (hasModel())
        rebuildPoints();
    rebuildReports();
    setStatus(tr("已选择 %1，四遥数据已切换").arg(currentIedName()));
    emit selectionChanged();
    return true;
}

void Iec61850ClientController::setIedSearchText(const QString &text)
{
    // 过滤由 IED 代理模型自行失效，模型内容没有变化，不需要广播 modelChanged。
    m_iedFilter.setSearchText(text);
}

void Iec61850ClientController::setPointSearchText(const QString &text)
{
    m_pointFilter.setSearchText(text);
    emit filterChanged();
}

void Iec61850ClientController::setPointColumnFilter(int column, const QString &text)
{
    int filterColumn = -1;
    switch (column) {
    case 0: filterColumn = Iec61850PointFilterModel::NameColumn; break;
    case 1: filterColumn = Iec61850PointFilterModel::ReferenceColumn; break;
    case 2: filterColumn = Iec61850PointFilterModel::FcColumn; break;
    case 3: filterColumn = Iec61850PointFilterModel::CdcColumn; break;
    case 4: filterColumn = Iec61850PointFilterModel::ValueColumn; break;
    case 5: filterColumn = Iec61850PointFilterModel::DeviceQualityColumn; break;
    case 6: filterColumn = Iec61850PointFilterModel::DeviceTimeColumn; break;
    case 7: filterColumn = Iec61850PointFilterModel::QualityColumn; break;
    case 8: filterColumn = Iec61850PointFilterModel::TimeColumn; break;
    default: return;
    }
    if (m_pointFilter.setColumnFilter(filterColumn, text))
        emit filterChanged();
}

int Iec61850ClientController::categoryCount(int category) const
{
    return m_points.categoryCount(category);
}

bool Iec61850ClientController::connectToIed(const QString &address, const QString &port,
                                            const QString &localAddress)
{
    if (loading() || connected() || connecting())
        return false;
    if (m_connectionAllowed && !m_connectionAllowed()) {
        setError(tr("最多同时连接 10 个 IED，或请等待工程模型加载完成"));
        return false;
    }
    QHostAddress parsedAddress;
    bool portOk = false;
    const int parsedPort = port.toInt(&portOk);
    if (!parsedAddress.setAddress(address.trimmed())) {
        setError(tr("请输入有效的 IED IP 地址"));
        return false;
    }
    if (!portOk || parsedPort < 1 || parsedPort > 65535) {
        setError(tr("端口必须在 1 到 65535 之间"));
        return false;
    }
    if (!m_client.setLocalAddress(localAddress.trimmed())) {
        setError(tr("本地绑定地址无效或不属于本机网卡"));
        return false;
    }
    // 在线浏览（未加载工程模型）时 IED 身份来自上一次连接：新连接必须从空白身份开始，
    // 否则连到另一台设备后 IED 名称与服务地址仍是上一台的。
    if (!hasModel() && m_ieds.rowCount() > 0) {
        m_ieds.setRows({});
        m_selectedIed = -1;
        m_iedAddresses.clear();
        m_iedAccessPoints.clear();
        m_accessPointIndex = 0;
        m_accessPointFilter.clear();
        m_points.setRows({});
        m_treeRowsDirty = true;
        rebuildReportResolver();
        emit modelChanged();
        emit selectionChanged();
    }
    // 报告条目属于一次关联：新连接开始前清空，避免上一台的 SOE 与本台混在一起。
    m_reportEntries.clear();
    emit reportsChanged();
    m_connectedAddress = parsedAddress.toString();
    m_connectedPort = parsedPort;
    loadReportPreferences();
    m_errorText.clear();
    m_lastAddress = m_connectedAddress;
    // 地址与端口回填规范化后的值，避免输入框里残留 " 0102 " 之类的写法。
    setAddressText(m_connectedAddress);
    setPortText(QString::number(parsedPort));
    m_localAddress = localAddress.trimmed();
    persistConfiguration();
    // 每次连接尝试构成一个通信日志会话；关联编号把建链事件与 AARQ/COTP 报文关联起来。
    ++m_logSession;
    m_associationCorrelationId = nextCorrelationId(QStringLiteral("ASSOC"));
    m_activeCorrelationId = m_associationCorrelationId;
    setStatus(tr("正在连接 %1:%2…").arg(m_connectedAddress).arg(m_connectedPort));
    appendEvent(QStringLiteral("association"), tr("关联"), m_statusText,
                QStringLiteral("info"), {}, m_associationCorrelationId);
    m_client.connectTo(m_connectedAddress, m_connectedPort);
    emit stateChanged();
    emit selectionChanged();
    return true;
}

void Iec61850ClientController::disconnectFromIed()
{
    // 关联成功过才存在“最后一次快照”；取消连接、从未连上时不能这样宣称。
    const bool wasAssociated = connected();
    m_client.disconnect();
    if (wasAssociated) {
        setStatus(tr("连接已断开，保留最后一次模型快照"));
        appendEvent(QStringLiteral("association"), tr("关联"), m_statusText,
                    QStringLiteral("info"), {}, m_associationCorrelationId);
    }
    emit stateChanged();
}

void Iec61850ClientController::rebuildPoints()
{
    QVector<Iec61850PointRow> rows;
    const auto cacheKey = qMakePair(m_selectedIed, m_accessPointFilter);
    const auto cached = m_engineeringPointCache.constFind(cacheKey);
    if (cached != m_engineeringPointCache.cend()) {
        rows = *cached;
        m_engineeringPointCacheOrder.removeAll(cacheKey);
        m_engineeringPointCacheOrder.append(cacheKey);
    } else {
        // 同一 IED 的多个 AccessPoint 可以复用同一个 LDevice（无 ldName 时域名相同）。
        // 这类点在一次 MMS 关联中无法区分，只保留一条，避免出现同引用重复且只有首行更新的点。
        QSet<QString> seenReferences;
        if (m_selectedIed >= 0 && m_selectedIed < m_document.ieds.size()) {
            const SclIedModel &ied = m_document.ieds.at(m_selectedIed);
            for (const auto &accessPoint : ied.accessPoints) {
                // 没有地址信息时展开全部访问点；选定访问点后只展开它的逻辑设备。
                if (!m_accessPointFilter.isEmpty() && accessPoint.name != m_accessPointFilter)
                    continue;
                for (const auto &logicalDevice : accessPoint.logicalDevices) {
                    const QString domain = logicalDeviceDomain(ied, logicalDevice);
                    for (const auto &logicalNode : logicalDevice.logicalNodes) {
                        const QString lnName = logicalNodeName(logicalNode);
                        for (const auto &object : logicalNode.dataObjects) {
                            QHash<QString, QSet<QString>> attributePaths;
                            for (const auto &attribute : object.attributes)
                                attributePaths[attribute.fc].insert(attribute.path);
                            for (const auto &attribute : object.attributes) {
                                const int category = categoryOf(attribute.fc, object.cdc);
                                if (category < 0 || !isPrimaryPointAttribute(category, attribute))
                                    continue;
                                Iec61850PointRow row;
                                row.iedName = ied.name;
                                row.accessPoint = accessPoint.name;
                                row.domain = domain;
                                row.name = pointDescription(lnName, object, attribute);
                                row.fc = attribute.fc;
                                row.basicType = attribute.basicType;
                                row.cdc = object.cdc;
                                row.unit = object.unit;
                                row.enumValues = attribute.enumValues;
                                row.category = Iec61850PointRow::Category(category);
                                const QString objectPath = pathWithSeparator(object.name, QLatin1Char('$'));
                                // SCL 展平后的属性保留各层 DA（包括 Struct）而不列出 SDO。
                                // 第一个已声明 DA 之前的路径才是所属 SDO，不能按最后一段猜边界。
                                const QStringList attributeParts = attribute.path.split(QLatin1Char('.'));
                                QString objectPrefix;
                                QString candidate;
                                const auto &paths = attributePaths.constFind(attribute.fc).value();
                                for (int part = 0; part < attributeParts.size(); ++part) {
                                    if (!candidate.isEmpty())
                                        candidate += QLatin1Char('.');
                                    candidate += attributeParts.at(part);
                                    if (paths.contains(candidate))
                                        break;
                                    objectPrefix = candidate + QLatin1Char('.');
                                }
                                const QString objectItem = lnName + QLatin1Char('$') + attribute.fc
                                    + QLatin1Char('$') + objectPath + QLatin1Char('$');
                                const QString qualityPath = objectPrefix + QLatin1String("q");
                                const QString timePath = objectPrefix + QLatin1String("t");
                                if (paths.contains(qualityPath))
                                    row.qualityItem = objectItem + pathWithSeparator(qualityPath, QLatin1Char('$'));
                                if (paths.contains(timePath))
                                    row.timeItem = objectItem + pathWithSeparator(timePath, QLatin1Char('$'));
                                const QString attributePath = pathWithSeparator(attribute.path, QLatin1Char('$'));
                                const QString item = lnName + QLatin1Char('$') + attribute.fc
                                    + QLatin1Char('$') + objectPath + QLatin1Char('$') + attributePath;
                                row.reference = domain + QLatin1Char('/') + item;
                                row.displayReference = displayReference(domain, item);
                                if (!seenReferences.contains(row.reference)) {
                                    seenReferences.insert(row.reference);
                                    rows.append(std::move(row));
                                }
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
            m_engineeringPointCache.insert(cacheKey, rows);
            m_engineeringPointCacheOrder.append(cacheKey);
        }
    }
    m_points.setRows(std::move(rows));
    m_treeRowsDirty = true;
    m_pointFilter.setCategory(m_category);
    rebuildReportResolver();
    emit pointsChanged();
    emit filterChanged();
}

void Iec61850ClientController::rebuildReportResolver()
{
    QVector<QString> references;
    references.reserve(m_points.rowCount());
    for (int row = 0; row < m_points.rowCount(); ++row)
        references.append(m_points.row(row)->reference);
    m_reportResolver = std::make_unique<ReportMemberResolver>(m_document, std::move(references));
    m_unmappedReportMembers.clear();
}

void Iec61850ClientController::noteUnmappedReportMember(const QString &reference,
                                                        const QString &reason)
{
    if (m_unmappedReportMembers.contains(reference))
        return;
    m_unmappedReportMembers.insert(reference);
    appendEvent(QStringLiteral("report"), tr("报告"),
                tr("报告成员未落地：%1（%2）").arg(reference, reason),
                QStringLiteral("warning"));
}

void Iec61850ClientController::applyReportMember(
    const QString &domain, const QString &item, const PowerComm::Iec61850::ReportItem &report,
    const QDateTime &receivedAt, QString *entryText, QDateTime *deviceTime)
{
    // 没有解析器（例如尚未建立点表）时退回“按引用直接写值”，保持原有行为。
    if (!m_reportResolver) {
        m_points.setValue(m_accessPointFilter, domain, domain + QLatin1Char('/') + item,
                          report.value, receivedAt);
        if (entryText)
            *entryText = Iec61850PointModel::valueText(report.value);
        return;
    }
    const ReportMemberPlan plan = m_reportResolver->resolve(domain, item);
    const ReportMemberUpdate update = mapReportMember(plan, report);
    for (const auto &value : update.values) {
        m_points.setValueAtRow(value.pointRow, value.value, receivedAt,
                               update.quality, update.utcTime);
    }
    for (int row : update.metadataRows)
        m_points.setDeviceMetadataAtRow(row, update.quality, update.utcTime);
    if (!update.unsupportedReason.isEmpty()) {
        noteUnmappedReportMember(domain + QLatin1Char('/') + item, update.unsupportedReason);
    }
    if (entryText)
        *entryText = reportMemberValueText(plan, update, report);
    if (deviceTime && update.utcTime && update.utcTime->absoluteUtc.isValid())
        *deviceTime = update.utcTime->absoluteUtc;
}

void Iec61850ClientController::rebuildReports()
{
    using Row = Iec61850ClientReportRow;
    using Source = Row::Source;
    using PowerComm::Data::SclReportIndexing;
    struct Definition {
        Row row;
        quint32 count = 1;
        bool acceptsIndices = false;
        bool matched = false;
    };
    QVector<Definition> definitions;
    QMultiHash<QString, int> declarations;
    if (hasModel() && m_selectedIed >= 0 && m_selectedIed < m_document.ieds.size()) {
        const auto &ied = m_document.ieds.at(m_selectedIed);
        for (const auto &report : m_document.reportControls) {
            if (report.iedName != ied.name || report.name.isEmpty()
                || (!m_accessPointFilter.isEmpty() && !report.accessPoint.isEmpty()
                    && report.accessPoint != m_accessPointFilter)) {
                continue;
            }
            Definition definition;
            auto &row = definition.row;
            row.domain = report.ldName.isEmpty() ? ied.name + report.ldInst : report.ldName;
            const auto group = report.buffered ? QStringLiteral("BR") : QStringLiteral("RP");
            row.reference = report.logicalNode + QLatin1Char('$') + group
                + QLatin1Char('$') + report.name;
            row.displayReference = row.domain + QLatin1Char('/') + report.logicalNode
                + QLatin1Char('.') + group + QLatin1Char('.') + report.name;
            row.kind = report.buffered ? QStringLiteral("BRCB") : QStringLiteral("URCB");
            row.dataset = report.dataSet;
            row.triggerOptions = report.triggerOptions;
            row.reportId = report.reportId;
            row.source = Source::Engineering;
            row.controllable = false;
            definition.count = report.reportInstanceCount;
            definition.acceptsIndices = report.indexing == SclReportIndexing::Enabled
                || (report.indexing == SclReportIndexing::Unspecified && definition.count > 1);
            declarations.insert(row.domain + QLatin1Char('/') + row.reference, definitions.size());
            definitions.append(std::move(definition));
        }
    }

    QVector<Row> rows;
    if (m_onlineDiscoveryComplete) {
        for (auto domain = m_onlineVariables.cbegin(); domain != m_onlineVariables.cend(); ++domain) {
            const QSet<QString> variables(domain->cbegin(), domain->cend());
            for (const auto &variable : variables) {
                const QStringList parts = variable.split(QLatin1Char('$'));
                if (parts.size() != 4 || parts.at(0).isEmpty() || parts.at(2).isEmpty()
                    || parts.at(3) != QLatin1String("RptEna")) {
                    continue;
                }
                const QString &group = parts.at(1);
                if (group != QLatin1String("BR") && group != QLatin1String("RP"))
                    continue;
                const QString reference = variable.chopped(7); // "$RptEna"
                const QString key = domain.key() + QLatin1Char('/') + reference;
                const auto exact = declarations.values(key);
                int owner = exact.size() == 1 ? exact.constFirst() : -1;
                if (exact.isEmpty()) {
                    const QString &name = parts.at(2);
                    // A suffix is evidence only within the same domain, LN, BR/RP and
                    // declared instance range. Exact declarations win; ambiguous aliases
                    // never inherit project metadata or become commandable.
                    for (int width = 2; width <= qMin(10, int(name.size()) - 1); ++width) {
                        const QString suffix = name.right(width);
                        bool ok = false;
                        const quint32 instance = suffix.toUInt(&ok);
                        if (!ok || instance == 0
                            || QString::number(instance).rightJustified(2, QLatin1Char('0')) != suffix) {
                            continue;
                        }
                        const auto candidates = declarations.values(key.chopped(width));
                        for (int candidate : candidates) {
                            const auto &definition = definitions.at(candidate);
                            if (!definition.acceptsIndices || instance > definition.count)
                                continue;
                            owner = owner == -1 ? candidate : -2;
                        }
                    }
                }
                Row row;
                if (owner >= 0) {
                    auto &definition = definitions[owner];
                    definition.matched = true;
                    row = definition.row;
                    row.source = Source::Matched;
                    row.controllable = true;
                } else {
                    row.source = Source::OnlineOnly;
                    // In online browse mode the operator chose an observed model; if
                    // an engineering model is loaded, unmatched rows are evidence only.
                    row.controllable = !hasModel();
                    row.dataset = QStringLiteral("—");
                    row.triggerOptions = QStringLiteral("—");
                }
                row.domain = domain.key();
                row.reference = reference;
                row.displayReference = domain.key() + QLatin1Char('/') + parts.at(0)
                    + QLatin1Char('.') + group + QLatin1Char('.') + parts.at(2);
                const bool buffered = group == QLatin1String("BR");
                row.kind = buffered ? QStringLiteral("BRCB") : QStringLiteral("URCB");
                row.reservationSupported = variables.contains(
                    reference + (buffered ? QStringLiteral("$ResvTms") : QStringLiteral("$Resv")));
                rows.append(std::move(row));
            }
        }
    }
    for (auto &definition : definitions) {
        if (!definition.matched) {
            if (m_onlineDiscoveryComplete)
                definition.row.source = Source::Missing;
            rows.append(std::move(definition.row));
        }
    }
    if (m_onlineDiscoveryComplete) {
        std::stable_sort(rows.begin(), rows.end(), [](const Row &a, const Row &b) {
            return a.displayReference < b.displayReference;
        });
    }
    m_reports.setRows(std::move(rows));
    emit reportsChanged();
}

void Iec61850ClientController::startOnlineDiscovery()
{
    setBusyFlag(BusyDiscovering);
    m_activeCorrelationId = nextCorrelationId(QStringLiteral("MODEL"));
    m_onlineDiscoveryComplete = false;
    m_modelMatchesRemote = false;
    // 上一次核验的差异摘要不能带到本次会话。
    m_modelMismatchDetail.clear();
    // 上次核验后的展示表可能是裁剪快照，每次必须重新取完整工程基线。
    if (hasModel()) {
        rebuildPoints();
        rebuildReports();
    }
    m_pendingDomains.clear();
    m_activeDomain.clear();
    m_onlineVariables.clear();
    m_discoveredPoints.clear();
    if (!m_client.requestNameList()) {
        clearBusyFlag(BusyDiscovering);
        setError(tr("无法启动远端模型浏览"));
        m_activeCorrelationId.clear();
    }
    emit stateChanged();
}

void Iec61850ClientController::requestNextDomain()
{
    if (m_pendingDomains.isEmpty()) {
        finishOnlineDiscovery();
        return;
    }
    m_activeDomain = m_pendingDomains.takeFirst();
    if (!m_client.requestNameList(m_activeDomain)) {
        clearBusyFlag(BusyDiscovering);
        setError(tr("无法浏览逻辑设备 %1").arg(m_activeDomain));
        m_activeCorrelationId.clear();
        emit stateChanged();
    }
}

void Iec61850ClientController::appendDiscoveredPoints(const QString &domain,
                                                       const QStringList &names)
{
    m_onlineVariables.insert(domain, names);
    QSet<QString> discoveredReferences;
    discoveredReferences.reserve(m_discoveredPoints.size() + names.size());
    for (const auto &point : std::as_const(m_discoveredPoints))
        discoveredReferences.insert(point.reference);
    for (const QString &item : names) {
        const QStringList parts = item.split(QLatin1Char('$'));
        if (parts.size() < 3)
            continue;
        const QString fc = parts.at(1).toUpper();
        const int category = categoryOf(fc);
        if (category < 0)
            continue;
        const QString leaf = parts.last().toLower();
        // 结构的父属性名（如 setVal$f 的 setVal）：结构体本身不单独成点，可写的是其子项。
        const QString parentLeaf = parts.size() >= 2 ? parts.at(parts.size() - 2).toLower()
                                                     : QString();
        if (category == Iec61850PointRow::Telemetry
            && (leaf == QLatin1String("q") || leaf == QLatin1String("t"))) {
            continue;
        }
        bool primary = true;
        switch (category) {
        case Iec61850PointRow::TeleSignal:
            primary = leaf == QLatin1String("stval") || leaf == QLatin1String("general");
            break;
        case Iec61850PointRow::TeleControl:
            primary = leaf == QLatin1String("ctlval");
            break;
        case Iec61850PointRow::TeleAdjust:
            primary = leaf == QLatin1String("setval") || leaf == QLatin1String("ctlval")
                || parentLeaf == QLatin1String("setval") || parentLeaf == QLatin1String("ctlval");
            break;
        default:
            break;
        }
        if (!primary)
            continue;
        const QString reference = domain + QLatin1Char('/') + item;
        if (discoveredReferences.contains(reference))
            continue;
        discoveredReferences.insert(reference);
        Iec61850PointRow row;
        row.iedName = currentIedName();
        row.accessPoint = m_accessPointFilter;
        row.domain = domain;
        row.name = QStringLiteral("—");
        row.reference = reference;
        row.displayReference = displayReference(domain, item);
        row.fc = fc;
        row.cdc = QStringLiteral("—");
        row.category = Iec61850PointRow::Category(category);
        // 在线名称无法区分 SDO 与结构化 DA，不能推测 q/t 所属数据对象。
        m_discoveredPoints.append(std::move(row));
    }
}

void Iec61850ClientController::finishOnlineDiscovery()
{
    clearBusyFlag(BusyDiscovering);
    m_onlineDiscoveryComplete = true;
    if (!hasModel()) {
        m_modelMatchesRemote = true;
        if (m_ieds.rowCount() == 0) {
            const QString fallbackName = tr("IED @ %1").arg(m_connectedAddress);
            m_ieds.setRows({{fallbackName, tr("在线浏览模型"), QString(),
                             m_connectedAddress}});
            m_treeRowsDirty = true;
            m_iedAddresses.insert(fallbackName, m_connectedAddress);
            m_selectedIed = 0;
            emit modelChanged();
            emit selectionChanged();
        }
        std::sort(m_discoveredPoints.begin(), m_discoveredPoints.end(),
                  [](const auto &left, const auto &right) {
            if (left.category != right.category)
                return left.category < right.category;
            return left.displayReference < right.displayReference;
        });
        m_points.setRows(std::move(m_discoveredPoints));
        m_treeRowsDirty = true;
        rebuildReports();
        rebuildReportResolver();
        emit pointsChanged();
        emit filterChanged();
    } else {
        reconcileOnlineModel();
    }
    if (m_modelMatchesRemote) {
        m_errorText.clear();
        setStatus(tr("远端模型浏览完成 · %1 个四遥点").arg(pointCount()));
        appendEvent(QStringLiteral("model"), tr("模型"), m_statusText,
                    QStringLiteral("info"), {}, m_activeCorrelationId);
    }
    m_activeCorrelationId.clear();
    emit stateChanged();
    if (m_modelMatchesRemote) {
        QList<QPair<QString, QString>> reports;
        if (m_autoRestoreReports) {
            for (int i = 0; i < m_reports.rowCount(); ++i) {
                const auto *report = m_reports.row(i);
                if (report && report->controllable
                    && m_savedReportReferences.contains(report->domain + QLatin1Char('/') + report->reference))
                    reports.append(qMakePair(report->domain, report->reference));
            }
            for (const auto &saved : std::as_const(m_savedReportReferences)) {
                const bool found = std::any_of(reports.cbegin(), reports.cend(),
                    [&saved](const auto &report) {
                        return report.first + QLatin1Char('/') + report.second == saved;
                    });
                if (!found) {
                    appendEvent(QStringLiteral("report"), tr("报告"),
                                tr("无法恢复报告订阅：未找到 %1").arg(saved),
                                QStringLiteral("warning"));
                }
            }
        }
        if (!startReportOperations(reports, true, true))
            readVisiblePointsInternal(true);
        m_refreshTimer.start();
    }
}

void Iec61850ClientController::reconcileOnlineModel()
{
    QHash<QString, Iec61850PointRow> engineeringPoints;
    QSet<QString> expectedDomains;
    for (int index = 0; index < m_points.rowCount(); ++index) {
        const auto *point = m_points.row(index);
        if (!point)
            continue;
        engineeringPoints.insert(point->reference, *point);
        expectedDomains.insert(point->domain);
    }
    for (int index = 0; index < m_reports.rowCount(); ++index) {
        const auto *report = m_reports.row(index);
        if (report)
            expectedDomains.insert(report->domain);
    }

    bool domainMatched = expectedDomains.isEmpty();
    for (const QString &domain : expectedDomains) {
        if (m_onlineVariables.contains(domain)) {
            domainMatched = true;
            break;
        }
    }

    // 一致性判定的分母只统计本次在线枚举到的域：同一 IED 的不同 AccessPoint 可以发布
    // 不同的 LDevice 子集，缺少别的 AccessPoint 的点不应被误判为连接到了其它设备。
    int scopedPointCount = 0;
    for (const auto &point : std::as_const(engineeringPoints)) {
        if (m_onlineVariables.contains(point.domain))
            ++scopedPointCount;
    }

    QVector<Iec61850PointRow> matchedRows;
    QVector<Iec61850PointRow> diagnosticRows;
    matchedRows.reserve(engineeringPoints.size());
    diagnosticRows.reserve(m_discoveredPoints.size());
    int matchedPointCount = 0;
    for (const auto &discovered : std::as_const(m_discoveredPoints)) {
        if (domainMatched && !expectedDomains.contains(discovered.domain))
            continue;
        Iec61850PointRow row = discovered;
        const auto existing = engineeringPoints.constFind(discovered.reference);
        if (existing != engineeringPoints.constEnd()) {
            ++matchedPointCount;
            row.iedName = existing->iedName;
            row.name = existing->name;
            row.basicType = existing->basicType;
            row.cdc = existing->cdc;
            row.unit = existing->unit;
            row.enumValues = existing->enumValues;
            row.category = existing->category;
            row.qualityItem = existing->qualityItem;
            row.timeItem = existing->timeItem;
            matchedRows.append(std::move(row));
        } else {
            diagnosticRows.append(std::move(row));
        }
    }
    QVector<Iec61850PointRow> rows = engineeringPoints.isEmpty() || matchedRows.isEmpty()
        ? std::move(diagnosticRows) : std::move(matchedRows);
    std::sort(rows.begin(), rows.end(), [](const auto &left, const auto &right) {
        if (left.category != right.category)
            return left.category < right.category;
        return left.displayReference < right.displayReference;
    });
    m_points.setRows(std::move(rows));
    m_treeRowsDirty = true;
    // 核验后点表可能是“匹配行 + 诊断行”，解析器必须按新表重建，否则仍指向旧行号。
    rebuildReportResolver();
    rebuildReports();
    bool reportMatched = false;
    for (int index = 0; index < m_reports.rowCount(); ++index) {
        const auto *report = m_reports.row(index);
        if (report && report->source == Iec61850ClientReportRow::Source::Matched) {
            reportMatched = true;
            break;
        }
    }
    m_modelMatchesRemote = domainMatched
        && (engineeringPoints.isEmpty()
                ? reportMatched
                : scopedPointCount > 0 && matchedPointCount == scopedPointCount);
    if (!m_modelMatchesRemote) {
        // 只给一句“不匹配”无法定位是 SCD 版本错还是连错设备，这里把两侧的域与点数
        // 一并留给页面展示；判定逻辑本身不因展示而放宽。
        QStringList onlineDomains = m_onlineVariables.keys();
        std::sort(onlineDomains.begin(), onlineDomains.end());
        QStringList expectedList = expectedDomains.values();
        std::sort(expectedList.begin(), expectedList.end());
        QStringList missingDomains;
        for (const QString &domain : std::as_const(expectedList)) {
            if (!m_onlineVariables.contains(domain))
                missingDomains.append(domain);
        }
        m_modelMismatchDetail = tr("远端逻辑设备：%1\n工程模型逻辑设备：%2\n未在远端找到的域：%3\n"
                                   "匹配点：%4 / 期望 %5")
            .arg(joinLimited(onlineDomains), joinLimited(expectedList),
                 missingDomains.isEmpty() ? tr("无") : joinLimited(missingDomains))
            .arg(matchedPointCount).arg(scopedPointCount);
        setError(tr("远端模型与所选 IED 不匹配；已禁止写入、遥控和报告控制"));
    } else if (!m_modelMismatchDetail.isEmpty()) {
        m_modelMismatchDetail.clear();
        emit messageChanged();
    }
    emit pointsChanged();
    emit filterChanged();
}

void Iec61850ClientController::setReportSearchText(const QString &text)
{
    m_reportFilter.setSearchText(text);
    emit reportsChanged();
}

const Iec61850ClientReportRow *Iec61850ClientController::visibleReport(int visibleRow) const
{
    const QModelIndex proxyIndex = m_reportFilter.index(visibleRow, 0);
    if (!proxyIndex.isValid())
        return nullptr;
    return m_reports.row(m_reportFilter.mapToSource(proxyIndex).row());
}

const Iec61850PointRow *Iec61850ClientController::visiblePoint(int visibleRow,
                                                               int *sourceRow) const
{
    const QModelIndex proxyIndex = m_pointFilter.index(visibleRow, 0);
    if (!proxyIndex.isValid())
        return nullptr;
    const int row = m_pointFilter.mapToSource(proxyIndex).row();
    if (sourceRow)
        *sourceRow = row;
    return m_points.row(row);
}

bool Iec61850ClientController::readPoint(int visibleRow)
{
    if (!connected() || busy())
        return false;
    const auto *point = visiblePoint(visibleRow);
    if (!point)
        return false;
    const int separator = point->reference.indexOf(QLatin1Char('/'));
    if (separator <= 0)
        return false;
    m_activeCorrelationId = nextCorrelationId(QStringLiteral("READ"));
    queueRead(point->reference.left(separator), point->reference.mid(separator + 1));
    if (!hasModel() || m_modelMatchesRemote)
        m_errorText.clear();
    setStatus(tr("正在读取 %1…").arg(point->displayReference));
    startNextRead();
    return true;
}

bool Iec61850ClientController::readVisiblePoints()
{
    return readVisiblePointsInternal(false);
}

bool Iec61850ClientController::readVisiblePointsInternal(bool automatic)
{
    if (!connected() || busy())
        return false;
    m_automaticRead = automatic;
    m_cancelledAutomaticReads = 0;
    // Core 同一时刻只有一个在途请求，点数过多会让页面长时间处于忙碌状态；
    // 超出上限的部分交给分类与列过滤缩小范围后再次读取。
    constexpr int MaxBatchReadPoints = 512;
    int queued = 0;
    const int visibleCount = m_pointFilter.rowCount();
    // 自动刷新与手动批量读取共用同一个续读游标：超过单批上限时再次点击继续读下一段，
    // 而不是永远重读前 512 点。分类或过滤变化会重置游标。
    const int startRow = visibleCount > 0 ? m_refreshOffset % visibleCount : 0;
    for (int row = 0; row < visibleCount && queued < MaxBatchReadPoints; ++row) {
        const auto *point = visiblePoint((startRow + row) % visibleCount);
        if (!point)
            continue;
        const int separator = point->reference.indexOf(QLatin1Char('/'));
        if (separator > 0) {
            queueRead(point->reference.left(separator), point->reference.mid(separator + 1));
            ++queued;
        }
    }
    if (m_readQueue.isEmpty()) {
        m_automaticRead = false;
        setStatus(tr("当前分类没有可读取的点"));
        return false;
    }
    if (!hasModel() || m_modelMatchesRemote)
        m_errorText.clear();
    // 批量读取聚合成一条开始事件 + 一条结果摘要，避免逐点淹没事件列表。
    beginReadBatch(m_readQueue.size());
    if (visibleCount > 0)
        m_refreshOffset = (startRow + queued) % visibleCount;
    setStatus(visibleCount > queued
        ? (m_autoRefresh && !m_autoRefreshSuspended
            ? tr("当前分类共有 %1 个点，本轮从第 %2 个点读取 %3 个，后续轮次继续刷新")
                .arg(visibleCount).arg(startRow + 1).arg(queued)
            : tr("当前分类共有 %1 个点，本轮从第 %2 个点读取 %3 个；再次点击“批量读取”继续")
                .arg(visibleCount).arg(startRow + 1).arg(queued))
        : tr("正在读取 %1 个%2点…").arg(queued).arg(categoryLabel(m_category)));
    startNextRead();
    emit stateChanged();
    return true;
}

void Iec61850ClientController::startNextRead()
{
    if (!connected()) {
        clearReadQueue();
        emit stateChanged();
        return;
    }
    if (m_readQueue.isEmpty()) {
        finishReadQueue();
        return;
    }
    const ReadRequest request = m_readQueue.dequeue();
    m_activeReadReference = request.domain + QLatin1Char('/') + request.item;
    const bool withQuality = !request.qualityItem.isEmpty() || !request.timeItem.isEmpty();
    bool submitted = withQuality
        ? m_client.readVariableWithQuality(request.domain, request.item,
                                           request.qualityItem, request.timeItem)
        : m_client.readVariable(request.domain, request.item);
    if (!submitted && withQuality)
        submitted = m_client.readVariable(request.domain, request.item);
    if (!submitted) {
        m_activeReadReference.clear();
        setError(m_writeReadbackReference.isEmpty()
            ? tr("无法提交读取请求 %1/%2").arg(request.domain, request.item)
            : tr("写入 %1 已受理，但无法提交回读").arg(m_writeReadbackReference));
        clearReadQueue();
        m_activeCorrelationId.clear();
    }
    emit stateChanged();
}

void Iec61850ClientController::queueRead(const QString &domain, const QString &item)
{
    if (m_readQueue.isEmpty() && m_activeReadReference.isEmpty()) {
        m_readRunTotal = 0;
        m_readRunFailed = 0;
        m_readRunFailureText.clear();
    }
    ReadRequest request{domain, item, {}, {}};
    if (const auto *point = m_points.rowForReference(domain + QLatin1Char('/') + item)) {
        request.qualityItem = point->qualityItem;
        request.timeItem = point->timeItem;
    }
    m_readQueue.enqueue(std::move(request));
    ++m_readRunTotal;
}

void Iec61850ClientController::finishReadQueue()
{
    if (m_activeReadReference.isEmpty()) {
        finishReadBatch();
        // 写入回读等读取流程结束后，没有其他在途命令就释放关联编号。
        if (!hasBusyFlag(BusyCommandPending))
            m_activeCorrelationId.clear();
        const int total = m_readRunTotal;
        const int failed = m_readRunFailed;
        const int cancelled = m_cancelledAutomaticReads;
        const QString failureText = m_readRunFailureText;
        m_readRunTotal = 0;
        m_readRunFailed = 0;
        m_readRunFailureText.clear();
        m_automaticRead = false;
        m_cancelledAutomaticReads = 0;
        // 结束语必须反映本轮结果：单点失败直接给出原因，批量失败给出成功/失败计数，
        // 不能一律提示“读取完成”。
        if (!m_writeReadbackReference.isEmpty()) {
            setStatus(m_writeReadbackResult.isEmpty()
                ? tr("写入 %1 已受理，但回读未完成").arg(m_writeReadbackReference)
                : m_writeReadbackResult);
            m_writeReadbackReference.clear();
            m_writeReadbackExpected.clear();
            m_writeReadbackResult.clear();
        } else if (!m_controlStatusContext.isEmpty()) {
            // 遥控后的状态点回读：结论要与控制动作相关，而不是“遥信数据读取完成”。
            setStatus(failed > 0
                ? tr("控制 %1 已由设备受理，但状态点读取失败").arg(m_controlStatusContext)
                : tr("控制 %1 已由设备受理，状态点已更新").arg(m_controlStatusContext));
            m_controlStatusContext.clear();
        } else if (cancelled > 0) {
            setStatus(tr("自动刷新已暂停：成功 %1，失败 %2，未读取 %3")
                          .arg(total - failed - cancelled).arg(failed).arg(cancelled));
        } else if (total <= 1 && !failureText.isEmpty()) {
            setStatus(failureText);
        } else if (total > 1 || failed > 0) {
            setStatus(tr("批量读取完成：成功 %1，失败 %2").arg(total - failed).arg(failed));
        } else {
            setStatus(tr("%1数据读取完成").arg(categoryLabel(m_category)));
        }
        emit stateChanged();
    }
}

void Iec61850ClientController::clearReadQueue()
{
    m_readQueue.clear();
    m_activeReadReference.clear();
    m_controlStatusContext.clear();
    m_writeReadbackReference.clear();
    m_writeReadbackExpected.clear();
    m_writeReadbackResult.clear();
    m_readBatchTotal = 0;
    m_readBatchFailed = 0;
    m_readRunTotal = 0;
    m_readRunFailed = 0;
    m_readRunFailureText.clear();
    m_automaticRead = false;
    m_cancelledAutomaticReads = 0;
}

QString Iec61850ClientController::nextCorrelationId(const QString &kind)
{
    return QStringLiteral("IEC61850-%1-%2").arg(kind).arg(++m_correlationSequence);
}

void Iec61850ClientController::beginReadBatch(int requestCount)
{
    m_activeCorrelationId = nextCorrelationId(QStringLiteral("READ"));
    if (requestCount <= 1)
        return;
    m_readBatchTotal = requestCount;
    m_readBatchFailed = 0;
    appendEvent(QStringLiteral("read"), tr("读取"),
                tr("开始批量读取 %1 个%2点").arg(requestCount).arg(categoryLabel(m_category)),
                QStringLiteral("info"), {}, m_activeCorrelationId);
}

void Iec61850ClientController::finishReadBatch()
{
    if (m_readBatchTotal <= 0)
        return;
    const int total = m_readBatchTotal;
    const int failed = m_readBatchFailed;
    m_readBatchTotal = 0;
    m_readBatchFailed = 0;
    const int cancelled = m_cancelledAutomaticReads;
    appendEvent(QStringLiteral("read"), tr("读取"),
                cancelled > 0
                    ? tr("自动刷新已暂停：成功 %1，失败 %2，未读取 %3")
                          .arg(total - failed - cancelled).arg(failed).arg(cancelled)
                    : tr("批量读取完成：成功 %1，失败 %2").arg(total - failed).arg(failed),
                failed > 0 || cancelled > 0 ? QStringLiteral("warning") : QStringLiteral("info"),
                {}, m_activeCorrelationId);
    m_activeCorrelationId.clear();
}

void Iec61850ClientController::flushReportWindows()
{
    if (m_reportWindows.isEmpty()) {
        m_reportFlushTimer.stop();
        return;
    }
    const auto windows = m_reportWindows;
    m_reportWindows.clear();
    m_reportFlushTimer.stop();
    for (auto it = windows.cbegin(); it != windows.cend(); ++it) {
        const ReportWindow &window = it.value();
        const QString summary = window.bufferOverflow
            ? tr("窗口内收到 %1 份报告 · %2 个数据项 · 最新 SqNum %3 · 缓冲溢出")
                  .arg(window.reports).arg(window.items).arg(window.lastSequenceNumber)
            : tr("窗口内收到 %1 份报告 · %2 个数据项 · 最新 SqNum %3")
                  .arg(window.reports).arg(window.items).arg(window.lastSequenceNumber);
        appendEvent(QStringLiteral("report"), tr("报告"), summary,
                    window.bufferOverflow ? QStringLiteral("warning") : QStringLiteral("info"),
                    tr("数据集：%1").arg(window.dataset), window.correlationId);
        if (m_activeCorrelationId == window.correlationId)
            m_activeCorrelationId.clear();
    }
}

void Iec61850ClientController::appendEvent(const QString &categoryKey,
                                           const QString &categoryLabel,
                                           const QString &summary,
                                           const QString &severity,
                                           const QString &detail,
                                           const QString &correlationId)
{
    CommunicationEventRecord record;
    record.observedAtUtc = QDateTime::currentDateTimeUtc();
    record.protocol = QStringLiteral("IEC61850");
    record.channelId = currentIedName().isEmpty() ? m_connectedAddress : currentIedName();
    record.sessionId = m_logSession ? QString::number(m_logSession) : QString();
    record.localEndpoint = m_client.localAddress();
    record.remoteEndpoint = m_connectedAddress.isEmpty()
        ? QString() : QStringLiteral("%1:%2").arg(m_connectedAddress).arg(m_connectedPort);
    record.severity = severity;
    record.categoryKey = categoryKey;
    record.categoryLabel = categoryLabel;
    record.summary = summary;
    record.detail = detail;
    record.correlationId = correlationId.isEmpty() ? m_activeCorrelationId : correlationId;
    const QString diagnostic = QStringLiteral("IEC61850 %1 session=%2 channel=%3 remote=%4 correlation=%5: %6 %7")
        .arg(categoryKey, record.sessionId, record.channelId, record.remoteEndpoint,
             record.correlationId, summary, detail);
    if (severity == QLatin1String("error") || severity == QLatin1String("warning"))
        qCWarning(PowerComm::Logging::communicationCategory).noquote() << diagnostic;
    else
        qCInfo(PowerComm::Logging::communicationCategory).noquote() << diagnostic;
    m_log.enqueueEvent(std::move(record));
}

void Iec61850ClientController::appendFrame(const QByteArray &raw, bool sent)
{
    ProtocolFrameRecord record;
    record.observedAtUtc = QDateTime::currentDateTimeUtc();
    record.protocol = QStringLiteral("IEC61850");
    record.channelId = currentIedName().isEmpty() ? m_connectedAddress : currentIedName();
    record.sessionId = m_logSession ? QString::number(m_logSession) : QString();
    record.localEndpoint = m_client.localAddress();
    record.remoteEndpoint = m_connectedAddress.isEmpty()
        ? QString() : QStringLiteral("%1:%2").arg(m_connectedAddress).arg(m_connectedPort);
    record.direction = sent ? QStringLiteral("TX") : QStringLiteral("RX");
    record.layerKey = QStringLiteral("mms");
    record.layerLabel = QStringLiteral("MMS");
    record.functionKey = QStringLiteral("raw");
    record.functionLabel = tr("原始报文");
    record.summary = tr("%1 · %2 字节").arg(sent ? tr("发送") : tr("接收")).arg(raw.size());
    record.rawBytes = raw;
    record.originalByteCount = raw.size();
    // RX 先保持未归属，由 Core 解码确认 invokeId 或报告后回填。
    record.correlationId = sent ? m_activeCorrelationId
                               : (connecting() ? m_associationCorrelationId : QString());
    m_log.enqueueFrame(std::move(record));
}

QVariant Iec61850ClientController::parsedValue(const QString &text,
                                                const QString &basicType,
                                                bool *ok, QString *error)
{
    const QString value = text.trimmed();
    const QString type = basicType.trimmed().toUpper();
    *ok = false;
    error->clear();

    if (type == QLatin1String("BOOLEAN")) {
        if (value.compare(QLatin1String("true"), Qt::CaseInsensitive) == 0
            || value.compare(QLatin1String("on"), Qt::CaseInsensitive) == 0
            || value == QLatin1String("1")) {
            *ok = true;
            return true;
        }
        if (value.compare(QLatin1String("false"), Qt::CaseInsensitive) == 0
            || value.compare(QLatin1String("off"), Qt::CaseInsensitive) == 0
            || value == QLatin1String("0")) {
            *ok = true;
            return false;
        }
        *error = tr("BOOLEAN 仅接受 true、false、on、off、1 或 0");
        return {};
    }

    if (type == QLatin1String("FLOAT") || type == QLatin1String("FLOAT32")) {
        bool numberOk = false;
        const double number = value.toDouble(&numberOk);
        if (numberOk && std::isfinite(number)
            && std::abs(number) <= std::numeric_limits<float>::max()) {
            *ok = true;
            return QVariant::fromValue(static_cast<float>(number));
        }
        *error = tr("%1 需要 FLOAT32 范围内的有限数值").arg(basicType);
        return {};
    }

    if (type == QLatin1String("INT8U") || type == QLatin1String("INT16U")
        || type == QLatin1String("INT24U") || type == QLatin1String("INT32U")
        || type == QLatin1String("UNSIGNED")) {
        const qulonglong maximum = type == QLatin1String("INT8U") ? 255ULL
            : type == QLatin1String("INT16U") ? 65535ULL
            : type == QLatin1String("INT24U") ? 16777215ULL
            : std::numeric_limits<quint32>::max();
        bool integerOk = false;
        const qulonglong integer = value.toULongLong(&integerOk);
        if (!value.startsWith(QLatin1Char('-')) && integerOk && integer <= maximum) {
            *ok = true;
            return QVariant::fromValue(static_cast<quint32>(integer));
        }
        *error = tr("%1 需要 0 到 %2 之间的整数").arg(basicType).arg(maximum);
        return {};
    }

    if (type == QLatin1String("INT8") || type == QLatin1String("INT16")
        || type == QLatin1String("INT24") || type == QLatin1String("INT32")
        || type == QLatin1String("INT64") || type == QLatin1String("INT128")
        || type == QLatin1String("ENUM")
        || type == QLatin1String("CODEDENUM")) {
        const qlonglong minimum = type == QLatin1String("INT8") ? -128LL
            : type == QLatin1String("INT16") ? -32768LL
            : type == QLatin1String("INT24") ? -8388608LL
            : std::numeric_limits<qint32>::min();
        const qlonglong maximum = type == QLatin1String("INT8") ? 127LL
            : type == QLatin1String("INT16") ? 32767LL
            : type == QLatin1String("INT24") ? 8388607LL
            : std::numeric_limits<qint32>::max();
        bool integerOk = false;
        const qlonglong integer = value.toLongLong(&integerOk);
        if (integerOk && integer >= minimum && integer <= maximum) {
            *ok = true;
            return QVariant::fromValue(static_cast<qint32>(integer));
        }
        *error = tr("%1 当前支持 %2 到 %3 之间的整数")
            .arg(basicType).arg(minimum).arg(maximum);
        return {};
    }

    *error = tr("暂不支持写入基本类型 %1").arg(basicType.isEmpty()
                                                    ? tr("未知") : basicType);
    return {};
}

bool Iec61850ClientController::writePoint(int visibleRow, const QString &valueText)
{
    if (!connected() || busy())
        return false;
    const auto *point = visiblePoint(visibleRow);
    if (!point || (point->category != Iec61850PointRow::TeleAdjust
                   && point->category != Iec61850PointRow::TeleControl)) {
        setError(tr("当前点不支持写入"));
        return false;
    }
    if (!m_onlineDiscoveryComplete || !m_modelMatchesRemote) {
        setError(tr("远端模型与所选 IED 不匹配，已拒绝写入"));
        return false;
    }
    // 在线浏览只拿到引用，没有数据类型：MMS 写入必须按 SCL 的基本类型编码，不能猜。
    if (point->basicType.trimmed().isEmpty()) {
        setError(tr("在线浏览模型没有数据类型，无法写入；请先加载对应的 SCD / CID 工程模型"));
        return false;
    }
    bool ok = false;
    QString parseError;
    const QVariant value = parsedValue(valueText, point->basicType, &ok, &parseError);
    const int separator = point->reference.indexOf(QLatin1Char('/'));
    if (!ok || separator <= 0) {
        setError(parseError.isEmpty() ? tr("写入值格式无效") : parseError);
        return false;
    }
    const QString domain = point->reference.left(separator);
    const QString item = point->reference.mid(separator + 1);
    m_writeReadbackReference = domain + QLatin1Char('/') + item;
    m_writeReadbackExpected = value;
    m_writeReadbackResult.clear();
    m_activeCorrelationId = nextCorrelationId(QStringLiteral("WRITE"));
    if (!m_client.writeVariable(domain, item, value)) {
        m_writeReadbackReference.clear();
        m_writeReadbackExpected.clear();
        m_activeCorrelationId.clear();
        setError(tr("无法提交写入请求"));
        return false;
    }
    m_errorText.clear();
    setBusyFlag(BusyCommandPending);
    setStatus(tr("正在写入 %1…").arg(point->displayReference));
    appendEvent(QStringLiteral("write"), tr("写入"), m_statusText,
                QStringLiteral("info"), {}, m_activeCorrelationId);
    emit stateChanged();
    return true;
}

Iec61850ClientController::ControlPlan Iec61850ClientController::planControl(
    int visibleRow, bool value, int valueKindOverride) const
{
    ControlPlan plan;
    const auto *point = visiblePoint(visibleRow);
    if (!point || point->category != Iec61850PointRow::TeleControl) {
        plan.error = tr("请选择遥控点");
        return plan;
    }
    const int separator = point->reference.indexOf(QLatin1Char('/'));
    if (separator <= 0) {
        plan.error = tr("控制对象引用缺少域名：%1").arg(point->displayReference);
        return plan;
    }
    QString object = point->reference.mid(separator + 1);
    if (object.endsWith(QLatin1String("$ctlVal"), Qt::CaseInsensitive))
        object.chop(7);
    // Oper/SBOw/Cancel 是控制服务属性，不属于数据对象路径。
    for (const auto *action : {"$Oper", "$SBOw", "$Cancel"}) {
        const QString suffix = QLatin1String(action);
        if (object.endsWith(suffix, Qt::CaseInsensitive)) {
            object.chop(suffix.size());
            break;
        }
    }
    const QStringList objectParts = object.split(QLatin1Char('$'), Qt::SkipEmptyParts);
    if (objectParts.size() < 3) {
        plan.error = tr("控制对象引用缺少 LN/FC/DO 结构：%1").arg(point->displayReference);
        return plan;
    }
    plan.domain = point->reference.left(separator);
    plan.object = objectParts.join(QLatin1Char('$'));

    const bool knownDoublePoint = point->cdc.compare(
        QLatin1String("DPC"), Qt::CaseInsensitive) == 0
        || point->basicType.compare(QLatin1String("DBPOS"), Qt::CaseInsensitive) == 0;
    const bool knownBoolean = point->cdc.compare(
        QLatin1String("SPC"), Qt::CaseInsensitive) == 0
        || point->basicType.compare(QLatin1String("BOOLEAN"), Qt::CaseInsensitive) == 0;
    if (!knownDoublePoint && !knownBoolean && valueKindOverride < 0) {
        plan.error = tr("在线模型没有提供控制值类型，请选择 SPC Boolean 或 DPC 双点");
        return plan;
    }
    const bool doublePoint = valueKindOverride >= 0
        ? valueKindOverride == 1 : knownDoublePoint;
    if (doublePoint) {
        plan.command.value = value ? 2 : 1;
        plan.command.valueKind = Iec61850Client::ControlValueKind::DoublePoint;
    } else {
        plan.command.value = value;
        plan.command.valueKind = Iec61850Client::ControlValueKind::Boolean;
    }
    plan.command.originCategory = ControlOriginCategory;
    plan.command.originIdentifier = QByteArray(ControlOriginIdentifier);
    plan.command.interlockCheck = true;
    plan.selectionRequired = controlRequiresSelection(plan.domain, plan.object);
    plan.selectMode = controlSelectMode(plan.domain, plan.object);
    plan.valid = true;
    return plan;
}

QVariantMap Iec61850ClientController::controlPreview(int visibleRow, bool value,
                                                     int valueKindOverride) const
{
    const ControlPlan plan = planControl(visibleRow, value, valueKindOverride);
    QVariantMap preview;
    preview.insert(QStringLiteral("contextRevision"), m_controlContextRevision);
    preview.insert(QStringLiteral("valid"), plan.valid);
    preview.insert(QStringLiteral("error"), plan.error);
    if (!plan.valid)
        return preview;
    preview.insert(QStringLiteral("domain"), plan.domain);
    preview.insert(QStringLiteral("object"), plan.object);
    preview.insert(QStringLiteral("encoding"),
                   plan.command.valueKind == Iec61850Client::ControlValueKind::DoublePoint
                       ? QStringLiteral("doublePoint") : QStringLiteral("boolean"));
    preview.insert(QStringLiteral("value"), plan.command.value);
    preview.insert(QStringLiteral("selectionRequired"), plan.selectionRequired);
    preview.insert(QStringLiteral("selectMode"),
                   plan.selectMode == Iec61850Client::SelectMode::Normal
                       ? QStringLiteral("normalSelect") : QStringLiteral("selectWithValue"));
    preview.insert(QStringLiteral("originCategory"), int(plan.command.originCategory));
    preview.insert(QStringLiteral("originIdentifier"),
                   QString::fromLatin1(plan.command.originIdentifier));
    return preview;
}

bool Iec61850ClientController::operateConfirmedPoint(int visibleRow, bool value,
    int valueKindOverride, const QVariantMap &preview)
{
    if (!preview.value(QStringLiteral("valid")).toBool()
        || preview != controlPreview(visibleRow, value, valueKindOverride)) {
        setError(tr("控制对象或连接状态已变化，请重新确认遥控参数"));
        return false;
    }
    return operatePoint(visibleRow, value, false, valueKindOverride);
}

bool Iec61850ClientController::operatePoint(int visibleRow, bool value, bool selectOnly,
                                            int valueKindOverride)
{
    if (!connected() || busy())
        return false;
    if (!m_onlineDiscoveryComplete || !m_modelMatchesRemote) {
        setError(tr("远端模型与所选 IED 不匹配，已拒绝遥控"));
        return false;
    }
    ControlPlan plan = planControl(visibleRow, value, valueKindOverride);
    if (!plan.valid) {
        if (!plan.error.isEmpty())
            setError(plan.error);
        return false;
    }
    plan.command.controlNumber = ++m_controlNumber;
    plan.command.timestamp = QDateTime::currentDateTimeUtc();

    const QString key = plan.domain + QLatin1Char('/') + plan.object;
    const auto now = QDateTime::currentDateTime();
    for (auto it = m_selectedControls.begin(); it != m_selectedControls.end();) {
        if (it->expiresAt <= now)
            it = m_selectedControls.erase(it);
        else
            ++it;
    }
    if (!m_selectedControls.isEmpty()) {
        const auto selected = m_selectedControls.cbegin();
        if (selected.key() != key || selectOnly
            || selected->command.value != plan.command.value
            || selected->command.valueKind != plan.command.valueKind) {
            setError(tr("已选择 %1，请先取消选择或等待超时，再更换对象或控制值")
                         .arg(selected.key()));
            emit stateChanged();
            return false;
        }
    }
    if (selectOnly) {
        if (!plan.selectionRequired) {
            setStatus(tr("当前对象是直接控制模型，不需要 Select"));
            return false;
        }
        return submitControl(plan.domain, plan.object, Iec61850Client::ControlAction::Select,
                             plan.command, plan.selectMode, false);
    }

    auto selected = m_selectedControls.find(key);
    if (selected != m_selectedControls.end()
        && selected->expiresAt <= QDateTime::currentDateTime()) {
        m_selectedControls.erase(selected);
        selected = m_selectedControls.end();
    }
    if (plan.selectionRequired && selected != m_selectedControls.end()
        && selected->command.value == plan.command.value
        && selected->command.valueKind == plan.command.valueKind) {
        return submitControl(plan.domain, plan.object, Iec61850Client::ControlAction::Operate,
                             selected->command, selected->selectMode, false);
    }
    if (plan.selectionRequired) {
        return submitControl(plan.domain, plan.object, Iec61850Client::ControlAction::Select,
                             plan.command, plan.selectMode, true);
    }
    return submitControl(plan.domain, plan.object, Iec61850Client::ControlAction::Operate,
                         plan.command, plan.selectMode, false);
}

bool Iec61850ClientController::submitControl(
    const QString &domain, const QString &object,
    Iec61850Client::ControlAction action,
    const Iec61850Client::ControlCommand &command,
    Iec61850Client::SelectMode selectMode, bool operateAfterSelect)
{
    m_activeCorrelationId = nextCorrelationId(QStringLiteral("CTRL"));
    if (!m_client.controlExact(domain, object, action, command, selectMode)) {
        m_activeCorrelationId.clear();
        setError(tr("无法提交遥控请求"));
        return false;
    }
    m_pendingControl = {domain, object, command, selectMode, operateAfterSelect};
    setBusyFlag(BusyCommandPending);
    m_errorText.clear();
    // 一次控制流程（选择→执行）共用一个编号；执行阶段在 controlFinished 中直接提交。
    setStatus(tr("正在%1 %2/%3…")
                  .arg(action == Iec61850Client::ControlAction::Select
                           ? tr("选择")
                           : action == Iec61850Client::ControlAction::Cancel
                                 ? tr("取消")
                                 : tr("执行"),
                       domain, object));
    appendEvent(QStringLiteral("control"), tr("控制"), m_statusText,
                QStringLiteral("info"), {}, m_activeCorrelationId);
    emit stateChanged();
    return true;
}

bool Iec61850ClientController::controlRequiresSelection(
    const QString &domain, const QString &object) const
{
    const QStringList variables = m_onlineVariables.value(domain);
    return variables.contains(object + QStringLiteral("$SBOw"))
        || variables.contains(object + QStringLiteral("$SBO"));
}

Iec61850Client::SelectMode Iec61850ClientController::controlSelectMode(
    const QString &domain, const QString &object) const
{
    return m_onlineVariables.value(domain).contains(object + QStringLiteral("$SBOw"))
        ? Iec61850Client::SelectMode::SelectWithValue
        : Iec61850Client::SelectMode::Normal;
}

bool Iec61850ClientController::hasSelectedControl() const
{
    return !selectedControlReference().isEmpty();
}

QString Iec61850ClientController::selectedControlReference() const
{
    for (auto it = m_selectedControls.cbegin(); it != m_selectedControls.cend(); ++it) {
        if (it->expiresAt > QDateTime::currentDateTime())
            return it.key();
    }
    return {};
}

bool Iec61850ClientController::cancelSelectedControl()
{
    if (!connected() || busy())
        return false;
    // 一次只允许一个未执行的选择（SBO 模型本身如此），Cancel 要用与 Select 相同的
    // ctlVal/SelectMode，否则设备可能以 LastApplError 拒绝。
    for (auto it = m_selectedControls.begin(); it != m_selectedControls.end(); ++it) {
        if (it->expiresAt <= QDateTime::currentDateTime())
            continue;
        const QString key = it.key();
        const QString domain = key.section(QLatin1Char('/'), 0, 0);
        const QString object = key.section(QLatin1Char('/'), 1);
        const Iec61850Client::ControlCommand command = it->command;
        const auto selectMode = it->selectMode;
        return submitControl(domain, object, Iec61850Client::ControlAction::Cancel,
                             command, selectMode, false);
    }
    setStatus(tr("当前没有已选择、可取消的遥控对象"));
    return false;
}

void Iec61850ClientController::requestControlStatusRead(const QString &domain,
                                                        const QString &object)
{
    // object 形如 "CSWI1$CO$Pos"：同一数据对象的 ST$...$stVal 就是操作结果最直接的反馈。
    // 模型里没有这个状态点时不猜引用，按页面提示由报告或人工确认。
    const QStringList parts = object.split(QLatin1Char('$'), Qt::SkipEmptyParts);
    if (parts.size() < 3 || parts.at(1) != QLatin1String("CO"))
        return;
    const QString item = parts.at(0) + QStringLiteral("$ST$")
        + parts.mid(2).join(QLatin1Char('$')) + QStringLiteral("$stVal");
    if (!m_points.rowForReference(domain + QLatin1Char('/') + item))
        return;
    m_controlStatusContext = domain + QLatin1Char('/') + object;
    queueRead(domain, item);
    startNextRead();
}

void Iec61850ClientController::clearControlState()
{
    m_controlSelectionTimer.stop();
    m_selectedControls.clear();
    m_pendingControl = {};
}

QVariantMap Iec61850ClientController::pointDetails(int visibleRow) const
{
    const auto *point = visiblePoint(visibleRow);
    if (!point)
        return {};
    return {{QStringLiteral("description"), point->name},
            {QStringLiteral("reference"), point->displayReference},
            {QStringLiteral("mmsReference"), point->reference},
            {QStringLiteral("fc"), point->fc},
            {QStringLiteral("cdc"), point->cdc},
            {QStringLiteral("type"), point->basicType},
            {QStringLiteral("unit"), point->unit},
            {QStringLiteral("value"), m_pointFilter.index(visibleRow, 0).data(Iec61850PointModel::ValueRole)},
            {QStringLiteral("quality"), m_points.data(m_points.index(m_pointFilter.mapToSource(m_pointFilter.index(visibleRow, 0)).row()), Iec61850PointModel::QualityRole).toString()},
            {QStringLiteral("updated"), point->updatedAt.isValid()
                 ? point->updatedAt.toLocalTime().toString(QStringLiteral("HH:mm:ss.zzz"))
                 : QStringLiteral("—")},
            {QStringLiteral("changeCount"), point->changeCount},
            {QStringLiteral("lastChange"), point->lastChangeAt.isValid()
                 ? point->lastChangeAt.toLocalTime().toString(QStringLiteral("HH:mm:ss.zzz"))
                 : QStringLiteral("—")},
            {QStringLiteral("previousValue"), m_pointFilter.index(visibleRow, 0).data(Iec61850PointModel::PreviousValueRole)},
            {QStringLiteral("deviceQuality"),
             Iec61850PointModel::deviceQualityText(point->deviceQuality)},
            {QStringLiteral("deviceQualityState"),
             Iec61850PointModel::deviceQualityState(point->deviceQuality)},
            {QStringLiteral("deviceTime"), Iec61850PointModel::deviceTimeText(point->deviceTime)},
            {QStringLiteral("deviceTimeWarning"),
             Iec61850PointModel::deviceTimeWarning(point->deviceTime)}};
}

void Iec61850ClientController::loadReportPreferences()
{
    const QByteArray identity = QJsonDocument::fromVariant(QVariantList{
        m_connectedAddress, m_connectedPort, hasModel() ? currentIedName() : QString()})
                                    .toJson(QJsonDocument::Compact);
    m_reportPreferencesGroup = QStringLiteral("protocols/iec61850/client/reportrestore/")
        + QString::fromLatin1(QCryptographicHash::hash(identity, QCryptographicHash::Sha256).toHex());
    const auto settings = SettingsService::readVersionedGroup(m_reportPreferencesGroup, 1);
    m_autoRestoreReports = settings.value(QStringLiteral("enabled"), false).toBool();
    m_savedReportReferences = settings.value(QStringLiteral("references")).toStringList();
    emit reportsChanged();
}

void Iec61850ClientController::persistReportPreferences()
{
    if (m_reportPreferencesGroup.isEmpty())
        return;
    if (!SettingsService::writeVersionedGroup(m_reportPreferencesGroup, 1,
            {{QStringLiteral("enabled"), m_autoRestoreReports},
             {QStringLiteral("references"), m_savedReportReferences}}))
        setError(tr("报告订阅配置保存失败"));
}

void Iec61850ClientController::disableAutoRefreshForReport()
{
    if (!m_autoRefresh)
        return;
    setAutoRefresh(false);
    appendEvent(QStringLiteral("report"), tr("报告"),
                tr("报告订阅已启用，自动刷新已关闭"), QStringLiteral("info"), {},
                m_activeCorrelationId);
}

void Iec61850ClientController::setAutoRestoreReports(bool enabled)
{
    if (!connected() || m_reportPreferencesGroup.isEmpty() || m_autoRestoreReports == enabled)
        return;
    m_autoRestoreReports = enabled;
    if (enabled) {
        for (int i = 0; i < m_reports.rowCount(); ++i) {
            const auto *report = m_reports.row(i);
            if (!report || !report->enabled)
                continue;
            const QString key = report->domain + QLatin1Char('/') + report->reference;
            if (!m_savedReportReferences.contains(key))
                m_savedReportReferences.append(key);
        }
    }
    persistReportPreferences();
    emit reportsChanged();
}

int Iec61850ClientController::selectedReportCount() const
{
    int count = 0;
    for (int i = 0; i < m_reports.rowCount(); ++i) {
        const auto *report = m_reports.row(i);
        if (report && report->selected)
            ++count;
    }
    return count;
}

int Iec61850ClientController::controllableVisibleReportCount() const
{
    int count = 0;
    for (int row = 0; row < m_reportFilter.rowCount(); ++row) {
        if (m_reportFilter.index(row, 0).data(Iec61850ClientReportModel::ControllableRole).toBool())
            ++count;
    }
    return count;
}

int Iec61850ClientController::selectedVisibleReportCount() const
{
    int count = 0;
    for (int row = 0; row < m_reportFilter.rowCount(); ++row) {
        if (m_reportFilter.index(row, 0).data(Iec61850ClientReportModel::SelectedRole).toBool())
            ++count;
    }
    return count;
}

void Iec61850ClientController::setReportSelected(int row, bool selected)
{
    const QModelIndex proxy = m_reportFilter.index(row, 0);
    if (!proxy.isValid())
        return;
    m_reports.setSelected(m_reportFilter.mapToSource(proxy).row(), selected);
    emit reportsChanged();
}

void Iec61850ClientController::selectVisibleReports(bool selected)
{
    for (int row = 0; row < m_reportFilter.rowCount(); ++row)
        m_reports.setSelected(m_reportFilter.mapToSource(m_reportFilter.index(row, 0)).row(), selected);
    emit reportsChanged();
}

bool Iec61850ClientController::setSelectedReportsEnabled(bool enabled)
{
    QList<QPair<QString, QString>> reports;
    for (int i = 0; i < m_reports.rowCount(); ++i) {
        const auto *report = m_reports.row(i);
        if (report && report->selected)
            reports.append(qMakePair(report->domain, report->reference));
    }
    return startReportOperations(reports, enabled);
}

bool Iec61850ClientController::setReportEnabled(int row, bool enabled)
{
    const auto *report = visibleReport(row);
    if (!report || !report->controllable)
        return false;
    return startReportOperations({qMakePair(report->domain, report->reference)}, enabled);
}

bool Iec61850ClientController::startReportOperations(
    const QList<QPair<QString, QString>> &reports, bool enabled, bool restore)
{
    if (!connected() || busy() || reports.isEmpty())
        return false;
    if (!m_onlineDiscoveryComplete || !m_modelMatchesRemote) {
        setError(tr("远端模型与所选 IED 不匹配，已拒绝报告控制"));
        return false;
    }
    QSet<QPair<QString, QString>> available;
    for (int i = 0; i < m_reports.rowCount(); ++i) {
        const auto *row = m_reports.row(i);
        if (row && row->controllable)
            available.insert(qMakePair(row->domain, row->reference));
    }
    if (std::any_of(reports.cbegin(), reports.cend(),
                    [&available](const auto &report) { return !available.contains(report); })) {
        setError(tr("所选报告控制块未通过当前会话核验，已拒绝操作"));
        return false;
    }
    for (const auto &report : reports)
        m_reportOperations.enqueue({report.first, report.second, enabled});
    m_reportOperationsActive = true;
    m_reportRestoreInitialRead = restore;
    m_reportOperationsSucceeded = 0;
    m_reportOperationsFailed = 0;
    m_errorText.clear();
    emit messageChanged();
    setBusyFlag(BusyCommandPending);
    startNextReportOperation();
    emit stateChanged();
    return m_reportOperationsActive || m_reportOperationsSucceeded > 0;
}

void Iec61850ClientController::startNextReportOperation()
{
    while (!m_reportOperations.isEmpty() && connected()) {
        m_activeReportOperation = m_reportOperations.dequeue();
        const auto &operation = m_activeReportOperation;
        const Iec61850ClientReportRow *report = nullptr;
        for (int i = 0; i < m_reports.rowCount(); ++i) {
            const auto *candidate = m_reports.row(i);
            if (candidate && candidate->domain == operation.domain
                && candidate->reference == operation.reference) {
                report = candidate;
                break;
            }
        }
        if (!report || !report->controllable)
            continue;
        if (report->enabled == operation.enabled) {
            ++m_reportOperationsSucceeded;
            m_reports.setEnabled(operation.domain, operation.reference, operation.enabled);
            if (operation.enabled)
                disableAutoRefreshForReport();
            if (!operation.enabled) {
                m_savedReportReferences.removeAll(operation.domain + QLatin1Char('/') + operation.reference);
                persistReportPreferences();
            }
            continue;
        }
        Iec61850Client::ReportControlOptions options;
        options.reserve = report->reservationSupported;
        m_activeCorrelationId = nextCorrelationId(QStringLiteral("RCB"));
        m_reports.setPending(operation.domain, operation.reference, operation.enabled);
        setStatus(tr("正在%1 %2…").arg(operation.enabled ? tr("启用") : tr("停用"),
                                      report->displayReference));
        if (m_client.setReportEnabled(operation.domain, operation.reference, operation.enabled, options)) {
            appendEvent(QStringLiteral("report"), tr("报告"), m_statusText,
                        QStringLiteral("info"), {}, m_activeCorrelationId);
            emit reportsChanged();
            return;
        }
        const QString reason = tr("无法提交报告订阅请求");
        ++m_reportOperationsFailed;
        m_reports.setFailure(operation.domain, operation.reference, reason);
        setError(reason);
        m_activeCorrelationId.clear();
    }
    m_reportOperations.clear();
    m_reportOperationsActive = false;
    clearBusyFlag(BusyCommandPending);
    setStatus(tr("报告操作完成：成功 %1，失败 %2")
                  .arg(m_reportOperationsSucceeded).arg(m_reportOperationsFailed));
    const bool initialRead = std::exchange(m_reportRestoreInitialRead, false);
    emit reportsChanged();
    emit stateChanged();
    if (initialRead && connected())
        readVisiblePointsInternal(true);
}

bool Iec61850ClientController::triggerGeneralInterrogation(int row)
{
    if (!connected() || busy())
        return false;
    const auto *report = visibleReport(row);
    if (!report)
        return false;
    if (!report->controllable || !report->enabled) {
        setError(tr("请先启用所选报告控制块再触发 GI"));
        return false;
    }
    if (!m_onlineDiscoveryComplete || !m_modelMatchesRemote) {
        setError(tr("远端模型与所选 IED 不匹配，已拒绝完整性扫描"));
        return false;
    }
    m_activeCorrelationId = nextCorrelationId(QStringLiteral("GI"));
    if (!m_client.triggerGeneralInterrogation(report->domain, report->reference)) {
        m_activeCorrelationId.clear();
        setError(tr("无法提交完整性扫描请求"));
        return false;
    }
    m_errorText.clear();
    setBusyFlag(BusyCommandPending);
    setStatus(tr("正在触发 %1 的完整性扫描…").arg(report->displayReference));
    appendEvent(QStringLiteral("report"), tr("报告"), m_statusText,
                QStringLiteral("info"), {}, m_activeCorrelationId);
    emit stateChanged();
    return true;
}

void Iec61850ClientController::clearReportEntries()
{
    if (m_reportEntries.count() == 0)
        return;
    m_reportEntries.clear();
    emit reportsChanged();
    setStatus(tr("已清空报告条目"));
}

QString Iec61850ClientController::csvField(const QString &text)
{
    if (!text.contains(QLatin1Char(',')) && !text.contains(QLatin1Char('"'))
        && !text.contains(QLatin1Char('\n')) && !text.contains(QLatin1Char('\r'))) {
        return text;
    }
    QString escaped = text;
    escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QLatin1Char('"') + escaped + QLatin1Char('"');
}

bool Iec61850ClientController::writeCsv(const QUrl &fileUrl,
                                        const QVector<QStringList> &rows,
                                        const QString &what)
{
    if (!fileUrl.isLocalFile() || fileUrl.toLocalFile().isEmpty()) {
        setError(tr("请选择本地的 %1 文件").arg(what));
        return false;
    }
    const QString path = fileUrl.toLocalFile();
    // QSaveFile：写到一半失败不会留下半个文件，现场不至于拿到一份残缺的核对表。
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(tr("无法写入 %1：%2").arg(path, file.errorString()));
        return false;
    }
    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    // Excel 只有看到 BOM 才按 UTF-8 打开，否则中文描述会变成乱码。
    stream.setGenerateByteOrderMark(true);
    for (const QStringList &row : rows) {
        QStringList fields;
        fields.reserve(row.size());
        for (const QString &field : std::as_const(row))
            fields.append(csvField(field));
        stream << fields.join(QLatin1Char(',')) << "\r\n";
    }
    stream.flush();
    if (!file.commit()) {
        setError(tr("导出失败：%1").arg(file.errorString()));
        return false;
    }
    setStatus(tr("已导出%1 %2 行：%3")
                  .arg(what)
                  .arg(rows.size() > 0 ? rows.size() - 1 : 0)
                  .arg(QFileInfo(path).fileName()));
    return true;
}

bool Iec61850ClientController::exportPoints(const QUrl &fileUrl)
{
    QVector<QStringList> rows;
    rows.append({tr("描述"), tr("对象引用"), QStringLiteral("FC"), QStringLiteral("CDC"),
                 tr("基本类型"), tr("单位"), tr("当前值"), tr("装置品质"), tr("装置时标"),
                 tr("时标时钟"), tr("本机读取结果"), tr("本地接收时间"), tr("变位次数"),
                 tr("最近变位时间"), tr("上一次值")});
    for (int row = 0; row < m_pointFilter.rowCount(); ++row) {
        const auto *point = visiblePoint(row);
        if (!point)
            continue;
        const QModelIndex source =
            m_points.index(m_pointFilter.mapToSource(m_pointFilter.index(row, 0)).row(), 0);
        rows.append({
            point->name,
            point->reference,
            point->fc,
            point->cdc,
            point->basicType,
            point->unit,
            source.data(Iec61850PointModel::ValueRole).toString(),
            Iec61850PointModel::deviceQualityText(point->deviceQuality),
            point->deviceTime && point->deviceTime->absoluteUtc.isValid()
                ? point->deviceTime->absoluteUtc.toLocalTime()
                      .toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"))
                : QStringLiteral("—"),
            Iec61850PointModel::deviceTimeWarning(point->deviceTime) ? tr("时钟异常") : QStringLiteral("—"),
            source.data(Iec61850PointModel::QualityRole).toString(),
            // 导出是留档用途：带上日期，避免跨天记录无法定位。
            point->updatedAt.isValid()
                ? point->updatedAt.toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"))
                : QStringLiteral("—"),
            QString::number(point->changeCount),
            point->lastChangeAt.isValid()
                ? point->lastChangeAt.toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"))
                : QStringLiteral("—"),
            source.data(Iec61850PointModel::PreviousValueRole).toString()});
    }
    if (rows.size() <= 1) {
        setError(tr("当前分类没有可导出的点"));
        return false;
    }
    return writeCsv(fileUrl, rows, tr("点表"));
}

bool Iec61850ClientController::exportReportEntries(const QUrl &fileUrl)
{
    QVector<QStringList> rows;
    rows.append({tr("装置时标"), tr("本地接收时间"), tr("成员引用"), tr("值"),
                 tr("上送原因"), QStringLiteral("SqNum"), tr("缓冲溢出")});
    for (int index = 0; index < m_reportEntries.count(); ++index) {
        const auto *entry = m_reportEntries.row(index);
        if (!entry)
            continue;
        rows.append({
            entry->deviceTime.isValid()
                ? entry->deviceTime.toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"))
                : QStringLiteral("—"),
            entry->receivedAt.isValid()
                ? entry->receivedAt.toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"))
                : QStringLiteral("—"),
            entry->reference,
            entry->value,
            Iec61850ReportEntryModel::reasonText(entry->reasonCode),
            entry->hasSequenceNumber ? QString::number(entry->sequenceNumber)
                                     : QStringLiteral("—"),
            entry->bufferOverflow ? tr("是") : tr("否")});
    }
    if (rows.size() <= 1) {
        setError(tr("还没有收到报告条目，无法导出"));
        return false;
    }
    return writeCsv(fileUrl, rows, tr("报告条目"));
}

void Iec61850ClientController::copyToClipboard(const QString &text) const
{
    if (QClipboard *clipboard = QGuiApplication::clipboard())
        clipboard->setText(text);
}

bool Iec61850ClientController::requestClose()
{
    disconnectFromIed();
    return true;
}

void Iec61850ClientController::setError(const PowerComm::Error &error, const QString &message)
{
    m_errorText = message.isEmpty() ? error.message : message;
    appendEvent(QStringLiteral("error"), tr("异常"), m_errorText,
                QStringLiteral("error"), errorDetail(error));
    emit messageChanged();
}

void Iec61850ClientController::setError(const QString &message, const QString &correlationId)
{
    m_errorText = message;
    appendEvent(QStringLiteral("error"), tr("异常"), message, QStringLiteral("error"),
                {}, correlationId);
    emit messageChanged();
}

void Iec61850ClientController::setStatus(const QString &message)
{
    m_statusText = message;
    emit messageChanged();
}
