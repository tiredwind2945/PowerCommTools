#include "filebrowsercontroller.h"
#include "filebrowseradapter.h"

#include <QFileInfo>
#include <QtConcurrentRun>

#include <cmath>
#include <limits>

namespace {

QString fileSizeText(qint64 bytes)
{
    if (bytes < 1024)
        return QObject::tr("%1 B").arg(bytes);
    if (bytes < 1024 * 1024)
        return QObject::tr("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    return QObject::tr("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 2);
}

QVector<ValidationIssueModel::Issue> validationIssues(const QVariantList &rows)
{
    QVector<ValidationIssueModel::Issue> issues;
    issues.reserve(rows.size());
    for (const QVariant &entry : rows) {
        const QVariantMap row = entry.toMap();
        issues.append({row.value(QStringLiteral("severity")).toString(),
                       row.value(QStringLiteral("category")).toString(),
                       row.value(QStringLiteral("code")).toString(),
                       row.value(QStringLiteral("title")).toString(),
                       row.value(QStringLiteral("description")).toString(),
                       row.value(QStringLiteral("object")).toString(),
                       row.value(QStringLiteral("suggestion")).toString(),
                       row.value(QStringLiteral("location")).toString(),
                       row.value(QStringLiteral("targetSection")).toString(),
                       row.value(QStringLiteral("targetKey")).toString(),
                       row.value(QStringLiteral("targetValue"))});
    }
    return issues;
}

} // namespace

FileBrowserController::FileBrowserController(QObject *parent)
    : QObject(parent)
    , m_loadWatcher(this)
    , m_tableModel(this)
    , m_validationIssueModel(this)
{
    connect(&m_loadWatcher, &QFutureWatcher<LoadResult>::finished, this, [this] {
        applyLoadResult(m_loadWatcher.result());
        m_loading = false;
        emit loadingChanged();
    });
}

bool FileBrowserController::loading() const { return m_loading; }
bool FileBrowserController::hasDocument() const { return !m_filePath.isEmpty(); }
QString FileBrowserController::viewerKind() const
{
    return m_document.viewerKind.isEmpty() ? m_requestedKind : m_document.viewerKind;
}
QString FileBrowserController::errorMessage() const { return m_errorMessage; }
QString FileBrowserController::statusMessage() const { return m_statusMessage; }
QString FileBrowserController::fileName() const { return QFileInfo(m_filePath.isEmpty() ? m_pendingPath : m_filePath).fileName(); }
QString FileBrowserController::filePath() const { return m_filePath; }
QString FileBrowserController::fileType() const { return m_document.fileType; }
QString FileBrowserController::fileSize() const { return m_fileSize; }
QString FileBrowserController::modifiedTime() const { return m_modifiedTime; }
QString FileBrowserController::documentTitle() const { return m_document.title; }
QString FileBrowserController::currentSectionTitle() const
{
    return m_document.sectionTitles.value(m_selectedSection);
}
QString FileBrowserController::selectedSection() const { return m_selectedSection; }
QString FileBrowserController::searchText() const { return m_searchText; }
QString FileBrowserController::statusFilter() const { return m_statusFilter; }
int FileBrowserController::selectedRow() const { return m_selectedRow; }
int FileBrowserController::rowCount() const { return m_tableModel.rowCount(); }
QVariantList FileBrowserController::navigationItems() const { return m_document.navigationItems; }
QVariantList FileBrowserController::columns() const { return m_columns; }
QVariantList FileBrowserController::detailRows() const { return m_detailRows; }
QVariantList FileBrowserController::sourceRows() const { return m_sourceRows; }
QVariantList FileBrowserController::diagnostics() const { return m_document.diagnostics; }
QVariantMap FileBrowserController::summary() const { return m_document.summary; }
QVariantList FileBrowserController::waveformChannels() const
{
    QVariantList channels;
    channels.reserve(m_document.waveformChannels.size());
    for (int index = 0; index < m_document.waveformChannels.size(); ++index) {
        const BrowserWaveformChannel &channel = m_document.waveformChannels.at(index);
        channels.append(QVariantMap{{QStringLiteral("index"), index},
                                    {QStringLiteral("name"), channel.name},
                                    {QStringLiteral("unit"), channel.unit},
                                    {QStringLiteral("digital"), channel.digital}});
    }
    return channels;
}
QAbstractItemModel *FileBrowserController::tableModel() { return &m_tableModel; }
QAbstractItemModel *FileBrowserController::validationModel() { return &m_validationIssueModel; }
QVariantMap FileBrowserController::validationSummary() const
{
    return m_validationIssueModel.summary();
}

