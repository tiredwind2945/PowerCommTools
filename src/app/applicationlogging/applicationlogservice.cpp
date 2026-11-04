#include "applicationlogservice.h"

#include "applicationlogging.h"
#include "communicationlogcontroller.h"
#include "communicationlogexporter.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QSysInfo>
#include <QTemporaryDir>
#include <QThread>
#include <QtConcurrentRun>

#include <array>
#include <limits>
#include <utility>

namespace {

constexpr int maximumBundleFiles = 256;
constexpr qint64 maximumFileBytes = 64LL * 1024 * 1024;
constexpr qint64 maximumBundleBytes = 256LL * 1024 * 1024;
constexpr qint64 maximumRecordingBytes = 128LL * 1024 * 1024;
// 单个诊断包最多收录的通信来源数（见 docs/logging.md）。
constexpr int maximumCommunicationSources = 16;

struct CommunicationEvidence
{
    CommunicationLogSnapshot snapshot;
    QString protocol;
    QString recordingDirectory;
    bool recording = false;
    bool recordingFailed = false;
    QString recordingError;
    int recordingDropped = 0;
    QByteArray recordingMetadata;
    // 来源在调用方列表中的序号（1 起），与 skippedSources 使用同一套编号。
    int sourceIndex = 0;
};

struct FrozenFile
{
    QString path;
    QByteArray archiveName;
    qint64 size = 0;
    QDateTime modified;
    bool completeLines = false;
    int communicationIndex = -1;
    QByteArray frozenData;
    bool inlineSource = false;
};

struct ZipEntry
{
    QByteArray name;
    QString sourcePath;
    QByteArray inlineData;
    QDateTime modified;
    quint32 crc = 0;
    quint32 size = 0;
    quint32 offset = 0;
};

bool writeBytes(QIODevice *device, const QByteArray &bytes)
{
    return device->write(bytes) == bytes.size();
}

bool write16(QIODevice *device, quint16 value)
{
    const char bytes[] = {char(value & 0xff), char((value >> 8) & 0xff)};
    return device->write(bytes, sizeof(bytes)) == sizeof(bytes);
}

bool write32(QIODevice *device, quint32 value)
{
    const char bytes[] = {
        char(value & 0xff), char((value >> 8) & 0xff),
        char((value >> 16) & 0xff), char((value >> 24) & 0xff),
    };
    return device->write(bytes, sizeof(bytes)) == sizeof(bytes);
}

quint32 updateCrc32(quint32 crc, const QByteArray &data)
{
    for (const unsigned char byte : data) {
        crc ^= byte;
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xedb88320U & quint32(-qint32(crc & 1U)));
    }
    return crc;
}

quint16 dosDate(const QDateTime &dateTime)
{
    QDate date = dateTime.date();
    if (!date.isValid() || date.year() < 1980)
        date = QDate(1980, 1, 1);
    return quint16(((date.year() - 1980) << 9) | (date.month() << 5) | date.day());
}

quint16 dosTime(const QDateTime &dateTime)
{
    const QTime time = dateTime.time().isValid() ? dateTime.time() : QTime(0, 0);
    return quint16((time.hour() << 11) | (time.minute() << 5) | (time.second() / 2));
}

