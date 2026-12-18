#include "modbustcpsimulator.h"

#include "settingsservice.h"

#include <QCoreApplication>
#include <QLocale>
#include <QStringList>
#include <cmath>
#include <cstring>
#include <iterator>

using PowerComm::Modbus::FunctionCode;
using PowerComm::Modbus::TcpRequest;
using PowerComm::Modbus::TcpResponse;
using PowerComm::Modbus::TcpServer;
using PowerComm::Modbus::TcpServerOptions;

namespace {
enum Bank { Coils, DiscreteInputs, HoldingRegisters, InputRegisters };
enum class PointType { Bit, UInt16, Float32 };

struct Point {
    const char *name;
    Bank bank;
    int address;
    PointType type;
    const char *unit;
};

constexpr Point points[] = {
    {QT_TRANSLATE_NOOP("ModbusTcpSimulator", "相电压"), HoldingRegisters, 0, PointType::Float32, "V"},
    {QT_TRANSLATE_NOOP("ModbusTcpSimulator", "频率"), HoldingRegisters, 2, PointType::Float32, "Hz"},
    {QT_TRANSLATE_NOOP("ModbusTcpSimulator", "功率"), HoldingRegisters, 4, PointType::UInt16, "W"},
    {QT_TRANSLATE_NOOP("ModbusTcpSimulator", "累计电量"), InputRegisters, 0, PointType::UInt16, "kWh"},
    {QT_TRANSLATE_NOOP("ModbusTcpSimulator", "环境温度"), InputRegisters, 1, PointType::UInt16, "°C"},
    {QT_TRANSLATE_NOOP("ModbusTcpSimulator", "模拟继电器 1"), Coils, 0, PointType::Bit, ""},
    {QT_TRANSLATE_NOOP("ModbusTcpSimulator", "模拟继电器 2"), Coils, 1, PointType::Bit, ""},
    {QT_TRANSLATE_NOOP("ModbusTcpSimulator", "电表告警"), DiscreteInputs, 0, PointType::Bit, ""},
    {QT_TRANSLATE_NOOP("ModbusTcpSimulator", "设备运行"), DiscreteInputs, 1, PointType::Bit, ""}
};

constexpr auto settingsGroup = "protocols/modbus/tcpSimulator";
constexpr int schemaVersion = 1;

QString textFor(const char *text)
{
    return QCoreApplication::translate("ModbusTcpSimulator", text);
}

QString bankName(Bank bank)
{
    switch (bank) {
    case Coils: return textFor(QT_TRANSLATE_NOOP("ModbusTcpSimulator", "线圈"));
    case DiscreteInputs: return textFor(QT_TRANSLATE_NOOP("ModbusTcpSimulator", "离散输入"));
    case HoldingRegisters: return textFor(QT_TRANSLATE_NOOP("ModbusTcpSimulator", "保持寄存器"));
    case InputRegisters: return textFor(QT_TRANSLATE_NOOP("ModbusTcpSimulator", "输入寄存器"));
    }
    return {};
}

QString exceptionText(quint8 code)
{
    switch (code) {
    case 1: return textFor(QT_TRANSLATE_NOOP("ModbusTcpSimulator", "不支持该功能"));
    case 2: return textFor(QT_TRANSLATE_NOOP("ModbusTcpSimulator", "请求范围超出模拟点表"));
    case 11: return textFor(QT_TRANSLATE_NOOP("ModbusTcpSimulator", "目标单元未配置"));
    }
    return {};
}

QString hexCode(quint8 value)
{
    return QString::number(value, 16).toUpper().rightJustified(2, QLatin1Char('0'));
}

float wordFloat(quint16 high, quint16 low)
{
    const quint32 bits = (quint32(high) << 16) | low;
    float value = 0.0f;
    static_assert(sizeof(bits) == sizeof(value));
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

void putFloat(QVector<quint16> &words, int offset, float value)
{
    quint32 bits = 0;
    std::memcpy(&bits, &value, sizeof(value));
    words[offset] = quint16(bits >> 16);
    words[offset + 1] = quint16(bits);
}
}

ModbusTcpSimulator::ModbusTcpSimulator(QObject *parent)
    : QObject(parent)
{
    m_log.setProtocolDisplayName(QStringLiteral("Modbus TCP"));
    resetTemplate();
    m_status.clear();
    loadTemplate();
    m_timer.setInterval(1000);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        const float old = voltage();
        const float next = std::isfinite(old) && old >= 220.0f && old < 239.9f
            ? old + 0.1f : 220.0f;
        setVoltage(next);
        emit pointsChanged();
    });

    connect(&m_server, &TcpServer::sessionOpened, this, [this](quint64 id, const QString &peer) {
        m_peers.insert(id, peer);
        logEvent(id, QStringLiteral("connection"), tr("连接"), tr("主站已连接"), QStringLiteral("info"));
        emit clientsChanged();
    });
    connect(&m_server, &TcpServer::sessionClosed, this, [this](quint64 id) {
        logEvent(id, QStringLiteral("connection"), tr("连接"), tr("主站已断开"), QStringLiteral("info"));
        m_peers.remove(id);
        emit clientsChanged();
    });
    connect(&m_server, &TcpServer::errorOccurred, this, [this](const PowerComm::Error &error) {
        const auto session = error.context.value(QStringLiteral("sessionId")).toULongLong();
        logEvent(session, QStringLiteral("transport"), tr("传输"), error.message, QStringLiteral("error"));
    });
    connect(&m_server, &TcpServer::frameObserved, this,
            [this](quint64 id, const QByteArray &frame, bool sent) {
        // 受理的 RX 在 requestReceived 中连同语义一起记下；自动异常 TX 如实保留原始帧。
        if (sent)
            logFrame(id, frame, true, m_outboundFunction,
                     m_outboundSummary.isEmpty() ? tr("服务端自动响应") : m_outboundSummary,
                     m_outboundCorrelation);
    });
    connect(&m_server, &TcpServer::requestReceived, this, &ModbusTcpSimulator::handleRequest);
}

