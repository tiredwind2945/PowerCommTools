#include "communicationlogreader.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QRegularExpression>
#include <QSet>

#include <cmath>
#include <limits>

namespace {
class Reader final
{
public:
    explicit Reader(const CommunicationLogReader::Limits &limits) : m_limits(limits) {}

    CommunicationLogReader::Result read(const QString &path)
    {
        if (m_limits.maximumInputBytes < 1 || m_limits.maximumRecords < 0
            || m_limits.maximumLineBytes < 1 || m_limits.maximumParts < 0) {
            fail(QStringLiteral("Invalid communication log reader limits"));
            return m_result;
        }
        QFileInfo info(path);
        if (info.isDir())
            info.setFile(QDir(info.absoluteFilePath()).filePath(QStringLiteral("session.json")));
        m_result.sourcePath = info.absoluteFilePath();
        bool ok = false;
        if (info.suffix().compare(QStringLiteral("jsonl"), Qt::CaseInsensitive) == 0) {
            ok = readLines(info.absoluteFilePath());
            m_result.snapshot.kind = QStringLiteral("snapshot");
            m_result.sourceDescription = QStringLiteral("JSONL part: %1; only this file is included")
                .arg(info.fileName());
        } else {
            QByteArray bytes;
            QJsonObject document;
            if (readBytes(info.absoluteFilePath(), bytes) && parseObject(bytes, document)) {
                if (document.contains(QStringLiteral("format")))
                    ok = readSession(info, document);
                else
                    ok = readSnapshot(document);
            }
        }
        if (ok) {
            m_result.success = true;
        } else {
            // 不向调用者暴露半份日志，失败时不得替换当前离线文档。
            m_result.snapshot = {};
            m_result.recordingSummary.clear();
        }
        return m_result;
    }

    CommunicationLogReader::Result readPartPage(const QString &path, qint64 offset)
    {
        const QFileInfo info(path);
        m_result.sourcePath = info.absoluteFilePath();
        if (info.suffix().compare(QStringLiteral("jsonl"), Qt::CaseInsensitive) != 0
            || offset < 0 || m_limits.maximumInputBytes < 1 || m_limits.maximumRecords < 1
            || m_limits.maximumLineBytes < 1) {
            fail(QStringLiteral("Invalid JSONL page request"));
            return m_result;
        }
        m_result.pagedPart = true;
        m_result.pageStart = offset;
        m_result.pageFileSize = info.size();
        m_result.pageFileModified = info.lastModified();
        m_result.snapshot.kind = QStringLiteral("snapshot");
        if (!readLines(info.absoluteFilePath(), true, offset)) {
            m_result.snapshot = {};
            return m_result;
        }
        const QFileInfo after(info.absoluteFilePath());
        if (after.size() != m_result.pageFileSize || after.lastModified() != m_result.pageFileModified) {
            m_result.snapshot = {};
            fail(QStringLiteral("JSONL part changed while reading"));
            return m_result;
        }
        m_result.sourceDescription = QStringLiteral("JSONL part: %1; byte range %2–%3; only this page is included")
            .arg(info.fileName()).arg(offset).arg(offset + m_inputBytes);
        m_result.snapshot.context = {{QStringLiteral("scope"), QStringLiteral("jsonl-part-page")},
            {QStringLiteral("pageStartByte"), QString::number(offset)},
            {QStringLiteral("pageEndByte"), QString::number(offset + m_inputBytes)},
            {QStringLiteral("pageSourceSize"), QString::number(m_result.pageFileSize)},
            {QStringLiteral("pageSourceModified"), m_result.pageFileModified.toUTC().toString(Qt::ISODateWithMs)},
            {QStringLiteral("hasNextPage"), m_result.pageNext >= 0}};
        m_result.success = true;
        return m_result;
    }

private:
    bool fail(const QString &message)
    {
        if (m_result.error.isEmpty())
            m_result.error = m_location.isEmpty() ? message : m_location + QStringLiteral(": ") + message;
        return false;
    }

    bool readBytes(const QString &path, QByteArray &bytes)
    {
        m_location = path;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
            return fail(file.errorString());
        if (file.size() > m_limits.maximumInputBytes - m_inputBytes)
            return fail(QStringLiteral("Communication log input size limit exceeded"));
        bytes = file.read(m_limits.maximumInputBytes - m_inputBytes + 1);
        if (file.error() != QFileDevice::NoError)
            return fail(file.errorString());
        m_inputBytes += bytes.size();
        return m_inputBytes <= m_limits.maximumInputBytes
            || fail(QStringLiteral("Communication log input size limit exceeded"));
    }

