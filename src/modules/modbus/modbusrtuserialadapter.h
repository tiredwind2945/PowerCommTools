#pragma once

#include <QByteArray>
#include <QObject>
#include <QSerialPort>
#include <QStringList>

// Modbus RTU 串口传输适配：端口枚举、参数配置和异步原始字节收发。
// 不参与协议分帧和编解码，收到的字节原样交给上层 Controller。
class ModbusRtuSerialAdapter : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool open READ isOpen NOTIFY stateChanged)
    Q_PROPERTY(QStringList availablePorts READ availablePorts NOTIFY portsChanged)
    Q_PROPERTY(QString portName READ portName WRITE setPortName NOTIFY configurationChanged)
    Q_PROPERTY(int baudRate READ baudRate WRITE setBaudRate NOTIFY configurationChanged)
    Q_PROPERTY(QString frameFormat READ frameFormat WRITE setFrameFormat NOTIFY configurationChanged)
    // 半双工 RS-485：发送前拉高 RTS、发完再释放，用于外接的方向控制收发器。
    Q_PROPERTY(bool rs485Mode READ rs485Mode WRITE setRs485Mode NOTIFY configurationChanged)

public:
    explicit ModbusRtuSerialAdapter(QObject *parent = nullptr);
    ~ModbusRtuSerialAdapter() override;

    bool isOpen() const;
    QStringList availablePorts() const { return m_availablePorts; }
    QString portName() const { return m_portName; }
    int baudRate() const { return m_baudRate; }
    QString frameFormat() const { return m_frameFormat; }
    bool rs485Mode() const { return m_rs485Mode; }

    void setPortName(const QString &name);
    void setBaudRate(int rate);
    void setFrameFormat(const QString &format);
    void setRs485Mode(bool enabled);

    Q_INVOKABLE void refreshPorts();
    Q_INVOKABLE bool openPort();
    Q_INVOKABLE void closePort();
    bool writeBytes(const QByteArray &bytes);

signals:
    void stateChanged();
    void portsChanged();
    void configurationChanged();
    void bytesReceived(const QByteArray &bytes);
    void bytesSent(const QByteArray &bytes);
    void errorOccurred(const QString &message);

private:
    void configurePort();

    // 值成员按声明顺序析构，串口随适配器一起释放，不需要额外的所有权约定。
    QSerialPort m_port;
    QStringList m_availablePorts;
    QString m_portName;
    int m_baudRate = 9600;
    QString m_frameFormat = QStringLiteral("8-N-1");
    bool m_rs485Mode = false;
};
