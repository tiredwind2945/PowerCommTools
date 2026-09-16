#pragma once

struct ApplicationLaunchConfig
{
    const char *applicationName = nullptr;
    const char *qmlUri = nullptr;
    const char *rootType = "Main";
};

int runGuiApplication(int argc, char *argv[], const ApplicationLaunchConfig &config);
