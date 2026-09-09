#include "iec104servercontroller.h"
#include "settingsservice.h"

#include <QHostAddress>
#include <QCoreApplication>
#include <QEvent>
#include <QTimer>
#include <cmath>
#include <limits>

using PowerComm::Iec104::Iec104Server;

Iec104ServerController::Iec104ServerController(QObject *parent)
    : QObject(parent), m_importer(this), m_server(this), m_points(this), m_controls(this),
      m_filter(this), m_sessions(this), m_log(this)
{
    m_filter.setSourceModel(&m_points);
    QCoreApplication::instance()->installEventFilter(this);
    connect(&m_importer, &Iec104PointImporter::loadingChanged, this, &Iec104ServerController::importChanged);
    connect(&m_importer, &Iec104PointImporter::completed, this, [this](const Iec104PointImportResult &result) {
        QString error = result.error;
        if (error.isEmpty() && m_points.rowCount() + result.points.size() > Iec104ServerPointModel::MaximumPoints)
            error = tr("导入后超过 10000 点，原表未修改。");
        if (error.isEmpty() && m_controls.rowCount() + result.controls.size() > Iec104ServerControlModel::MaximumControls)
            error = tr("导入后超过 10000 个控制映射，原表未修改。");
        if (error.isEmpty()) {
            for (const auto &point : result.points) {
                if (m_points.point(point.ioa)) {
                    error = tr("%1：IOA %2 已存在，整批未导入；请调整点表后重试。")
                        .arg(point.source).arg(point.ioa);
                    break;
                }
            }
        }
        if (error.isEmpty()) {
            for (const auto &control : result.controls) {
                if (m_controls.control(control.ioa, control.type)) {
                    error = tr("%1：控制 IOA %2 已存在，整批未导入；请调整点表后重试。")
                        .arg(control.source).arg(control.ioa);
                    break;
                }
            }
        }
        if (!error.isEmpty()) {
            m_importMessage = error;
            fail(error);
            emit importChanged();
            return;
        }
        m_importApplying = true;
        m_importPoints = result.points;
        m_importControls = result.controls;
        m_importOffset = 0;
        m_importControlOffset = 0;
        clearError();
        applyImportBatch();
    });
    m_log.setProtocolDisplayName(tr("IEC104 服务端通信"));
    const auto config = SettingsService::readGroup(QStringLiteral("iec104server"));
    if (!config.isEmpty()) {
        applyConfiguration(config.value("address", m_address).toString(),
                           config.value("port", m_port).toString(),
                           config.value("ca", m_ca).toString(),
                           config.value("maximum", m_maximum).toString());
        m_interrogation = config.value("interrogation", true).toBool();
        m_clockSync = config.value("clockSync", true).toBool();
    }
    connect(&m_server, &Iec104Server::stateChanged, this, [this](bool running) {
        if (running && m_phase == Starting) setPhase(Listening);
    });
    connect(&m_server, &Iec104Server::startFailed, this, [this](const PowerComm::Error &error) {
        setPhase(Stopped);
        fail(error.message);
    });
    connect(&m_server, &Iec104Server::stopped, this, [this] {
        m_sessions.clear();
        m_pendingSubmissions.clear();
        setPhase(Stopped);
        emit sessionsChanged();
        emit pointsChanged();
    });
    connect(&m_server, &Iec104Server::sessionOpened, this, [this](quint64 id, const QString &endpoint) {
        m_sessions.add(id, endpoint);
        emit sessionsChanged();
    });
    connect(&m_server, &Iec104Server::sessionClosed, this, [this](quint64 id) {
        m_sessions.remove(id);
        emit sessionsChanged();
    });
    connect(&m_server, &Iec104Server::sessionActiveChanged, this, [this](quint64 id, bool active) {
        m_sessions.setActive(id, active);
        emit sessionsChanged();
    });
    connect(&m_server, &Iec104Server::eventOccurred, this, &Iec104ServerController::event);
    connect(&m_server, &Iec104Server::frameSent, this, [this] { emit statisticsChanged(); });
    connect(&m_server, &Iec104Server::frameReceived, this, [this] { emit statisticsChanged(); });
    connect(&m_server, &Iec104Server::frameObserved, this,
            [this](quint64 id, const QString &endpoint, const QByteArray &raw, bool sent) {
        ProtocolFrameRecord record;
        record.protocol = QStringLiteral("IEC104");
        record.channelId = QStringLiteral("server");
        record.sessionId = QString::number(id);
        record.localEndpoint = QStringLiteral("%1:%2").arg(m_address).arg(m_port);
        record.remoteEndpoint = endpoint;
        record.direction = sent ? QStringLiteral("TX") : QStringLiteral("RX");
        record.layerKey = record.layerLabel = QStringLiteral("APDU");
        record.functionKey = QStringLiteral("raw");
        record.functionLabel = tr("原始报文");
        record.summary = tr("%1 · %2 字节").arg(endpoint).arg(raw.size());
        record.rawBytes = raw;
        record.originalByteCount = raw.size();
        m_log.enqueueFrame(std::move(record));
    });
    connect(&m_server, &Iec104Server::pointSubmitted, this,
            [this](int ioa, quint64, const PowerComm::Error &error) {
        if (!m_pendingSubmissions.remove(ioa)) return;
        if (error) fail(tr("IOA %1：%2").arg(ioa).arg(error.message));
        else {
            m_points.markSubmitted(ioa);
            event(tr("IOA %1 已提交协议发送队列（不代表对端确认）").arg(ioa));
        }
        emit pointsChanged();
    });
    connect(&m_server, &Iec104Server::pointUpdated, this,
            [this](int ioa, int type, bool on, float value, quint8 quality) {
        const auto *existing = m_points.point(ioa);
        if (existing && existing->type != type)
            invalidateControlMappingsForFeedback(ioa, type);
        auto point = existing ? *existing : Iec104ServerPoint{};
        point.ioa = ioa;
        point.type = type;
        point.value = type == 2 ? double(value) : double(on);
        point.quality = quality;
        point.pending = true;
        if (point.name.isEmpty()) point.name = tr("未命名点");
        if (!m_points.upsert(point)) {
            m_server.removePoint(ioa);
            fail(tr("点表已达到 10000 点上限，已拒绝接收该点"));
        }
        emit pointsChanged();
    });
}