    bool parseObject(const QByteArray &bytes, QJsonObject &object)
    {
        QJsonParseError error;
        const auto document = QJsonDocument::fromJson(bytes, &error);
        if (error.error != QJsonParseError::NoError)
            return fail(QStringLiteral("Invalid JSON at byte %1: %2").arg(error.offset).arg(error.errorString()));
        if (!document.isObject())
            return fail(QStringLiteral("Expected a JSON object"));
        object = document.object();
        return true;
    }

    bool string(const QJsonObject &object, const char *key, QString &target, bool nonempty = false)
    {
        const auto value = object.value(QLatin1String(key));
        if (!value.isString())
            return fail(QStringLiteral("Expected string field: %1").arg(QLatin1String(key)));
        target = value.toString();
        return !nonempty || !target.trimmed().isEmpty()
            || fail(QStringLiteral("Empty required field: %1").arg(QLatin1String(key)));
    }

    bool integer(const QJsonObject &object, const char *key, qint64 minimum,
                 qint64 maximum, qint64 &target)
    {
        const auto value = object.value(QLatin1String(key));
        const double number = value.toDouble(std::numeric_limits<double>::quiet_NaN());
        if (!value.isDouble() || !std::isfinite(number) || std::floor(number) != number
            || number < double(minimum) || number > double(maximum))
            return fail(QStringLiteral("Invalid integer field: %1").arg(QLatin1String(key)));
        target = value.toInteger();
        if (target < minimum || target > maximum || double(target) != number)
            return fail(QStringLiteral("Integer out of range: %1").arg(QLatin1String(key)));
        return true;
    }

    bool integer(const QJsonObject &object, const char *key, int minimum, int maximum, int &target)
    {
        qint64 number = 0;
        if (!integer(object, key, qint64(minimum), qint64(maximum), number))
            return false;
        target = int(number);
        return true;
    }

    bool boolean(const QJsonObject &object, const char *key, bool &target)
    {
        const auto value = object.value(QLatin1String(key));
        if (!value.isBool())
            return fail(QStringLiteral("Expected boolean field: %1").arg(QLatin1String(key)));
        target = value.toBool();
        return true;
    }

    bool unsignedString(const QJsonValue &value, quint64 &target)
    {
        if (!value.isString())
            return fail(QStringLiteral("Record identifiers must be decimal strings"));
        const QString text = value.toString();
        if (text.isEmpty() || (text.size() > 1 && text.front() == QLatin1Char('0')))
            return fail(QStringLiteral("Invalid record identifier"));
        for (const QChar digit : text) {
            if (digit < QLatin1Char('0') || digit > QLatin1Char('9'))
                return fail(QStringLiteral("Invalid record identifier"));
        }
        bool ok = false;
        target = text.toULongLong(&ok);
        return (ok && target != 0) || fail(QStringLiteral("Record identifier is zero or exceeds 64 bits"));
    }

    bool date(const QJsonObject &object, const char *key, QDateTime &target, bool allowEmpty)
    {
        QString text;
        if (!string(object, key, text))
            return false;
        if (text.isEmpty() && allowEmpty) {
            target = {};
            return true;
        }
        target = QDateTime::fromString(text, Qt::ISODateWithMs);
        // 没有 UTC/偏移量的文本不能借用分析机时区补造采集时间。
        const auto zone = QRegularExpression(QStringLiteral("(?:Z|[+-]\\d{2}:\\d{2})$"));
        if (!target.isValid() || !zone.match(text).hasMatch())
            return fail(QStringLiteral("Invalid timestamp field: %1").arg(QLatin1String(key)));
        target = target.toUTC();
        return true;
    }

