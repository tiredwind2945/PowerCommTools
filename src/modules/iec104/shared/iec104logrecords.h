#pragma once

#include "communicationlogrecords.h"

#include <QByteArray>
#include <QString>

// IEC104 客户端/服务端共用的通信日志记录装配：协议名、通道、方向、层级、
// 原始字节与关联号等字段只在这里维护一份。
namespace Iec104Shared {

constexpr auto ClientChannelId = "client";
constexpr auto ServerChannelId = "server";

/// 会话标识与端点：客户端用当前连接快照，服务端用会话 id 与对端地址。
struct LogEndpoint
{
    QString channelId;
    QString sessionId;
    QString localEndpoint;
    QString remoteEndpoint;
};

CommunicationEventRecord makeEventRecord(const LogEndpoint &endpoint,
                                        const QString &severity,
                                        const QString &categoryKey,
                                        const QString &categoryLabel,
                                        const QString &summary,
                                        const QString &correlationId = {});

/// functionLabel 与 summary 由调用方传入已本地化文本，避免把界面文案
/// 搬进共享层。
ProtocolFrameRecord makeRawFrameRecord(const LogEndpoint &endpoint,
                                       const QByteArray &frame, bool sent,
                                       const QString &functionLabel,
                                       const QString &summary,
                                       const QString &correlationId = {});

}
