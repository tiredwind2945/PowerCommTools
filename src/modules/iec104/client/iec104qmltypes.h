#pragma once

#include "iec104clientcontroller.h"
#include "iec104connectionmodel.h"

#include <QtQml/qqmlregistration.h>

// Registration belongs to the QML host; implementations live in the module library.
struct Iec104ClientControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(Iec104ClientController)
    QML_NAMED_ELEMENT(Iec104ClientController)
};

struct Iec104ConnectionModelQmlType
{
    Q_GADGET
    QML_FOREIGN(Iec104ConnectionModel)
    QML_NAMED_ELEMENT(Iec104ConnectionModel)
};

struct Iec104ConnectionDraftModelQmlType
{
    Q_GADGET
    QML_FOREIGN(Iec104ConnectionDraftModel)
    QML_NAMED_ELEMENT(Iec104ConnectionDraftModel)
    QML_UNCREATABLE("Owned by Iec104ConnectionModel")
};

