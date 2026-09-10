#pragma once

#include "modbusrtuprototypecontroller.h"

#include <QtQml/qqmlregistration.h>

struct ModbusRtuPrototypeControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(ModbusRtuPrototypeController)
    QML_NAMED_ELEMENT(ModbusRtuPrototypeController)
};