void FileBrowserController::openFile(const QUrl &fileUrl)
{
    if (loading()) {
        m_statusMessage = tr("正在解析当前文件，请稍候。");
        emit statusMessageChanged();
        return;
    }
    if (!fileUrl.isLocalFile()) {
        m_errorMessage = tr("请选择本地文件。");
        emit errorMessageChanged();
        return;
    }
    const QString path = QFileInfo(fileUrl.toLocalFile()).absoluteFilePath();
    const QString kind = FileBrowserAdapter::viewerKind(path);
    if (kind.isEmpty()) {
        m_errorMessage = tr("请选择 CCD、RCD、CIM/E、XLS/XLSX/CSV、CFG/DAT、SVG 或 DWG 文件。");
        emit errorMessageChanged();
        return;
    }

    // Remain busy until the GUI thread has committed the result, not just until
    // the worker finishes; another open must not overtake the queued completion.
    m_loading = true;
    m_pendingPath = path;
    m_requestedKind = kind;
    m_document = {};
    m_validationIssueModel.clear();
    m_filePath.clear();
    m_errorMessage.clear();
    m_statusMessage = tr("正在解析 %1…").arg(QFileInfo(path).fileName());
    emit documentChanged();
    emit errorMessageChanged();
    emit statusMessageChanged();
    emit validationChanged();
    m_loadWatcher.setFuture(QtConcurrent::run([path, kind] {
        LoadResult result;
        result.path = path;
        const QFileInfo fileInfo(path);
        result.size = fileSizeText(fileInfo.size());
        result.modifiedTime = fileInfo.lastModified().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
        result.document = FileBrowserAdapter::load(path, kind, &result.error);
        return result;
    }));
    emit loadingChanged();
}

void FileBrowserController::reload()
{
    if (!m_filePath.isEmpty())
        openFile(QUrl::fromLocalFile(m_filePath));
}

void FileBrowserController::closeFile()
{
    if (loading()) {
        m_statusMessage = tr("文件解析完成后才能关闭。");
        emit statusMessageChanged();
        return;
    }
    m_document = {};
    m_requestedKind.clear();
    m_pendingPath.clear();
    m_filePath.clear();
    m_fileSize.clear();
    m_modifiedTime.clear();
    m_errorMessage.clear();
    m_statusMessage.clear();
    m_selectedSection.clear();
    m_searchText.clear();
    m_statusFilter.clear();
    m_allRows.clear();
    m_columns.clear();
    m_tableModel.setContent({}, {});
    m_validationIssueModel.clear();
    clearSelection();
    emit documentChanged();
    emit viewChanged();
    emit errorMessageChanged();
    emit statusMessageChanged();
    emit validationChanged();
}

void FileBrowserController::setSearchText(const QString &searchText)
{
    const QString normalized = searchText.trimmed();
    if (m_searchText == normalized)
        return;
    m_searchText = normalized;
    refreshRows();
}

void FileBrowserController::setStatusFilter(const QString &statusFilter)
{
    const QString normalized = statusFilter == tr("全部状态") ? QString() : statusFilter.trimmed();
    if (m_statusFilter == normalized)
        return;
    m_statusFilter = normalized;
    refreshRows();
}

void FileBrowserController::resetFilters()
{
    if (m_searchText.isEmpty() && m_statusFilter.isEmpty())
        return;
    m_searchText.clear();
    m_statusFilter.clear();
    refreshRows();
}

