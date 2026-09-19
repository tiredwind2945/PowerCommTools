#include "iec104connectionvalidation.h"

namespace Iec104Shared {

bool parseRemoteAddress(const QString &text, QHostAddress *result)
{
    const QString trimmed = text.trimmed();
    QHostAddress address;
    if (trimmed.isEmpty() || !address.setAddress(trimmed))
        return false;
    if (address.isMulticast() || address == QHostAddress::AnyIPv4
        || address == QHostAddress::AnyIPv6)
        return false;

    if (result)
        *result = address;
    return true;
}

bool parseListenAddress(const QString &text, QHostAddress *result)
{
    const QString trimmed = text.trimmed();
    QHostAddress address;
    if (trimmed.isEmpty() || !address.setAddress(trimmed))
        return false;
    if (address.protocol() != QAbstractSocket::IPv4Protocol)
        return false;

    if (result)
        *result = address;
    return true;
}

bool isValidPort(int port)
{
    return port >= 1 && port <= 65535;
}

bool isValidCommonAddress(int commonAddress)
{
    return commonAddress >= 0 && commonAddress <= 65535;
}

}
