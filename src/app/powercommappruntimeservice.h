#pragma once

#include <powercomm/app/powercommapp.h>

#include <QObject>
#include <QString>
#include <QVariantMap>

#include <memory>

class PowerCommAppRuntimeService final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString stateText READ stateText NOTIFY stateChanged)
    Q_PROPERTY(bool loaded READ loaded NOTIFY stateChanged)
    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(int lastErrorCode READ lastErrorCode NOTIFY lastErrorChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(QVariantMap lastErrorContext READ lastErrorContext NOTIFY lastErrorChanged)

public:
    explicit PowerCommAppRuntimeService(QObject *parent = nullptr);
    ~PowerCommAppRuntimeService() override;

    int state() const noexcept;
    QString stateText() const;
    bool loaded() const noexcept;
    bool running() const noexcept;
    int lastErrorCode() const noexcept;
    QString lastError() const;
    QVariantMap lastErrorContext() const;

    PowerComm::App::AppStatus loadProject(
        const PowerComm::App::ProjectModel &project,
        const PowerComm::App::ResolvedProjectResources &resources,
        std::shared_ptr<PowerComm::App::EndpointFactory> factory = {});
    PowerComm::App::ProjectRuntime *runtime() noexcept { return &m_runtime; }
    const PowerComm::App::ProjectRuntime *runtime() const noexcept { return &m_runtime; }

    Q_INVOKABLE bool start();
    Q_INVOKABLE bool stop();
    Q_INVOKABLE void clearLastError();

signals:
    void stateChanged();
    void lastErrorChanged();

private:
    bool event(QEvent *event) override;
    void recordError(const PowerComm::App::AppError &error);

    PowerComm::App::ProjectRuntime m_runtime;
    PowerComm::App::AppError m_lastError;
};
