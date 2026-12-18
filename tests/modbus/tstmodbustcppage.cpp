#include "modbustcpcontroller.h"
#include "modbustcpsimulator.h"

#include <QtTest>

#include <QFontDatabase>
#include <QGuiApplication>
#include <QImage>
#include <QJSValue>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTcpServer>
#include <QTcpSocket>

class ModbusTcpPageTest : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void canReadAndSearchBundledGuide();
    void loadsAndKeepsVisibleStateConsistent();
    void sendsEditedAddressAndCommitsEndpointAsOne();
    void simulatorTrialIsManualAndDoesNotReplaceTemplates();
};

void ModbusTcpPageTest::init()
{
    // 连接配置来自统一设置服务；清空后页面从默认参数启动，避免依赖上一次运行。
    QSettings settings;
    settings.remove(QStringLiteral("protocols/modbus/tcp"));
    settings.remove(QStringLiteral("protocols/modbus/tcprequests"));
    settings.remove(QStringLiteral("protocols/modbus/tcpSimulator"));
    settings.sync();
}

void ModbusTcpPageTest::canReadAndSearchBundledGuide()
{
    QQmlEngine engine;
    auto *language = engine.singletonInstance<QObject *>("PowerComm.Services", "LanguageService");
    QVERIFY(language);
    const auto setLanguage = [language](const QString &locale) {
        bool accepted = false;
        return QMetaObject::invokeMethod(language, "setLanguage", Q_RETURN_ARG(bool, accepted),
                                         Q_ARG(QString, locale)) && accepted;
    };
    QVERIFY(setLanguage(QStringLiteral("zh-CN")));
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/Modbus/ModbusGuideDialog.qml")));
    QQuickWindow window;
    window.resize(980, 650);
    window.show();
    QScopedPointer<QObject> guide(component.create());
    QVERIFY2(guide, qPrintable(component.errorString()));
    QVERIFY(guide->setProperty("parent", QVariant::fromValue(window.contentItem())));
    QVERIFY(QMetaObject::invokeMethod(guide.data(), "open"));
    QTRY_VERIFY(guide->property("visible").toBool());
    auto *directory = guide->findChild<QObject *>(QStringLiteral("lsv_modbus_documentation_directory"));
    auto *search = guide->findChild<QObject *>(QStringLiteral("le_modbus_documentation_search"));
    auto *body = guide->findChild<QObject *>(QStringLiteral("txt_modbus_documentation"));
    auto *figure = guide->findChild<QObject *>(QStringLiteral("img_modbus_documentation"));
    QVERIFY(directory && search && body && figure);
    QTRY_COMPARE(directory->property("count").toInt(), 5);
    QVERIFY(body->property("readOnly").toBool());

    QVERIFY(search->setProperty("text", QStringLiteral("230.5 V")));
    QTRY_VERIFY(directory->property("count").toInt() > 0);
    QVERIFY(QMetaObject::invokeMethod(search, "accepted"));
    QTRY_COMPARE(body->property("selectedText").toString(), QStringLiteral("230.5 V"));
    QVERIFY(body->property("text").toString().contains(QStringLiteral("用主站试读")));

    QVERIFY(search->setProperty("text", QStringLiteral("not-a-modbus-guide-topic")));
    QTRY_COMPARE(directory->property("count").toInt(), 0);
    QVERIFY(search->setProperty("text", QString{}));
    QTRY_COMPARE(directory->property("count").toInt(), 5);
    QVERIFY(QMetaObject::invokeMethod(guide.data(), "selectChapter", 3));
    QCOMPARE(guide->property("selectedChapter").toInt(), 3);
    QTRY_COMPARE(figure->property("status").toInt(), 1); // Embedded simulator screenshot.
    QVERIFY(setLanguage(QStringLiteral("en")));
    QTRY_COMPARE(guide->property("currentChapter").toMap().value(QStringLiteral("title")).toString(),
                 QStringLiteral("TCP Simulator"));
    QTRY_COMPARE(figure->property("status").toInt(), 1);
    QVERIFY(figure->property("source").toUrl().toString().contains(QStringLiteral("/images/en/")));
    QVERIFY(search->setProperty("text", QStringLiteral("230.5")));
    QTRY_VERIFY(directory->property("count").toInt() > 0);
    QVERIFY(QMetaObject::invokeMethod(search, "accepted"));
    QTRY_VERIFY(body->property("selectedText").toString().contains(QStringLiteral("230.5"), Qt::CaseInsensitive));
    QVERIFY(!body->property("text").toString().contains(QStringLiteral("简体中文")));
    for (const auto &localized : {qMakePair(QStringLiteral("ja"), QStringLiteral("TCP シミュレーター")),
                                  qMakePair(QStringLiteral("ko"), QStringLiteral("TCP 시뮬레이터")),
                                  qMakePair(QStringLiteral("fr"), QStringLiteral("Simulateur TCP"))}) {
        QVERIFY(setLanguage(localized.first));
        QVERIFY(search->setProperty("text", QString{}));
        QTRY_COMPARE(directory->property("count").toInt(), 5);
        QVERIFY(QMetaObject::invokeMethod(guide.data(), "selectChapter", 3));
        QTRY_COMPARE(guide->property("currentChapter").toMap().value(QStringLiteral("title")).toString(),
                     localized.second);
        QTRY_COMPARE(figure->property("status").toInt(), 1);
        QVERIFY(search->setProperty("text", QStringLiteral("Float32")));
        QTRY_VERIFY(directory->property("count").toInt() > 0);
        QVERIFY(QMetaObject::invokeMethod(search, "accepted"));
        QTRY_COMPARE(body->property("selectedText").toString(), QStringLiteral("Float32"));
    }
    QVERIFY(setLanguage(QStringLiteral("zh-CN")));
    QVERIFY(QMetaObject::invokeMethod(guide.data(), "close"));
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

void ModbusTcpPageTest::sendsEditedAddressAndCommitsEndpointAsOne()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/Modbus/ModbusTcpPage.qml")));
    QScopedPointer<QObject> pageObject(component.create());
    auto *page = qobject_cast<QQuickItem *>(pageObject.get());
    QVERIFY2(page, qPrintable(component.errorString()));
    QQuickWindow window;
    window.resize(1050, 740);
    page->setParentItem(window.contentItem());
    page->setSize(QSizeF(1050, 740));
    window.show();
    QTest::qWait(150);

    const auto find = [page](const char *name) {
        return page->findChild<QObject *>(QString::fromLatin1(name));
    };
    auto *controller = page->findChild<ModbusTcpController *>(
        QStringLiteral("controller_modbus_tcp"));
    auto *host = find("le_modbus_tcp_host");
    auto *port = find("le_modbus_tcp_port");
    auto *unit = find("le_modbus_tcp_unit");
    auto *address = find("le_modbus_tcp_start_address");
    auto *save = find("btn_modbus_tcp_save");
    auto *connect = find("btn_modbus_tcp_connect");
    auto *send = qobject_cast<QQuickItem *>(find("btn_modbus_tcp_send"));
    QVERIFY(controller && host && port && unit && address && save && connect && send);
    QVERIFY(send->mapToScene(QPointF(send->width(), send->height())).x() <= window.width());

    host->setProperty("text", QStringLiteral("127.0.0.1"));
    port->setProperty("text", QString::number(server.serverPort()));
    unit->setProperty("text", QStringLiteral("7"));
    QVERIFY(QMetaObject::invokeMethod(save, "clicked"));
    {
        ModbusTcpController restored;
        QCOMPARE(restored.host(), QStringLiteral("127.0.0.1"));
        QCOMPARE(restored.port(), int(server.serverPort()));
        QCOMPARE(restored.unitId(), 7);
    }

    host->setProperty("text", QStringLiteral("localhost"));
    port->setProperty("text", QStringLiteral("65536"));
    QVERIFY(QMetaObject::invokeMethod(connect, "clicked"));
    QCOMPARE(controller->host(), QStringLiteral("127.0.0.1"));
    QCOMPARE(controller->port(), int(server.serverPort()));
    QVERIFY(!controller->connected() && !controller->connecting());
    QVERIFY(!server.hasPendingConnections());

    host->setProperty("text", QStringLiteral("127.0.0.1"));
    port->setProperty("text", QString::number(server.serverPort()));
    unit->setProperty("text", QStringLiteral("9"));
    QVERIFY(QMetaObject::invokeMethod(connect, "clicked"));
    QTRY_VERIFY(controller->connected());
    QTRY_VERIFY(server.hasPendingConnections());
    auto *peer = server.nextPendingConnection();
    QVERIFY(peer);

    // The request editor must be the source of truth even without a Save click.
    address->setProperty("text", QStringLiteral("40003"));
    QVERIFY(QMetaObject::invokeMethod(send, "clicked"));
    QTRY_VERIFY(peer->bytesAvailable() >= 12);
    const QByteArray frame = peer->read(12);
    QCOMPARE(frame.mid(6).toHex(), QByteArray("090300020008"));
    // A local benign read reply frees the transaction before testing the write confirmation.
    const auto response = frame.left(4) + QByteArray::fromHex("0013090310") + QByteArray(16, '\0');
    QCOMPARE(peer->write(response), qint64(response.size()));
    QTRY_VERIFY(!controller->sending());

    controller->selectRequestByName(QStringLiteral("写入单个寄存器"));
    QVERIFY(QMetaObject::invokeMethod(send, "clicked"));
    auto *confirmation = find("dlg_modbus_tcp_write_confirm");
    QVERIFY(confirmation);
    QTRY_VERIFY(confirmation->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(confirmation, "reject"));
    QTest::qWait(100);
    QCOMPARE(peer->bytesAvailable(), qint64(0));
    QCOMPARE(controller->requestCount(), 1);

    // A pending human confirmation cannot cross a reconnect, even to the same endpoint.
    const QString originalSession = controller->connectionSession();
    QVERIFY(!originalSession.isEmpty());
    QVERIFY(QMetaObject::invokeMethod(send, "clicked"));
    QTRY_VERIFY(confirmation->property("visible").toBool());
    peer->disconnectFromHost();
    QTRY_VERIFY(!confirmation->property("visible").toBool());
    QTRY_VERIFY_WITH_TIMEOUT(controller->connected()
                             && controller->connectionSession() != originalSession, 5000);
    QTRY_VERIFY(server.hasPendingConnections());
    auto *reconnected = server.nextPendingConnection();
    QVERIFY(reconnected);
    QVERIFY(QMetaObject::invokeMethod(confirmation, "accept"));
    QTest::qWait(100);
    QCOMPARE(reconnected->bytesAvailable(), qint64(0));
    QCOMPARE(controller->requestCount(), 1);
}

