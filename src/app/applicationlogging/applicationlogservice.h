#pragma once

#include <QFutureWatcher>
#include <QList>
#include <QObject>
#include <QString>
#include <QUrl>

class ApplicationLogService final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString logDirectory READ logDirectory CONSTANT)
    // 设置弹窗的“关于”区展示运行期 Qt 版本，便于反馈问题时核对运行库。
    Q_PROPERTY(QString qtVersion READ qtVersion CONSTANT)
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorStringChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit ApplicationLogService(QObject *parent = nullptr);
    ApplicationLogService(QString logDirectory, QObject *parent);

    QString logDirectory() const { return m_logDirectory; }
    QString qtVersion() const;
    QString errorString() const { return m_errorString; }
    bool busy() const { return m_busy; }

    Q_INVOKABLE bool openLogDirectory();
    /// 返回 true 表示已受理并在后台执行；结果经 diagnosticBundleFinished 通知。
    Q_INVOKABLE bool exportDiagnosticBundle(const QUrl &target,
                                           const QList<QObject *> &communicationLogs = {});

signals:
    void errorStringChanged();
    void busyChanged();
    /// 诊断包导出完成；ok=false 时 message 与 errorString 一致。
    void diagnosticBundleFinished(bool ok, const QString &message);

private:
    void setErrorString(const QString &error);

    QString m_logDirectory;
    QString m_errorString;
    QFutureWatcher<QString> m_exportWatcher; ///< 结果为空字符串表示导出成功
    bool m_busy = false;
};
