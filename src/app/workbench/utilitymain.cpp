#include "applicationrunner.h"

int main(int argc, char *argv[])
{
#ifdef POWERCOMMTOOLS_FILE_BROWSER
    return runGuiApplication(argc, argv, {"PowerCommFiles", "PowerCommTools", "FileBrowserWindow",
                             ":/qt/qml/PowerCommTools/icons/file-browser.png"});
#else
    return runGuiApplication(argc, argv, {"PowerCommNetwork", "PowerCommTools", "NetworkToolsWindow",
                             ":/qt/qml/PowerCommTools/icons/network-tools.png"});
#endif
}
