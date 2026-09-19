#pragma once

#include "modbustcpcontroller.h"
#include "modbusrtucontroller.h"

#include <QtQml/qqmlregistration.h>

struct ModbusRtuControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(ModbusRtuController)
    QML_NAMED_ELEMENT(ModbusRtuController)
};

struct ModbusTcpControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(ModbusTcpController)
    QML_NAMED_ELEMENT(ModbusTcpController)
};
