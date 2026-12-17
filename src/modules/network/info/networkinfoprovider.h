#pragma once

#include "networkinfomodels.h"
#include "networkdiagnostichelpers.h"

struct NetworkSnapshot
{
    QVector<NetworkAdapterInfo> adapters;
    QVector<NetworkRouteInfo> routes;
    QString errorMessage;
    bool arpReadable = false;
    QVector<NetworkDiagnostic::ArpCacheEntry> arpEntries;
    QDateTime arpReadAt;
};

class NetworkInfoProvider
{
public:
    NetworkSnapshot read() const;
};

