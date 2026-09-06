#include "networkdiagnostichelpers.h"

#include <QHostAddress>

#include <algorithm>

namespace NetworkDiagnostic {

bool isValidPingTarget(const QString &target)
{
    const QString value = target.trimmed();
    if (value.isEmpty() || value.size() > 253 || value.startsWith(QLatin1Char('-'))
        || value.startsWith(QLatin1Char('/'))) {
        return false;
    }

    return std::none_of(value.cbegin(), value.cend(), [](QChar character) {
        return character.isSpace() || !character.isPrint();
    });
}

QStringList pingArguments(const PingOptions &options, bool windowsPlatform)
{
    QStringList arguments;
    if (windowsPlatform) {
        arguments << (options.ipv6 ? QStringLiteral("-6") : QStringLiteral("-4"));
        if (options.continuous)
            arguments << QStringLiteral("-t");
        else
            arguments << QStringLiteral("-n") << QString::number(options.packetCount);
        arguments << QStringLiteral("-w") << QString::number(options.timeoutMs);
        if (!options.source.isEmpty())
            arguments << QStringLiteral("-S") << options.source;
    } else {
        arguments << QStringLiteral("-n");
        if (!options.continuous)
            arguments << QStringLiteral("-c") << QString::number(options.packetCount);
        const int timeoutSeconds = std::max(1, (options.timeoutMs + 999) / 1000);
        arguments << QStringLiteral("-W") << QString::number(timeoutSeconds);
        if (!options.source.isEmpty())
            arguments << QStringLiteral("-I") << options.source;
    }
    arguments << options.target.trimmed();
    return arguments;
}

QString ipv4Mask(int prefixLength)
{
    if (prefixLength < 0 || prefixLength > 32)
        return QStringLiteral("-");

    const quint32 mask = prefixLength == 0
        ? 0U
        : 0xffffffffU << (32 - prefixLength);
    return QHostAddress(mask).toString();
}

QString ipv4FromLittleEndianHex(const QString &value)
{
    bool ok = false;
    const quint32 littleEndian = value.toUInt(&ok, 16);
    if (!ok)
        return QStringLiteral("-");

    const quint32 address = ((littleEndian & 0x000000ffU) << 24)
        | ((littleEndian & 0x0000ff00U) << 8)
        | ((littleEndian & 0x00ff0000U) >> 8)
        | ((littleEndian & 0xff000000U) >> 24);
    return QHostAddress(address).toString();
}

int bestIpv4RouteIndex(const QString &targetText,
                       const QList<Ipv4RouteCandidate> &routes)
{
    bool targetOk = false;
    const QHostAddress targetAddress(targetText.trimmed());
    const quint32 target = targetAddress.toIPv4Address(&targetOk);
    if (!targetOk || targetAddress.protocol() != QAbstractSocket::IPv4Protocol)
        return -1;

    int bestIndex = -1;
    for (qsizetype index = 0; index < routes.size(); ++index) {
        const Ipv4RouteCandidate &route = routes.at(index);
        if (route.prefixLength < 0 || route.prefixLength > 32)
            continue;
        bool destinationOk = false;
        const quint32 destination = QHostAddress(route.destination)
                                        .toIPv4Address(&destinationOk);
        if (!destinationOk)
            continue;
        const quint32 mask = route.prefixLength == 0
            ? 0U : 0xffffffffU << (32 - route.prefixLength);
        if ((target & mask) != (destination & mask))
            continue;
        if (bestIndex < 0
            || route.prefixLength > routes.at(bestIndex).prefixLength
            || (route.prefixLength == routes.at(bestIndex).prefixLength
                && route.metric < routes.at(bestIndex).metric)) {
            bestIndex = static_cast<int>(index);
        }
    }
    return bestIndex;
}

} // namespace NetworkDiagnostic
