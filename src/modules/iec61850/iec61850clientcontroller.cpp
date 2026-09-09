#include "iec61850clientcontroller.h"

#include <QCoreApplication>
#include <QEvent>
#include <QFileInfo>
#include <QHostAddress>
#include <QNetworkInterface>
#include <QSet>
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

namespace {

QString logicalNodeName(const PowerComm::Data::SclLogicalNodeInfo &node)
{
    return node.prefix + node.lnClass + node.inst;
}

QString pathWithSeparator(QString value, QChar separator)
{
    value.replace(QLatin1Char('.'), separator);
    return value;
}

int categoryOf(const QString &fc, const QString &cdc = {})
{
    const QString upperFc = fc.toUpper();
    const QString upperCdc = cdc.toUpper();
    if (upperFc == QLatin1String("ST"))
        return Iec61850PointRow::TeleSignal;
    if (upperFc == QLatin1String("MX"))
        return Iec61850PointRow::Telemetry;
    if (upperFc == QLatin1String("SP") || upperFc == QLatin1String("SG")
        || upperCdc == QLatin1String("APC")) {
        return Iec61850PointRow::TeleAdjust;
    }
    if (upperFc == QLatin1String("CO"))
        return Iec61850PointRow::TeleControl;
    return -1;
}

bool ignoredAttribute(const SclDataAttributeInfo &attribute)
{
    const QString type = attribute.basicType.toUpper();
    const QString leaf = attribute.path.section(QLatin1Char('.'), -1).toLower();
    return type == QLatin1String("STRUCT") || type == QLatin1String("QUALITY")
        || type == QLatin1String("TIMESTAMP") || type == QLatin1String("ENTRYTIME")
        || leaf == QLatin1String("q") || leaf == QLatin1String("t");
}

bool isPrimaryPointAttribute(int category, const SclDataAttributeInfo &attribute)
{
    if (ignoredAttribute(attribute))
        return false;
    const QString path = attribute.path.toLower();
    if (category == Iec61850PointRow::TeleSignal)
        return path.endsWith(QLatin1String("stval"))
            || path.endsWith(QLatin1String("general"));
    if (category == Iec61850PointRow::TeleControl)
        return path.endsWith(QLatin1String("ctlval"));
    if (category == Iec61850PointRow::TeleAdjust)
        return path.endsWith(QLatin1String("setval"))
            || path.endsWith(QLatin1String("ctlval"));
    return true;
}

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

} // namespace

