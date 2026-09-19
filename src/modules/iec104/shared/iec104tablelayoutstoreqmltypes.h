#pragma once

#include "iec104tablelayoutstore.h"

#include <QtQml/qqmlregistration.h>

// Registration belongs to the QML host; implementations live in the module library.
struct Iec104TableLayoutStoreQmlType
{
    Q_GADGET
    QML_FOREIGN(Iec104TableLayoutStore)
    QML_NAMED_ELEMENT(Iec104TableLayout)
    QML_SINGLETON
};
