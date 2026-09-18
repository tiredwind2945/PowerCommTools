#include "modbustcpprototypecontroller.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QTime>

namespace {

QVariantMap responseRow(const QString &address, quint16 value,
                        const QString &floatValue = QStringLiteral("—"))
{
    const QString hexValue = QStringLiteral("0x")
        + QString::number(value, 16).toUpper().rightJustified(4, QLatin1Char('0'));
    return {
        {QStringLiteral("address"), address},
        {QStringLiteral("hexValue"), hexValue},
        {QStringLiteral("unsignedValue"), QString::number(value)},
        {QStringLiteral("signedValue"), QString::number(static_cast<qint16>(value))},
        {QStringLiteral("floatValue"), floatValue}
    };
}

QString spacedHex(const QByteArray &bytes)
{
    return QString::fromLatin1(bytes.toHex(' ').toUpper());
}

QByteArray mbapFrame(quint16 transactionId, int unitId, const QByteArray &pdu)
{
    QByteArray frame;
    frame.reserve(7 + pdu.size());
    frame.append(char(transactionId >> 8));
    frame.append(char(transactionId & 0xFF));
    frame.append(char(0));
    frame.append(char(0));
    const quint16 length = quint16(1 + pdu.size());
    frame.append(char(length >> 8));
    frame.append(char(length & 0xFF));
    frame.append(char(unitId));
    frame.append(pdu);
    return frame;
}

QVariantMap request(const QString &name, const QString &functionCode,
                    const QString &functionLabel, int logicalAddress, int quantity,
                    const QByteArray &requestPdu, const QByteArray &responsePdu,
                    const QVariantList &rows)
{
    const QString address = QStringLiteral("%1").arg(logicalAddress, 5, 10, QLatin1Char('0'));
    return {
        {QStringLiteral("name"), name},
        {QStringLiteral("functionCode"), functionCode},
        {QStringLiteral("functionLabel"), functionLabel},
        {QStringLiteral("startAddress"), address},
        {QStringLiteral("pduOffset"), ModbusTcpPrototypeController::protocolOffset(functionCode, logicalAddress)},
        {QStringLiteral("quantity"), quantity},
        {QStringLiteral("requestPdu"), requestPdu},
        {QStringLiteral("responsePdu"), responsePdu},
        {QStringLiteral("subtitle"), QCoreApplication::translate(
             "ModbusTcpPrototypeController", "FC%1 · 逻辑地址 %2 · %3 个")
             .arg(functionCode, address).arg(quantity)},
        {QStringLiteral("responseRows"), rows}
    };
}

QDateTime mockTimestamp(qint64 offsetMs)
{
    return QDateTime(QDate(2026, 9, 13), QTime(9, 18, 26, 100), Qt::UTC)
        .addMSecs(offsetMs);
}

QString functionLabel(const QString &functionCode)
{
    if (functionCode == QStringLiteral("01"))
        return QCoreApplication::translate("ModbusTcpPrototypeController", "01 读线圈");
    if (functionCode == QStringLiteral("04"))
        return QCoreApplication::translate("ModbusTcpPrototypeController", "04 读输入寄存器");
    if (functionCode == QStringLiteral("05"))
        return QCoreApplication::translate("ModbusTcpPrototypeController", "05 写单个线圈");
    if (functionCode == QStringLiteral("06"))
        return QCoreApplication::translate("ModbusTcpPrototypeController", "06 写单个寄存器");
    if (functionCode == QStringLiteral("10"))
        return QCoreApplication::translate("ModbusTcpPrototypeController", "16 写多个寄存器");
    return QCoreApplication::translate("ModbusTcpPrototypeController", "03 读保持寄存器");
}

} // namespace

