#include "modbusrtuprototypecontroller.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QRegularExpression>

namespace {

using PowerComm::Modbus::FunctionCode;
using PowerComm::Modbus::RtuCodec;
using PowerComm::Modbus::RtuRequest;

bool functionFromText(const QString &text, FunctionCode *function)
{
    const QString normalized = text.trimmed();
    if (normalized == QStringLiteral("03"))
        *function = FunctionCode::ReadHoldingRegisters;
    else if (normalized == QStringLiteral("04"))
        *function = FunctionCode::ReadInputRegisters;
    else if (normalized == QStringLiteral("06"))
        *function = FunctionCode::WriteSingleRegister;
    else if (normalized == QStringLiteral("10"))
        *function = FunctionCode::WriteMultipleRegisters;
    else
        return false;
    return true;
}

bool isReadFunction(const QString &functionCode)
{
    return functionCode == QStringLiteral("03")
        || functionCode == QStringLiteral("04");
}

QString functionLabel(const QString &functionCode)
{
    if (functionCode == QStringLiteral("03"))
        return QCoreApplication::translate("ModbusRtuPrototypeController",
                                           "03 读保持寄存器");
    if (functionCode == QStringLiteral("04"))
        return QCoreApplication::translate("ModbusRtuPrototypeController",
                                           "04 读输入寄存器");
    if (functionCode == QStringLiteral("06"))
        return QCoreApplication::translate("ModbusRtuPrototypeController",
                                           "06 写单个寄存器");
    return QCoreApplication::translate("ModbusRtuPrototypeController",
                                       "10 写多个寄存器");
}

bool wireAddress(const QString &text, const QString &functionCode,
                 quint16 *address)
{
    bool ok = false;
    const uint value = text.trimmed().toUInt(&ok, 10);
    if (!ok)
        return false;
    uint normalized = value;
    if (functionCode == QStringLiteral("04")
        && value >= 30001 && value <= 95536) {
        normalized = value - 30001;
    } else if (functionCode != QStringLiteral("04")
               && value >= 40001 && value <= 105536) {
        normalized = value - 40001;
    }
    if (normalized > 0xffff)
        return false;
    *address = static_cast<quint16>(normalized);
    return true;
}

bool registerValue(const QString &text, quint16 *value)
{
    const QString normalized = text.trimmed();
    bool ok = false;
    const uint parsed = normalized.startsWith(QStringLiteral("0x"),
                                               Qt::CaseInsensitive)
        ? normalized.mid(2).toUInt(&ok, 16)
        : normalized.toUInt(&ok, 10);
    if (!ok || parsed > 0xffff)
        return false;
    *value = static_cast<quint16>(parsed);
    return true;
}

QVariantMap schemaRow(const QString &name, const QString &unit, double scale,
                      const QString &dataType = QStringLiteral("UInt16"))
{
    return {
        {QStringLiteral("name"), name},
        {QStringLiteral("unit"), unit},
        {QStringLiteral("scale"), scale},
        {QStringLiteral("dataType"), dataType}
    };
}

QString engineeringValue(quint16 rawValue, double scale)
{
    if (qFuzzyCompare(scale, 1.0))
        return QString::number(rawValue);
    int decimals = 1;
    if (scale <= 0.001)
        decimals = 3;
    else if (scale <= 0.01)
        decimals = 2;
    return QString::number(rawValue * scale, 'f', decimals);
}

QVariantMap responseRow(const QString &address, const QVariantMap &schema,
                        quint16 rawValue, const QByteArray &rawBytes,
                        const QString &status)
{
    const double scale = schema.value(QStringLiteral("scale"), 1.0).toDouble();
    return {
        {QStringLiteral("address"), address},
        {QStringLiteral("name"), schema.value(QStringLiteral("name")).toString()},
        {QStringLiteral("rawValue"), QString::number(rawValue)},
        {QStringLiteral("parsedValue"), engineeringValue(rawValue, scale)},
        {QStringLiteral("unit"), schema.value(QStringLiteral("unit"),
                                              QStringLiteral("—")).toString()},
        {QStringLiteral("scale"), scale},
        {QStringLiteral("dataType"), schema.value(QStringLiteral("dataType"),
                                                  QStringLiteral("UInt16")).toString()},
        {QStringLiteral("rawBytes"), rawBytes.toHex(' ').toUpper()},
        {QStringLiteral("status"), status}
    };
}

QVariantMap requestTemplate(const QString &name, const QString &functionCode,
                            const QString &startAddress, int quantity,
                            const QString &writeValues,
                            const QVariantList &schemas)
{
    RtuRequest request;
    functionFromText(functionCode, &request.function);
    wireAddress(startAddress, functionCode, &request.startAddress);
    request.quantity = static_cast<quint16>(quantity);
    const QStringList parts = writeValues.split(
        QRegularExpression(QStringLiteral("[,;\\s]+")), Qt::SkipEmptyParts);
    for (const QString &part : parts) {
        quint16 value = 0;
        if (registerValue(part, &value))
            request.values.append(value);
    }
    const auto encoded = RtuCodec::encodeRequest(request);
    return {
        {QStringLiteral("name"), name},
        {QStringLiteral("slave"), 1},
        {QStringLiteral("functionCode"), functionCode},
        {QStringLiteral("functionLabel"), functionLabel(functionCode)},
        {QStringLiteral("startAddress"), startAddress},
        {QStringLiteral("quantity"), quantity},
        {QStringLiteral("writeValues"), writeValues},
        {QStringLiteral("requestBytes"), encoded ? encoded.value() : QByteArray()},
        {QStringLiteral("subtitle"), QCoreApplication::translate(
             "ModbusRtuPrototypeController", "FC%1 · %2 · %3 个")
             .arg(functionCode, startAddress).arg(quantity)},
        {QStringLiteral("schemas"), schemas}
    };
}

} // namespace

