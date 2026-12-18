#include "modbustcpcontroller.h"

#include "modbussettings.h"
#include "modbuspresentation.h"
#include "settingsservice.h"

#include <powercomm/modbus/modbustcpclient.h>

#include <QCoreApplication>
#include <QDateTime>
#include <QRegularExpression>
#include <QUuid>

#include <cmath>
#include <utility>

namespace {

using PowerComm::Modbus::FunctionCode;
using PowerComm::Modbus::TcpCodec;
using PowerComm::Modbus::TcpRequest;
using PowerComm::Modbus::TcpResponse;

constexpr auto controllerContext = "ModbusTcpController";

QString translate(const char *text)
{
    return QCoreApplication::translate(controllerContext, text);
}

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

bool isWriteSingleFunction(const QString &functionCode)
{
    return functionCode == QStringLiteral("06");
}

QString functionLabel(const QString &functionCode)
{
    if (functionCode == QStringLiteral("03"))
        return translate("03 读保持寄存器");
    if (functionCode == QStringLiteral("04"))
        return translate("04 读输入寄存器");
    if (functionCode == QStringLiteral("06"))
        return translate("06 写单个寄存器");
    return translate("10 写多个寄存器");
}

// 逻辑地址统一按 5 位显示，与 40001/30001 现场习惯一致。
QString logicalAddressText(int value)
{
    return QStringLiteral("%1").arg(value, 5, 10, QLatin1Char('0'));
}

bool registerValue(const QString &text, quint16 *value)
{
    const QString normalized = text.trimmed();
    bool ok = false;
    const uint parsed = normalized.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)
        ? normalized.mid(2).toUInt(&ok, 16)
        : normalized.toUInt(&ok, 10);
    if (!ok || parsed > 0xffff)
        return false;
    *value = static_cast<quint16>(parsed);
    return true;
}

bool parseValues(const QString &text, QVector<quint16> *values, QString *errorText)
{
    const QStringList parts = text.split(QRegularExpression(QStringLiteral("[,;\\s]+")),
                                         Qt::SkipEmptyParts);
    for (const QString &part : parts) {
        quint16 value = 0;
        if (!registerValue(part, &value)) {
            if (errorText) {
                *errorText = translate("写入值“%1”无效，允许 0..65535 或 0x 十六进制")
                                 .arg(part);
            }
            return false;
        }
        values->append(value);
    }
    return true;
}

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

QString hexText(const QByteArray &bytes)
{
    return QString::fromLatin1(bytes.toHex(' ').toUpper());
}

quint16 mbapLength(const QByteArray &adu)
{
    if (adu.size() < 6)
        return 0;
    return quint16((quint8(adu.at(4)) << 8) | quint8(adu.at(5)));
}

quint16 mbapTransactionId(const QByteArray &adu)
{
    if (adu.size() < 2)
        return 0;
    return quint16((quint8(adu.at(0)) << 8) | quint8(adu.at(1)));
}

QString hexIdentifier(quint16 value)
{
    return QStringLiteral("0x%1").arg(
        QString::number(value, 16).toUpper().rightJustified(4, QLatin1Char('0')));
}

QVariantMap makeRequest(const QString &name, const QString &functionCode,
                        int logicalAddress, int quantity, const QString &writeValues)
{
    return {
        {QStringLiteral("name"), name},
        {QStringLiteral("functionCode"), functionCode},
        {QStringLiteral("functionLabel"), functionLabel(functionCode)},
        {QStringLiteral("startAddress"), logicalAddressText(logicalAddress)},
        {QStringLiteral("pduOffset"),
         ModbusShared::addressOffset(QString::number(logicalAddress), functionCode, true)},
        {QStringLiteral("reference"), true},
        {QStringLiteral("dataType"), QStringLiteral("Float32")},
        {QStringLiteral("byteOrder"), QStringLiteral("ABCD")},
        {QStringLiteral("scale"), 1.0},
        {QStringLiteral("quantity"), quantity},
        {QStringLiteral("writeValues"), writeValues},
        {QStringLiteral("subtitle"),
         translate("FC%1 · 逻辑地址 %2 · %3 个")
             .arg(functionCode, logicalAddressText(logicalAddress))
             .arg(quantity)}
    };
}

} // namespace

