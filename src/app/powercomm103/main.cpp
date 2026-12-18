#include "applicationrunner.h"

int main(int argc, char *argv[])
{
    return runGuiApplication(argc, argv,
                             {"PowerComm103", "PowerComm103", "Main",
                              ":/qt/qml/PowerComm/AppSupport/icons/powercomm103.png"});
}
