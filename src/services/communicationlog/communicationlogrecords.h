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
    // UTC 观察时间。适配器未提供时，由 CommunicationLogController 在入队时补当前 UTC 时间。
    QDateTime observedAtUtc;
    // 相邻记录时间差（微秒），用于抵消系统时间校正。当前接入的适配器尚未提供，保持 -1。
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
    // 记录来源说明。当前接入的适配器尚未提供，界面显示为空。
    QString sourceText;
    QString correlationId;
    QVector<quint64> relatedFrameIds;
    QVariantMap metadata;
};

struct ProtocolFrameRecord
{
    quint64 sequence = 0;
    // UTC 捕获时间，缺省处理同 CommunicationEventRecord::observedAtUtc。
    QDateTime observedAtUtc;
    // 相邻报文时间差（微秒）。当前接入的适配器尚未提供，保持 -1。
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
    // 抓包导出所需的链路层类型（LINKTYPE_*，见 communicationlogexporter）。
    // 当前接入的适配器只提供协议层报文，保持 -1，表示该记录不能用于 PCAP/PCAPNG 导出。
    int captureLinkType = -1;
    QString correlationId;
    QString parseState = QStringLiteral("notParsed");
    QString parseError;
    // 结构化解析字段，由协议适配器填充。当前接入的适配器尚未提供，字段列表为空。
    QVector<ProtocolFieldRecord> fields;
    QVariantMap metadata;
};
