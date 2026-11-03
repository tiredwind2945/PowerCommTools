#include "iec104connectionmodel.h"
#include "iec104connectionvalidation.h"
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
    : QAbstractListModel(parent), m_drafts(this)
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

int Iec104ConnectionModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QHash<int, QByteArray> Iec104ConnectionModel::roleNames() const
{
    return {{NameRole, "connectionName"}, {AddressRole, "serverAddress"},
            {PortRole, "serverPort"}, {CommonAddressRole, "commonAddress"},
            {StateRole, "stateText"}, {ConnectedRole, "connected"},
            {PointTableRole, "pointTableName"}, {ImportingRole, "importing"}, {ErrorRole, "errorText"}};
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
    controller->setTypeFilter(QStringLiteral("yx"));
    beginInsertRows({}, count(), count());
    m_connections.append({id, name, controller});
    endInsertRows();
    controller->setSettingsWriter([this] { return persist(); });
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

QString Iec104ConnectionModel::validate(const QString &name, const QString &address, int port, int ca) const
{
    if (name.trimmed().isEmpty() || name.trimmed().size() > 80) return tr("连接名称须为 1–80 个字符。");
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
    persist();
    return true;
}

bool Iec104ConnectionModel::addConnection(const QString &name, const QString &address, int port, int ca)
{
    if (count() >= maximumConnections) return fail(tr("最多保存 64 条连接。"));
    const QString error = validate(name, address, port, ca);
    if (!error.isEmpty()) return fail(error);
    for (const auto &entry : m_connections) {
        const auto *c = entry.controller;
        if (QHostAddress(c->serverAddress()) == QHostAddress(address.trimmed())
            && c->serverPort() == port && c->commonAddress() == ca)
            return fail(tr("已存在相同 IP、端口和公共地址的连接。"));
    }
    Iec104Shared::ClientConnectionSettings settings;
    settings.serverAddress = address.trimmed(); settings.serverPort = port; settings.commonAddress = ca;
    append(newId(), name.trimmed(), new Iec104ClientController(settings, this));
    // Creation does not steal focus from a command in progress or connect automatically.
    if (persist()) return true;
    auto *added = m_connections.last().controller;
    beginRemoveRows({}, count() - 1, count() - 1);
    m_connections.removeLast();
    endRemoveRows();
    added->setSettingsWriter({});
    disconnect(added, nullptr, this, nullptr);
    added->deleteLater();
    emit countChanged();
    return false;
}

bool Iec104ConnectionModel::renameConnection(int row, const QString &name)
{
    if (row < 0 || row >= count()) return fail(tr("连接不存在。"));
    if (name.trimmed().isEmpty() || name.trimmed().size() > 80) return fail(tr("连接名称须为 1–80 个字符。"));
    const auto previous = m_connections[row].name;
    m_connections[row].name = name.trimmed();
    const bool saved = persist();
    if (!saved) m_connections[row].name = previous;
    emit dataChanged(index(row), index(row), {NameRole});
    if (row == m_activeIndex) emit activeChanged();
    return saved;
}

bool Iec104ConnectionModel::configureConnection(int row, const QString &name, const QString &address, int port)
{
    if (row < 0 || row >= count()) return fail(tr("连接不存在。"));
    auto *c = m_connections.at(row).controller;
    const auto error = validate(name, address, port, c->commonAddress());
    if (!error.isEmpty()) return fail(error);
    for (int other = 0; other < count(); ++other) {
        const auto *target = m_connections.at(other).controller;
        if (other != row && QHostAddress(target->serverAddress()) == QHostAddress(address.trimmed())
            && target->serverPort() == port && target->commonAddress() == c->commonAddress())
            return fail(tr("已存在相同 IP、端口和公共地址的连接。"));
    }
    if (address.trimmed() != c->serverAddress() || port != c->serverPort()) {
        if (!c->saveConfiguration(address, port)) return fail(c->errorText());
    }
    return renameConnection(row, name);
}

bool Iec104ConnectionModel::removeConnection(int row)
{
    if (row < 0 || row >= count()) return fail(tr("连接不存在。"));
    if (count() == 1) return fail(tr("至少保留一条连接。"));
    auto *c = m_connections.at(row).controller;
    if (c->connected() || c->connecting() || c->retryPending() || c->importing()
        || c->commandBusy() || c->commandSelected())
        return fail(tr("请先断开连接、停止重连并等待导入或命令结束后再移除。"));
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
    disconnect(c, nullptr, this, nullptr);
    emit activeChanged();
    emit countChanged();
    c->deleteLater();
    return true;
}

bool Iec104ConnectionModel::beginImport(const QList<QUrl> &files, const QString &encoding)
{
    if (files.isEmpty() || files.size() + count() > maximumConnections)
        return fail(tr("请选择点表文件，连接总数不得超过 64。"));
    if (encoding != QStringLiteral("UTF-8") && encoding != QStringLiteral("GB18030"))
        return fail(tr("不支持的 CSV 编码。"));
    m_drafts.start(files, encoding);
    return fail({});
}

bool Iec104ConnectionModel::commitImport()
{
    if (m_drafts.busy() || m_drafts.readyCount() == 0) return fail(tr("请等待解析完成，并至少保留一份有效点表。"));
    if (count() + m_drafts.readyCount() > maximumConnections) return fail(tr("最多保存 64 条连接。"));
    QSet<QString> endpoints;
    for (const auto &c : m_connections)
        endpoints.insert(QHostAddress(c.controller->serverAddress()).toString() + QLatin1Char('/')
            + QString::number(c.controller->serverPort()) + QLatin1Char('/') + QString::number(c.controller->commonAddress()));
    for (const auto &d : m_drafts.drafts()) {
        if (!d.ready) continue;
        const auto error = validate(d.name, d.address, d.port.toInt(), d.commonAddress.toInt());
        if (!error.isEmpty()) return fail(d.name + QStringLiteral(": ") + error);
        bool caOk = false;
        d.commonAddress.toInt(&caOk);
        if (!caOk) return fail(tr("请输入整数公共地址。"));
        const auto endpoint = QHostAddress(d.address.trimmed()).toString() + QLatin1Char('/')
            + QString::number(d.port.toInt()) + QLatin1Char('/') + QString::number(d.commonAddress.toInt());
        if (endpoints.contains(endpoint)) return fail(tr("存在相同 IP、端口和公共地址的连接，请修改重复项。"));
        endpoints.insert(endpoint);
    }
    for (const auto &d : m_drafts.drafts()) {
        if (!d.ready) continue;
        d.controller->saveConfiguration(d.address, d.port.toInt());
        d.controller->applyAdvancedSettings(d.commonAddress.toInt(), {});
        append(newId(), d.name.trimmed(), d.controller);
    }
    if (!persist()) {
        // Keep successful parses available for retry without duplicating connections.
        const int added = m_drafts.readyCount();
        beginRemoveRows({}, count() - added, count() - 1);
        for (int i = 0; i < added; ++i) {
            auto *c = m_connections.takeLast().controller;
            c->setSettingsWriter({});
            disconnect(c, nullptr, this, nullptr);
            c->setParent(&m_drafts);
        }
        endRemoveRows();
        emit countChanged();
        return false;
    }
    m_drafts.clear();
    return true;
}
