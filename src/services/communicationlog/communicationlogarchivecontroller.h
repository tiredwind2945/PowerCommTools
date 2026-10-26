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
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)

public:
    explicit CommunicationLogArchiveController(QObject *parent = nullptr);
    CommunicationLogController *logController() { return &m_logController; }
    bool loading() const { return m_loading; }
    QString sourcePath() const { return m_sourcePath; }
    QString summary() const { return m_summary; }
    QString sourceContext() const { return m_sourceContext; }
    QString errorMessage() const { return m_errorMessage; }

    Q_INVOKABLE bool openFile(const QUrl &url);

signals:
    void loadingChanged();
    void documentChanged();
    void errorMessageChanged();
    void openFinished(bool success);

private:
    void setErrorMessage(const QString &message);
    CommunicationLogController m_logController;
    QFutureWatcher<CommunicationLogReader::Result> m_watcher;
    bool m_loading = false;
    QString m_sourcePath;
    QString m_summary;
    QString m_sourceContext;
    QString m_errorMessage;
};
