#pragma once

#include "communicationlogrecords.h"

#include <QByteArray>
#include <QChar>
#include <QLatin1Char>
#include <QString>
#include <QVector>

// 通信日志内部使用的纯文本格式化助手：剪贴板复制与详情的十六进制/ASCII 视图共用，
// 不含用户可翻译文案。供控制器内部使用，不进入 QML 类型注册。
namespace CommunicationLogText {

inline QString frameHexText(const QByteArray &bytes)
{
    return QString::fromLatin1(bytes.toHex(' ').toUpper());
}

inline QString frameAsciiText(const QByteArray &bytes)
{
    QString ascii;
    ascii.reserve(bytes.size());
    for (char byte : bytes) {
        const uchar value = uchar(byte);
        ascii += value >= 0x20 && value <= 0x7e ? QChar(value) : QLatin1Char('.');
    }
    return ascii;
}

inline QString combinedEventCopyText(const QVector<CommunicationEventRecord> &records)
{
    QStringList lines;
    for (const auto &record : records) {
        lines.append(QStringLiteral("[%1] [%2] [%3/%4] %5")
                         .arg(record.observedAtUtc.toLocalTime().toString(Qt::ISODateWithMs),
                              record.severity, record.channelId, record.sessionId,
                              record.summary));
    }
    return lines.join(QLatin1Char('\n'));
}

inline QString combinedFrameCopyText(const QVector<ProtocolFrameRecord> &records)
{
    QStringList lines;
    for (const auto &record : records) {
        lines.append(QStringLiteral("[%1] [%2] [%3/%4] %5  %6")
                         .arg(record.observedAtUtc.toLocalTime().toString(Qt::ISODateWithMs),
                              record.direction, record.channelId, record.sessionId,
                              record.functionLabel, frameHexText(record.rawBytes)));
    }
    return lines.join(QLatin1Char('\n'));
}
}
