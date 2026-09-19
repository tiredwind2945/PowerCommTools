#include "iec104logrecords.h"

#include <utility>

namespace Iec104Shared {

LogEndpoint::LogEndpoint(QString channelId, QString sessionId,
                         QString remoteEndpoint, QString localEndpoint)
    : channelId(std::move(channelId))
    , sessionId(std::move(sessionId))
    , localEndpoint(std::move(localEndpoint))
    , remoteEndpoint(std::move(remoteEndpoint))
{
}

LogEndpoint LogEndpoint::client(const QString &sessionId,
                                const QString &remoteEndpoint,
                                const QString &localEndpoint)
{
    return LogEndpoint(QString::fromLatin1(ClientChannelId), sessionId,
                       remoteEndpoint, localEndpoint);
}

LogEndpoint LogEndpoint::server(const QString &sessionId,
                                const QString &remoteEndpoint,
                                const QString &localEndpoint)
{
    return LogEndpoint(QString::fromLatin1(ServerChannelId), sessionId,
                       remoteEndpoint, localEndpoint);
}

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
