#include "iec61850networkhelper.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAddressEntry>
#include <QNetworkInterface>
#include <QPair>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>
#include <QSet>
#include <QThread>
#include <QThreadPool>
#include <QUuid>
#include <QRegularExpression>
#include <QtConcurrentRun>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <limits>
#include <memory>
#include <thread>
#include <type_traits>
#include <vector>
#include <mutex>

#ifdef Q_OS_WIN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <shellapi.h>
#include <windows.h>
#include <aclapi.h>
#include <sddl.h>
#endif

#ifdef Q_OS_LINUX
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace {

constexpr auto HelperArgument = "--apply-iec61850-network";

bool validServiceAddress(const QString &text)
{
    QHostAddress address;
    if (!address.setAddress(text) || address.protocol() != QAbstractSocket::IPv4Protocol)
        return false;
    return !address.isNull() && !address.isLoopback() && !address.isMulticast()
        && address.toIPv4Address() != 0xffffffffu;
}

QJsonObject encode(const Iec61850NetworkOperation &operation)
{
    return {{QStringLiteral("ownerExecutable"), operation.ownerExecutable},
            {QStringLiteral("ownerPid"), double(operation.ownerPid)},
            {QStringLiteral("version"), 1},
            {QStringLiteral("interfaceIndex"), operation.interfaceIndex},
            {QStringLiteral("systemName"), operation.systemName},
            {QStringLiteral("displayName"), operation.displayName},
            {QStringLiteral("remove"), operation.remove},
            {QStringLiteral("retainAddresses"), operation.retainAddresses},
            {QStringLiteral("addresses"), QJsonArray::fromStringList(operation.addresses)}};
}

/// 地址集合与标志校验：请求与恢复记录共用。
QString validateAddresses(const Iec61850NetworkOperation &operation)
{
    if (operation.interfaceIndex <= 0 || operation.systemName.trimmed().isEmpty())
        return QObject::tr("所选网卡标识无效，请重新扫描网卡。");
    if (operation.remove && operation.retainAddresses)
        return QObject::tr("网络助手请求不能同时保留和移除辅助 IP。");
    if (operation.addresses.isEmpty())
        return QObject::tr("没有需要配置的 IED 服务地址。");
    if (operation.addresses.size() > 2048)
        return QObject::tr("一次最多配置 2048 个 IED 服务地址。");
    QStringList unique;
    for (const QString &text : operation.addresses) {
        const QString address = text.trimmed();
        if (!validServiceAddress(address))
            return QObject::tr("IED 服务地址无效：%1").arg(text);
        if (unique.contains(address))
            return QObject::tr("IED 服务地址重复：%1").arg(address);
        unique.append(address);
    }
    return {};
}

/// 网卡可用性校验，只用于请求：恢复记录由 iec61850ResolveRecoveryInterface 单独判定，
/// 因为承载网卡可能已被拔除或重新枚举，记录本身仍必须可解析以便清理。
QString validateInterface(const Iec61850NetworkOperation &operation)
{
    const QNetworkInterface networkInterface =
        QNetworkInterface::interfaceFromIndex(operation.interfaceIndex);
    if (!networkInterface.isValid() || networkInterface.name() != operation.systemName)
        return QObject::tr("所选网卡已变化，请重新扫描后再试。");
    if (networkInterface.type() != QNetworkInterface::Ethernet
        && networkInterface.type() != QNetworkInterface::Wifi)
        return QObject::tr("所选接口不是以太网或无线网卡。");
    if (isVirtualNetworkInterface(networkInterface))
        return QObject::tr("所选接口是虚拟网卡，已拒绝修改。");
    return {};
}

QString validate(const Iec61850NetworkOperation &operation)
{
    const QString addressError = validateAddresses(operation);
    return addressError.isEmpty() ? validateInterface(operation) : addressError;
}

bool decode(const QByteArray &payload, Iec61850NetworkOperation *operation, QString *error)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(
        QByteArray::fromBase64(payload, QByteArray::Base64UrlEncoding), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        *error = QObject::tr("网络助手请求格式无效。");
        return false;
    }
    const QJsonObject object = document.object();
    if (object.value(QStringLiteral("version")).toInt() != 1) {
        *error = QObject::tr("网络助手请求版本不受支持。");
        return false;
    }
    operation->ownerExecutable = object.value(QStringLiteral("ownerExecutable")).toString();
    operation->ownerPid = qint64(object.value(QStringLiteral("ownerPid")).toDouble());
    operation->interfaceIndex = object.value(QStringLiteral("interfaceIndex")).toInt();
    operation->systemName = object.value(QStringLiteral("systemName")).toString();
    operation->displayName = object.value(QStringLiteral("displayName")).toString();
    operation->remove = object.value(QStringLiteral("remove")).toBool();
    operation->retainAddresses = object.value(QStringLiteral("retainAddresses")).toBool();
    for (const QJsonValue &value : object.value(QStringLiteral("addresses")).toArray())
        operation->addresses.append(value.toString());
    *error = validate(*operation);
    return error->isEmpty();
}

QByteArray encodeResult(const Iec61850NetworkOperationResult &result)
{
    const QJsonObject object{{QStringLiteral("success"), result.success},
                             {QStringLiteral("error"), result.error},
                             {QStringLiteral("changed"),
                               QJsonArray::fromStringList(result.changedAddresses)}};
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

Iec61850NetworkOperationResult readResult(const QByteArray &bytes)
{
    Iec61850NetworkOperationResult result;
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(bytes, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        result.error = QObject::tr("管理员网络助手返回了无效结果。");
        return result;
    }
    const QJsonObject object = document.object();
    if (!object.value(QStringLiteral("success")).isBool()
        || !object.value(QStringLiteral("error")).isString()
        || !object.value(QStringLiteral("changed")).isArray()) {
        result.error = QObject::tr("管理员网络助手返回字段不完整。");
        return result;
    }
    result.success = object.value(QStringLiteral("success")).toBool();
    result.error = object.value(QStringLiteral("error")).toString();
    for (const QJsonValue &value : object.value(QStringLiteral("changed")).toArray()) {
        if (!value.isString()) {
            result = {};
            result.error = QObject::tr("管理员网络助手返回了无效地址列表。");
            return result;
        }
        result.changedAddresses.append(value.toString());
    }
    return result;
}

#ifdef Q_OS_WIN

struct AddressTableCloser {
    void operator()(void *table) const { if (table) FreeMibTable(table); }
};

struct HandleCloser {
    void operator()(void *handle) const
    {
        if (handle && handle != INVALID_HANDLE_VALUE)
            CloseHandle(handle);
    }
};

struct LocalCloser {
    void operator()(void *value) const { if (value) LocalFree(value); }
};

struct RegistryCloser {
    void operator()(HKEY key) const { if (key) RegCloseKey(key); }
};

using WindowsHandle = std::unique_ptr<void, HandleCloser>;
using RegistryHandle = std::unique_ptr<std::remove_pointer<HKEY>::type, RegistryCloser>;

constexpr DWORD MaxPipeMessage = 1024 * 1024;

QString windowsError(const QString &action, DWORD code)
{
    return code == NO_ERROR ? QString()
                            : QObject::tr("%1失败（Windows 错误 %2）。").arg(action).arg(code);
}

SOCKADDR_INET socketAddress(const QString &text)
{
    SOCKADDR_INET result{};
    result.Ipv4.sin_family = AF_INET;
    result.Ipv4.sin_addr.s_addr = htonl(QHostAddress(text).toIPv4Address());
    return result;
}

QString addressText(const SOCKADDR_INET &address)
{
    return QHostAddress(ntohl(address.Ipv4.sin_addr.s_addr)).toString();
}

/// 记录中的所有者进程是否仍在运行：PID 存在且可执行程序名一致才算存活，
/// 借此排除 PID 重用；无法确认身份（权限不足）时按存活处理，避免误删在用地址。
bool ownerProcessAlive(qint64 pid, const QString &executableFileName)
{
    // windows.h 把 max 定义为宏，numeric_limits::max 必须加括号。
    if (pid <= 0 || pid > qint64((std::numeric_limits<DWORD>::max)())
        || executableFileName.isEmpty()) {
        return false;
    }
    const WindowsHandle process(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, DWORD(pid)));
    if (!process)
        return GetLastError() != ERROR_INVALID_PARAMETER;
    wchar_t buffer[4096] = {};
    DWORD size = DWORD(std::size(buffer));
    if (!QueryFullProcessImageNameW(process.get(), 0, buffer, &size))
        return true;
    return QFileInfo(QString::fromWCharArray(buffer, int(size)))
               .fileName()
               .compare(executableFileName, Qt::CaseInsensitive) == 0;
}

