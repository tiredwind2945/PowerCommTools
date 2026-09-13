#include "modbustcpprototypecontroller.h"

#include <QtTest>

#include <QFontDatabase>
#include <QGuiApplication>
#include <QImage>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QStandardPaths>

class ModbusTcpPageTest : public QObject
{
    Q_OBJECT

private slots:
    void loadsAndKeepsVisibleStateConsistent();
};

void ModbusTcpPageTest::loadsAndKeepsVisibleStateConsistent()
{
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerCommTools/qml/pages/ModbusTcpPage.qml")));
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

    auto *controller = page->findChild<ModbusTcpPrototypeController *>(
        QStringLiteral("controller_modbus_tcp_prototype"));
    auto *requestList = page->findChild<QQuickItem *>(QStringLiteral("lsv_modbus_tcp_requests"));
    auto *responseList = page->findChild<QQuickItem *>(QStringLiteral("lsv_modbus_tcp_response"));
    auto *search = page->findChild<QObject *>(QStringLiteral("le_modbus_tcp_search"));
    auto *connectButton = page->findChild<QObject *>(QStringLiteral("btn_modbus_tcp_connect"));
    auto *sendButton = page->findChild<QObject *>(QStringLiteral("btn_modbus_tcp_send"));
    QVERIFY(controller);
    QVERIFY(requestList);
    QVERIFY(responseList);
    QVERIFY(search);
    QVERIFY(connectButton);
    QVERIFY(sendButton);
    QVERIFY(!controller->connected());
    QCOMPARE(sendButton->property("enabled").toBool(), false);
    QTRY_COMPARE(requestList->property("count").toInt(), 4);
    QTRY_COMPARE(responseList->property("count").toInt(), 8);

    search->setProperty("text", QStringLiteral("输入"));
    QTRY_COMPARE(requestList->property("count").toInt(), 1);
    search->setProperty("text", QString());
    controller->selectRequestByName(QStringLiteral("写入单个寄存器"));
    QTRY_COMPARE(responseList->property("count").toInt(), 1);
    QVERIFY(controller->transactionDetail().value(QStringLiteral("function"))
        .toString().startsWith(QStringLiteral("0x06")));

    QVERIFY(QMetaObject::invokeMethod(connectButton, "clicked"));
    QTRY_VERIFY(controller->connected());
    QCOMPARE(sendButton->property("enabled").toBool(), true);
    QVERIFY(QMetaObject::invokeMethod(sendButton, "clicked"));
    QTRY_COMPARE_WITH_TIMEOUT(controller->requestCount(), 1, 1000);

    const QImage capture = window.grabWindow();
    QVERIFY(!capture.isNull());
    QCOMPARE(capture.size(), QSize(1440, 1024));
    QVERIFY(capture.save(QStringLiteral("modbus-tcp-prototype.png")));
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
    ModbusTcpPageTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstmodbustcppage.moc"
