#pragma once

#include "iec61850clientcontroller.h"
#include "iec61850clientsessionmanager.h"

#include <QtQml/qqmlregistration.h>

struct Iec61850ClientControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(Iec61850ClientController)
    QML_NAMED_ELEMENT(Iec61850ClientController)
};

struct Iec61850ClientSessionManagerQmlType
{
    Q_GADGET
    QML_FOREIGN(Iec61850ClientSessionManager)
    QML_NAMED_ELEMENT(Iec61850ClientSessionManager)
};