ModbusTcpController::ModbusTcpController(QObject *parent)
    : QObject(parent), m_client(new PowerComm::Modbus::TcpClient(this))
{
    m_log.setProtocolDisplayName(m_protocolDisplayName);
    m_log.setBufferingLimits(200, 64, 100);

    const ModbusShared::TcpConnectionSettings settings =
        ModbusShared::loadTcpConnectionSettings();
    m_host = settings.host;
    m_port = settings.port;
    m_unitId = settings.unitId;

    connect(m_client, &PowerComm::Modbus::TcpClient::stateChanged, this, [this] {
        if (connecting()) {
            m_logSessionId.clear();
            m_statusText = tr("正在连接 %1:%2…").arg(m_host).arg(m_port);
        } else if (connected()) {
            m_logSessionId = QUuid::createUuid().toString(QUuid::WithoutBraces);
        }
        emit stateChanged();
    });
    connect(m_client, &PowerComm::Modbus::TcpClient::connected, this, [this] {
        m_statusText = tr("已连接，可发送请求");
        appendConnectionEvent(tr("已连接 %1:%2").arg(m_host).arg(m_port));
        emit stateChanged();
    });
    connect(m_client, &PowerComm::Modbus::TcpClient::disconnected, this,
            [this](const PowerComm::Error &error) {
        m_sending = false;
        m_pendingRequestId = 0;
        m_pendingRequest.clear();
        m_pendingCorrelationId.clear();
        m_exchangeTimer.invalidate();
        if (error) {
            const QString prefix = error.code == PowerComm::ErrorCode::Timeout
                ? tr("连接超时") : tr("连接已断开");
            m_statusText = QStringLiteral("%1：%2").arg(prefix, error.message);
        } else {
            m_statusText = tr("已断开连接");
        }
        appendConnectionEvent(m_statusText, QStringLiteral("warning"));
        emit stateChanged();
    });
    connect(m_client, &PowerComm::Modbus::TcpClient::errorOccurred, this,
            [this](const PowerComm::Error &error) {
        m_statusText = error.message.isEmpty() ? tr("Modbus TCP 通信错误") : error.message;
        appendConnectionEvent(m_statusText, QStringLiteral("error"));
        emit stateChanged();
    });
    connect(m_client, &PowerComm::Modbus::TcpClient::frameSent, this,
            [this](const QByteArray &frameBytes) { applySentFrame(frameBytes); });
    connect(m_client, &PowerComm::Modbus::TcpClient::frameReceived, this,
            [this](const QByteArray &frameBytes) { m_rxFrame = frameBytes; });
    connect(m_client, &PowerComm::Modbus::TcpClient::requestFinished, this,
            [this](quint64 requestId, const TcpResponse &response,
                   const PowerComm::Error &error) {
        finishExchange(requestId, response, error);
    });

    createDefaultRequests();
    loadRequestTemplates();
    m_statusText = tr("未连接");
    updateTransactionDetail();
}

void ModbusTcpController::createDefaultRequests()
{
    m_requests = {
        makeRequest(tr("读取保持寄存器"), QStringLiteral("03"), 40001, 8, QString()),
        makeRequest(tr("读取输入寄存器"), QStringLiteral("04"), 30001, 4, QString()),
        makeRequest(tr("写入单个寄存器"), QStringLiteral("06"), 40001, 1, QStringLiteral("0")),
        makeRequest(tr("写入多个寄存器"), QStringLiteral("10"), 40100, 4,
                    QStringLiteral("0, 0, 0, 0"))
    };
    m_selectedRequestIndex = 0;
}

bool ModbusTcpController::connected() const
{
    return m_client && m_client->state() == PowerComm::Modbus::TcpClient::State::Connected;
}

bool ModbusTcpController::connecting() const
{
    return m_client && m_client->state() == PowerComm::Modbus::TcpClient::State::Connecting;
}

QVariantMap ModbusTcpController::selectedRequest() const
{
    if (meterTrial())
        return m_meterRequest;
    return m_selectedRequestIndex >= 0 && m_selectedRequestIndex < m_requests.size()
        ? m_requests.at(m_selectedRequestIndex).toMap() : QVariantMap{};
}

void ModbusTcpController::setHost(const QString &host)
{
    if (meterTrial())
        return;
    const QString trimmed = host.trimmed();
    if (trimmed.isEmpty() || trimmed == m_host || connected() || connecting())
        return;
    m_host = trimmed;
    emit configurationChanged();
    updateTransactionDetail();
}

void ModbusTcpController::setPort(int port)
{
    if (meterTrial())
        return;
    if (port < 1 || port > 65535 || port == m_port || connected() || connecting())
        return;
    m_port = port;
    emit configurationChanged();
    updateTransactionDetail();
}

