#include "communicationlogarchivecontroller.h"

#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtConcurrentRun>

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
            m_sourceContext = QString::fromUtf8(QJsonDocument(QJsonObject::fromVariantMap(context))
                .toJson(QJsonDocument::Indented));
            result.snapshot.context = context;
            m_logController.replaceOfflineRecords(std::move(result.snapshot));
            emit documentChanged();
        }
        setErrorMessage(result.error);
        m_loading = false;
        emit loadingChanged();
        emit openFinished(bool(result));
    });
}

bool CommunicationLogArchiveController::openFile(const QUrl &url)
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
    m_loading = true;
    setErrorMessage({});
    emit loadingChanged();
    m_watcher.setFuture(QtConcurrent::run([path] { return CommunicationLogReader::read(path); }));
    return true;
}

void CommunicationLogArchiveController::setErrorMessage(const QString &message)
{
    if (m_errorMessage == message)
        return;
    m_errorMessage = message;
    emit errorMessageChanged();
}