QString applyWindows(const Iec61850NetworkOperation &operation, QStringList *changed)
{
    const QNetworkInterface networkInterface = QNetworkInterface::interfaceFromIndex(operation.interfaceIndex);
    if (!networkInterface.isValid() || networkInterface.name() != operation.systemName)
        return QObject::tr("所选网卡在提权期间已变化，请重新扫描。");

    NET_LUID interfaceLuid{};
    DWORD code = ConvertInterfaceIndexToLuid(NET_IFINDEX(operation.interfaceIndex), &interfaceLuid);
    if (code != NO_ERROR)
        return windowsError(QObject::tr("定位网卡"), code);

    const auto findAddress = [](const QString &text, QVector<MIB_UNICASTIPADDRESS_ROW> *rows) {
        PMIB_UNICASTIPADDRESS_TABLE raw = nullptr;
        const DWORD status = GetUnicastIpAddressTable(AF_INET, &raw);
        const std::unique_ptr<void, AddressTableCloser> guard(raw);
        if (status != NO_ERROR)
            return windowsError(QObject::tr("枚举 IPv4 地址"), status);
        for (ULONG index = 0; index < raw->NumEntries; ++index) {
            if (addressText(raw->Table[index].Address) == text)
                rows->append(raw->Table[index]);
        }
        return QString();
    };
    const auto rollbackAdded = [&operation, changed] {
        if (changed->isEmpty())
            return QString();
        Iec61850NetworkOperation rollback = operation;
        rollback.remove = true;
        rollback.addresses = *changed;
        QStringList removed;
        const QString rollbackError = applyWindows(rollback, &removed);
        if (rollbackError.isEmpty())
            changed->clear();
        return rollbackError;
    };

    for (const QString &address : operation.addresses) {
        QVector<MIB_UNICASTIPADDRESS_ROW> existing;
        QString error = findAddress(address, &existing);
        if (!error.isEmpty())
            return error;

        if (operation.remove) {
            if (existing.isEmpty())
                continue;
            if (existing.size() != 1 || existing.first().InterfaceLuid.Value != interfaceLuid.Value
                || existing.first().OnLinkPrefixLength != 32 || !existing.first().SkipAsSource
                || existing.first().PrefixOrigin != IpPrefixOriginManual
                || existing.first().SuffixOrigin != IpSuffixOriginManual) {
                return QObject::tr("地址 %1 已被外部修改，未删除该地址。").arg(address);
            }
            code = DeleteUnicastIpAddressEntry(&existing.first());
            if (code != NO_ERROR)
                return windowsError(QObject::tr("移除辅助 IP %1").arg(address), code);
            changed->append(address);
            continue;
        }

        if (!existing.isEmpty()) {
            if (existing.size() != 1 || existing.first().InterfaceLuid.Value != interfaceLuid.Value)
                return QObject::tr("地址 %1 已存在于其他网卡或存在重复绑定。").arg(address);
            continue;
        }

        MIB_UNICASTIPADDRESS_ROW row{};
        InitializeUnicastIpAddressEntry(&row);
        row.InterfaceLuid = interfaceLuid;
        row.Address = socketAddress(address);
        row.OnLinkPrefixLength = 32;
        row.SkipAsSource = TRUE;
        row.PrefixOrigin = IpPrefixOriginManual;
        row.SuffixOrigin = IpSuffixOriginManual;
        row.ValidLifetime = INFINITE;
        row.PreferredLifetime = INFINITE;
        code = CreateUnicastIpAddressEntry(&row);
        if (code != NO_ERROR) {
            const QString rollbackError = rollbackAdded();
            return windowsError(QObject::tr("添加辅助 IP %1").arg(address), code)
                + (rollbackError.isEmpty() ? QString()
                                           : QObject::tr("\n回滚失败：%1").arg(rollbackError));
        }
        changed->append(address);
    }

    if (!operation.remove) {
        for (int attempt = 0; attempt < 150; ++attempt) {
            bool waiting = false;
            for (const QString &address : operation.addresses) {
                MIB_UNICASTIPADDRESS_ROW row{};
                InitializeUnicastIpAddressEntry(&row);
                row.InterfaceLuid = interfaceLuid;
                row.Address = socketAddress(address);
                code = GetUnicastIpAddressEntry(&row);
                if (code != NO_ERROR) {
                    const QString error = windowsError(QObject::tr("回读服务地址 %1").arg(address), code);
                    const QString rollbackError = rollbackAdded();
                    return error + (rollbackError.isEmpty() ? QString()
                        : QObject::tr("\n回滚失败：%1").arg(rollbackError));
                }
                if (row.DadState == IpDadStateTentative)
                    waiting = true;
                else if (row.DadState != IpDadStatePreferred) {
                    const QString error = QObject::tr("地址 %1 未就绪或检测到冲突（DAD=%2）。")
                                              .arg(address).arg(int(row.DadState));
                    const QString rollbackError = rollbackAdded();
                    return error + (rollbackError.isEmpty() ? QString()
                        : QObject::tr("\n回滚失败：%1").arg(rollbackError));
                }
            }
            if (!waiting)
                return {};
            QThread::msleep(100);
        }
        const QString rollbackError = rollbackAdded();
        return QObject::tr("等待地址重复检测超时，请检查网线及 IP 冲突。")
            + (rollbackError.isEmpty() ? QString()
                                       : QObject::tr("\n回滚失败：%1").arg(rollbackError));
    }
    return {};
}

bool privateRegistryKey(HKEY key)
{
    PACL acl = nullptr;
    PSID owner = nullptr;
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    if (GetSecurityInfo(key, SE_REGISTRY_KEY,
                        OWNER_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION,
                        &owner, nullptr, &acl, nullptr, &descriptor) != ERROR_SUCCESS) {
        return false;
    }
    const std::unique_ptr<void, LocalCloser> guard(descriptor);
    if (!acl || !owner
        || (!IsWellKnownSid(owner, WinBuiltinAdministratorsSid)
            && !IsWellKnownSid(owner, WinLocalSystemSid))) {
        return false;
    }
    for (DWORD index = 0; index < acl->AceCount; ++index) {
        void *raw = nullptr;
        if (!GetAce(acl, index, &raw))
            return false;
        const auto *ace = static_cast<ACCESS_ALLOWED_ACE *>(raw);
        if (ace->Header.AceType != ACCESS_ALLOWED_ACE_TYPE)
            return false;
        const auto sid = const_cast<DWORD *>(&ace->SidStart);
        if (!IsWellKnownSid(sid, WinBuiltinAdministratorsSid)
            && !IsWellKnownSid(sid, WinLocalSystemSid)) {
            return false;
        }
    }
    return acl->AceCount > 0;
}

QStringList missingWindowsAddresses(const Iec61850NetworkOperation &operation,
                                    QString *error)
{
    PMIB_UNICASTIPADDRESS_TABLE raw = nullptr;
    const DWORD status = GetUnicastIpAddressTable(AF_INET, &raw);
    const std::unique_ptr<void, AddressTableCloser> guard(raw);
    if (status != NO_ERROR) {
        *error = windowsError(QObject::tr("枚举 IPv4 地址"), status);
        return {};
    }
    QSet<QString> existing;
    for (ULONG index = 0; index < raw->NumEntries; ++index)
        existing.insert(addressText(raw->Table[index].Address));
    QStringList result;
    for (const QString &address : operation.addresses) {
        if (!existing.contains(address))
            result.append(address);
    }
    return result;
}