void ModbusTcpController::setUnitId(int unitId)
{
    if (meterTrial())
        return;
    if (unitId < 0 || unitId > 255 || unitId == m_unitId || connected() || connecting())
        return;
    m_unitId = unitId;
    emit configurationChanged();
    updateTransactionDetail();
}

QString ModbusTcpController::channelId() const
{
    return QStringLiteral("%1:%2").arg(m_host).arg(m_port);
}

void ModbusTcpController::selectRequestByName(const QString &name)
{
    if (meterTrial())
        return;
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
        resetExchangeState();
        m_statusText = connected() ? tr("请求已切换，尚未发送") : tr("未连接");
        emit selectionChanged();
        emit stateChanged();
        return;
    }
}

void ModbusTcpController::resetExchangeState()
{
    m_responseRows.clear();
    m_txFrame.clear();
    m_rxFrame.clear();
    m_transactionIdText.clear();
    m_exceptionText.clear();
    m_elapsedMs = -1;
    m_exchangeTimer.invalidate();
    updateTransactionDetail();
    emit responseChanged();
}

bool ModbusTcpController::prepareMeterTrial(int port, int unitId)
{
    if (meterTrial())
        return m_port == port && m_unitId == unitId && !m_sending;
    if (m_client->state() != PowerComm::Modbus::TcpClient::State::Disconnected
        || m_sending || port < 1 || port > 65535 || unitId < 0 || unitId > 255)
        return false;

    // Cancel any pending reconnect to the previous target. Entering the draft creates no connection.
    m_client->disconnectFromHost();
    m_previousHost = m_host;
    m_previousPort = m_port;
    m_previousUnit = m_unitId;
    m_host = QStringLiteral("127.0.0.1");
    m_port = port;
    m_unitId = unitId;
    m_meterRequest = makeRequest(tr("电表电压试读"), QStringLiteral("03"), 40001, 2, {});
    m_meterRequest.insert(QStringLiteral("startAddress"), QStringLiteral("0"));
    m_meterRequest.insert(QStringLiteral("reference"), false);
    m_statusText = tr("已填入临时试读参数，请手动连接后发送");
    resetExchangeState();
    emit configurationChanged();
    emit selectionChanged();
    emit stateChanged();
    return true;
}

bool ModbusTcpController::endMeterTrial()
{
    if (!meterTrial() || m_sending)
        return false;
    // This can only close the local, temporary trial session, never an earlier connection.
    m_client->disconnectFromHost();
    m_host = m_previousHost;
    m_port = m_previousPort;
    m_unitId = m_previousUnit;
    m_meterRequest.clear();
    m_statusText = tr("已退出试读，恢复原请求");
    resetExchangeState();
    emit configurationChanged();
    emit selectionChanged();
    emit stateChanged();
    return true;
}

void ModbusTcpController::toggleConnection()
{
    if (m_client->state() != PowerComm::Modbus::TcpClient::State::Disconnected) {
        m_client->disconnectFromHost();
        return;
    }

    PowerComm::Modbus::TcpClientOptions options;
    options.remoteAddress = m_host;
    options.port = static_cast<quint16>(m_port);
    options.connectTimeoutMs = 3000;
    options.requestTimeoutMs = 3000;
    options.autoReconnect = !meterTrial();
    options.reconnectIntervalMs = 1000;
    options.maximumPendingRequests = 4;

    const PowerComm::Status status = m_client->connectToHost(options);
    if (!status) {
        m_statusText = tr("连接参数无效：%1").arg(status.error().message);
        appendConnectionEvent(m_statusText, QStringLiteral("error"));
        emit stateChanged();
        return;
    }
    m_statusText = tr("正在连接 %1:%2…").arg(m_host).arg(m_port);
    emit stateChanged();
}

bool ModbusTcpController::saveConfiguration()
{
    if (meterTrial())
        return false;
    ModbusShared::TcpConnectionSettings settings;
    settings.host = m_host;
    settings.port = m_port;
    settings.unitId = m_unitId;
    const bool saved = ModbusShared::saveTcpConnectionSettings(settings);
    m_statusText = saved
        ? tr("连接配置已保存：%1:%2，单元 %3").arg(m_host).arg(m_port).arg(m_unitId)
        : tr("连接配置保存失败：%1:%2").arg(m_host).arg(m_port);
    appendConnectionEvent(m_statusText,
                          saved ? QStringLiteral("info") : QStringLiteral("error"));
    emit stateChanged();
    return saved;
}

