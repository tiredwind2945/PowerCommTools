#include "powercommappruntimeservice.h"

#include <QEvent>

using PowerComm::App::AppError;
using PowerComm::App::ProjectRuntimeState;

PowerCommAppRuntimeService::PowerCommAppRuntimeService(QObject *parent)
    : QObject(parent), m_runtime(this)
{
    connect(&m_runtime, &PowerComm::App::ProjectRuntime::stateChanged, this,
            [this](ProjectRuntimeState, const AppError &) {
        emit stateChanged();
    });
    connect(&m_runtime, &PowerComm::App::ProjectRuntime::runtimeError,
            this, &PowerCommAppRuntimeService::recordError);
}

PowerCommAppRuntimeService::~PowerCommAppRuntimeService()
{
    (void)m_runtime.stop();
}

int PowerCommAppRuntimeService::state() const noexcept
{
    return static_cast<int>(m_runtime.state());
}

QString PowerCommAppRuntimeService::stateText() const
{
    switch (m_runtime.state()) {
    case ProjectRuntimeState::Empty: return tr("Not loaded");
    case ProjectRuntimeState::Ready: return tr("Ready");
    case ProjectRuntimeState::Starting: return tr("Starting");
    case ProjectRuntimeState::Running: return tr("Running");
    case ProjectRuntimeState::Degraded: return tr("Degraded");
    case ProjectRuntimeState::Stopping: return tr("Stopping");
    case ProjectRuntimeState::Stopped: return tr("Stopped");
    case ProjectRuntimeState::Error: return tr("Error");
    }
    return tr("Unknown");
}

bool PowerCommAppRuntimeService::loaded() const noexcept
{
    return m_runtime.state() != ProjectRuntimeState::Empty;
}

bool PowerCommAppRuntimeService::running() const noexcept
{
    return m_runtime.state() == ProjectRuntimeState::Running
        || m_runtime.state() == ProjectRuntimeState::Degraded;
}

int PowerCommAppRuntimeService::lastErrorCode() const noexcept
{
    return static_cast<int>(m_lastError.code);
}

QString PowerCommAppRuntimeService::lastError() const
{
    return m_lastError.message;
}

QVariantMap PowerCommAppRuntimeService::lastErrorContext() const
{
    QVariantMap context = m_lastError.context;
    if (m_lastError.cause) {
        context.insert(QStringLiteral("coreDomain"),
                       static_cast<int>(m_lastError.cause->domain));
        context.insert(QStringLiteral("coreCode"),
                       static_cast<int>(m_lastError.cause->code));
        context.insert(QStringLiteral("coreMessage"), m_lastError.cause->message);
        context.insert(QStringLiteral("coreContext"), m_lastError.cause->context);
    }
    return context;
}

PowerComm::App::AppStatus PowerCommAppRuntimeService::loadProject(
    const PowerComm::App::ProjectModel &project,
    const PowerComm::App::ResolvedProjectResources &resources,
    std::shared_ptr<PowerComm::App::EndpointFactory> factory)
{
    const auto status = m_runtime.load(project, resources, std::move(factory));
    if (!status)
        recordError(status.error());
    else
        clearLastError();
    return status;
}

bool PowerCommAppRuntimeService::start()
{
    const auto status = m_runtime.start();
    if (!status)
        recordError(status.error());
    return status.isSuccess();
}

bool PowerCommAppRuntimeService::stop()
{
    const auto status = m_runtime.stop();
    if (!status)
        recordError(status.error());
    return status.isSuccess();
}

void PowerCommAppRuntimeService::clearLastError()
{
    if (!m_lastError)
        return;
    m_lastError = {};
    emit lastErrorChanged();
}

void PowerCommAppRuntimeService::recordError(const AppError &error)
{
    if (!error)
        return;
    m_lastError = error;
    emit lastErrorChanged();
}

bool PowerCommAppRuntimeService::event(QEvent *event)
{
    if (event->type() == QEvent::LanguageChange)
        emit stateChanged();
    return QObject::event(event);
}
