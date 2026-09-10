#pragma once

#include <QByteArray>
#include <QObject>
#include <QStringList>

#include <memory>

class QSerialPort;

class ModbusRtuSerialAdapter : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool open READ isOpen NOTIFY stateChanged)
    Q_PROPERTY(QStringList availablePorts READ availablePorts NOTIFY portsChanged)
    Q_PROPERTY(QString portName READ portName WRITE setPortName NOTIFY configurationChanged)
    Q_PROPERTY(int baudRate READ baudRate WRITE setBaudRate NOTIFY configurationChanged)
    Q_PROPERTY(QString frameFormat READ frameFormat WRITE setFrameFormat NOTIFY configurationChanged)

public:
    explicit ModbusRtuSerialAdapter(QObject *parent = nullptr);
    ~ModbusRtuSerialAdapter() override;

    bool isOpen() const;
    QStringList availablePorts() const { return m_availablePorts; }
    QString portName() const { return m_portName; }
    int baudRate() const { return m_baudRate; }
    QString frameFormat() const { return m_frameFormat; }

    void setPortName(const QString &name);
    void setBaudRate(int rate);
    void setFrameFormat(const QString &format);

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

    std::unique_ptr<QSerialPort> m_port;
    QStringList m_availablePorts;
    QString m_portName;
    int m_baudRate = 9600;
    QString m_frameFormat = QStringLiteral("8-N-1");
};
