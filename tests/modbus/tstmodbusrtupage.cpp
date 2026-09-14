#include "modbusrtuprototypecontroller.h"

#include <QtTest>

#include <QFontDatabase>
#include <QGuiApplication>
#include <QImage>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QStandardPaths>

class ModbusRtuPageTest : public QObject
{
    Q_OBJECT

private slots:
    void loadsWithSafeInitialState();
};

void ModbusRtuPageTest::loadsWithSafeInitialState()
{
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerCommTools/qml/pages/ModbusRtuPage.qml")));
    QScopedPointer<QObject> pageObject(component.create());
    QVERIFY2(pageObject, qPrintable(component.errorString()));

    auto *page = qobject_cast<QQuickItem *>(pageObject.get());
    QVERIFY(page);
    QQuickWindow window;
    window.resize(1440, 1024);
    page->setParentItem(window.contentItem());
    page->setSize(QSizeF(1440, 1024));
    window.show();
    QTest::qWait(180);

    auto *controller = page->findChild<ModbusRtuPrototypeController *>(
        QStringLiteral("controller_modbus_rtu_prototype"));
    auto *requestList = page->findChild<QQuickItem *>(
        QStringLiteral("lsv_modbus_rtu_requests"));
    auto *responseList = page->findChild<QQuickItem *>(
        QStringLiteral("lsv_modbus_rtu_response"));
    auto *connectButton = page->findChild<QObject *>(
        QStringLiteral("btn_modbus_rtu_connect"));
    auto *pollingSwitch = page->findChild<QObject *>(
        QStringLiteral("swt_modbus_rtu_polling"));
    auto *addPolling = page->findChild<QObject *>(
        QStringLiteral("btn_modbus_rtu_add_poll"));
    auto *loadTemplates = page->findChild<QObject *>(
        QStringLiteral("btn_modbus_rtu_load_template"));
    QVERIFY(controller);
    QVERIFY(requestList);
    QVERIFY(responseList);
    QVERIFY(connectButton);
    QVERIFY(pollingSwitch);
    QVERIFY(addPolling);
    QVERIFY(loadTemplates);

    QVERIFY(!controller->connected());
    QTRY_COMPARE(requestList->property("count").toInt(), 4);
    QTRY_COMPARE(responseList->property("count").toInt(), 0);
    QCOMPARE(pollingSwitch->property("checked").toBool(), false);
    QCOMPARE(pollingSwitch->property("enabled").toBool(), false);
    QCOMPARE(connectButton->property("enabled").toBool(),
             !controller->availablePorts().isEmpty());

    QVERIFY(QMetaObject::invokeMethod(addPolling, "clicked"));
    QTRY_VERIFY(controller->pollingReady());
    QCOMPARE(pollingSwitch->property("enabled").toBool(), true);
    QCOMPARE(pollingSwitch->property("checked").toBool(), false);

    QVERIFY(QMetaObject::invokeMethod(loadTemplates, "clicked"));
    QTRY_VERIFY(!controller->pollingReady());
    QCOMPARE(responseList->property("count").toInt(), 0);

    const QImage capture = window.grabWindow();
    QVERIFY(!capture.isNull());
    QCOMPARE(capture.size(), QSize(1440, 1024));
    QVERIFY(capture.save(QStringLiteral("modbus-rtu-prototype.png")));

    controller->selectRequestByName(QStringLiteral("自定义请求"));
    QTest::qWait(80);
    const QImage writeCapture = window.grabWindow();
    QVERIFY(!writeCapture.isNull());
    QVERIFY(writeCapture.save(QStringLiteral("modbus-rtu-write-request.png")));
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
#ifdef Q_OS_WIN
    const QString fonts = qEnvironmentVariable("WINDIR") + QStringLiteral("/Fonts/");
    QFontDatabase::addApplicationFont(fonts + QStringLiteral("msyh.ttc"));
    QFontDatabase::addApplicationFont(fonts + QStringLiteral("SegoeIcons.ttf"));
    app.setFont(QFont(QStringLiteral("Microsoft YaHei")));
#endif
    QStandardPaths::setTestModeEnabled(true);
    ModbusRtuPageTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstmodbusrtupage.moc"
