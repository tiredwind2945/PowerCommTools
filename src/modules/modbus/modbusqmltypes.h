#pragma once

#include "modbustcpprototypecontroller.h"
#include "modbusrtuprototypecontroller.h"

#include <QtQml/qqmlregistration.h>

struct ModbusRtuPrototypeControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(ModbusRtuPrototypeController)
    QML_NAMED_ELEMENT(ModbusRtuPrototypeController)
};

struct ModbusTcpPrototypeControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(ModbusTcpPrototypeController)
    QML_NAMED_ELEMENT(ModbusTcpPrototypeController)
};