    template<typename Record>
    bool common(const QJsonObject &object, Record &record, QSet<quint64> &sequences)
    {
        if (m_records >= m_limits.maximumRecords)
            return fail(QStringLiteral("Communication log record limit exceeded"));
        if (!unsignedString(object.value(QStringLiteral("sequence")), record.sequence))
            return false;
        if (sequences.contains(record.sequence))
            return fail(QStringLiteral("Duplicate record sequence: %1").arg(record.sequence));
        sequences.insert(record.sequence);
        ++m_records;
        QString offset;
        if (!string(object, "monotonicOffsetUs", offset))
            return false;
        bool ok = false;
        record.monotonicOffsetUs = offset.toLongLong(&ok);
        if (!ok || record.monotonicOffsetUs < -1 || QString::number(record.monotonicOffsetUs) != offset)
            return fail(QStringLiteral("Invalid monotonicOffsetUs"));
        if (!date(object, "observedAtUtc", record.observedAtUtc, true)
            || !string(object, "timestampSource", record.timestampSource)
            || !string(object, "monotonicSource", record.monotonicSource)
            || !string(object, "monotonicClock", record.monotonicClock)
            || !string(object, "protocol", record.protocol, true)
            || !string(object, "channelId", record.channelId, true)
            || !string(object, "sessionId", record.sessionId)
            || !string(object, "localEndpoint", record.localEndpoint)
            || !string(object, "remoteEndpoint", record.remoteEndpoint)
            || !string(object, "summary", record.summary)
            || !string(object, "correlationId", record.correlationId))
            return false;
        if (!object.value(QStringLiteral("metadata")).isObject())
            return fail(QStringLiteral("Expected metadata object"));
        record.metadata = object.value(QStringLiteral("metadata")).toObject().toVariantMap();
        return true;
    }

    bool event(const QJsonObject &object)
    {
        CommunicationEventRecord record;
        if (!common(object, record, m_eventSequences)
            || !string(object, "severity", record.severity, true)
            || !string(object, "categoryKey", record.categoryKey, true)
            || !string(object, "categoryLabel", record.categoryLabel)
            || !string(object, "detail", record.detail)
            || !string(object, "sourceText", record.sourceText))
            return false;
        if (record.summary.trimmed().isEmpty())
            return fail(QStringLiteral("Event summary is empty"));
        const auto related = object.value(QStringLiteral("relatedFrameIds"));
        if (!related.isArray())
            return fail(QStringLiteral("Expected relatedFrameIds array"));
        QSet<quint64> relatedIds;
        for (const auto &value : related.toArray()) {
            quint64 id = 0;
            if (!unsignedString(value, id))
                return false;
            if (relatedIds.contains(id))
                return fail(QStringLiteral("Duplicate related frame identifier"));
            relatedIds.insert(id);
            record.relatedFrameIds.append(id);
        }
        m_result.snapshot.events.append(std::move(record));
        return true;
    }

    bool frame(const QJsonObject &object)
    {
        ProtocolFrameRecord record;
        QString hex;
        if (!common(object, record, m_frameSequences)
            || !string(object, "direction", record.direction)
            || !string(object, "layerKey", record.layerKey, true)
            || !string(object, "layerLabel", record.layerLabel)
            || !string(object, "functionKey", record.functionKey, true)
            || !string(object, "functionLabel", record.functionLabel)
            || !string(object, "rawHex", hex)
            || !string(object, "parseState", record.parseState)
            || !string(object, "parseError", record.parseError)
            || !integer(object, "originalByteCount", 0, std::numeric_limits<int>::max(), record.originalByteCount)
            || !integer(object, "captureLinkType", -1, 0xffff, record.captureLinkType)
            || !boolean(object, "fullDataAvailable", record.fullDataAvailable))
            return false;
        if (record.direction.compare(QStringLiteral("RX"), Qt::CaseInsensitive) != 0
            && record.direction.compare(QStringLiteral("TX"), Qt::CaseInsensitive) != 0
            && record.direction.compare(QStringLiteral("Unknown"), Qt::CaseInsensitive) != 0)
            return fail(QStringLiteral("Invalid frame direction"));
        const auto validHex = QRegularExpression(QStringLiteral("^(?:[0-9a-fA-F]{2}(?: ?[0-9a-fA-F]{2})*)?$"));
        if (!validHex.match(hex).hasMatch())
            return fail(QStringLiteral("Invalid rawHex"));
        record.rawBytes = QByteArray::fromHex(hex.toLatin1());
        if ((record.fullDataAvailable && record.rawBytes.isEmpty())
            || (record.originalByteCount > 0 && record.originalByteCount < record.rawBytes.size()))
            return fail(QStringLiteral("Invalid original frame length"));
        const auto fields = object.value(QStringLiteral("fields"));
        if (!fields.isArray())
            return fail(QStringLiteral("Expected fields array"));
        for (const auto &value : fields.toArray()) {
            if (!value.isObject())
                return fail(QStringLiteral("Expected protocol field object"));
            const auto source = value.toObject();
            ProtocolFieldRecord field;
            if (!string(source, "name", field.name)
                || !string(source, "value", field.value)
                || !string(source, "description", field.description)
                || !integer(source, "depth", 0, std::numeric_limits<int>::max(), field.depth)
                || !integer(source, "byteOffset", -1, std::numeric_limits<int>::max(), field.byteOffset)
                || !integer(source, "byteLength", 0, std::numeric_limits<int>::max(), field.byteLength)
                || !boolean(source, "valid", field.valid))
                return false;
            record.fields.append(std::move(field));
        }
        m_result.snapshot.frames.append(std::move(record));
        return true;
    }