Iec61850NetworkOperationResult applyManagedWindows(
    const Iec61850NetworkOperation &operation)
{
    Iec61850NetworkOperationResult result;
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(
            L"O:BAG:BAD:P(A;;GA;;;SY)(A;;GA;;;BA)", SDDL_REVISION_1,
            &descriptor, nullptr)) {
        result.error = QObject::tr("无法创建网络恢复记录访问控制。");
        return result;
    }
    const std::unique_ptr<void, LocalCloser> descriptorGuard(descriptor);
    SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES), descriptor, FALSE};
    const WindowsHandle mutex(CreateMutexW(
        &security, FALSE, L"Global\\PowerCommToolsIec61850NetworkTransaction"));
    const DWORD wait = mutex ? WaitForSingleObject(mutex.get(), 30000) : WAIT_FAILED;
    if (wait != WAIT_OBJECT_0 && wait != WAIT_ABANDONED) {
        result.error = QObject::tr("其他 IEC 61850 网络操作正在执行。");
        return result;
    }
    struct Unlock {
        HANDLE handle;
        ~Unlock() { if (handle) ReleaseMutex(handle); }
    } unlock{mutex.get()};

    HKEY rawKey = nullptr;
    DWORD disposition = 0;
    const LONG opened = RegCreateKeyExW(
        HKEY_LOCAL_MACHINE, L"SOFTWARE\\PowerCommToolsIec61850Network",
        0, nullptr, REG_OPTION_VOLATILE,
        KEY_READ | KEY_WRITE | READ_CONTROL | KEY_WOW64_64KEY,
        &security, &rawKey, &disposition);
    if (opened != ERROR_SUCCESS) {
        result.error = QObject::tr("无法打开管理员网络恢复记录（%1）。").arg(opened);
        return result;
    }
    const RegistryHandle key(rawKey);
    if (!privateRegistryKey(key.get())) {
        result.error = QObject::tr("网络恢复记录权限不安全，拒绝修改网络。");
        return result;
    }
    const auto persist = [handle = key.get()](const QByteArray &bytes) {
        if (bytes.isEmpty()) {
            const LONG status = RegDeleteValueW(handle, L"State");
            return status == ERROR_SUCCESS || status == ERROR_FILE_NOT_FOUND
                ? QString() : QObject::tr("无法清除网络恢复记录（%1）。").arg(status);
        }
        const LONG status = RegSetValueExW(
            handle, L"State", 0, REG_BINARY,
            reinterpret_cast<const BYTE *>(bytes.constData()), DWORD(bytes.size()));
        return status == ERROR_SUCCESS
            ? QString() : QObject::tr("无法写入网络恢复记录（%1）。").arg(status);
    };
    const auto encodeRecord = [](const Iec61850NetworkOperation &source,
                                 const QStringList &addresses) {
        return encodeIec61850RecoveryRecord(source, addresses,
                                            source.ownerExecutable, source.ownerPid);
    };

    QByteArray stored;
    DWORD type = 0;
    DWORD size = 0;
    LONG status = RegQueryValueExW(key.get(), L"State", nullptr, &type, nullptr, &size);
    if (status != ERROR_FILE_NOT_FOUND) {
        if (status != ERROR_SUCCESS || type != REG_BINARY || size > MaxPipeMessage) {
            result.error = QObject::tr("管理员网络恢复记录无效，未修改网络。");
            return result;
        }
        stored.resize(int(size));
        status = RegQueryValueExW(
            key.get(), L"State", nullptr, &type,
            reinterpret_cast<BYTE *>(stored.data()), &size);
        if (status != ERROR_SUCCESS)
            stored.clear();
        else
            stored.resize(int(size));
    }

    if (!stored.isEmpty()) {
        Iec61850RecoveryRecord record;
        if (!decodeIec61850RecoveryRecord(stored, &record)) {
            result.error = record.damaged
                ? QObject::tr("管理员网络恢复记录损坏，禁止覆盖。")
                : QObject::tr("管理员网络恢复记录内容无效，禁止修改网络。");
            return result;
        }
        const int recoveredIndex = iec61850ResolveRecoveryInterface(record.operation);
        if (recoveredIndex <= 0) {
            // 承载网卡已不存在：遗留地址随网卡一起消失，必须清除记录，
            // 否则后续的配置与清理都会被这条记录挡住。
            const QString persistenceError = persist(QByteArray{});
            if (!persistenceError.isEmpty()) {
                result.error = persistenceError;
                return result;
            }
        } else {
            record.operation.interfaceIndex = recoveredIndex;
            if (!iec61850MayTakeOverRecovery(record.ownerExecutable, record.ownerPid,
                                             operation.ownerPid,
                                             ownerProcessAlive(record.ownerPid,
                                                 QFileInfo(record.ownerExecutable).fileName()))) {
                result.error = QObject::tr("另一 IEC 61850 实例（%1，PID %2）正在使用本机辅助 IP；"
                                           "请先在该实例中停止服务或清理网络后再试。")
                                   .arg(record.ownerExecutable).arg(record.ownerPid);
                return result;
            }
            if (!record.operation.addresses.isEmpty()) {
                // 恢复阶段删除的是上次遗留的地址，不属于本次请求的变更集合；
                // 上报它们会让调用方把成功的清理误判为“返回了请求之外的地址”。
                QStringList removed;
                const QString recoveryError = applyWindows(record.operation, &removed);
                if (!recoveryError.isEmpty()) {
                    result.error = QObject::tr("上次 IEC 61850 网络改动未能恢复：%1")
                                       .arg(recoveryError);
                    return result;
                }
            }
            const QString persistenceError = persist(QByteArray{});
            if (!persistenceError.isEmpty()) {
                result.error = persistenceError;
                return result;
            }
        }
    }

    if (operation.remove) {
        if (stored.isEmpty()) {
            result.error = applyWindows(operation, &result.changedAddresses);
            result.success = result.error.isEmpty();
            return result;
        }
        result.success = true;
        return result;
    }

    QString inventoryError;
    const QStringList planned = missingWindowsAddresses(operation, &inventoryError);
    if (!inventoryError.isEmpty()) {
        result.error = inventoryError;
        return result;
    }
    if (!planned.isEmpty()) {
        const QString persistenceError = persist(encodeRecord(operation, planned));
        if (!persistenceError.isEmpty()) {
            result.error = QObject::tr("无法保存恢复记录，网络尚未修改：%1")
                               .arg(persistenceError);
            return result;
        }
    }
    result.changedAddresses.clear();
    result.error = applyWindows(operation, &result.changedAddresses);
    const bool keepRecovery = iec61850KeepsRecoveryRecord(
        result.changedAddresses, operation.retainAddresses, !result.error.isEmpty());
    const QString persistenceError = persist(
        keepRecovery ? encodeRecord(operation, result.changedAddresses) : QByteArray{});
    if (result.error.isEmpty() && !persistenceError.isEmpty())
        result.error = persistenceError;
    else if (!persistenceError.isEmpty())
        result.error += QLatin1Char('\n') + persistenceError;
    result.success = result.error.isEmpty();
    return result;
}

QString waitPipeIo(HANDLE pipe, OVERLAPPED *overlapped, DWORD timeout,
                   DWORD *count)
{
    if (WaitForSingleObject(overlapped->hEvent, timeout) != WAIT_OBJECT_0) {
        CancelIoEx(pipe, overlapped);
        GetOverlappedResult(pipe, overlapped, count, TRUE);
        return QObject::tr("管理员网络助手通信超时；恢复记录将在下次操作时处理。");
    }
    return GetOverlappedResult(pipe, overlapped, count, FALSE)
        ? QString() : windowsError(QObject::tr("管理员网络助手通信"), GetLastError());
}

QString transferPipe(HANDLE pipe, QByteArray *bytes, bool write,
                     DWORD timeout = 30000)
{
    const WindowsHandle event(CreateEventW(nullptr, TRUE, FALSE, nullptr));
    if (!event)
        return QObject::tr("无法创建管理员网络助手通信事件。");
    OVERLAPPED overlapped{};
    overlapped.hEvent = event.get();
    if (!write)
        bytes->resize(int(MaxPipeMessage));
    DWORD count = 0;
    const BOOL completed = write
        ? WriteFile(pipe, bytes->constData(), DWORD(bytes->size()), &count,
                    &overlapped)
        : ReadFile(pipe, bytes->data(), DWORD(bytes->size()), &count,
                   &overlapped);
    if (!completed) {
        if (GetLastError() != ERROR_IO_PENDING)
            return windowsError(QObject::tr("管理员网络助手通信"), GetLastError());
        const QString error = waitPipeIo(pipe, &overlapped, timeout, &count);
        if (!error.isEmpty())
            return error;
    }
    if (write && count != DWORD(bytes->size()))
        return QObject::tr("管理员网络助手请求未完整写入。");
    if (!write)
        bytes->resize(int(count));
    return {};
}