bool ModbusTcpController::applyConnectionFields(const QString &host, const QString &port,
                                                  const QString &unitId)
{
    if (meterTrial())
        return host == m_host && port == QString::number(m_port) && unitId == QString::number(m_unitId);
    if (m_client->state() != PowerComm::Modbus::TcpClient::State::Disconnected)
        return false;
    bool portOk = false, unitOk = false;
    const int portValue = port.trimmed().toInt(&portOk);
    const int unitValue = unitId.trimmed().toInt(&unitOk);
    const QString address = host.trimmed();
    if (address.isEmpty() || address.contains(QRegularExpression(QStringLiteral("[\\s/]")))
        || !portOk || portValue < 1 || portValue > 65535
        || !unitOk || unitValue < 0 || unitValue > 255) {
        m_statusText = tr("服务器地址、端口或单元标识无效（端口 1–65535，单元 0–255）");
        appendConnectionEvent(m_statusText, QStringLiteral("warning"));
        emit stateChanged();
        return false;
    }
    // Commit all values before notifying QML; otherwise its bindings can reset edits mid-commit.
    m_host = address;
    m_port = portValue;
    m_unitId = unitValue;
    emit configurationChanged();
    resetExchangeState();
    return true;
}

int ModbusTcpController::previewOffset(const QString &functionCode, const QString &address,
                                       bool reference) const
{
    return ModbusShared::addressOffset(address, functionCode, reference);
}

void ModbusTcpController::loadRequestTemplates()
{
    const QVariantList templates = SettingsService::readVersionedGroup(
        QStringLiteral("protocols/modbus/tcprequests"), 1).value(QStringLiteral("requests")).toList();
    if (templates.isEmpty() || templates.size() > 128)
        return;
    for (const QVariant &entry : templates) {
        const QVariantMap data = entry.toMap();
        TcpRequest request;
        QString error;
        if (data.value(QStringLiteral("name")).toString().isEmpty()
            || !buildRequest(data, &request, &error))
            return; // Never expose a partial template collection.
    }
    m_requests = templates;
    m_newRequestSequence = 1;
}

bool ModbusTcpController::saveRequestTemplates()
{
    if (meterTrial())
        return false;
    if (m_sending)
        return false;
    const bool saved = SettingsService::writeVersionedGroup(
        QStringLiteral("protocols/modbus/tcprequests"), 1,
        {{QStringLiteral("requests"), m_requests}});
    m_statusText = saved ? tr("请求模板已保存") : tr("请求模板保存失败");
    emit stateChanged();
    return saved;
}

bool ModbusTcpController::buildRequest(
    const QVariantMap &requestData, TcpRequest *request, QString *errorText) const
{
    const QString functionCode =
        requestData.value(QStringLiteral("functionCode")).toString();
    FunctionCode function = FunctionCode::ReadHoldingRegisters;
    if (!functionFromText(functionCode, &function)) {
        *errorText = tr("仅支持功能码 03、04、06 和 10");
        return false;
    }

    const int offset = ModbusShared::addressOffset(
        requestData.value(QStringLiteral("startAddress")).toString(), functionCode,
        requestData.value(QStringLiteral("reference"), true).toBool());
    if (offset < 0) {
        *errorText = tr("起始地址无效，请检查地址格式和寄存器区");
        return false;
    }

    int quantity = requestData.value(QStringLiteral("quantity")).toInt();
    if (isWriteSingleFunction(functionCode))
        quantity = 1;
    if (quantity < 1 || quantity > 65535) {
        *errorText = tr("数量无效");
        return false;
    }

    request->transactionId = 0;
    request->unitId = static_cast<quint8>(m_unitId);
    request->function = function;
    request->startAddress = static_cast<quint16>(offset);
    request->quantity = static_cast<quint16>(quantity);
    request->values.clear();
    request->rawBytes.clear();

    if (!isReadFunction(functionCode)) {
        QVector<quint16> values;
        QString valueError;
        if (!parseValues(requestData.value(QStringLiteral("writeValues")).toString(),
                         &values, &valueError)) {
            *errorText = valueError;
            return false;
        }
        request->values = values;
    }

    // 交给 Core 做完整的功能码与数量校验，产品层不重复实现协议约束。
    const auto encoded = TcpCodec::encodeRequest(*request);
    if (!encoded) {
        *errorText = encoded.error().message;
        return false;
    }
    return true;
}

bool ModbusTcpController::saveSelectedRequest(const QString &functionCode,
                                                      const QString &logicalAddress,
                                                      int quantity,
                                                      const QString &valuesText)
{
    return applyRequestEditor(functionCode, logicalAddress, QString::number(quantity), valuesText,
                              true, QStringLiteral("Float32"), QStringLiteral("ABCD"),
                              QStringLiteral("1"));
}