Iec61850ClientController::Iec61850ClientController(QObject *parent)
    : QObject(parent), m_iedFilter(this), m_pointFilter(this), m_log(this)
{
    QCoreApplication::instance()->installEventFilter(this);
    m_iedFilter.setSourceModel(&m_ieds);
    m_pointFilter.setSourceModel(&m_points);
    m_pointFilter.setCategory(m_category);
    m_log.setProtocolDisplayName(QStringLiteral("IEC 61850 Client"));
    m_refreshTimer.setInterval(1000);
    m_localAddressOptions.append(QString::fromUtf8(QT_TR_NOOP("自动选择出口网卡")));
    for (const QNetworkInterface &networkInterface : QNetworkInterface::allInterfaces()) {
        if (!networkInterface.flags().testFlag(QNetworkInterface::IsUp)
            || networkInterface.flags().testFlag(QNetworkInterface::IsLoopBack)) {
            continue;
        }
        for (const QNetworkAddressEntry &entry : networkInterface.addressEntries()) {
            if (entry.ip().protocol() != QAbstractSocket::IPv4Protocol)
                continue;
            const QString address = entry.ip().toString();
            if (!m_localAddressOptions.contains(address))
                m_localAddressOptions.append(address);
        }
    }

    connect(&m_loadWatcher, &QFutureWatcher<LoadResult>::finished, this, [this] {
        clearBusyFlag(BusyLoading);
        applyLoadResult(m_loadWatcher.result());
        emit loadingChanged();
        emit stateChanged();
    });
    connect(&m_refreshTimer, &QTimer::timeout, this, [this] {
        if (m_autoRefresh && connected() && !busy())
            readVisiblePoints();
    });
    connect(&m_client, &Iec61850Client::stateChanged, this,
            [this](Iec61850Client::State state) {
        if (state == Iec61850Client::Associated) {
            m_errorText.clear();
            setStatus(tr("MMS 关联成功，正在浏览远端模型…"));
            appendEvent(QStringLiteral("association"), tr("关联"), m_statusText);
            startOnlineDiscovery();
        } else if (state == Iec61850Client::Disconnected) {
            clearBusyFlag(BusyDiscovering);
            m_onlineDiscoveryComplete = false;
            clearBusyFlag(BusyCommandPending);
            m_pendingDomains.clear();
            clearReadQueue();
            clearControlState();
            m_reports.clearEnabled();
            m_points.markAllStale();
            m_refreshTimer.stop();
            if (m_statusText.isEmpty() || m_statusText.contains(tr("正在")))
                setStatus(tr("连接已断开，保留最后一次模型快照"));
        }
        emit stateChanged();
    });
    connect(&m_client, &Iec61850Client::eventOccurred, this,
             [this](const QString &event) {
        const auto containsKeyword = [&event](const QString &source,
                                               const QString &translated) {
            return event.contains(source, Qt::CaseInsensitive)
                || event.contains(translated, Qt::CaseInsensitive);
        };
        const bool error = containsKeyword(QStringLiteral("错误"), tr("错误"))
            || containsKeyword(QStringLiteral("失败"), tr("失败"))
            || containsKeyword(QStringLiteral("超时"), tr("超时"))
            || containsKeyword(QStringLiteral("异常"), tr("异常"));
        appendEvent(QStringLiteral("protocol"), tr("协议"), event,
                    error ? QStringLiteral("error") : QStringLiteral("info"));
        if (error) {
            m_errorText = event;
            emit messageChanged();
        }
    });
    connect(&m_client, &Iec61850Client::nameListReceived, this,
            [this](const QString &domain, const QStringList &names,
                   const PowerComm::Error &error) {
        if (error) {
            clearBusyFlag(BusyDiscovering);
            setError(error.message);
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
    connect(&m_client, &Iec61850Client::valueRead, this,
            [this](const QString &domain, const QString &item, const QVariant &value,
                   const PowerComm::Error &error) {
        const QString reference = domain + QLatin1Char('/') + item;
        if (error) {
            m_points.setReadFailed(domain, reference);
            appendEvent(QStringLiteral("read"), tr("读取"),
                        tr("读取 %1 失败：%2").arg(reference, error.message),
                        QStringLiteral("error"));
        } else {
            m_points.setValue(domain, reference, value, QDateTime::currentDateTimeUtc());
            appendEvent(QStringLiteral("read"), tr("读取"),
                        tr("读取 %1 = %2").arg(reference,
                            Iec61850PointModel::valueText(value)));
            emit pointsChanged();
        }
        m_activeReadReference.clear();
        startNextRead();
    });
    connect(&m_client, &Iec61850Client::writeFinished, this,
            [this](const QString &domain, const QString &item,
                   const PowerComm::Error &error) {
        clearBusyFlag(BusyCommandPending);
        if (error)
            setError(tr("写入 %1/%2 失败：%3").arg(domain, item, error.message));
        else {
            m_errorText.clear();
            setStatus(tr("写入 %1/%2 成功，正在回读确认").arg(domain, item));
            m_readQueue.enqueue({domain, item});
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
            setError(tr("控制 %1/%2 失败：%3").arg(domain, object, error.message));
        } else if (action == Iec61850Client::ControlAction::Select) {
            m_errorText.clear();
            m_selectedControls.insert(key, {m_pendingControl.command,
                                           m_pendingControl.selectMode,
                                           QDateTime::currentDateTime().addSecs(10)});
            if (m_pendingControl.operateAfterSelect) {
                const auto command = m_pendingControl.command;
                const auto selectMode = m_pendingControl.selectMode;
                m_pendingControl.operateAfterSelect = false;
                if (!m_client.control(domain, object,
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
            }
        } else {
            m_errorText.clear();
            if (action == Iec61850Client::ControlAction::Operate)
                m_selectedControls.remove(key);
            clearBusyFlag(BusyCommandPending);
            m_pendingControl = {};
            setStatus(tr("控制 %1/%2 已由设备受理").arg(domain, object));
        }
        emit stateChanged();
    });
    connect(&m_client, &Iec61850Client::reportControlFinished, this,
            [this](const QString &domain, const QString &reference,
                   Iec61850Client::ReportControlAction action,
                   const PowerComm::Error &error) {
        clearBusyFlag(BusyCommandPending);
        if (error) {
            setError(tr("报告控制 %1/%2 失败：%3").arg(domain, reference, error.message));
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
            emit reportsChanged();
        }
        emit stateChanged();
    });
    connect(&m_client, &Iec61850Client::reportReceived, this,
            [this](const QString &dataset,
                   const QVector<PowerComm::Iec61850::ReportItem> &items,
                   const PowerComm::Iec61850::ReportMetadata &metadata) {
        const QDateTime receivedAt = QDateTime::currentDateTimeUtc();
        for (const auto &item : items) {
            if (!item.ok || item.ref.isEmpty())
                continue;
            const int separator = item.ref.indexOf(QLatin1Char('/'));
            if (separator > 0)
                m_points.setValue(item.ref.left(separator), item.ref, item.value, receivedAt);
        }
        m_reports.markUpdated(metadata.reportId, receivedAt);
        appendEvent(QStringLiteral("report"), tr("报告"),
                    tr("收到 %1 · %2 个数据项 · SqNum %3")
                        .arg(dataset).arg(items.size()).arg(metadata.sequenceNumber));
        emit pointsChanged();
        emit reportsChanged();
    });
    connect(&m_client, &Iec61850Client::frameSent, this,
            [this](const QByteArray &raw) { appendFrame(raw, true); });
    connect(&m_client, &Iec61850Client::frameReceived, this,
            [this](const QByteArray &raw) { appendFrame(raw, false); });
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
    return m_iedAddresses.value(currentIedName(), m_connectedAddress);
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
    m_pointFilter.setCategory(category);
    emit filterChanged();
}

void Iec61850ClientController::setAutoRefresh(bool enabled)
{
    if (m_autoRefresh == enabled)
        return;
    m_autoRefresh = enabled;
    if (enabled && connected())
        m_refreshTimer.start();
    else
        m_refreshTimer.stop();
    emit autoRefreshChanged();
}

void Iec61850ClientController::openModel(const QUrl &fileUrl)
{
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
    m_onlineVariables.clear();
    m_onlineDiscoveryComplete = false;
    m_modelMatchesRemote = true;
    m_iedAddresses.clear();
    for (const auto &ied : result.addresses) {
        for (const auto &accessPoint : ied.accessPoints) {
            const QString address = !accessPoint.ip.isEmpty() ? accessPoint.ip : accessPoint.ipB;
            if (!address.isEmpty()) {
                m_iedAddresses.insert(ied.name, address);
                break;
            }
        }
    }
    QVector<Iec61850IedRow> rows;
    rows.reserve(m_document.ieds.size());
    for (const auto &ied : m_document.ieds) {
        rows.append({ied.name, ied.desc.isEmpty() ? ied.type : ied.desc,
                     ied.manufacturer, m_iedAddresses.value(ied.name)});
    }
    m_ieds.setRows(std::move(rows));
    m_selectedIed = m_document.ieds.isEmpty() ? -1 : 0;
    rebuildPoints();
    rebuildReports();
    m_errorText.clear();
    setStatus(tr("已加载 %1 · %2 个 IED").arg(fileName()).arg(iedCount()));
    appendEvent(QStringLiteral("model"), tr("模型"), m_statusText);
    emit modelChanged();
    emit selectionChanged();
    emit messageChanged();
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
    if (hasModel())
        rebuildPoints();
    rebuildReports();
    setStatus(tr("已选择 %1，四遥数据已切换").arg(currentIedName()));
    emit selectionChanged();
    return true;
}

void Iec61850ClientController::setIedSearchText(const QString &text)
{
    m_iedFilter.setSearchText(text);
    emit modelChanged();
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
    case 5: filterColumn = Iec61850PointFilterModel::QualityColumn; break;
    case 6: filterColumn = Iec61850PointFilterModel::TimeColumn; break;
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
    if (connected() || connecting())
        return false;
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
    m_connectedAddress = parsedAddress.toString();
    m_connectedPort = parsedPort;
    m_errorText.clear();
    setStatus(tr("正在连接 %1:%2…").arg(m_connectedAddress).arg(m_connectedPort));
    appendEvent(QStringLiteral("association"), tr("关联"), m_statusText);
    m_client.connectTo(m_connectedAddress, m_connectedPort);
    emit stateChanged();
    emit selectionChanged();
    return true;
}

void Iec61850ClientController::disconnectFromIed()
{
    m_client.disconnect();
    setStatus(tr("连接已断开，保留最后一次模型快照"));
    appendEvent(QStringLiteral("association"), tr("关联"), m_statusText);
    emit stateChanged();
}

void Iec61850ClientController::rebuildPoints()
{
    QVector<Iec61850PointRow> rows;
    if (m_selectedIed >= 0 && m_selectedIed < m_document.ieds.size()) {
        const SclIedModel &ied = m_document.ieds.at(m_selectedIed);
        for (const auto &accessPoint : ied.accessPoints) {
            for (const auto &logicalDevice : accessPoint.logicalDevices) {
                const QString domain = logicalDevice.name.isEmpty()
                    ? ied.name + logicalDevice.inst : logicalDevice.name;
                for (const auto &logicalNode : logicalDevice.logicalNodes) {
                    const QString lnName = logicalNodeName(logicalNode);
                    for (const auto &object : logicalNode.dataObjects) {
                        for (const auto &attribute : object.attributes) {
                            const int category = categoryOf(attribute.fc, object.cdc);
                            if (category < 0 || !isPrimaryPointAttribute(category, attribute))
                                continue;
                            Iec61850PointRow row;
                            row.iedName = ied.name;
                            row.accessPoint = domain;
                            row.name = pointDescription(lnName, object, attribute);
                            row.fc = attribute.fc;
                            row.basicType = attribute.basicType;
                            row.cdc = object.cdc;
                            row.category = Iec61850PointRow::Category(category);
                            const QString objectPath = pathWithSeparator(object.name, QLatin1Char('$'));
                            const QString attributePath = pathWithSeparator(attribute.path, QLatin1Char('$'));
                            const QString item = lnName + QLatin1Char('$') + attribute.fc
                                + QLatin1Char('$') + objectPath + QLatin1Char('$') + attributePath;
                            row.reference = domain + QLatin1Char('/') + item;
                            row.displayReference = displayReference(domain, item);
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
    m_points.setRows(std::move(rows));
    m_treeRowsDirty = true;
    m_pointFilter.setCategory(m_category);
    emit pointsChanged();
    emit filterChanged();
}

void Iec61850ClientController::rebuildReports()
{
    QVector<Iec61850ClientReportRow> rows;
    if (m_selectedIed >= 0 && m_selectedIed < m_document.ieds.size()) {
        const QString iedName = m_document.ieds.at(m_selectedIed).name;
        for (const auto &report : m_document.reportControls) {
            if (report.iedName != iedName)
                continue;
            const QString domain = report.iedName + report.ldInst;
            const QString group = report.buffered ? QStringLiteral("BR")
                                                  : QStringLiteral("RP");
            Iec61850ClientReportRow row;
            row.domain = domain;
            row.reference = report.logicalNode + QLatin1Char('$') + group
                + QLatin1Char('$') + report.name;
            row.displayReference = domain + QLatin1Char('/') + report.logicalNode
                + QLatin1Char('.') + group + QLatin1Char('.') + report.name;
            row.kind = report.buffered ? QStringLiteral("BRCB") : QStringLiteral("URCB");
            row.dataset = report.dataSet;
            row.triggerOptions = report.triggerOptions;
            row.reportId = report.reportId;
            if (m_onlineDiscoveryComplete) {
                const QStringList variables = m_onlineVariables.value(domain);
                if (!variables.contains(row.reference + QStringLiteral("$RptEna")))
                    continue;
                row.reservationSupported = variables.contains(
                    row.reference + (report.buffered ? QStringLiteral("$ResvTms")
                                                     : QStringLiteral("$Resv")));
            }
            rows.append(std::move(row));
        }
    }
    m_reports.setRows(std::move(rows));
    emit reportsChanged();
}

void Iec61850ClientController::startOnlineDiscovery()
{
    setBusyFlag(BusyDiscovering);
    m_onlineDiscoveryComplete = false;
    m_modelMatchesRemote = true;
    m_pendingDomains.clear();
    m_activeDomain.clear();
    m_onlineVariables.clear();
    m_discoveredPoints.clear();
    if (!m_client.requestNameList()) {
        clearBusyFlag(BusyDiscovering);
        setError(tr("无法启动远端模型浏览"));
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
        if (category == Iec61850PointRow::Telemetry
            && (leaf == QLatin1String("q") || leaf == QLatin1String("t"))) {
            continue;
        }
        if ((category == Iec61850PointRow::TeleSignal
             && leaf != QLatin1String("stval") && leaf != QLatin1String("general"))
            || (category == Iec61850PointRow::TeleControl
                && leaf != QLatin1String("ctlval"))
            || (category == Iec61850PointRow::TeleAdjust
                && leaf != QLatin1String("setval") && leaf != QLatin1String("ctlval"))) {
            continue;
        }
        const QString reference = domain + QLatin1Char('/') + item;
        if (discoveredReferences.contains(reference))
            continue;
        discoveredReferences.insert(reference);
        Iec61850PointRow row;
        row.iedName = currentIedName();
        row.accessPoint = domain;
        row.name = QStringLiteral("—");
        row.reference = reference;
        row.displayReference = displayReference(domain, item);
        row.fc = fc;
        row.cdc = QStringLiteral("—");
        row.category = Iec61850PointRow::Category(category);
        m_discoveredPoints.append(std::move(row));
    }
}

void Iec61850ClientController::finishOnlineDiscovery()
{
    clearBusyFlag(BusyDiscovering);
    m_onlineDiscoveryComplete = true;
    if (!hasModel()) {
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
        emit pointsChanged();
        emit filterChanged();
    } else {
        reconcileOnlineModel();
    }
    if (m_modelMatchesRemote) {
        m_errorText.clear();
        setStatus(tr("远端模型浏览完成 · %1 个四遥点").arg(pointCount()));
        appendEvent(QStringLiteral("model"), tr("模型"), m_statusText);
    }
    emit stateChanged();
    if (m_modelMatchesRemote) {
        readVisiblePoints();
        if (m_autoRefresh)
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
        expectedDomains.insert(point->accessPoint);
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

    QVector<Iec61850PointRow> matchedRows;
    QVector<Iec61850PointRow> diagnosticRows;
    matchedRows.reserve(engineeringPoints.size());
    diagnosticRows.reserve(m_discoveredPoints.size());
    int matchedPointCount = 0;
    for (const auto &discovered : std::as_const(m_discoveredPoints)) {
        if (domainMatched && !expectedDomains.contains(discovered.accessPoint))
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
            row.category = existing->category;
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
    bool reportMatched = false;
    for (int index = 0; index < m_reports.rowCount(); ++index) {
        const auto *report = m_reports.row(index);
        if (report && m_onlineVariables.value(report->domain).contains(
                          report->reference + QStringLiteral("$RptEna"))) {
            reportMatched = true;
            break;
        }
    }
    rebuildReports();
    m_modelMatchesRemote = domainMatched
        && (engineeringPoints.isEmpty()
                ? reportMatched : matchedPointCount == engineeringPoints.size());
    if (!m_modelMatchesRemote) {
        setError(tr("远端模型与所选 IED 不匹配；已禁止写入、遥控和报告控制"));
    }
    emit pointsChanged();
    emit filterChanged();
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
    m_readQueue.enqueue({point->reference.left(separator), point->reference.mid(separator + 1)});
    if (!hasModel() || m_modelMatchesRemote)
        m_errorText.clear();
    setStatus(tr("正在读取 %1…").arg(point->displayReference));
    startNextRead();
    return true;
}

bool Iec61850ClientController::readVisiblePoints()
{
    if (!connected() || busy())
        return false;
    for (int row = 0; row < m_pointFilter.rowCount(); ++row) {
        const auto *point = visiblePoint(row);
        if (!point)
            continue;
        const int separator = point->reference.indexOf(QLatin1Char('/'));
        if (separator > 0)
            m_readQueue.enqueue({point->reference.left(separator),
                                 point->reference.mid(separator + 1)});
    }
    if (m_readQueue.isEmpty()) {
        setStatus(tr("当前分类没有可读取的点"));
        return false;
    }
    if (!hasModel() || m_modelMatchesRemote)
        m_errorText.clear();
    setStatus(tr("正在读取 %1 个%2点…")
              .arg(m_readQueue.size()).arg(categoryLabel(m_category)));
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
    const auto request = m_readQueue.dequeue();
    m_activeReadReference = request.first + QLatin1Char('/') + request.second;
    if (!m_client.readVariable(request.first, request.second)) {
        m_activeReadReference.clear();
        setError(tr("无法提交读取请求 %1/%2").arg(request.first, request.second));
        clearReadQueue();
    }
    emit stateChanged();
}

void Iec61850ClientController::finishReadQueue()
{
    if (m_activeReadReference.isEmpty()) {
        setStatus(tr("%1数据读取完成").arg(categoryLabel(m_category)));
        emit stateChanged();
    }
}

void Iec61850ClientController::clearReadQueue()
{
    m_readQueue.clear();
    m_activeReadReference.clear();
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
        if (numberOk && std::isfinite(number)) {
            *ok = true;
            return number;
        }
        *error = tr("%1 需要有限数值").arg(basicType);
        return {};
    }

    if (type.endsWith(QLatin1Char('U')) || type == QLatin1String("UNSIGNED")) {
        bool integerOk = false;
        const qulonglong integer = value.toULongLong(&integerOk);
        if (integerOk && integer <= std::numeric_limits<quint32>::max()) {
            *ok = true;
            return QVariant::fromValue(static_cast<quint32>(integer));
        }
        *error = tr("%1 需要 0 到 4294967295 之间的整数").arg(basicType);
        return {};
    }

    if (type.startsWith(QLatin1String("INT")) || type == QLatin1String("ENUM")
        || type == QLatin1String("CODEDENUM")) {
        bool integerOk = false;
        const qlonglong integer = value.toLongLong(&integerOk);
        if (integerOk && integer >= std::numeric_limits<qint32>::min()
            && integer <= std::numeric_limits<qint32>::max()) {
            *ok = true;
            return QVariant::fromValue(static_cast<qint32>(integer));
        }
        *error = tr("%1 需要 32 位整数").arg(basicType);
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
    if (hasModel() && !m_modelMatchesRemote) {
        setError(tr("远端模型与所选 IED 不匹配，已拒绝写入"));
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
    if (!m_client.writeVariable(domain, item, value)) {
        setError(tr("无法提交写入请求"));
        return false;
    }
    m_errorText.clear();
    setBusyFlag(BusyCommandPending);
    setStatus(tr("正在写入 %1…").arg(point->displayReference));
    emit stateChanged();
    return true;
}

bool Iec61850ClientController::operatePoint(int visibleRow, bool value, bool selectOnly,
                                            int valueKindOverride)
{
    if (!connected() || busy())
        return false;
    const auto *point = visiblePoint(visibleRow);
    if (!point || point->category != Iec61850PointRow::TeleControl) {
        setError(tr("请选择遥控点"));
        return false;
    }
    if (hasModel() && !m_modelMatchesRemote) {
        setError(tr("远端模型与所选 IED 不匹配，已拒绝遥控"));
        return false;
    }
    const int separator = point->reference.indexOf(QLatin1Char('/'));
    if (separator <= 0)
        return false;
    const QString domain = point->reference.left(separator);
    QString object = point->reference.mid(separator + 1);
    if (object.endsWith(QLatin1String("$ctlVal"), Qt::CaseInsensitive))
        object.chop(7);
    const QStringList objectParts = object.split(QLatin1Char('$'), Qt::SkipEmptyParts);
    if (objectParts.size() < 3)
        return false;
    object = objectParts.mid(0, 3).join(QLatin1Char('$'));
    Iec61850Client::ControlCommand command;
    const bool knownDoublePoint = point->cdc.compare(
        QLatin1String("DPC"), Qt::CaseInsensitive) == 0
        || point->basicType.compare(QLatin1String("DBPOS"), Qt::CaseInsensitive) == 0;
    const bool knownBoolean = point->cdc.compare(
        QLatin1String("SPC"), Qt::CaseInsensitive) == 0
        || point->basicType.compare(QLatin1String("BOOLEAN"), Qt::CaseInsensitive) == 0;
    if (!knownDoublePoint && !knownBoolean && valueKindOverride < 0) {
        setError(tr("在线模型没有提供控制值类型，请选择 SPC Boolean 或 DPC 双点"));
        return false;
    }
    const bool doublePoint = valueKindOverride >= 0
        ? valueKindOverride == 1 : knownDoublePoint;
    if (doublePoint) {
        command.value = value ? 2 : 1;
        command.valueKind = Iec61850Client::ControlValueKind::DoublePoint;
    } else {
        command.value = value;
        command.valueKind = Iec61850Client::ControlValueKind::Boolean;
    }
    command.originIdentifier = QByteArrayLiteral("PowerCommTools");
    command.controlNumber = ++m_controlNumber;
    command.timestamp = QDateTime::currentDateTimeUtc();
    command.interlockCheck = true;

    const QString key = domain + QLatin1Char('/') + object;
    const bool selectionRequired = controlRequiresSelection(domain, object);
    const auto selectMode = controlSelectMode(domain, object);
    if (selectOnly) {
        if (!selectionRequired) {
            setStatus(tr("当前对象是直接控制模型，不需要 Select"));
            return false;
        }
        return submitControl(domain, object, Iec61850Client::ControlAction::Select,
                             command, selectMode, false);
    }

    auto selected = m_selectedControls.find(key);
    if (selected != m_selectedControls.end()
        && selected->expiresAt <= QDateTime::currentDateTime()) {
        m_selectedControls.erase(selected);
        selected = m_selectedControls.end();
    }
    if (selectionRequired && selected != m_selectedControls.end()
        && selected->command.value == command.value
        && selected->command.valueKind == command.valueKind) {
        return submitControl(domain, object, Iec61850Client::ControlAction::Operate,
                             selected->command, selected->selectMode, false);
    }
    if (selectionRequired) {
        return submitControl(domain, object, Iec61850Client::ControlAction::Select,
                             command, selectMode, true);
    }
    return submitControl(domain, object, Iec61850Client::ControlAction::Operate,
                         command, selectMode, false);
}

bool Iec61850ClientController::submitControl(
    const QString &domain, const QString &object,
    Iec61850Client::ControlAction action,
    const Iec61850Client::ControlCommand &command,
    Iec61850Client::SelectMode selectMode, bool operateAfterSelect)
{
    if (!m_client.control(domain, object, action, command, selectMode)) {
        setError(tr("无法提交遥控请求"));
        return false;
    }
    m_pendingControl = {domain, object, command, selectMode, operateAfterSelect};
    setBusyFlag(BusyCommandPending);
    m_errorText.clear();
    setStatus(tr("正在%1 %2/%3…")
                  .arg(action == Iec61850Client::ControlAction::Select
                           ? tr("选择") : tr("执行"), domain, object));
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

void Iec61850ClientController::clearControlState()
{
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
            {QStringLiteral("fc"), point->fc},
            {QStringLiteral("cdc"), point->cdc},
            {QStringLiteral("type"), point->basicType},
            {QStringLiteral("value"), Iec61850PointModel::valueText(point->value)},
            {QStringLiteral("quality"), Iec61850PointModel::qualityText(point->quality)},
            {QStringLiteral("updated"), point->updatedAt.isValid()
                 ? point->updatedAt.toLocalTime().toString(QStringLiteral("HH:mm:ss.zzz"))
                 : QStringLiteral("—")}};
}

bool Iec61850ClientController::setReportEnabled(int row, bool enabled)
{
    if (!connected() || busy())
        return false;
    const auto *report = m_reports.row(row);
    if (!report)
        return false;
    if (hasModel() && !m_modelMatchesRemote) {
        setError(tr("远端模型与所选 IED 不匹配，已拒绝报告控制"));
        return false;
    }
    Iec61850Client::ReportControlOptions options;
    options.reserve = report->reservationSupported;
    if (!m_client.setReportEnabled(report->domain, report->reference, enabled, options)) {
        setError(tr("无法提交报告订阅请求"));
        return false;
    }
    m_errorText.clear();
    setBusyFlag(BusyCommandPending);
    setStatus(tr("正在%1 %2…").arg(enabled ? tr("启用") : tr("停用"),
                                  report->displayReference));
    emit stateChanged();
    return true;
}

bool Iec61850ClientController::triggerGeneralInterrogation(int row)
{
    if (!connected() || busy())
        return false;
    const auto *report = m_reports.row(row);
    if (!report)
        return false;
    if (!report->enabled) {
        setError(tr("请先启用所选报告控制块再触发 GI"));
        return false;
    }
    if (hasModel() && !m_modelMatchesRemote) {
        setError(tr("远端模型与所选 IED 不匹配，已拒绝完整性扫描"));
        return false;
    }
    if (!m_client.triggerGeneralInterrogation(report->domain, report->reference)) {
        setError(tr("无法提交完整性扫描请求"));
        return false;
    }
    m_errorText.clear();
    setBusyFlag(BusyCommandPending);
    setStatus(tr("正在触发 %1 的完整性扫描…").arg(report->displayReference));
    emit stateChanged();
    return true;
}

bool Iec61850ClientController::requestClose()
{
    disconnectFromIed();
    return true;
}

void Iec61850ClientController::appendEvent(const QString &categoryKey,
                                           const QString &categoryLabel,
                                           const QString &summary,
                                           const QString &severity,
                                           const QString &detail)
{
    CommunicationEventRecord record;
    record.observedAtUtc = QDateTime::currentDateTimeUtc();
    record.protocol = QStringLiteral("IEC61850");
    record.channelId = currentIedName().isEmpty() ? m_connectedAddress : currentIedName();
    record.localEndpoint = m_client.localAddress();
    record.remoteEndpoint = m_connectedAddress.isEmpty()
        ? QString() : QStringLiteral("%1:%2").arg(m_connectedAddress).arg(m_connectedPort);
    record.severity = severity;
    record.categoryKey = categoryKey;
    record.categoryLabel = categoryLabel;
    record.summary = summary;
    record.detail = detail;
    m_log.enqueueEvent(std::move(record));
}

void Iec61850ClientController::appendFrame(const QByteArray &raw, bool sent)
{
    ProtocolFrameRecord record;
    record.observedAtUtc = QDateTime::currentDateTimeUtc();
    record.protocol = QStringLiteral("IEC61850");
    record.channelId = currentIedName().isEmpty() ? m_connectedAddress : currentIedName();
    record.localEndpoint = m_client.localAddress();
    record.remoteEndpoint = m_connectedAddress.isEmpty()
        ? QString() : QStringLiteral("%1:%2").arg(m_connectedAddress).arg(m_connectedPort);
    record.direction = sent ? QStringLiteral("tx") : QStringLiteral("rx");
    record.layerKey = QStringLiteral("mms");
    record.layerLabel = QStringLiteral("MMS");
    record.functionKey = QStringLiteral("raw");
    record.functionLabel = tr("原始报文");
    record.summary = tr("%1 · %2 字节").arg(sent ? tr("发送") : tr("接收")).arg(raw.size());
    record.rawBytes = raw;
    record.originalByteCount = raw.size();
    m_log.enqueueFrame(std::move(record));
}

void Iec61850ClientController::setError(const QString &message)
{
    m_errorText = message;
    appendEvent(QStringLiteral("error"), tr("异常"), message, QStringLiteral("error"));
    emit messageChanged();
}

void Iec61850ClientController::setStatus(const QString &message)
{
    m_statusText = message;
    emit messageChanged();
}
