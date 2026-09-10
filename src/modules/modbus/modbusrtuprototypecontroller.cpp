#include "modbusrtuprototypecontroller.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QTime>
#include <QTimer>

namespace {

QVariantMap responseRow(const QString &address, const QString &name,
                        const QString &rawValue, const QString &parsedValue,
                        const QString &unit, const QString &rawBytes)
{
    return {
        {QStringLiteral("address"), address},
        {QStringLiteral("name"), name},
        {QStringLiteral("rawValue"), rawValue},
        {QStringLiteral("parsedValue"), parsedValue},
        {QStringLiteral("unit"), unit},
        {QStringLiteral("rawBytes"), rawBytes},
        {QStringLiteral("status"), QCoreApplication::translate(
             "ModbusRtuPrototypeController", "正常")}
    };
}

QVariantMap request(const QString &name, const QString &functionCode,
                    const QString &functionLabel, const QString &startAddress,
                    int quantity, const QVariantList &rows)
{
    // Raw templates are deliberately kept as transport payloads. Encoding,
    // CRC and response decoding belong to the future PowerCommCore Modbus API.
    QByteArray rawBytes = QByteArray::fromHex("010300000008440c");
    if (functionCode == QStringLiteral("03") && startAddress == QStringLiteral("40009"))
        rawBytes = QByteArray::fromHex("01030008000445c9");
    else if (functionCode == QStringLiteral("06"))
        rawBytes = QByteArray::fromHex("010600000001480a");
    else if (functionCode == QStringLiteral("10"))
        rawBytes = QByteArray::fromHex("0110006300040800000000000000");
    return {
        {QStringLiteral("name"), name},
        {QStringLiteral("slave"), 1},
        {QStringLiteral("functionCode"), functionCode},
        {QStringLiteral("functionLabel"), functionLabel},
        {QStringLiteral("startAddress"), startAddress},
        {QStringLiteral("quantity"), quantity},
        {QStringLiteral("requestBytes"), rawBytes},
        {QStringLiteral("subtitle"), QCoreApplication::translate(
             "ModbusRtuPrototypeController", "FC%1 · %2 · %3 个")
             .arg(functionCode, startAddress).arg(quantity)},
        {QStringLiteral("responseRows"), rows}
    };
}

QDateTime mockTimestamp(qint64 offsetMs)
{
    return QDateTime(QDate(2026, 9, 10), QTime(7, 42, 16, 113), Qt::UTC)
        .addMSecs(offsetMs);
}

} // namespace

