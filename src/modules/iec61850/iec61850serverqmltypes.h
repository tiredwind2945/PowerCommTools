#pragma once

#include "iec61850servercontroller.h"

#include <QtQml/qqmlregistration.h>

// QML registration stays in the application host; the implementation lives in
// powercommtools_iec61850server.
struct Iec61850ServerControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(Iec61850ServerController)
    QML_NAMED_ELEMENT(Iec61850ServerController)
};
