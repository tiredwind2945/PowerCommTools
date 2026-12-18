#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class ModbusGuide : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit ModbusGuide(QObject *parent = nullptr);
    Q_INVOKABLE QVariantList chaptersForLanguage(const QString &language) const;
};