bool ModbusTcpController::applyRequestEditor(const QString &functionCode,
                                              const QString &logicalAddress,
                                              const QString &quantityText, const QString &valuesText,
                                              bool reference, const QString &type,
                                              const QString &order, const QString &scaleText)
{
    if (meterTrial())
        return false;
    if (m_sending || m_selectedRequestIndex < 0 || m_selectedRequestIndex >= m_requests.size())
        return false;
    bool quantityOk = false, scaleOk = false;
    const auto quantity = quantityText.trimmed().toInt(&quantityOk);
    const auto scale = scaleText.trimmed().toDouble(&scaleOk);
    if (!ModbusShared::registerCount(type)
        || (!isWriteSingleFunction(functionCode) && !quantityOk)
        || !scaleOk || !std::isfinite(scale)
        || (order != QStringLiteral("ABCD") && order != QStringLiteral("CDAB")
            && order != QStringLiteral("BADC") && order != QStringLiteral("DCBA"))) {
        m_statusText = tr("请检查数量、解析类型、字序及倍率");
        emit stateChanged();
        return false;
    }

    QVariantMap data = selectedRequest();
    data.insert(QStringLiteral("functionCode"), functionCode);
    data.insert(QStringLiteral("functionLabel"), functionLabel(functionCode));
    data.insert(QStringLiteral("startAddress"), logicalAddress.trimmed());
    data.insert(QStringLiteral("reference"), reference);
    data.insert(QStringLiteral("dataType"), type);
    data.insert(QStringLiteral("byteOrder"), order);
    data.insert(QStringLiteral("scale"), scale);
    data.insert(QStringLiteral("quantity"), quantity);
    data.insert(QStringLiteral("writeValues"), valuesText.trimmed());

    TcpRequest request;
    QString error;
    if (!buildRequest(data, &request, &error)) {
        m_statusText = error;
        appendConnectionEvent(error, QStringLiteral("warning"));
        emit stateChanged();
        return false;
    }

    // 归一化后的数量与协议地址回写请求，保证界面、日志与线上报文一致。
    data.insert(QStringLiteral("pduOffset"), int(request.startAddress));
    data.insert(QStringLiteral("quantity"), int(request.quantity));
    data.insert(QStringLiteral("subtitle"), tr("FC%1 · %2 · %3 个")
                    .arg(functionCode, logicalAddress.trimmed())
                    .arg(request.quantity));
    m_requests[m_selectedRequestIndex] = data;
    resetExchangeState();
    m_statusText = tr("请求参数已保存");
    emit requestsChanged();
    emit selectionChanged();
    emit stateChanged();
    return true;
}

void ModbusTcpController::sendRequest()
{
    if (!connected()) {
        m_statusText = connecting() ? tr("正在连接，请稍候")
                                    : tr("请先连接 Modbus TCP 从站");
        appendConnectionEvent(m_statusText, QStringLiteral("warning"));
        emit stateChanged();
        return;
    }
    if (m_sending)
        return;

    const QVariantMap data = selectedRequest();
    if (data.isEmpty())
        return;

    TcpRequest request;
    QString error;
    if (!buildRequest(data, &request, &error)) {
        m_statusText = error;
        appendConnectionEvent(error, QStringLiteral("error"));
        emit stateChanged();
        return;
    }

    m_pendingRequest = data;
    m_pendingCorrelationId = QStringLiteral("tcp-%1").arg(m_exchangeSequence++);
    m_sending = true;
    m_rxFrame.clear();
    m_elapsedMs = -1;
    m_exceptionText.clear();
    m_responseRows.clear();
    m_exchangeTimer.start();

    const auto submitted = m_client->submitRequest(request);
    if (!submitted) {
        m_sending = false;
        m_pendingRequest.clear();
        m_pendingCorrelationId.clear();
        m_exchangeTimer.invalidate();
        m_statusText = tr("请求下发失败：%1").arg(submitted.error().message);
        appendConnectionEvent(m_statusText, QStringLiteral("error"));
        emit stateChanged();
        return;
    }

    m_pendingRequestId = submitted.value();
    ++m_requestCount;
    m_statusText = tr("正在等待从站响应…");
    emit responseChanged();
    emit statisticsChanged();
    emit stateChanged();
}

bool ModbusTcpController::sendPollingRequest()
{
    if (meterTrial())
        return false;
    if (!connected())
        return false;
    const QString functionCode =
        selectedRequest().value(QStringLiteral("functionCode")).toString();
    if (!isReadFunction(functionCode)) {
        m_statusText = tr("为防止重复写入，仅 03/04 读取请求可自动轮询");
        emit stateChanged();
        return false;
    }
    sendRequest();
    return true;
}

