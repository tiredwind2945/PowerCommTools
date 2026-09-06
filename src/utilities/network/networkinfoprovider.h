#pragma once

#include "networkinfomodels.h"

struct NetworkSnapshot
{
    QVector<NetworkAdapterInfo> adapters;
    QVector<NetworkRouteInfo> routes;
    QString errorMessage;
};

class NetworkInfoProvider
{
public:
    NetworkSnapshot read() const;
};

