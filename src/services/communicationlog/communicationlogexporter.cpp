#include "communicationlogexporter.h"

#include <QDataStream>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSet>

namespace {
void setError(QString *errorMessage, const QString &message)
{
    if (errorMessage)
        *errorMessage = message;
}

bool saveBytes(const QString &path, const QByteArray &bytes, QString *errorMessage)
{
    if (path.trimmed().isEmpty()) {
        setError(errorMessage, QStringLiteral("导出路径为空"));
        return false;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(errorMessage, file.errorString());
        return false;
    }
    if (file.write(bytes) != bytes.size()) {
        setError(errorMessage, file.errorString().isEmpty()
            ? QStringLiteral("写入导出文件失败") : file.errorString());
        file.cancelWriting();
        return false;
    }
    if (!file.commit()) {
        setError(errorMessage, file.errorString().isEmpty()
            ? QStringLiteral("提交导出文件失败") : file.errorString());
        return false;
    }
    if (errorMessage)
        errorMessage->clear();
    return true;
}

QString timestamp(const QDateTime &utc)
{
    return utc.isValid() ? utc.toUTC().toString(Qt::ISODateWithMs) : QString();
}

QJsonObject fieldJson(const ProtocolFieldRecord &field)
{
    return {{QStringLiteral("name"), field.name},
            {QStringLiteral("value"), field.value},
            {QStringLiteral("description"), field.description},
            {QStringLiteral("depth"), field.depth},
            {QStringLiteral("byteOffset"), field.byteOffset},
            {QStringLiteral("byteLength"), field.byteLength},
            {QStringLiteral("valid"), field.valid}};
}

QJsonObject eventJson(const CommunicationEventRecord &record)
{
    QJsonArray relatedFrames;
    for (quint64 sequence : record.relatedFrameIds)
        relatedFrames.append(QString::number(sequence));
    return {{QStringLiteral("sequence"), QString::number(record.sequence)},
            {QStringLiteral("observedAtUtc"), timestamp(record.observedAtUtc)},
            {QStringLiteral("protocol"), record.protocol},
            {QStringLiteral("channelId"), record.channelId},
            {QStringLiteral("sessionId"), record.sessionId},
            {QStringLiteral("localEndpoint"), record.localEndpoint},
            {QStringLiteral("remoteEndpoint"), record.remoteEndpoint},
            {QStringLiteral("severity"), record.severity},
            {QStringLiteral("categoryKey"), record.categoryKey},
            {QStringLiteral("categoryLabel"), record.categoryLabel},
            {QStringLiteral("summary"), record.summary},
            {QStringLiteral("detail"), record.detail},
            {QStringLiteral("sourceText"), record.sourceText},
            {QStringLiteral("correlationId"), record.correlationId},
            {QStringLiteral("relatedFrameIds"), relatedFrames},
            {QStringLiteral("metadata"), QJsonObject::fromVariantMap(record.metadata)}};
}

QJsonObject frameJson(const ProtocolFrameRecord &record)
{
    QJsonArray fields;
    for (const ProtocolFieldRecord &field : record.fields)
        fields.append(fieldJson(field));
    return {{QStringLiteral("sequence"), QString::number(record.sequence)},
            {QStringLiteral("observedAtUtc"), timestamp(record.observedAtUtc)},
            {QStringLiteral("protocol"), record.protocol},
            {QStringLiteral("channelId"), record.channelId},
            {QStringLiteral("sessionId"), record.sessionId},
            {QStringLiteral("localEndpoint"), record.localEndpoint},
            {QStringLiteral("remoteEndpoint"), record.remoteEndpoint},
            {QStringLiteral("direction"), record.direction},
            {QStringLiteral("layerKey"), record.layerKey},
            {QStringLiteral("layerLabel"), record.layerLabel},
            {QStringLiteral("functionKey"), record.functionKey},
            {QStringLiteral("functionLabel"), record.functionLabel},
            {QStringLiteral("summary"), record.summary},
            {QStringLiteral("originalByteCount"), record.originalByteCount},
            {QStringLiteral("rawHex"), QString::fromLatin1(record.rawBytes.toHex(' ').toUpper())},
            {QStringLiteral("fullDataAvailable"), record.fullDataAvailable},
            {QStringLiteral("captureLinkType"), record.captureLinkType},
            {QStringLiteral("correlationId"), record.correlationId},
            {QStringLiteral("parseState"), record.parseState},
            {QStringLiteral("parseError"), record.parseError},
            {QStringLiteral("fields"), fields},
            {QStringLiteral("metadata"), QJsonObject::fromVariantMap(record.metadata)}};
}

bool validateCaptureRecords(const QVector<ProtocolFrameRecord> &records,
                            bool requireSingleLinkType, QString *errorMessage)
{
    if (records.isEmpty()) {
        setError(errorMessage, QStringLiteral("当前筛选结果没有可导出的报文"));
        return false;
    }
    int linkType = -1;
    for (const ProtocolFrameRecord &record : records) {
        if (!record.fullDataAvailable || record.rawBytes.isEmpty()) {
            setError(errorMessage,
                     QStringLiteral("序号 %1 没有完整原始帧，不能导出抓包文件")
                         .arg(record.sequence));
            return false;
        }
        if (record.captureLinkType < 0 || record.captureLinkType > 0xffff) {
            setError(errorMessage,
                     QStringLiteral("序号 %1 未提供有效的抓包链路类型")
                         .arg(record.sequence));
            return false;
        }
        if (linkType < 0)
            linkType = record.captureLinkType;
        if (requireSingleLinkType && record.captureLinkType != linkType) {
            setError(errorMessage, QStringLiteral("PCAP 不支持混合链路类型，请改用 PCAPNG"));
            return false;
        }
    }
    return true;
}

QByteArray pcapBytes(const QVector<ProtocolFrameRecord> &records)
{
    QByteArray output;
    QDataStream stream(&output, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << quint32(0xa1b2c3d4) << quint16(2) << quint16(4)
           << qint32(0) << quint32(0) << quint32(1024 * 1024)
           << quint32(records.first().captureLinkType);
    for (const ProtocolFrameRecord &record : records) {
        const qint64 milliseconds = record.observedAtUtc.isValid()
            ? record.observedAtUtc.toMSecsSinceEpoch() : 0;
        const quint32 seconds = quint32(qMax<qint64>(0, milliseconds / 1000));
        const quint32 microseconds = quint32(qMax<qint64>(0, milliseconds % 1000) * 1000);
        const quint32 captured = quint32(record.rawBytes.size());
        const quint32 original = quint32(qMax(record.originalByteCount,
                                              record.rawBytes.size()));
        stream << seconds << microseconds << captured << original;
        stream.writeRawData(record.rawBytes.constData(), record.rawBytes.size());
    }
    return output;
}

void appendPcapNgBlock(QByteArray &output, quint32 type, const QByteArray &body)
{
    QByteArray padded = body;
    while ((padded.size() % 4) != 0)
        padded.append('\0');
    QDataStream stream(&output, QIODevice::Append);
    stream.setByteOrder(QDataStream::LittleEndian);
    const quint32 totalLength = quint32(12 + padded.size());
    stream << type << totalLength;
    stream.writeRawData(padded.constData(), padded.size());
    stream << totalLength;
}

QByteArray pcapNgBytes(const QVector<ProtocolFrameRecord> &records)
{
    QByteArray output;
    QByteArray sectionBody;
    QDataStream section(&sectionBody, QIODevice::WriteOnly);
    section.setByteOrder(QDataStream::LittleEndian);
    section << quint32(0x1a2b3c4d) << quint16(1) << quint16(0) << qint64(-1);
    appendPcapNgBlock(output, 0x0a0d0d0a, sectionBody);

    QHash<int, quint32> interfaces;
    for (const ProtocolFrameRecord &record : records) {
        if (interfaces.contains(record.captureLinkType))
            continue;
        const quint32 interfaceId = quint32(interfaces.size());
        interfaces.insert(record.captureLinkType, interfaceId);
        QByteArray interfaceBody;
        QDataStream descriptor(&interfaceBody, QIODevice::WriteOnly);
        descriptor.setByteOrder(QDataStream::LittleEndian);
        descriptor << quint16(record.captureLinkType) << quint16(0)
                   << quint32(1024 * 1024);
        appendPcapNgBlock(output, 1, interfaceBody);
    }

    for (const ProtocolFrameRecord &record : records) {
        const quint64 timestampUs = record.observedAtUtc.isValid()
            ? quint64(qMax<qint64>(0, record.observedAtUtc.toMSecsSinceEpoch())) * 1000
            : 0;
        QByteArray packetBody;
        QDataStream packet(&packetBody, QIODevice::WriteOnly);
        packet.setByteOrder(QDataStream::LittleEndian);
        packet << interfaces.value(record.captureLinkType)
               << quint32(timestampUs >> 32) << quint32(timestampUs & 0xffffffffu)
               << quint32(record.rawBytes.size())
               << quint32(qMax(record.originalByteCount, record.rawBytes.size()));
        packet.writeRawData(record.rawBytes.constData(), record.rawBytes.size());
        appendPcapNgBlock(output, 6, packetBody);
    }
    return output;
}
}

bool CommunicationLogExporter::exportEvents(
    const QVector<CommunicationEventRecord> &records, const QString &path,
    Format format, QString *errorMessage)
{
    if (format == Format::Pcap || format == Format::PcapNg) {
        setError(errorMessage, QStringLiteral("通信事件不支持导出为抓包格式"));
        return false;
    }
    if (records.isEmpty()) {
        setError(errorMessage, QStringLiteral("当前筛选结果没有可导出的通信事件"));
        return false;
    }
    if (format == Format::Json) {
        QJsonArray array;
        for (const CommunicationEventRecord &record : records)
            array.append(eventJson(record));
        return saveBytes(path, QJsonDocument(array).toJson(QJsonDocument::Indented),
                         errorMessage);
    }
    QByteArray output;
    for (const CommunicationEventRecord &record : records) {
        output += QStringLiteral("[%1] [%2] [%3/%4] %5")
                      .arg(timestamp(record.observedAtUtc), record.severity,
                           record.channelId, record.sessionId, record.summary)
                      .toUtf8();
        if (!record.detail.isEmpty())
            output += QStringLiteral(" — %1").arg(record.detail).toUtf8();
        output += '\n';
    }
    return saveBytes(path, output, errorMessage);
}

bool CommunicationLogExporter::exportFrames(
    const QVector<ProtocolFrameRecord> &records, const QString &path,
    Format format, QString *errorMessage)
{
    if (format == Format::Pcap) {
        if (!validateCaptureRecords(records, true, errorMessage))
            return false;
        return saveBytes(path, pcapBytes(records), errorMessage);
    }
    if (format == Format::PcapNg) {
        if (!validateCaptureRecords(records, false, errorMessage))
            return false;
        return saveBytes(path, pcapNgBytes(records), errorMessage);
    }
    if (records.isEmpty()) {
        setError(errorMessage, QStringLiteral("当前筛选结果没有可导出的报文"));
        return false;
    }
    if (format == Format::Json) {
        QJsonArray array;
        for (const ProtocolFrameRecord &record : records)
            array.append(frameJson(record));
        return saveBytes(path, QJsonDocument(array).toJson(QJsonDocument::Indented),
                         errorMessage);
    }
    QByteArray output;
    for (const ProtocolFrameRecord &record : records) {
        output += QStringLiteral("[%1] [%2] [%3/%4] %5  %6")
                      .arg(timestamp(record.observedAtUtc), record.direction,
                           record.channelId, record.sessionId, record.functionLabel,
                           QString::fromLatin1(record.rawBytes.toHex(' ').toUpper()))
                      .toUtf8();
        output += '\n';
    }
    return saveBytes(path, output, errorMessage);
}

bool CommunicationLogExporter::formatFromName(const QString &name, Format *format)
{
    if (!format)
        return false;
    const QString normalized = name.trimmed().toLower();
    if (normalized == QStringLiteral("txt") || normalized == QStringLiteral("text"))
        *format = Format::Text;
    else if (normalized == QStringLiteral("json"))
        *format = Format::Json;
    else if (normalized == QStringLiteral("pcap"))
        *format = Format::Pcap;
    else if (normalized == QStringLiteral("pcapng"))
        *format = Format::PcapNg;
    else
        return false;
    return true;
}