void ModbusTcpController::addRequest()
{
    if (meterTrial())
        return;
    if (m_sending) {
        m_statusText = tr("等待响应期间不能新建请求");
        emit stateChanged();
        return;
    }
    if (m_requests.size() >= 128) {
        m_statusText = tr("请求模板最多保存 128 项");
        emit stateChanged();
        return;
    }
    QString name;
    bool exists;
    do {
        name = tr("新建请求 %1").arg(m_newRequestSequence++);
        exists = false;
        for (const QVariant &entry : m_requests)
            exists |= entry.toMap().value(QStringLiteral("name")).toString() == name;
    } while (exists);
    m_requests.append(makeRequest(name, QStringLiteral("03"), 40001, 1, QString()));
    m_selectedRequestIndex = m_requests.size() - 1;
    resetExchangeState();
    m_statusText = tr("已创建请求，可编辑参数后保存或发送");
    emit requestsChanged();
    emit selectionChanged();
    emit stateChanged();
}

void ModbusTcpController::deleteSelectedRequest()
{
    if (meterTrial())
        return;
    if (m_sending) {
        m_statusText = tr("等待响应期间不能删除请求");
        emit stateChanged();
        return;
    }
    if (m_requests.size() <= 1)
        return;
    m_requests.removeAt(m_selectedRequestIndex);
    m_selectedRequestIndex = qMin(m_selectedRequestIndex, m_requests.size() - 1);
    resetExchangeState();
    m_statusText = tr("已删除请求");
    emit requestsChanged();
    emit selectionChanged();
    emit stateChanged();
}

QVariantList ModbusTcpController::buildResponseRows(
    const TcpResponse &response, const QVariantMap &requestData) const
{
    QVariantList rows;
    const QString functionCode =
        requestData.value(QStringLiteral("functionCode")).toString();
    bool addressOk = false;
    const int logical =
        requestData.value(QStringLiteral("startAddress")).toString().trimmed()
            .toInt(&addressOk);
    const int baseAddress = addressOk ? logical : int(response.startAddress);

    if (isReadFunction(functionCode)) {
        const QString type = requestData.value(QStringLiteral("dataType")).toString();
        const QString order = requestData.value(QStringLiteral("byteOrder")).toString();
        const double scale = requestData.value(QStringLiteral("scale")).toDouble();
        const int count = ModbusShared::registerCount(type);
        for (int index = 0; index < response.values.size(); ++index) {
            const quint16 value = response.values.at(index);
            QString decoded = QStringLiteral("—");
            if (count == 1 || (count == 2 && index % 2 == 0 && index + 1 < response.values.size()))
                decoded = ModbusShared::decodeRegisters(
                    value, count == 2 ? response.values.at(index + 1) : 0, type, order, scale);
            rows.append(responseRow(logicalAddressText(baseAddress + index), value, decoded));
        }
        return rows;
    }

    // 写单寄存器只回显一个值；写多个寄存器不返回寄存器值，仅由状态文本确认数量。
    if (!response.values.isEmpty())
        rows.append(responseRow(logicalAddressText(baseAddress), response.values.first()));
    return rows;
}

