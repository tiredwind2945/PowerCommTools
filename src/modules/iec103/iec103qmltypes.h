#pragma once

#include "iec103mastercontroller.h"
#include "iec103stationcontroller.h"

#include <QtQml/qqmlregistration.h>

struct Iec103MasterControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(Iec103MasterController)
    QML_NAMED_ELEMENT(Iec103MasterController)
};


struct Iec103StationControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(Iec103StationController)
    QML_NAMED_ELEMENT(Iec103StationController)
};