ModbusRtuPrototypeController::ModbusRtuPrototypeController(QObject *parent)
    : QObject(parent), m_serial(this)
{
    m_log.setProtocolDisplayName(QStringLiteral("Modbus RTU"));
    m_log.setBufferingLimits(200, 64, 1);
    m_responseTimer.setSingleShot(true);
    m_responseTimer.setInterval(1000);
    connect(&m_serial, &ModbusRtuSerialAdapter::stateChanged, this, [this] {
        const bool open = m_serial.isOpen();
        if (m_connected == open)
            return;
        m_connected = open;
        if (!m_connected)
            m_sending = false;
        emit stateChanged();
    });
    connect(&m_serial, &ModbusRtuSerialAdapter::portsChanged, this, [this] {
        emit portsChanged();
        emit configurationChanged();
    });
    connect(&m_serial, &ModbusRtuSerialAdapter::configurationChanged, this, [this] {
        m_channelId = m_serial.portName();
        m_localEndpoint = QStringLiteral("%1 / %2 / %3")
            .arg(m_serial.portName(), QString::number(m_serial.baudRate()),
                 m_serial.frameFormat());
        emit configurationChanged();
    });
    connect(&m_serial, &ModbusRtuSerialAdapter::bytesReceived,
            this, &ModbusRtuPrototypeController::appendReceivedFrame);
    connect(&m_serial, &ModbusRtuSerialAdapter::bytesSent, this, [this](const QByteArray &) {
        ++m_sentFrameCount;
        emit transportDataChanged();
    });
    connect(&m_serial, &ModbusRtuSerialAdapter::errorOccurred, this, [this](const QString &message) {
        m_statusText = tr("串口错误：%1").arg(message);
        appendConnectionEvent(m_statusText, QStringLiteral("error"));
        emit stateChanged();
    });
    connect(&m_responseTimer, &QTimer::timeout, this, [this] {
        if (!m_sending)
            return;
        m_sending = false;
        m_statusText = tr("等待从站响应超时");
        appendConnectionEvent(m_statusText, QStringLiteral("warning"));
        emit stateChanged();
    });

    const QVariantList voltageRows = {
        responseRow(QStringLiteral("40001"), tr("线电压 A"), QStringLiteral("2205"), QStringLiteral("220.5"), QStringLiteral("V"), QStringLiteral("08 9D")),
        responseRow(QStringLiteral("40002"), tr("线电压 B"), QStringLiteral("2198"), QStringLiteral("219.8"), QStringLiteral("V"), QStringLiteral("08 96")),
        responseRow(QStringLiteral("40003"), tr("线电压 C"), QStringLiteral("2211"), QStringLiteral("221.1"), QStringLiteral("V"), QStringLiteral("08 A3")),
        responseRow(QStringLiteral("40004"), tr("相电压 A"), QStringLiteral("1278"), QStringLiteral("127.8"), QStringLiteral("V"), QStringLiteral("04 FE")),
        responseRow(QStringLiteral("40005"), tr("相电压 B"), QStringLiteral("1275"), QStringLiteral("127.5"), QStringLiteral("V"), QStringLiteral("04 FB")),
        responseRow(QStringLiteral("40006"), tr("相电压 C"), QStringLiteral("1279"), QStringLiteral("127.9"), QStringLiteral("V"), QStringLiteral("04 FF")),
        responseRow(QStringLiteral("40007"), tr("频率"), QStringLiteral("500"), QStringLiteral("50.0"), QStringLiteral("Hz"), QStringLiteral("01 F4")),
        responseRow(QStringLiteral("40008"), tr("功率因数"), QStringLiteral("995"), QStringLiteral("0.995"), QStringLiteral("—"), QStringLiteral("03 E3"))
    };
    const QVariantList frequencyRows = {
        responseRow(QStringLiteral("40009"), tr("频率"), QStringLiteral("5000"), QStringLiteral("50.00"), QStringLiteral("Hz"), QStringLiteral("13 88")),
        responseRow(QStringLiteral("40010"), tr("功率因数"), QStringLiteral("985"), QStringLiteral("0.985"), QStringLiteral("—"), QStringLiteral("03 D9")),
        responseRow(QStringLiteral("40011"), tr("有功功率"), QStringLiteral("386"), QStringLiteral("38.6"), QStringLiteral("kW"), QStringLiteral("01 82")),
        responseRow(QStringLiteral("40012"), tr("无功功率"), QStringLiteral("74"), QStringLiteral("7.4"), QStringLiteral("kvar"), QStringLiteral("00 4A"))
    };
    const QVariantList statusRows = {
        responseRow(QStringLiteral("40100"), tr("运行状态字"), QStringLiteral("1"), QStringLiteral("0x0001"), QStringLiteral("—"), QStringLiteral("00 01"))
    };
    const QVariantList controlRows = {
        responseRow(QStringLiteral("00001"), tr("控制输出"), QStringLiteral("1"), tr("合"), QStringLiteral("—"), QStringLiteral("FF 00"))
    };

    m_requests = {
        request(tr("读取三相电压"), QStringLiteral("03"), tr("03 读保持寄存器"), QStringLiteral("40001"), 8, voltageRows),
        request(tr("读取频率与功率因数"), QStringLiteral("03"), tr("03 读保持寄存器"), QStringLiteral("40009"), 4, frequencyRows),
        request(tr("写入控制字"), QStringLiteral("06"), tr("06 写单个寄存器"), QStringLiteral("00001"), 1, controlRows),
        request(tr("自定义请求"), QStringLiteral("10"), tr("10 写多个寄存器"), QStringLiteral("00100"), 4, statusRows)
    };

    m_statusText = tr("串口未连接");
    appendExchange(m_requests.at(0).toMap(), true);
    appendExchange(m_requests.at(0).toMap(), true);
    appendExchange(m_requests.at(0).toMap(), true);
}

