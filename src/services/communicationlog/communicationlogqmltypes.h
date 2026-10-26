#pragma once

#include "communicationlogcontroller.h"
#include "communicationlogarchivecontroller.h"

#include <QtQml/qqmlregistration.h>

// Registration belongs to the QML host; implementations live in the module library.
struct CommunicationLogControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(CommunicationLogController)
    QML_NAMED_ELEMENT(CommunicationLogController)
};

struct CommunicationLogArchiveControllerQmlType
{
    Q_GADGET
    QML_FOREIGN(CommunicationLogArchiveController)
    QML_NAMED_ELEMENT(CommunicationLogArchiveController)
};