void FileBrowserController::selectSection(const QString &sectionId)
{
    if (!m_document.rowsBySection.contains(sectionId))
        return;
    m_selectedSection = sectionId;
    m_allRows = m_document.rowsBySection.value(sectionId);
    m_columns = m_document.columnsBySection.value(sectionId);
    refreshRows();
}

void FileBrowserController::selectRow(int row)
{
    const QVariantMap *data = m_tableModel.rowAt(row);
    if (!data) {
        clearSelection();
        return;
    }
    m_selectedRow = row;
    m_detailRows = data->value(QStringLiteral("_details")).toList();
    m_sourceRows = data->value(QStringLiteral("_source")).toList();
    emit selectionChanged();
}

void FileBrowserController::validateCurrentFile()
{
    if (!hasDocument())
        return;
    if (!m_document.summary.value(QStringLiteral("validationAvailable"), true).toBool()) {
        m_statusMessage = tr("文件已通过解析合法性检查；此格式尚无独立业务校验规则。");
        emit statusMessageChanged();
        return;
    }
    m_statusMessage = tr("校验摘要：%1 个诊断，其中 %2 个错误、%3 个警告。")
        .arg(m_document.diagnostics.size())
        .arg(m_document.summary.value(QStringLiteral("errorCount")).toInt())
        .arg(m_document.summary.value(QStringLiteral("warningCount")).toInt());
    emit statusMessageChanged();
}

void FileBrowserController::dismissStatusMessage()
{
    if (m_statusMessage.isEmpty())
        return;
    m_statusMessage.clear();
    emit statusMessageChanged();
}

void FileBrowserController::setValidationSeverityFilter(const QString &severity)
{
    m_validationIssueModel.setSeverityFilter(severity);
}

void FileBrowserController::setValidationTextFilter(const QString &text)
{
    m_validationIssueModel.setTextFilter(text);
}

bool FileBrowserController::locateValidationIssue(int row)
{
    const ValidationIssueModel::Issue *issue = m_validationIssueModel.issueAt(row);
    if (!issue || issue->targetSection.isEmpty())
        return false;

    m_searchText.clear();
    m_statusFilter.clear();
    selectSection(issue->targetSection);

    int targetRow = -1;
    if (!issue->targetKey.isEmpty() && !issue->targetValue.toString().isEmpty()) {
        for (int index = 0; index < m_allRows.size(); ++index) {
            const QVariantMap candidate = m_allRows.at(index).toMap();
            if (candidate.value(issue->targetKey).toString()
                == issue->targetValue.toString()) {
                targetRow = index;
                break;
            }
        }
    }
    if (targetRow >= 0)
        selectRow(targetRow);
    m_statusMessage = targetRow >= 0
        ? tr("已定位校验问题：%1。").arg(issue->title)
        : tr("已定位到相关分类：%1。").arg(currentSectionTitle());
    emit statusMessageChanged();
    return true;
}

