#include "iec104settings.h"

#include "settingsservice.h"

namespace {
constexpr auto clientSettingsGroup = "protocols/iec104/client";
constexpr auto clientLegacySettingsGroup = "iec104Client";
constexpr auto serverSettingsGroup = "protocols/iec104/server";
constexpr auto serverLegacySettingsGroup = "iec104server";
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
    options.address = values.value(QStringLiteral("address"),
                                   options.address).toString();
    options.port = values.value(QStringLiteral("port"), options.port).toInt();
    options.commonAddress = values.value(QStringLiteral("ca"),
                                         options.commonAddress).toInt();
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
        {{QStringLiteral("address"), options.address},
         {QStringLiteral("port"), options.port},
         {QStringLiteral("ca"), options.commonAddress},
         {QStringLiteral("maximum"), options.maximumClients},
         {QStringLiteral("interrogation"), options.automaticInterrogation},
         {QStringLiteral("clockSync"), options.clockSync}});
}

}
