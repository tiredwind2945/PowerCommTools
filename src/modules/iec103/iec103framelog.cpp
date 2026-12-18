#include "iec103framelog.h"

#include "communicationlogcontroller.h"

#include <QCoreApplication>
#include <utility>

using namespace PowerComm::Iec103;

namespace {
QString tr(const char *text)
{
    return QCoreApplication::translate("Iec103FrameLog", text);
}
}

void Iec103FrameLog::addRawReceive(CommunicationLogController &log, const QString &channel,
                                    const QString &session, const QString &remote, const QByteArray &bytes)
{
    if (bytes.isEmpty())
        return;
    ProtocolFrameRecord record;
    record.protocol = QStringLiteral("IEC 103");
    record.channelId = channel;
    record.sessionId = session;
    record.localEndpoint = channel;
    record.remoteEndpoint = remote;
    record.direction = QStringLiteral("RX");
    record.layerKey = QStringLiteral("serial");
    record.layerLabel = tr("串口字节");
    record.functionKey = QStringLiteral("rx-chunk");
    record.functionLabel = tr("接收字节块");
    record.summary = record.functionLabel;
    record.rawBytes = bytes;
    record.originalByteCount = bytes.size();
    log.enqueueFrame(std::move(record));
}

void Iec103FrameLog::addFrame(CommunicationLogController &log, const QString &channel,
                               const QString &session, const QString &remote,
                               const Iec103DiagnosticFrame &frame)
{
    using Format = Iec103DiagnosticFrame::Format;
    ProtocolFrameRecord record;
    record.protocol = QStringLiteral("IEC 103");
    record.channelId = channel;
    record.sessionId = session;
    record.localEndpoint = channel;
    record.remoteEndpoint = remote;
    record.direction = frame.outgoing ? QStringLiteral("TX") : QStringLiteral("RX");
    record.layerKey = QStringLiteral("ft12");
    record.layerLabel = QStringLiteral("FT1.2");
    record.functionKey = frame.typeId >= 0 ? QStringLiteral("ti-%1").arg(frame.typeId)
        : frame.format == Format::SingleCharacterAck ? QStringLiteral("single-ack")
        : QStringLiteral("link-%1").arg(frame.control & 0x0f);
    record.functionLabel = frame.typeId >= 0 ? QStringLiteral("TI %1").arg(frame.typeId)
        : frame.format == Format::SingleCharacterAck ? QStringLiteral("E5")
        : QStringLiteral("FC %1").arg(frame.control & 0x0f);
    record.summary = frame.format == Format::Variable ? tr("可变帧")
        : frame.format == Format::Fixed ? tr("固定帧") : tr("单字节确认");
    record.rawBytes = frame.bytes;
    record.originalByteCount = frame.bytes.size();
    record.parseState = QStringLiteral("parsed");
    record.correlationId = QString::number(frame.id);
    record.fields.append({tr("帧类型"), record.summary, {}});
    if (frame.control >= 0)
        record.fields.append({tr("控制域"), QStringLiteral("0x%1").arg(frame.control, 2, 16, QLatin1Char('0')), {}});
    if (frame.address >= 0)
        record.fields.append({tr("链路地址"), QString::number(frame.address), {}});
    if (frame.typeId >= 0)
        record.fields.append({QStringLiteral("TI"), QString::number(frame.typeId), {}});
    if (frame.cause >= 0)
        record.fields.append({QStringLiteral("COT"), QString::number(frame.cause), {}});
    if (frame.commonAddress >= 0)
        record.fields.append({tr("公共地址"), QString::number(frame.commonAddress), {}});
    if (frame.function >= 0)
        record.fields.append({QStringLiteral("FUN"), QString::number(frame.function), {}});
    if (frame.information >= 0)
        record.fields.append({QStringLiteral("INF"), QString::number(frame.information), {}});
    if (frame.format != Format::SingleCharacterAck)
        record.fields.append({tr("校验"), tr("通过"), {}});
    log.enqueueFrame(std::move(record));
}
