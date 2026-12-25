#include "iec104settings.h"

#include "settingsservice.h"

#include <QSet>
#include <QUuid>
#include <QtGlobal>

namespace {
constexpr auto clientSettingsGroup = "protocols/iec104/client";
constexpr auto clientLegacySettingsGroup = "iec104Client";
const QString defaultServerGroup = QStringLiteral("protocols/iec104/server");
constexpr auto serverLegacySettingsGroup = "iec104server";
// 点表目录只是最近使用位置，客户端与服务端共用一个键，结构简单不需要 schema 版本。
constexpr auto pointTableSettingsGroup = "protocols/iec104/pointtable";
constexpr auto pointTableDirectoryKey = "directory";
// 服务端点表路径与监听参数同组：只记录文件位置，点表数据本身不写入设置。
constexpr auto serverPointTablePathKey = "pointTablePath";
constexpr auto displaySettingsGroup = "protocols/iec104/display";
constexpr int settingsSchemaVersion = 1;

QVariantMap readGroup(const char *group, const char *legacyGroup)
{
    return SettingsService::readVersionedGroup(
        QString::fromLatin1(group), settingsSchemaVersion,
        {QString::fromLatin1(legacyGroup)});
}

QVariantMap readServerGroup()
{
    const auto group = Iec104Shared::serverSettingsGroup();
    return SettingsService::readVersionedGroup(
        group, settingsSchemaVersion,
        group == defaultServerGroup ? QStringList{QString::fromLatin1(serverLegacySettingsGroup)}
                                    : QStringList{});
}

QString serverFeedbackGroup()
{
    const auto group = Iec104Shared::serverSettingsGroup();
    return group == defaultServerGroup ? QStringLiteral("protocols/iec104/serverfeedback")
                                       : group + QStringLiteral("/feedback");
}
}

