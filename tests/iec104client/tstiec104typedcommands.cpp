#include "iec104clientcontroller.h"

#include <powercomm/iec104/iec104server.h>

#include <QFile>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QtTest>

#include <limits>

using namespace PowerComm::Iec104;

namespace {

quint16 availablePort()
{
    QTcpServer probe;
    if (!probe.listen(QHostAddress::LocalHost))
        return 0;
    return probe.serverPort();
}

void addMapping(Iec104Server &server, int ioa, int typeId, int feedbackType)
{
    DataUpdate update;
    update.ioa = ioa + 100;
    update.typeId = quint8(feedbackType);
    update.value = feedbackType == 1 ? QVariant(false)
        : feedbackType == 3 ? QVariant(1) : QVariant(0);
    update.spontaneous = false;
    QVERIFY(server.requestPointUpdate(update) != 0);
    server.setTypedCommandMapping(ioa, quint8(typeId), int(update.ioa),
                                  quint8(feedbackType), false);
}

void primeClient(Iec104ClientController &controller)
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("points.csv"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QVERIFY(file.write("ioa,name,type\n11,command,YK\n") > 0);
    file.close();
    QVERIFY(controller.importPointTable(QUrl::fromLocalFile(path)));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.importing(), 5000);
    QVERIFY(controller.pointDefinitionCount() > 0);
}

} // namespace

class Iec104TypedCommandsTest : public QObject
{
    Q_OBJECT

private slots:
    void init() { QSettings().clear(); }
    void typedCommandWorkflow_data();
    void typedCommandWorkflow();
    void rejectsInvalidInputs();
    void negativeDirectConfirmationCanRetryWithSelection();
    void drawerSendsSelectedTypeAndMode();
};

void Iec104TypedCommandsTest::typedCommandWorkflow_data()
{
    QTest::addColumn<int>("typeId");
    QTest::addColumn<int>("pointType");
    QTest::addColumn<int>("feedbackType");
    QTest::addColumn<double>("value");
    QTest::addColumn<double>("differentValue");
    QTest::newRow("single") << 45 << 3 << 1 << 1.0 << 0.0;
    QTest::newRow("double") << 46 << 3 << 3 << 2.0 << 1.0;
    QTest::newRow("regulating") << 47 << 3 << 5 << 1.0 << 2.0;
    QTest::newRow("normalized") << 48 << 4 << 9 << 0.5 << -0.5;
    QTest::newRow("scaled") << 49 << 4 << 11 << -123.0 << 123.0;
    QTest::newRow("short-float") << 50 << 4 << 13 << 12.5 << 13.5;
}

void Iec104TypedCommandsTest::typedCommandWorkflow()
{
    QFETCH(int, typeId);
    QFETCH(int, pointType);
    QFETCH(int, feedbackType);
    QFETCH(double, value);
    QFETCH(double, differentValue);
    const quint16 port = availablePort();
    QVERIFY(port);
    Iec104Server server;
    addMapping(server, 11, typeId, feedbackType);
    QSignalSpy received(&server, &Iec104Server::commandReceivedDetailed);
    server.start(QStringLiteral("127.0.0.1"), port, 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);
    Iec104ClientController controller;
    primeClient(controller);
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);

    QVERIFY(controller.prepareCommand(11, pointType));
    QVERIFY(!controller.sendTypedExecute(typeId, value, false));
    QVERIFY(controller.sendTypedSelect(typeId, value));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSelected(), 5000);
    QCOMPARE(controller.commandTypeId(), typeId);
    QVERIFY(!controller.sendTypedExecute(typeId, differentValue, false));
    QVERIFY(!controller.sendTypedExecute(typeId, value, true));
    QVERIFY(controller.commandSelected());
    QVERIFY(controller.sendTypedExecute(typeId, value, false));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSucceeded(), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(received.size(), 2, 5000);
    QCOMPARE(qvariant_cast<ServerCommand>(received.at(0).first()).stage, CommandStage::Select);
    QCOMPARE(qvariant_cast<ServerCommand>(received.at(1).first()).stage, CommandStage::Execute);

    QVERIFY(controller.resetCommand());
    QVERIFY(controller.prepareCommand(11, pointType));
    QVERIFY(controller.sendTypedExecute(typeId, value, true));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSucceeded(), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(received.size(), 3, 5000);
    QCOMPARE(qvariant_cast<ServerCommand>(received.at(2).first()).stage, CommandStage::Execute);
    QCOMPARE(qvariant_cast<ServerCommand>(received.at(2).first()).typeId, quint8(typeId));

    QVERIFY(controller.resetCommand());
    QVERIFY(controller.prepareCommand(11, pointType));
    QVERIFY(controller.sendTypedSelect(typeId, value));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSelected(), 5000);
    QVERIFY(controller.cancelCommand());
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSucceeded(), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(received.size(), 5, 5000);
    QCOMPARE(qvariant_cast<ServerCommand>(received.at(4).first()).stage, CommandStage::Cancel);

    controller.disconnectFromServer();
    server.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!server.isRunning(), 5000);
}

