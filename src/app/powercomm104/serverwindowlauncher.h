#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

class ServerWindowLauncher : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
public:
    Q_INVOKABLE bool open(int currentPort);

private:
    int m_lastSuggestedPort = 0;
};