#endif

#ifdef Q_OS_LINUX

/// 记录中的所有者进程是否仍在运行：PID 存在且可执行程序名一致才算存活，
/// 借此排除 PID 重用；无法确认身份时按存活处理，避免误删在用地址。
bool ownerProcessAlive(qint64 pid, const QString &executableFileName)
{
    if (pid <= 0 || pid > qint64(std::numeric_limits<pid_t>::max())
        || executableFileName.isEmpty()) {
        return false;
    }
    if (::kill(pid_t(pid), 0) != 0 && errno == ESRCH)
        return false;
    const QString link = QFileInfo(QStringLiteral("/proc/%1/exe").arg(pid)).symLinkTarget();
    if (link.isEmpty())
        return true;
    return QFileInfo(link).fileName() == executableFileName;
}

QString runIp(const QStringList &arguments)
{
    QProcess process;
    process.start(QStringLiteral("ip"), arguments);
    if (!process.waitForStarted(5000) || !process.waitForFinished(15000))
        return QObject::tr("无法执行系统 ip 命令。");
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        const QString detail = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
        return detail.isEmpty() ? QObject::tr("系统 ip 命令失败（退出码 %1）。").arg(process.exitCode())
                                : detail;
    }
    return {};
}

QString applyLinux(const Iec61850NetworkOperation &operation, QStringList *changed)
{
    const auto fail = [&](QString error) {
        if (!operation.remove) {
            const QString rollbackError = iec61850RollbackAddresses(changed, [&](const QString &address) {
                return runIp({QStringLiteral("-4"), QStringLiteral("address"), QStringLiteral("del"),
                              address + QStringLiteral("/32"), QStringLiteral("dev"),
                              operation.systemName, QStringLiteral("noprefixroute")});
            });
            if (!rollbackError.isEmpty())
                error += QLatin1Char('\n') + rollbackError;
        }
        return error;
    };
    if (!operation.remove) {
        QSet<QString> localAddresses;
        for (const auto &candidate : QNetworkInterface::allInterfaces()) {
            for (const auto &entry : candidate.addressEntries())
                localAddresses.insert(entry.ip().toString());
        }
        QStringList newAddresses;
        for (const QString &address : operation.addresses) {
            if (!localAddresses.contains(address))
                newAddresses.append(address);
        }
        const QString probeError = iec61850ProbeDuplicateAddresses(
            QStandardPaths::findExecutable(QStringLiteral("arping")), operation.systemName, newAddresses);
        if (!probeError.isEmpty())
            return fail(probeError);
    }
    for (const QString &address : operation.addresses) {
        QList<QPair<int, int>> owners;
        for (const QNetworkInterface &candidate : QNetworkInterface::allInterfaces()) {
            for (const QNetworkAddressEntry &entry : candidate.addressEntries()) {
                if (entry.ip().toString() == address)
                    owners.append({candidate.index(), entry.prefixLength()});
            }
        }
        if (!operation.remove && !owners.isEmpty()) {
            if (owners.size() != 1 || owners.first().first != operation.interfaceIndex)
                return fail(QObject::tr("地址 %1 已存在于其他网卡或存在重复绑定。").arg(address));
            continue;
        }
        if (operation.remove && owners.isEmpty())
            continue;
        if (operation.remove
            && (owners.size() != 1 || owners.first().first != operation.interfaceIndex
                || owners.first().second != 32)) {
            return fail(QObject::tr("地址 %1 已被外部修改，未删除该地址。").arg(address));
        }
        const QString specification = address + QStringLiteral("/32");
        QString error = runIp({QStringLiteral("-4"), QStringLiteral("address"),
                               operation.remove ? QStringLiteral("del") : QStringLiteral("add"),
                               specification, QStringLiteral("dev"), operation.systemName,
                               QStringLiteral("noprefixroute")});
        if (!error.isEmpty())
            return fail(error);
        changed->append(address);
        bool present = false;
        for (const auto &entry : QNetworkInterface::interfaceFromIndex(operation.interfaceIndex).addressEntries()) {
            if (entry.ip().toString() == address && entry.prefixLength() == 32)
                present = true;
        }
        if (present == operation.remove)
            return fail(QObject::tr("辅助地址 %1 的系统回读与请求不一致。").arg(address));
    }
    return {};
}

struct FileDescriptorCloser {
    void operator()(int *descriptor) const
    {
        if (descriptor) {
            close(*descriptor);
            delete descriptor;
        }
    }
};

using FileDescriptor = std::unique_ptr<int, FileDescriptorCloser>;

Iec61850NetworkOperationResult applyManagedLinux(
    const Iec61850NetworkOperation &operation)
{
    Iec61850NetworkOperationResult result;
    if (geteuid() != 0) {
        result.error = QObject::tr("网络助手没有取得 root 权限。");
        return result;
    }
    const QByteArray lockPath("/run/powercommtools-iec61850-network.lock");
    const int rawLock = open(lockPath.constData(), O_CREAT | O_RDWR | O_CLOEXEC, 0600);
    if (rawLock < 0) {
        result.error = QObject::tr("无法创建 IEC 61850 网络操作锁。");
        return result;
    }
    const FileDescriptor lock(new int(rawLock));
    if (flock(rawLock, LOCK_EX | LOCK_NB) != 0) {
        result.error = QObject::tr("其他 IEC 61850 网络操作正在执行。");
        return result;
    }

    const QString statePath = QStringLiteral("/run/powercommtools-iec61850-network.json");
    QFileInfo stateInfo(statePath);
    if (stateInfo.exists()) {
        struct stat info{};
        const QByteArray nativePath = QFile::encodeName(statePath);
        if (lstat(nativePath.constData(), &info) != 0 || !S_ISREG(info.st_mode)
            || info.st_uid != 0 || (info.st_mode & 0077) != 0) {
            result.error = QObject::tr("管理员网络恢复记录权限不安全，拒绝修改网络。");
            return result;
        }
    }
    const auto persist = [&statePath](const QByteArray &bytes) {
        if (bytes.isEmpty()) {
            return !QFileInfo::exists(statePath) || QFile::remove(statePath)
                ? QString() : QObject::tr("无法清除管理员网络恢复记录。");
        }
        QSaveFile file(statePath);
        file.setDirectWriteFallback(false);
        if (!file.open(QIODevice::WriteOnly))
            return QObject::tr("无法写入管理员网络恢复记录。");
        if (!file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner))
            return QObject::tr("无法保护管理员网络恢复记录权限。");
        if (file.write(bytes) != bytes.size() || !file.commit())
            return QObject::tr("无法提交管理员网络恢复记录。");
        const QByteArray nativePath = QFile::encodeName(statePath);
        return chmod(nativePath.constData(), 0600) == 0
            ? QString() : QObject::tr("无法保护管理员网络恢复记录权限。");
    };
    const auto encodeRecord = [](const Iec61850NetworkOperation &source,
                                 const QStringList &addresses) {
        return encodeIec61850RecoveryRecord(source, addresses,
                                            source.ownerExecutable, source.ownerPid);
    };

    QByteArray stored;
    if (QFileInfo::exists(statePath)) {
        QFile file(statePath);
        if (!file.open(QIODevice::ReadOnly) || file.size() > 1024 * 1024) {
            result.error = QObject::tr("无法安全读取管理员网络恢复记录。");
            return result;
        }
        stored = file.readAll();
    }

    if (!stored.isEmpty()) {
        Iec61850RecoveryRecord record;
        if (!decodeIec61850RecoveryRecord(stored, &record)) {
            result.error = record.damaged
                ? QObject::tr("管理员网络恢复记录损坏，禁止覆盖。")
                : QObject::tr("管理员网络恢复记录内容无效，禁止修改网络。");
            return result;
        }
        const int recoveredIndex = iec61850ResolveRecoveryInterface(record.operation);
        if (recoveredIndex <= 0) {
            // 承载网卡已不存在：遗留地址随网卡一起消失，必须清除记录，
            // 否则后续的配置与清理都会被这条记录挡住。
            const QString persistenceError = persist(QByteArray{});
            if (!persistenceError.isEmpty()) {
                result.error = persistenceError;
                return result;
            }
        } else {
            record.operation.interfaceIndex = recoveredIndex;
            if (!iec61850MayTakeOverRecovery(record.ownerExecutable, record.ownerPid,
                                             operation.ownerPid,
                                             ownerProcessAlive(record.ownerPid,
                                                 QFileInfo(record.ownerExecutable).fileName()))) {
                result.error = QObject::tr("另一 IEC 61850 实例（%1，PID %2）正在使用本机辅助 IP；"
                                           "请先在该实例中停止服务或清理网络后再试。")
                                   .arg(record.ownerExecutable).arg(record.ownerPid);
                return result;
            }
            if (!record.operation.addresses.isEmpty()) {
                // 恢复阶段删除的是上次遗留的地址，不属于本次请求的变更集合；
                // 上报它们会让调用方把成功的清理误判为“返回了请求之外的地址”。
                QStringList removed;
                const QString recoveryError = applyLinux(record.operation, &removed);
                if (!recoveryError.isEmpty()) {
                    result.error = QObject::tr("上次 IEC 61850 网络改动未能恢复：%1")
                                       .arg(recoveryError);
                    return result;
                }
            }
            const QString persistenceError = persist(QByteArray{});
            if (!persistenceError.isEmpty()) {
                result.error = persistenceError;
                return result;
            }
        }
    }
    if (operation.remove) {
        if (stored.isEmpty())
            result.error = applyLinux(operation, &result.changedAddresses);
        result.success = result.error.isEmpty();
        return result;
    }

    QSet<QString> existing;
    for (const QNetworkInterface &candidate : QNetworkInterface::allInterfaces()) {
        for (const QNetworkAddressEntry &entry : candidate.addressEntries()) {
            if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol)
                existing.insert(entry.ip().toString());
        }
    }
    QStringList planned;
    for (const QString &address : operation.addresses) {
        if (!existing.contains(address))
            planned.append(address);
    }
    if (!planned.isEmpty()) {
        const QString persistenceError = persist(encodeRecord(operation, planned));
        if (!persistenceError.isEmpty()) {
            result.error = QObject::tr("无法保存恢复记录，网络尚未修改：%1")
                               .arg(persistenceError);
            return result;
        }
    }
    result.changedAddresses.clear();
    result.error = applyLinux(operation, &result.changedAddresses);
    const bool keepRecovery = iec61850KeepsRecoveryRecord(
        result.changedAddresses, operation.retainAddresses, !result.error.isEmpty());
    const QString persistenceError = persist(
        keepRecovery ? encodeRecord(operation, result.changedAddresses) : QByteArray{});
    if (result.error.isEmpty() && !persistenceError.isEmpty())
        result.error = persistenceError;
    else if (!persistenceError.isEmpty())
        result.error += QLatin1Char('\n') + persistenceError;
    result.success = result.error.isEmpty();
    return result;
}