void Iec104TypedCommandsTest::rejectsInvalidInputs()
{
    const quint16 port = availablePort();
    QVERIFY(port);
    Iec104Server server;
    QSignalSpy received(&server, &Iec104Server::commandReceivedDetailed);
    server.start(QStringLiteral("127.0.0.1"), port, 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);
    Iec104ClientController controller;
    primeClient(controller);
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);
    QVERIFY(controller.prepareCommand(11, 3));
    QVERIFY(!controller.sendTypedSelect(48, 0.5));
    QVERIFY(!controller.sendTypedSelect(46, 0));
    QVERIFY(!controller.sendTypedExecute(47, 3, true));
    QVERIFY(!controller.commandBusy());
    QVERIFY(controller.prepareCommand(11, 4));
    QVERIFY(!controller.sendTypedSelect(48, 1.01));
    QVERIFY(!controller.sendTypedSelect(49, 32768));
    QVERIFY(!controller.sendTypedSelect(49, 1.5));
    QVERIFY(!controller.sendTypedExecute(50, std::numeric_limits<double>::infinity(), true));
    QVERIFY(!controller.sendTypedExecute(50, 1e39, true));
    QVERIFY(!controller.sendTypedSelect(51, 1));
    QVERIFY(!controller.commandBusy());
    QCOMPARE(received.size(), 0);
    controller.disconnectFromServer();
    server.stop();
}

