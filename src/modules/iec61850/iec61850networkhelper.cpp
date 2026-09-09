#include "iec61850networkhelper.h"

#include <QCoreApplication>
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
#include <QSet>
#include <QThread>
#include <QUuid>
#include <QRegularExpression>

#include <algorithm>
#include <cstdio>
#include <memory>
#include <type_traits>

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
    return {{QStringLiteral("version"), 1},
            {QStringLiteral("interfaceIndex"), operation.interfaceIndex},
            {QStringLiteral("systemName"), operation.systemName},
            {QStringLiteral("displayName"), operation.displayName},
            {QStringLiteral("remove"), operation.remove},
            {QStringLiteral("retainAddresses"), operation.retainAddresses},
            {QStringLiteral("addresses"), QJsonArray::fromStringList(operation.addresses)}};
}

QString validate(const Iec61850NetworkOperation &operation)
{
    if (operation.interfaceIndex <= 0 || operation.systemName.trimmed().isEmpty())
        return QObject::tr("所选网卡标识无效，请重新扫描网卡。");
    if (operation.remove && operation.retainAddresses)
        return QObject::tr("网络助手请求不能同时保留和移除辅助 IP。");
    const QNetworkInterface networkInterface = QNetworkInterface::interfaceFromIndex(operation.interfaceIndex);
    if (!networkInterface.isValid() || networkInterface.name() != operation.systemName)
        return QObject::tr("所选网卡已变化，请重新扫描后再试。");
    if (networkInterface.type() != QNetworkInterface::Ethernet
        && networkInterface.type() != QNetworkInterface::Wifi)
        return QObject::tr("所选接口不是以太网或无线网卡。");
    if (isVirtualNetworkInterface(networkInterface))
        return QObject::tr("所选接口是虚拟网卡，已拒绝修改。");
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

QJsonObject recoveryState(const Iec61850NetworkOperation &operation,
                          const QStringList &addresses)
{
    return {{QStringLiteral("version"), 1},
            {QStringLiteral("interfaceIndex"), operation.interfaceIndex},
            {QStringLiteral("systemName"), operation.systemName},
            {QStringLiteral("displayName"), operation.displayName},
            {QStringLiteral("addresses"), QJsonArray::fromStringList(addresses)}};
}

bool decodeRecoveryState(const QJsonObject &object,
                         Iec61850NetworkOperation *operation)
{
    if (object.value(QStringLiteral("version")).toInt() != 1)
        return false;
    operation->interfaceIndex = object.value(QStringLiteral("interfaceIndex")).toInt();
    operation->systemName = object.value(QStringLiteral("systemName")).toString();
    operation->displayName = object.value(QStringLiteral("displayName")).toString();
    operation->remove = true;
    for (const QJsonValue &value : object.value(QStringLiteral("addresses")).toArray())
        operation->addresses.append(value.toString());
    return operation->addresses.isEmpty() || validate(*operation).isEmpty();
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
    const auto persist = [handle = key.get()](const QJsonObject &state) {
        if (state.isEmpty()) {
            const LONG status = RegDeleteValueW(handle, L"State");
            return status == ERROR_SUCCESS || status == ERROR_FILE_NOT_FOUND
                ? QString() : QObject::tr("无法清除网络恢复记录（%1）。").arg(status);
        }
        const QByteArray bytes = QJsonDocument(state).toJson(QJsonDocument::Compact);
        const LONG status = RegSetValueExW(
            handle, L"State", 0, REG_BINARY,
            reinterpret_cast<const BYTE *>(bytes.constData()), DWORD(bytes.size()));
        return status == ERROR_SUCCESS
            ? QString() : QObject::tr("无法写入网络恢复记录（%1）。").arg(status);
    };

    QJsonObject stored;
    DWORD type = 0;
    DWORD size = 0;
    LONG status = RegQueryValueExW(key.get(), L"State", nullptr, &type, nullptr, &size);
    if (status != ERROR_FILE_NOT_FOUND) {
        if (status != ERROR_SUCCESS || type != REG_BINARY || size > MaxPipeMessage) {
            result.error = QObject::tr("管理员网络恢复记录无效，未修改网络。");
            return result;
        }
        QByteArray bytes(int(size), Qt::Uninitialized);
        status = RegQueryValueExW(
            key.get(), L"State", nullptr, &type,
            reinterpret_cast<BYTE *>(bytes.data()), &size);
        const QJsonDocument document = QJsonDocument::fromJson(bytes);
        if (status != ERROR_SUCCESS || !document.isObject()) {
            result.error = QObject::tr("管理员网络恢复记录损坏，禁止覆盖。");
            return result;
        }
        stored = document.object();
    }

    if (!stored.isEmpty()) {
        Iec61850NetworkOperation recovery;
        if (!decodeRecoveryState(stored, &recovery)) {
            result.error = QObject::tr("管理员网络恢复记录内容无效，禁止修改网络。");
            return result;
        }
        if (!recovery.addresses.isEmpty()) {
            QStringList removed;
            const QString recoveryError = applyWindows(recovery, &removed);
            if (!recoveryError.isEmpty()) {
                result.error = QObject::tr("上次 IEC 61850 网络改动未能恢复：%1")
                                   .arg(recoveryError);
                return result;
            }
            result.changedAddresses.append(removed);
        }
        const QString persistenceError = persist({});
        if (!persistenceError.isEmpty()) {
            result.error = persistenceError;
            return result;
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
        const QString persistenceError = persist(recoveryState(operation, planned));
        if (!persistenceError.isEmpty()) {
            result.error = QObject::tr("无法保存恢复记录，网络尚未修改：%1")
                               .arg(persistenceError);
            return result;
        }
    }
    result.changedAddresses.clear();
    result.error = applyWindows(operation, &result.changedAddresses);
    const bool keepRecovery = !result.changedAddresses.isEmpty()
        && (!operation.retainAddresses || !result.error.isEmpty());
    const QString persistenceError = persist(
        keepRecovery ? recoveryState(operation, result.changedAddresses)
                     : QJsonObject{});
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

QString runIp(const QStringList &arguments)
{
    QProcess process;
    process.start(QStringLiteral("ip"), arguments);
    if (!process.waitForStarted(5000) || !process.waitForFinished(15000))
        return QObject::tr("无法执行系统 ip 命令。");
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0)
        return QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
    return {};
}

QString applyLinux(const Iec61850NetworkOperation &operation, QStringList *changed)
{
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
                return QObject::tr("地址 %1 已存在于其他网卡或存在重复绑定。").arg(address);
            continue;
        }
        if (operation.remove && owners.isEmpty())
            continue;
        if (operation.remove
            && (owners.size() != 1 || owners.first().first != operation.interfaceIndex
                || owners.first().second != 32)) {
            return QObject::tr("地址 %1 已被外部修改，未删除该地址。").arg(address);
        }
        const QString specification = address + QStringLiteral("/32");
        QString error = runIp({QStringLiteral("-4"), QStringLiteral("address"),
                               operation.remove ? QStringLiteral("del") : QStringLiteral("add"),
                               specification, QStringLiteral("dev"), operation.systemName,
                               QStringLiteral("noprefixroute")});
        if (!error.isEmpty()) {
            if (!operation.remove && !changed->isEmpty()) {
                for (auto iterator = changed->crbegin(); iterator != changed->crend(); ++iterator)
                    runIp({QStringLiteral("-4"), QStringLiteral("address"), QStringLiteral("del"),
                           *iterator + QStringLiteral("/32"), QStringLiteral("dev"),
                           operation.systemName, QStringLiteral("noprefixroute")});
                changed->clear();
            }
            return error;
        }
        changed->append(address);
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
    const auto persist = [&statePath](const QJsonObject &state) {
        if (state.isEmpty()) {
            return !QFileInfo::exists(statePath) || QFile::remove(statePath)
                ? QString() : QObject::tr("无法清除管理员网络恢复记录。");
        }
        QSaveFile file(statePath);
        file.setDirectWriteFallback(false);
        if (!file.open(QIODevice::WriteOnly))
            return QObject::tr("无法写入管理员网络恢复记录。");
        if (!file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner))
            return QObject::tr("无法保护管理员网络恢复记录权限。");
        const QByteArray bytes = QJsonDocument(state).toJson(QJsonDocument::Compact);
        if (file.write(bytes) != bytes.size() || !file.commit())
            return QObject::tr("无法提交管理员网络恢复记录。");
        const QByteArray nativePath = QFile::encodeName(statePath);
        return chmod(nativePath.constData(), 0600) == 0
            ? QString() : QObject::tr("无法保护管理员网络恢复记录权限。");
    };
    const auto encodeState = [](const Iec61850NetworkOperation &source,
                                const QStringList &addresses) {
        return QJsonObject{{QStringLiteral("version"), 1},
                           {QStringLiteral("interfaceIndex"), source.interfaceIndex},
                           {QStringLiteral("systemName"), source.systemName},
                           {QStringLiteral("displayName"), source.displayName},
                           {QStringLiteral("addresses"),
                            QJsonArray::fromStringList(addresses)}};
    };
    const auto decodeState = [](const QJsonObject &state,
                                Iec61850NetworkOperation *target) {
        if (state.value(QStringLiteral("version")).toInt() != 1)
            return false;
        target->interfaceIndex = state.value(QStringLiteral("interfaceIndex")).toInt();
        target->systemName = state.value(QStringLiteral("systemName")).toString();
        target->displayName = state.value(QStringLiteral("displayName")).toString();
        target->remove = true;
        for (const QJsonValue &value : state.value(QStringLiteral("addresses")).toArray())
            target->addresses.append(value.toString());
        return target->addresses.isEmpty() || validate(*target).isEmpty();
    };

    QJsonObject stored;
    if (QFileInfo::exists(statePath)) {
        QFile file(statePath);
        if (!file.open(QIODevice::ReadOnly) || file.size() > 1024 * 1024) {
            result.error = QObject::tr("无法安全读取管理员网络恢复记录。");
            return result;
        }
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
        if (!document.isObject()) {
            result.error = QObject::tr("管理员网络恢复记录损坏，禁止覆盖。");
            return result;
        }
        stored = document.object();
    }

    if (!stored.isEmpty()) {
        Iec61850NetworkOperation recovery;
        if (!decodeState(stored, &recovery)) {
            result.error = QObject::tr("管理员网络恢复记录内容无效，禁止修改网络。");
            return result;
        }
        if (!recovery.addresses.isEmpty()) {
            QStringList removed;
            const QString recoveryError = applyLinux(recovery, &removed);
            if (!recoveryError.isEmpty()) {
                result.error = QObject::tr("上次 IEC 61850 网络改动未能恢复：%1")
                                   .arg(recoveryError);
                return result;
            }
            result.changedAddresses.append(removed);
        }
        const QString persistenceError = persist({});
        if (!persistenceError.isEmpty()) {
            result.error = persistenceError;
            return result;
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
        const QString persistenceError = persist(encodeState(operation, planned));
        if (!persistenceError.isEmpty()) {
            result.error = QObject::tr("无法保存恢复记录，网络尚未修改：%1")
                               .arg(persistenceError);
            return result;
        }
    }
    result.changedAddresses.clear();
    result.error = applyLinux(operation, &result.changedAddresses);
    const bool keepRecovery = !result.changedAddresses.isEmpty()
        && (!operation.retainAddresses || !result.error.isEmpty());
    const QString persistenceError = persist(
        keepRecovery ? encodeState(operation, result.changedAddresses)
                     : QJsonObject{});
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

    const QByteArray payload = QJsonDocument(encode(operation)).toJson(QJsonDocument::Compact)
                                   .toBase64(QByteArray::Base64UrlEncoding
                                             | QByteArray::OmitTrailingEquals);
    if (payload.size() > 24000) {
        result.error = QObject::tr("选中的 IED 地址过多，超出网络助手单次请求上限。");
        return result;
    }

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
        communicationError = transferPipe(pipe.get(), &response, false, 180000);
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
    if (!process.waitForStarted(10000) || !process.waitForFinished(180000)) {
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

    if (result.success) {
        for (const QString &address : result.changedAddresses) {
            if (!operation.addresses.contains(address)) {
                result.success = false;
                result.error = QObject::tr("管理员网络助手返回了请求之外的地址。");
                result.changedAddresses.clear();
                break;
            }
        }
    }
    return result;
}
