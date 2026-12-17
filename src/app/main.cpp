#include <QCoreApplication>
#include <cstring>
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
    for (int i = 1; i < argc; ++i)
        if (std::strcmp(argv[i], "--classic") == 0)
            return runGuiApplication(argc, argv, {"PowerCommTools", "PowerCommTools", "Main"});
    return runGuiApplication(argc, argv,
                             {"PowerCommTools", "PowerCommTools", "WorkbenchWindow",
                              ":/qt/qml/PowerComm/AppSupport/icons/app.png", true});
}