void ModbusTcpController::updateTransactionDetail()
{
    const QVariantMap data = selectedRequest();
    if (data.isEmpty()) {
        m_transactionDetail.clear();
        emit transactionChanged();
        return;
    }

    QByteArray tx = m_txFrame;
    bool txIsPreview = false;
    if (tx.isEmpty()) {
        TcpRequest request;
        QString error;
        if (buildRequest(data, &request, &error)) {
            request.transactionId = 0;
            const auto encoded = TcpCodec::encodeRequest(request);
            if (encoded) {
                tx = encoded.value();
                txIsPreview = true;
            }
        }
    }

    const quint16 txLength = mbapLength(tx);
    const quint16 rxLength = mbapLength(m_rxFrame);
    QString lengthText = tr("TX 0x%1").arg(
        QString::number(txLength, 16).toUpper().rightJustified(4, QLatin1Char('0')));
    if (!m_rxFrame.isEmpty()) {
        lengthText += tr(" · RX 0x%1").arg(
            QString::number(rxLength, 16).toUpper().rightJustified(4, QLatin1Char('0')));
    }

    const int offset = data.value(QStringLiteral("pduOffset")).toInt();
    const QString offsetText = offset >= 0
        ? QStringLiteral("%1（%2）").arg(hexIdentifier(quint16(offset))).arg(offset)
        : QStringLiteral("—");

    m_transactionDetail = {
        {QStringLiteral("transactionId"),
         m_transactionIdText.isEmpty() ? tr("—（未发送）") : m_transactionIdText},
        {QStringLiteral("protocolId"), QStringLiteral("0x0000")},
        {QStringLiteral("length"), lengthText},
        {QStringLiteral("unitId"), QString::number(m_unitId)},
        {QStringLiteral("function"),
         QStringLiteral("0x%1（%2）")
             .arg(data.value(QStringLiteral("functionCode")).toString(),
                  data.value(QStringLiteral("functionLabel")).toString())},
        {QStringLiteral("logicalAddress"), data.value(QStringLiteral("startAddress"))},
        {QStringLiteral("pduOffset"), offsetText},
        {QStringLiteral("elapsed"), m_elapsedMs >= 0 ? tr("%1 ms").arg(m_elapsedMs)
                                                     : QStringLiteral("—")},
        {QStringLiteral("txHex"), tx.isEmpty() ? QStringLiteral("—") : hexText(tx)},
        {QStringLiteral("txPreview"), txIsPreview},
        {QStringLiteral("rxHex"), m_rxFrame.isEmpty() ? QString() : hexText(m_rxFrame)},
        {QStringLiteral("txBytes"), tx.size()},
        {QStringLiteral("rxBytes"), m_rxFrame.size()},
        {QStringLiteral("exceptionText"), m_exceptionText}
    };
    emit transactionChanged();
}

void ModbusTcpController::applySentFrame(const QByteArray &frameBytes)
{
    m_txFrame = frameBytes;
    const quint16 id = mbapTransactionId(frameBytes);
    m_transactionIdText = QStringLiteral("%1（%2）").arg(hexIdentifier(id)).arg(id);
    updateTransactionDetail();
    appendRequestLog(m_pendingRequest, frameBytes, m_pendingCorrelationId);
}

void ModbusTcpController::finishExchange(quint64 requestId,
                                                 const TcpResponse &response,
                                                 const PowerComm::Error &error)
{
    if (m_pendingRequestId == 0 || requestId != m_pendingRequestId)
        return;

    m_pendingRequestId = 0;
    m_sending = false;
    const int elapsed = m_exchangeTimer.isValid()
        ? int(m_exchangeTimer.elapsed()) : -1;
    m_exchangeTimer.invalidate();

    if (error) {
        m_rxFrame.clear();
        m_elapsedMs = -1;
        m_exceptionText.clear();
        m_responseRows.clear();
        m_statusText = tr("请求失败：%1").arg(error.message);
        appendResponseLog({}, m_statusText, QStringLiteral("error"),
                          QStringLiteral("error"), m_pendingCorrelationId);
        updateTransactionDetail();
        m_pendingRequest.clear();
        m_pendingCorrelationId.clear();
        emit responseChanged();
        emit stateChanged();
        return;
    }

    m_rxFrame = response.rawBytes;
    m_elapsedMs = elapsed;
    m_responseRows = buildResponseRows(response, m_pendingRequest);

    if (response.exception) {
        ++m_exceptionCount;
        const QString functionHex = QString::number(
            static_cast<quint8>(response.function), 16).toUpper().rightJustified(
            2, QLatin1Char('0'));
        const QString exceptionCode = QString::number(
            response.exceptionCode, 16).toUpper().rightJustified(2, QLatin1Char('0'));
        m_exceptionText = tr("从站异常响应：功能码 0x%1，异常码 0x%2")
                              .arg(functionHex, exceptionCode);
        m_statusText = tr("从站异常：异常码 0x%1").arg(exceptionCode);
    } else if (response.function == FunctionCode::WriteMultipleRegisters) {
        m_statusText = tr("写入确认：%1 个寄存器 · %2 ms")
                           .arg(response.quantity).arg(elapsed);
    } else {
        m_statusText = tr("响应 %1 项 · %2 ms").arg(m_responseRows.size()).arg(elapsed);
    }

    appendResponseLog(response.rawBytes, m_statusText, QStringLiteral("parsed"),
                      response.exception ? QStringLiteral("warning") : QStringLiteral("info"),
                      m_pendingCorrelationId);
    updateTransactionDetail();
    m_pendingRequest.clear();
    m_pendingCorrelationId.clear();
    emit responseChanged();
    emit statisticsChanged();
    emit stateChanged();
}

