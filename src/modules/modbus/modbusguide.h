#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class ModbusGuide : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QVariantList chapters READ chapters CONSTANT)

public:
    explicit ModbusGuide(QObject *parent = nullptr);
    QVariantList chapters() const { return m_chapters; }

private:
    QVariantList m_chapters;
};
