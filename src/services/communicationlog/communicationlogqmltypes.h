#pragma once

#include "communicationlogcontroller.h"

#include <QtQml/qqmlregistration.h>

// Registration belongs to the QML host; implementations live in the module library.
struct CommunicationLogControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(CommunicationLogController)
    QML_NAMED_ELEMENT(CommunicationLogController)
};

