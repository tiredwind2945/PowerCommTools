#pragma once

#include "filebrowsercontroller.h"
#include "scdviewercontroller.h"

// Owns one document's controllers independently of its visual presentation.
class FileAnalysisSession : public QObject
{
    Q_OBJECT
    Q_PROPERTY(ScdViewerController *scdController READ scdController CONSTANT)
    Q_PROPERTY(FileBrowserController *structuredController READ structuredController CONSTANT)
    Q_PROPERTY(QObject *activeController READ activeController NOTIFY stateChanged)
    Q_PROPERTY(bool structuredActive READ structuredActive NOTIFY stateChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY stateChanged)
    Q_PROPERTY(bool hasDocument READ hasDocument NOTIFY stateChanged)
    Q_PROPERTY(QUrl sourceFileUrl READ sourceFileUrl NOTIFY stateChanged)
    Q_PROPERTY(QString fileName READ fileName NOTIFY stateChanged)
    Q_PROPERTY(QString fileType READ fileType NOTIFY stateChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY stateChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY stateChanged)

public:
    explicit FileAnalysisSession(QObject *parent = nullptr);

    ScdViewerController *scdController();
    FileBrowserController *structuredController();
    QObject *activeController();
    bool structuredActive() const;
    bool loading() const;
    bool hasDocument() const;
    QUrl sourceFileUrl() const;
    QString fileName() const;
    QString fileType() const;
    QString errorMessage() const;
    QString statusMessage() const;

    Q_INVOKABLE bool openFile(const QUrl &fileUrl);
    Q_INVOKABLE bool closeFile();
    Q_INVOKABLE void reload();
    Q_INVOKABLE bool validateCurrentFile();
    Q_INVOKABLE void dismissStatusMessage();

signals:
    void stateChanged();

private:
    ScdViewerController m_scdController;
    FileBrowserController m_structuredController;
    QUrl m_sourceFileUrl;
    QString m_errorMessage;
    bool m_structuredActive = false;
};
