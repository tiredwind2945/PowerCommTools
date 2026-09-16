#include "applicationrunner.h"

int main(int argc, char *argv[])
{
    return runGuiApplication(argc, argv,
                             {"PowerComm104", "PowerComm104", "Main",
                              ":/qt/qml/PowerComm/AppSupport/icons/powercomm104.png"});
}
