#include "iec104connectionmodel.h"
#include "iec104connectionvalidation.h"
#include "iec104pointimporter.h"
#include "settingsservice.h"
#include <QHostAddress>
#include <QSet>
#include <QUuid>

namespace {
const QString settingsGroup = QStringLiteral("protocols/iec104/clientConnections");
constexpr int maximumConnections = 64;
QString newId() { return QUuid::createUuid().toString(QUuid::WithoutBraces); }
}

Iec104ConnectionModel::Iec104ConnectionModel(QObject *parent)
    : QAbstractListModel(parent)
{
    const auto saved = SettingsService::readVersionedGroup(settingsGroup, 1);
    const auto values = saved.value(QStringLiteral("connections")).toList();
    QSet<QString> ids;
    for (const auto &value : values) {
        if (count() >= maximumConnections) break;
        const auto item = value.toMap();
        const QString id = item.value(QStringLiteral("id")).toString();
        const QString name = item.value(QStringLiteral("name")).toString().trimmed();
        if (id.isEmpty() || ids.contains(id) || name.isEmpty()) continue;
        ids.insert(id);
        append(id, name, new Iec104ClientController(
                   Iec104Shared::clientConnectionSettingsFromMap(item), this));
        if (id == saved.value(QStringLiteral("activeId")).toString()) m_activeIndex = count() - 1;
    }
    if (m_connections.isEmpty()) {
        append(newId(), tr("连接 1"), new Iec104ClientController(
                   Iec104Shared::loadClientConnectionSettings(), this));
    }
}

bool Iec104ConnectionModel::initializeFirstConnection()
{
    if (count() != 1 || !Iec104Shared::isNewWorkspace())
        return false;
    auto *client = activeController();
    // 仅首次本机联调使用环回地址，后续手动恢复示例不改连接参数。
    return client->applyServerEndpoint(QStringLiteral("127.0.0.1"), client->serverPort())
        && client->loadExamplePointTable();
}

int Iec104ConnectionModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

int Iec104ConnectionModel::maximumCount() const
{
    return maximumConnections;
}

QString Iec104ConnectionModel::suggestedName() const
{
    QSet<QString> names;
    for (const auto &entry : m_connections)
        names.insert(entry.name);
    for (int index = 1; ; ++index) {
        const QString candidate = tr("连接 %1").arg(index);
        if (!names.contains(candidate))
            return candidate;
    }
}

QHash<int, QByteArray> Iec104ConnectionModel::roleNames() const
{
    return {{NameRole, "connectionName"}, {AddressRole, "serverAddress"},
            {PortRole, "serverPort"}, {CommonAddressRole, "commonAddress"},
            {StateRole, "stateText"}, {ConnectedRole, "connected"},
            {PointTableRole, "pointTableName"}, {ImportingRole, "importing"}, {ErrorRole, "errorText"},
            {ImportMessageRole, "importMessage"}};
}

QVariant Iec104ConnectionModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= count()) return {};
    const auto &entry = m_connections.at(index.row());
    const auto *c = entry.controller;
    switch (role) {
    case NameRole: return entry.name;
    case AddressRole: return c->serverAddress();
    case PortRole: return c->serverPort();
    case CommonAddressRole: return c->commonAddress();
    case StateRole: return c->stateText();
    case ConnectedRole: return c->connected();
    case PointTableRole: return c->pointTableName();
    case ImportingRole: return c->importing();
    case ErrorRole: return c->errorText();
    case ImportMessageRole: return c->importMessage();
    default: return {};
    }
}

Iec104ClientController *Iec104ConnectionModel::activeController() const
{
    return m_connections.isEmpty() ? nullptr : m_connections.at(m_activeIndex).controller;
}

QString Iec104ConnectionModel::activeName() const
{
    return m_connections.isEmpty() ? QString() : m_connections.at(m_activeIndex).name;
}

QVariantList Iec104ConnectionModel::logControllers() const
{
    QVariantList result;
    for (const auto &c : m_connections)
        result.append(QVariant::fromValue(c.controller->logController()));
    return result;
}