#endif

Iec61850NetworkOperationResult applyLocally(const Iec61850NetworkOperation &operation)
{
    Iec61850NetworkOperationResult result;
    result.error = validate(operation);
    if (!result.error.isEmpty())
        return result;
#ifdef Q_OS_WIN
    return applyManagedWindows(operation);
#elif defined(Q_OS_LINUX)
    return applyManagedLinux(operation);
#else
    result.error = QObject::tr("当前平台尚不支持自动配置 IEC 61850 服务地址。");
    return result;
#endif
}

} // namespace

bool isVirtualNetworkInterface(const QNetworkInterface &networkInterface)
{
    const QString normalized = (networkInterface.name() + QLatin1Char(' ')
                                + networkInterface.humanReadableName()).toLower();
    if (normalized.contains(QLatin1Char('*')))
        return true;
    static const QStringList markers = {
        QStringLiteral("vmware"), QStringLiteral("virtualbox"),
        QStringLiteral("virtual"), QStringLiteral("hyper-v"),
        QStringLiteral("loopback"), QStringLiteral("wintun"),
        QStringLiteral("tap-"), QStringLiteral("hamachi"),
        QStringLiteral("zerotier"), QStringLiteral("tailscale"),
        QStringLiteral("nordvpn"), QStringLiteral("docker"),
        QStringLiteral("veth"), QStringLiteral("virbr"),
        QStringLiteral("vboxnet"), QStringLiteral("vmnet"),
        QStringLiteral("vethernet"), QStringLiteral("vgate"),
        QStringLiteral("bluetooth")};
    return std::any_of(markers.cbegin(), markers.cend(),
                       [&normalized](const QString &marker) {
                           return normalized.contains(marker);
                       });
}

namespace {

int maskPrefixLength(quint32 mask)
{
    int bits = 0;
    while (mask) {
        bits += int(mask & 1u);
        mask >>= 1;
    }
    return bits;
}

QString subnetText(quint32 address, quint32 mask)
{
    return QStringLiteral("%1/%2")
        .arg(QHostAddress(address & mask).toString())
        .arg(maskPrefixLength(mask));
}

} // namespace

QVector<Iec61850AddressConflict> iec61850FindLocalAddressConflicts(
    const QVector<Iec61850LocalAddressEntry> &entries, int carrierInterfaceIndex,
    const QStringList &addresses)
{
    // 承载网卡自己的网段：服务地址必须落在其中之一，否则客户端在本链路上根本到不了。
    QStringList carrierSubnets;
    for (const auto &entry : entries) {
        if (entry.interfaceIndex != carrierInterfaceIndex)
            continue;
        QHostAddress local;
        QHostAddress mask;
        if (!local.setAddress(entry.address) || !mask.setAddress(entry.netmask)
            || local.protocol() != QAbstractSocket::IPv4Protocol
            || mask.protocol() != QAbstractSocket::IPv4Protocol) {
            continue;
        }
        const quint32 maskValue = mask.toIPv4Address();
        if (maskValue == 0u || maskValue == 0xffffffffu)
            continue; // /32 辅助地址不构成链路网段。
        carrierSubnets.append(subnetText(local.toIPv4Address(), maskValue));
    }

    QVector<Iec61850AddressConflict> conflicts;
    for (const QString &text : addresses) {
        QHostAddress requested;
        if (!requested.setAddress(text)
            || requested.protocol() != QAbstractSocket::IPv4Protocol) {
            continue; // 非法地址由 validate() 负责，这里不重复判定。
        }
        const quint32 target = requested.toIPv4Address();

        // 与本机已有地址完全相同：无法作为服务地址添加，或本机地址被冒用。
        bool duplicate = false;
        for (const auto &entry : entries) {
            QHostAddress local;
            if (!local.setAddress(entry.address)
                || local.protocol() != QAbstractSocket::IPv4Protocol
                || local.toIPv4Address() != target) {
                continue;
            }
            const bool onCarrier = entry.interfaceIndex == carrierInterfaceIndex;
            // 承载网卡上遗留的 /32 辅助地址由上一次未清理的会话留下，可以直接复用。
            if (onCarrier && entry.netmask == QLatin1String("255.255.255.255"))
                break;
            conflicts.append({text,
                onCarrier
                    ? QObject::tr("与承载网卡「%1」的主地址相同").arg(entry.adapterName)
                    : QObject::tr("已被本机网卡「%1」占用").arg(entry.adapterName),
                Iec61850AddressConflictKind::OccupiedByLocalAddress, QString()});
            duplicate = true;
            break;
        }
        if (duplicate)
            continue;

        // 与承载网卡不同网段：/32 辅助地址挂上去也不会在同一链路上被访问到。
        bool sameSubnet = false;
        for (const auto &entry : entries) {
            if (entry.interfaceIndex != carrierInterfaceIndex)
                continue;
            QHostAddress local;
            QHostAddress mask;
            if (!local.setAddress(entry.address) || !mask.setAddress(entry.netmask)
                || local.protocol() != QAbstractSocket::IPv4Protocol
                || mask.protocol() != QAbstractSocket::IPv4Protocol) {
                continue;
            }
            const quint32 maskValue = mask.toIPv4Address();
            if (maskValue == 0u || maskValue == 0xffffffffu)
                continue;
            if ((local.toIPv4Address() & maskValue) == (target & maskValue)) {
                sameSubnet = true;
                break;
            }
        }
        if (sameSubnet)
            continue;
        if (carrierInterfaceIndex <= 0)
            continue; // 承载网卡未知时无法判断网段，交由后续网络操作给出结果。
        conflicts.append({text,
            carrierSubnets.isEmpty()
                ? QObject::tr("承载网卡没有可用网段")
                : QObject::tr("不在承载网卡网段 %1 内")
                      .arg(carrierSubnets.join(QStringLiteral("、"))),
            carrierSubnets.isEmpty() ? Iec61850AddressConflictKind::CarrierWithoutSubnet
                                     : Iec61850AddressConflictKind::SubnetMismatch,
            carrierSubnets.join(QStringLiteral("、"))});
    }
    return conflicts;
}

