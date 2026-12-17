#include "networkdiagnostichelpers.h"
#include "info/networkinfocontroller.h"
#include "info/networkinfomodels.h"
#include "networkdiagnosticscontroller.h"

#include <QtTest>

#include <QFile>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QTemporaryDir>
#include <QTcpServer>
#include <QQuickWindow>
#include <QQuickItem>
#include <QQuickStyle>
#include <QFontDatabase>

class NetworkDiagnosticHelpersTest : public QObject
{
    Q_OBJECT

private slots:
    void validatesTargets();
    void buildsWindowsArguments();
    void buildsLinuxArguments();
    void convertsIpv4Values();
    void matchesBestIpv4Route();
    void filtersRouteRows();
    void matchesArpCacheOnTheSelectedInterface();
    void loadsNetworkToolsPage();
    void loadsNetworkInfoPage();
    void selectsCommonTcpPort();
    void unifiedDiagnostics();
    void rejectsInvalidSourcesWithoutStarting();
    void resultsBoundedAndClearSafe();
    void translatedResultRowsRefreshWithoutReset();
};

void NetworkDiagnosticHelpersTest::validatesTargets()
{
    QVERIFY(NetworkDiagnostic::isValidPingTarget(QStringLiteral("192.168.1.1")));
    QVERIFY(NetworkDiagnostic::isValidPingTarget(QStringLiteral("substation.local")));
    QVERIFY(NetworkDiagnostic::isValidPingTarget(QStringLiteral("fe80::1%12")));
    QVERIFY(!NetworkDiagnostic::isValidPingTarget(QString()));
    QVERIFY(!NetworkDiagnostic::isValidPingTarget(QStringLiteral("bad target")));
    QVERIFY(!NetworkDiagnostic::isValidPingTarget(QStringLiteral("-t")));
    QVERIFY(!NetworkDiagnostic::isValidPingTarget(QStringLiteral("/?")));
    QVERIFY(!NetworkDiagnostic::isValidPingTarget(QString(254, QLatin1Char('a'))));
}

void NetworkDiagnosticHelpersTest::buildsWindowsArguments()
{
    NetworkDiagnostic::PingOptions options;
    options.target = QStringLiteral("192.168.1.10");
    options.packetCount = 6;
    options.timeoutMs = 1500;
    options.source = QStringLiteral("192.168.1.20");

    QCOMPARE(NetworkDiagnostic::pingArguments(options, true),
             QStringList({QStringLiteral("-4"), QStringLiteral("-n"),
                          QStringLiteral("6"), QStringLiteral("-w"),
                          QStringLiteral("1500"), QStringLiteral("-S"),
                          QStringLiteral("192.168.1.20"),
                          QStringLiteral("192.168.1.10")}));

    options.continuous = true;
    const QStringList continuousArguments =
        NetworkDiagnostic::pingArguments(options, true);
    QVERIFY(continuousArguments.contains(QStringLiteral("-t")));
    QVERIFY(!continuousArguments.contains(QStringLiteral("-n")));

    options.ipv6 = true;
    QCOMPARE(NetworkDiagnostic::pingArguments(options, true).constFirst(),
             QStringLiteral("-6"));
}

void NetworkDiagnosticHelpersTest::buildsLinuxArguments()
{
    NetworkDiagnostic::PingOptions options;
    options.target = QStringLiteral("example.test");
    options.packetCount = 3;
    options.timeoutMs = 1001;
    options.source = QStringLiteral("10.0.0.2");

    QCOMPARE(NetworkDiagnostic::pingArguments(options, false),
             QStringList({QStringLiteral("-n"), QStringLiteral("-c"),
                          QStringLiteral("3"), QStringLiteral("-W"),
                          QStringLiteral("2"), QStringLiteral("-I"),
                          QStringLiteral("10.0.0.2"),
                          QStringLiteral("example.test")}));
}

void NetworkDiagnosticHelpersTest::convertsIpv4Values()
{
    QCOMPARE(NetworkDiagnostic::ipv4Mask(0), QStringLiteral("0.0.0.0"));
    QCOMPARE(NetworkDiagnostic::ipv4Mask(24), QStringLiteral("255.255.255.0"));
    QCOMPARE(NetworkDiagnostic::ipv4Mask(32), QStringLiteral("255.255.255.255"));
    QCOMPARE(NetworkDiagnostic::ipv4Mask(33), QStringLiteral("-"));
    QCOMPARE(NetworkDiagnostic::ipv4FromLittleEndianHex(QStringLiteral("0101A8C0")),
             QStringLiteral("192.168.1.1"));
    QCOMPARE(NetworkDiagnostic::ipv4FromLittleEndianHex(QStringLiteral("invalid")),
             QStringLiteral("-"));
}

