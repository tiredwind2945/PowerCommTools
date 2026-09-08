#include "iec61850servercontroller.h"

#include "settingsservice.h"

#include <QFileInfo>
#include <QHostAddress>
#include <QtConcurrentRun>

#include <algorithm>

#include <powercomm/data/parser/scdparser.h>

using PowerComm::Data::SclDataAttributeInfo;
using PowerComm::Data::SclDataObjectInfo;
using PowerComm::Data::SclIedModel;
using PowerComm::Iec61850::AssociationInfo;
using PowerComm::Iec61850::Iec61850Server;
using PowerComm::Iec61850::TrafficFrameFunction;
using PowerComm::Iec61850::TrafficFramePreview;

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

bool ignoredAttribute(const SclDataAttributeInfo &attribute)
{
    const QString type = attribute.basicType.toUpper();
    const QString leaf = attribute.path.section(QLatin1Char('.'), -1).toLower();
    return type == QLatin1String("STRUCT") || type == QLatin1String("QUALITY")
        || type == QLatin1String("TIMESTAMP") || type == QLatin1String("ENTRYTIME")
        || leaf == QLatin1String("q") || leaf == QLatin1String("t");
}

int categoryOf(const QString &fc, const QString &cdc)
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
    , m_ieds(this)
    , m_iedFilter(this)
    , m_points(this)
    , m_pointFilter(this)
    , m_server(this)
    , m_log(this)
    , m_refreshTimer(this)
{
    m_iedFilter.setSourceModel(&m_ieds);
    m_pointFilter.setSourceModel(&m_points);
    m_log.setProtocolDisplayName(tr("IEC 61850 服务端通信"));
    m_refreshTimer.setInterval(0);
    connect(&m_refreshTimer, &QTimer::timeout,
            this, &Iec61850ServerController::refreshValueBatch);

    const QVariantMap settings = SettingsService::readGroup(QStringLiteral("iec61850server"));
    m_listenAddress = settings.value(QStringLiteral("address"), m_listenAddress).toString();
    m_listenPort = settings.value(QStringLiteral("port"), m_listenPort).toInt();

    connect(&m_loadWatcher, &QFutureWatcher<LoadResult>::finished, this, [this] {
        applyLoadResult(m_loadWatcher.result());
        m_loading = false;
        emit loadingChanged();
    });
    connect(&m_server, &Iec61850Server::stateChanged, this,
            [this](Iec61850Server::ServerState state) {
        if (state == Iec61850Server::Running) {
            setStatus(tr("%1 已在 %2:%3 启动").arg(currentIedName(), m_listenAddress)
                          .arg(m_listenPort));
            startValueRefresh();
        } else if (state == Iec61850Server::Stopped) {
            m_refreshTimer.stop();
            m_pendingUpdates.clear();
            emit pointsChanged();
        }
        emit stateChanged();
        emit sessionsChanged();
    });
    connect(&m_server, &Iec61850Server::associationConnected, this,
            [this](const AssociationInfo &association) {
        appendEvent(QStringLiteral("connection"), tr("连接"),
                    tr("MMS 会话已建立 · %1").arg(association.iedName),
                    QStringLiteral("info"), {}, association.remoteIp,
                    QString::number(association.associationId));
        emit sessionsChanged();
    });
    connect(&m_server, &Iec61850Server::associationDisconnected, this,
            [this](const AssociationInfo &association) {
        appendEvent(QStringLiteral("connection"), tr("连接"),
                    tr("MMS 会话已断开 · %1").arg(association.iedName),
                    QStringLiteral("info"), {}, association.remoteIp,
                    QString::number(association.associationId));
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
        for (const auto &summary : snapshot.reports) {
            appendEvent(QStringLiteral("report"), tr("报告"),
                        tr("本批已提交 %1 份报告").arg(summary.submittedCount),
                        QStringLiteral("info"), {}, summary.association.remoteIp,
                        QString::number(summary.association.associationId));
        }
    });
    connect(&m_server, &Iec61850Server::eventOccurred, this,
            [this](const QString &message) {
        appendEvent(QStringLiteral("server"), tr("服务"), message);
    });
    connect(&m_server, &Iec61850Server::errorOccurred, this,
            [this](const PowerComm::Error &error) { setError(error.message); });
    connect(&m_server, &Iec61850Server::writeRequested, this,
            [this](const QString &reference, const QVariant &value) {
        appendEvent(QStringLiteral("write"), tr("写入"),
                    tr("客户端写入 %1 = %2")
                        .arg(reference, Iec61850PointModel::valueText(value)));
        for (int row = 0; row < m_points.rowCount(); ++row) {
            const auto *point = m_points.row(row);
            if (point && point->reference == reference)
                m_points.setValue(point->accessPoint, reference, value,
                                  QDateTime::currentDateTimeUtc());
        }
        emit pointsChanged();
    });
    connect(&m_server, &Iec61850Server::reportSubmitted, this,
            [this](const PowerComm::Iec61850::ReportDispatchInfo &dispatch) {
        appendEvent(QStringLiteral("report"), tr("报告"),
                    tr("报告已提交 · %1").arg(dispatch.reportReference),
                    QStringLiteral("info"),
                    tr("已交给协议发送路径，不代表对端业务已处理。"),
                    dispatch.association.remoteIp,
                    QString::number(dispatch.association.associationId));
    });
    connect(&m_server, &Iec61850Server::reportControlStateChanged, this,
            [this](const PowerComm::Iec61850::ReportControlState &state) {
        appendEvent(QStringLiteral("report"), tr("报告"),
                    tr("%1 · %2").arg(state.reportReference,
                        state.reportEnabled ? tr("已启用") : tr("已停用")),
                    QStringLiteral("info"), {}, state.association.remoteIp,
                    QString::number(state.association.associationId));
    });
    connect(&m_server, &Iec61850Server::generalInterrogationFinished, this,
            [this](const QString &reference, int segments, int items, qint64 elapsedMs) {
        appendEvent(QStringLiteral("report"), tr("报告"),
                    tr("GI 完成 · %1 · %2 项/%3 段 · %4 ms")
                        .arg(reference).arg(items).arg(segments).arg(elapsedMs));
    });
    connect(&m_server, &Iec61850Server::dataUpdateFinished, this,
            [this](quint64 requestId, Iec61850Server::DataUpdateResult result) {
        const auto pending = m_pendingUpdates.take(requestId);
        if (pending.reference.isEmpty())
            return;
        m_points.setPending(pending.accessPoint, pending.reference, false);
        QVariant value;
        if (result == Iec61850Server::DataUpdateResult::Updated
            && m_server.readData(currentIedName(), pending.accessPoint,
                                 pending.reference, &value)) {
            m_points.setValue(pending.accessPoint, pending.reference, value,
                              QDateTime::currentDateTimeUtc());
        }
        const bool success = result == Iec61850Server::DataUpdateResult::Updated;
        appendEvent(QStringLiteral("simulation"), tr("模拟"),
                    tr("%1 · %2").arg(pending.displayReference,
                                      updateResultText(result)),
                    success ? QStringLiteral("info") : QStringLiteral("error"));
        if (!success)
            m_errorText = tr("%1：%2").arg(pending.displayReference,
                                             updateResultText(result));
        emit messageChanged();
        emit pointsChanged();
    });
}

