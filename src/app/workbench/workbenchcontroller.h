#pragma once

#include <QDeadlineTimer>
#include <QObject>
#include <QStringList>
#include <array>

class QLocalServer;
class QLocalSocket;
class QProcess;

class WorkbenchController final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool iec103Enabled READ iec103Enabled CONSTANT)
    Q_PROPERTY(int revision READ revision NOTIFY toolsChanged)
    Q_PROPERTY(bool hasActiveTools READ hasActiveTools NOTIFY toolsChanged)
    Q_PROPERTY(bool closing READ closing NOTIFY toolsChanged)
    Q_PROPERTY(QString notice READ notice NOTIFY toolsChanged)

public:
    static constexpr int CheckTimeoutMs = 4000;
    static constexpr int CloseTimeoutMs = 10000;

    explicit WorkbenchController(QObject *parent = nullptr);
    bool iec103Enabled() const;
    void setThemeMode(const QString &mode);
    void setLanguage(const QString &selection, const QString &effective);
    int revision() const { return m_revision; }
    bool hasActiveTools() const;
    bool closing() const { return m_closing; }
    QString notice() const { return m_notice; }

    Q_INVOKABLE QString state(int index) const;
    Q_INVOKABLE QStringList activeToolNames() const;
    Q_INVOKABLE void openTool(int index);
    Q_INVOKABLE void closeTools();

signals:
    void toolsChanged();
    void toolsClosed();

private:
    enum class State { Idle, Starting, Running, Unresponsive, Failed };
    struct Tool {
        QProcess *process = nullptr;
        QLocalSocket *socket = nullptr;
        QByteArray token;
        State state = State::Idle;
        bool readyToClose = false;
        bool supportsCloseGuard = false;
        bool supportsLanguage = false;
    };

    QString executable(int index) const;
    bool isActive(const Tool &tool) const;
    void acceptConnections();
    void receiveCloseAnswer(Tool &tool, const QByteArray &answer);
    void advanceShutdown();
    void cancelShutdown(const QString &notice);
    void changed();
    void finishShutdownIfIdle();

    std::array<Tool, 6> m_tools;
    QLocalServer *m_server;
    QString m_notice;
    QByteArray m_themeMode = "light";
    QByteArray m_language = "system en";
    int m_revision = 0;
    quint64 m_closeGeneration = 0;
    QDeadlineTimer m_checkDeadline;
    bool m_checking = false;
    bool m_closing = false;
};
