#pragma once

#include "modbustcpcontroller.h"
#include "modbusrtucontroller.h"
#include "modbustcpsimulator.h"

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


struct ModbusTcpSimulatorQmlType
{
    Q_GADGET
    QML_FOREIGN(ModbusTcpSimulator)
    QML_NAMED_ELEMENT(ModbusTcpSimulator)
};