QVariantMap ModbusRtuPrototypeController::selectedRequest() const
{
    return m_selectedRequestIndex >= 0 && m_selectedRequestIndex < m_requests.size()
        ? m_requests.at(m_selectedRequestIndex).toMap() : QVariantMap{};
}

QVariantList ModbusRtuPrototypeController::responseRows() const
{
    return selectedRequest().value(QStringLiteral("responseRows")).toList();
}

void ModbusRtuPrototypeController::selectRequestByName(const QString &name)
{
    for (int index = 0; index < m_requests.size(); ++index) {
        if (m_requests.at(index).toMap().value(QStringLiteral("name")).toString() == name) {
            if (m_selectedRequestIndex == index)
                return;
            m_selectedRequestIndex = index;
            const int count = responseRows().size();
            m_statusText = tr("响应 %1 项 · 18 ms · CRC 正确").arg(count);
            emit selectionChanged();
            emit stateChanged();
            return;
        }
    }
}

void ModbusRtuPrototypeController::toggleConnection()
{
    if (!m_realTransport) {
        m_connected = !m_connected;
        m_statusText = m_connected ? tr("已连接，可发送请求") : tr("未连接");
        appendConnectionEvent(m_connected ? tr("已连接") : tr("已断开"),
                              m_connected ? QStringLiteral("info") : QStringLiteral("warning"));
        emit stateChanged();
        return;
    }
    if (m_serial.isOpen()) {
        m_serial.closePort();
        m_sending = false;
        m_statusText = tr("串口已断开");
        appendConnectionEvent(tr("串口 %1 已断开").arg(m_serial.portName()),
                              QStringLiteral("warning"));
        emit stateChanged();
        return;
    }

    if (m_serial.openPort()) {
        m_connected = true;
        m_statusText = tr("串口已连接，可发送请求");
        appendConnectionEvent(tr("串口 %1 已连接").arg(m_serial.portName()),
                              QStringLiteral("info"));
    } else {
        m_connected = false;
    }
    emit stateChanged();
}

void ModbusRtuPrototypeController::sendRequest()
{
    if (!m_connected) {
        m_statusText = tr("请先连接串口");
        appendConnectionEvent(m_statusText, QStringLiteral("warning"));
        emit stateChanged();
        return;
    }
    if (m_sending)
        return;

    if (!m_realTransport) {
        m_sending = true;
        m_statusText = tr("正在等待从站响应…");
        emit stateChanged();
        appendExchange(selectedRequest(), true);
        QTimer::singleShot(140, this, [this] {
            m_sending = false;
            m_statusText = tr("响应 %1 项 · 18 ms · CRC 正确").arg(responseRows().size());
            emit stateChanged();
        });
        return;
    }

    const QVariantMap requestData = selectedRequest();
    const QByteArray bytes = requestData.value(QStringLiteral("requestBytes")).toByteArray();
    if (bytes.isEmpty()) {
        m_statusText = tr("请求没有可发送的原始帧");
        appendConnectionEvent(m_statusText, QStringLiteral("error"));
        emit stateChanged();
        return;
    }
    if (!m_serial.writeBytes(bytes)) {
        m_statusText = tr("串口写入失败");
        emit stateChanged();
        return;
    }

    m_sending = true;
    m_statusText = tr("正在等待从站响应…");
    appendExchange(requestData);
    m_responseTimer.start();
    emit stateChanged();
}

void ModbusRtuPrototypeController::refreshPorts()
{
    m_serial.refreshPorts();
}

void ModbusRtuPrototypeController::setPortName(const QString &name)
{
    m_serial.setPortName(name);
}

void ModbusRtuPrototypeController::setBaudRate(int rate)
{
    m_serial.setBaudRate(rate);
}

void ModbusRtuPrototypeController::setFrameFormat(const QString &format)
{
    m_serial.setFrameFormat(format);
}