ModbusTcpPrototypeController::ModbusTcpPrototypeController(QObject *parent)
    : QObject(parent)
{
    m_log.setProtocolDisplayName(QStringLiteral("Modbus TCP"));
    m_log.setBufferingLimits(200, 64, 100);
    m_responseTimer.setSingleShot(true);
    m_responseTimer.setInterval(140);
    connect(&m_responseTimer, &QTimer::timeout, this, [this] {
        if (!m_sending)
            return;
        m_sending = false;
        ++m_requestCount;
        updateTransaction(true);
        appendExchange(selectedRequest());
        m_statusText = tr("模拟响应 %1 项 · 18 ms · MBAP/PDU 正常").arg(responseRows().size());
        emit statisticsChanged();
        emit stateChanged();
    });

    const QVariantList holdingRows = {
        responseRow(QStringLiteral("40001"), 0x000A),
        responseRow(QStringLiteral("40002"), 0x00C8),
        responseRow(QStringLiteral("40003"), 0x0001),
        responseRow(QStringLiteral("40004"), 0xFF9C),
        responseRow(QStringLiteral("40005"), 0x4120, QStringLiteral("10.000000")),
        responseRow(QStringLiteral("40006"), 0x0000),
        responseRow(QStringLiteral("40007"), 0x2710),
        responseRow(QStringLiteral("40008"), 0x0032)
    };
    const QVariantList inputRows = {
        responseRow(QStringLiteral("30001"), 0x089D),
        responseRow(QStringLiteral("30002"), 0x0896),
        responseRow(QStringLiteral("30003"), 0x08A3),
        responseRow(QStringLiteral("30004"), 0x01F4)
    };
    const QVariantList writeRow = {responseRow(QStringLiteral("40001"), 0xFF9C)};
    const QVariantList multiWriteRows = {
        responseRow(QStringLiteral("40100"), 0x0001),
        responseRow(QStringLiteral("40101"), 0x0002),
        responseRow(QStringLiteral("40102"), 0x0003),
        responseRow(QStringLiteral("40103"), 0x0004)
    };

    m_requests = {
        request(tr("读取保持寄存器"), QStringLiteral("03"), functionLabel(QStringLiteral("03")),
                40001, 8, QByteArray::fromHex("0300000008"),
                QByteArray::fromHex("0310000a00c80001ff9c4120000027100032"), holdingRows),
        request(tr("读取输入寄存器"), QStringLiteral("04"), functionLabel(QStringLiteral("04")),
                30001, 4, QByteArray::fromHex("0400000004"),
                QByteArray::fromHex("0408089d089608a301f4"), inputRows),
        request(tr("写入单个寄存器"), QStringLiteral("06"), functionLabel(QStringLiteral("06")),
                40001, 1, QByteArray::fromHex("060000ff9c"),
                QByteArray::fromHex("060000ff9c"), writeRow),
        request(tr("写入多个寄存器"), QStringLiteral("10"), functionLabel(QStringLiteral("10")),
                40100, 4, QByteArray::fromHex("1000630004080001000200030004"),
                QByteArray::fromHex("1000630004"), multiWriteRows)
    };

    m_statusText = tr("模拟数据 · 未连接");
    updateTransaction(true);
}

QVariantMap ModbusTcpPrototypeController::selectedRequest() const
{
    return m_selectedRequestIndex >= 0 && m_selectedRequestIndex < m_requests.size()
        ? m_requests.at(m_selectedRequestIndex).toMap() : QVariantMap{};
}

QVariantList ModbusTcpPrototypeController::responseRows() const
{
    return selectedRequest().value(QStringLiteral("responseRows")).toList();
}

void ModbusTcpPrototypeController::setHost(const QString &host)
{
    const QString trimmed = host.trimmed();
    if (trimmed.isEmpty() || trimmed == m_host)
        return;
    m_host = trimmed;
    emit configurationChanged();
    updateTransaction(!m_transactionDetail.value(QStringLiteral("rxHex")).toString().isEmpty());
}

void ModbusTcpPrototypeController::setPort(int port)
{
    if (port < 1 || port > 65535 || port == m_port)
        return;
    m_port = port;
    emit configurationChanged();
    updateTransaction(!m_transactionDetail.value(QStringLiteral("rxHex")).toString().isEmpty());
}

void ModbusTcpPrototypeController::setUnitId(int unitId)
{
    if (unitId < 0 || unitId > 255 || unitId == m_unitId)
        return;
    m_unitId = unitId;
    emit configurationChanged();
    updateTransaction(!m_transactionDetail.value(QStringLiteral("rxHex")).toString().isEmpty());
}

void ModbusTcpPrototypeController::selectRequestByName(const QString &name)
{
    for (int index = 0; index < m_requests.size(); ++index) {
        if (m_requests.at(index).toMap().value(QStringLiteral("name")).toString() != name)
            continue;
        if (m_selectedRequestIndex == index)
            return;
        m_selectedRequestIndex = index;
        updateTransaction(true);
        m_statusText = m_connected
            ? tr("模拟数据预览 · 可发送当前请求")
            : tr("模拟数据预览 · 未连接");
        emit selectionChanged();
        emit stateChanged();
        return;
    }
}

