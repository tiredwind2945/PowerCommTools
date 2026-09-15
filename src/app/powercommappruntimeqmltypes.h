#pragma once

#include "powercommappruntimeservice.h"

#include <QQmlEngine>
#include <QtQml/qqmlregistration.h>

struct PowerCommAppRuntimeServiceQmlType
{
    Q_GADGET
    QML_FOREIGN(PowerCommAppRuntimeService)
    QML_NAMED_ELEMENT(PowerCommAppRuntime)
    QML_SINGLETON

public:
    static PowerCommAppRuntimeService *create(QQmlEngine *engine, QJSEngine *)
    {
        return new PowerCommAppRuntimeService(engine);
    }
};
