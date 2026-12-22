#include "iec61850clientsessionmanager.h"

#include "iec61850clientcontroller.h"

Iec61850ClientSessionManager::Iec61850ClientSessionManager(QObject *parent)
    : QObject(parent)
{
    m_active = createController();
}

Iec61850ClientController *Iec61850ClientSessionManager::createController()
{
    auto *controller = new Iec61850ClientController(this);
    controller->setIedSearchText(m_iedSearchText);
    controller->m_connectionAllowed = [this] {
        if (activeConnectionCount() >= MaximumConnections)
            return false;
        for (const auto *session : m_sessions) {
            if (session->loading())
                return false;
        }
        return true;
    };
    controller->m_modelReplacementAllowed = [this] { return modelReplacementAllowed(); };
    connect(controller, &Iec61850ClientController::stateChanged,
            this, &Iec61850ClientSessionManager::sessionsChanged);
    connect(controller, &Iec61850ClientController::selectionChanged,
            this, &Iec61850ClientSessionManager::sessionsChanged);
    connect(controller, &Iec61850ClientController::loadingChanged,
            this, &Iec61850ClientSessionManager::sessionsChanged);
    connect(controller, &Iec61850ClientController::addressTextChanged,
            this, &Iec61850ClientSessionManager::sessionsChanged);
    connect(controller, &Iec61850ClientController::configurationChanged,
            this, &Iec61850ClientSessionManager::sessionsChanged);
    connect(controller, &Iec61850ClientController::modelLoaded, this,
            [this, controller] { resetOtherSessions(controller); });
    m_sessions.append(controller);
    return controller;
}

int Iec61850ClientSessionManager::activeConnectionCount() const
{
    int count = 0;
    for (const auto *session : m_sessions)
        count += session->connected() || session->connecting();
    return count;
}

bool Iec61850ClientSessionManager::modelReplacementAllowed() const
{
    if (activeConnectionCount() > 0)
        return false;
    for (const auto *session : m_sessions) {
        if (session->loading())
            return false;
    }
    return true;
}

QVariantMap Iec61850ClientSessionManager::iedStates() const
{
    QVariantMap result;
    for (const auto *session : m_sessions) {
        const QString name = session->currentIedName();
        if (!name.isEmpty() && (session->connected() || session->connecting()))
            result.insert(name, session->connected() ? QStringLiteral("connected")
                                                     : QStringLiteral("connecting"));
    }
    return result;
}

QVariantList Iec61850ClientSessionManager::directSessions() const
{
    QVariantList result;
    for (int i = 0; i < m_sessions.size(); ++i) {
        const auto *session = m_sessions.at(i);
        QString name = session->currentIedName();
        if (!session->addressText().isEmpty()) {
            const QString endpoint = QStringLiteral("%1:%2").arg(session->addressText(), session->portText());
            name = name.isEmpty() ? endpoint : name + QStringLiteral(" · ") + endpoint;
        }
        if (name.isEmpty())
            name = tr("直连 %1").arg(i + 1);
        if (session->connected())
            name += tr("（已连接）");
        else if (session->connecting())
            name += tr("（正在连接）");
        result.append(QVariantMap{{QStringLiteral("label"), name},
                                  {QStringLiteral("connected"), session->connected()},
                                  {QStringLiteral("connecting"), session->connecting()}});
    }
    return result;
}

QVariantList Iec61850ClientSessionManager::logControllers() const
{
    QVariantList result;
    result.reserve(m_sessions.size());
    for (auto *session : m_sessions)
        result.append(QVariant::fromValue(session->logController()));
    return result;
}

int Iec61850ClientSessionManager::activeSessionIndex() const
{
    return m_sessions.indexOf(m_active);
}

bool Iec61850ClientSessionManager::canSwitch() const
{
    return m_active && !m_active->loading() && !m_active->hasPendingControlOperation();
}

void Iec61850ClientSessionManager::setActive(Iec61850ClientController *controller)
{
    if (m_active == controller)
        return;
    if (m_active->autoRefreshSuspended())
        m_active->setAutoRefreshSuspended(false);
    m_active = controller;
    clearError();
    emit activeChanged();
    emit sessionsChanged();
}