bool writeZip(const QString &path, QVector<ZipEntry> entries, QString *error)
{
    if (entries.size() > std::numeric_limits<quint16>::max()) {
        *error = ApplicationLogService::tr("Too many files for the diagnostic bundle.");
        return false;
    }
    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly)) {
        *error = output.errorString();
        return false;
    }

    constexpr quint16 utf8Flag = 0x0800;
    for (auto &entry : entries) {
        QFile source;
        qint64 sourceSize = entry.inlineData.size();
        if (!entry.sourcePath.isEmpty()) {
            source.setFileName(entry.sourcePath);
            if (!source.open(QIODevice::ReadOnly)) {
                *error = ApplicationLogService::tr("Could not read %1: %2")
                    .arg(QFileInfo(entry.sourcePath).fileName(), source.errorString());
                output.cancelWriting();
                return false;
            }
            sourceSize = source.size();
        }
        if (entry.name.size() > std::numeric_limits<quint16>::max()
            || sourceSize < 0 || sourceSize > std::numeric_limits<quint32>::max()
            || output.pos() > std::numeric_limits<quint32>::max()) {
            *error = ApplicationLogService::tr("The diagnostic bundle exceeds the ZIP format limits.");
            output.cancelWriting();
            return false;
        }
        quint32 crc = 0xffffffffU;
        if (source.isOpen()) {
            qint64 remaining = sourceSize;
            while (remaining > 0) {
                const QByteArray chunk = source.read(qMin<qint64>(remaining, 1024 * 1024));
                if (chunk.isEmpty()) {
                    *error = ApplicationLogService::tr("Could not read %1: %2")
                        .arg(QFileInfo(entry.sourcePath).fileName(), source.errorString());
                    output.cancelWriting();
                    return false;
                }
                crc = updateCrc32(crc, chunk);
                remaining -= chunk.size();
            }
            if (!source.seek(0)) {
                *error = source.errorString();
                output.cancelWriting();
                return false;
            }
        } else {
            crc = updateCrc32(crc, entry.inlineData);
        }
        entry.crc = crc ^ 0xffffffffU;
        entry.size = quint32(sourceSize);
        entry.offset = quint32(output.pos());
        if (!write32(&output, 0x04034b50) || !write16(&output, 20)
            || !write16(&output, utf8Flag) || !write16(&output, 0)
            || !write16(&output, dosTime(entry.modified))
            || !write16(&output, dosDate(entry.modified))
            || !write32(&output, entry.crc) || !write32(&output, entry.size)
            || !write32(&output, entry.size)
            || !write16(&output, quint16(entry.name.size()))
            || !write16(&output, 0) || !writeBytes(&output, entry.name)) {
            *error = output.errorString();
            output.cancelWriting();
            return false;
        }
        if (source.isOpen()) {
            qint64 remaining = sourceSize;
            while (remaining > 0) {
                const QByteArray chunk = source.read(qMin<qint64>(remaining, 1024 * 1024));
                if (chunk.isEmpty() || !writeBytes(&output, chunk)) {
                    *error = source.errorString().isEmpty()
                        ? output.errorString() : source.errorString();
                    output.cancelWriting();
                    return false;
                }
                remaining -= chunk.size();
            }
        } else if (!writeBytes(&output, entry.inlineData)) {
            *error = output.errorString();
            output.cancelWriting();
            return false;
        }
    }

    if (output.pos() > std::numeric_limits<quint32>::max()) {
        *error = ApplicationLogService::tr("The diagnostic bundle exceeds the ZIP format limits.");
        output.cancelWriting();
        return false;
    }
    const quint32 centralOffset = quint32(output.pos());
    for (const auto &entry : entries) {
        if (!write32(&output, 0x02014b50) || !write16(&output, 20)
            || !write16(&output, 20) || !write16(&output, utf8Flag)
            || !write16(&output, 0) || !write16(&output, dosTime(entry.modified))
            || !write16(&output, dosDate(entry.modified))
            || !write32(&output, entry.crc) || !write32(&output, entry.size)
            || !write32(&output, entry.size)
            || !write16(&output, quint16(entry.name.size()))
            || !write16(&output, 0) || !write16(&output, 0) || !write16(&output, 0)
            || !write16(&output, 0) || !write32(&output, 0)
            || !write32(&output, entry.offset) || !writeBytes(&output, entry.name)) {
            *error = output.errorString();
            output.cancelWriting();
            return false;
        }
    }
    const qint64 centralSize64 = output.pos() - centralOffset;
    if (centralSize64 > std::numeric_limits<quint32>::max()
        || !write32(&output, 0x06054b50) || !write16(&output, 0)
        || !write16(&output, 0) || !write16(&output, quint16(entries.size()))
        || !write16(&output, quint16(entries.size()))
        || !write32(&output, quint32(centralSize64))
        || !write32(&output, centralOffset) || !write16(&output, 0)) {
        *error = output.errorString().isEmpty()
            ? ApplicationLogService::tr("Could not finish the diagnostic bundle.")
            : output.errorString();
        output.cancelWriting();
        return false;
    }
    if (!output.commit()) {
        *error = output.errorString();
        return false;
    }
    return true;
}