void ModbusRtuPrototypeController::addRequest()
{
    const QString name = tr("新建请求 %1").arg(m_newRequestSequence++);
    const QVariantList rows = {
        responseRow(QStringLiteral("40001"), tr("未命名寄存器"), QStringLiteral("0"), QStringLiteral("0"), QStringLiteral("—"), QStringLiteral("00 00"))
    };
    m_requests.append(request(name, QStringLiteral("03"), tr("03 读保持寄存器"),
                              QStringLiteral("40001"), 1, rows));
    m_selectedRequestIndex = m_requests.size() - 1;
    m_statusText = tr("已创建请求，可编辑参数后发送");
    emit requestsChanged();
    emit selectionChanged();
    emit stateChanged();
}

void ModbusRtuPrototypeController::deleteSelectedRequest()
{
    if (m_requests.size() <= 1)
        return;
    m_requests.removeAt(m_selectedRequestIndex);
    m_selectedRequestIndex = qMin(m_selectedRequestIndex, m_requests.size() - 1);
    m_statusText = tr("已删除请求");
    emit requestsChanged();
    emit selectionChanged();
    emit stateChanged();
}

void ModbusRtuPrototypeController::configureProtocol(const QString &protocolDisplayName,
                                                     const QString &channelId,
                                                     const QString &localEndpoint,
                                                     const QString &remoteEndpoint)
{
    m_protocolDisplayName = protocolDisplayName;
    m_realTransport = protocolDisplayName.contains(QStringLiteral("RTU"), Qt::CaseInsensitive);
    m_channelId = channelId;
    m_localEndpoint = localEndpoint;
    m_remoteEndpoint = remoteEndpoint;
    m_log.setProtocolDisplayName(m_protocolDisplayName);
    m_connected = true;
    m_sending = false;
    m_statusText = tr("响应 %1 项 · 12 ms · MBAP/PDU 正常").arg(responseRows().size());
    m_log.clearEvents();
    m_log.clearFrames();
    m_exchangeSequence = 1;
    m_mockTimeOffsetMs = 0;
    appendExchange(m_requests.at(m_selectedRequestIndex).toMap(), true);
    appendExchange(m_requests.at(m_selectedRequestIndex).toMap(), true);
    appendExchange(m_requests.at(m_selectedRequestIndex).toMap(), true);
    emit stateChanged();
}

void ModbusRtuPrototypeController::appendConnectionEvent(const QString &summary,
                                                         const QString &severity)
{
    CommunicationEventRecord event;
    event.observedAtUtc = mockTimestamp(m_mockTimeOffsetMs += 1);
    event.protocol = m_protocolDisplayName;
    event.channelId = m_channelId;
    event.sessionId = QStringLiteral("modbus-rtu-prototype");
    event.localEndpoint = m_localEndpoint;
    event.remoteEndpoint = m_remoteEndpoint;
    event.severity = severity;
    event.categoryKey = QStringLiteral("connection");
    event.categoryLabel = tr("串口");
    event.summary = summary;
    m_log.enqueueEvent(std::move(event));
}