QString Iec104ServerController::stateText() const
{
    switch (m_phase) {
    case Starting: return tr("启动中");
    case Listening: return tr("监听中");
    case Stopping: return tr("停止中");
    default: return tr("已停止");
    }
}

bool Iec104ServerController::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == QCoreApplication::instance() && event->type() == QEvent::LanguageChange) {
        m_log.setProtocolDisplayName(tr("IEC104 服务端通信"));
        emit stateChanged();
    }
    return QObject::eventFilter(watched, event);
}
void Iec104ServerController::setPhase(Phase phase)
{
    m_phase = phase;
    emit stateChanged();
}
bool Iec104ServerController::fail(const QString &message)
{
    m_error = message;
    event(message);
    return false;
}
void Iec104ServerController::clearError()
{
    m_error.clear();
    emit messageChanged();
}
void Iec104ServerController::event(const QString &message)
{
    m_status = message;
    CommunicationEventRecord record;
    record.protocol = QStringLiteral("IEC104");
    record.channelId = QStringLiteral("server");
    record.severity = message == m_error ? QStringLiteral("error") : QStringLiteral("info");
    record.categoryKey = QStringLiteral("server");
    record.categoryLabel = tr("服务端");
    record.summary = message;
    m_log.enqueueEvent(std::move(record));
    emit messageChanged();
}
bool Iec104ServerController::applyConfiguration(const QString &address, const QString &port,
                                               const QString &ca, const QString &maximum)
{
    if (m_phase != Stopped) return fail(tr("请先停止监听再修改参数"));
    QHostAddress host;
    bool portOk = false, caOk = false, maxOk = false;
    const int nextPort = port.toInt(&portOk), nextCa = ca.toInt(&caOk), nextMax = maximum.toInt(&maxOk);
    if (!host.setAddress(address.trimmed()) || host.protocol() != QAbstractSocket::IPv4Protocol)
        return fail(tr("请输入有效的监听 IPv4 地址"));
    if (!portOk || nextPort < 1 || nextPort > 65535) return fail(tr("端口必须为 1–65535"));
    if (!caOk || nextCa < 0 || nextCa > 65535) return fail(tr("公共地址必须为 0–65535"));
    if (!maxOk || nextMax < 1 || nextMax > 10) return fail(tr("客户端数必须为 1–10"));
    m_address = host.toString(); m_port = nextPort; m_ca = nextCa; m_maximum = nextMax;
    clearError();
    emit configurationChanged();
    return true;
}
bool Iec104ServerController::start(const QString &address, const QString &port,
                                  const QString &ca, const QString &maximum)
{
    if (m_phase != Stopped || importing()) return false;
    if (!applyConfiguration(address, port, ca, maximum)) return false;
    if (m_points.rowCount() == 0)
        return fail(tr("请先导入点表或新增模拟点，再启动监听"));
    if (m_controls.unmappedCount() > 0)
        return fail(tr("仍有 %1 个控制点未映射反馈点，请先完成控制映射").arg(m_controls.unmappedCount()));
    m_server.setServerOptions(m_maximum, true);
    m_server.setResponseOptions(m_interrogation, m_clockSync);
    setPhase(Starting);
    m_server.start(m_address, m_port, quint16(m_ca));
    return true;
}
void Iec104ServerController::stop()
{
    if (m_phase == Stopped || m_phase == Stopping) return;
    setPhase(Stopping);
    m_pendingSubmissions.clear();
    emit pointsChanged();
    m_server.stop();
}
bool Iec104ServerController::saveConfiguration(const QString &address, const QString &port,
                                              const QString &ca, const QString &maximum)
{
    if (!applyConfiguration(address, port, ca, maximum)) return false;
    SettingsService::writeGroup(QStringLiteral("iec104server"),
        {{"address", m_address}, {"port", m_port}, {"ca", m_ca}, {"maximum", m_maximum},
         {"interrogation", m_interrogation}, {"clockSync", m_clockSync}});
    event(tr("监听配置已保存"));
    return true;
}
void Iec104ServerController::setAutomaticInterrogation(bool enabled)
{
    m_interrogation = enabled;
    m_server.setResponseOptions(m_interrogation, m_clockSync);
    emit configurationChanged();
}
void Iec104ServerController::setClockSyncResponse(bool enabled)
{
    m_clockSync = enabled;
    m_server.setResponseOptions(m_interrogation, m_clockSync);
    emit configurationChanged();
}
void Iec104ServerController::disconnectClient(const QString &key)
{
    bool ok = false;
    const quint64 id = key.toULongLong(&ok);
    if (running() && ok && id != 0) m_server.disconnectSession(id);
}
bool Iec104ServerController::savePoint(int originalIoa, const QString &ioaText, int type,
                                      const QString &name, const QString &valueText,
                                      const QString &unit, int quality)
{
    if (importing()) return fail(tr("请等待点表导入完成"));
    if (sending()) return fail(tr("请等待当前上送请求完成"));
    bool ioaOk = false, valueOk = false;
    const int ioa = ioaText.toInt(&ioaOk);
    const double value = valueText.toDouble(&valueOk);
    if (!ioaOk || ioa < 1 || ioa > 0xffffff) return fail(tr("IOA 必须为 1–16777215"));
    if (type != 1 && type != 2) return fail(tr("仅支持单点遥信和浮点遥测"));
    if (name.trimmed().isEmpty() || name.size() > 80 || unit.size() > 16)
        return fail(tr("名称不能为空且不超过 80 字，单位不超过 16 字"));
    if (!valueOk || !std::isfinite(value) || std::abs(value) > std::numeric_limits<float>::max()
        || (type == 1 && value != 0 && value != 1))
        return fail(tr("遥信值必须为 0 或 1，遥测值必须为有限浮点数"));
    if (quality != 0 && quality != 0x80 && quality != 0x10)
        return fail(tr("请选择有效的质量码"));
    const auto *existing = m_points.point(ioa);
    if (originalIoa < 0 && existing) return fail(tr("IOA 已存在"));
    if (originalIoa >= 0 && (originalIoa != ioa || !existing)) return fail(tr("原点不存在或地址已改变"));
    if (existing && existing->type != type)
        invalidateControlMappingsForFeedback(ioa, type);
    auto point = existing ? *existing : Iec104ServerPoint{};
    point.ioa = ioa; point.type = type; point.name = name.trimmed();
    point.value = type == 2 ? double(float(value)) : value;
    point.unit = type == 2 ? unit.trimmed() : QString();
    point.quality = quint8(quality); point.pending = true;
    if (!m_points.upsert(point)) return fail(tr("点表已达到 10000 点上限"));
    m_server.setPointValue(ioa, type, value != 0, float(value), quint8(quality), false);
    clearError();
    emit pointsChanged();
    event(tr("IOA %1 已保存，后续总召使用新值；主动上送需手动触发").arg(ioa));
    return true;
}
void Iec104ServerController::invalidateControlMappingsForFeedback(int feedbackIoa,
                                                                   int actualPointType)
{
    const auto invalidated = m_controls.invalidateFeedback(feedbackIoa, actualPointType);
    for (const auto &[commandIoa, commandType] : invalidated)
        m_server.removeCommandMapping(commandIoa, commandType);
    if (!invalidated.isEmpty()) emit controlsChanged();
}
bool Iec104ServerController::saveControl(int originalIoa, int originalType,
                                         const QString &ioaText, int type, const QString &name,
                                         const QString &feedbackIoaText)
{
    if (m_phase != Stopped || importing()) return fail(tr("请先停止监听，再编辑控制映射"));
    bool ioaOk = false, feedbackOk = false;
    const int ioa = ioaText.toInt(&ioaOk);
    const int feedbackIoa = feedbackIoaText.toInt(&feedbackOk);
    if (!ioaOk || ioa < 1 || ioa > 0xffffff || !feedbackOk
        || feedbackIoa < 1 || feedbackIoa > 0xffffff)
        return fail(tr("控制 IOA 和反馈 IOA 必须为 1–16777215"));
    if (type != 3 && type != 4) return fail(tr("仅支持单点遥控和浮点遥调"));
    if (name.trimmed().isEmpty() || name.size() > 80)
        return fail(tr("名称不能为空且不超过 80 字"));
    const auto *feedback = m_points.point(feedbackIoa);
    const int expectedType = type == 3 ? 1 : 2;
    if (!feedback || feedback->type != expectedType)
        return fail(type == 3 ? tr("遥控必须映射到已有遥信点") : tr("遥调必须映射到已有遥测点"));
    const auto *existing = m_controls.control(ioa, type);
    if (originalIoa < 0 && existing) return fail(tr("该类型的控制 IOA 已存在"));
    if (originalIoa >= 0 && (originalIoa != ioa || originalType != type || !existing))
        return fail(tr("原控制点不存在或地址、类型已改变"));
    Iec104ServerControl control = existing ? *existing : Iec104ServerControl{};
    control.ioa = ioa;
    control.type = type;
    control.name = name.trimmed();
    control.feedbackIoa = feedbackIoa;
    if (!m_controls.upsert(control)) return fail(tr("控制映射已达到 10000 点上限"));
    m_server.setCommandMapping(ioa, type, feedbackIoa);
    clearError();
    emit controlsChanged();
    event(tr("控制 IOA %1 已映射到反馈 IOA %2").arg(ioa).arg(feedbackIoa));
    return true;
}
QVariantMap Iec104ServerController::selectedPoint() const
{
    const auto selected = m_points.selectedIoas();
    return selected.size() == 1 ? m_points.pointMap(selected.first()) : QVariantMap{};
}
void Iec104ServerController::selectPoint(int ioa, bool selected)
{
    m_points.select(ioa, selected);
    emit pointsChanged();
}
void Iec104ServerController::selectVisible(bool selected)
{
    QList<int> ioas;
    for (int row = 0; row < m_filter.rowCount(); ++row)
        ioas.append(m_filter.index(row, 0).data(Iec104ServerPointModel::IoaRole).toInt());
    for (int ioa : ioas) m_points.select(ioa, selected);
    emit pointsChanged();
}
void Iec104ServerController::filterPoints(const QString &search, int type)
{
    m_filter.setSearch(search); m_filter.setType(type);
    emit pointsChanged();
}
void Iec104ServerController::setPointColumnFilter(int column, const QString &text)
{
    m_filter.setColumnFilter(column, text);
    emit pointsChanged();
}
bool Iec104ServerController::sendSelected(const QString &targetKey)
{
    if (sending()) return false;
    bool ok = false;
    const quint64 id = targetKey.toULongLong(&ok);
    if (!running() || !ok || (id ? !m_sessions.isActive(id) : !activeClientCount()))
        return fail(tr("没有可传输的目标客户端"));
    const auto ioas = m_points.selectedIoas();
    if (ioas.isEmpty() || ioas.size() > 100) return fail(tr("每次请选择 1–100 点上送"));
    clearError();
    for (int ioa : ioas) m_pendingSubmissions.insert(ioa);
    emit pointsChanged();
    for (int ioa : ioas) m_server.sendPoint(ioa, id);
    return true;
}

