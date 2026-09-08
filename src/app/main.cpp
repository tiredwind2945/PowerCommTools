#include <QGuiApplication>
#include <QCoreApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QUrl>
#include "languageservice.h"
#include "iec61850networkhelper.h"

#include <cstdlib>

int main(int argc, char *argv[])
{
    if (isIec61850NetworkHelperInvocation(argc, argv)) {
        QCoreApplication helper(argc, argv);
        QCoreApplication::setOrganizationName(QStringLiteral("PowerComm"));
        QCoreApplication::setApplicationName(QStringLiteral("PowerCommTools"));
        return runIec61850NetworkHelper(argc, argv);
    }
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerComm"));
    QCoreApplication::setApplicationName(QStringLiteral("PowerCommTools"));
    QCoreApplication::setApplicationVersion(QStringLiteral(POWERCOMMTOOLS_VERSION));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QQmlApplicationEngine engine;
    // Install the saved language before creating any page or controller.
    engine.singletonInstance<LanguageService *>("PowerCommTools", "LanguageService");
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    engine.loadFromModule(QStringLiteral("PowerCommTools"), QStringLiteral("Main"));
    return app.exec();
}