void ModbusTcpController::appendConnectionEvent(const QString &summary,
                                                        const QString &severity)
{
    CommunicationEventRecord event;
    event.protocol = m_protocolDisplayName;
    event.channelId = channelId();
    event.sessionId = m_logSessionId;
    event.localEndpoint = tr("本机 / TCP 客户端");
    event.remoteEndpoint = channelId();
    event.severity = severity;
    event.categoryKey = QStringLiteral("connection");
    event.categoryLabel = tr("连接");
    event.summary = summary;
    m_log.enqueueEvent(std::move(event));
}

void ModbusTcpController::appendRequestLog(const QVariantMap &requestData,
                                                   const QByteArray &frameBytes,
                                                   const QString &correlationId)
{
    if (frameBytes.isEmpty())
        return;
    const QString functionCode =
        requestData.value(QStringLiteral("functionCode")).toString();
    const QString functionName =
        requestData.value(QStringLiteral("functionLabel")).toString();
    const QString address = requestData.value(QStringLiteral("reference"), true).toBool()
        ? tr("编号 %1 / 偏移 %2").arg(requestData.value(QStringLiteral("startAddress")).toString())
                                 .arg(requestData.value(QStringLiteral("pduOffset")).toInt())
        : tr("偏移 %1").arg(requestData.value(QStringLiteral("pduOffset")).toInt());
    const int quantity = requestData.value(QStringLiteral("quantity")).toInt();

    CommunicationEventRecord event;
    event.protocol = m_protocolDisplayName;
    event.channelId = channelId();
    event.sessionId = m_logSessionId;
    event.localEndpoint = tr("本机 / TCP 客户端");
    event.remoteEndpoint = channelId();
    event.severity = QStringLiteral("info");
    event.categoryKey = QStringLiteral("request");
    event.categoryLabel = tr("请求");
    event.summary = tr("发送请求：单元 %1，功能码 %2，%3，数量 %4")
                        .arg(m_unitId).arg(functionCode, address).arg(quantity);
    event.correlationId = correlationId;
    m_log.enqueueEvent(std::move(event));

    ProtocolFrameRecord frame;
    frame.protocol = m_protocolDisplayName;
    frame.channelId = channelId();
    frame.sessionId = m_logSessionId;
    frame.localEndpoint = tr("本机 / TCP 客户端");
    frame.remoteEndpoint = channelId();
    frame.direction = QStringLiteral("TX");
    frame.layerKey = QStringLiteral("mbap-pdu");
    frame.layerLabel = QStringLiteral("MBAP/PDU");
    frame.functionKey = functionCode;
    frame.functionLabel = functionName;
    frame.summary = tr("%1（%2，数量 %3）")
                        .arg(functionName, address).arg(quantity);
    frame.rawBytes = frameBytes;
    frame.originalByteCount = frameBytes.size();
    frame.correlationId = correlationId;
    frame.parseState = QStringLiteral("parsed");
    m_log.enqueueFrame(std::move(frame));
}

void ModbusTcpController::appendResponseLog(const QByteArray &frameBytes,
                                                    const QString &summary,
                                                    const QString &parseState,
                                                    const QString &severity,
                                                    const QString &correlationId)
{
    if (!frameBytes.isEmpty()) {
        ProtocolFrameRecord frame;
        frame.protocol = m_protocolDisplayName;
        frame.channelId = channelId();
        frame.sessionId = m_logSessionId;
        frame.localEndpoint = tr("本机 / TCP 客户端");
        frame.remoteEndpoint = channelId();
        frame.direction = QStringLiteral("RX");
        frame.layerKey = QStringLiteral("mbap-pdu");
        frame.layerLabel = QStringLiteral("MBAP/PDU");
        frame.functionKey = m_pendingRequest.value(QStringLiteral("functionCode")).toString();
        frame.functionLabel =
            m_pendingRequest.value(QStringLiteral("functionLabel")).toString();
        frame.summary = summary;
        frame.rawBytes = frameBytes;
        frame.originalByteCount = frameBytes.size();
        frame.correlationId = correlationId;
        frame.parseState = parseState;
        if (parseState == QStringLiteral("error"))
            frame.parseError = summary;
        m_log.enqueueFrame(std::move(frame));
    }

    CommunicationEventRecord event;
    event.protocol = m_protocolDisplayName;
    event.channelId = channelId();
    event.sessionId = m_logSessionId;
    event.localEndpoint = tr("本机 / TCP 客户端");
    event.remoteEndpoint = channelId();
    event.severity = severity;
    event.categoryKey = QStringLiteral("response");
    event.categoryLabel = tr("响应");
    event.summary = summary;
    event.correlationId = correlationId;
    m_log.enqueueEvent(std::move(event));
}
