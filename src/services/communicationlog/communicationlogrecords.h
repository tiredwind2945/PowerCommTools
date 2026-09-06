#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QString>
#include <QVariantMap>
#include <QVector>

struct ProtocolFieldRecord
{
    QString name;
    QString value;
    QString description;
    int depth = 0;
    int byteOffset = -1;
    int byteLength = 0;
    bool valid = true;
};
struct CommunicationEventRecord
{
    quint64 sequence = 0;
    QDateTime observedAtUtc;
    qint64 monotonicOffsetUs = -1;
    QString protocol;
    QString channelId;
    QString sessionId;
    QString localEndpoint;
    QString remoteEndpoint;
    QString severity;
    QString categoryKey;
    QString categoryLabel;
    QString summary;
    QString detail;
    QString sourceText;
    QString correlationId;
    QVector<quint64> relatedFrameIds;
    QVariantMap metadata;
};

struct ProtocolFrameRecord
{
    quint64 sequence = 0;
    QDateTime observedAtUtc;
    qint64 monotonicOffsetUs = -1;
    QString protocol;
    QString channelId;
    QString sessionId;
    QString localEndpoint;
    QString remoteEndpoint;
    QString direction;
    QString layerKey;
    QString layerLabel;
    QString functionKey;
    QString functionLabel;
    QString summary;
    int originalByteCount = 0;
    QByteArray rawBytes;
    bool fullDataAvailable = true;
    int captureLinkType = -1;
    QString correlationId;
    QString parseState = QStringLiteral("notParsed");
    QString parseError;
    QVector<ProtocolFieldRecord> fields;
    QVariantMap metadata;
};