ModbusRtuPrototypeController::ModbusRtuPrototypeController(QObject *parent)
    : QObject(parent), m_serial(this)
{
    m_log.setProtocolDisplayName(QStringLiteral("Modbus RTU"));
    m_log.setBufferingLimits(200, 64, 100);
    m_responseTimer.setSingleShot(true);
    m_responseTimer.setInterval(1000);

    connect(&m_serial, &ModbusRtuSerialAdapter::stateChanged, this, [this] {
        const bool open = m_serial.isOpen();
        if (m_connected == open)
            return;
        m_connected = open;
        if (!m_connected) {
            m_responseTimer.stop();
            m_sending = false;
            m_pendingRequest.clear();
            m_streamParser.clear();
        }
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
            this, &ModbusRtuPrototypeController::handleSerialBytes);
    connect(&m_serial, &ModbusRtuSerialAdapter::bytesSent, this,
            [this](const QByteArray &) {
        ++m_sentFrameCount;
        emit transportDataChanged();
    });
    connect(&m_serial, &ModbusRtuSerialAdapter::errorOccurred, this,
            [this](const QString &message) {
        m_statusText = tr("串口错误：%1").arg(message);
        appendConnectionEvent(m_statusText, QStringLiteral("error"));
        emit stateChanged();
    });
    connect(&m_responseTimer, &QTimer::timeout, this, [this] {
        if (!m_sending)
            return;
        m_sending = false;
        m_pendingRequest.clear();
        m_pendingCorrelationId.clear();
        m_streamParser.clear();
        m_statusText = tr("等待从站响应超时");
        appendConnectionEvent(m_statusText, QStringLiteral("warning"));
        emit stateChanged();
    });

    createDefaultRequests();
    m_statusText = m_serial.availablePorts().isEmpty()
        ? tr("未发现串口，请连接设备后刷新")
        : tr("串口未连接");
}

void ModbusRtuPrototypeController::createDefaultRequests()
{
    const QVariantList voltageSchemas = {
        schemaRow(tr("线电压 A"), QStringLiteral("V"), 0.1),
        schemaRow(tr("线电压 B"), QStringLiteral("V"), 0.1),
        schemaRow(tr("线电压 C"), QStringLiteral("V"), 0.1),
        schemaRow(tr("相电压 A"), QStringLiteral("V"), 0.1),
        schemaRow(tr("相电压 B"), QStringLiteral("V"), 0.1),
        schemaRow(tr("相电压 C"), QStringLiteral("V"), 0.1),
        schemaRow(tr("频率"), QStringLiteral("Hz"), 0.1),
        schemaRow(tr("功率因数"), QStringLiteral("—"), 0.001)
    };
    const QVariantList frequencySchemas = {
        schemaRow(tr("频率"), QStringLiteral("Hz"), 0.01),
        schemaRow(tr("功率因数"), QStringLiteral("—"), 0.001),
        schemaRow(tr("有功功率"), QStringLiteral("kW"), 0.1),
        schemaRow(tr("无功功率"), QStringLiteral("kvar"), 0.1)
    };
    const QVariantList controlSchemas = {
        schemaRow(tr("控制输出"), QStringLiteral("—"), 1.0)
    };
    const QVariantList customSchemas = {
        schemaRow(tr("运行状态字"), QStringLiteral("—"), 1.0)
    };

    m_requests = {
        requestTemplate(tr("读取三相电压"), QStringLiteral("03"),
                        QStringLiteral("40001"), 8, QString(),
                        voltageSchemas),
        requestTemplate(tr("读取频率与功率因数"), QStringLiteral("03"),
                        QStringLiteral("40009"), 4, QString(),
                        frequencySchemas),
        requestTemplate(tr("写入控制字"), QStringLiteral("06"),
                        QStringLiteral("40001"), 1, QStringLiteral("1"),
                        controlSchemas),
        requestTemplate(tr("自定义请求"), QStringLiteral("10"),
                        QStringLiteral("40100"), 4,
                        QStringLiteral("0, 0, 0, 0"), customSchemas)
    };
}

QVariantMap ModbusRtuPrototypeController::selectedRequest() const
{
    return m_selectedRequestIndex >= 0 && m_selectedRequestIndex < m_requests.size()
        ? m_requests.at(m_selectedRequestIndex).toMap() : QVariantMap{};
}

QString ModbusRtuPrototypeController::pollingRequestName() const
{
    return m_pollingRequest.value(QStringLiteral("name")).toString();
}

void ModbusRtuPrototypeController::selectRequestByName(const QString &name)
{
    if (m_sending) {
        m_statusText = tr("等待响应期间不能切换请求");
        emit stateChanged();
        return;
    }
    for (int index = 0; index < m_requests.size(); ++index) {
        if (m_requests.at(index).toMap().value(QStringLiteral("name")).toString() != name)
            continue;
        if (m_selectedRequestIndex == index)
            return;
        m_selectedRequestIndex = index;
        m_responseRows.clear();
        m_lastReceivedHex.clear();
        m_statusText = m_connected ? tr("请求已切换，尚未读取")
                                   : tr("串口未连接，尚未读取");
        emit selectionChanged();
        emit responseChanged();
        emit transportDataChanged();
        emit stateChanged();
        return;
    }
}

void ModbusRtuPrototypeController::toggleConnection()
{
    if (m_serial.isOpen()) {
        const QString port = m_serial.portName();
        m_serial.closePort();
        m_sending = false;
        m_statusText = tr("串口已断开");
        appendConnectionEvent(tr("串口 %1 已断开").arg(port),
                              QStringLiteral("warning"));
        emit stateChanged();
        return;
    }

    if (m_serial.availablePorts().isEmpty()) {
        m_statusText = tr("未发现可用串口，请连接设备后刷新");
        appendConnectionEvent(m_statusText, QStringLiteral("warning"));
        emit stateChanged();
        return;
    }
    if (m_serial.openPort()) {
        m_connected = true;
        m_streamParser.clear();
        m_statusText = tr("串口已连接，可发送请求");
        appendConnectionEvent(tr("串口 %1 已连接").arg(m_serial.portName()));
    } else {
        m_connected = false;
    }
    emit stateChanged();
}

bool ModbusRtuPrototypeController::buildRequest(
    const QVariantMap &requestData, RtuRequest *request,
    QByteArray *encoded, QString *errorText) const
{
    bool slaveOk = false;
    const uint slave = requestData.value(QStringLiteral("slave")).toUInt(&slaveOk);
    if (!slaveOk || slave < 1 || slave > 247) {
        *errorText = tr("从站地址必须为 1..247");
        return false;
    }

    FunctionCode function;
    const QString functionCode =
        requestData.value(QStringLiteral("functionCode")).toString();
    if (!functionFromText(functionCode, &function)) {
        *errorText = tr("仅支持功能码 03、04、06 和 10");
        return false;
    }

    quint16 startAddress = 0;
    if (!wireAddress(requestData.value(QStringLiteral("startAddress")).toString(),
                     functionCode, &startAddress)) {
        *errorText = tr("起始地址无效，可输入 0..65535 或 40001 起的寄存器地址");
        return false;
    }

    const int quantity = requestData.value(QStringLiteral("quantity")).toInt();
    request->slaveAddress = static_cast<quint8>(slave);
    request->function = function;
    request->startAddress = startAddress;
    request->quantity = quantity > 0 ? static_cast<quint16>(quantity) : 0;

    if (!isReadFunction(functionCode)) {
        const QStringList values = requestData.value(QStringLiteral("writeValues"))
            .toString().split(QRegularExpression(QStringLiteral("[,;\\s]+")),
                              Qt::SkipEmptyParts);
        for (const QString &text : values) {
            quint16 value = 0;
            if (!registerValue(text, &value)) {
                *errorText = tr("写入值“%1”无效，允许 0..65535 或 0x 十六进制").arg(text);
                return false;
            }
            request->values.append(value);
        }
    }

    const auto result = RtuCodec::encodeRequest(*request);
    if (!result) {
        *errorText = result.error().message;
        return false;
    }
    *encoded = result.value();
    return true;
}

QString ModbusRtuPrototypeController::requestPreviewHex(
    int slave, const QString &functionCode, const QString &startAddress,
    int quantity, const QString &valuesText) const
{
    QVariantMap data = {
        {QStringLiteral("slave"), slave},
        {QStringLiteral("functionCode"), functionCode},
        {QStringLiteral("startAddress"), startAddress},
        {QStringLiteral("quantity"), quantity},
        {QStringLiteral("writeValues"), valuesText}
    };
    RtuRequest request;
    QByteArray bytes;
    QString error;
    return buildRequest(data, &request, &bytes, &error)
        ? bytes.toHex().toUpper() : QString();
}

bool ModbusRtuPrototypeController::updateSelectedRequest(
    int slave, const QString &functionCode, const QString &startAddress,
    int quantity, const QString &valuesText)
{
    if (m_sending) {
        m_statusText = tr("等待响应期间不能修改请求");
        emit stateChanged();
        return false;
    }
    if (m_selectedRequestIndex < 0 || m_selectedRequestIndex >= m_requests.size())
        return false;

    QVariantMap data = selectedRequest();
    const QString previousFunction = data.value(QStringLiteral("functionCode")).toString();
    data.insert(QStringLiteral("slave"), slave);
    data.insert(QStringLiteral("functionCode"), functionCode);
    data.insert(QStringLiteral("functionLabel"), functionLabel(functionCode));
    data.insert(QStringLiteral("startAddress"), startAddress.trimmed());
    data.insert(QStringLiteral("quantity"), quantity);
    data.insert(QStringLiteral("writeValues"), valuesText.trimmed());
    if (previousFunction != functionCode) {
        data.insert(QStringLiteral("schemas"), QVariantList{
            schemaRow(tr("寄存器"), QStringLiteral("—"), 1.0)});
    }

    RtuRequest request;
    QByteArray bytes;
    QString error;
    if (!buildRequest(data, &request, &bytes, &error)) {
        m_statusText = error;
        appendConnectionEvent(error, QStringLiteral("warning"));
        emit stateChanged();
        return false;
    }
    data.insert(QStringLiteral("requestBytes"), bytes);
    data.insert(QStringLiteral("subtitle"), tr("FC%1 · %2 · %3 个")
                .arg(functionCode, startAddress.trimmed()).arg(quantity));
    m_requests[m_selectedRequestIndex] = data;

    if (m_pollingRequest.value(QStringLiteral("name")).toString()
        == data.value(QStringLiteral("name")).toString()) {
        m_pollingRequest.clear();
        emit pollingChanged();
    }
    m_responseRows.clear();
    m_lastReceivedHex.clear();
    m_statusText = tr("请求参数已更新，帧长 %1 字节").arg(bytes.size());
    emit requestsChanged();
    emit selectionChanged();
    emit responseChanged();
    emit transportDataChanged();
    emit stateChanged();
    return true;
}

void ModbusRtuPrototypeController::sendRequest()
{
    sendRequestData(selectedRequest());
}

void ModbusRtuPrototypeController::sendPollingRequest()
{
    if (m_pollingRequest.isEmpty() || m_sending || !m_connected)
        return;
    if (!isReadFunction(m_pollingRequest.value(QStringLiteral("functionCode")).toString())) {
        m_pollingRequest.clear();
        m_statusText = tr("写操作不能自动轮询，轮询已停止");
        emit pollingChanged();
        emit stateChanged();
        return;
    }
    sendRequestData(m_pollingRequest);
}

bool ModbusRtuPrototypeController::addSelectedRequestToPolling()
{
    const QVariantMap data = selectedRequest();
    if (!isReadFunction(data.value(QStringLiteral("functionCode")).toString())) {
        m_statusText = tr("为防止重复写入，仅 03/04 读取请求可加入轮询");
        appendConnectionEvent(m_statusText, QStringLiteral("warning"));
        emit stateChanged();
        return false;
    }
    m_pollingRequest = data;
    m_statusText = tr("已将“%1”加入轮询，需手动开启自动轮询")
        .arg(pollingRequestName());
    emit pollingChanged();
    emit stateChanged();
    return true;
}

void ModbusRtuPrototypeController::sendRequestData(const QVariantMap &requestData)
{
    if (!m_connected) {
        m_statusText = tr("请先连接串口");
        appendConnectionEvent(m_statusText, QStringLiteral("warning"));
        emit stateChanged();
        return;
    }
    if (m_sending || requestData.isEmpty())
        return;

    RtuRequest request;
    QByteArray bytes;
    QString error;
    if (!buildRequest(requestData, &request, &bytes, &error)) {
        m_statusText = error;
        appendConnectionEvent(error, QStringLiteral("error"));
        emit stateChanged();
        return;
    }

    m_streamParser.clear();
    if (!m_serial.writeBytes(bytes)) {
        m_statusText = tr("串口写入失败");
        emit stateChanged();
        return;
    }
    m_pendingRequest = requestData;
    m_remoteEndpoint = tr("从站 %1")
        .arg(requestData.value(QStringLiteral("slave")).toInt());
    m_pendingCorrelationId = QStringLiteral("rtu-%1").arg(m_exchangeSequence++);
    m_sending = true;
    m_statusText = tr("正在等待从站响应…");
    appendRequestLog(requestData, bytes, m_pendingCorrelationId);
    m_responseTimer.start();
    emit stateChanged();
}

void ModbusRtuPrototypeController::handleSerialBytes(const QByteArray &bytes)
{
    if (bytes.isEmpty())
        return;
    const auto frames = m_streamParser.appendData(bytes);
    const auto rejectedFrames = m_streamParser.takeRejectedFrames();

    // The stream parser resynchronizes byte by byte, so one damaged wire frame
    // can yield several overlapping rejected candidates. A recovered valid
    // frame is the response; otherwise report the original rejected candidate
    // once instead of counting every resynchronization attempt as a frame.
    if (!frames.isEmpty()) {
        for (const QByteArray &frame : frames)
            handleResponseFrame(frame);
    } else if (!rejectedFrames.isEmpty()) {
        handleResponseFrame(rejectedFrames.first());
    }
}

void ModbusRtuPrototypeController::handleResponseFrame(const QByteArray &frameBytes)
{
    ++m_receivedFrameCount;
    m_lastReceivedHex = frameBytes.toHex(' ').toUpper();
    emit transportDataChanged();

    if (m_pendingRequest.isEmpty()) {
        m_statusText = tr("收到无对应请求的完整 RTU 帧");
        appendResponseLog(frameBytes, m_statusText, QStringLiteral("notParsed"),
                          QStringLiteral("warning"), QString());
        emit stateChanged();
        return;
    }

    RtuRequest request;
    QByteArray encoded;
    QString error;
    if (!buildRequest(m_pendingRequest, &request, &encoded, &error)) {
        m_statusText = error;
        appendResponseLog(frameBytes, error, QStringLiteral("error"),
                          QStringLiteral("error"), m_pendingCorrelationId);
        emit stateChanged();
        return;
    }

    m_responseTimer.stop();
    m_sending = false;
    const auto decoded = RtuCodec::decodeResponse(frameBytes, request);
    if (!decoded) {
        m_responseRows.clear();
        m_statusText = decoded.error().message;
        appendResponseLog(frameBytes, m_statusText, QStringLiteral("error"),
                          QStringLiteral("error"), m_pendingCorrelationId);
        emit responseChanged();
    } else if (decoded.value().exception) {
        m_responseRows.clear();
        m_statusText = tr("从站返回异常码 0x%1")
            .arg(decoded.value().exceptionCode, 2, 16, QLatin1Char('0')).toUpper();
        appendResponseLog(frameBytes, m_statusText, QStringLiteral("parsed"),
                          QStringLiteral("warning"), m_pendingCorrelationId);
        emit responseChanged();
    } else {
        applyDecodedResponse(decoded.value());
        appendResponseLog(frameBytes,
                          tr("响应 %1 项 · CRC 正确").arg(m_responseRows.size()),
                          QStringLiteral("parsed"), QStringLiteral("info"),
                          m_pendingCorrelationId);
    }
    m_pendingRequest.clear();
    m_pendingCorrelationId.clear();
    emit stateChanged();
}

void ModbusRtuPrototypeController::applyDecodedResponse(
    const PowerComm::Modbus::RtuResponse &response)
{
    const QVariantList schemas =
        m_pendingRequest.value(QStringLiteral("schemas")).toList();
    const QString startText =
        m_pendingRequest.value(QStringLiteral("startAddress")).toString();
    bool displayOk = false;
    const uint displayStart = startText.toUInt(&displayOk);
    QVariantList rows;

    for (int index = 0; index < response.values.size(); ++index) {
        const QVariantMap schema = index < schemas.size()
            ? schemas.at(index).toMap()
            : schemaRow(tr("寄存器 %1").arg(index + 1), QStringLiteral("—"), 1.0);
        const quint16 value = response.values.at(index);
        QByteArray rawBytes;
        rawBytes.append(static_cast<char>(value >> 8));
        rawBytes.append(static_cast<char>(value & 0xff));
        rows.append(responseRow(displayOk ? QString::number(displayStart + index)
                                          : QString::number(response.startAddress + index),
                                schema, value, rawBytes,
                                response.function == FunctionCode::WriteSingleRegister
                                    ? tr("写入确认") : tr("正常")));
    }

    if (response.function == FunctionCode::WriteMultipleRegisters) {
        const QVariantMap schema = schemaRow(tr("写入寄存器数量"), tr("个"), 1.0);
        QByteArray rawBytes;
        rawBytes.append(static_cast<char>(response.quantity >> 8));
        rawBytes.append(static_cast<char>(response.quantity & 0xff));
        rows.append(responseRow(displayOk ? QString::number(displayStart)
                                          : QString::number(response.startAddress),
                                schema, response.quantity, rawBytes,
                                tr("写入确认")));
    }

    m_responseRows = rows;
    m_statusText = tr("响应 %1 项 · CRC 正确").arg(rows.size());
    emit responseChanged();
}

void ModbusRtuPrototypeController::refreshPorts()
{
    m_serial.refreshPorts();
    if (!m_connected) {
        m_statusText = m_serial.availablePorts().isEmpty()
            ? tr("未发现串口，请连接设备后刷新")
            : tr("已发现 %1 个串口，请选择后连接").arg(m_serial.availablePorts().size());
        emit stateChanged();
    }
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

void ModbusRtuPrototypeController::loadBuiltInTemplates()
{
    if (m_sending) {
        m_statusText = tr("等待响应期间不能载入模板");
        emit stateChanged();
        return;
    }
    createDefaultRequests();
    m_selectedRequestIndex = 0;
    m_responseRows.clear();
    m_pollingRequest.clear();
    m_lastReceivedHex.clear();
    m_statusText = tr("已载入 4 个内置请求模板");
    emit requestsChanged();
    emit selectionChanged();
    emit responseChanged();
    emit pollingChanged();
    emit transportDataChanged();
    emit stateChanged();
}

void ModbusRtuPrototypeController::addRequest()
{
    if (m_sending) {
        m_statusText = tr("等待响应期间不能新建请求");
        emit stateChanged();
        return;
    }
    const QString name = tr("新建请求 %1").arg(m_newRequestSequence++);
    m_requests.append(requestTemplate(name, QStringLiteral("03"),
                                      QStringLiteral("40001"), 1,
                                      QString(), {}));
    m_selectedRequestIndex = m_requests.size() - 1;
    m_responseRows.clear();
    m_lastReceivedHex.clear();
    m_statusText = tr("已创建请求，可编辑参数后发送");
    emit requestsChanged();
    emit selectionChanged();
    emit responseChanged();
    emit transportDataChanged();
    emit stateChanged();
}

void ModbusRtuPrototypeController::deleteSelectedRequest()
{
    if (m_sending) {
        m_statusText = tr("等待响应期间不能删除请求");
        emit stateChanged();
        return;
    }
    if (m_requests.size() <= 1)
        return;
    const QString deletedName = selectedRequest().value(QStringLiteral("name")).toString();
    m_requests.removeAt(m_selectedRequestIndex);
    m_selectedRequestIndex = qMin(m_selectedRequestIndex, m_requests.size() - 1);
    m_responseRows.clear();
    if (pollingRequestName() == deletedName) {
        m_pollingRequest.clear();
        emit pollingChanged();
    }
    m_lastReceivedHex.clear();
    m_statusText = tr("已删除请求");
    emit requestsChanged();
    emit selectionChanged();
    emit responseChanged();
    emit transportDataChanged();
    emit stateChanged();
}

void ModbusRtuPrototypeController::appendConnectionEvent(
    const QString &summary, const QString &severity)
{
    CommunicationEventRecord event;
    event.observedAtUtc = QDateTime::currentDateTimeUtc();
    event.protocol = m_protocolDisplayName;
    event.channelId = m_channelId;
    event.sessionId = QStringLiteral("modbus-rtu-live");
    event.localEndpoint = m_localEndpoint;
    event.remoteEndpoint = m_remoteEndpoint;
    event.severity = severity;
    event.categoryKey = QStringLiteral("connection");
    event.categoryLabel = tr("串口");
    event.summary = summary;
    m_log.enqueueEvent(std::move(event));
}

void ModbusRtuPrototypeController::appendRequestLog(
    const QVariantMap &requestData, const QByteArray &bytes,
    const QString &correlationId)
{
    const QString functionCode =
        requestData.value(QStringLiteral("functionCode")).toString();
    const QString label =
        requestData.value(QStringLiteral("functionLabel")).toString();
    const QString address =
        requestData.value(QStringLiteral("startAddress")).toString();
    const int quantity = requestData.value(QStringLiteral("quantity")).toInt();

    CommunicationEventRecord event;
    event.observedAtUtc = QDateTime::currentDateTimeUtc();
    event.protocol = m_protocolDisplayName;
    event.channelId = m_channelId;
    event.sessionId = QStringLiteral("modbus-rtu-live");
    event.localEndpoint = m_localEndpoint;
    event.remoteEndpoint = tr("从站 %1")
        .arg(requestData.value(QStringLiteral("slave")).toInt());
    event.severity = QStringLiteral("info");
    event.categoryKey = QStringLiteral("request");
    event.categoryLabel = tr("请求");
    event.summary = tr("发送请求：从站 %1，功能码 %2，地址 %3，数量 %4")
        .arg(requestData.value(QStringLiteral("slave")).toInt())
        .arg(functionCode, address).arg(quantity);
    event.correlationId = correlationId;
    m_log.enqueueEvent(std::move(event));

    ProtocolFrameRecord frame;
    frame.observedAtUtc = QDateTime::currentDateTimeUtc();
    frame.protocol = m_protocolDisplayName;
    frame.channelId = m_channelId;
    frame.sessionId = QStringLiteral("modbus-rtu-live");
    frame.localEndpoint = m_localEndpoint;
    frame.remoteEndpoint = tr("从站 %1")
        .arg(requestData.value(QStringLiteral("slave")).toInt());
    frame.direction = QStringLiteral("TX");
    frame.layerKey = QStringLiteral("rtu");
    frame.layerLabel = QStringLiteral("RTU");
    frame.functionKey = functionCode;
    frame.functionLabel = label;
    frame.summary = tr("%1（%2，%3 个）").arg(label, address).arg(quantity);
    frame.rawBytes = bytes;
    frame.originalByteCount = bytes.size();
    frame.correlationId = correlationId;
    frame.parseState = QStringLiteral("parsed");
    m_log.enqueueFrame(std::move(frame));
}

void ModbusRtuPrototypeController::appendResponseLog(
    const QByteArray &bytes, const QString &summary, const QString &parseState,
    const QString &severity, const QString &correlationId)
{
    const QString functionCode =
        m_pendingRequest.value(QStringLiteral("functionCode")).toString();
    ProtocolFrameRecord frame;
    frame.observedAtUtc = QDateTime::currentDateTimeUtc();
    frame.protocol = m_protocolDisplayName;
    frame.channelId = m_channelId;
    frame.sessionId = QStringLiteral("modbus-rtu-live");
    frame.localEndpoint = m_localEndpoint;
    frame.remoteEndpoint = m_remoteEndpoint;
    frame.direction = QStringLiteral("RX");
    frame.layerKey = QStringLiteral("rtu");
    frame.layerLabel = QStringLiteral("RTU");
    frame.functionKey = functionCode;
    frame.functionLabel =
        m_pendingRequest.value(QStringLiteral("functionLabel")).toString();
    frame.summary = summary;
    frame.rawBytes = bytes;
    frame.originalByteCount = bytes.size();
    frame.correlationId = correlationId;
    frame.parseState = parseState;
    if (parseState == QStringLiteral("error"))
        frame.parseError = summary;
    m_log.enqueueFrame(std::move(frame));

    CommunicationEventRecord event;
    event.observedAtUtc = QDateTime::currentDateTimeUtc();
    event.protocol = m_protocolDisplayName;
    event.channelId = m_channelId;
    event.sessionId = QStringLiteral("modbus-rtu-live");
    event.localEndpoint = m_localEndpoint;
    event.remoteEndpoint = m_remoteEndpoint;
    event.severity = severity;
    event.categoryKey = QStringLiteral("response");
    event.categoryLabel = tr("响应");
    event.summary = summary;
    event.correlationId = correlationId;
    m_log.enqueueEvent(std::move(event));
}