QByteArray diagnosticManifest()
{
    QByteArray manifest;
    manifest += "PowerCommTools diagnostic bundle\n";
    manifest += "Generated (UTC): "
        + QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs).toUtf8() + '\n';
    manifest += "Application version: "
        + QCoreApplication::applicationVersion().toUtf8() + '\n';
    manifest += "Application name: " + QCoreApplication::applicationName().toUtf8() + '\n';
    manifest += "Qt version: " + QByteArray(qVersion()) + '\n';
    manifest += "Operating system: " + QSysInfo::prettyProductName().toUtf8() + '\n';
    manifest += "\nThis bundle contains process logs and explicitly supplied communication-log "
                "snapshots and recordings. It does not collect application settings or source documents. "
                "Communication snapshots include retained and pending records, independently of "
                "display filters. Collection and recording continue during export. Process logs "
                "and recordings may omit queued writes and data after the frozen file boundary; "
                "recording JSONL files include complete lines only. See manifest.json for exact "
                "boundaries, omissions and recording state. These are protocol observations, "
                "not evidence of network packet capture.\n";
    return manifest;
}

bool isManagedLogName(const QString &name)
{
    static const QRegularExpression pattern(
        QStringLiteral("^\\d{8}.*\\.log(?:\\.\\d+)?$"));
    return pattern.match(name).hasMatch();
}

bool isLinkLike(const QFileInfo &info)
{
    if (info.isSymbolicLink())
        return true;
#ifdef Q_OS_WIN
    return info.isJunction();
#else
    return false;
#endif
}

bool hasLinkedAncestor(const QString &path)
{
    QFileInfo current(QDir::cleanPath(QFileInfo(path).absoluteFilePath()));
    while (true) {
        if (isLinkLike(current))
            return true;
        const QString parent = current.absolutePath();
        if (parent == current.absoluteFilePath())
            return false;
        current.setFile(parent);
    }
}

