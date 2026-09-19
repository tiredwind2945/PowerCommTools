#include "iec104logrecords.h"

namespace Iec104Shared {

CommunicationEventRecord makeEventRecord(const LogEndpoint &endpoint,
                                        const QString &severity,
                                        const QString &categoryKey,
                                        const QString &categoryLabel,
                                        const QString &summary,
                                        const QString &correlationId)
{
    CommunicationEventRecord record;
    record.protocol = QStringLiteral("IEC104");
    record.channelId = endpoint.channelId;
    record.sessionId = endpoint.sessionId;
    record.localEndpoint = endpoint.localEndpoint;
    record.remoteEndpoint = endpoint.remoteEndpoint;
    record.severity = severity;
    record.categoryKey = categoryKey;
    record.categoryLabel = categoryLabel;
    record.summary = summary;
    record.correlationId = correlationId;
    return record;
}

ProtocolFrameRecord makeRawFrameRecord(const LogEndpoint &endpoint,
                                       const QByteArray &frame, bool sent,
                                       const QString &functionLabel,
                                       const QString &summary,
                                       const QString &correlationId)
{
    ProtocolFrameRecord record;
    record.protocol = QStringLiteral("IEC104");
    record.channelId = endpoint.channelId;
    record.sessionId = endpoint.sessionId;
    record.localEndpoint = endpoint.localEndpoint;
    record.remoteEndpoint = endpoint.remoteEndpoint;
    record.direction = sent ? QStringLiteral("TX") : QStringLiteral("RX");
    record.layerKey = record.layerLabel = QStringLiteral("APDU");
    record.functionKey = QStringLiteral("raw");
    record.functionLabel = functionLabel;
    record.summary = summary;
    record.rawBytes = frame;
    record.originalByteCount = frame.size();
    record.correlationId = correlationId;
    return record;
}

}