void NetworkDiagnosticHelpersTest::matchesBestIpv4Route()
{
    const QList<NetworkDiagnostic::Ipv4RouteCandidate> routes{
        {QStringLiteral("0.0.0.0"), 0, 25},
        {QStringLiteral("192.168.0.0"), 16, 5},
        {QStringLiteral("192.168.1.0"), 24, 281},
        {QStringLiteral("192.168.1.0"), 24, 10}};
    QCOMPARE(NetworkDiagnostic::bestIpv4RouteIndex(QStringLiteral("192.168.1.200"),
                                                    routes), 3);
    QCOMPARE(NetworkDiagnostic::bestIpv4RouteIndex(QStringLiteral("8.8.8.8"), routes), 0);
    QCOMPARE(NetworkDiagnostic::bestIpv4RouteIndex(QStringLiteral("192.168.2.1"), routes), 1);
    QCOMPARE(NetworkDiagnostic::bestIpv4RouteIndex(QStringLiteral("999.1.1.1"), routes), -1);
    QCOMPARE(NetworkDiagnostic::bestIpv4RouteIndex(QStringLiteral("::1"), routes), -1);
}

void NetworkDiagnosticHelpersTest::filtersRouteRows()
{
    RouteTableModel model;
    model.setRows({{QStringLiteral("0.0.0.0"), 0, QStringLiteral("0.0.0.0"),
                    QStringLiteral("192.168.1.1"), QStringLiteral("1"),
                    QStringLiteral("Ethernet"), QStringLiteral("192.168.1.2"), 1, 25,
                    QStringLiteral("默认路由")},
                   {QStringLiteral("10.0.0.0"), 24, QStringLiteral("255.255.255.0"),
                    {}, QStringLiteral("2"), QStringLiteral("WLAN"),
                    QStringLiteral("10.0.0.5"), 2, 35, QStringLiteral("直连")}});
    QCOMPARE(model.rowCount(), 2);
    model.setFilter(QStringLiteral("2"), QString());
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.data(model.index(0), RouteTableModel::InterfaceNameRole).toString(),
             QStringLiteral("WLAN"));
    model.setFilter(QString(), QStringLiteral("192.168.1.1"));
    QCOMPARE(model.rowCount(), 1);
    model.setFilter(QString(), QStringLiteral("not-found"));
    QCOMPARE(model.rowCount(), 0);
}

void NetworkDiagnosticHelpersTest::matchesArpCacheOnTheSelectedInterface()
{
    const auto entries = NetworkDiagnostic::parseLinuxArpCache(
        "IP address       HW type     Flags       HW address            Mask     Device\n"
        "192.0.2.20       0x1         0x2         02:12:34:56:78:90     *        port-a\n"
        "192.0.2.20       0x1         0x2         02:ab:cd:ef:34:56     *        port-b\n"
        "192.0.2.1        0x1         0x0         00:00:00:00:00:00     *        port-a\n"
        "malformed row\n");
    QCOMPARE(entries.size(), 3);
    const auto direct = NetworkDiagnostic::arpNeighborIp("192.0.2.20", {});
    const auto nextHop = NetworkDiagnostic::arpNeighborIp("198.51.100.12", "192.0.2.1");
    QCOMPARE(direct, QStringLiteral("192.0.2.20"));
    QCOMPARE(nextHop, QStringLiteral("192.0.2.1"));
    const auto *portA = NetworkDiagnostic::findArpNeighbor(entries, "port-a", direct);
    const auto *portB = NetworkDiagnostic::findArpNeighbor(entries, "port-b", direct);
    QVERIFY(portA && portB);
    QCOMPARE(portA->mac, QStringLiteral("02:12:34:56:78:90"));
    QCOMPARE(portB->mac, QStringLiteral("02:AB:CD:EF:34:56"));
    QVERIFY(!NetworkDiagnostic::findArpNeighbor(entries, "port-c", direct));
    const auto *pending = NetworkDiagnostic::findArpNeighbor(entries, "port-a", nextHop);
    QVERIFY(pending);
    QVERIFY(pending->mac.isEmpty());
}

