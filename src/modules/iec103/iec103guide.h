#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class Iec103Guide : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit Iec103Guide(QObject *parent = nullptr);
    Q_INVOKABLE QVariantList chaptersForLanguage(const QString &language) const;
};