void ModbusTcpPrototypeController::toggleConnection()
{
    if (m_sending)
        m_responseTimer.stop();
    m_sending = false;
    m_connected = !m_connected;
    m_statusText = m_connected
        ? tr("模拟连接已建立，可发送请求")
        : tr("模拟数据 · 未连接");
    appendConnectionEvent(m_connected
        ? tr("已建立模拟 TCP 连接：%1:%2").arg(m_host).arg(m_port)
        : tr("模拟 TCP 连接已断开"),
        m_connected ? QStringLiteral("info") : QStringLiteral("warning"));
    emit stateChanged();
}

void ModbusTcpPrototypeController::sendRequest()
{
    if (!m_connected) {
        m_statusText = tr("请先建立模拟 TCP 连接");
        appendConnectionEvent(m_statusText, QStringLiteral("warning"));
        emit stateChanged();
        return;
    }
    if (m_sending || selectedRequest().isEmpty())
        return;
    m_sending = true;
    m_statusText = tr("正在生成模拟响应…");
    emit stateChanged();
    m_responseTimer.start();
}

void ModbusTcpPrototypeController::addRequest()
{
    const QString name = tr("新建请求 %1").arg(m_newRequestSequence++);
    m_requests.append(request(name, QStringLiteral("03"), functionLabel(QStringLiteral("03")),
                              40001, 1, QByteArray::fromHex("0300000001"),
                              QByteArray::fromHex("03020000"),
                              {responseRow(QStringLiteral("40001"), 0)}));
    m_selectedRequestIndex = m_requests.size() - 1;
    updateTransaction(true);
    m_statusText = tr("已创建模拟请求，可编辑后保存");
    emit requestsChanged();
    emit selectionChanged();
    emit stateChanged();
}

void ModbusTcpPrototypeController::deleteSelectedRequest()
{
    if (m_requests.size() <= 1)
        return;
    m_requests.removeAt(m_selectedRequestIndex);
    m_selectedRequestIndex = qMin(m_selectedRequestIndex, m_requests.size() - 1);
    updateTransaction(true);
    m_statusText = tr("已删除请求");
    emit requestsChanged();
    emit selectionChanged();
    emit stateChanged();
}

void ModbusTcpPrototypeController::saveConfiguration()
{
    m_statusText = tr("模拟连接配置已保存：%1:%2，单元 %3")
        .arg(m_host).arg(m_port).arg(m_unitId);
    emit stateChanged();
}

void ModbusTcpPrototypeController::saveSelectedRequest(const QString &functionCode,
                                                       const QString &logicalAddress,
                                                       int quantity)
{
    if (m_selectedRequestIndex < 0 || m_selectedRequestIndex >= m_requests.size())
        return;
    bool ok = false;
    const int logical = logicalAddress.toInt(&ok);
    const int offset = protocolOffset(functionCode, logical);
    if (!ok || offset < 0 || offset > 0xFFFF || quantity < 1 || quantity > 125) {
        m_statusText = tr("请求参数无效：请检查逻辑地址和数量");
        emit stateChanged();
        return;
    }

    QVariantMap data = m_requests.at(m_selectedRequestIndex).toMap();
    QByteArray pdu;
    const int requestedQuantity = (functionCode == QStringLiteral("06")
                                   || functionCode == QStringLiteral("05")) ? 1 : quantity;
    pdu.append(char(functionCode.toInt(nullptr, 16)));
    pdu.append(char(offset >> 8));
    pdu.append(char(offset & 0xFF));
    if (functionCode == QStringLiteral("06")) {
        pdu.append(char(0));
        pdu.append(char(0));
    } else if (functionCode == QStringLiteral("05")) {
        pdu.append(char(0xFF));
        pdu.append(char(0));
    } else if (functionCode == QStringLiteral("10")) {
        pdu.append(char(requestedQuantity >> 8));
        pdu.append(char(requestedQuantity & 0xFF));
        pdu.append(char(requestedQuantity * 2));
        pdu.append(QByteArray(requestedQuantity * 2, char(0)));
    } else {
        pdu.append(char(requestedQuantity >> 8));
        pdu.append(char(requestedQuantity & 0xFF));
    }

    QVariantList rows;
    for (int index = 0; index < qMin(requestedQuantity, 16); ++index)
        rows.append(responseRow(
            QStringLiteral("%1").arg(logical + index, 5, 10, QLatin1Char('0')), 0));
    QByteArray responsePdu;
    if (functionCode == QStringLiteral("03") || functionCode == QStringLiteral("04")) {
        responsePdu.append(char(functionCode.toInt(nullptr, 16)));
        responsePdu.append(char(rows.size() * 2));
        responsePdu.append(QByteArray(rows.size() * 2, char(0)));
    } else if (functionCode == QStringLiteral("10")) {
        responsePdu.append(char(0x10));
        responsePdu.append(char(offset >> 8));
        responsePdu.append(char(offset & 0xFF));
        responsePdu.append(char(requestedQuantity >> 8));
        responsePdu.append(char(requestedQuantity & 0xFF));
    } else {
        responsePdu = pdu;
    }

    const QString address = QStringLiteral("%1").arg(logical, 5, 10, QLatin1Char('0'));
    data.insert(QStringLiteral("functionCode"), functionCode);
    data.insert(QStringLiteral("functionLabel"), functionLabel(functionCode));
    data.insert(QStringLiteral("startAddress"), address);
    data.insert(QStringLiteral("pduOffset"), offset);
    data.insert(QStringLiteral("quantity"), requestedQuantity);
    data.insert(QStringLiteral("requestPdu"), pdu);
    data.insert(QStringLiteral("responsePdu"), responsePdu);
    data.insert(QStringLiteral("responseRows"), rows);
    data.insert(QStringLiteral("subtitle"), tr("FC%1 · 逻辑地址 %2 · %3 个")
        .arg(functionCode, address).arg(requestedQuantity));
    m_requests[m_selectedRequestIndex] = data;
    updateTransaction(true);
    m_statusText = tr("模拟请求参数已保存");
    emit requestsChanged();
    emit selectionChanged();
    emit stateChanged();
}