bool Iec61850ClientSessionManager::selectIed(int visibleRow)
{
    if (!canSwitch())
        return fail(tr("请等待模型加载或当前控制操作结束后再切换 IED"));
    if (!m_active->hasModel())
        return m_active->selectIed(visibleRow);
    const QModelIndex proxyIndex = m_active->m_iedFilter.index(visibleRow, 0);
    if (!proxyIndex.isValid())
        return fail(tr("所选 IED 不存在"));
    const int sourceRow = m_active->m_iedFilter.mapToSource(proxyIndex).row();
    const auto *row = m_active->m_ieds.row(sourceRow);
    if (!row)
        return fail(tr("所选 IED 不存在"));
    const QString name = row->name;
    if (name == m_active->currentIedName())
        return true;
    Iec61850ClientController *target = nullptr;
    for (auto *session : m_sessions) {
        if (session != m_active && session->hasModel() && session->currentIedName() == name) {
            target = session;
            break;
        }
    }
    if (!target && !m_active->connected() && !m_active->connecting()) {
        clearError();
        const bool selected = m_active->selectIed(visibleRow);
        if (selected && m_active->m_iedAddresses.value(name).isEmpty())
            m_active->setAddressText({});
        return selected;
    }
    if (!target) {
        target = createController();
        target->copyEngineeringModelFrom(*m_active, sourceRow);
    }
    auto *previous = m_active;
    setActive(target);
    // 退出检查被拦截后，切回其它 IED 保存快照时也要保留当前端的未保存内容。
    if (!previous->connected() && !previous->connecting()
        && !previous->logController()->snapshotUnsaved()) {
        m_sessions.removeOne(previous);
        previous->deleteLater();
        emit sessionsChanged();
    }
    return true;
}

void Iec61850ClientSessionManager::setIedSearchText(const QString &text)
{
    m_iedSearchText = text;
    for (auto *session : m_sessions)
        session->setIedSearchText(text);
}

bool Iec61850ClientSessionManager::addDirectSession()
{
    if (!canSwitch())
        return fail(tr("请等待当前控制操作结束后再切换"));
    if (m_active->hasModel())
        return fail(tr("工程模型模式请从 IED 列表选择设备"));
    if (m_sessions.size() >= MaximumConnections)
        return fail(tr("最多保留 10 个直连会话，请先移除已断开的会话"));
    auto *session = createController();
    session->setAddressText({});
    setActive(session);
    return true;
}

bool Iec61850ClientSessionManager::selectDirectSession(int index)
{
    if (!canSwitch())
        return fail(tr("请等待当前控制操作结束后再切换"));
    if (index < 0 || index >= m_sessions.size() || m_active->hasModel())
        return false;
    setActive(m_sessions.at(index));
    return true;
}

bool Iec61850ClientSessionManager::removeDirectSession()
{
    if (m_active->hasModel() || m_sessions.size() <= 1 || m_active->connected()
        || m_active->connecting() || !canSwitch())
        return fail(tr("请先断开当前连接，至少保留一个会话"));
    auto *removed = m_active;
    const int index = m_sessions.indexOf(removed);
    m_sessions.removeAt(index);
    setActive(m_sessions.at(qMin(index, m_sessions.size() - 1)));
    removed->deleteLater();
    emit sessionsChanged();
    return true;
}

void Iec61850ClientSessionManager::resetOtherSessions(Iec61850ClientController *keeper)
{
    const auto oldSessions = m_sessions;
    for (auto *session : oldSessions) {
        if (session == keeper)
            continue;
        m_sessions.removeOne(session);
        session->deleteLater();
    }
    clearError();
    emit sessionsChanged();
}

bool Iec61850ClientSessionManager::requestClose()
{
    for (auto *session : m_sessions)
        session->requestClose();
    return true;
}

bool Iec61850ClientSessionManager::fail(const QString &message)
{
    m_errorText = message;
    emit errorChanged();
    return false;
}

void Iec61850ClientSessionManager::clearError()
{
    if (m_errorText.isEmpty())
        return;
    m_errorText.clear();
    emit errorChanged();
}