ModbusTcpSimulator::~ModbusTcpSimulator()
{
    m_timer.stop();
    // 避免析构过程中触发面向 QML 的状态通知。
    m_server.disconnect(this);
    m_server.stop();
}

bool ModbusTcpSimulator::validateConnection(const QString &port, const QString &unitId,
                                             int &parsedPort, int &parsedUnitId)
{
    bool portOk = false, unitOk = false;
    parsedPort = port.trimmed().toInt(&portOk);
    parsedUnitId = unitId.trimmed().toInt(&unitOk);
    if (!portOk || parsedPort < 1 || parsedPort > 65535) {
        setStatus(tr("端口需为 1–65535 的整数。"));
        return false;
    }
    if (!unitOk || parsedUnitId < 0 || parsedUnitId > 255) {
        setStatus(tr("单元号需为 0–255 的整数。"));
        return false;
    }
    return true;
}

bool ModbusTcpSimulator::start(const QString &port, const QString &unitId, bool allowWrites)
{
    if (running())
        return false;
    int parsedPort = 0, parsedUnitId = 0;
    if (!validateConnection(port, unitId, parsedPort, parsedUnitId))
        return false;

    TcpServerOptions options;
    options.listenAddress = QStringLiteral("127.0.0.1");
    options.port = quint16(parsedPort);
    options.maximumConnections = 8;
    options.maximumPendingRequestsPerConnection = 8;
    const auto result = m_server.start(options);
    if (!result) {
        const auto message = tr("无法在 127.0.0.1:%1 启动：%2").arg(parsedPort).arg(result.error().message);
        setStatus(message);
        logEvent(0, QStringLiteral("listener"), tr("监听"), message, QStringLiteral("error"));
        return false;
    }
    ++m_runSequence;
    m_port = parsedPort;
    m_unitId = parsedUnitId;
    m_allowWrites = allowWrites;
    setStatus({});
    logEvent(0, QStringLiteral("listener"), tr("监听"),
             tr("已监听 %1，单元号 %2").arg(endpoint()).arg(m_unitId), QStringLiteral("info"));
    emit listenerChanged();
    return true;
}

