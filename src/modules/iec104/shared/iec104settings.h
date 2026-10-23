#pragma once

#include <QString>

// IEC104 客户端连接参数与服务端监听参数的持久化：分组名、历史分组名、
// schema 版本与各键名只在这里维护一份，避免两端各写一套常量。
namespace Iec104Shared {

// 客户端只持久化 IP 与端口；公共地址与本地绑定 IP 属于少数现场才需要的
// 高级参数，仅在当前会话内经“高级设置”弹窗生效，不写入配置。
struct ClientConnectionSettings
{
    QString serverAddress = QStringLiteral("192.168.1.100");
    int serverPort = 2404;
};

ClientConnectionSettings loadClientConnectionSettings();
bool saveClientConnectionSettings(const ClientConnectionSettings &settings);

/// 服务端只持久化端口、客户端数与响应开关；监听 IP 与公共地址属于高级配置，
/// 仅当前会话生效，不写入配置（与客户端的高级参数语义一致）。
struct ServerOptions
{
    int port = 2404;
    int maximumClients = 5;
    bool automaticInterrogation = true;
    bool clockSync = true;
};

/// 是否已存在持久化配置。无配置时服务端保留成员默认值，不触发重新校验。
bool hasStoredServerOptions();
ServerOptions loadServerOptions();
bool saveServerOptions(const ServerOptions &options);

/// 最近一次导入点表所在目录，客户端与服务端共用同一份记录；无历史时返回空串。
QString loadPointTableDirectory();
/// 记录最近导入点表的目录。写失败不影响导入本身，仅下次选择文件时回到默认位置。
bool savePointTableDirectory(const QString &directory);

}