void ModbusRtuPrototypeController::appendExchange(const QVariantMap &requestData, bool seedData)
{
    const QString correlation = QStringLiteral("rtu-%1").arg(m_exchangeSequence++);
    const QString functionCode = requestData.value(QStringLiteral("functionCode")).toString();
    const QString functionLabel = requestData.value(QStringLiteral("functionLabel")).toString();
    const QString address = requestData.value(QStringLiteral("startAddress")).toString();
    const int quantity = requestData.value(QStringLiteral("quantity")).toInt();
    const QString requestName = requestData.value(QStringLiteral("name")).toString();

    const auto addEvent = [&](const QString &summary, const QString &category,
                              const QString &label, qint64 offsetMs) {
        CommunicationEventRecord event;
        event.observedAtUtc = mockTimestamp(m_mockTimeOffsetMs += offsetMs);
        event.protocol = m_protocolDisplayName;
        event.channelId = m_channelId;
        event.sessionId = QStringLiteral("modbus-rtu-prototype");
        event.localEndpoint = m_localEndpoint;
        event.remoteEndpoint = m_remoteEndpoint;
        event.severity = QStringLiteral("info");
        event.categoryKey = category;
        event.categoryLabel = label;
        event.summary = summary;
        event.correlationId = correlation;
        m_log.enqueueEvent(std::move(event));
    };
    const auto addFrame = [&](const QByteArray &bytes, const QString &direction,
                              const QString &summary, qint64 offsetMs) {
        ProtocolFrameRecord frame;
        frame.observedAtUtc = mockTimestamp(m_mockTimeOffsetMs += offsetMs);
        frame.protocol = m_protocolDisplayName;
        frame.channelId = m_channelId;
        frame.sessionId = QStringLiteral("modbus-rtu-prototype");
        frame.localEndpoint = m_localEndpoint;
        frame.remoteEndpoint = m_remoteEndpoint;
        frame.direction = direction;
        frame.layerKey = QStringLiteral("rtu");
        frame.layerLabel = QStringLiteral("RTU");
        frame.functionKey = functionCode;
        frame.functionLabel = functionLabel;
        frame.summary = summary;
        frame.rawBytes = bytes;
        frame.originalByteCount = bytes.size();
        frame.correlationId = correlation;
        frame.parseState = QStringLiteral("parsed");
        m_log.enqueueFrame(std::move(frame));
    };

    addEvent(tr("发送请求：从站 1，功能码 %1，地址 %2，数量 %3")
                 .arg(functionCode, address).arg(quantity),
             QStringLiteral("request"), tr("请求"), seedData ? 103 : 1);
    addFrame(requestData.value(QStringLiteral("requestBytes")).toByteArray(), QStringLiteral("tx"),
             tr("%1（%2，%3 个）").arg(functionLabel, address).arg(quantity), 0);
    if (seedData) {
        addEvent(tr("收到从站响应：%1").arg(requestName),
                 QStringLiteral("response"), tr("响应"), 18);
        addFrame(QByteArray::fromHex("010310089d089608a304fe04fb04ff01f403e3e73c"),
                 QStringLiteral("rx"), tr("响应 %1 项 · CRC 正确").arg(responseRows().size()), 0);
    }
}

void ModbusRtuPrototypeController::appendReceivedFrame(const QByteArray &bytes)
{
    if (bytes.isEmpty())
        return;
    m_responseTimer.stop();
    m_sending = false;
    ++m_receivedFrameCount;
    m_lastReceivedHex = bytes.toHex(' ').toUpper();

    ProtocolFrameRecord frame;
    frame.observedAtUtc = QDateTime::currentDateTimeUtc();
    frame.protocol = m_protocolDisplayName;
    frame.channelId = m_serial.portName();
    frame.sessionId = QStringLiteral("modbus-rtu-live");
    frame.localEndpoint = QStringLiteral("%1 / %2 / %3")
        .arg(m_serial.portName(), QString::number(m_serial.baudRate()),
             m_serial.frameFormat());
    frame.remoteEndpoint = m_remoteEndpoint;
    frame.direction = QStringLiteral("rx");
    frame.layerKey = QStringLiteral("rtu");
    frame.layerLabel = QStringLiteral("RTU");
    frame.summary = tr("收到 %1 字节（等待 PowerCommCore 解码）").arg(bytes.size());
    frame.rawBytes = bytes;
    frame.originalByteCount = bytes.size();
    frame.parseState = QStringLiteral("raw");
    m_log.enqueueFrame(std::move(frame));

    CommunicationEventRecord event;
    event.observedAtUtc = QDateTime::currentDateTimeUtc();
    event.protocol = m_protocolDisplayName;
    event.channelId = m_serial.portName();
    event.sessionId = QStringLiteral("modbus-rtu-live");
    event.localEndpoint = QStringLiteral("%1 / %2 / %3")
        .arg(m_serial.portName(), QString::number(m_serial.baudRate()),
             m_serial.frameFormat());
    event.remoteEndpoint = m_remoteEndpoint;
    event.severity = QStringLiteral("info");
    event.categoryKey = QStringLiteral("response");
    event.categoryLabel = tr("响应");
    event.summary = tr("收到串口数据：%1 字节").arg(bytes.size());
    m_log.enqueueEvent(std::move(event));

    m_statusText = tr("已收到 %1 字节，等待协议解码").arg(bytes.size());
    emit transportDataChanged();
    emit stateChanged();
}