QString collectDiagnosticBundle(const QString &target, const QString &logDirectory,
                               const QVector<CommunicationEvidence> &communication,
                               const QByteArray &description, QJsonObject manifest)
{
    QTemporaryDir staging;
    if (!staging.isValid())
        return ApplicationLogService::tr("Could not create a temporary diagnostic directory.");
    QVector<FrozenFile> files;
    qint64 totalBytes = 0;
    QString error;
    const auto reserveFile = [&](qint64 size) {
        if (size < 0 || size > maximumFileBytes
            || totalBytes + size > maximumBundleBytes
            || files.size() + communication.size() + 3 > maximumBundleFiles) {
            error = ApplicationLogService::tr(
                "Diagnostic bundle limits exceeded (256 files, 64 MiB per file, 256 MiB total). "
                "Save the recording separately or select a smaller recording.");
            return false;
        }
        totalBytes += size;
        return true;
    };
    const auto addFile = [&](const QFileInfo &info, const QByteArray &name,
                             bool completeLines, int communicationIndex = -1) {
        if (!info.isFile() || hasLinkedAncestor(info.absoluteFilePath())) {
            error = ApplicationLogService::tr("Diagnostic source is unavailable or is a link: %1")
                .arg(info.fileName());
            return false;
        }
        if (!reserveFile(info.size()))
            return false;
        files.append({info.absoluteFilePath(), name, info.size(), info.lastModified(),
                      completeLines, communicationIndex});
        return true;
    };

    const QDir root(logDirectory);
    if (hasLinkedAncestor(root.absolutePath()))
        return ApplicationLogService::tr("The diagnostic log directory must not be a link.");
    const std::array<QString, 3> subdirectories = {
        QStringLiteral("system"), QStringLiteral("communication"), QStringLiteral("performance")};
    for (const QString &subdirectory : subdirectories) {
        const QString directoryPath = root.filePath(subdirectory);
        if (hasLinkedAncestor(directoryPath))
            return ApplicationLogService::tr("The diagnostic log directory must not be a link.");
        for (const QFileInfo &info : QDir(directoryPath).entryInfoList(
                 QDir::Files | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System, QDir::Name)) {
            if (isManagedLogName(info.fileName())
                && !addFile(info, QStringLiteral("logs/%1/%2").arg(subdirectory, info.fileName()).toUtf8(), false))
                return error;
        }
    }
    QJsonArray communicationManifest;
    static const QRegularExpression partPattern(QStringLiteral("^part-\\d{4,}\\.jsonl$"));
    for (int index = 0; index < communication.size(); ++index) {
        const auto &evidence = communication.at(index);
        if (evidence.snapshot.events.size() + evidence.snapshot.frames.size() > 200000)
            return ApplicationLogService::tr("The communication snapshot exceeds the 200000 record offline reading limit.");
        const QString prefix = QStringLiteral("communication/%1/").arg(index + 1, 3, 10, QLatin1Char('0'));
        QJsonObject recording{{QStringLiteral("active"), evidence.recording},
                              {QStringLiteral("failed"), evidence.recordingFailed},
                              {QStringLiteral("error"), evidence.recordingError},
                              {QStringLiteral("droppedRecords"), evidence.recordingDropped},
                              {QStringLiteral("present"), !evidence.recordingDirectory.isEmpty()},
                              {QStringLiteral("metadataSource"), QStringLiteral("recorder-memory-snapshot")},
                              {QStringLiteral("boundary"), QStringLiteral("frozen-file-size-complete-jsonl-lines-no-flush")}};
        if (!evidence.recordingDirectory.isEmpty()) {
            const QDir recordingRoot(evidence.recordingDirectory);
            if (!recordingRoot.isAbsolute() || !recordingRoot.exists()
                || hasLinkedAncestor(recordingRoot.absolutePath()))
                return ApplicationLogService::tr("The communication recording directory is unavailable or is a link.");
            const QString sessionPath = recordingRoot.filePath(QStringLiteral("session.json"));
            if (hasLinkedAncestor(sessionPath))
                return ApplicationLogService::tr("The recording session metadata path must not be a link.");
            const QByteArray sessionBytes = evidence.recordingMetadata;
            QJsonParseError sessionError;
            const auto sessionObject = QJsonDocument::fromJson(sessionBytes, &sessionError).object();
            if (sessionBytes.size() > 1024 * 1024
                || sessionError.error != QJsonParseError::NoError
                || sessionObject.value(QStringLiteral("format")).toString() != QStringLiteral("powercomm.communication-log.recording")
                || sessionObject.value(QStringLiteral("version")).toInt() != 1)
                return ApplicationLogService::tr("The recording session metadata is invalid or changed during export.");
            if (!reserveFile(sessionBytes.size()))
                return error;
            // Metadata was frozen from the recorder's value cache at the request.
            // Do not open session.json: Windows readers can block its atomic commit.
            // A finished session already drained; unfinished counts remain advisory.
            files.append({sessionPath, (prefix + QStringLiteral("recording/session.json")).toUtf8(),
                sessionBytes.size(), QDateTime::currentDateTime(), false, index, sessionBytes, true});
            qint64 recordingBytes = sessionBytes.size();
            int partIndex = 0;
            for (const QFileInfo &info : recordingRoot.entryInfoList(
                     QDir::Files | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System, QDir::Name)) {
                if (!partPattern.match(info.fileName()).hasMatch())
                    continue;
                recordingBytes += info.size();
                if (recordingBytes > maximumRecordingBytes)
                    return ApplicationLogService::tr(
                        "The recording exceeds the 128 MiB offline reading limit. Save it separately or select a smaller recording.");
                ++partIndex;
                // The fixed recorder filename grammar contains only a part number;
                // preserving it also preserves gaps needed by offline diagnosis.
                const QByteArray name = (prefix + QStringLiteral("recording/") + info.fileName()).toUtf8();
                if (!addFile(info, name, true, index))
                    return error;
            }
            recording.insert(QStringLiteral("partsAtFreeze"), partIndex);
        }
        int truncatedFrames = 0;
        for (const auto &frame : evidence.snapshot.frames)
            truncatedFrames += !frame.fullDataAvailable || frame.rawBytes.size() < frame.originalByteCount;
        communicationManifest.append(QJsonObject{
            {QStringLiteral("index"), index + 1}, {QStringLiteral("sourceIndex"), evidence.sourceIndex},
            {QStringLiteral("protocol"), evidence.protocol},
            {QStringLiteral("snapshot"), QJsonObject{
                {QStringLiteral("path"), prefix + QStringLiteral("snapshot.json")},
                {QStringLiteral("boundary"), QStringLiteral("all-retained-and-pending-at-request")},
                {QStringLiteral("events"), evidence.snapshot.events.size()},
                {QStringLiteral("frames"), evidence.snapshot.frames.size()},
                {QStringLiteral("truncatedFrames"), truncatedFrames},
                {QStringLiteral("context"), QJsonObject::fromVariantMap(evidence.snapshot.context)}}},
            {QStringLiteral("recording"), recording}});
    }
    manifest.insert(QStringLiteral("filesFrozenAtUtc"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
    QVector<ZipEntry> entries;
    const QDateTime generated = QDateTime::currentDateTime();
    entries.append({QByteArrayLiteral("diagnostics.txt"), {}, description, generated});
    for (int index = 0; index < communication.size(); ++index) {
        const QString path = staging.filePath(QStringLiteral("snapshot%1.json").arg(index));
        if (!CommunicationLogExporter::writeSnapshot(communication.at(index).snapshot, path,
                CommunicationLogExporter::Format::Json, &error))
            return ApplicationLogService::tr("Could not encode communication snapshot %1: %2").arg(index + 1).arg(error);
        const QFileInfo info(path);
        if (info.size() > maximumFileBytes || totalBytes + info.size() > maximumBundleBytes)
            return ApplicationLogService::tr("The communication snapshot exceeds the diagnostic bundle size limits.");
        totalBytes += info.size();
        entries.append({QStringLiteral("communication/%1/snapshot.json")
                            .arg(index + 1, 3, 10, QLatin1Char('0')).toUtf8(), path, {}, generated});
    }
    QJsonArray fileManifest;
    QVector<int> recordingRecords(communication.size());
    for (int index = 0; index < files.size(); ++index) {
        const auto &file = files.at(index);
        // Read each source once into a private staging file. ZIP's CRC pass and data
        // pass must see identical bytes even while the live logs continue growing.
        if (hasLinkedAncestor(file.path))
            return ApplicationLogService::tr("A diagnostic source changed into a link during export.");
        QFile input(file.path);
        QFile staged(staging.filePath(QStringLiteral("file%1").arg(index)));
        if ((!file.inlineSource && !input.open(QIODevice::ReadOnly)) || !staged.open(QIODevice::WriteOnly))
            return ApplicationLogService::tr("Could not read or stage diagnostic source: %1").arg(QFileInfo(file.path).fileName());
        if (file.inlineSource && staged.write(file.frozenData) != file.frozenData.size())
            return staged.errorString();
        qint64 remaining = file.inlineSource ? 0 : file.size;
        qint64 lastLineEnd = 0;
        qint64 lineBytes = 0;
        while (remaining > 0) {
            const QByteArray chunk = input.read(qMin<qint64>(remaining, 1024 * 1024));
            if (chunk.isEmpty() || staged.write(chunk) != chunk.size())
                return ApplicationLogService::tr("A diagnostic source was truncated or could not be copied: %1")
                    .arg(QFileInfo(file.path).fileName());
            const qsizetype newline = chunk.lastIndexOf('\n');
            if (newline >= 0)
                lastLineEnd = file.size - remaining + newline + 1;
            if (file.completeLines) {
                qsizetype start = 0;
                for (qsizetype end = chunk.indexOf('\n'); end >= 0; end = chunk.indexOf('\n', start)) {
                    lineBytes += end - start + 1;
                    if (lineBytes > 16LL * 1024 * 1024
                        || ++recordingRecords[file.communicationIndex] > 200000)
                        return ApplicationLogService::tr("The recording exceeds the offline reading limits. Save it separately.");
                    lineBytes = 0;
                    start = end + 1;
                }
                lineBytes += chunk.size() - start;
                if (lineBytes > 16LL * 1024 * 1024)
                    return ApplicationLogService::tr("A recording line exceeds the offline reading limit. Save it separately.");
            }
            remaining -= chunk.size();
        }
        const qint64 included = file.completeLines ? lastLineEnd : file.size;
        if (file.completeLines && !staged.resize(included))
            return staged.errorString();
        staged.close();
        entries.append({file.archiveName, staged.fileName(), {}, file.modified});
        fileManifest.append(QJsonObject{{QStringLiteral("path"), QString::fromUtf8(file.archiveName)},
            {QStringLiteral("sourceFileName"), QFileInfo(file.path).fileName()},
            {QStringLiteral("sourceBytesAtFreeze"), QString::number(file.size)},
            {QStringLiteral("includedBytes"), QString::number(included)},
            {QStringLiteral("omittedBytesAtFreeze"), QString::number(file.size - included)},
            {QStringLiteral("additionalBytesObservedAfterFreeze"), QString::number(qMax<qint64>(0,
                (file.inlineSource ? file.size : input.size()) - file.size))},
            {QStringLiteral("sourceKind"), file.inlineSource ? QStringLiteral("recorder-metadata-snapshot") : QStringLiteral("file")},
            {QStringLiteral("completeLinesOnly"), file.completeLines}});
    }
    manifest.insert(QStringLiteral("communicationLogs"), communicationManifest);
    manifest.insert(QStringLiteral("files"), fileManifest);
    manifest.insert(QStringLiteral("limits"), QJsonObject{
        {QStringLiteral("files"), maximumBundleFiles}, {QStringLiteral("fileBytes"), QString::number(maximumFileBytes)},
        {QStringLiteral("totalBytes"), QString::number(maximumBundleBytes)},
        {QStringLiteral("recordingBytes"), QString::number(maximumRecordingBytes)}});
    entries.append({QByteArrayLiteral("manifest.json"), {}, QJsonDocument(manifest).toJson(QJsonDocument::Indented), generated});
    qint64 archiveBytes = 22; // End record plus both ZIP headers for each stored entry.
    for (const auto &entry : entries)
        archiveBytes += 76 + 2 * entry.name.size()
            + (entry.sourcePath.isEmpty() ? entry.inlineData.size() : QFileInfo(entry.sourcePath).size());
    if (archiveBytes > maximumBundleBytes)
        return ApplicationLogService::tr("The diagnostic bundle exceeds 256 MiB. Save the recording separately.");
    writeZip(target, entries, &error);
    return error;
}

} // namespace

ApplicationLogService::ApplicationLogService(QObject *parent)
    : ApplicationLogService(PowerCommTools::Logging::applicationLogDirectory(), parent)
{
}

ApplicationLogService::ApplicationLogService(QString logDirectory, QObject *parent)
    : QObject(parent), m_logDirectory(QDir::cleanPath(std::move(logDirectory)))
{
    connect(&m_exportWatcher, &QFutureWatcher<QString>::finished, this, [this] {
        const QString error = m_exportWatcher.result();
        setErrorString(error);
        m_busy = false;
        emit busyChanged();
        emit diagnosticBundleFinished(error.isEmpty(), error);
    });
}

QString ApplicationLogService::qtVersion() const
{
    return QString::fromLatin1(qVersion());
}

void ApplicationLogService::setErrorString(const QString &error)
{
    if (m_errorString == error)
        return;
    m_errorString = error;
    emit errorStringChanged();
}

bool ApplicationLogService::openLogDirectory()
{
    QDir directory;
    if (!directory.mkpath(m_logDirectory)) {
        setErrorString(tr("Could not create the log directory."));
        return false;
    }
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(m_logDirectory))) {
        setErrorString(tr("The operating system could not open the log directory."));
        return false;
    }
    setErrorString({});
    return true;
}

