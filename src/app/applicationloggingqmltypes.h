#pragma once

#include "applicationlogservice.h"

#include <QQmlEngine>
#include <QtQml/qqmlregistration.h>

struct ApplicationLogServiceQmlType
{
    Q_GADGET
    QML_FOREIGN(ApplicationLogService)
    QML_NAMED_ELEMENT(ApplicationLogService)
    QML_SINGLETON

public:
    static ApplicationLogService *create(QQmlEngine *engine, QJSEngine *)
    {
        return new ApplicationLogService(engine);
    }
};
