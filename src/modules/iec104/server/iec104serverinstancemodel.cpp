#include "iec104serverinstancemodel.h"

#include "iec104connectionvalidation.h"
#include "iec104pointimporter.h"
#include "iec104settings.h"
#include "settingsservice.h"

#include <QSet>
#include <QUuid>

namespace {
const QString listGroup = QStringLiteral("protocols/iec104/serverInstances");
const QString defaultId = QStringLiteral("default");
}

Iec104ServerInstanceModel::Iec104ServerInstanceModel(QObject *parent)
    : QAbstractListModel(parent)
{
    const auto saved = SettingsService::readVersionedGroup(listGroup, 1);
    const auto items = saved.value(QStringLiteral("instances")).toList();
    QSet<QString> ids, names;
    for (const auto &value : items) {
        if (count() >= maximumCount()) break;
        const auto item = value.toMap();
        const auto id = item.value(QStringLiteral("id")).toString();
        const auto name = item.value(QStringLiteral("name")).toString().trimmed();
        // ID 也是设置子组名，只接收本模型生成的规范 UUID 和兼容旧单站配置的 default。
        const QUuid uuid(id);
        if (id != defaultId && (uuid.isNull() || uuid.toString(QUuid::WithoutBraces) != id))
            continue;
        if (ids.contains(id) || names.contains(name) || name.isEmpty() || name.size() > 80)
            continue;
        ids.insert(id);
        names.insert(name);
        append({id, name, new Iec104ServerController(id, this)});
        if (id == saved.value(QStringLiteral("activeId")).toString())
            m_activeIndex = count() - 1;
    }
    if (m_instances.isEmpty())
        append({defaultId, suggestedName(), new Iec104ServerController(defaultId, this)});
}

int Iec104ServerInstanceModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QHash<int, QByteArray> Iec104ServerInstanceModel::roleNames() const
{
    return {{NameRole, "instanceName"}, {PortRole, "listenPort"}, {CommonAddressRole, "commonAddress"},
            {StateRole, "stateText"}, {RunningRole, "running"}, {BusyRole, "busy"},
            {ClientCountRole, "clientCount"}, {PointTableRole, "pointTableName"},
            {ImportingRole, "importing"}, {ImportMessageRole, "importMessage"},
            {ErrorRole, "errorText"}, {SimulationRole, "simulationActive"}};
}

QVariant Iec104ServerInstanceModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || !validRow(index.row())) return {};
    const auto &entry = m_instances.at(index.row());
    const auto *c = entry.controller;
    switch (role) {
    case NameRole: return entry.name;
    case PortRole: return c->listenPort();
    case CommonAddressRole: return c->commonAddress();
    case StateRole: return c->stateText();
    case RunningRole: return c->running();
    case BusyRole: return c->busy();
    case ClientCountRole: return c->clientCount();
    case PointTableRole: return c->pointTableName();
    case ImportingRole: return c->importing();
    case ImportMessageRole: return c->importMessage();
    case ErrorRole: return c->errorText();
    case SimulationRole: return c->simulationActive();
    default: return {};
    }
}

Iec104ServerController *Iec104ServerInstanceModel::activeController() const
{
    return m_instances.at(m_activeIndex).controller;
}

QString Iec104ServerInstanceModel::activeName() const
{
    return m_instances.at(m_activeIndex).name;
}

QVariantList Iec104ServerInstanceModel::logControllers() const
{
    QVariantList result;
    for (const auto &entry : m_instances)
        result.append(QVariant::fromValue(entry.controller->logController()));
    return result;
}