QVector<Iec61850AddressConflict> iec61850LocalAddressConflicts(
    const Iec61850NetworkOperation &operation)
{
    QVector<Iec61850LocalAddressEntry> entries;
    for (const QNetworkInterface &networkInterface : QNetworkInterface::allInterfaces()) {
        if (!networkInterface.isValid()
            || networkInterface.flags().testFlag(QNetworkInterface::IsLoopBack)
            || isVirtualNetworkInterface(networkInterface)) {
            continue;
        }
        for (const QNetworkAddressEntry &address : networkInterface.addressEntries()) {
            if (address.ip().protocol() != QAbstractSocket::IPv4Protocol
                || address.ip().isLoopback()) {
                continue;
            }
            entries.append({address.ip().toString(), address.netmask().toString(),
                            networkInterface.humanReadableName().isEmpty()
                                ? networkInterface.name()
                                : networkInterface.humanReadableName(),
                            networkInterface.index()});
        }
    }
    return iec61850FindLocalAddressConflicts(entries, operation.interfaceIndex,
                                             operation.addresses);
}

QByteArray encodeIec61850RecoveryRecord(const Iec61850NetworkOperation &operation,
                                        const QStringList &addresses,
                                        const QString &ownerExecutable, qint64 ownerPid)
{
    // ownerExecutable/ownerPid 用于判定记录归属：其它实例仍在运行时不得接管该记录。
    return QJsonDocument(QJsonObject{
                             {QStringLiteral("version"), 1},
                             {QStringLiteral("interfaceIndex"), operation.interfaceIndex},
                             {QStringLiteral("systemName"), operation.systemName},
                             {QStringLiteral("displayName"), operation.displayName},
                             {QStringLiteral("ownerExecutable"), ownerExecutable},
                             {QStringLiteral("ownerPid"), double(ownerPid)},
                             {QStringLiteral("addresses"),
                              QJsonArray::fromStringList(addresses)}})
        .toJson(QJsonDocument::Compact);
}

bool decodeIec61850RecoveryRecord(const QByteArray &bytes, Iec61850RecoveryRecord *record)
{
    if (!record)
        return false;
    *record = Iec61850RecoveryRecord{};
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(bytes, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        record->damaged = true;
        return false;
    }
    const QJsonObject object = document.object();
    if (object.value(QStringLiteral("version")).toInt() != 1)
        return false;
    record->operation.interfaceIndex = object.value(QStringLiteral("interfaceIndex")).toInt();
    record->operation.systemName = object.value(QStringLiteral("systemName")).toString();
    record->operation.displayName = object.value(QStringLiteral("displayName")).toString();
    // 恢复记录只描述“需要移除的遗留地址”。
    record->operation.remove = true;
    record->ownerExecutable = object.value(QStringLiteral("ownerExecutable")).toString();
    record->ownerPid = qint64(object.value(QStringLiteral("ownerPid")).toDouble());
    for (const QJsonValue &value : object.value(QStringLiteral("addresses")).toArray())
        record->operation.addresses.append(value.toString());
    // 只校验记录内容；承载网卡是否还在由调用方判定，拔除网卡不应留下不可清理的记录。
    return record->operation.addresses.isEmpty()
        || validateAddresses(record->operation).isEmpty();
}

int iec61850ResolveRecoveryInterface(const Iec61850NetworkOperation &operation)
{
    if (operation.interfaceIndex <= 0 || operation.systemName.trimmed().isEmpty())
        return 0;
    const QNetworkInterface byIndex =
        QNetworkInterface::interfaceFromIndex(operation.interfaceIndex);
    if (byIndex.isValid() && byIndex.name() == operation.systemName)
        return operation.interfaceIndex;
    // 网卡可能被重新枚举（序号变化）：按系统名重新定位，否则记录会一直无法校验通过。
    const QNetworkInterface byName = QNetworkInterface::interfaceFromName(operation.systemName);
    return byName.isValid() ? byName.index() : 0;
}

bool iec61850KeepsRecoveryRecord(const QStringList &changedAddresses,
                                 bool retainAddresses, bool failed)
{
    return !changedAddresses.isEmpty() && (!retainAddresses || failed);
}

bool iec61850ChangedAddressesWithinRequest(const QStringList &requested,
                                           const QStringList &changed)
{
    return std::all_of(changed.cbegin(), changed.cend(), [&requested](const QString &address) {
        return requested.contains(address);
    });
}

bool iec61850MayTakeOverRecovery(const QString &ownerExecutable, qint64 ownerPid,
                                 qint64 selfPid, bool ownerAlive)
{
    // 旧版本记录没有归属信息，或归属信息不完整时按可接管处理，避免永久阻塞用户操作。
    if (ownerExecutable.isEmpty() || ownerPid <= 0)
        return true;
    if (ownerPid == selfPid)
        return true;
    return !ownerAlive;
}

bool isIec61850NetworkHelperInvocation(int argc, char *argv[])
{
    return argc == 4 && QByteArray(argv[1]) == HelperArgument;
}

int runIec61850NetworkHelper(int argc, char *argv[])
{
    if (!isIec61850NetworkHelperInvocation(argc, argv))
        return 64;
#ifdef Q_OS_WIN
    const QString pipeName = QString::fromLocal8Bit(argv[2]);
    static const QRegularExpression pipePattern(
        QStringLiteral("^\\\\\\\\\\.\\\\pipe\\\\powercommtools_61850_[a-f0-9]{32}$"));
    bool pidOk = false;
    const DWORD expectedServerPid = QString::fromLatin1(argv[3]).toULong(&pidOk);
    if (!pidOk || expectedServerPid == 0 || !pipePattern.match(pipeName).hasMatch())
        return 64;
    const WindowsHandle pipe(CreateFileW(
        reinterpret_cast<LPCWSTR>(pipeName.utf16()), GENERIC_READ | GENERIC_WRITE,
        0, nullptr, OPEN_EXISTING,
        FILE_FLAG_OVERLAPPED | SECURITY_SQOS_PRESENT | SECURITY_IDENTIFICATION,
        nullptr));
    if (pipe.get() == INVALID_HANDLE_VALUE)
        return 1;
    ULONG actualServerPid = 0;
    if (!GetNamedPipeServerProcessId(pipe.get(), &actualServerPid)
        || actualServerPid != expectedServerPid) {
        return 1;
    }
    DWORD mode = PIPE_READMODE_MESSAGE;
    if (!SetNamedPipeHandleState(pipe.get(), &mode, nullptr, nullptr))
        return 1;
    QByteArray payload;
    QString transferError = transferPipe(pipe.get(), &payload, false);
    Iec61850NetworkOperation operation;
    QString error;
    Iec61850NetworkOperationResult result;
    if (!transferError.isEmpty())
        result.error = transferError;
    else if (!decode(payload, &operation, &error))
        result.error = error;
    else if (operation.ownerPid != qint64(actualServerPid)
             || QFileInfo(operation.ownerExecutable).fileName()
                != QFileInfo(QCoreApplication::applicationFilePath()).fileName())
        result.error = QObject::tr("网络助手请求归属进程不匹配。");
    else
        result = applyLocally(operation);
    QByteArray response = encodeResult(result);
    transferError = transferPipe(pipe.get(), &response, true);
    return transferError.isEmpty() && result.success ? 0 : 1;
#elif defined(Q_OS_LINUX)
    if (QByteArray(argv[3]) != "--stdio")
        return 64;
    Iec61850NetworkOperation operation;
    QString error;
    Iec61850NetworkOperationResult result;
    if (!decode(QByteArray(argv[2]), &operation, &error))
        result.error = error;
    else if (operation.ownerPid <= 0
             || QFileInfo(operation.ownerExecutable).canonicalFilePath()
                != QFileInfo(QCoreApplication::applicationFilePath()).canonicalFilePath()
             || QFileInfo(QStringLiteral("/proc/%1/exe").arg(operation.ownerPid)).symLinkTarget()
                != QFileInfo(QCoreApplication::applicationFilePath()).canonicalFilePath())
        result.error = QObject::tr("网络助手请求归属进程无效或已退出。");
    else
        result = applyLocally(operation);
    const QByteArray response = encodeResult(result);
    std::fwrite(response.constData(), 1, size_t(response.size()), stdout);
    return result.success ? 0 : 1;
#else
    Q_UNUSED(argv)
    return 1;
#endif
}

