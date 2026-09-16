#include "applicationrunner.h"
#include "iec61850networkhelper.h"

#include <QCoreApplication>

int main(int argc, char *argv[])
{
    if (isIec61850NetworkHelperInvocation(argc, argv)) {
        QCoreApplication helper(argc, argv);
        QCoreApplication::setOrganizationName(QStringLiteral("PowerComm"));
        QCoreApplication::setApplicationName(QStringLiteral("PowerComm61850"));
        return runIec61850NetworkHelper(argc, argv);
    }
    return runGuiApplication(argc, argv,
                             {"PowerComm61850", "PowerComm61850", "Main",
                              ":/qt/qml/PowerComm/AppSupport/icons/powercomm61850.png"});
}