QVariantMap FileBrowserController::waveformSeries(int channelIndex, int pixelWidth,
                                                   double startFraction,
                                                   double endFraction) const
{
    if (channelIndex < 0 || channelIndex >= m_document.waveformChannels.size())
        return {};
    const BrowserWaveformChannel &channel = m_document.waveformChannels.at(channelIndex);
    if (channel.samples.isEmpty())
        return {};

    startFraction = qBound(0.0, startFraction, 1.0);
    endFraction = qBound(0.0, endFraction, 1.0);
    if (startFraction > endFraction)
        std::swap(startFraction, endFraction);
    const int last = channel.samples.size() - 1;
    const int firstIndex = qBound(0, static_cast<int>(std::floor(startFraction * last)), last);
    const int lastIndex = qBound(firstIndex, static_cast<int>(std::ceil(endFraction * last)), last);
    const int count = lastIndex - firstIndex + 1;
    const int bucketCount = qBound(1, pixelWidth, count);
    QVariantList points;
    points.reserve(qMin(count, bucketCount * 2));
    double minimum = std::numeric_limits<double>::infinity();
    double maximum = -std::numeric_limits<double>::infinity();
    for (int bucket = 0; bucket < bucketCount; ++bucket) {
        const int begin = firstIndex + bucket * count / bucketCount;
        const int end = firstIndex + (bucket + 1) * count / bucketCount;
        int minimumIndex = -1;
        int maximumIndex = -1;
        for (int index = begin; index < end; ++index) {
            const double value = channel.samples.at(index).y();
            if (!std::isfinite(value))
                continue;
            if (minimumIndex < 0 || value < channel.samples.at(minimumIndex).y())
                minimumIndex = index;
            if (maximumIndex < 0 || value > channel.samples.at(maximumIndex).y())
                maximumIndex = index;
            minimum = qMin(minimum, value);
            maximum = qMax(maximum, value);
        }
        if (minimumIndex < 0)
            continue;
        if (minimumIndex == maximumIndex) {
            points.append(channel.samples.at(minimumIndex));
        } else if (minimumIndex < maximumIndex) {
            points.append(channel.samples.at(minimumIndex));
            points.append(channel.samples.at(maximumIndex));
        } else {
            points.append(channel.samples.at(maximumIndex));
            points.append(channel.samples.at(minimumIndex));
        }
    }
    if (!std::isfinite(minimum) || !std::isfinite(maximum))
        return {};
    return {{QStringLiteral("points"), points}, {QStringLiteral("minimum"), minimum},
            {QStringLiteral("maximum"), maximum},
            {QStringLiteral("startTime"), channel.samples.at(firstIndex).x()},
            {QStringLiteral("endTime"), channel.samples.at(lastIndex).x()},
            {QStringLiteral("digital"), channel.digital},
            {QStringLiteral("unit"), channel.unit}};
}

void FileBrowserController::applyLoadResult(LoadResult result)
{
    if (result.path != m_pendingPath)
        return;
    if (!result.error.isEmpty()) {
        m_validationIssueModel.clear();
        m_errorMessage = result.error;
        m_statusMessage = tr("文件解析失败。");
        emit errorMessageChanged();
        emit statusMessageChanged();
        emit validationChanged();
        return;
    }
    m_document = std::move(result.document);
    m_validationIssueModel.setIssues(validationIssues(m_document.diagnostics));
    m_filePath = result.path;
    m_fileSize = result.size;
    m_modifiedTime = result.modifiedTime;
    m_errorMessage.clear();
    m_statusMessage = tr("解析完成：%1 条记录，%2 个诊断。")
        .arg(m_document.summary.value(QStringLiteral("rowCount")).toInt())
        .arg(m_document.diagnostics.size());
    m_searchText.clear();
    m_statusFilter.clear();
    emit documentChanged();
    emit errorMessageChanged();
    emit statusMessageChanged();
    emit validationChanged();
    selectSection(m_document.defaultSection);
}

void FileBrowserController::refreshRows()
{
    QVariantList visibleRows;
    if (m_searchText.isEmpty() && m_statusFilter.isEmpty()) {
        visibleRows = m_allRows;
    } else {
        for (const QVariant &entry : m_allRows) {
            const QVariantMap row = entry.toMap();
            bool matchesSearch = m_searchText.isEmpty();
            if (!matchesSearch) {
                for (auto iterator = row.cbegin(); iterator != row.cend(); ++iterator) {
                    if (!iterator.key().startsWith(QLatin1Char('_'))
                        && iterator.value().toString().contains(m_searchText, Qt::CaseInsensitive)) {
                        matchesSearch = true;
                        break;
                    }
                }
            }
            const bool matchesStatus = m_statusFilter.isEmpty()
                || row.value(QStringLiteral("status")).toString() == m_statusFilter;
            if (matchesSearch && matchesStatus)
                visibleRows.append(row);
        }
    }
    m_tableModel.setContent(m_columns, visibleRows);
    emit viewChanged();
    if (visibleRows.isEmpty())
        clearSelection();
    else
        selectRow(0);
}

void FileBrowserController::clearSelection()
{
    m_selectedRow = -1;
    m_detailRows.clear();
    m_sourceRows.clear();
    emit selectionChanged();
}