void ModbusTcpSimulator::stop()
{
    if (!running())
        return;
    setPeriodic(false);
    m_server.stop();
    m_allowWrites = false;
    setStatus({});
    logEvent(0, QStringLiteral("listener"), tr("监听"), tr("已停止监听"), QStringLiteral("info"));
    emit listenerChanged();
}

bool ModbusTcpSimulator::setPeriodic(bool enabled)
{
    if (enabled && !running())
        return false;
    if (enabled == periodic())
        return true;
    if (enabled)
        m_timer.start();
    else
        m_timer.stop();
    emit periodicChanged();
    return true;
}

QVariantList ModbusTcpSimulator::points() const
{
    QVariantList rows;
    for (const auto &point : ::points) {
        const auto &words = m_banks[point.bank];
        const bool wide = point.type == PointType::Float32;
        const QString value = wide
            ? QString::number(wordFloat(words.at(point.address), words.at(point.address + 1)), 'g', 8)
            : QString::number(words.at(point.address));
        const QString format = wide ? QStringLiteral("Float32 · ABCD")
            : point.type == PointType::Bit ? QStringLiteral("Bit") : QStringLiteral("UInt16");
        rows.append(QVariantMap{
            {QStringLiteral("name"), tr(point.name)},
            {QStringLiteral("bank"), bankName(point.bank)},
            {QStringLiteral("address"), wide ? QStringLiteral("%1–%2").arg(point.address).arg(point.address + 1)
                                            : QString::number(point.address)},
            {QStringLiteral("format"), format},
            {QStringLiteral("value"), value},
            {QStringLiteral("unit"), QString::fromUtf8(point.unit)}
        });
    }
    return rows;
}

bool ModbusTcpSimulator::editPoint(int index, const QString &text)
{
    if (index < 0 || index >= int(std::size(::points)))
        return false;
    const auto &point = ::points[index];
    auto &words = m_banks[point.bank];
    const auto input = text.trimmed();
    bool ok = false;
    if (point.type == PointType::Float32) {
        const float value = QLocale::c().toFloat(input, &ok);
        if (!ok || !std::isfinite(value)) {
            setStatus(tr("请输入有效的有限小数，小数点使用“.”。"));
            return false;
        }
        putFloat(words, point.address, value);
    } else {
        const int maximum = point.type == PointType::Bit ? 1 : 65535;
        const int value = input.toInt(&ok);
        if (!ok || value < 0 || value > maximum) {
            setStatus(tr("请输入 0–%1 的整数。").arg(maximum));
            return false;
        }
        words[point.address] = quint16(value);
    }
    if (index == 0)
        setPeriodic(false);
    setStatus(tr("已更新：%1").arg(tr(point.name)));
    emit pointsChanged();
    return true;
}

void ModbusTcpSimulator::resetTemplate()
{
    setPeriodic(false);
    m_banks = {QVector<quint16>{0, 0}, QVector<quint16>{0, 1},
               QVector<quint16>{0, 0, 0, 0, 1750}, QVector<quint16>{387, 24}};
    setVoltage(230.5f);
    putFloat(m_banks[HoldingRegisters], 2, 50.0f);
    setStatus(tr("已恢复内置电表模板"));
    emit pointsChanged();
}