Iec61850ServerController::~Iec61850ServerController()
{
    m_refreshTimer.stop();
    m_server.shutdownAndWait();
}

bool Iec61850ServerController::running() const
{
    return m_server.state() == Iec61850Server::Running;
}

bool Iec61850ServerController::busy() const
{
    return m_server.state() == Iec61850Server::Starting
        || m_server.state() == Iec61850Server::Stopping;
}

QString Iec61850ServerController::stateText() const
{
    switch (m_server.state()) {
    case Iec61850Server::Starting: return tr("启动中");
    case Iec61850Server::Running: return tr("运行中");
    case Iec61850Server::Stopping: return tr("停止中");
    case Iec61850Server::Stopped: return tr("已停止");
    }
    return tr("已停止");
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

QVariantList Iec61850ServerController::categoryCounts() const
{
    return {m_points.categoryCount(Iec61850PointRow::TeleSignal),
            m_points.categoryCount(Iec61850PointRow::Telemetry),
            m_points.categoryCount(Iec61850PointRow::TeleControl),
            m_points.categoryCount(Iec61850PointRow::TeleAdjust)};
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
        PowerComm::Data::ScdParser parser;
        const PowerComm::Status status = parser.parse(path);
        if (!status) {
            result.error = status.error().message;
            return result;
        }
        result.model = parser.model();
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
    m_filePath = result.path;
    m_document = std::move(result.model);
    QVector<Iec61850IedRow> rows;
    rows.reserve(m_document.ieds.size());
    for (const auto &ied : m_document.ieds)
        rows.append({ied.name, ied.desc.isEmpty() ? ied.type : ied.desc,
                     ied.manufacturer});
    m_ieds.setRows(std::move(rows));
    m_selectedIed = m_document.ieds.isEmpty() ? -1 : 0;
    rebuildPoints();
    m_errorText.clear();
    setStatus(tr("已加载 %1 · %2 个 IED").arg(fileName()).arg(iedCount()));
    appendEvent(QStringLiteral("model"), tr("模型"), m_statusText);
    emit modelChanged();
    emit selectionChanged();
    emit messageChanged();
}

bool Iec61850ServerController::selectIed(int visibleRow)
{
    if (running() || busy()) {
        setStatus(tr("服务运行期间不能切换 IED"));
        return false;
    }
    const QModelIndex proxyIndex = m_iedFilter.index(visibleRow, 0);
    if (!proxyIndex.isValid())
        return false;
    const int sourceRow = m_iedFilter.mapToSource(proxyIndex).row();
    if (sourceRow < 0 || sourceRow >= m_document.ieds.size())
        return false;
    m_selectedIed = sourceRow;
    rebuildPoints();
    setStatus(tr("已选择 IED：%1").arg(currentIedName()));
    emit selectionChanged();
    return true;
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

int Iec61850ServerController::categoryCount(int category) const
{
    return m_points.categoryCount(category);
}

void Iec61850ServerController::rebuildPoints()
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
                            row.accessPoint = accessPoint.name;
                            row.name = pointName(lnName, object, attribute);
                            row.fc = attribute.fc;
                            row.basicType = attribute.basicType;
                            row.cdc = object.cdc;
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
    m_refreshTimer.stop();
    m_points.setRows(std::move(rows));
    m_pointFilter.setCategory(m_category);
    emit pointsChanged();
    emit filterChanged();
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
    SettingsService::writeGroup(QStringLiteral("iec61850server"),
                                {{QStringLiteral("address"), m_listenAddress},
                                 {QStringLiteral("port"), m_listenPort}});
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
    m_server.setScdFile(m_filePath);
    m_server.setIedFilter({currentIedName()});
    m_server.setBatchedMonitoringEnabled(true);
    PowerComm::Iec61850::ServerServiceOptions options;
    options.maxMmsConnections = 5;
    const PowerComm::Status optionStatus = m_server.setServiceOptions(options);
    if (!optionStatus) {
        setError(optionStatus.error().message);
        return false;
    }
    m_errorText.clear();
    emit messageChanged();
    const PowerComm::Status status = m_server.startServer(m_listenAddress, m_listenPort);
    if (!status) {
        setError(status.error().message);
        return false;
    }
    emit stateChanged();
    return true;
}

void Iec61850ServerController::stop()
{
    if (m_server.state() == Iec61850Server::Running
        || m_server.state() == Iec61850Server::Starting) {
        m_server.stopServer();
        emit stateChanged();
    }
}

QVariant Iec61850ServerController::parsedValue(
    const Iec61850PointRow &point, const QString &text, bool *ok) const
{
    *ok = true;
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
        return {};
    }
    if (kind == QLatin1String("integer")) {
        bool converted = false;
        const qlonglong number = value.toLongLong(&converted);
        *ok = converted;
        return converted ? QVariant(number) : QVariant();
    }
    if (kind == QLatin1String("enum")) {
        bool converted = false;
        const int number = value.toInt(&converted);
        *ok = converted;
        return converted ? QVariant(number) : QVariant();
    }
    if (kind == QLatin1String("number")) {
        bool converted = false;
        const double number = value.toDouble(&converted);
        *ok = converted;
        return converted ? QVariant(number) : QVariant();
    }
    if (value.isEmpty()) {
        *ok = false;
        return {};
    }
    return value;
}

