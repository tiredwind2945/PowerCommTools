#pragma once

#include "iec104clientcontroller.h"

#include <QtQml/qqmlregistration.h>

// Registration belongs to the QML host; implementations live in the module library.
struct Iec104ClientControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(Iec104ClientController)
    QML_NAMED_ELEMENT(Iec104ClientController)
};

