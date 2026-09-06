#pragma once

#include <QString>
#include <QStringList>

namespace NetworkDiagnostic {

struct PingOptions
{
    QString target;
    int packetCount = 4;
    int timeoutMs = 1000;
    bool continuous = false;
    bool ipv6 = false;
    QString source;
};

struct Ipv4RouteCandidate
{
    QString destination;
    int prefixLength = 0;
    int metric = 0;
};

bool isValidPingTarget(const QString &target);
QStringList pingArguments(const PingOptions &options, bool windowsPlatform);
QString ipv4Mask(int prefixLength);
QString ipv4FromLittleEndianHex(const QString &value);
int bestIpv4RouteIndex(const QString &target, const QList<Ipv4RouteCandidate> &routes);

} // namespace NetworkDiagnostic
