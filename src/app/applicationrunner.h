#pragma once

class QByteArray;
class QGuiApplication;
class QWindow;
class LanguageService;
class ThemeService;

struct ApplicationLaunchConfig
{
    const char *applicationName = nullptr;
    const char *qmlUri = nullptr;
    const char *rootType = "Main";
    const char *iconResource = ":/qt/qml/PowerComm/AppSupport/icons/app.png";
    bool workbench = false;
};

int runGuiApplication(int argc, char *argv[], const ApplicationLaunchConfig &config);

void connectToWorkbench(QGuiApplication &app, QWindow *rootWindow,
                        const QByteArray &endpoint, const QByteArray &token,
                        ThemeService *theme, LanguageService *language);
