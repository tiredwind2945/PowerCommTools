#include "communicationlogarchivecontroller.h"

#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtConcurrentRun>

namespace {
QString makeEvidenceSummary(QVariantMap context, bool paged)
{
    QStringList messages;
    if (paged)
        messages << QObject::tr("当前仅查看一个分卷的一段；筛选和关联仅作用于该段，分卷自身不包含整段录制的完整性摘要");
    for (int depth = 0; depth < 16 && !context.isEmpty(); ++depth) {
        const auto recording = context.value(QStringLiteral("recording")).toMap();
        if (!recording.isEmpty()) {
            if (recording.contains(QStringLiteral("finished")) || recording.contains(QStringLiteral("finishedAtUtc")))
                messages << (recording.value(QStringLiteral("finished"), recording.contains(QStringLiteral("finishedAtUtc"))).toBool()
                    ? QObject::tr("录制已结束") : QObject::tr("录制未完成，文件可能缺少尾部"));
            if (recording.value(QStringLiteral("dropped")).toULongLong() > 0)
                messages << QObject::tr("录制丢弃 %1 条").arg(recording.value(QStringLiteral("dropped")).toString());
            if (!recording.value(QStringLiteral("error")).toString().isEmpty())
                messages << QObject::tr("录制错误：%1").arg(recording.value(QStringLiteral("error")).toString());
        }
        const auto scope = context.value(QStringLiteral("scope")).toString();
        if (scope == QLatin1String("filtered-displayed-records"))
            messages << QObject::tr("文件只包含当时筛选出的已显示记录");
        quint64 omitted = 0, cleared = 0;
        bool hasCounts = false;
        for (const auto &key : {QStringLiteral("events"), QStringLiteral("frames")}) {
            const auto counts = context.value(key).toMap();
            if (counts.contains(QStringLiteral("queueOmittedSinceClear"))) {
                hasCounts = true;
                omitted += counts.value(QStringLiteral("queueOmittedSinceClear")).toULongLong()
                    + counts.value(QStringLiteral("capacityOmittedSinceClear")).toULongLong()
                    + counts.value(QStringLiteral("omittedBeforeClear")).toULongLong();
                cleared += counts.value(QStringLiteral("cleared")).toULongLong();
            }
        }
        if (omitted) messages << QObject::tr("源缓存已省略 %1 条").arg(omitted);
        if (cleared) messages << QObject::tr("源缓存曾清空 %1 条").arg(cleared);
        if (hasCounts && !omitted && !cleared && !context.contains(QStringLiteral("sourceContext")))
            messages << QObject::tr("记录的缓存省略及清空数量为 0");
        context = context.value(QStringLiteral("sourceContext")).toMap();
    }
    if (messages.isEmpty())
        messages << QObject::tr("文件未提供足够的信息判断采集是否完整");
    messages << QObject::tr("协议日志不能证明网络采集完整");
    return messages.join(QStringLiteral("；"));
}
}

CommunicationLogArchiveController::CommunicationLogArchiveController(QObject *parent)
    : QObject(parent)
{
    m_logController.replaceOfflineRecords({});
    connect(&m_watcher, &QFutureWatcher<CommunicationLogReader::Result>::finished, this, [this] {
        auto result = m_watcher.result();
        if (result) {
            m_sourcePath = result.sourcePath;
            m_summary = tr("%1 · 事件 %2 条 · 报文 %3 条")
                .arg(result.sourceDescription).arg(result.snapshot.events.size()).arg(result.snapshot.frames.size());
            QVariantMap context = result.snapshot.context;
            context.insert(QStringLiteral("sourcePath"), m_sourcePath);
            context.insert(QStringLiteral("sourceDescription"), result.sourceDescription);
            if (!result.recordingSummary.isEmpty())
                context.insert(QStringLiteral("recording"), result.recordingSummary);
            m_partPage = result.pagedPart;
            m_nextOffset = result.pageNext;
            m_pageFileSize = result.pageFileSize;
            m_pageFileModified = result.pageFileModified;
            if (!m_partPage || m_pendingPageAction == 0)
                m_pageOffsets.clear();
            if (m_partPage) {
                if (m_pendingPageAction == -1 && m_pageOffsets.size() > 1)
                    m_pageOffsets.removeLast();
                else if (m_pendingPageAction != -1)
                    m_pageOffsets.append(result.pageStart);
            }
            m_evidenceSummary = makeEvidenceSummary(context, m_partPage);
            m_sourceContext = QString::fromUtf8(QJsonDocument(QJsonObject::fromVariantMap(context))
                .toJson(QJsonDocument::Indented));
            result.snapshot.context = context;
            m_logController.replaceOfflineRecords(std::move(result.snapshot));
            emit documentChanged();
        }
        QString error = result.error;
        if (!result && (error.contains(QStringLiteral("limit exceeded")) || error.contains(QStringLiteral("size limit")))) {
            if (result.pagedPart)
                error += tr("\n单条记录超出分段读取的大小限制，无法在此查看。");
            else
                error += tr("\n文件超出单次查看限制。若为连续录制，请使用“分段打开分卷”选择录制目录中的 JSONL 分卷；每段独立查看。");
        }
        setErrorMessage(error);
        m_loading = false;
        emit loadingChanged();
        emit openFinished(bool(result));
    });
}