    bool readSnapshot(const QJsonObject &document)
    {
        QString schema;
        int version = 0;
        if (!string(document, "schema", schema)
            || !integer(document, "version", 2, 2, version)
            || !string(document, "kind", m_result.snapshot.kind))
            return false;
        if (schema != QStringLiteral("powercomm.communication-log"))
            return fail(QStringLiteral("Unsupported communication log schema"));
        const auto &kind = m_result.snapshot.kind;
        if (kind != QStringLiteral("snapshot") && kind != QStringLiteral("events") && kind != QStringLiteral("frames"))
            return fail(QStringLiteral("Unsupported communication log kind"));
        if (!document.value(QStringLiteral("context")).isObject()
            || !document.value(QStringLiteral("events")).isArray()
            || !document.value(QStringLiteral("frames")).isArray())
            return fail(QStringLiteral("Expected context object and events/frames arrays"));
        const auto events = document.value(QStringLiteral("events")).toArray();
        const auto frames = document.value(QStringLiteral("frames")).toArray();
        if ((kind == QStringLiteral("events") && !frames.isEmpty())
            || (kind == QStringLiteral("frames") && !events.isEmpty()))
            return fail(QStringLiteral("Log records do not match document kind"));
        m_result.snapshot.context = document.value(QStringLiteral("context")).toObject().toVariantMap();
        for (const auto &value : events) {
            if (!value.isObject() || !event(value.toObject()))
                return fail(QStringLiteral("Invalid event record"));
        }
        for (const auto &value : frames) {
            if (!value.isObject() || !frame(value.toObject()))
                return fail(QStringLiteral("Invalid frame record"));
        }
        m_result.sourceDescription = QStringLiteral("Communication log v2 (%1); %2 events, %3 frames")
            .arg(kind).arg(events.size()).arg(frames.size());
        return true;
    }

    bool readLines(const QString &path, bool paged = false, qint64 offset = 0)
    {
        m_location = path;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
            return fail(file.errorString());
        if (!paged && file.size() > m_limits.maximumInputBytes - m_inputBytes)
            return fail(QStringLiteral("Communication log input size limit exceeded"));
        if (paged && (offset > file.size() || (offset > 0
                && (!file.seek(offset - 1) || file.read(1) != QByteArray("\n")))
                || !file.seek(offset)))
            return fail(QStringLiteral("Invalid or changed JSONL page boundary"));
        int lineNumber = 0;
        while (!file.atEnd()) {
            const qint64 lineStart = file.pos();
            if (paged && (m_records >= m_limits.maximumRecords || m_inputBytes >= m_limits.maximumInputBytes)) {
                m_result.pageNext = lineStart;
                break;
            }
            const auto line = file.readLine(qMin(m_limits.maximumLineBytes,
                m_limits.maximumInputBytes - m_inputBytes) + 1);
            ++lineNumber;
            m_location = QStringLiteral("%1:%2").arg(path).arg(lineNumber);
            if (file.error() != QFileDevice::NoError)
                return fail(file.errorString());
            if (paged && line.size() > m_limits.maximumInputBytes - m_inputBytes && m_records > 0) {
                m_result.pageNext = lineStart;
                break;
            }
            m_inputBytes += line.size();
            m_partBytes += line.size();
            if (line.size() > m_limits.maximumLineBytes || m_inputBytes > m_limits.maximumInputBytes)
                return fail(QStringLiteral("Communication log line/input size limit exceeded"));
            if (!line.endsWith('\n'))
                return fail(QStringLiteral("Truncated JSONL record (missing line terminator)"));
            QJsonObject object;
            if (!parseObject(line, object))
                return false;
            const auto kind = object.value(QStringLiteral("kind"));
            const auto record = object.value(QStringLiteral("record"));
            if (!kind.isString() || !record.isObject())
                return fail(QStringLiteral("Expected JSONL kind and record object"));
            if (kind.toString() == QStringLiteral("event")) {
                if (!event(record.toObject()))
                    return false;
            } else if (kind.toString() == QStringLiteral("frame")) {
                if (!frame(record.toObject()))
                    return false;
            } else {
                return fail(QStringLiteral("Unsupported JSONL record kind"));
            }
        }
        return true;
    }

