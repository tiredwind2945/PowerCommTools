#include <QtTest>

#include <QFile>
#include <QGuiApplication>
#include <QJSValue>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QStandardPaths>
#include "iec104servercontroller.h"

class ApplicationNavigationTest : public QObject
{
    Q_OBJECT

private slots:
    void assemblesPagesAndRoutesHomeLinks();
};

void ApplicationNavigationTest::assemblesPagesAndRoutesHomeLinks()
{
    QVERIFY(QFile::exists(QStringLiteral(":/qt/qml/PowerCommTools/images/homehero.png")));
    QVERIFY(QFile::exists(QStringLiteral(":/qt/qml/PowerCommTools/images/brandmark.png")));
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerCommTools/qml/AppPages.qml")));
    QScopedPointer<QObject> pages(component.create());
    QVERIFY2(pages, qPrintable(component.errorString()));

    const auto indexOf = [&](const QString &key) {
        QVariant result;
        if (!QMetaObject::invokeMethod(pages.get(), "indexOfPage",
                Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, key)))
            return -1;
        return result.toInt();
    };
    const auto pageAt = [&](int index) -> QObject * {
        QVariant result;
        if (!QMetaObject::invokeMethod(pages.get(), "pageAt",
                Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, index)))
            return nullptr;
        if (result.canConvert<QObject *>())
            return result.value<QObject *>();
        return result.value<QJSValue>().toQObject();
    };

    for (const QString &key : {QStringLiteral("home"), QStringLiteral("network"),
                              QStringLiteral("iec104"), QStringLiteral("iec61850"),
                              QStringLiteral("iec103"), QStringLiteral("fileanalysis"),
                              QStringLiteral("monitor"), QStringLiteral("settings")}) {
        const int index = indexOf(key);
        QVERIFY(index >= 0);
        QTRY_VERIFY(pageAt(index));
    }

    QObject *monitor = pageAt(indexOf(QStringLiteral("monitor")));
    QCOMPARE(monitor->property("title").toString(), QStringLiteral("报文监视"));
    QVERIFY(!monitor->property("tabCount").isValid());
    QObject *files = pageAt(indexOf(QStringLiteral("fileanalysis")));
    QCOMPARE(files->property("tabCount").toInt(), 1);
    QVERIFY(files != monitor);

    QObject *iec104 = pageAt(indexOf(QStringLiteral("iec104")));
    auto *server = iec104->findChild<Iec104ServerController *>();
    QVERIFY(server);
    auto *roles = iec104->findChild<QObject *>(QStringLiteral("tab_104_role"));
    QVERIFY(roles);
    QVERIFY(server->savePoint(-1, "1001", 1, "breaker", "1", "", 0));
    roles->setProperty("currentIndex", 1);
    roles->setProperty("currentIndex", 0);
    roles->setProperty("currentIndex", 1);
    QCOMPARE(iec104->findChild<Iec104ServerController *>(), server);
    QCOMPARE(server->pointCount(), 1);

    QSignalSpy navigationSpy(pages.get(), SIGNAL(navigate(int)));
    QObject *home = pageAt(indexOf(QStringLiteral("home")));
    QVERIFY(QMetaObject::invokeMethod(home, "openPage",
                                     Q_ARG(QString, QStringLiteral("monitor"))));
    QCOMPARE(navigationSpy.count(), 1);
    QCOMPARE(navigationSpy.takeFirst().at(0).toInt(), indexOf(QStringLiteral("monitor")));
    QCOMPARE(indexOf(QStringLiteral("unknown")), -1);
    QVERIFY(QMetaObject::invokeMethod(pages.get(), "openPage",
                                     Q_ARG(QVariant, QStringLiteral("unknown"))));
    QVERIFY(navigationSpy.isEmpty());

    // Changing navigation must preserve the existing workspace instance.
    pages->setProperty("currentIndex", indexOf(QStringLiteral("fileanalysis")));
    pages->setProperty("currentIndex", indexOf(QStringLiteral("monitor")));
    pages->setProperty("currentIndex", indexOf(QStringLiteral("fileanalysis")));
    QCOMPARE(pageAt(indexOf(QStringLiteral("fileanalysis"))), files);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTests"));
    QCoreApplication::setApplicationName(QStringLiteral("ApplicationNavigation"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    ApplicationNavigationTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstapplicationnavigation.moc"