void ModbusTcpPrototypeController::updateTransaction(bool hasResponse)
{
    const QVariantMap data = selectedRequest();
    if (data.isEmpty()) {
        m_transactionDetail.clear();
        emit transactionChanged();
        return;
    }
    const QByteArray tx = mbapFrame(m_transactionId, m_unitId,
        data.value(QStringLiteral("requestPdu")).toByteArray());
    const QByteArray rx = hasResponse ? mbapFrame(m_transactionId, m_unitId,
        data.value(QStringLiteral("responsePdu")).toByteArray()) : QByteArray{};
    const quint16 txLength = quint16(1 + data.value(QStringLiteral("requestPdu")).toByteArray().size());
    const quint16 rxLength = quint16(1 + data.value(QStringLiteral("responsePdu")).toByteArray().size());
    m_transactionDetail = {
        {QStringLiteral("transactionId"), QStringLiteral("0x%1（%2）")
            .arg(QString::number(m_transactionId, 16).toUpper().rightJustified(4, QLatin1Char('0')))
            .arg(m_transactionId)},
        {QStringLiteral("protocolId"), QStringLiteral("0x0000")},
        {QStringLiteral("length"), hasResponse
            ? tr("TX 0x%1 · RX 0x%2")
                .arg(QString::number(txLength, 16).toUpper().rightJustified(4, QLatin1Char('0')),
                     QString::number(rxLength, 16).toUpper().rightJustified(4, QLatin1Char('0')))
            : tr("TX 0x%1").arg(
                QString::number(txLength, 16).toUpper().rightJustified(4, QLatin1Char('0')))},
        {QStringLiteral("unitId"), QString::number(m_unitId)},
        {QStringLiteral("function"), QStringLiteral("0x%1（%2）")
            .arg(data.value(QStringLiteral("functionCode")).toString(),
                 data.value(QStringLiteral("functionLabel")).toString())},
        {QStringLiteral("logicalAddress"), data.value(QStringLiteral("startAddress"))},
        {QStringLiteral("pduOffset"), QStringLiteral("0x%1（%2）")
            .arg(QString::number(data.value(QStringLiteral("pduOffset")).toInt(), 16)
                     .toUpper().rightJustified(4, QLatin1Char('0')))
            .arg(data.value(QStringLiteral("pduOffset")).toInt())},
        {QStringLiteral("elapsed"), hasResponse ? QStringLiteral("18 ms") : QStringLiteral("—")},
        {QStringLiteral("txHex"), spacedHex(tx)},
        {QStringLiteral("rxHex"), spacedHex(rx)},
        {QStringLiteral("txBytes"), tx.size()},
        {QStringLiteral("rxBytes"), rx.size()},
        {QStringLiteral("exceptionText"), QString()}
    };
    emit transactionChanged();
}

void ModbusTcpPrototypeController::appendConnectionEvent(const QString &summary,
                                                         const QString &severity)
{
    CommunicationEventRecord event;
    event.observedAtUtc = mockTimestamp(m_mockTimeOffsetMs += 1);
    event.protocol = QStringLiteral("Modbus TCP");
    event.channelId = QStringLiteral("%1:%2").arg(m_host).arg(m_port);
    event.sessionId = QStringLiteral("modbus-tcp-prototype");
    event.localEndpoint = tr("本机 / TCP 客户端 / 模拟");
    event.remoteEndpoint = event.channelId;
    event.severity = severity;
    event.categoryKey = QStringLiteral("connection");
    event.categoryLabel = tr("连接");
    event.summary = summary;
    m_log.enqueueEvent(std::move(event));
}