bool CommunicationLogArchiveController::openFile(const QUrl &url)
{
    return beginOpen(url, false, 0, 0);
}

bool CommunicationLogArchiveController::openPartFile(const QUrl &url)
{
    return beginOpen(url, true, 0, 0);
}

bool CommunicationLogArchiveController::nextPage()
{
    return hasNextPage() && beginOpen(QUrl::fromLocalFile(m_sourcePath), true, m_nextOffset, 1);
}

bool CommunicationLogArchiveController::previousPage()
{
    return hasPreviousPage() && beginOpen(QUrl::fromLocalFile(m_sourcePath), true,
                                          m_pageOffsets.at(m_pageOffsets.size() - 2), -1);
}

bool CommunicationLogArchiveController::beginOpen(const QUrl &url, bool paged, qint64 offset, int pageAction)
{
    if (m_loading) {
        setErrorMessage(tr("日志正在打开，请等待当前任务完成。"));
        return false;
    }
    if (m_logController.exporting()) {
        setErrorMessage(tr("日志正在导出，请等待保存完成后再打开其它文件。"));
        return false;
    }
    if (m_logController.snapshotUnsaved()) {
        setErrorMessage(tr("存在未保存的通信快照，请先保存或放弃后再打开其它文件。"));
        return false;
    }
    if (!url.isLocalFile() || url.toLocalFile().isEmpty()) {
        setErrorMessage(tr("请选择本地 JSON、JSONL 或录制目录中的 session.json。"));
        return false;
    }
    const QString path = QFileInfo(url.toLocalFile()).absoluteFilePath();
    if (paged && QFileInfo(path).suffix().compare(QStringLiteral("jsonl"), Qt::CaseInsensitive) != 0) {
        setErrorMessage(tr("请选择 JSONL 录制分卷。"));
        return false;
    }
    m_loading = true;
    m_pendingPageAction = pageAction;
    setErrorMessage({});
    emit loadingChanged();
    const qint64 expectedSize = pageAction ? m_pageFileSize : -1;
    const QDateTime expectedModified = m_pageFileModified;
    m_watcher.setFuture(QtConcurrent::run([path, paged, offset, expectedSize, expectedModified] {
        if (!paged)
            return CommunicationLogReader::read(path);
        CommunicationLogReader::Limits limits;
        limits.maximumRecords = 500;
        limits.maximumInputBytes = 16 * 1024 * 1024;
        auto result = CommunicationLogReader::readPartPage(path, offset, limits);
        if (result && expectedSize >= 0
            && (result.pageFileSize != expectedSize || result.pageFileModified != expectedModified)) {
            result.snapshot = {};
            result.success = false;
            result.error = tr("录制分卷已发生变化，请停止录制后重新分段打开。当前查看内容未改变。");
        }
        return result;
    }));
    return true;
}

void CommunicationLogArchiveController::setErrorMessage(const QString &message)
{
    if (m_errorMessage == message)
        return;
    m_errorMessage = message;
    emit errorMessageChanged();
}
