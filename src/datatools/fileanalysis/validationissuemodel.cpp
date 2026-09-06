#include "validationissuemodel.h"

namespace {

QString severityLabel(const QString &severity)
{
    if (severity == QLatin1String("error"))
        return QObject::tr("错误");
    if (severity == QLatin1String("warning"))
        return QObject::tr("警告");
    if (severity == QLatin1String("success"))
        return QObject::tr("通过");
    return QObject::tr("提示");
}

bool matchesText(const ValidationIssueModel::Issue &issue, const QString &text)
{
    return text.isEmpty()
        || issue.code.contains(text, Qt::CaseInsensitive)
        || issue.title.contains(text, Qt::CaseInsensitive)
        || issue.description.contains(text, Qt::CaseInsensitive)
        || issue.objectName.contains(text, Qt::CaseInsensitive)
        || issue.category.contains(text, Qt::CaseInsensitive);
}

} // namespace

ValidationIssueModel::ValidationIssueModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int ValidationIssueModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_visibleRows.size();
}

QVariant ValidationIssueModel::data(const QModelIndex &index, int role) const
{
    const Issue *issue = issueAt(index.row());
    if (!index.isValid() || !issue)
        return {};

    switch (role) {
    case Qt::DisplayRole:
    case TitleRole: return issue->title;
    case SeverityRole: return issue->severity;
    case SeverityLabelRole: return severityLabel(issue->severity);
    case CategoryRole: return issue->category;
    case CodeRole: return issue->code;
    case DescriptionRole: return issue->description;
    case IssueObjectRole: return issue->objectName;
    case SuggestionRole: return issue->suggestion;
    case LocationRole: return issue->location;
    case LocatableRole:
        return !issue->targetSection.isEmpty() || !issue->targetValue.toString().isEmpty();
    default: return {};
    }
}

QHash<int, QByteArray> ValidationIssueModel::roleNames() const
{
    return {{Qt::DisplayRole, "display"},
            {SeverityRole, "severity"},
            {SeverityLabelRole, "severityLabel"},
            {CategoryRole, "category"},
            {CodeRole, "code"},
            {TitleRole, "title"},
            {DescriptionRole, "description"},
            {IssueObjectRole, "issueObject"},
            {SuggestionRole, "suggestion"},
            {LocationRole, "location"},
            {LocatableRole, "locatable"}};
}

int ValidationIssueModel::count() const
{
    return m_visibleRows.size();
}

void ValidationIssueModel::setIssues(QVector<Issue> issues)
{
    beginResetModel();
    m_issues = std::move(issues);
    m_visibleRows.clear();
    for (int row = 0; row < m_issues.size(); ++row) {
        if ((m_severityFilter.isEmpty() || m_issues.at(row).severity == m_severityFilter)
            && matchesText(m_issues.at(row), m_textFilter))
            m_visibleRows.append(row);
    }
    endResetModel();
    emit countChanged();
}

void ValidationIssueModel::clear()
{
    setIssues({});
}

void ValidationIssueModel::setSeverityFilter(const QString &severity)
{
    const QString normalized = severity.trimmed().toLower();
    if (m_severityFilter == normalized)
        return;
    m_severityFilter = normalized;
    rebuildVisibleRows();
}

void ValidationIssueModel::setTextFilter(const QString &text)
{
    const QString normalized = text.trimmed();
    if (m_textFilter == normalized)
        return;
    m_textFilter = normalized;
    rebuildVisibleRows();
}

QVariantMap ValidationIssueModel::summary() const
{
    int errors = 0;
    int warnings = 0;
    int information = 0;
    for (const Issue &issue : m_issues) {
        if (issue.severity == QLatin1String("error"))
            ++errors;
        else if (issue.severity == QLatin1String("warning"))
            ++warnings;
        else
            ++information;
    }
    return {{QStringLiteral("total"), m_issues.size()},
            {QStringLiteral("errorCount"), errors},
            {QStringLiteral("warningCount"), warnings},
            {QStringLiteral("infoCount"), information}};
}

const ValidationIssueModel::Issue *ValidationIssueModel::issueAt(int visibleRow) const
{
    if (visibleRow < 0 || visibleRow >= m_visibleRows.size())
        return nullptr;
    const int sourceRow = m_visibleRows.at(visibleRow);
    return sourceRow >= 0 && sourceRow < m_issues.size() ? &m_issues.at(sourceRow) : nullptr;
}

void ValidationIssueModel::rebuildVisibleRows()
{
    beginResetModel();
    m_visibleRows.clear();
    for (int row = 0; row < m_issues.size(); ++row) {
        if ((m_severityFilter.isEmpty() || m_issues.at(row).severity == m_severityFilter)
            && matchesText(m_issues.at(row), m_textFilter))
            m_visibleRows.append(row);
    }
    endResetModel();
    emit countChanged();
}
