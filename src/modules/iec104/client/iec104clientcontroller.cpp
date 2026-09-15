#include "iec104clientcontroller.h"

#include "settingsservice.h"

#include <powercomm/common/error.h>

#include <QHostAddress>
#include <QCoreApplication>
#include <QEvent>
#include <QTimer>
#include <QVariantMap>

namespace {
constexpr auto settingsGroup = "protocols/iec104/client";
constexpr auto legacySettingsGroup = "iec104Client";
constexpr int settingsSchemaVersion = 1;
}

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
            m_dataModel.setPointDefinitions(result.points);
            setErrorText({});
            m_importMessage = tr("已导入 %1 个点，未接收点显示为待接收；忽略 %2 个遥控点。")
                .arg(result.points.size()).arg(result.ignoredControls);
            if (result.skippedRows > 0)
                m_importMessage += tr(" 已跳过 %1 行无效或零号数据。").arg(result.skippedRows);
            if (result.overwrittenRows > 0)
                m_importMessage += tr(" %1 个重复地址采用文件中最后一条。").arg(result.overwrittenRows);
            updateStatusDetail(m_importMessage);
        }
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
                if (connected())
                    m_client.sendGeneralInterrogation();
            });
        } else {
            m_statisticsTimer.stop();
            m_bitsPerSecond = 0;
        }
        emit connectionStateChanged();
        emit statisticsChanged();
    });
    connect(&m_client, &PowerComm::Iec104::Iec104Client::errorOccurred,
            this, [this](const PowerComm::Error &error) {
        setErrorText(error.message);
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

    for (const auto signal : {&QAbstractItemModel::rowsInserted,
                              &QAbstractItemModel::rowsRemoved}) {
        connect(&m_dataModel, signal, this,
                [this] { emit dataCountChanged(); });
        connect(&m_filterModel, signal, this,
                [this] { emit dataCountChanged(); });
    }
    connect(&m_dataModel, &QAbstractItemModel::modelReset,
            this, &Iec104ClientController::dataCountChanged);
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

QString Iec104ClientController::filterText() const
{
    return m_filterText;
}

void Iec104ClientController::setFilterText(const QString &text)
{
    if (m_filterText == text)
        return;
    m_filterText = text;
    m_filterModel.setSearchText(text);
    emit filterTextChanged();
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

bool Iec104ClientController::connectToServer(const QString &serverAddress,
                                             int serverPort,
                                             const QString &localAddress,
                                             int commonAddress)
{
    if (connected() || connecting())
        return false;

    QString error;
    if (!applyConfiguration(serverAddress, serverPort, localAddress,
                            commonAddress, &error)) {
        setErrorText(error, false);
        return false;
    }

    m_manualDisconnectRequested = false;
    setRetryPending(false);
    setErrorText({});
    m_bytesSinceLastTick = 0;
    m_bitsPerSecond = 0;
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
}

bool Iec104ClientController::saveConfiguration(const QString &serverAddress,
                                                int serverPort,
                                                const QString &localAddress,
                                                int commonAddress)
{
    if (connected() || connecting()) {
        setErrorText(tr("连接中不能修改配置。"), false);
        return false;
    }

    QString error;
    if (!applyConfiguration(serverAddress, serverPort, localAddress,
                            commonAddress, &error)) {
        setErrorText(error, false);
        return false;
    }

    // Core owns the reconnect timer and snapshots its target at connect time.
    // Cancel a pending retry so a newly saved target cannot be displayed while
    // Core is still reconnecting to the previous endpoint and CA.
    if (retryPending())
        disconnectFromServer();

    if (!SettingsService::writeVersionedGroup(
            QString::fromLatin1(settingsGroup), settingsSchemaVersion,
            {{QStringLiteral("serverAddress"), m_serverAddress},
             {QStringLiteral("serverPort"), m_serverPort},
             {QStringLiteral("localAddress"), m_localAddress},
             {QStringLiteral("commonAddress"), m_commonAddress}})) {
        setErrorText(tr("配置保存失败，请检查当前用户的配置写入权限。"), false);
        return false;
    }
    setErrorText({});
    updateStatusDetail(tr("连接配置已保存"));
    return true;
}

void Iec104ClientController::requestGeneralInterrogation()
{
    m_client.sendGeneralInterrogation();
}

void Iec104ClientController::sendTestFrame()
{
    m_client.sendTestFrame();
}

void Iec104ClientController::clearData()
{
    m_dataModel.clear();
}

bool Iec104ClientController::applyConfiguration(
    const QString &serverAddress, int serverPort, const QString &localAddress,
    int commonAddress, QString *error)
{
    const QString remote = serverAddress.trimmed();
    const QString local = localAddress.trimmed();
    const QHostAddress remoteIp(remote);
    if (remote.isEmpty() || remoteIp.isNull() || remoteIp.isMulticast()
        || remoteIp == QHostAddress::AnyIPv4
        || remoteIp == QHostAddress::AnyIPv6) {
        *error = tr("请输入有效的服务器 IP 地址。");
        return false;
    }
    if (serverPort < 1 || serverPort > 65535) {
        *error = tr("端口必须在 1–65535 之间。");
        return false;
    }
    const QHostAddress localIp(local);
    if (!local.isEmpty()
        && (localIp.isNull() || localIp.isMulticast()
            || localIp == QHostAddress::AnyIPv4
            || localIp == QHostAddress::AnyIPv6)) {
        *error = tr("本地 IP 无效；留空时由系统自动选择。");
        return false;
    }
    if (commonAddress < 0 || commonAddress > 65535) {
        *error = tr("公共地址必须在 0–65535 之间。");
        return false;
    }

    const bool changed = m_serverAddress != remote || m_serverPort != serverPort
        || m_localAddress != local || m_commonAddress != commonAddress;
    m_serverAddress = remote;
    m_serverPort = serverPort;
    m_localAddress = local;
    m_commonAddress = commonAddress;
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
    const QVariantMap values = SettingsService::readVersionedGroup(
        QString::fromLatin1(settingsGroup), settingsSchemaVersion,
        {QString::fromLatin1(legacySettingsGroup)});
    m_serverAddress = values.value(QStringLiteral("serverAddress"),
                                   m_serverAddress).toString();
    m_serverPort = values.value(QStringLiteral("serverPort"),
                                m_serverPort).toInt();
    m_localAddress = values.value(QStringLiteral("localAddress"),
                                  m_localAddress).toString();
    m_commonAddress = values.value(QStringLiteral("commonAddress"),
                                   m_commonAddress).toInt();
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
                                      bool sessionScoped)
{
    CommunicationEventRecord record;
    record.protocol = QStringLiteral("IEC104");
    record.channelId = QStringLiteral("client");
    if (sessionScoped) {
        record.sessionId = m_logSession ? QString::number(m_logSession) : QString();
        record.remoteEndpoint = m_logRemoteEndpoint;
        record.localEndpoint = m_logLocalEndpoint;
    }
    record.severity = severity;
    record.categoryKey = categoryKey;
    record.categoryLabel = categoryLabel;
    record.summary = summary;
    m_log.enqueueEvent(std::move(record));
}

void Iec104ClientController::logFrame(const QByteArray &frame, bool sent)
{
    ProtocolFrameRecord record;
    record.protocol = QStringLiteral("IEC104");
    record.channelId = QStringLiteral("client");
    record.sessionId = QString::number(m_logSession);
    record.remoteEndpoint = m_logRemoteEndpoint;
    record.localEndpoint = m_logLocalEndpoint;
    record.direction = sent ? QStringLiteral("TX") : QStringLiteral("RX");
    record.layerKey = record.layerLabel = QStringLiteral("APDU");
    record.functionKey = QStringLiteral("raw");
    record.functionLabel = tr("原始报文");
    record.summary = tr("%1 · %2 字节").arg(m_logRemoteEndpoint).arg(frame.size());
    record.rawBytes = frame;
    record.originalByteCount = frame.size();
    m_log.enqueueFrame(std::move(record));
}

bool Iec104ClientController::importPointTable(const QUrl &url, bool useHeaderStart, const QString &encoding)
{
    if (importing()) return false;
    m_importMessage = tr("正在解析点表…");
    return m_importer.load(url, useHeaderStart, encoding, 50000, false);
}
