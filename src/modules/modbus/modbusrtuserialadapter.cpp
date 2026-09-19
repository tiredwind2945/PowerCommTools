#include "modbusrtuserialadapter.h"

#include <QSerialPortInfo>

namespace {

QSerialPort::Parity parityFor(const QString &format)
{
    if (format.contains(QLatin1Char('E')))
        return QSerialPort::EvenParity;
    if (format.contains(QLatin1Char('O')))
        return QSerialPort::OddParity;
    return QSerialPort::NoParity;
}

QSerialPort::StopBits stopBitsFor(const QString &format)
{
    return format.endsWith(QStringLiteral("-2"))
        ? QSerialPort::TwoStop : QSerialPort::OneStop;
}

} // namespace

ModbusRtuSerialAdapter::ModbusRtuSerialAdapter(QObject *parent)
    : QObject(parent)
{
    connect(&m_port, &QSerialPort::readyRead, this, [this] {
        const QByteArray bytes = m_port.readAll();
        if (!bytes.isEmpty())
            emit bytesReceived(bytes);
    });
    connect(&m_port, &QSerialPort::errorOccurred, this,
            [this](QSerialPort::SerialPortError error) {
        if (error == QSerialPort::NoError)
            return;
        const QString message = m_port.errorString();
        if (error == QSerialPort::ResourceError
            || error == QSerialPort::DeviceNotFoundError) {
            if (m_port.isOpen())
                m_port.close();
            emit stateChanged();
        }
        emit errorOccurred(message);
    });
    refreshPorts();
}

ModbusRtuSerialAdapter::~ModbusRtuSerialAdapter()
{
    closePort();
}

bool ModbusRtuSerialAdapter::isOpen() const
{
    return m_port.isOpen();
}

void ModbusRtuSerialAdapter::setPortName(const QString &name)
{
    const QString normalized = name.trimmed();
    if (m_portName == normalized)
        return;
    if (isOpen())
        closePort();
    m_portName = normalized;
    emit configurationChanged();
}

void ModbusRtuSerialAdapter::setBaudRate(int rate)
{
    if (rate <= 0 || m_baudRate == rate)
        return;
    if (isOpen())
        closePort();
    m_baudRate = rate;
    emit configurationChanged();
}

void ModbusRtuSerialAdapter::setFrameFormat(const QString &format)
{
    const QString normalized = format.trimmed().isEmpty()
        ? QStringLiteral("8-N-1") : format.trimmed();
    if (m_frameFormat == normalized)
        return;
    if (isOpen())
        closePort();
    m_frameFormat = normalized;
    emit configurationChanged();
}

void ModbusRtuSerialAdapter::setRs485Mode(bool enabled)
{
    if (m_rs485Mode == enabled)
        return;
    if (isOpen())
        closePort();
    m_rs485Mode = enabled;
    emit configurationChanged();
}

void ModbusRtuSerialAdapter::refreshPorts()
{
    QStringList ports;
    for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts())
        ports.append(info.portName());
    ports.removeDuplicates();
    ports.sort(Qt::CaseInsensitive);
    if (m_availablePorts == ports)
        return;
    m_availablePorts = ports;
    if (!m_availablePorts.contains(m_portName))
        m_portName = m_availablePorts.value(0);
    emit portsChanged();
    emit configurationChanged();
}

void ModbusRtuSerialAdapter::configurePort()
{
    m_port.setPortName(m_portName);
    m_port.setBaudRate(m_baudRate);
    m_port.setDataBits(QSerialPort::Data8);
    m_port.setParity(parityFor(m_frameFormat));
    m_port.setStopBits(stopBitsFor(m_frameFormat));
    m_port.setFlowControl(QSerialPort::NoFlowControl);
}

bool ModbusRtuSerialAdapter::openPort()
{
    if (isOpen())
        return true;
    if (m_portName.isEmpty()) {
        emit errorOccurred(tr("未发现可用串口，请先刷新串口列表"));
        return false;
    }
    configurePort();
    if (!m_port.open(QIODevice::ReadWrite)) {
        emit errorOccurred(m_port.errorString());
        return false;
    }
    emit stateChanged();
    return true;
}

void ModbusRtuSerialAdapter::closePort()
{
    if (!m_port.isOpen())
        return;
    m_port.close();
    emit stateChanged();
}

bool ModbusRtuSerialAdapter::writeBytes(const QByteArray &bytes)
{
    if (!isOpen() || bytes.isEmpty())
        return false;
    if (m_rs485Mode && !m_port.setRequestToSend(true)) {
        emit errorOccurred(tr("无法置位 RTS，RS-485 发送方向不可用"));
        return false;
    }
    const qint64 written = m_port.write(bytes);
    if (written != bytes.size()) {
        if (m_rs485Mode)
            m_port.setRequestToSend(false);
        emit errorOccurred(m_port.errorString().isEmpty()
                               ? tr("串口写入未完成")
                               : m_port.errorString());
        return false;
    }
    if (m_rs485Mode) {
        // 必须等字节真正发完再释放 RTS，否则半双工总线会丢掉帧尾。
        m_port.waitForBytesWritten(1000);
        m_port.setRequestToSend(false);
    } else {
        m_port.flush();
    }
    emit bytesSent(bytes);
    return true;
}