    bool readSession(const QFileInfo &info, const QJsonObject &session)
    {
        QString format, protocol, directory;
        QDateTime started;
        int version = 0;
        if (!string(session, "format", format) || !integer(session, "version", 1, 1, version)
            || !string(session, "protocol", protocol) || !string(session, "directory", directory)
            || !date(session, "startedAtUtc", started, false))
            return false;
        if (format != QStringLiteral("powercomm.communication-log.recording"))
            return fail(QStringLiteral("Unsupported communication recording format"));
        bool finished = session.contains(QStringLiteral("finishedAtUtc"));
        if (session.contains(QStringLiteral("finished")) && !boolean(session, "finished", finished))
            return false;
        QString recordingError;
        if (session.contains(QStringLiteral("error")) && !string(session, "error", recordingError))
            return false;
        if (finished) {
            QDateTime ended;
            if (!date(session, "finishedAtUtc", ended, false))
                return false;
        }
        const QDir location(info.absolutePath());
        // 只读取摘要旁边的分卷；持久化的原开发机绝对路径不参与文件定位。
        const auto names = location.entryList({QStringLiteral("part-*.jsonl")}, QDir::Files, QDir::Name);
        if (names.size() > m_limits.maximumParts)
            return fail(QStringLiteral("Recording part limit exceeded"));
        QMap<int, QString> parts;
        const QRegularExpression pattern(QStringLiteral("^part-([0-9]{4,})\\.jsonl$"));
        for (const auto &name : names) {
            const auto match = pattern.match(name);
            bool ok = false;
            const int index = match.hasMatch() ? match.captured(1).toInt(&ok) : 0;
            if (!ok || index < 1 || parts.contains(index))
                return fail(QStringLiteral("Invalid or duplicate recording part number: %1").arg(name));
            parts.insert(index, name);
        }
        int expected = 1;
        for (auto it = parts.cbegin(); it != parts.cend(); ++it) {
            if (it.key() != expected++)
                return fail(QStringLiteral("Missing recording part before %1").arg(it.value()));
            if (!readLines(location.filePath(it.value())))
                return false;
        }
        m_location = info.absoluteFilePath();
        if (finished || session.contains(QStringLiteral("parts"))) {
            qint64 declaredParts = 0, lines = 0, bytes = 0, dropped = 0;
            if (!integer(session, "parts", 0, std::numeric_limits<int>::max(), declaredParts)
                || !integer(session, "lines", 0, std::numeric_limits<qint64>::max(), lines)
                || !integer(session, "bytes", 0, std::numeric_limits<qint64>::max(), bytes)
                || !integer(session, "dropped", 0, std::numeric_limits<qint64>::max(), dropped))
                return false;
            // 开始时写下的计数不会随每条记录更新；未停止的摘要只能作为历史快照。
            if (finished && (declaredParts != parts.size() || lines != m_records || bytes != m_partBytes))
                return fail(QStringLiteral("Recording parts, record count or byte count does not match session summary"));
        }
        if (finished || session.contains(QStringLiteral("summary"))) {
            QString summary;
            if (!string(session, "summary", summary))
                return false;
        }
        m_result.snapshot.kind = QStringLiteral("snapshot");
        m_result.recordingSummary = session.toVariantMap();
        m_result.sourceDescription = QStringLiteral("Recording: %1 parts, %2 records; %3")
            .arg(parts.size()).arg(m_records)
            .arg(finished ? QStringLiteral("stopped; see recording summary for loss/errors")
                          : QStringLiteral("unfinished recording; only present complete records are included"));
        return true;
    }

    CommunicationLogReader::Limits m_limits;
    CommunicationLogReader::Result m_result;
    QString m_location;
    qint64 m_inputBytes = 0;
    qint64 m_partBytes = 0;
    int m_records = 0;
    QSet<quint64> m_eventSequences;
    QSet<quint64> m_frameSequences;
};
} // namespace

CommunicationLogReader::Result CommunicationLogReader::read(const QString &path)
{
    return read(path, Limits{});
}

CommunicationLogReader::Result CommunicationLogReader::read(const QString &path, const Limits &limits)
{
    return Reader(limits).read(path);
}

CommunicationLogReader::Result CommunicationLogReader::readPartPage(const QString &path, qint64 offset,
                                                                      const Limits &limits)
{
    return Reader(limits).readPartPage(path, offset);
}

CommunicationLogReader::Result CommunicationLogReader::readPartPage(const QString &path, qint64 offset)
{
    return readPartPage(path, offset, Limits{});
}
