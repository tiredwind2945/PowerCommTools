#pragma once

#include "networkdiagnosticscontroller.h"
#include "info/networkinfocontroller.h"

#include <QtQml/qqmlregistration.h>

// Registration belongs to the QML host; implementations live in the module library.
struct NetworkDiagnosticsControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(NetworkDiagnosticsController)
    QML_NAMED_ELEMENT(NetworkDiagnosticsController)
};

struct NetworkInfoControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(NetworkInfoController)
    QML_NAMED_ELEMENT(NetworkInfoController)
};

