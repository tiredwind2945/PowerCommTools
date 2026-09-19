#include "modbustcpcontroller.h"

#include <QtTest>

#include <QFontDatabase>
#include <QGuiApplication>
#include <QImage>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>

class ModbusTcpPageTest : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void loadsAndKeepsVisibleStateConsistent();
};

void ModbusTcpPageTest::init()
{
    // 连接配置来自统一设置服务；清空后页面从默认参数启动，避免依赖上一次运行。
    QSettings settings;
    settings.remove(QStringLiteral("protocols/modbus/tcp"));
    settings.sync();
}

void ModbusTcpPageTest::loadsAndKeepsVisibleStateConsistent()
{
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/Modbus/ModbusTcpPage.qml")));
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

    auto *controller = page->findChild<ModbusTcpController *>(
        QStringLiteral("controller_modbus_tcp"));
    auto *requestList = page->findChild<QQuickItem *>(QStringLiteral("lsv_modbus_tcp_requests"));
    auto *responseList = page->findChild<QQuickItem *>(QStringLiteral("lsv_modbus_tcp_response"));
    auto *search = page->findChild<QObject *>(QStringLiteral("le_modbus_tcp_search"));
    auto *connectButton = page->findChild<QObject *>(QStringLiteral("btn_modbus_tcp_connect"));
    auto *sendButton = page->findChild<QObject *>(QStringLiteral("btn_modbus_tcp_send"));
    auto *saveRequest = page->findChild<QObject *>(QStringLiteral("btn_modbus_tcp_save_request"));
    auto *functionCombo = page->findChild<QObject *>(QStringLiteral("cmb_modbus_tcp_function"));
    auto *writeValuesColumn = page->findChild<QObject *>(
        QStringLiteral("col_modbus_tcp_write_values"));
    auto *quantityField = page->findChild<QObject *>(QStringLiteral("le_modbus_tcp_quantity"));
    auto *writeValues = page->findChild<QObject *>(QStringLiteral("le_modbus_tcp_write_values"));
    auto *addRequest = page->findChild<QObject *>(QStringLiteral("btn_modbus_tcp_add_request"));
    auto *deleteRequest = page->findChild<QObject *>(QStringLiteral("btn_modbus_tcp_delete_request"));
    QVERIFY(controller);
    QVERIFY(requestList);
    QVERIFY(responseList);
    QVERIFY(search);
    QVERIFY(connectButton);
    QVERIFY(sendButton);
    QVERIFY(saveRequest);
    QVERIFY(functionCombo);
    QVERIFY(writeValuesColumn);
    QVERIFY(quantityField);
    QVERIFY(writeValues);
    QVERIFY(addRequest);
    QVERIFY(deleteRequest);

    QVERIFY(!controller->connected());
    QVERIFY(!controller->connecting());
    QCOMPARE(sendButton->property("enabled").toBool(), false);
    QCOMPARE(connectButton->property("text").toString(), QStringLiteral("连接"));
    QTRY_COMPARE(requestList->property("count").toInt(), 4);
    QCOMPARE(responseList->property("count").toInt(), 0);
    QCOMPARE(functionCombo->property("currentIndex").toInt(), 0);
    QCOMPARE(writeValuesColumn->property("visible").toBool(), false);

    search->setProperty("text", QStringLiteral("输入"));
    QTRY_COMPARE(requestList->property("count").toInt(), 1);
    search->setProperty("text", QString());
    QTRY_COMPARE(requestList->property("count").toInt(), 4);

    // 切换为写请求后出现写入值输入，数量按功能码收敛到实际报文。
    controller->selectRequestByName(QStringLiteral("写入单个寄存器"));
    QTRY_COMPARE(functionCombo->property("currentIndex").toInt(), 2);
    QTRY_COMPARE(writeValuesColumn->property("visible").toBool(), true);
    writeValues->setProperty("text", QStringLiteral("0x00FF"));
    quantityField->setProperty("text", QStringLiteral("5"));
    QVERIFY(QMetaObject::invokeMethod(saveRequest, "clicked"));
    // 写单个寄存器固定 1 个：数量必须按实际报文归一化并回显到界面。
    QCOMPARE(controller->selectedRequest().value(QStringLiteral("quantity")).toInt(), 1);
    QTRY_COMPARE(quantityField->property("text").toString(), QStringLiteral("1"));
    QCOMPARE(controller->selectedRequest().value(QStringLiteral("pduOffset")).toInt(), 0);
    QCOMPARE(controller->selectedRequest().value(QStringLiteral("writeValues")).toString(),
             QStringLiteral("0x00FF"));

    // 未连接时不允许发送，也不会产生任何伪造的响应或报文。
    QCOMPARE(sendButton->property("enabled").toBool(), false);
    const int framesBefore = controller->logController()->frameTotalCount();
    QVERIFY(QMetaObject::invokeMethod(sendButton, "clicked"));
    QTest::qWait(120);
    QVERIFY(!controller->connected());
    QVERIFY(controller->responseRows().isEmpty());
    QCOMPARE(controller->requestCount(), 0);
    QCOMPARE(controller->logController()->frameTotalCount(), framesBefore);

    // 新建/删除请求仍可用，并保持页面状态一致。
    QVERIFY(QMetaObject::invokeMethod(addRequest, "clicked"));
    QTRY_COMPARE(requestList->property("count").toInt(), 5);
    QVERIFY(QMetaObject::invokeMethod(deleteRequest, "clicked"));
    QTRY_COMPARE(requestList->property("count").toInt(), 4);

    // 截图只用于人工核对渲染，写入临时目录，避免污染工作目录并让结果依赖固定路径。
    QTemporaryDir captureDir;
    QVERIFY(captureDir.isValid());
    const QImage capture = window.grabWindow();
    QVERIFY(!capture.isNull());
    QCOMPARE(capture.size(), QSize(1440, 1024));
    QVERIFY(capture.save(captureDir.filePath(QStringLiteral("modbus-tcp.png"))));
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
    ModbusTcpPageTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstmodbustcppage.moc"
