#pragma once

#include <QString>
#include <QByteArray>
#include <QVariantList>
#include <QVariantMap>

// IEC104 客户端连接参数与服务端监听参数的持久化：分组名、历史分组名、
// schema 版本与各键名只在这里维护一份，避免两端各写一套常量。
namespace Iec104Shared {

// 客户端完整连接配置：地址、端口、公共地址、本端绑定、断线自动重连参数，
// 以及最近一次成功导入的点表路径。现场通常固定连接同一装置，重启后应直接复用，
// 不再要求重新填写高级参数和重新导入点表。
struct ClientConnectionSettings
{
    QString serverAddress = QStringLiteral("192.168.1.100");
    int serverPort = 2404;
    int commonAddress = 1;
    int commonAddressSize = 2;
    // 空表示由系统自动选路（多网卡现场才需要显式指定）。
    QString localAddress;
    bool autoReconnect = true;
    int reconnectIntervalMs = 5000;
    // 最近一次成功导入的文件绝对路径或内置资源路径，空表示没有可恢复的点表。
    QString pointTablePath;
};

/// 自动重连间隔的合法范围（毫秒）：界面以秒为单位，1–300 秒。
constexpr int MinimumReconnectIntervalMs = 1000;
constexpr int MaximumReconnectIntervalMs = 300000;

/// 加载时把越界或损坏的历史值收敛到合法范围，避免把非法参数传入 Core。
int boundedReconnectIntervalMs(int milliseconds);

ClientConnectionSettings loadClientConnectionSettings();
bool saveClientConnectionSettings(const ClientConnectionSettings &settings);
ClientConnectionSettings clientConnectionSettingsFromMap(const QVariantMap &values);
QVariantMap clientConnectionSettingsToMap(const ClientConnectionSettings &settings);

/// 服务端持久化端口、客户端数、响应开关与最近成功导入的点表路径；
/// 监听 IP 与公共地址属于高级配置，仍仅当前会话生效。
struct ServerOptions
{
    int port = 2404;
    int maximumClients = 5;
    bool automaticInterrogation = true;
    bool clockSync = true;
};

/// 默认站和未托管的单站沿用原有设置；其他站按稳定 ID 分组，改名或改端口不丢配置。
QString serverSettingsGroup(const QString &instanceId);
bool hasStoredServerOptions(const QString &instanceId = {});
ServerOptions loadServerOptions(const QString &instanceId = {});
bool saveServerOptions(const ServerOptions &options, const QString &instanceId = {});
constexpr int ServerSimulationSettingsVersion = 3;
bool saveServerCopy(const QString &instanceId, const ServerOptions &options,
                    const QVariantMap &simulation, const QString &path,
                    const QByteArray &digest, const QVariantList &mappings);

/// 服务端最近一次成功导入的点表路径，供下次启动自动恢复；无记录时返回空串。
/// 与客户端一致只记录路径：点表本身属于大型结构化数据，不进设置。
QString loadServerPointTablePath(const QString &instanceId = {});
QByteArray loadServerPointTableDigest(const QString &instanceId = {});
bool saveServerPointTable(const QString &path, const QByteArray &digest,
                          const QString &instanceId = {});
QVariantList loadServerFeedbackMappings(const QByteArray &fileDigest,
                                        const QString &instanceId = {});
bool saveServerFeedbackMappings(const QByteArray &fileDigest, const QVariantList &mappings,
                               const QString &instanceId = {});

/// 最近一次导入点表所在目录，客户端与服务端共用同一份记录；无历史时返回空串。
QString loadPointTableDirectory();
/// 记录最近导入点表的目录。写失败不影响导入本身，仅下次选择文件时回到默认位置。
bool savePointTableDirectory(const QString &directory);

/// 只有两端均无历史配置的工作区可以自动装入示例。显式空路径也属于用户配置。
bool isNewWorkspace();

// ---------------------------------------------------------------------------
// 显示设置
// ---------------------------------------------------------------------------

struct DisplaySettings
{
    /// 实时数据表是否在“类型/质量”列显示协议详情浮层。
    /// 现场长时间盯表时浮层会成为噪音，因此允许关闭；关闭只影响提示，不影响数据。
    bool dataToolTips = true;
};

DisplaySettings loadDisplaySettings();
bool saveDisplaySettings(const DisplaySettings &settings);

}
