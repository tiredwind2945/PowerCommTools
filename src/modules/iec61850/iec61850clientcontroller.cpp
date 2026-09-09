#include "iec61850clientcontroller.h"

#include <QFileInfo>
#include <QHostAddress>
#include <QNetworkInterface>
#include <QSet>
#include <QtConcurrentRun>

#include <algorithm>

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
    m_iedFilter.setSourceModel(&m_ieds);
    m_pointFilter.setSourceModel(&m_points);
    m_pointFilter.setCategory(m_category);
    m_log.setProtocolDisplayName(QStringLiteral("IEC 61850 Client"));
    m_refreshTimer.setInterval(1000);
    m_localAddressOptions.append(tr("自动选择出口网卡"));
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
        m_loading = false;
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
            m_discovering = false;
            m_commandPending = false;
            m_pendingDomains.clear();
            clearReadQueue();
            m_refreshTimer.stop();
            if (m_statusText.isEmpty() || m_statusText.contains(tr("正在")))
                setStatus(tr("连接已断开，保留最后一次模型快照"));
        }
        emit stateChanged();
    });
    connect(&m_client, &Iec61850Client::eventOccurred, this,
            [this](const QString &event) {
        appendEvent(QStringLiteral("protocol"), tr("协议"), event);
    });
    connect(&m_client, &Iec61850Client::nameListReceived, this,
            [this](const QString &domain, const QStringList &names,
                   const PowerComm::Error &error) {
        if (error) {
            m_discovering = false;
            setError(error.message);
            emit stateChanged();
            return;
        }
        if (domain.isEmpty()) {
            m_pendingDomains = names;
            if (m_pendingDomains.isEmpty()) {
                m_discovering = false;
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
        m_commandPending = false;
        if (error)
            setError(tr("写入 %1/%2 失败：%3").arg(domain, item, error.message));
        else {
            setStatus(tr("写入 %1/%2 成功，正在回读确认").arg(domain, item));
            m_readQueue.enqueue({domain, item});
            startNextRead();
        }
        emit stateChanged();
    });
    connect(&m_client, &Iec61850Client::controlFinished, this,
            [this](const QString &domain, const QString &object,
                   Iec61850Client::ControlAction action, const PowerComm::Error &error) {
        Q_UNUSED(action)
        m_commandPending = false;
        if (error)
            setError(tr("控制 %1/%2 失败：%3").arg(domain, object, error.message));
        else
            setStatus(tr("控制 %1/%2 已由设备受理").arg(domain, object));
        emit stateChanged();
    });
    connect(&m_client, &Iec61850Client::reportControlFinished, this,
            [this](const QString &domain, const QString &reference,
                   Iec61850Client::ReportControlAction action,
                   const PowerComm::Error &error) {
        m_commandPending = false;
        if (error) {
            setError(tr("报告控制 %1/%2 失败：%3").arg(domain, reference, error.message));
        } else {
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
        const int reportSeparator = metadata.reportId.indexOf(QLatin1Char('/'));
        if (reportSeparator > 0) {
            m_reports.markUpdated(metadata.reportId.left(reportSeparator),
                                  metadata.reportId.mid(reportSeparator + 1), receivedAt);
        }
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
    m_loadWatcher.waitForFinished();
    m_client.disconnect();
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
    return m_loading || connecting() || m_discovering || m_commandPending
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
    QVariantList rows;
    rows.append(QVariantMap{{QStringLiteral("depth"), 0},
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
        rows.append(QVariantMap{{QStringLiteral("depth"), 1},
                                {QStringLiteral("label"), label},
                                {QStringLiteral("expanded"), false},
                                {QStringLiteral("icon"), QStringLiteral("cube")}});
    }
    return rows;
}

QVariantList Iec61850ClientController::modelTreeRows() const
{
    QVariantList rows;
    if (!currentIedName().isEmpty())
        rows.append(QVariantMap{{QStringLiteral("depth"), 0},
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
            rows.append(QVariantMap{{QStringLiteral("depth"), 1},
                                    {QStringLiteral("label"), domain},
                                    {QStringLiteral("expanded"), true},
                                    {QStringLiteral("icon"), QStringLiteral("folder")}});
        }
        if (parts.isEmpty())
            continue;
        const QString logicalNodeKey = domain + QLatin1Char('/') + parts.first();
        if (!logicalNodes.contains(logicalNodeKey)) {
            logicalNodes.insert(logicalNodeKey);
            rows.append(QVariantMap{{QStringLiteral("depth"), 2},
                                    {QStringLiteral("label"), parts.first()},
                                    {QStringLiteral("expanded"), true},
                                    {QStringLiteral("icon"), QStringLiteral("layers")}});
        }
        rows.append(QVariantMap{{QStringLiteral("depth"), 3},
                                {QStringLiteral("label"), parts.mid(2).join(QLatin1Char('.'))
                                     + QStringLiteral(" · ") + point->name},
                                {QStringLiteral("expanded"), false},
                                {QStringLiteral("icon"), QStringLiteral("document")}});
    }
    return rows;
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
    if (m_loading || connected() || connecting()) {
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
    m_loading = true;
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
    for (const auto &ied : m_document.ieds)
        rows.append({ied.name, ied.desc.isEmpty() ? ied.type : ied.desc, ied.manufacturer});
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
            rows.append(std::move(row));
        }
    }
    m_reports.setRows(std::move(rows));
    emit reportsChanged();
}

void Iec61850ClientController::startOnlineDiscovery()
{
    m_discovering = true;
    m_pendingDomains.clear();
    m_activeDomain.clear();
    m_discoveredPoints.clear();
    if (!m_client.requestNameList()) {
        m_discovering = false;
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
        m_discovering = false;
        setError(tr("无法浏览逻辑设备 %1").arg(m_activeDomain));
        emit stateChanged();
    }
}

void Iec61850ClientController::appendDiscoveredPoints(const QString &domain,
                                                       const QStringList &names)
{
    for (const QString &item : names) {
        const QStringList parts = item.split(QLatin1Char('$'));
        if (parts.size() < 3)
            continue;
        const QString fc = parts.at(1).toUpper();
        const int category = categoryOf(fc);
        if (category < 0)
            continue;
        const QString leaf = parts.last().toLower();
        if ((category == Iec61850PointRow::TeleSignal
             && leaf != QLatin1String("stval") && leaf != QLatin1String("general"))
            || (category == Iec61850PointRow::TeleControl
                && leaf != QLatin1String("ctlval"))
            || (category == Iec61850PointRow::TeleAdjust
                && leaf != QLatin1String("setval") && leaf != QLatin1String("ctlval"))) {
            continue;
        }
        Iec61850PointRow row;
        row.iedName = currentIedName();
        row.accessPoint = domain;
        row.name = QStringLiteral("—");
        row.reference = domain + QLatin1Char('/') + item;
        row.displayReference = displayReference(domain, item);
        row.fc = fc;
        row.cdc = QStringLiteral("—");
        row.category = Iec61850PointRow::Category(category);
        m_discoveredPoints.append(std::move(row));
    }
}

void Iec61850ClientController::finishOnlineDiscovery()
{
    m_discovering = false;
    if (!hasModel()) {
        if (m_ieds.rowCount() == 0) {
            const QString fallbackName = tr("IED @ %1").arg(m_connectedAddress);
            m_ieds.setRows({{fallbackName, tr("在线浏览模型"), QString()}});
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
        emit pointsChanged();
        emit filterChanged();
    }
    setStatus(tr("远端模型浏览完成 · %1 个四遥点").arg(pointCount()));
    appendEvent(QStringLiteral("model"), tr("模型"), m_statusText);
    emit stateChanged();
    readVisiblePoints();
    if (m_autoRefresh)
        m_refreshTimer.start();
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

QVariant Iec61850ClientController::parsedValue(const QString &text, bool *ok)
{
    const QString value = text.trimmed();
    if (value.compare(QLatin1String("true"), Qt::CaseInsensitive) == 0
        || value.compare(QLatin1String("on"), Qt::CaseInsensitive) == 0) {
        *ok = true;
        return true;
    }
    if (value.compare(QLatin1String("false"), Qt::CaseInsensitive) == 0
        || value.compare(QLatin1String("off"), Qt::CaseInsensitive) == 0) {
        *ok = true;
        return false;
    }
    bool integerOk = false;
    const qlonglong integer = value.toLongLong(&integerOk);
    if (integerOk) {
        *ok = true;
        return integer;
    }
    bool numberOk = false;
    const double number = value.toDouble(&numberOk);
    if (numberOk) {
        *ok = true;
        return number;
    }
    *ok = !value.isEmpty();
    return value;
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
    bool ok = false;
    const QVariant value = parsedValue(valueText, &ok);
    const int separator = point->reference.indexOf(QLatin1Char('/'));
    if (!ok || separator <= 0) {
        setError(tr("写入值格式无效"));
        return false;
    }
    const QString domain = point->reference.left(separator);
    const QString item = point->reference.mid(separator + 1);
    if (!m_client.writeVariable(domain, item, value)) {
        setError(tr("无法提交写入请求"));
        return false;
    }
    m_commandPending = true;
    setStatus(tr("正在写入 %1…").arg(point->displayReference));
    emit stateChanged();
    return true;
}

bool Iec61850ClientController::operatePoint(int visibleRow, bool value, bool selectOnly)
{
    if (!connected() || busy())
        return false;
    const auto *point = visiblePoint(visibleRow);
    if (!point || point->category != Iec61850PointRow::TeleControl) {
        setError(tr("请选择遥控点"));
        return false;
    }
    const int separator = point->reference.indexOf(QLatin1Char('/'));
    if (separator <= 0)
        return false;
    const QString domain = point->reference.left(separator);
    QString object = point->reference.mid(separator + 1);
    if (object.endsWith(QLatin1String("$ctlVal"), Qt::CaseInsensitive))
        object.chop(7);
    Iec61850Client::ControlCommand command;
    command.value = value;
    command.valueKind = Iec61850Client::ControlValueKind::Boolean;
    command.interlockCheck = true;
    const auto action = selectOnly ? Iec61850Client::ControlAction::Select
                                   : Iec61850Client::ControlAction::Operate;
    if (!m_client.control(domain, object, action, command)) {
        setError(tr("无法提交遥控请求"));
        return false;
    }
    m_commandPending = true;
    setStatus(tr("正在%1 %2…").arg(selectOnly ? tr("选择") : tr("执行"),
                                  point->displayReference));
    emit stateChanged();
    return true;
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
    if (!m_client.setReportEnabled(report->domain, report->reference, enabled)) {
        setError(tr("无法提交报告订阅请求"));
        return false;
    }
    m_commandPending = true;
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
    if (!m_client.triggerGeneralInterrogation(report->domain, report->reference)) {
        setError(tr("无法提交完整性扫描请求"));
        return false;
    }
    m_commandPending = true;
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
