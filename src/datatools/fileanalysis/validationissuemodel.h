#pragma once

#include <QAbstractListModel>
#include <QVariantMap>

class ValidationIssueModel final : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    struct Issue {
        QString severity;
        QString category;
        QString code;
        QString title;
        QString description;
        QString objectName;
        QString suggestion;
        QString location;
        QString targetSection;
        QString targetKey;
        QVariant targetValue;
    };

    enum Role {
        SeverityRole = Qt::UserRole + 1,
        SeverityLabelRole,
        CategoryRole,
        CodeRole,
        TitleRole,
        DescriptionRole,
        IssueObjectRole,
        SuggestionRole,
        LocationRole,
        LocatableRole
    };

    explicit ValidationIssueModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const;

    void setIssues(QVector<Issue> issues);
    void clear();
    void setSeverityFilter(const QString &severity);
    void setTextFilter(const QString &text);
    QVariantMap summary() const;
    const Issue *issueAt(int visibleRow) const;

signals:
    void countChanged();

private:
    void rebuildVisibleRows();

    QVector<Issue> m_issues;
    QVector<int> m_visibleRows;
    QString m_severityFilter;
    QString m_textFilter;
};
