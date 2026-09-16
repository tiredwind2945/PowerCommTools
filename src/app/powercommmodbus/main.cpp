#include "applicationrunner.h"

int main(int argc, char *argv[])
{
    return runGuiApplication(argc, argv,
                             {"PowerCommModbus", "PowerCommModbus", "Main",
                              ":/qt/qml/PowerComm/AppSupport/icons/powercommmodbus.png"});
}
