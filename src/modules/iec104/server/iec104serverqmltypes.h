#pragma once
#include "iec104servercontroller.h"
#include <QtQml/qqmlregistration.h>

struct Iec104ServerControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(Iec104ServerController)
    QML_NAMED_ELEMENT(Iec104ServerController)
};
