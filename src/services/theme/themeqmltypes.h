#pragma once

#include "themeservice.h"

#include <QQmlEngine>
#include <QtQml/qqmlregistration.h>

struct ThemeServiceQmlType
{
    Q_GADGET
    QML_FOREIGN(ThemeService)
    QML_NAMED_ELEMENT(ThemeService)
    QML_SINGLETON

public:
    static ThemeService *create(QQmlEngine *, QJSEngine *)
    {
        return new ThemeService();
    }
};