bool Iec61850ServerController::updatePoint(int visibleRow, const QString &valueText)
{
    if (!running()) {
        setError(tr("请先启动服务再修改模拟值"));
        return false;
    }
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
    bool valueOk = false;
    const QVariant value = parsedValue(*point, valueText, &valueOk);
    if (!valueOk) {
        setError(tr("%1 的输入值与 %2 类型不匹配").arg(point->name, point->basicType));
        return false;
    }
    const quint64 requestId = m_server.requestDataUpdateAtAccessPoint(
        point->iedName, point->accessPoint, point->reference, value, 0,
        QDateTime::currentDateTimeUtc());
    if (requestId == 0) {
        setError(tr("无法提交模拟值更新"));
        return false;
    }
    m_pendingUpdates.insert(requestId,
                            {point->accessPoint, point->reference,
                             point->displayReference});
    m_points.setPending(point->accessPoint, point->reference, true);
    emit pointsChanged();
    return true;
}

void Iec61850ServerController::startValueRefresh()
{
    m_refreshRow = 0;
    if (!m_refreshTimer.isActive())
        m_refreshTimer.start();
}

void Iec61850ServerController::refreshValueBatch()
{
    constexpr int BatchSize = 48;
    int processed = 0;
    while (m_refreshRow < m_points.rowCount() && processed < BatchSize) {
        const auto *point = m_points.row(m_refreshRow++);
        ++processed;
        if (!point)
            continue;
        QVariant value;
        if (m_server.readData(point->iedName, point->accessPoint,
                              point->reference, &value)) {
            m_points.setValue(point->accessPoint, point->reference, value,
                              QDateTime::currentDateTimeUtc());
        }
    }
    if (m_refreshRow >= m_points.rowCount()) {
        m_refreshTimer.stop();
        emit pointsChanged();
    }
}