void Iec104ConnectionModel::append(const QString &id, const QString &name, Iec104ClientController *controller)
{
    controller->setParent(this);
    controller->setConnectionIdentity(id, name);
    controller->setTypeFilter(QStringLiteral("yx"));
    beginInsertRows({}, count(), count());
    m_connections.append({id, name, controller});
    endInsertRows();
    controller->setSettingsWriter([this] { return persist(); });
    controller->setEndpointValidator([this, controller](const QString &address, int port, int ca) {
        return endpointConflict(address, port, ca, controller);
    });
    const auto update = [this, controller] {
        for (int row = 0; row < count(); ++row) {
            if (m_connections.at(row).controller == controller) {
                emit dataChanged(index(row), index(row));
                break;
            }
        }
    };
    connect(controller, &Iec104ClientController::connectionStateChanged, this, update);
    connect(controller, &Iec104ClientController::configurationChanged, this, update);
    connect(controller, &Iec104ClientController::importChanged, this, update);
    connect(controller, &Iec104ClientController::errorTextChanged, this, update);
    emit countChanged();
}

bool Iec104ConnectionModel::fail(const QString &error)
{
    if (m_error != error) { m_error = error; emit errorChanged(); }
    return error.isEmpty();
}

bool Iec104ConnectionModel::persist()
{
    QVariantList values;
    for (const auto &c : m_connections) {
        auto value = Iec104Shared::clientConnectionSettingsToMap(c.controller->connectionSettings());
        value.insert(QStringLiteral("id"), c.id);
        value.insert(QStringLiteral("name"), c.name);
        values.append(value);
    }
    if (!SettingsService::writeVersionedGroup(settingsGroup, 1,
          {{QStringLiteral("connections"), values},
           {QStringLiteral("activeId"), m_connections.at(m_activeIndex).id}}))
        return fail(tr("连接配置保存失败，请检查配置写入权限。"));
    return fail({});
}

QString Iec104ConnectionModel::endpointConflict(const QString &address, int port, int ca,
                                                  const Iec104ClientController *except) const
{
    const QHostAddress candidate(address.trimmed());
    for (const auto &entry : m_connections) {
        const auto *controller = entry.controller;
        if (controller != except && QHostAddress(controller->serverAddress()) == candidate
            && controller->serverPort() == port && controller->commonAddress() == ca)
            return tr("已存在相同 IP、端口和公共地址的连接。");
    }
    return {};
}

QString Iec104ConnectionModel::validateName(const QString &name, int ignoreRow) const
{
    const QString normalized = name.trimmed();
    if (normalized.isEmpty() || normalized.size() > 80) return tr("连接名称须为 1–80 个字符。");
    // 名称是连接卡片、日志来源和删除确认的唯一标识，重复会让现场分不清操作对象。
    for (int row = 0; row < count(); ++row) {
        if (row != ignoreRow && m_connections.at(row).name == normalized)
            return tr("已存在同名连接，请使用其他名称。");
    }
    return {};
}

QString Iec104ConnectionModel::validate(const QString &name, const QString &address, int port, int ca,
                                        int ignoreRow) const
{
    const QString nameError = validateName(name, ignoreRow);
    if (!nameError.isEmpty()) return nameError;
    if (!Iec104Shared::parseRemoteAddress(address.trimmed(), nullptr)) return tr("请输入有效的服务器 IP 地址。");
    if (!Iec104Shared::isValidPort(port)) return tr("端口必须在 1–65535 之间。");
    if (!Iec104Shared::isValidCommonAddress(ca)) return tr("公共地址必须在 0–65535 之间。");
    return {};
}

bool Iec104ConnectionModel::selectConnection(int row)
{
    if (row < 0 || row >= count()) return fail(tr("连接不存在。"));
    if (row == m_activeIndex) return fail({});
    if (activeController()->commandBusy() || activeController()->commandSelected())
        return fail(tr("当前命令正在执行或已预置，请先完成或撤销命令再切换连接。"));
    m_activeIndex = row;
    emit activeChanged();
    // 切换本身已生效；返回值只表示选择是否已写入配置，写失败时侧栏显示错误。
    return persist();
}