void Iec104TypedCommandsTest::drawerSendsSelectedTypeAndMode()
{
    const quint16 port = availablePort();
    QVERIFY(port);
    Iec104Server server;
    addMapping(server, 11, 46, 3);
    addMapping(server, 12, 49, 11);
    QSignalSpy received(&server, &Iec104Server::commandReceivedDetailed);
    server.start(QStringLiteral("127.0.0.1"), port, 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);
    Iec104ClientController controller;
    primeClient(controller);
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);

    QQuickWindow window;
    window.resize(600, 800);
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC104/Iec104ClientCommandDrawer.qml")));
    QScopedPointer<QObject> drawer(component.createWithInitialProperties(
        {{QStringLiteral("controller"), QVariant::fromValue(&controller)}}));
    QVERIFY2(drawer, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(drawer.data());
    QVERIFY(item);
    item->setParentItem(window.contentItem());
    item->setHeight(800);
    window.show();
    auto *type = drawer->findChild<QObject *>(QStringLiteral("cmb_104_command_type"));
    auto *mode = drawer->findChild<QObject *>(QStringLiteral("cmb_104_command_mode"));
    auto *value = drawer->findChild<QObject *>(QStringLiteral("le_104_setpoint_value"));
    auto *send = drawer->findChild<QObject *>(QStringLiteral("btn_104_command_primary"));
    QVERIFY(type && mode && value && send);

    const auto open = [&drawer](int ioa, int pointType) {
        QVariant opened;
        const bool invoked = QMetaObject::invokeMethod(drawer.data(), "openForPoint",
            Q_RETURN_ARG(QVariant, opened), Q_ARG(QVariant, ioa), Q_ARG(QVariant, pointType),
            Q_ARG(QVariant, QStringLiteral("point")), Q_ARG(QVariant, QString()),
            Q_ARG(QVariant, QStringLiteral("—")), Q_ARG(QVariant, QStringLiteral("待接收")),
            Q_ARG(QVariant, false), Q_ARG(QVariant, false));
        return invoked && opened.toBool();
    };
    QVERIFY(open(11, 3));
    QVERIFY(type->setProperty("currentIndex", 1)); // 双点
    QVERIFY(mode->setProperty("currentIndex", 1)); // 直接执行
    QVERIFY(drawer->setProperty("closeValue", true));
    QCOMPARE(drawer->property("commandTypeId").toInt(), 46);
    QVERIFY(QMetaObject::invokeMethod(send, "clicked"));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSucceeded(), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(received.size(), 1, 5000);
    const auto direct = qvariant_cast<ServerCommand>(received.last().first());
    QCOMPARE(direct.typeId, quint8(46));
    QCOMPARE(direct.stage, CommandStage::Execute);
    QCOMPARE(direct.value.toInt(), 2);

    QVERIFY(open(12, 4));
    QVERIFY(type->setProperty("currentIndex", 2)); // 标度化
    QCOMPARE(drawer->property("commandTypeId").toInt(), 49);
    QVERIFY(value->setProperty("text", QStringLiteral("-123")));
    QTRY_VERIFY(send->property("enabled").toBool());
    QVERIFY(QMetaObject::invokeMethod(send, "clicked"));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSelected(), 5000);
    QVERIFY(!type->property("enabled").toBool());
    QVERIFY(!mode->property("enabled").toBool());
    QVERIFY(QMetaObject::invokeMethod(send, "clicked"));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSucceeded(), 5000);
    QTRY_COMPARE_WITH_TIMEOUT(received.size(), 3, 5000);
    QCOMPARE(qvariant_cast<ServerCommand>(received.at(1).first()).stage, CommandStage::Select);
    QCOMPARE(qvariant_cast<ServerCommand>(received.at(2).first()).stage, CommandStage::Execute);
    QCOMPARE(qvariant_cast<ServerCommand>(received.at(2).first()).value.toInt(), -123);
    QVERIFY2(warnings.isEmpty(), "QML command drawer produced warnings");
    controller.disconnectFromServer();
    server.stop();
}

void Iec104TypedCommandsTest::negativeDirectConfirmationCanRetryWithSelection()
{
    const quint16 port = availablePort();
    QVERIFY(port);
    Iec104Server server;
    DataUpdate update;
    update.ioa = 111;
    update.typeId = 3;
    update.value = 1;
    update.spontaneous = false;
    QVERIFY(server.requestPointUpdate(update) != 0);
    server.setTypedCommandMapping(11, 46, 111, 3, true);
    server.start(QStringLiteral("127.0.0.1"), port, 1);
    QTRY_VERIFY_WITH_TIMEOUT(server.isRunning(), 5000);
    Iec104ClientController controller;
    primeClient(controller);
    QVERIFY(controller.connectToServer(QStringLiteral("127.0.0.1"), port));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);
    QVERIFY(controller.prepareCommand(11, 3));
    QVERIFY(controller.sendTypedExecute(46, 2, true));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandFailed(), 5000);
    QVERIFY(!controller.commandSucceeded());
    QVERIFY(controller.sendTypedSelect(46, 2));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSelected(), 5000);
    QVERIFY(controller.sendTypedExecute(46, 2, false));
    QTRY_VERIFY_WITH_TIMEOUT(controller.commandSucceeded(), 5000);
    controller.disconnectFromServer();
    server.stop();
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommTests"));
    QCoreApplication::setApplicationName(QStringLiteral("Iec104TypedCommandsTest"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    Iec104TypedCommandsTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstiec104typedcommands.moc"