void Iec104ServerInstanceModel::append(const Instance &instance)
{
    auto *c = instance.controller;
    c->setInstanceName(instance.name);
    c->filterPoints(1);
    c->setPortValidator([this, c](int port) { return portError(port, c); });
    const auto update = [this, c] {
        for (int row = 0; row < count(); ++row) {
            if (m_instances.at(row).controller == c) {
                emit dataChanged(index(row), index(row));
                break;
            }
        }
    };
    connect(c, &Iec104ServerController::configurationChanged, this, update);
    connect(c, &Iec104ServerController::stateChanged, this, update);
    connect(c, &Iec104ServerController::sessionsChanged, this, update);
    connect(c, &Iec104ServerController::importChanged, this, update);
    connect(c, &Iec104ServerController::messageChanged, this, update);
    connect(c, &Iec104ServerController::simulationChanged, this, update);
    beginInsertRows({}, count(), count());
    m_instances.append(instance);
    endInsertRows();
}

QString Iec104ServerInstanceModel::suggestedName() const
{
    QSet<QString> names;
    for (const auto &entry : m_instances) names.insert(entry.name);
    for (int number = 1; ; ++number) {
        const auto candidate = tr("服务端 %1").arg(number);
        if (!names.contains(candidate)) return candidate;
    }
}

int Iec104ServerInstanceModel::suggestedPort() const
{
    int port = 2404;
    while (!portError(port).isEmpty()) ++port;
    return port;
}

bool Iec104ServerInstanceModel::setError(const QString &message)
{
    if (m_error != message) {
        m_error = message;
        emit errorChanged();
    }
    return message.isEmpty();
}

QString Iec104ServerInstanceModel::portError(int port, const Iec104ServerController *except) const
{
    for (const auto &entry : m_instances) {
        if (entry.controller != except && entry.controller->listenPort() == port)
            return tr("端口 %1 已由“%2”使用，请选择其他端口。").arg(port).arg(entry.name);
    }
    return {};
}

bool Iec104ServerInstanceModel::validate(const QString &name, int port, int maximumClients, int except)
{
    if (name.isEmpty() || name.size() > 80)
        return setError(tr("服务端名称须为 1–80 个字符。"));
    for (int row = 0; row < count(); ++row) {
        if (row != except && m_instances.at(row).name == name)
            return setError(tr("已存在同名服务端。"));
    }
    if (!Iec104Shared::isValidPort(port)) return setError(tr("端口必须为 1–65535。"));
    if (maximumClients < 1 || maximumClients > 10) return setError(tr("客户端数必须为 1–10。"));
    return setError(portError(port, validRow(except) ? m_instances.at(except).controller : nullptr));
}

bool Iec104ServerInstanceModel::saveList(const QList<Instance> &instances, int activeIndex)
{
    QVariantList items;
    for (const auto &instance : instances) {
        items.append(QVariantMap{{QStringLiteral("id"), instance.id},
                                 {QStringLiteral("name"), instance.name}});
    }
    if (!SettingsService::writeVersionedGroup(listGroup, 1,
            {{QStringLiteral("instances"), items},
             {QStringLiteral("activeId"), instances.at(activeIndex).id}}))
        return setError(tr("服务端列表保存失败，请检查配置写入权限。"));
    return setError({});
}

bool Iec104ServerInstanceModel::selectInstance(int row)
{
    if (!validRow(row)) return setError(tr("服务端不存在。"));
    if (row == m_activeIndex) return setError({});
    // 切换只保存选中项，避免把其他窗口增删过的列表覆盖成当前窗口的旧副本。
    const bool saved = SettingsService::writeSelection(
        listGroup, QStringLiteral("activeId"), m_instances.at(row).id);
    m_activeIndex = row;
    emit activeChanged();
    // 配置只读时切换仍已生效，右键菜单、导入等后续操作应继续。
    setError(saved ? QString{} : tr("已切换服务端，但未能保存当前选择，请检查配置写入权限。"));
    return true;
}

bool Iec104ServerInstanceModel::addInstance(const QString &name, int port, int maximumClients)
{
    return create(name.trimmed(), port, maximumClients, nullptr);
}

bool Iec104ServerInstanceModel::copyInstance(int row, const QString &name, int port)
{
    if (!validRow(row)) return setError(tr("服务端不存在。"));
    auto *source = m_instances.at(row).controller;
    if (source->importing()) return setError(tr("请等待点表导入完成再复制。"));
    return create(name.trimmed(), port, source->maximumClients(), source);
}