namespace Iec104Shared {

bool isNewWorkspace()
{
    // 只检查是否留有键，避免重复读取整份连接列表。显式空路径和旧版单站也属于历史配置。
    return SettingsService::isGroupEmpty(QStringLiteral("protocols/iec104"))
        && SettingsService::isGroupEmpty(QString::fromLatin1(clientLegacySettingsGroup))
        && SettingsService::isGroupEmpty(QString::fromLatin1(serverLegacySettingsGroup));
}

ClientConnectionSettings loadClientConnectionSettings()
{
    return clientConnectionSettingsFromMap(readGroup(clientSettingsGroup, clientLegacySettingsGroup));
}

ClientConnectionSettings clientConnectionSettingsFromMap(const QVariantMap &values)
{
    ClientConnectionSettings settings;
    settings.serverAddress = values.value(QStringLiteral("serverAddress"),
                                          settings.serverAddress).toString();
    settings.serverPort = values.value(QStringLiteral("serverPort"),
                                       settings.serverPort).toInt();
    // 越界或损坏的历史值收敛到合法范围后再交给界面和 Core。
    settings.commonAddress = qBound(0,
        values.value(QStringLiteral("commonAddress"), settings.commonAddress).toInt(), 65535);
    const int addressSize = values.value(QStringLiteral("commonAddressSize"), 2).toInt();
    // 损坏的长度或地址组合回退到兼容旧配置的双字节模式，保留原地址。
    if (addressSize == 1 && settings.commonAddress >= 1 && settings.commonAddress <= 254)
        settings.commonAddressSize = 1;
    settings.localAddress = values.value(QStringLiteral("localAddress"),
                                         settings.localAddress).toString().trimmed();
    settings.autoReconnect = values.value(QStringLiteral("autoReconnect"),
                                          settings.autoReconnect).toBool();
    settings.reconnectIntervalMs = boundedReconnectIntervalMs(
        values.value(QStringLiteral("reconnectInterval"), settings.reconnectIntervalMs).toInt());
    settings.pointTablePath = values.value(QStringLiteral("pointTablePath"),
                                           settings.pointTablePath).toString().trimmed();
    return settings;
}

bool saveClientConnectionSettings(const ClientConnectionSettings &settings)
{
    return SettingsService::writeVersionedGroup(
        QString::fromLatin1(clientSettingsGroup), settingsSchemaVersion,
        clientConnectionSettingsToMap(settings));
}

QVariantMap clientConnectionSettingsToMap(const ClientConnectionSettings &settings)
{
    return {{QStringLiteral("serverAddress"), settings.serverAddress},
         {QStringLiteral("serverPort"), settings.serverPort},
         {QStringLiteral("commonAddress"), settings.commonAddress},
         {QStringLiteral("commonAddressSize"), settings.commonAddressSize},
         {QStringLiteral("localAddress"), settings.localAddress},
         {QStringLiteral("autoReconnect"), settings.autoReconnect},
         {QStringLiteral("reconnectInterval"),
          boundedReconnectIntervalMs(settings.reconnectIntervalMs)},
         {QStringLiteral("pointTablePath"), settings.pointTablePath}};
}

int boundedReconnectIntervalMs(int milliseconds)
{
    return qBound(MinimumReconnectIntervalMs, milliseconds, MaximumReconnectIntervalMs);
}

QString serverSettingsGroup()
{
    // 旧列表允许移除 default，不能仅因其设置还在就优先恢复它。
    // 只接受旧版本能显示的条目，绝不直接用 activeId 拼接路径。
    const QString listGroup = QStringLiteral("protocols/iec104/serverInstances");
    const auto saved = SettingsService::readGroup(listGroup);
    const auto activeId = saved.value(QStringLiteral("activeId")).toString();
    const auto items = saved.value(QStringLiteral("instances")).toList();
    QString firstGroup;
    QSet<QString> ids, names;
    for (const auto &value : items) {
        if (ids.size() == 8) break;
        const auto item = value.toMap();
        const auto id = item.value(QStringLiteral("id")).toString();
        const auto name = item.value(QStringLiteral("name")).toString().trimmed();
        const bool isDefault = id == QStringLiteral("default");
        const QUuid uuid(id);
        if (!isDefault && (uuid.isNull() || uuid.toString(QUuid::WithoutBraces) != id))
            continue;
        if (ids.contains(id) || names.contains(name) || name.isEmpty() || name.size() > 80)
            continue;
        ids.insert(id);
        names.insert(name);
        const auto group = isDefault ? defaultServerGroup : listGroup + '/' + id;
        if (id == activeId) return group;
        if (firstGroup.isEmpty()) firstGroup = group;
    }
    return firstGroup.isEmpty() ? defaultServerGroup : firstGroup;
}

bool hasStoredServerOptions()
{
    const QVariantMap values = readServerGroup();
    // 点表路径与监听参数同组保存：只有点表记录的配置不算“已保存监听参数”，
    // 否则构造期会多触发一次无意义的参数校验。
    return values.contains(QStringLiteral("port"))
        || values.contains(QStringLiteral("maximum"))
        || values.contains(QStringLiteral("interrogation"))
        || values.contains(QStringLiteral("clockSync"));
}

ServerOptions loadServerOptions()
{
    const QVariantMap values = readServerGroup();
    ServerOptions options;
    // 历史配置里的 address/ca 键有意忽略：监听 IP 与公共地址属于
    // 高级配置，仅当前会话生效，不再从持久化配置恢复。
    options.port = values.value(QStringLiteral("port"), options.port).toInt();
    options.maximumClients = values.value(QStringLiteral("maximum"),
                                          options.maximumClients).toInt();
    options.automaticInterrogation = values.value(QStringLiteral("interrogation"),
                                                  options.automaticInterrogation).toBool();
    options.clockSync = values.value(QStringLiteral("clockSync"),
                                     options.clockSync).toBool();
    return options;
}

bool saveServerOptions(const ServerOptions &options)
{
    return SettingsService::writeVersionedGroup(
        serverSettingsGroup(), settingsSchemaVersion,
        {{QStringLiteral("port"), options.port},
         {QStringLiteral("maximum"), options.maximumClients},
         {QStringLiteral("interrogation"), options.automaticInterrogation},
         {QStringLiteral("clockSync"), options.clockSync}});
}

QString loadServerPointTablePath()
{
    return readServerGroup().value(QString::fromLatin1(serverPointTablePathKey))
        .toString().trimmed();
}

QByteArray loadServerPointTableDigest()
{
    return readServerGroup().value(QStringLiteral("pointTableDigest")).toByteArray();
}

bool saveServerPointTable(const QString &path, const QByteArray &digest)
{
    return SettingsService::writeVersionedGroup(
        serverSettingsGroup(), settingsSchemaVersion,
        {{QString::fromLatin1(serverPointTablePathKey), path.trimmed()},
         {QStringLiteral("pointTableDigest"), digest}});
}

QVariantList loadServerFeedbackMappings(const QByteArray &fileDigest)
{
    if (fileDigest.isEmpty()) return {};
    return SettingsService::readGroup(serverFeedbackGroup())
        .value(QString::fromLatin1(fileDigest)).toList();
}

bool saveServerFeedbackMappings(const QByteArray &fileDigest, const QVariantList &mappings)
{
    if (fileDigest.isEmpty()) return false;
    return SettingsService::writeGroup(serverFeedbackGroup(),
                                       {{QString::fromLatin1(fileDigest), mappings}});
}

QString loadPointTableDirectory()
{
    return SettingsService::readGroup(QString::fromLatin1(pointTableSettingsGroup))
        .value(QString::fromLatin1(pointTableDirectoryKey)).toString();
}

bool savePointTableDirectory(const QString &directory)
{
    if (directory.trimmed().isEmpty())
        return false;
    return SettingsService::writeGroup(
        QString::fromLatin1(pointTableSettingsGroup),
        {{QString::fromLatin1(pointTableDirectoryKey), directory}});
}

DisplaySettings loadDisplaySettings()
{
    const QVariantMap values = SettingsService::readGroup(
        QString::fromLatin1(displaySettingsGroup));
    DisplaySettings settings;
    settings.dataToolTips = values.value(QStringLiteral("dataToolTips"),
                                         settings.dataToolTips).toBool();
    return settings;
}

bool saveDisplaySettings(const DisplaySettings &settings)
{
    return SettingsService::writeGroup(
        QString::fromLatin1(displaySettingsGroup),
        {{QStringLiteral("dataToolTips"), settings.dataToolTips}});
}

}
