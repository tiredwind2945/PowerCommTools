#include "iec103stationcontroller.h"

#include "iec103framelog.h"

#include <QSerialPortInfo>
#include <cmath>
#include <utility>

using namespace PowerComm::Iec103;

Iec103StationController::Iec103StationController(QObject *parent) : QObject(parent)
{
    m_log.setProtocolDisplayName(tr("IEC 103 装置模拟"));
    connect(&m_station, &Iec103DiagnosticSimulator::stateChanged, this, &Iec103StationController::stateChanged);
    connect(&m_station, &Iec103DiagnosticSimulator::valuesChanged, this, &Iec103StationController::valuesChanged);
    connect(&m_station, &Iec103DiagnosticSimulator::frameObserved, this, [this](bool outgoing, const QByteArray &bytes) {
        if (!outgoing)
            Iec103FrameLog::addRawReceive(m_log, m_channel, QStringLiteral("iec103-sim-%1").arg(m_session),
                                        m_stationName, bytes);
    });
    connect(&m_station, &Iec103DiagnosticSimulator::detailedFrameObserved,
            this, [this](const Iec103DiagnosticFrame &frame) {
        Iec103FrameLog::addFrame(m_log, m_channel, QStringLiteral("iec103-sim-%1").arg(m_session),
                               m_stationName, frame);
    });
    connect(&m_station, &Iec103DiagnosticSimulator::diagnostic, this, [this](const QString &message) {
        setFeedback(message, true);
        logEvent(message, true);
    });
    refreshPorts();
}

void Iec103StationController::refreshPorts()
{
    QStringList ports;
    for (const auto &port : QSerialPortInfo::availablePorts())
        ports.append(port.portName());
    ports.removeDuplicates();
    ports.sort(Qt::CaseInsensitive);
    if (ports != m_serialPorts) {
        m_serialPorts = std::move(ports);
        emit serialPortsChanged();
    }
}

bool Iec103StationController::start(const QString &port, int baud, int parity, int stopBits,
                                    const QString &linkAddress, const QString &commonAddress)
{
    if (serialOpen())
        return false;
    bool validLink = false;
    bool validCommon = false;
    const int link = linkAddress.toInt(&validLink);
    const int common = commonAddress.toInt(&validCommon);
    if (port.trimmed().isEmpty() || (baud != 9600 && baud != 19200)
        || parity < 0 || parity > 2 || (stopBits != 1 && stopBits != 2)
        || !validLink || !validCommon || link < 0 || link > 254 || common < 0 || common > 254) {
        setFeedback(tr("请选择测试串口，并填写 0–254 的链路地址和公共地址。"), true);
        return false;
    }

    m_channel = port.trimmed();
    m_stationName = tr("模拟装置 · 链路 %1 · 公共地址 %2").arg(link).arg(common);
    ++m_session;
    setFeedback({});
    Iec103SerialConfig config;
    config.portName = m_channel;
    config.baudRate = baud;
    config.parity = parity;
    config.stopBits = stopBits;
    if (!m_station.open(config, quint8(link), quint8(common))) {
        if (m_feedback.isEmpty())
            setFeedback(tr("测试串口未能打开。"), true);
        return false;
    }
    logEvent(tr("启动模拟装置，等待主站请求。"));
    return true;
}

void Iec103StationController::stop()
{
    if (!serialOpen())
        return;
    m_station.close();
    setFeedback(tr("已停止模拟。"));
    logEvent(m_feedback);
}

bool Iec103StationController::editBreaker(bool closed)
{
    if (closed == breakerClosed())
        return true;
    if (!m_station.setBreakerClosed(closed)) {
        setFeedback(tr("SOE 队列已满，模拟位置未修改。请先让主站读取事件。"), true);
        return false;
    }
    setFeedback(serialOpen() ? tr("已修改模拟位置，带时标 SOE 已排队。")
                             : tr("已修改初始位置；模拟未启动，不生成 SOE。"));
    if (serialOpen())
        logEvent(m_feedback);
    return true;
}

bool Iec103StationController::editMeasurement(const QString &text)
{
    bool valid = false;
    const double value = text.toDouble(&valid);
    if (!valid || !std::isfinite(value) || !m_station.setMeasuredValue(value)) {
        setFeedback(tr("请输入 −1 至 0.999755859375 之间的归一化值。"), true);
        return false;
    }
    setFeedback(tr("已修改模拟遥测值。"));
    if (serialOpen())
        logEvent(m_feedback);
    return true;
}

void Iec103StationController::setFeedback(const QString &message, bool warning)
{
    if (m_feedback == message && m_feedbackWarning == warning)
        return;
    m_feedback = message;
    m_feedbackWarning = warning;
    emit feedbackChanged();
}

void Iec103StationController::logEvent(const QString &message, bool warning)
{
    CommunicationEventRecord record;
    record.protocol = QStringLiteral("IEC 103");
    record.channelId = m_channel;
    record.sessionId = QStringLiteral("iec103-sim-%1").arg(m_session);
    record.localEndpoint = m_channel;
    record.remoteEndpoint = m_stationName;
    record.categoryKey = QStringLiteral("simulation");
    record.categoryLabel = tr("装置模拟");
    record.summary = message;
    record.severity = warning ? QStringLiteral("warning") : QStringLiteral("info");
    m_log.enqueueEvent(std::move(record));
}