bool Iec104ServerInstanceModel::create(const QString &name, int port, int maximumClients,
                                      Iec104ServerController *source)
{
    if (count() >= maximumCount())
        return setError(tr("最多保存 %1 个服务端。").arg(maximumCount()));
    if (!validate(name, port, maximumClients)) return false;
    const auto id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    auto *c = new Iec104ServerController(id, this);
    const Instance instance{id, name, c};
    auto proposed = m_instances;
    proposed.append(instance);
    // 发布列表前记住新站的示例来源，避免用户在异步导入完成前退出而丢失默认点表。
    const bool configured = source
        ? c->copySettingsFrom(*source, port)
        : c->saveConfiguration(QString::number(port), QString::number(maximumClients))
            && Iec104Shared::saveServerPointTable(Iec104PointImporter::examplePath(), {}, id);
    if (!configured || !saveList(proposed, count())) {
        if (!configured) setError(c->errorText().isEmpty() ? tr("服务端配置保存失败。") : c->errorText());
        SettingsService::removeGroup(Iec104Shared::serverSettingsGroup(id));
        c->deleteLater();
        return false;
    }
    if (!source)
        c->loadExamplePointTable();
    append(instance);
    m_activeIndex = count() - 1;
    emit countChanged();
    emit activeChanged();
    return true;
}

bool Iec104ServerInstanceModel::configureInstance(int row, const QString &name, int port, int maximumClients)
{
    if (!validRow(row)) return setError(tr("服务端不存在。"));
    const auto normalized = name.trimmed();
    if (!validate(normalized, port, maximumClients, row)) return false;
    auto *c = m_instances.at(row).controller;
    if (c->running() || c->busy() || c->importing() || c->sending() || c->simulationActive())
        return setError(tr("请先停止监听并等待当前操作完成。"));
    const auto oldPort = QString::number(c->listenPort());
    const auto oldMaximum = QString::number(c->maximumClients());
    if (!c->saveConfiguration(QString::number(port), QString::number(maximumClients)))
        return setError(c->errorText());
    if (normalized == m_instances.at(row).name) return setError({});
    auto proposed = m_instances;
    proposed[row].name = normalized;
    if (!saveList(proposed, m_activeIndex)) {
        c->saveConfiguration(oldPort, oldMaximum);
        return false;
    }
    m_instances[row].name = normalized;
    c->setInstanceName(normalized);
    emit dataChanged(index(row), index(row), {NameRole});
    if (row == m_activeIndex) emit activeChanged();
    return true;
}

bool Iec104ServerInstanceModel::removeInstance(int row)
{
    if (!validRow(row)) return setError(tr("服务端不存在。"));
    if (count() == 1) return setError(tr("至少保留一个服务端。"));
    const auto removed = m_instances.at(row);
    auto *c = removed.controller;
    if (c->running() || c->busy() || c->importing() || c->sending() || c->simulationActive())
        return setError(tr("请先停止监听、模拟并等待当前操作完成。"));
    const auto *log = c->logController();
    if (log->snapshotUnsaved() || log->exporting() || log->recording())
        return setError(tr("请先处理未保存的快照、完成导出并停止录制。"));
    auto proposed = m_instances;
    proposed.removeAt(row);
    const int next = row < m_activeIndex ? m_activeIndex - 1 : qMin(m_activeIndex, count() - 2);
    if (!saveList(proposed, next)) return false;
    beginRemoveRows({}, row, row);
    m_instances.removeAt(row);
    m_activeIndex = next;
    endRemoveRows();
    c->setPortValidator({});
    disconnect(c, nullptr, this, nullptr);
    emit countChanged();
    emit activeChanged();
    c->deleteLater();
    // 默认站沿用旧的独立控制器设置，该兼容组不随列表条目一起删除。
    if (removed.id != defaultId && !SettingsService::removeGroup(Iec104Shared::serverSettingsGroup(removed.id)))
        setError(tr("服务端已移除，但未能清理其配置。"));
    return true;
}