bool Iec104ConnectionModel::addConnection(const QString &name, const QString &address, int port, int ca)
{
    if (count() >= maximumCount())
        return fail(tr("最多保存 %1 条连接。").arg(maximumCount()));
    const QString error = validate(name, address, port, ca);
    if (!error.isEmpty()) return fail(error);
    const QString conflict = endpointConflict(address, port, ca);
    if (!conflict.isEmpty()) return fail(conflict);
    Iec104Shared::ClientConnectionSettings settings;
    settings.serverAddress = address.trimmed(); settings.serverPort = port; settings.commonAddress = ca;
    // 先随连接保存来源，由控制器异步恢复。即使创建后立即退出，重启也能加载示例。
    settings.pointTablePath = Iec104PointImporter::examplePath();
    append(newId(), name.trimmed(), new Iec104ClientController(settings, this));
    // Creation does not steal focus from a command in progress or connect automatically.
    if (persist()) return true;
    auto *added = m_connections.last().controller;
    beginRemoveRows({}, count() - 1, count() - 1);
    m_connections.removeLast();
    endRemoveRows();
    added->setSettingsWriter({});
    added->setEndpointValidator({});
    disconnect(added, nullptr, this, nullptr);
    added->deleteLater();
    emit countChanged();
    return false;
}

bool Iec104ConnectionModel::renameConnection(int row, const QString &name)
{
    if (row < 0 || row >= count()) return fail(tr("连接不存在。"));
    const QString nameError = validateName(name, row);
    if (!nameError.isEmpty()) return fail(nameError);
    const auto previous = m_connections[row].name;
    m_connections[row].name = name.trimmed();
    const bool saved = persist();
    if (!saved) {
        m_connections[row].name = previous;
    } else {
        m_connections[row].controller->setConnectionIdentity(m_connections[row].id,
                                                            m_connections[row].name);
    }
    emit dataChanged(index(row), index(row), {NameRole});
    if (row == m_activeIndex) emit activeChanged();
    return saved;
}

bool Iec104ConnectionModel::configureConnection(int row, const QString &name, const QString &address, int port)
{
    if (row < 0 || row >= count()) return fail(tr("连接不存在。"));
    auto *c = m_connections.at(row).controller;
    const auto error = validate(name, address, port, c->commonAddress(), row);
    if (!error.isEmpty()) return fail(error);
    const QString conflict = endpointConflict(address, port, c->commonAddress(), c);
    if (!conflict.isEmpty()) return fail(conflict);
    // 名称与端点必须整组保存：先只改内存，再由一次 persist() 落盘。
    // 否则地址先写入、改名失败时会留下"地址已改、名称回滚"的半更新状态。
    const QString previousAddress = c->serverAddress();
    const int previousPort = c->serverPort();
    const bool endpointChanged = address.trimmed() != previousAddress || port != previousPort;
    if (endpointChanged && !c->applyServerEndpoint(address.trimmed(), port))
        return fail(c->errorText());
    const QString previousName = m_connections[row].name;
    m_connections[row].name = name.trimmed();
    if (!persist()) {
        m_connections[row].name = previousName;
        if (endpointChanged)
            c->applyServerEndpoint(previousAddress, previousPort, false);
        emit dataChanged(index(row), index(row));
        return false;
    }
    c->setConnectionIdentity(m_connections[row].id, m_connections[row].name);
    emit dataChanged(index(row), index(row));
    if (row == m_activeIndex) emit activeChanged();
    return true;
}

bool Iec104ConnectionModel::removeConnection(int row)
{
    if (row < 0 || row >= count()) return fail(tr("连接不存在。"));
    if (count() == 1) return fail(tr("至少保留一条连接。"));
    auto *c = m_connections.at(row).controller;
    if (c->connected() || c->connecting() || c->retryPending() || c->importing() || c->eventExporting()
        || c->commandBusy() || c->commandSelected())
        return fail(tr("请先断开连接、停止重连并等待导入、导出或命令结束后再移除。"));
    const auto removed = m_connections.at(row);
    const int previousIndex = m_activeIndex;
    beginRemoveRows({}, row, row);
    m_connections.removeAt(row);
    if (m_activeIndex > row) --m_activeIndex;
    else if (m_activeIndex >= count()) m_activeIndex = count() - 1;
    endRemoveRows();
    if (!persist()) {
        beginInsertRows({}, row, row);
        m_connections.insert(row, removed);
        m_activeIndex = previousIndex;
        endInsertRows();
        return false;
    }
    c->setSettingsWriter({});
    c->setEndpointValidator({});
    disconnect(c, nullptr, this, nullptr);
    emit activeChanged();
    emit countChanged();
    c->deleteLater();
    return true;
}