bool ModbusTcpSimulator::saveTemplate(const QString &port, const QString &unitId)
{
    int parsedPort = 0, parsedUnitId = 0;
    if (!validateConnection(port, unitId, parsedPort, parsedUnitId))
        return false;
    QVariantList banks;
    for (const auto &words : m_banks) {
        QVariantList cells;
        for (quint16 word : words)
            cells.append(int(word));
        banks.append(QVariant(cells));
    }
    const bool saved = SettingsService::writeVersionedGroup(QString::fromLatin1(settingsGroup), schemaVersion,
        {{QStringLiteral("port"), parsedPort}, {QStringLiteral("unitId"), parsedUnitId},
         {QStringLiteral("banks"), banks}});
    setStatus(saved ? tr("电表值与监听参数已保存") : tr("无法保存电表模板"));
    return saved;
}

void ModbusTcpSimulator::loadTemplate()
{
    const auto saved = SettingsService::readVersionedGroup(QString::fromLatin1(settingsGroup), schemaVersion);
    if (saved.value(QStringLiteral("schemaVersion")).toInt() != schemaVersion)
        return;

    const int port = saved.value(QStringLiteral("port")).toInt();
    const int unit = saved.value(QStringLiteral("unitId"), -1).toInt();
    if (port >= 1 && port <= 65535 && unit >= 0 && unit <= 255) {
        m_port = port;
        m_unitId = unit;
    }
    const auto banks = saved.value(QStringLiteral("banks")).toList();
    if (banks.size() != int(m_banks.size()))
        return;
    auto loaded = m_banks;
    for (size_t bank = 0; bank < loaded.size(); ++bank) {
        const auto cells = banks.at(bank).toList();
        if (cells.size() != loaded[bank].size())
            return;
        const int maximum = bank == Coils || bank == DiscreteInputs ? 1 : 65535;
        for (qsizetype i = 0; i < cells.size(); ++i) {
            bool ok = false;
            const int value = cells.at(i).toInt(&ok);
            if (!ok || value < 0 || value > maximum)
                return;
            loaded[bank][i] = quint16(value);
        }
    }
    m_banks = std::move(loaded);
}

void ModbusTcpSimulator::handleRequest(quint64 session, const TcpRequest &request)
{
    const QString function = hexCode(static_cast<quint8>(request.function));
    const QString correlation = QStringLiteral("modbus-sim-%1").arg(++m_requestSequence);
    const QString summary = tr("单元 %1 · 功能码 %2 · 偏移 %3 · 数量 %4")
        .arg(request.unitId).arg(function).arg(request.startAddress).arg(request.quantity);
    logFrame(session, request.rawBytes, false, function, summary, correlation);

    Bank bank = HoldingRegisters;
    bool write = false;
    bool single = false;
    quint8 exception = 0;
    switch (request.function) {
    case FunctionCode::ReadCoils: bank = Coils; break;
    case FunctionCode::ReadDiscreteInputs: bank = DiscreteInputs; break;
    case FunctionCode::ReadHoldingRegisters: bank = HoldingRegisters; break;
    case FunctionCode::ReadInputRegisters: bank = InputRegisters; break;
    case FunctionCode::WriteSingleCoil: bank = Coils; write = single = true; break;
    case FunctionCode::WriteSingleRegister: write = single = true; break;
    case FunctionCode::WriteMultipleCoils: bank = Coils; write = true; break;
    case FunctionCode::WriteMultipleRegisters: write = true; break;
    default: exception = 1; break;
    }
    auto &words = m_banks[bank];
    // 用未缩窄的索引核对整个区间，任何一个偏移未配置时不做部分写入。
    const qsizetype start = request.startAddress;
    const qsizetype end = start + request.quantity;
    if (request.unitId != m_unitId)
        exception = 11;
    else if (write && !m_allowWrites)
        exception = 1;
    else if (!exception && end > words.size())
        exception = 2;

    TcpResponse response;
    response.transactionId = request.transactionId;
    response.unitId = request.unitId;
    response.function = request.function;
    response.exception = exception != 0;
    response.exceptionCode = exception;
    response.startAddress = request.startAddress;
    response.quantity = request.quantity;
    if (!exception) {
        if (!write)
            response.values = words.sliced(start, request.quantity);
        else if (single)
            response.values = request.values;
    }

    QStringList valueText;
    const auto &reportedValues = write ? request.values : response.values;
    for (quint16 word : reportedValues)
        valueText.append(QString::number(word));

    m_outboundFunction = function;
    m_outboundCorrelation = correlation;
    m_outboundSummary = exception
        ? tr("%1 · 异常 0x%2：%3").arg(summary, hexCode(exception), exceptionText(exception))
        : tr("%1 · %2 · %3：%4").arg(summary, bankName(bank),
            write ? tr("写入模拟值") : tr("读取成功"), valueText.join(QStringLiteral(", ")));
    const auto result = m_server.sendResponse(session, response);
    if (result && !exception && write) {
        for (qsizetype i = start; i < end; ++i)
            words[i] = request.values.at(i - start);
        if (bank == HoldingRegisters && start < 2)
            setPeriodic(false);
        emit pointsChanged();
    }
    logEvent(session, QStringLiteral("exchange"), tr("请求与响应"),
             result ? m_outboundSummary : tr("%1 · 响应失败：%2").arg(summary, result.error().message),
             result ? (exception ? QStringLiteral("warning") : QStringLiteral("info")) : QStringLiteral("error"),
             correlation);
    m_outboundFunction.clear();
    m_outboundSummary.clear();
    m_outboundCorrelation.clear();
}