void NetworkDiagnosticHelpersTest::loadsNetworkToolsPage()
{
    QQmlEngine engine;
    QQmlComponent component(
        &engine,
        QUrl(QStringLiteral(
            "qrc:/qt/qml/PowerCommTools/qml/pages/NetworkToolsPage.qml")));
    QScopedPointer<QObject> page(component.create());

    QVERIFY2(page, qPrintable(component.errorString()));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("btn_network_start")));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("btn_network_stop")));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("btn_network_result_clear")));
    auto *targetField = page->findChild<QObject *>(QStringLiteral("le_network_target"));
    QVERIFY(targetField);
    QVERIFY(targetField->property("text").toString().isEmpty());
    auto *ping = page->findChild<QObject *>("chk_network_ping");
    auto *tcp = page->findChild<QObject *>("chk_network_tcp");
    QVERIFY(ping);
    QVERIFY(tcp);
    ping->setProperty("checked", true);
    tcp->setProperty("checked", true);
    for (int index : {1, 2, 0})
        QVERIFY(QMetaObject::invokeMethod(page.data(), "selectTool", Q_ARG(QVariant, index)));
    QVERIFY(ping->property("checked").toBool());
    QVERIFY(tcp->property("checked").toBool());
    for (const QString &type : {QStringLiteral("tcp"), QStringLiteral("ping")}) {
        QVERIFY(QMetaObject::invokeMethod(page.data(), "selectTool", Q_ARG(QVariant, 1)));
        QVERIFY(QMetaObject::invokeMethod(page.data(), "openProbe",
            Q_ARG(QVariant, type), Q_ARG(QVariant, QString()), Q_ARG(QVariant, QString())));
        QCOMPARE(page->property("currentTool").toInt(), 0);
        QCOMPARE(ping->property("checked").toBool(), type == QStringLiteral("ping"));
        QCOMPARE(tcp->property("checked").toBool(), type == QStringLiteral("tcp"));
    }
    tcp->setProperty("checked", true);
    QQuickWindow window;
    window.resize(1400, 850);
    auto *item = qobject_cast<QQuickItem *>(page.data());
    QVERIFY(item);
    item->setParentItem(window.contentItem());
    item->setSize(QSizeF(1400, 850));
    window.show();
    // Repeater delegates belong to the visual tree, not necessarily the QObject tree.
    const auto findTab = [](auto &&self, QQuickItem *parent, const QString &name) -> QQuickItem * {
        if (parent->objectName() == name)
            return parent;
        for (auto *child : parent->childItems())
            if (auto *match = self(self, child, name))
                return match;
        return nullptr;
    };
    auto *combinedTab = findTab(findTab, item, QStringLiteral("btn_network_tool_0"));
    QVERIFY(combinedTab);
    QCOMPARE(combinedTab->property("text").toString(), QStringLiteral("网络检测"));
    QVERIFY(!findTab(findTab, item, QStringLiteral("btn_network_tool_2")));
    QVERIFY(!findTab(findTab, item, QStringLiteral("btn_network_tool_3")));
    auto *portControl = page->findChild<QObject *>("spb_network_port");
    QVERIFY(portControl);
    auto *portEditor = qvariant_cast<QQuickItem *>(portControl->property("contentItem"));
    QVERIFY(portEditor);
    portEditor->forceActiveFocus();
    QTest::keyClick(&window, Qt::Key_A, Qt::ControlModifier);
    QTest::keyClick(&window, Qt::Key_5);
    QTest::keyClick(&window, Qt::Key_0);
    QTest::keyClick(&window, Qt::Key_2);
    QTest::keyClick(&window, Qt::Key_Tab);
    QCOMPARE(portControl->property("value").toInt(), 502);
    portControl->setProperty("value", 2404);
    auto *diagnostics = page->findChild<NetworkDiagnosticsController *>();
    QVERIFY(diagnostics);
    diagnostics->start({{"target", "127.0.0.1"}, {"ping", true}, {"tcp", false},
        {"count", 1}, {"timeout", 1000}, {"port", 2404}});
    QTRY_COMPARE_WITH_TIMEOUT(diagnostics->state(), QStringLiteral("Idle"), 5000);
    QCOMPARE(diagnostics->results()->rowCount(), 1);
    QTest::qWait(300);
    auto *logHeader = page->findChild<QQuickItem *>(QStringLiteral("btn_network_toggle_logs"));
    auto *logActions = page->findChild<QQuickItem *>(QStringLiteral("bar_network_log_actions"));
    QVERIFY(logHeader && logActions);
    QVERIFY(!logActions->isVisible());
    QVERIFY(logHeader->width() > window.width() * 0.85);
    auto clickLogChevron = [&] {
        const auto point = logHeader->mapToScene(
            QPointF(logHeader->width() - 17, logHeader->height() / 2)).toPoint();
        QVERIFY(window.contentItem()->contains(point));
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, point);
    };
    clickLogChevron();
    QTRY_VERIFY(logActions->isVisible());
    QTest::qWait(100);
    clickLogChevron();
    QTRY_VERIFY(!logActions->isVisible());
    const auto capture = qEnvironmentVariable("NETWORK_QA_CAPTURE");
    if (!capture.isEmpty()) QVERIFY(window.grabWindow().save(capture));
    const auto infoCapture = qEnvironmentVariable("NETWORK_TOOLS_INFO_QA_CAPTURE");
    if (!infoCapture.isEmpty()) {
        page->setProperty("currentTool", 1);
        QTest::qWait(500);
        QVERIFY(window.grabWindow().save(infoCapture));
        page->setProperty("currentTool", 0);
    }
    item->setSize(QSizeF(900, 680));
    window.resize(900, 680);
    QTest::qWait(100);
    if (!capture.isEmpty()) QVERIFY(window.grabWindow().save(capture + ".small.png"));
    item->setParentItem(nullptr);
}

