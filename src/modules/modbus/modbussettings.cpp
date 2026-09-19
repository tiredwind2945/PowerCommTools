#include "modbussettings.h"

#include "settingsservice.h"

namespace {

constexpr auto rtuSettingsGroup = "protocols/modbus/rtu";
constexpr auto tcpSettingsGroup = "protocols/modbus/tcp";
constexpr int settingsSchemaVersion = 1;

// 空值或缺失时回落到 Modbus RTU 规范默认帧格式。
QString normalizedFrameFormat(const QString &format)
{
    const QString trimmed = format.trimmed();
    return trimmed.isEmpty() ? QStringLiteral("8-N-1") : trimmed;
}

} // namespace

namespace ModbusShared {

RtuConnectionSettings loadRtuConnectionSettings()
{
    const QVariantMap values = SettingsService::readVersionedGroup(
        QString::fromLatin1(rtuSettingsGroup), settingsSchemaVersion);
    RtuConnectionSettings settings;
    settings.portName = values.value(QStringLiteral("portName"),
                                     settings.portName).toString().trimmed();
    const int baudRate = values.value(QStringLiteral("baudRate"),
                                      settings.baudRate).toInt();
    if (baudRate > 0)
        settings.baudRate = baudRate;
    settings.frameFormat = normalizedFrameFormat(
        values.value(QStringLiteral("frameFormat"), settings.frameFormat).toString());
    settings.rs485Mode = values.value(QStringLiteral("rs485Mode"),
                                      settings.rs485Mode).toBool();
    return settings;
}

bool saveRtuConnectionSettings(const RtuConnectionSettings &settings)
{
    return SettingsService::writeVersionedGroup(
        QString::fromLatin1(rtuSettingsGroup), settingsSchemaVersion,
        {{QStringLiteral("portName"), settings.portName},
         {QStringLiteral("baudRate"), settings.baudRate},
         {QStringLiteral("frameFormat"), normalizedFrameFormat(settings.frameFormat)},
         {QStringLiteral("rs485Mode"), settings.rs485Mode}});
}

TcpConnectionSettings loadTcpConnectionSettings()
{
    const QVariantMap values = SettingsService::readVersionedGroup(
        QString::fromLatin1(tcpSettingsGroup), settingsSchemaVersion);
    TcpConnectionSettings settings;
    const QString host = values.value(QStringLiteral("host"),
                                      settings.host).toString().trimmed();
    if (!host.isEmpty())
        settings.host = host;
    const int port = values.value(QStringLiteral("port"), settings.port).toInt();
    if (port >= 1 && port <= 65535)
        settings.port = port;
    const int unitId = values.value(QStringLiteral("unitId"), settings.unitId).toInt();
    if (unitId >= 0 && unitId <= 255)
        settings.unitId = unitId;
    return settings;
}

bool saveTcpConnectionSettings(const TcpConnectionSettings &settings)
{
    return SettingsService::writeVersionedGroup(
        QString::fromLatin1(tcpSettingsGroup), settingsSchemaVersion,
        {{QStringLiteral("host"), settings.host},
         {QStringLiteral("port"), settings.port},
         {QStringLiteral("unitId"), settings.unitId}});
}

}