void ModbusTcpSimulator::setStatus(const QString &status)
{
    if (m_status == status)
        return;
    m_status = status;
    emit statusChanged();
}

QString ModbusTcpSimulator::endpoint() const
{
    return QStringLiteral("127.0.0.1:%1").arg(m_port);
}

QString ModbusTcpSimulator::sessionLabel(quint64 session) const
{
    return QStringLiteral("sim-%1-%2").arg(m_runSequence).arg(session);
}

void ModbusTcpSimulator::logEvent(quint64 session, const QString &category, const QString &label,
                                  const QString &summary, const QString &severity,
                                  const QString &correlation)
{
    CommunicationEventRecord event;
    event.protocol = QStringLiteral("Modbus TCP");
    event.channelId = endpoint();
    event.sessionId = sessionLabel(session);
    event.localEndpoint = endpoint();
    event.remoteEndpoint = m_peers.value(session);
    event.categoryKey = category;
    event.categoryLabel = label;
    event.summary = summary;
    event.severity = severity;
    event.correlationId = correlation;
    m_log.enqueueEvent(std::move(event));
}

void ModbusTcpSimulator::logFrame(quint64 session, const QByteArray &bytes, bool sent,
                                  const QString &function, const QString &summary,
                                  const QString &correlation)
{
    if (bytes.isEmpty())
        return;
    ProtocolFrameRecord frame;
    frame.protocol = QStringLiteral("Modbus TCP");
    frame.channelId = endpoint();
    frame.sessionId = sessionLabel(session);
    frame.localEndpoint = endpoint();
    frame.remoteEndpoint = m_peers.value(session);
    frame.direction = sent ? QStringLiteral("TX") : QStringLiteral("RX");
    frame.layerKey = QStringLiteral("mbap-pdu");
    frame.layerLabel = QStringLiteral("MBAP/PDU");
    frame.functionKey = function;
    frame.functionLabel = function;
    frame.summary = summary;
    frame.rawBytes = bytes;
    frame.originalByteCount = bytes.size();
    frame.correlationId = correlation;
    if (!function.isEmpty())
        frame.parseState = QStringLiteral("parsed");
    m_log.enqueueFrame(std::move(frame));
}

float ModbusTcpSimulator::voltage() const
{
    const auto &words = m_banks[HoldingRegisters];
    return wordFloat(words.at(0), words.at(1));
}

void ModbusTcpSimulator::setVoltage(float value)
{
    putFloat(m_banks[HoldingRegisters], 0, value);
}
