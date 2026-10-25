#include "communicationlogrecorder.h"

#include "communicationlogjson.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QMutex>
#include <QMutexLocker>
#include <QPointer>
#include <QQueue>
#include <QThread>
#include <QWaitCondition>

#include <atomic>

namespace {

QString formatBytes(qint64 bytes)
{
    if (bytes >= 1024 * 1024)
        return QStringLiteral("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
    if (bytes >= 1024)
        return QStringLiteral("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    return QStringLiteral("%1 B").arg(bytes);
}

constexpr auto sessionFileName = "session.json";
constexpr auto recordingFormat = "powercomm.communication-log.recording";

} // namespace

/// 独立写盘线程：调用方只把已编码的行放入有界队列，磁盘 IO 与滚动分卷都在这里完成。
class CommunicationLogRecorder::Writer final : public QThread
{
public:
    Writer(CommunicationLogRecorder *owner, QString directory, qint64 maxPartBytes)
        : m_owner(owner)
        , m_directory(std::move(directory))
        , m_maxPartBytes(maxPartBytes)
    {
    }

    ~Writer() override
    {
        if (isRunning()) {
            requestStop();
            wait();
        }
    }

    void enqueue(QByteArray line)
    {
        QMutexLocker locker(&m_mutex);
        if (m_failed)
            return;
        if (m_queue.size() >= MaximumQueuedLines) {
            ++m_dropped;
            return;
        }
        m_queue.enqueue(std::move(line));
        m_condition.wakeOne();
    }

    void requestStop()
    {
        QMutexLocker locker(&m_mutex);
        m_stopRequested = true;
        m_condition.wakeAll();
    }

    quint64 lineCount() const { return m_lines.load(); }
    quint64 droppedCount() const { return m_dropped.load(); }
    qint64 bytesWritten() const { return m_totalBytes.load(); }
    int partCount() const { return m_partIndex.load(); }

    QString errorString() const
    {
        QMutexLocker locker(&m_mutex);
        return m_error;
    }

protected:
    void run() override
    {
        for (;;) {
            QByteArray line;
            {
                QMutexLocker locker(&m_mutex);
                while (m_queue.isEmpty() && !m_stopRequested)
                    m_condition.wait(&m_mutex);
                if (m_queue.isEmpty() && m_stopRequested)
                    break;
                line = m_queue.dequeue();
            }
            if (m_failed)
                continue;
            // 先按当前分卷大小滚动，再写入新行，保证任何分卷不超过阈值一次写入量级。
            if (m_file.isOpen() && m_partBytes.load() >= m_maxPartBytes) {
                m_file.close();
                m_file.setFileName(QString());
                m_partBytes = 0;
            }
            if (!m_file.isOpen() && !openNextPart())
                continue;
            if (!writeLine(line))
                continue;
        }
        if (m_file.isOpen())
            m_file.close();
    }

private:
    bool openNextPart()
    {
        const int index = m_partIndex.load() + 1;
        const QString path = QDir(m_directory)
            .filePath(QStringLiteral("part-%1.jsonl").arg(index, 4, 10, QLatin1Char('0')));
        m_file.setFileName(path);
        if (!m_file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            reportFailure(tr("无法写入录制文件 %1：%2").arg(path, m_file.errorString()));
            return false;
        }
        m_partIndex = index;
        m_partBytes = 0;
        return true;
    }

    bool writeLine(const QByteArray &line)
    {
        if (m_file.write(line) != line.size()) {
            reportFailure(tr("写入录制文件失败：%1").arg(m_file.errorString()));
            return false;
        }
        // 逐行落盘：现场断电或强杀进程时最多丢最后一行，而不是整块缓冲区。
        m_file.flush();
        m_partBytes = m_partBytes.load() + line.size();
        m_totalBytes = m_totalBytes.load() + line.size();
        ++m_lines;
        return true;
    }

    void reportFailure(const QString &message)
    {
        {
            QMutexLocker locker(&m_mutex);
            m_failed = true;
            if (m_error.isEmpty())
                m_error = message;
            // 失败后不再写盘，但继续排空队列，避免调用方阻塞在入队上。
            m_queue.clear();
        }
        const QPointer<CommunicationLogRecorder> guard(m_owner);
        QMetaObject::invokeMethod(m_owner, [guard, message] {
            if (guard)
                emit guard->failed(message);
        }, Qt::QueuedConnection);
    }

    CommunicationLogRecorder *m_owner = nullptr;
    QString m_directory;
    qint64 m_maxPartBytes = 16 * 1024 * 1024;

    mutable QMutex m_mutex;
    QWaitCondition m_condition;
    QQueue<QByteArray> m_queue;
    bool m_stopRequested = false;
    bool m_failed = false;
    QString m_error;

    QFile m_file;
    std::atomic_int m_partIndex{0};
    std::atomic<qint64> m_partBytes{0};
    std::atomic<qint64> m_totalBytes{0};
    std::atomic<quint64> m_lines{0};
    std::atomic<quint64> m_dropped{0};

    // 队列上限：按每秒数千条的高频流量也能吸收数秒抖动；满时丢弃并计数，
    // 不反压协议回调和 GUI 线程。
    static constexpr int MaximumQueuedLines = 100000;
};

CommunicationLogRecorder::CommunicationLogRecorder(QObject *parent)
    : QObject(parent)
{
}

CommunicationLogRecorder::~CommunicationLogRecorder()
{
    stop();
}

bool CommunicationLogRecorder::start(const QString &directory,
                                     const QString &protocolName,
                                     qint64 maxPartBytes, QString *errorMessage)
{
    const auto fail = [errorMessage](const QString &message) {
        if (errorMessage)
            *errorMessage = message;
        return false;
    };
    if (m_writer)
        return fail(tr("已有一段连续录制在进行，请先停止。"));

    const QString base = directory.trimmed();
    if (base.isEmpty())
        return fail(tr("录制目录为空，无法开始录制。"));
    if (!QDir().mkpath(base))
        return fail(tr("无法创建录制目录：%1").arg(base));

    const QString stamp = QDateTime::currentDateTime()
        .toString(QStringLiteral("yyyyMMdd-HHmmss"));
    QString sessionPath = QDir(base).filePath(QStringLiteral("rec-%1").arg(stamp));
    for (int suffix = 2; QDir(sessionPath).exists() && suffix < 100; ++suffix)
        sessionPath = QDir(base).filePath(QStringLiteral("rec-%1-%2").arg(stamp).arg(suffix));
    if (!QDir().mkpath(sessionPath))
        return fail(tr("无法创建录制目录：%1").arg(sessionPath));

    m_directory = sessionPath;
    m_protocolName = protocolName;
    m_startedAtUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
    m_summary.clear();
    writeSessionFile(false);

    m_writer = std::make_unique<Writer>(this, sessionPath,
        qBound<qint64>(64 * 1024, maxPartBytes, 1024LL * 1024 * 1024));
    m_writer->start();
    return true;
}

void CommunicationLogRecorder::stop()
{
    if (!m_writer)
        return;
    m_writer->requestStop();
    m_writer->wait();

    const int parts = m_writer->partCount();
    const quint64 lines = m_writer->lineCount();
    const quint64 dropped = m_writer->droppedCount();
    const qint64 bytes = m_writer->bytesWritten();
    const QString error = m_writer->errorString();

    m_summary = tr("录制结束：%1 个分卷、%2 条记录（%3）。")
        .arg(parts).arg(lines).arg(formatBytes(bytes));
    if (dropped > 0)
        m_summary += tr(" 写入过慢，丢弃 %1 条。").arg(dropped);
    if (!error.isEmpty())
        m_summary += tr(" 写入错误：%1").arg(error);

    writeSessionFile(true);
    m_writer.reset();
}

void CommunicationLogRecorder::appendEvent(const CommunicationEventRecord &record)
{
    if (!m_writer)
        return;
    m_writer->enqueue(CommunicationLogJson::line(record));
}

void CommunicationLogRecorder::appendFrame(const ProtocolFrameRecord &record)
{
    if (!m_writer)
        return;
    m_writer->enqueue(CommunicationLogJson::line(record));
}

quint64 CommunicationLogRecorder::lineCount() const
{
    return m_writer ? m_writer->lineCount() : 0;
}

quint64 CommunicationLogRecorder::droppedCount() const
{
    return m_writer ? m_writer->droppedCount() : 0;
}

qint64 CommunicationLogRecorder::bytesWritten() const
{
    return m_writer ? m_writer->bytesWritten() : 0;
}

int CommunicationLogRecorder::partCount() const
{
    return m_writer ? m_writer->partCount() : 0;
}

QString CommunicationLogRecorder::errorString() const
{
    return m_writer ? m_writer->errorString() : QString();
}

void CommunicationLogRecorder::writeSessionFile(bool finished)
{
    if (m_directory.isEmpty())
        return;
    QJsonObject session{
        {QStringLiteral("format"), QString::fromLatin1(recordingFormat)},
        {QStringLiteral("version"), 1},
        {QStringLiteral("protocol"), m_protocolName},
        {QStringLiteral("directory"), m_directory},
        {QStringLiteral("startedAtUtc"), m_startedAtUtc}};
    if (finished) {
        session.insert(QStringLiteral("finishedAtUtc"),
                       QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
        session.insert(QStringLiteral("parts"), partCount());
        session.insert(QStringLiteral("lines"), static_cast<qint64>(lineCount()));
        session.insert(QStringLiteral("dropped"), static_cast<qint64>(droppedCount()));
        session.insert(QStringLiteral("bytes"), bytesWritten());
        session.insert(QStringLiteral("summary"), m_summary);
    }
    QFile file(QDir(m_directory).filePath(QString::fromLatin1(sessionFileName)));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return;
    file.write(QJsonDocument(session).toJson(QJsonDocument::Indented));
}