void ModbusTcpPrototypeController::appendExchange(const QVariantMap &requestData)
{
    const QString correlation = QStringLiteral("tcp-%1").arg(m_exchangeSequence++);
    const QString channel = QStringLiteral("%1:%2").arg(m_host).arg(m_port);
    const QString functionCode = requestData.value(QStringLiteral("functionCode")).toString();
    const QString functionName = requestData.value(QStringLiteral("functionLabel")).toString();
    const QString address = requestData.value(QStringLiteral("startAddress")).toString();
    const int quantity = requestData.value(QStringLiteral("quantity")).toInt();

    const auto addEvent = [&](const QString &summary, const QString &category,
                              const QString &label, qint64 offsetMs) {
        CommunicationEventRecord event;
        event.observedAtUtc = mockTimestamp(m_mockTimeOffsetMs += offsetMs);
        event.protocol = QStringLiteral("Modbus TCP");
        event.channelId = channel;
        event.sessionId = QStringLiteral("modbus-tcp-prototype");
        event.localEndpoint = tr("本机 / TCP 客户端 / 模拟");
        event.remoteEndpoint = channel;
        event.severity = QStringLiteral("info");
        event.categoryKey = category;
        event.categoryLabel = label;
        event.summary = summary;
        event.correlationId = correlation;
        m_log.enqueueEvent(std::move(event));
    };
    const auto addFrame = [&](const QByteArray &bytes, const QString &direction,
                              const QString &summary) {
        ProtocolFrameRecord frame;
        frame.observedAtUtc = mockTimestamp(m_mockTimeOffsetMs);
        frame.protocol = QStringLiteral("Modbus TCP");
        frame.channelId = channel;
        frame.sessionId = QStringLiteral("modbus-tcp-prototype");
        frame.localEndpoint = tr("本机 / TCP 客户端 / 模拟");
        frame.remoteEndpoint = channel;
        frame.direction = direction;
        frame.layerKey = QStringLiteral("mbap-pdu");
        frame.layerLabel = QStringLiteral("MBAP/PDU");
        frame.functionKey = functionCode;
        frame.functionLabel = functionName;
        frame.summary = summary;
        frame.rawBytes = bytes;
        frame.originalByteCount = bytes.size();
        frame.correlationId = correlation;
        frame.parseState = QStringLiteral("parsed");
        m_log.enqueueFrame(std::move(frame));
    };

    const QByteArray tx = mbapFrame(m_transactionId, m_unitId,
        requestData.value(QStringLiteral("requestPdu")).toByteArray());
    const QByteArray rx = mbapFrame(m_transactionId, m_unitId,
        requestData.value(QStringLiteral("responsePdu")).toByteArray());
    addEvent(tr("发送模拟请求：单元 %1，功能码 %2，逻辑地址 %3，数量 %4")
                 .arg(m_unitId).arg(functionCode, address).arg(quantity),
             QStringLiteral("request"), tr("请求"), 1);
    addFrame(tx, QStringLiteral("TX"),
             tr("%1（逻辑地址 %2，PDU 偏移 %3）")
                 .arg(functionName, address)
                 .arg(requestData.value(QStringLiteral("pduOffset")).toInt()));
    addEvent(tr("收到模拟响应：%1 项").arg(responseRows().size()),
             QStringLiteral("response"), tr("响应"), 18);
    addFrame(rx, QStringLiteral("RX"),
             tr("模拟响应 %1 项 · MBAP/PDU 正常").arg(responseRows().size()));
    ++m_transactionId;
}

int ModbusTcpPrototypeController::protocolOffset(const QString &functionCode, int logicalAddress)
{
    if (functionCode == QStringLiteral("03") || functionCode == QStringLiteral("06")
        || functionCode == QStringLiteral("10"))
        return logicalAddress >= 40001 ? logicalAddress - 40001 : logicalAddress;
    if (functionCode == QStringLiteral("04"))
        return logicalAddress >= 30001 ? logicalAddress - 30001 : logicalAddress;
    if (functionCode == QStringLiteral("01") || functionCode == QStringLiteral("05"))
        return logicalAddress >= 1 ? logicalAddress - 1 : logicalAddress;
    return -1;
}
