#include "modbusrtucontroller.h"

#include <QtTest>

#include <QFontDatabase>
#include <QGuiApplication>
#include <QImage>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTemporaryDir>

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
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/Modbus/ModbusRtuPage.qml")));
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

    auto *controller = page->findChild<ModbusRtuController *>(
        QStringLiteral("controller_modbus_rtu"));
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

    // 截图只用于人工核对渲染，写入临时目录，避免污染工作目录并让结果依赖固定路径。
    QTemporaryDir captureDir;
    QVERIFY(captureDir.isValid());
    const QImage capture = window.grabWindow();
    QVERIFY(!capture.isNull());
    QCOMPARE(capture.size(), QSize(1440, 1024));
    QVERIFY(capture.save(captureDir.filePath(QStringLiteral("modbus-rtu.png"))));

    // Compact width moves diagnostics into an on-demand dialog, not over the form.
    window.resize(1050, 740);
    page->setSize(QSizeF(1050, 740));
    QTRY_VERIFY(page->property("compactLayout").toBool());
    auto *send = page->findChild<QQuickItem *>(QStringLiteral("btn_modbus_rtu_send"));
    QVERIFY(send);
    QVERIFY(send->isVisible());
    const auto sendInViewport = [&] {
        const QRectF sendGeometry(send->mapToScene(QPointF(0, 0)), send->size());
        return QRectF(0, 0, window.width(), window.height()).contains(sendGeometry);
    };
    QTRY_VERIFY(sendInViewport());
    QVERIFY(!page->findChild<QQuickItem *>(QStringLiteral("pnl_modbus_rtu_details"))->isVisible());
    window.resize(1440, 1024);
    page->setSize(QSizeF(1440, 1024));

    controller->selectRequestByName(QStringLiteral("自定义请求"));
    QTest::qWait(80);
    const QImage writeCapture = window.grabWindow();
    QVERIFY(!writeCapture.isNull());
    QVERIFY(writeCapture.save(captureDir.filePath(QStringLiteral("modbus-rtu-write-request.png"))));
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
    // 设置服务使用默认 QSettings；页面测试改为临时目录中的 INI，避免读写开发机的真实配置。
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope,
                       QStandardPaths::writableLocation(QStandardPaths::TempLocation));
    ModbusRtuPageTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstmodbusrtupage.moc"