Iec61850NetworkOperationResult executeIec61850NetworkOperation(
    const Iec61850NetworkOperation &operation)
{
    Iec61850NetworkOperationResult result;
    result.error = validate(operation);
    if (!result.error.isEmpty())
        return result;

    Iec61850NetworkOperation ownedOperation = operation;
    ownedOperation.ownerExecutable = QCoreApplication::applicationFilePath();
    ownedOperation.ownerPid = QCoreApplication::applicationPid();
#ifdef Q_OS_WIN
    // 添加辅助地址前先确认链路上没有主机占用该地址：这一步不需要提权，也不会修改网络，
    // 可以把“提权→加地址→DAD 判重复→回滚→重试”的循环提前成一次明确的拒绝。
    if (!ownedOperation.remove) {
        const QStringList inUse = iec61850ProbeAddressInUseOnLink(ownedOperation);
        if (!inUse.isEmpty()) {
            result.error = QObject::tr("服务地址在承载网卡所在链路上已有主机应答：%1。"
                                       "请先断开该真实装置或改用其它地址，网络未修改。")
                               .arg(inUse.join(QStringLiteral("、")));
            return result;
        }
    }
#endif
    const QByteArray payload = QJsonDocument(encode(ownedOperation)).toJson(QJsonDocument::Compact)
                                   .toBase64(QByteArray::Base64UrlEncoding
                                             | QByteArray::OmitTrailingEquals);
    if (payload.size() > 24000) {
        result.error = QObject::tr("选中的 IED 地址过多，超出网络助手单次请求上限。");
        return result;
    }
    // 大批地址仍逐个执行系统增删命令，不能与单地址操作共享固定的三分钟期限。
    const int helperTimeoutMs = qMax(180000, 60000 + int(operation.addresses.size()) * 4000);

#ifdef Q_OS_WIN
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(
            L"D:P(A;;GA;;;SY)(A;;GA;;;BA)(A;;GA;;;OW)", SDDL_REVISION_1,
            &descriptor, nullptr)) {
        result.error = QObject::tr("无法创建管理员网络助手访问控制。");
        return result;
    }
    const std::unique_ptr<void, LocalCloser> descriptorGuard(descriptor);
    SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES), descriptor, FALSE};
    const QString pipeName = QStringLiteral("\\\\.\\pipe\\powercommtools_61850_")
        + QUuid::createUuid().toString(QUuid::Id128);
    const WindowsHandle pipe(CreateNamedPipeW(
        reinterpret_cast<LPCWSTR>(pipeName.utf16()),
        PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED | FILE_FLAG_FIRST_PIPE_INSTANCE,
        PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS,
        1, MaxPipeMessage, MaxPipeMessage, 30000, &security));
    if (pipe.get() == INVALID_HANDLE_VALUE) {
        result.error = QObject::tr("无法创建管理员网络助手安全管道。");
        return result;
    }
    const WindowsHandle connectionEvent(CreateEventW(nullptr, TRUE, FALSE, nullptr));
    if (!connectionEvent) {
        result.error = QObject::tr("无法创建管理员网络助手连接事件。");
        return result;
    }
    OVERLAPPED connection{};
    connection.hEvent = connectionEvent.get();
    if (!ConnectNamedPipe(pipe.get(), &connection)
        && GetLastError() != ERROR_IO_PENDING) {
        result.error = QObject::tr("无法等待管理员网络助手连接。");
        return result;
    }
    const QString parameters = QStringLiteral("%1 %2 %3")
        .arg(QString::fromLatin1(HelperArgument), pipeName)
        .arg(GetCurrentProcessId());
    SHELLEXECUTEINFOW info{};
    info.cbSize = sizeof(info);
    info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    const std::wstring verb = L"runas";
    const std::wstring executable = QCoreApplication::applicationFilePath().toStdWString();
    const std::wstring arguments = parameters.toStdWString();
    info.lpVerb = verb.c_str();
    info.lpFile = executable.c_str();
    info.lpParameters = arguments.c_str();
    info.nShow = SW_HIDE;
    if (!ShellExecuteExW(&info)) {
        const DWORD code = GetLastError();
        result.cancelled = code == ERROR_CANCELLED;
        result.error = result.cancelled ? QObject::tr("已取消管理员授权，网络未修改。")
                                        : windowsError(QObject::tr("启动管理员网络助手"), code);
        CancelIoEx(pipe.get(), &connection);
        return result;
    }
    const WindowsHandle process(info.hProcess);
    DWORD connected = 0;
    QString communicationError = waitPipeIo(pipe.get(), &connection, 30000, &connected);
    ULONG clientPid = 0;
    if (communicationError.isEmpty()
        && (!GetNamedPipeClientProcessId(pipe.get(), &clientPid)
            || clientPid != GetProcessId(process.get()))) {
        communicationError = QObject::tr("管理员网络助手身份校验失败。");
    }
    QByteArray request = payload;
    if (communicationError.isEmpty())
        communicationError = transferPipe(pipe.get(), &request, true);
    QByteArray response;
    if (communicationError.isEmpty())
        communicationError = transferPipe(pipe.get(), &response, false, helperTimeoutMs);
    if (!communicationError.isEmpty()) {
        TerminateProcess(process.get(), 1);
        WaitForSingleObject(process.get(), 5000);
        result.error = communicationError;
        return result;
    }
    DWORD exitCode = 1;
    if (WaitForSingleObject(process.get(), 10000) != WAIT_OBJECT_0
        || !GetExitCodeProcess(process.get(), &exitCode)) {
        result.error = QObject::tr("管理员网络助手未正常退出；恢复记录将在下次操作时处理。");
        return result;
    }
    result = readResult(response);
    if (result.success != (exitCode == 0)) {
        result.success = false;
        result.error = QObject::tr("管理员网络助手退出状态与返回结果不一致。");
    }
#elif defined(Q_OS_LINUX)
    QProcess process;
    QStringList arguments{QString::fromLatin1(HelperArgument),
                          QString::fromLatin1(payload), QStringLiteral("--stdio")};
    if (geteuid() == 0)
        process.start(QCoreApplication::applicationFilePath(), arguments);
    else {
        arguments.prepend(QCoreApplication::applicationFilePath());
        process.start(QStringLiteral("pkexec"), arguments);
    }
    if (!process.waitForStarted(10000) || !process.waitForFinished(helperTimeoutMs)) {
        process.kill();
        process.waitForFinished(5000);
        result.error = QObject::tr("管理员网络助手未能完成。");
        return result;
    }
    const QByteArray response = process.readAllStandardOutput();
    if (process.exitStatus() == QProcess::NormalExit
        && (process.exitCode() == 126 || process.exitCode() == 127)
        && response.isEmpty()) {
        result.cancelled = true;
        result.error = QObject::tr("已取消管理员授权，网络未修改。");
        return result;
    }
    result = readResult(response);
    if (result.success != (process.exitStatus() == QProcess::NormalExit
                           && process.exitCode() == 0)) {
        result.success = false;
        result.error = QObject::tr("管理员网络助手退出状态与返回结果不一致。");
    }
#else
    result.error = QObject::tr("当前平台尚不支持自动配置 IEC 61850 服务地址。");
    return result;