bool ApplicationLogService::exportDiagnosticBundle(const QUrl &target,
                                                    const QList<QObject *> &communicationLogs)
{
    if (m_busy) {
        setErrorString(tr("A diagnostic bundle export is already running."));
        return false;
    }
    if (!target.isLocalFile() || target.toLocalFile().isEmpty()) {
        setErrorString(tr("Select a local ZIP file."));
        return false;
    }

    // 多连接场景下已保存的连接可能远多于实际在用的数量：来源数量超限时
    // 优先收录有记录的连接、用空来源补足名额，其余写进清单的 skippedSources，
    // 而不是让整份诊断包导不出来。
    QVector<CommunicationLogController *> sources;
    QSet<CommunicationLogController *> seen;
    for (QObject *source : communicationLogs) {
        auto *controller = qobject_cast<CommunicationLogController *>(source);
        if (!controller || controller->thread() != QThread::currentThread()) {
            setErrorString(tr("A communication diagnostic source is unavailable or belongs to another thread."));
            return false;
        }
        if (seen.contains(controller))
            continue;
        seen.insert(controller);
        sources.append(controller);
    }

    // 待刷新队列与连续录制同样属于真实证据：连接刚收到报文（尚未落表）
    // 或日志被清空但留有录制时，不能按“空来源”处理。
    const auto hasRecords = [](const CommunicationLogController *controller) {
        return controller->eventTotalCount() + controller->frameTotalCount()
            + controller->pendingEventCount() + controller->pendingFrameCount() > 0
            || controller->recording() || !controller->recordingDirectory().isEmpty();
    };
    QVector<CommunicationLogController *> selected = sources;
    QJsonArray skippedSources;
    if (sources.size() > maximumCommunicationSources) {
        QVector<CommunicationLogController *> withRecords;
        QVector<CommunicationLogController *> empty;
        for (auto *controller : sources) {
            if (hasRecords(controller))
                withRecords.append(controller);
            else
                empty.append(controller);
        }
        selected = withRecords.mid(0, maximumCommunicationSources);
        if (selected.size() < maximumCommunicationSources)
            selected += empty.mid(0, maximumCommunicationSources - selected.size());
        const QSet<CommunicationLogController *> included(selected.begin(), selected.end());
        for (int index = 0; index < sources.size(); ++index) {
            if (included.contains(sources.at(index)))
                continue;
            skippedSources.append(QJsonObject{
                {QStringLiteral("sourceIndex"), index + 1},
                {QStringLiteral("protocol"), sources.at(index)->protocolDisplayName()},
                {QStringLiteral("reason"), QStringLiteral("source-limit")}});
        }
    }

    QVector<CommunicationEvidence> evidence;
    evidence.reserve(selected.size());
    for (auto *controller : selected) {
        evidence.append({controller->diagnosticSnapshot(), controller->protocolDisplayName(),
            controller->recordingDirectory(), controller->recording(), controller->recordingFailed(),
            controller->recordingError(), controller->recordingDroppedCount(),
            controller->recordingSessionMetadata(), int(sources.indexOf(controller)) + 1});
    }

    QString path = target.toLocalFile();
    if (!path.endsWith(QStringLiteral(".zip"), Qt::CaseInsensitive))
        path += QStringLiteral(".zip");
    const QByteArray description = diagnosticManifest();
    const QJsonObject manifest{
        {QStringLiteral("schema"), QStringLiteral("powercomm.diagnostic-bundle")},
        {QStringLiteral("version"), 2},
        {QStringLiteral("requestedAtUtc"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)},
        {QStringLiteral("applicationName"), QCoreApplication::applicationName()},
        {QStringLiteral("applicationVersion"), QCoreApplication::applicationVersion()},
        {QStringLiteral("qtVersion"), QString::fromLatin1(qVersion())},
        {QStringLiteral("operatingSystem"), QSysInfo::prettyProductName()},
        {QStringLiteral("processLogBoundary"), QStringLiteral("frozen-file-size-no-writer-flush")},
        {QStringLiteral("collectionContinues"), true},
        // 来源编号与 communicationLogs[].sourceIndex 一致；被省略的来源在这里可查。
        {QStringLiteral("communicationSources"), QJsonObject{
            {QStringLiteral("limit"), maximumCommunicationSources},
            {QStringLiteral("requested"), sources.size()},
            {QStringLiteral("included"), evidence.size()},
            {QStringLiteral("skipped"), skippedSources}}}};
    // Freeze QObject-owned values here; workers never retain a controller. File
    // enumeration, JSON encoding and bounded copies all run in the background.
    m_busy = true;
    emit busyChanged();
    setErrorString({});
    m_exportWatcher.setFuture(QtConcurrent::run([path, directory = m_logDirectory, evidence, description, manifest] {
        return collectDiagnosticBundle(path, directory, evidence, description, manifest);
    }));
    return true;
}