bool Iec104ServerController::importPointTable(const QUrl &url, bool useHeaderStart, const QString &encoding)
{
    if (importing()) return false;
    if (m_phase != Stopped || sending()) {
        m_importMessage = tr("请先停止监听，再导入模拟点表。");
        emit importChanged();
        return false;
    }
    m_importMessage = tr("正在解析点表…");
    return m_importer.load(url, useHeaderStart, encoding,
                           Iec104ServerPointModel::MaximumPoints, true, true);
}

void Iec104ServerController::applyImportBatch()
{
    // Bounded GUI commits keep controls responsive; listening and edits stay locked.
    if (m_importOffset < m_importPoints.size()) {
        const int end = qMin(m_importOffset + 200, int(m_importPoints.size()));
        for (; m_importOffset < end; ++m_importOffset) {
            const auto &definition = m_importPoints.at(m_importOffset);
            Iec104ServerPoint point;
            point.ioa = definition.ioa;
            point.type = definition.type;
            point.name = definition.name;
            point.unit = definition.unit;
            point.quality = 0x80;
            m_points.upsert(point);
            m_server.setPointValue(point.ioa, point.type, false, 0, 0x80, false);
        }
        emit pointsChanged();
    }
    if (m_importOffset < m_importPoints.size()) {
        QTimer::singleShot(0, this, &Iec104ServerController::applyImportBatch);
        return;
    }
    if (m_importControlOffset < m_importControls.size()) {
        const int end = qMin(m_importControlOffset + 200, int(m_importControls.size()));
        for (; m_importControlOffset < end; ++m_importControlOffset) {
            const auto &definition = m_importControls.at(m_importControlOffset);
            Iec104ServerControl control;
            control.ioa = definition.ioa;
            control.type = definition.type;
            control.name = definition.name;
            const auto *sameAddressPoint = m_points.point(control.ioa);
            if (sameAddressPoint && sameAddressPoint->type == 1) {
                control.feedbackIoa = control.ioa;
                m_server.setCommandMapping(control.ioa, control.type, control.feedbackIoa);
            }
            m_controls.upsert(control);
        }
        emit controlsChanged();
    }
    if (m_importControlOffset < m_importControls.size()) {
        QTimer::singleShot(0, this, &Iec104ServerController::applyImportBatch);
        return;
    }
    const int importedPoints = m_importPoints.size();
    const int importedControls = m_importControls.size();
    m_importMessage = tr("已新增 %1 个模拟点和 %2 个控制点；%3 个控制点尚未映射。数据点初值 0、质量 IV。")
        .arg(importedPoints).arg(importedControls).arg(m_controls.unmappedCount());
    m_importPoints.clear();
    m_importControls.clear();
    m_importApplying = false;
    event(m_importMessage);
    emit importChanged();
}
