#pragma once

#include "communicationlogcontroller.h"
#include "communicationlogreader.h"

#include <QFutureWatcher>

/// 独立的离线文档会话；后台只捕获路径和值，不接触在线控制器或 GUI。
class CommunicationLogArchiveController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(CommunicationLogController *logController READ logController CONSTANT)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(QString sourcePath READ sourcePath NOTIFY documentChanged)
    Q_PROPERTY(QString summary READ summary NOTIFY documentChanged)
    Q_PROPERTY(QString sourceContext READ sourceContext NOTIFY documentChanged)
    Q_PROPERTY(QString evidenceSummary READ evidenceSummary NOTIFY documentChanged)
    Q_PROPERTY(bool partPage READ partPage NOTIFY documentChanged)
    Q_PROPERTY(bool hasPreviousPage READ hasPreviousPage NOTIFY documentChanged)
    Q_PROPERTY(bool hasNextPage READ hasNextPage NOTIFY documentChanged)
    Q_PROPERTY(int pageNumber READ pageNumber NOTIFY documentChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)

public:
    explicit CommunicationLogArchiveController(QObject *parent = nullptr);
    CommunicationLogController *logController() { return &m_logController; }
    bool loading() const { return m_loading; }
    QString sourcePath() const { return m_sourcePath; }
    QString summary() const { return m_summary; }
    QString sourceContext() const { return m_sourceContext; }
    QString evidenceSummary() const { return m_evidenceSummary; }
    bool partPage() const { return m_partPage; }
    bool hasPreviousPage() const { return m_partPage && m_pageOffsets.size() > 1; }
    bool hasNextPage() const { return m_partPage && m_nextOffset >= 0; }
    int pageNumber() const { return m_partPage ? m_pageOffsets.size() : 0; }
    QString errorMessage() const { return m_errorMessage; }

    Q_INVOKABLE bool openFile(const QUrl &url);
    Q_INVOKABLE bool openPartFile(const QUrl &url);
    Q_INVOKABLE bool nextPage();
    Q_INVOKABLE bool previousPage();

signals:
    void loadingChanged();
    void documentChanged();
    void errorMessageChanged();
    void openFinished(bool success);

private:
    void setErrorMessage(const QString &message);
    bool beginOpen(const QUrl &url, bool paged, qint64 offset, int pageAction);
    CommunicationLogController m_logController;
    QFutureWatcher<CommunicationLogReader::Result> m_watcher;
    bool m_loading = false;
    QString m_sourcePath;
    QString m_summary;
    QString m_sourceContext;
    QString m_evidenceSummary;
    QString m_errorMessage;
    bool m_partPage = false;
    qint64 m_nextOffset = -1;
    qint64 m_pageFileSize = -1;
    QDateTime m_pageFileModified;
    QVector<qint64> m_pageOffsets;
    int m_pendingPageAction = 0;
};
