#pragma once

#include <QObject>
#include <QString>
#include <QUrl>

class ApplicationLogService final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString logDirectory READ logDirectory CONSTANT)
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorStringChanged)

public:
    explicit ApplicationLogService(QObject *parent = nullptr);
    ApplicationLogService(QString logDirectory, QObject *parent);

    QString logDirectory() const { return m_logDirectory; }
    QString errorString() const { return m_errorString; }

    Q_INVOKABLE bool openLogDirectory();
    Q_INVOKABLE bool exportDiagnosticBundle(const QUrl &target);

signals:
    void errorStringChanged();

private:
    void setErrorString(const QString &error);

    QString m_logDirectory;
    QString m_errorString;
};
