#include "applicationrunner.h"

#include <QSettings>
#include <QTemporaryDir>
#include <cstdio>
#include <cstring>

int main(int argc, char *argv[])
{
    ApplicationLaunchConfig config{"PowerComm104", "PowerComm104", "Main",
                                   ":/qt/qml/PowerComm/AppSupport/icons/powercomm104.png"};
    if (argc < 2 || std::strcmp(argv[1], "--temporary-server") != 0)
        return runGuiApplication(argc, argv, config);

    // Redirect settings before any service or controller can restore the main window's station.
    QTemporaryDir settings;
    if (!settings.isValid()) {
        std::fprintf(stderr, "Cannot create temporary server settings directory.\n");
        return 1;
    }
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
    QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, settings.path());
    config.rootType = "TemporaryServer";
    return runGuiApplication(argc, argv, config);
}