void Iec61850ServerController::appendEvent(
    const QString &categoryKey, const QString &categoryLabel,
    const QString &summary, const QString &severity, const QString &detail,
    const QString &remoteEndpoint, const QString &sessionId)
{
    CommunicationEventRecord record;
    record.observedAtUtc = QDateTime::currentDateTimeUtc();
    record.protocol = QStringLiteral("IEC61850");
    record.channelId = currentIedName().isEmpty() ? QStringLiteral("server")
                                                  : currentIedName();
    record.sessionId = sessionId;
    record.localEndpoint = QStringLiteral("%1:%2").arg(m_listenAddress).arg(m_listenPort);
    record.remoteEndpoint = remoteEndpoint;
    record.severity = severity;
    record.categoryKey = categoryKey;
    record.categoryLabel = categoryLabel;
    record.summary = summary;
    record.detail = detail;
    m_log.enqueueEvent(std::move(record));
}

void Iec61850ServerController::appendFrame(const QByteArray &raw, bool sent)
{
    ProtocolFrameRecord record;
    record.observedAtUtc = QDateTime::currentDateTimeUtc();
    record.protocol = QStringLiteral("IEC61850");
    record.channelId = currentIedName().isEmpty() ? QStringLiteral("server")
                                                  : currentIedName();
    record.localEndpoint = QStringLiteral("%1:%2").arg(m_listenAddress).arg(m_listenPort);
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

void Iec61850ServerController::appendFramePreview(const TrafficFramePreview &preview)
{
    ProtocolFrameRecord record;
    record.observedAtUtc = preview.observedAt.isValid()
        ? preview.observedAt.toUTC() : QDateTime::currentDateTimeUtc();
    record.protocol = QStringLiteral("IEC61850");
    record.channelId = currentIedName().isEmpty() ? QStringLiteral("server")
                                                  : currentIedName();
    record.localEndpoint = QStringLiteral("%1:%2").arg(m_listenAddress).arg(m_listenPort);
    record.direction = preview.sent ? QStringLiteral("tx") : QStringLiteral("rx");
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