void ModbusTcpPageTest::simulatorTrialIsManualAndDoesNotReplaceTemplates()
{
    QTcpServer portProbe;
    QVERIFY(portProbe.listen(QHostAddress::LocalHost, 0));
    const auto port = portProbe.serverPort();
    portProbe.close();

    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData(R"(
        import PowerComm.Modbus
        ModbusWorkspace {
            currentTool: "modbus-tcp-simulator"
            showModeTabs: true
            onToolRequested: toolKey => currentTool = toolKey
        })", QUrl(QStringLiteral("qrc:/modbus-trial-harness.qml")));
    QScopedPointer<QObject> workspaceOwner(component.create());
    auto *workspace = qobject_cast<QQuickItem *>(workspaceOwner.get());
    QVERIFY2(workspace, qPrintable(component.errorString()));
    QQuickWindow window;
    window.resize(980, 650);
    workspace->setParentItem(window.contentItem());
    workspace->setSize(QSizeF(980, 650));
    window.show();
    QTest::qWait(150);

    const auto find = [workspace](const char *name) {
        return workspace->findChild<QObject *>(QString::fromLatin1(name));
    };
    auto *master = workspace->findChild<ModbusTcpController *>();
    auto *simulator = workspace->findChild<ModbusTcpSimulator *>();
    auto *trial = qobject_cast<QQuickItem *>(find("btn_modbus_simulator_trial"));
    auto *listener = find("btn_modbus_simulator_listener");
    auto *listenerStatus = find("lbl_modbus_simulator_listener_status");
    auto *feedback = find("lbl_modbus_simulator_feedback");
    auto *portInput = find("le_modbus_simulator_port");
    auto *requestAddress = find("le_modbus_tcp_start_address");
    auto *requestQuantity = find("le_modbus_tcp_quantity");
    auto *connectButton = find("btn_modbus_tcp_connect");
    auto *send = find("btn_modbus_tcp_send");
    auto *end = find("btn_modbus_tcp_end_trial");
    QVERIFY(master && simulator && trial && listener && listenerStatus && feedback && portInput
            && requestAddress && requestQuantity && connectButton && send && end);
    QCOMPARE(trial->property("enabled").toBool(), false);
    QVERIFY(trial->mapToScene(QPointF(trial->width(), trial->height())).x() <= window.width());

    requestAddress->setProperty("text", QStringLiteral("40008"));
    const QVariantList originalTemplates = master->requests();
    const QString originalHost = master->host();
    const int originalPort = master->port();
    portInput->setProperty("text", QString::number(port));
    QVERIFY(QMetaObject::invokeMethod(listener, "clicked"));
    QTRY_VERIFY(simulator->running());
    QTRY_VERIFY(trial->property("enabled").toBool());

    QVERIFY(QMetaObject::invokeMethod(trial, "clicked"));
    QCOMPARE(workspace->property("currentTool").toString(), QStringLiteral("modbus-tcp"));
    QCOMPARE(master->host(), QStringLiteral("127.0.0.1"));
    QCOMPARE(master->port(), int(port));
    QCOMPARE(requestAddress->property("text").toString(), QStringLiteral("0"));
    QCOMPARE(requestQuantity->property("text").toString(), QStringLiteral("2"));
    QTest::qWait(100);
    QVERIFY(!master->connected() && !master->connecting());
    QCOMPARE(simulator->connectedClients(), 0);
    QCOMPARE(master->requestCount(), 0);
    QVERIFY(!master->saveConfiguration());
    QVERIFY(!master->saveRequestTemplates());

    QVERIFY(QMetaObject::invokeMethod(connectButton, "clicked"));
    QTRY_VERIFY(master->connected());
    QTRY_COMPARE(simulator->connectedClients(), 1);
    QCOMPARE(master->requestCount(), 0);
    QVERIFY(QMetaObject::invokeMethod(send, "clicked"));
    QTRY_COMPARE(master->responseRows().size(), 2);
    QCOMPARE(master->responseRows().first().toMap().value(QStringLiteral("floatValue")).toString(),
             QStringLiteral("230.5"));
    const QString statusBefore = listenerStatus->property("text").toString();
    QVERIFY(simulator->editPoint(0, QStringLiteral("250.25")));
    QCOMPARE(listenerStatus->property("text").toString(), statusBefore);
    QVERIFY(!feedback->property("text").toString().isEmpty());
    QVERIFY(QMetaObject::invokeMethod(send, "clicked"));
    QTRY_COMPARE(master->responseRows().size(), 2);
    QTRY_COMPARE(master->responseRows().first().toMap().value(QStringLiteral("floatValue")).toString(),
                 QStringLiteral("250.25"));
    QVERIFY(QMetaObject::invokeMethod(end, "clicked"));
    QCOMPARE(master->requests(), originalTemplates);
    QCOMPARE(master->host(), originalHost);
    QCOMPARE(master->port(), originalPort);
    QCOMPARE(requestAddress->property("text").toString(), QStringLiteral("40008"));
    QTRY_COMPARE(simulator->connectedClients(), 0);
    QVERIFY(simulator->running());

    // Reconnect normally so polling is allowed. Use the same loopback simulator;
    // switching tabs must stop scheduling reads without tearing down either side.
    auto *tabs = find("tab_modbus_modes");
    auto *notice = qobject_cast<QQuickItem *>(find("lbl_modbus_polling_stopped"));
    auto *polling = find("swt_modbus_tcp_polling");
    auto *function = find("cmb_modbus_tcp_function");
    auto *hostInput = find("le_modbus_tcp_host");
    auto *masterPort = find("le_modbus_tcp_port");
    QVERIFY(tabs && notice && polling && function && hostInput && masterPort);
    const auto tabStatuses = [tabs] {
        return tabs->property("tabStatuses").value<QJSValue>().toVariant().toStringList();
    };
    QTRY_COMPARE(tabStatuses().size(), 3);
    QVERIFY(!tabStatuses().at(2).isEmpty());
    QVERIFY(!notice->isVisible());

    hostInput->setProperty("text", QStringLiteral("127.0.0.1"));
    masterPort->setProperty("text", QString::number(port));
    function->setProperty("currentIndex", 0);
    requestAddress->setProperty("text", QStringLiteral("40001"));
    requestQuantity->setProperty("text", QStringLiteral("2"));
    QVERIFY(QMetaObject::invokeMethod(connectButton, "clicked"));
    QTRY_VERIFY(master->connected());
    QTRY_VERIFY(!tabStatuses().at(0).isEmpty());
    QVERIFY(QMetaObject::invokeMethod(send, "clicked"));
    QTRY_VERIFY(!master->sending());
    QVERIFY(polling->property("enabled").toBool());
    QVERIFY(polling->setProperty("checked", true));
    const auto beforePoll = master->requestCount();
    QTRY_VERIFY(master->requestCount() > beforePoll);

    QVERIFY(QMetaObject::invokeMethod(tabs, "tabActivated", 1));
    QCOMPARE(workspace->property("currentTool").toString(), QStringLiteral("modbus-rtu"));
    QVERIFY(!polling->property("checked").toBool());
    QVERIFY(!notice->isVisible());
    const auto afterSwitch = master->requestCount();
    QTest::qWait(1200);
    QCOMPARE(master->requestCount(), afterSwitch);
    QVERIFY(master->connected());
    QVERIFY(simulator->running());
    QCOMPARE(simulator->connectedClients(), 1);

    QVERIFY(QMetaObject::invokeMethod(tabs, "tabActivated", 0));
    QTRY_VERIFY(notice->isVisible());
    QTest::qWait(1200);
    QCOMPARE(master->requestCount(), afterSwitch);
    QVERIFY(polling->setProperty("checked", true));
    QTRY_VERIFY(!notice->isVisible());
    QTRY_VERIFY(master->requestCount() > afterSwitch);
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