#endif

    if (result.success && !iec61850ChangedAddressesWithinRequest(operation.addresses,
                                                                 result.changedAddresses)) {
        result.success = false;
        result.error = QObject::tr("管理员网络助手返回了请求之外的地址。");
        result.changedAddresses.clear();
    }
    return result;
}

#ifdef Q_OS_WIN
QStringList iec61850ProbeAddressInUseOnLink(const Iec61850NetworkOperation &operation)
{
    const QNetworkInterface carrier =
        QNetworkInterface::interfaceFromIndex(operation.interfaceIndex);
    if (!carrier.isValid()
        || (!operation.systemName.isEmpty() && carrier.name() != operation.systemName)) {
        // 网卡已变化：交给提权助手在管理员侧重新定位，这里不给出结论。
        return {};
    }
    // 只有承载网卡本身具备真实网段时才能确定二层链路；/32 辅助地址不构成可探测网段。
    QVector<quint32> localAddresses;
    QVector<quint32> localMasks;
    for (const QNetworkAddressEntry &entry : carrier.addressEntries()) {
        if (entry.ip().protocol() != QAbstractSocket::IPv4Protocol || entry.ip().isLoopback())
            continue;
        const quint32 mask = entry.netmask().toIPv4Address();
        if (mask == 0u || mask == 0xffffffffu)
            continue;
        localAddresses.append(entry.ip().toIPv4Address());
        localMasks.append(mask);
    }
    if (localAddresses.isEmpty())
        return {};

    QVector<QPair<quint32, QString>> targets;
    for (const QString &text : operation.addresses) {
        QHostAddress requested;
        if (!requested.setAddress(text)
            || requested.protocol() != QAbstractSocket::IPv4Protocol) {
            continue;
        }
        const quint32 target = requested.toIPv4Address();
        for (int index = 0; index < localAddresses.size(); ++index) {
            if ((localAddresses.at(index) & localMasks.at(index)) == (target & localMasks.at(index))) {
                targets.append(qMakePair(target, text));
                break;
            }
        }
    }
    if (targets.isEmpty())
        return {};

    // SendARP 对无应答地址要等满 ARP 解析超时（实测约 3 s），而在线装置通常几十毫秒内
    // 就应答。因此按地址并行探测，并只等一个较短的预算：超时未应答的地址当作未占用，
    // 由添加后的 DAD 兜底，避免把固定几秒加到每次正常启动上。
    struct ProbeState
    {
        QMutex mutex;
        QVector<QString> results;
        int pending = 0;
    };
    constexpr int MaxParallelProbes = 8;
    constexpr int ProbeBudgetMs = 700;
    auto state = std::make_shared<ProbeState>();
    state->results.resize(targets.size());
    // 探测线程在超时后仍可能继续运行，因此所有共享状态都用 shared_ptr 持有，
    // 不能引用本栈帧上的局部变量。
    auto next = std::make_shared<std::atomic<int>>(0);
    const int workerCount = qMin(MaxParallelProbes, int(targets.size()));
    std::vector<std::thread> workers;
    workers.reserve(static_cast<size_t>(workerCount));
    for (int worker = 0; worker < workerCount; ++worker) {
        {
            const QMutexLocker locker(&state->mutex);
            ++state->pending;
        }
        workers.emplace_back([targets, state, next] {
            for (int index = next->fetch_add(1); index < targets.size();
                 index = next->fetch_add(1)) {
                ULONG mac[2] = {};
                ULONG length = sizeof(mac);
                // SendARP 只做地址解析，不改动本机配置，也不需要管理员权限。
                if (SendARP(IPAddr(htonl(targets.at(index).first)), 0, mac, &length) != NO_ERROR
                    || length < 6) {
                    continue; // 无应答或探测被链路丢弃，不作冲突结论。
                }
                const auto *bytes = reinterpret_cast<const BYTE *>(mac);
                QString macText;
                for (int byte = 0; byte < 6; ++byte) {
                    macText += (byte ? QStringLiteral(":") : QString())
                        + QStringLiteral("%1")
                              .arg(int(bytes[byte]), 2, 16, QLatin1Char('0'))
                              .toUpper();
                }
                const QMutexLocker locker(&state->mutex);
                state->results[index] = QStringLiteral("%1（%2）")
                                            .arg(targets.at(index).second, macText);
            }
            const QMutexLocker locker(&state->mutex);
            --state->pending;
        });
    }
    // 探测线程共享 state，超时后仍可安全收尾；这里不 join 以免退化成等满 ARP 超时。
    for (std::thread &worker : workers)
        worker.detach();
    QElapsedTimer budget;
    budget.start();
    while (budget.elapsed() < ProbeBudgetMs) {
        {
            const QMutexLocker locker(&state->mutex);
            if (state->pending == 0)
                break;
        }
        QThread::msleep(10);
    }
    QStringList inUse;
    {
        const QMutexLocker locker(&state->mutex);
        for (const QString &result : std::as_const(state->results)) {
            if (!result.isEmpty())
                inUse.append(result);
        }
    }
    return inUse;
}
#endif

QString iec61850RollbackAddresses(QStringList *addresses,
    const std::function<QString(const QString &)> &removeAddress)
{
    QStringList errors;
    const QStringList added = *addresses;
    for (auto it = added.crbegin(); it != added.crend(); ++it) {
        const QString error = removeAddress(*it);
        if (error.isEmpty())
            addresses->removeAll(*it);
        else
            errors.append(QObject::tr("回滚地址 %1 失败：%2").arg(*it, error));
    }
    return errors.join(QLatin1Char('\n'));
}

QString iec61850ProbeDuplicateAddress(const QString &program, const QString &interfaceName,
                                     const QString &address)
{
    if (program.isEmpty())
        return QObject::tr("缺少 iputils arping，未修改网络；请安装后重新配置辅助 IP。");
    QProcess probe;
    probe.start(program, {QStringLiteral("-V")});
    if (!probe.waitForStarted(1000) || !probe.waitForFinished(1000)) {
        probe.kill();
        probe.waitForFinished(1000);
        return QObject::tr("无法识别 arping 工具版本，未修改该地址。");
    }
    const QByteArray version = probe.readAllStandardOutput() + probe.readAllStandardError();
    if (probe.exitStatus() != QProcess::NormalExit || probe.exitCode() != 0 || !version.contains("iputils"))
        return QObject::tr("需要 iputils 版本的 arping 执行辅助 IP 冲突检测。");
    // iputils -D: 未收到响应时返回 0。使用 -c 限制探测包数，进程超时按失败处理。
    probe.start(program, {QStringLiteral("-D"), QStringLiteral("-q"), QStringLiteral("-I"), interfaceName,
                          QStringLiteral("-c"), QStringLiteral("2"), address});
    if (!probe.waitForStarted(1000) || !probe.waitForFinished(5000)) {
        probe.kill();
        probe.waitForFinished(1000);
        return QObject::tr("地址 %1 的冲突检测无法完成，未添加该地址。").arg(address);
    }
    if (probe.exitStatus() != QProcess::NormalExit || probe.exitCode() != 0) {
        return QObject::tr("地址 %1 存在冲突或探测失败（退出码 %2）：%3")
            .arg(address).arg(probe.exitCode())
            .arg(QString::fromLocal8Bit(probe.readAllStandardError()).trimmed());
    }
    return {};
}

QString iec61850ProbeDuplicateAddresses(const QString &program, const QString &interfaceName,
                                       const QStringList &addresses)
{
    constexpr int ProbeBatchSize = 8;
    QThreadPool pool;
    pool.setMaxThreadCount(ProbeBatchSize);
    for (qsizetype offset = 0; offset < addresses.size(); offset += ProbeBatchSize) {
        QVector<QFuture<QString>> probes;
        const qsizetype end = qMin(offset + ProbeBatchSize, addresses.size());
        for (qsizetype index = offset; index < end; ++index) {
            const QString address = addresses.at(index);
            probes.append(QtConcurrent::run(&pool, [program, interfaceName, address] {
                return iec61850ProbeDuplicateAddress(program, interfaceName, address);
            }));
        }
        QStringList errors;
        for (auto &probe : probes) {
            const QString error = probe.result();
            if (!error.isEmpty())
                errors.append(error);
        }
        if (!errors.isEmpty())
            return errors.join(QLatin1Char('\n'));
    }
    return {};
}