void NetworkDiagnosticHelpersTest::loadsNetworkInfoPage()
{
    QQmlEngine engine;
    QQmlComponent component(
        &engine,
        QUrl(QStringLiteral(
            "qrc:/qt/qml/PowerCommTools/qml/pages/NetworkInfoPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("tbv_network_adapters")));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("tbv_network_routes")));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("le_network_route_target")));
    QVERIFY(page->findChild<QObject *>(QStringLiteral("btn_network_route_query")));
    QObject *clearEventsButton =
        page->findChild<QObject *>(QStringLiteral("btn_network_event_clear"));
    QVERIFY(clearEventsButton);
    auto *controller = page->findChild<NetworkInfoController *>();
    QVERIFY(controller);
    QTRY_VERIFY_WITH_TIMEOUT(controller->summary().contains(QStringLiteral("health")), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(clearEventsButton->property("enabled").toBool(), 5000);
    QVERIFY(!controller->refreshing());
    QSignalSpy refreshSpy(controller, &NetworkInfoController::refreshingChanged);
    controller->refresh();
    QVERIFY(controller->refreshing());
    QTRY_VERIFY_WITH_TIMEOUT(!controller->refreshing(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(refreshSpy.count() >= 2, 5000);
    QQuickWindow window;
    window.resize(1400, 850);
    auto *item = qobject_cast<QQuickItem *>(page.data());
    QVERIFY(item);
    item->setParentItem(window.contentItem());
    item->setSize(QSizeF(1400, 850));
    window.show();
    QTest::qWait(300);
    const auto capture = qEnvironmentVariable("NETWORK_INFO_QA_CAPTURE");
    if (!capture.isEmpty()) {
        QVERIFY(window.grabWindow().save(capture));
        item->setSize(QSizeF(1120, 720));
        window.resize(1120, 720);
        QTest::qWait(100);
        QVERIFY(window.grabWindow().save(capture + ".small.png"));
    }
    auto *eventHeader = page->findChild<QQuickItem *>(QStringLiteral("btn_network_toggle_events"));
    auto *eventActions = page->findChild<QQuickItem *>(QStringLiteral("bar_network_event_actions"));
    QVERIFY(eventHeader && eventActions);
    auto clickEventChevron = [&] {
        const auto point = eventHeader->mapToScene(
            QPointF(eventHeader->width() - 17, eventHeader->height() / 2)).toPoint();
        QVERIFY(window.contentItem()->contains(point));
        QTest::mouseClick(&window, Qt::LeftButton, Qt::NoModifier, point);
    };
    QVERIFY(!eventActions->isVisible());
    clickEventChevron();
    QTRY_VERIFY(eventActions->isVisible());
    QVERIFY(QMetaObject::invokeMethod(clearEventsButton, "clicked"));
    QCOMPARE(controller->events()->rowCount(), 0);
    QVERIFY(!clearEventsButton->property("enabled").toBool());
    clickEventChevron();
    QTRY_VERIFY(!eventActions->isVisible());
    item->setParentItem(nullptr);
}

void NetworkDiagnosticHelpersTest::selectsCommonTcpPort()
{
    QQmlEngine engine;
    QQmlComponent component(
        &engine,
        QUrl(QStringLiteral(
            "qrc:/qt/qml/PowerCommTools/qml/pages/NetworkToolsPage.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));

    QObject *portButton =
        page->findChild<QObject *>(QStringLiteral("btn_network_port_102"));
    QVERIFY(portButton);
    QVERIFY(QMetaObject::invokeMethod(portButton, "triggered"));
    QCOMPARE(page->findChild<QObject *>("spb_network_port")->property("value").toInt(), 102);
    auto *diagnostics = page->findChild<NetworkDiagnosticsController *>();
    QVERIFY(diagnostics);
    QCOMPARE(diagnostics->state(), QStringLiteral("Idle"));
    QCOMPARE(diagnostics->results()->rowCount(), 0);
}

void NetworkDiagnosticHelpersTest::unifiedDiagnostics()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    NetworkDiagnosticsController controller;
    QVariantMap options{{"target", "127.0.0.1"}, {"source", "127.0.0.1"}, {"ping", true},
        {"tcp", true}, {"port", server.serverPort()}, {"count", 2}, {"timeout", 1000},
        {"continuous", false}, {"ipv6", false},
        {"routePrediction", QVariantMap{{"targetIp", "127.0.0.1"}, {"sourceIp", "127.0.0.1"},
                                       {"interfaceName", "test route"}}}};
    controller.start(options);
    controller.start(options);
    QCOMPARE(controller.state(), QStringLiteral("Running"));
    QTRY_COMPARE_WITH_TIMEOUT(controller.state(), QStringLiteral("Idle"), 10000);
    QCOMPARE(controller.results()->rowCount(), 3);
    QCOMPARE(controller.runSummary().value("pingReplies").toInt(), 2);
    QCOMPARE(controller.runSummary().value("pingFailures").toInt(), 0);
    QCOMPARE(controller.runSummary().value("tcpStatus").toString(), QStringLiteral("Success"));
    QCOMPARE(controller.runSummary().value("tcpObservedSource").toString(), QStringLiteral("127.0.0.1"));
    QCOMPARE(controller.runSummary().value("predictedInterface").toString(), QStringLiteral("test route"));
    QCOMPARE(controller.results()->data(controller.results()->index(0, 0), Qt::UserRole + 3).toString(), QStringLiteral("1"));
    for (int i = 0; i < 3; ++i)
        QVERIFY2(controller.results()->data(controller.results()->index(i, 0), Qt::UserRole + 2).toString() == "Success", qPrintable(controller.logs()));
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());
    const QString resultPath = temporaryDirectory.filePath(QStringLiteral("network.log"));
    controller.saveLogs(QUrl::fromLocalFile(resultPath));
    QFile resultFile(resultPath);
    QVERIFY(resultFile.open(QIODevice::ReadOnly | QIODevice::Text));
    QVERIFY(!resultFile.readAll().isEmpty());
    controller.clearLogs();
    QVERIFY(controller.logs().isEmpty());
    QTcpServer closedEndpoint;
    QVERIFY(closedEndpoint.listen(QHostAddress::LocalHost));
    options["port"] = closedEndpoint.serverPort();
    closedEndpoint.close();
    options["count"] = 1;
    controller.start(options);
    QTRY_COMPARE_WITH_TIMEOUT(controller.state(), QStringLiteral("Idle"), 5000);
    QCOMPARE(controller.runSummary().value("pingReplies").toInt(), 1);
    QCOMPARE(controller.runSummary().value("tcpStatus").toString(), QStringLiteral("Failed"));
    QVERIFY(controller.runSummary().value("tcpObservedSource").toString().isEmpty());
    QVERIFY(!controller.runSummary().value("tcpReason").toString().isEmpty());
    QCOMPARE(controller.results()->rowCount(), 5);
    QCOMPARE(controller.currentResults()->rowCount(), 2);
    QCOMPARE(controller.results()->data(controller.results()->index(3, 0), Qt::UserRole + 3).toString(), QStringLiteral("2"));
    options["port"] = server.serverPort();
    options["continuous"] = true;
    controller.start(options);
    QTRY_VERIFY_WITH_TIMEOUT(controller.results()->rowCount() >= 7, 3000);
    controller.stop();
    controller.stop();
    QTRY_COMPARE_WITH_TIMEOUT(controller.state(), QStringLiteral("Idle"), 5000);
    options["target"] = "";
    controller.start(options);
    QCOMPARE(controller.state(), QStringLiteral("Idle"));
    QVERIFY(!controller.error().isEmpty());
    QVERIFY(controller.runSummary().value("stopped").toBool());
    controller.clearResults();
    QVERIFY(controller.runSummary().isEmpty());
    QCOMPARE(controller.results()->rowCount(), 0);
    QCOMPARE(controller.currentResults()->rowCount(), 0);
}
void NetworkDiagnosticHelpersTest::rejectsInvalidSourcesWithoutStarting()
{
    NetworkDiagnosticsController controller;
    auto options = QVariantMap{{"target", "127.0.0.1"}, {"source", "192.0.2.254"}, {"ping", true},
        {"tcp", false}, {"count", 1}, {"timeout", 1000}, {"ipv6", false}};
    controller.start(options);
    QCOMPARE(controller.state(), QStringLiteral("Idle"));
    QVERIFY(!controller.error().isEmpty());
    QVERIFY(controller.runSummary().isEmpty());
    QCOMPARE(controller.results()->rowCount(), 0);

    options["source"] = QString();
    options["target"] = "::1";
    controller.start(options);
    QCOMPARE(controller.state(), QStringLiteral("Idle"));
    QVERIFY(!controller.error().isEmpty());
    QVERIFY(controller.runSummary().isEmpty());

    if (qEnvironmentVariableIsSet("POWERCOMM_TEST_DUPLICATE_SOURCE")) {
        options["target"] = "127.0.0.1";
        options["source"] = QStringLiteral("192.0.2.88");
        controller.start(options);
        QCOMPARE(controller.state(), QStringLiteral("Idle"));
        QVERIFY(controller.error().contains(QStringLiteral("同一个源 IP")));
        QCOMPARE(controller.results()->rowCount(), 0);
    }
}

void NetworkDiagnosticHelpersTest::resultsBoundedAndClearSafe()
{
    DetectionResultModel model;
    for (int i = 0; i < 1005; ++i) model.append("Ping", "127.0.0.1", 0);
    QCOMPARE(model.rowCount(), 1000);
    const auto id = model.append("TCP", "localhost", 2404);
    model.clear();
    model.complete(id, "Success", 1, {});
    QCOMPARE(model.rowCount(), 0);
    const auto next = model.append("Ping", "127.0.0.1", 0);
    model.complete(next, "Cancelled", -1, "cancelled");
    QCOMPARE(model.data(model.index(0), Qt::UserRole + 2).toString(), QStringLiteral("Cancelled"));
}

void NetworkDiagnosticHelpersTest::translatedResultRowsRefreshWithoutReset()
{
    DetectionResultModel model;
    QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
    QSignalSpy reset(&model, &QAbstractItemModel::modelReset);
    model.refreshTranslations();
    QCOMPARE(changed.count(), 0);

    const quint64 id = model.append(QStringLiteral("Ping"), QStringLiteral("127.0.0.1"), 0);
    model.complete(id, QStringLiteral("Success"), 1, {});
    changed.clear();
    model.refreshTranslations();

    QCOMPARE(changed.count(), 1);
    QCOMPARE(reset.count(), 0);
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.data(model.index(0), Qt::UserRole + 2).toString(),
             QStringLiteral("Success"));
}

int main(int argc, char **argv)
{
    QQuickStyle::setStyle("Basic");
    QGuiApplication app(argc, argv);
#ifdef Q_OS_WIN
    QFontDatabase::addApplicationFont("C:/Windows/Fonts/msyh.ttc");
    QFontDatabase::addApplicationFont("C:/Windows/Fonts/consola.ttf");
    QFontDatabase::addApplicationFont("C:/Windows/Fonts/SegoeIcons.ttf");
    app.setFont(QFont("Microsoft YaHei"));
#endif
    NetworkDiagnosticHelpersTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstnetworkdiagnostichelpers.moc"
