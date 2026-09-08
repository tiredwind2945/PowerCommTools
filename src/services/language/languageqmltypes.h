#pragma once

#include "languageservice.h"

#include <QQmlEngine>
#include <QtQml/qqmlregistration.h>

struct LanguageServiceQmlType
{
    Q_GADGET
    QML_FOREIGN(LanguageService)
    QML_NAMED_ELEMENT(LanguageService)
    QML_SINGLETON

public:
    static LanguageService *create(QQmlEngine *engine, QJSEngine *)
    {
        auto *service = new LanguageService(engine);
        QObject::connect(service, &LanguageService::languageChanged,
                         engine, &QQmlEngine::retranslate);
        return service;
    }
};
