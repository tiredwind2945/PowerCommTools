#include <QCoreApplication>
#include "applicationrunner.h"
#include "iec61850networkhelper.h"

int main(int argc, char *argv[])
{
    if (isIec61850NetworkHelperInvocation(argc, argv)) {
        QCoreApplication helper(argc, argv);
        QCoreApplication::setOrganizationName(QStringLiteral("PowerComm"));
        QCoreApplication::setApplicationName(QStringLiteral("PowerCommTools"));
        return runIec61850NetworkHelper(argc, argv);
    }
    return runGuiApplication(argc, argv,
                             {"PowerCommTools", "PowerCommTools", "Main"});
}
