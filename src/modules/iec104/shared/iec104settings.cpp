#include "iec104settings.h"

#include "settingsservice.h"

namespace {
constexpr auto clientSettingsGroup = "protocols/iec104/client";
constexpr auto clientLegacySettingsGroup = "iec104Client";
constexpr auto serverSettingsGroup = "protocols/iec104/server";
constexpr auto serverLegacySettingsGroup = "iec104server";
// 点表目录只是最近使用位置，客户端与服务端共用一个键，结构简单不需要 schema 版本。
constexpr auto pointTableSettingsGroup = "protocols/iec104/pointtable";
constexpr auto pointTableDirectoryKey = "directory";
constexpr int settingsSchemaVersion = 1;

QVariantMap readGroup(const char *group, const char *legacyGroup)
{
    return SettingsService::readVersionedGroup(
        QString::fromLatin1(group), settingsSchemaVersion,
        {QString::fromLatin1(legacyGroup)});
}
}

namespace Iec104Shared {

ClientConnectionSettings loadClientConnectionSettings()
{
    const QVariantMap values = readGroup(clientSettingsGroup,
                                         clientLegacySettingsGroup);
    ClientConnectionSettings settings;
    settings.serverAddress = values.value(QStringLiteral("serverAddress"),
                                          settings.serverAddress).toString();
    settings.serverPort = values.value(QStringLiteral("serverPort"),
                                       settings.serverPort).toInt();
    // 历史配置里的 localAddress/commonAddress 键有意忽略：
    // 这两个参数不再持久化，仅在当前会话内生效。
    return settings;
}

bool saveClientConnectionSettings(const ClientConnectionSettings &settings)
{
    return SettingsService::writeVersionedGroup(
        QString::fromLatin1(clientSettingsGroup), settingsSchemaVersion,
        {{QStringLiteral("serverAddress"), settings.serverAddress},
         {QStringLiteral("serverPort"), settings.serverPort}});
}

bool hasStoredServerOptions()
{
    return !readGroup(serverSettingsGroup, serverLegacySettingsGroup).isEmpty();
}

ServerOptions loadServerOptions()
{
    const QVariantMap values = readGroup(serverSettingsGroup,
                                         serverLegacySettingsGroup);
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
        QString::fromLatin1(serverSettingsGroup), settingsSchemaVersion,
        {{QStringLiteral("port"), options.port},
         {QStringLiteral("maximum"), options.maximumClients},
         {QStringLiteral("interrogation"), options.automaticInterrogation},
         {QStringLiteral("clockSync"), options.clockSync}});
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

}
