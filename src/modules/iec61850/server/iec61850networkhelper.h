#pragma once

#include <QNetworkInterface>
#include <QString>
#include <QStringList>
#include <QVector>
#include <functional>

struct Iec61850NetworkOperation
{
    int interfaceIndex = 0;
    QString systemName;
    QString displayName;
    QStringList addresses;
    bool remove = false;
    bool retainAddresses = false;
    QString ownerExecutable;
    qint64 ownerPid = 0;
};

struct Iec61850NetworkOperationResult
{
    bool success = false;
    bool cancelled = false;
    QString error;
    QStringList changedAddresses;
};

/// 本机 IPv4 条目的只读快照，仅用于启动前的地址冲突判定。
struct Iec61850LocalAddressEntry
{
    QString address;
    QString netmask;
    QString adapterName;
    int interfaceIndex = 0;
};

/// 地址不可用的类型；提示文案按类型汇总，不逐个 IED 重复。
enum class Iec61850AddressConflictKind {
    SubnetMismatch,         // 与承载网卡不在同一网段
    OccupiedByLocalAddress, // 与本机已有地址相同
    CarrierWithoutSubnet,   // 承载网卡没有可用网段
};

/// 一个不能作为服务地址使用的请求地址，reason 面向用户说明冲突来源。
struct Iec61850AddressConflict
{
    QString address;
    QString reason;
    Iec61850AddressConflictKind kind = Iec61850AddressConflictKind::SubnetMismatch;
    /// 仅 SubnetMismatch 使用，形如 172.18.87.0/24。
    QString detail;
};

/// 判定请求地址能否作为承载网卡上的服务地址：与本机已有地址重复，或与承载网卡
/// 不在同一网段时返回冲突项。carrierInterfaceIndex 为 0 表示未指定承载网卡，
/// 此时不做网段结论；承载网卡上遗留的 /32 辅助地址可复用。
QVector<Iec61850AddressConflict> iec61850FindLocalAddressConflicts(
    const QVector<Iec61850LocalAddressEntry> &entries, int carrierInterfaceIndex,
    const QStringList &addresses);

/// 采集本机物理网卡条目后按同一规则判定；只读、不需要提权，供页面在提权前提示。
QVector<Iec61850AddressConflict> iec61850LocalAddressConflicts(
    const Iec61850NetworkOperation &operation);

/// 判断网卡是否为虚拟接口（VMware、Docker、蓝牙等）。
bool isVirtualNetworkInterface(const QNetworkInterface &networkInterface);

/// 管理员恢复记录：需要移除的遗留地址及其所有者进程身份。
/// Windows 注册表值与 Linux 状态文件使用同一份字节格式，便于脚本与测试复核。
struct Iec61850RecoveryRecord
{
    Iec61850NetworkOperation operation;
    QString ownerExecutable;
    qint64 ownerPid = 0;
    /// 字节无法解析为记录（损坏）；与“可解析但内容无效”区分。
    bool damaged = false;
};

QByteArray encodeIec61850RecoveryRecord(const Iec61850NetworkOperation &operation,
                                        const QStringList &addresses,
                                        const QString &ownerExecutable, qint64 ownerPid);
/// 解析并校验恢复记录。返回 false 时 damaged 表示字节损坏，否则表示内容无效。
bool decodeIec61850RecoveryRecord(const QByteArray &bytes, Iec61850RecoveryRecord *record);

/// 管理员网络助手返回的变更地址必须全部来自本次请求。
bool iec61850ChangedAddressesWithinRequest(const QStringList &requested,
                                           const QStringList &changed);

/// 定位恢复记录引用的承载网卡：按序号命中返回原值，序号变化但系统名仍存在时返回新序号，
/// 网卡已不存在时返回 0（调用方应清除记录后继续，否则网络配置与清理都会被挡住）。
int iec61850ResolveRecoveryInterface(const Iec61850NetworkOperation &operation);

/// 恢复记录归属判定：判断本进程能否接管一条已有的管理员恢复记录。
/// 记录没有归属信息（旧版本记录）或属于本进程时可以接管；属于其它仍在运行的实例时
/// 不得接管，否则会删除对方正在使用的服务地址。ownerAlive 由平台层按
/// “该 PID 存在且可执行程序名与记录一致”判断。
bool iec61850MayTakeOverRecovery(const QString &ownerExecutable, qint64 ownerPid,
                                 qint64 selfPid, bool ownerAlive);

/// 恢复记录去留判定：实际改动过网络，且（未要求保留地址——即停止时需要清理，
/// 或本次操作失败）时保留；用户要求保留地址且成功时清除，避免后续操作删除
/// 用户明确保留的地址。
bool iec61850KeepsRecoveryRecord(const QStringList &changedAddresses,
                                 bool retainAddresses, bool failed);

/// 在后台线程中启动提权助手；请求和结果走受控管道，管理员侧保存崩溃恢复记录。
Iec61850NetworkOperationResult executeIec61850NetworkOperation(
    const Iec61850NetworkOperation &operation);

/// main() 创建 GUI 应用前使用，避免提权助手加载 QML 或主窗口。
bool isIec61850NetworkHelperInvocation(int argc, char *argv[]);
int runIec61850NetworkHelper(int argc, char *argv[]);

/// 逆序回滚，只有确认删除成功的地址才从恢复集合中移除。
QString iec61850RollbackAddresses(QStringList *addresses,
    const std::function<QString(const QString &)> &removeAddress);

/// iputils arping 的只读 DAD 探测；进程失败、工具不匹配与冲突均返回错误。
QString iec61850ProbeDuplicateAddress(const QString &program, const QString &interfaceName,
                                     const QString &address);
/// 最多八个并行探测；全部探测完成且成功后才能开始绑定地址。
QString iec61850ProbeDuplicateAddresses(const QString &program, const QString &interfaceName,
                                       const QStringList &addresses);

#ifdef Q_OS_WIN
/// 修改网络前的只读 ARP 探测：承载网卡所在二层链路上已有主机应答该地址时，
/// 返回“地址（MAC）”条目。只在能确定链路网段时探测，无应答不判定为冲突。
QStringList iec61850ProbeAddressInUseOnLink(const Iec61850NetworkOperation &operation);
#endif
