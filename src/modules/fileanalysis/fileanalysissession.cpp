#include "fileanalysissession.h"

#include "filebrowseradapter.h"

#include <QFileInfo>

FileAnalysisSession::FileAnalysisSession(QObject *parent)
    : QObject(parent)
    , m_scdController(this)
    , m_structuredController(this)
{
    connect(&m_scdController, &ScdViewerController::loadingChanged,
            this, &FileAnalysisSession::stateChanged);
    connect(&m_scdController, &ScdViewerController::documentChanged,
            this, &FileAnalysisSession::stateChanged);
    connect(&m_scdController, &ScdViewerController::errorMessageChanged,
            this, &FileAnalysisSession::stateChanged);
    connect(&m_scdController, &ScdViewerController::statusMessageChanged,
            this, &FileAnalysisSession::stateChanged);
    connect(&m_structuredController, &FileBrowserController::loadingChanged,
            this, &FileAnalysisSession::stateChanged);
    connect(&m_structuredController, &FileBrowserController::documentChanged,
            this, &FileAnalysisSession::stateChanged);
    connect(&m_structuredController, &FileBrowserController::errorMessageChanged,
            this, &FileAnalysisSession::stateChanged);
    connect(&m_structuredController, &FileBrowserController::statusMessageChanged,
            this, &FileAnalysisSession::stateChanged);
}

ScdViewerController *FileAnalysisSession::scdController() { return &m_scdController; }
FileBrowserController *FileAnalysisSession::structuredController() { return &m_structuredController; }
QObject *FileAnalysisSession::activeController()
{
    return m_structuredActive ? static_cast<QObject *>(&m_structuredController)
                              : static_cast<QObject *>(&m_scdController);
}
bool FileAnalysisSession::structuredActive() const { return m_structuredActive; }
bool FileAnalysisSession::loading() const
{
    return m_scdController.loading() || m_structuredController.loading();
}
bool FileAnalysisSession::hasDocument() const
{
    return m_structuredActive ? m_structuredController.hasDocument() : m_scdController.hasDocument();
}
QUrl FileAnalysisSession::sourceFileUrl() const { return m_sourceFileUrl; }
QString FileAnalysisSession::fileName() const
{
    const QString name = m_structuredActive ? m_structuredController.fileName() : m_scdController.fileName();
    if (!name.isEmpty() && !m_sourceFileUrl.isEmpty())
        return name;
    return m_sourceFileUrl.isEmpty() ? tr("打开文件") : m_sourceFileUrl.fileName();
}
QString FileAnalysisSession::fileType() const
{
    const QString type = m_structuredActive ? m_structuredController.fileType() : m_scdController.fileType();
    return type.isEmpty() ? QFileInfo(m_sourceFileUrl.toLocalFile()).suffix().toUpper() : type;
}
QString FileAnalysisSession::errorMessage() const
{
    if (!m_errorMessage.isEmpty())
        return m_errorMessage;
    return m_structuredActive ? m_structuredController.errorMessage() : m_scdController.errorMessage();
}
QString FileAnalysisSession::statusMessage() const
{
    return m_structuredActive ? m_structuredController.statusMessage() : m_scdController.statusMessage();
}

bool FileAnalysisSession::openFile(const QUrl &fileUrl)
{
    // Never switch the active controller while a previous parse is still running.
    if (loading()) {
        m_errorMessage = tr("正在解析当前文件，请稍候。");
        emit stateChanged();
        return false;
    }
    const QString path = fileUrl.toLocalFile();
    const QString suffix = QFileInfo(path).suffix().toLower();
    const bool scl = QStringList{QStringLiteral("scd"), QStringLiteral("cid"),
                                 QStringLiteral("icd"), QStringLiteral("ssd")}.contains(suffix);
    if (!fileUrl.isLocalFile() || path.isEmpty())
        m_errorMessage = tr("请选择本地文件。");
    else if (!scl && FileBrowserAdapter::viewerKind(path).isEmpty())
        m_errorMessage = tr("请选择 SCL/CCD、RCD、CIM/E、XLS/XLSX/CSV、CFG/DAT、SVG 或 DWG 文件。");
    else
        m_errorMessage.clear();
    if (!m_errorMessage.isEmpty()) {
        emit stateChanged();
        return false;
    }

    m_sourceFileUrl = fileUrl;
    m_structuredActive = !scl;
    if (scl) {
        m_structuredController.closeFile();
        m_scdController.openFile(fileUrl);
    } else {
        m_scdController.closeFile();
        m_structuredController.openFile(fileUrl);
    }
    emit stateChanged();
    return true;
}

bool FileAnalysisSession::closeFile()
{
    if (loading())
        return false;
    m_sourceFileUrl = QUrl();
    m_errorMessage.clear();
    m_scdController.closeFile();
    m_structuredController.closeFile();
    m_structuredActive = false;
    emit stateChanged();
    return true;
}

void FileAnalysisSession::reload()
{
    if (hasDocument() && !loading())
        openFile(m_sourceFileUrl);
}

bool FileAnalysisSession::validateCurrentFile()
{
    if (!hasDocument() || loading())
        return false;
    if (m_structuredActive) {
        m_structuredController.validateCurrentFile();
        if (!m_structuredController.summary().value(QStringLiteral("validationAvailable"), true).toBool())
            return false;
    } else
        m_scdController.validateCurrentFile();
    return true;
}

void FileAnalysisSession::dismissStatusMessage()
{
    m_errorMessage.clear();
    if (m_structuredActive)
        m_structuredController.dismissStatusMessage();
    else
        m_scdController.dismissStatusMessage();
    emit stateChanged();
}
