#pragma once

#include <QString>

// IEC104 客户端连接参数与服务端监听参数的持久化：分组名、历史分组名、
// schema 版本与各键名只在这里维护一份，避免两端各写一套常量。
namespace Iec104Shared {

struct ClientConnectionSettings
{
    QString serverAddress = QStringLiteral("192.168.1.100");
    int serverPort = 2404;
    QString localAddress;
    int commonAddress = 1;
};

ClientConnectionSettings loadClientConnectionSettings();
bool saveClientConnectionSettings(const ClientConnectionSettings &settings);

struct ServerOptions
{
    QString address = QStringLiteral("0.0.0.0");
    int port = 2404;
    int commonAddress = 1;
    int maximumClients = 5;
    bool automaticInterrogation = true;
    bool clockSync = true;
};

/// 是否已存在持久化配置。无配置时服务端保留成员默认值，不触发重新校验。
bool hasStoredServerOptions();
ServerOptions loadServerOptions();
bool saveServerOptions(const ServerOptions &options);

}
