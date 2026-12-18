#include "iec103mastercontroller.h"
#include "iec103readmodel.h"
#include "iec103stationcontroller.h"

#include <QDeadlineTimer>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QScopeGuard>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#ifdef Q_OS_LINUX
#include <fcntl.h>
#include <cstdlib>
#include <unistd.h>
#endif

class Iec103PageTest : public QObject
{
    Q_OBJECT
private slots:
    void opensWithoutSending();
    void opensBundledGuide();
    void presentsAddressedValuesAndBoundedHistory();
#ifdef Q_OS_LINUX
    void readsSyntheticStationThroughSerial();
    void distinguishesSilenceFromAddressMismatch();
    void stationAndMasterStayIndependentWithSeparatePages();
#endif
};

void Iec103PageTest::opensWithoutSending()
{
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/Iec103/Iec103MasterPage.qml")));
    QQuickWindow window;
    window.resize(980, 650);
    QScopedPointer<QObject> pageObject(component.create());
    auto *page = qobject_cast<QQuickItem *>(pageObject.data());
    QVERIFY2(page, qPrintable(component.errorString()));
    page->setParentItem(window.contentItem());
    page->setSize(QSizeF(980, 650));
    window.show();
    auto *controller = page->findChild<Iec103MasterController *>();
    auto *connectButton = page->findChild<QQuickItem *>(QStringLiteral("btn_103_connect"));
    auto *interrogate = page->findChild<QQuickItem *>(QStringLiteral("btn_103_interrogate"));
    auto *tabs = page->findChild<QObject *>(QStringLiteral("tab_103_readings"));
    auto *readings = page->findChild<QQuickItem *>(QStringLiteral("lsv_103_readings"));
    auto *diagnose = page->findChild<QQuickItem *>(QStringLiteral("btn_103_link_diagnostics"));
    auto *dialog = page->findChild<QObject *>(QStringLiteral("dlg_103_link_diagnostics"));
    QVERIFY(controller && connectButton && interrogate && tabs && readings && diagnose && dialog);
    QTRY_VERIFY(interrogate->isVisible());
    QVERIFY(!controller->serialOpen());
    QVERIFY(!controller->linkReady());
    QVERIFY(!interrogate->isEnabled());
    QVERIFY(QRectF(0, 0, 980, 650).contains(QRectF(diagnose->mapToScene({}), diagnose->size())));
    QVERIFY(QMetaObject::invokeMethod(diagnose, "clicked"));
    QTRY_VERIFY(dialog->property("visible").toBool());
    QCOMPARE(controller->diagnostics().value(QStringLiteral("serial")).toString(), QStringLiteral("idle"));
    QVERIFY(controller->diagnostics().value(QStringLiteral("lastAcceptedResponse")).toString().isEmpty());
    QVERIFY(!controller->serialOpen());
    QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
    QVERIFY(!controller->interrogate());
    QVERIFY(!controller->connectSerial({}, 9600, 1, 1, QStringLiteral("1"), QStringLiteral("1")));
    QVERIFY(controller->feedbackWarning());
    QVERIFY(!controller->connectSerial(QStringLiteral("unused-port"), 9600, 1, 1,
                                       QStringLiteral("255"), QStringLiteral("1")));
    QVERIFY(!controller->serialOpen());
    QCOMPARE(controller->logController()->frameTotalCount(), 0);
    QCOMPARE(readings->property("count").toInt(), 0);
    QVERIFY(QRectF(0, 0, 980, 650).contains(
        QRectF(connectButton->mapToScene({}), connectButton->size())));
    QVERIFY(QRectF(0, 0, 980, 650).contains(
        QRectF(interrogate->mapToScene({}), interrogate->size())));
    QVERIFY(QMetaObject::invokeMethod(tabs, "tabActivated", 1));
    QCOMPARE(page->property("viewIndex").toInt(), 1);
    QVERIFY(QMetaObject::invokeMethod(tabs, "tabActivated", 2));
    QCOMPARE(page->property("viewIndex").toInt(), 2);
}

void Iec103PageTest::opensBundledGuide()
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
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/Iec103/Iec103GuideDialog.qml")));
    QQuickWindow window;
    window.resize(980, 650);
    window.show();
    QScopedPointer<QObject> guide(component.create());
    QVERIFY2(guide, qPrintable(component.errorString()));
    QVERIFY(guide->setProperty("parent", QVariant::fromValue(window.contentItem())));
    QVERIFY(QMetaObject::invokeMethod(guide.data(), "open"));
    QTRY_VERIFY(guide->property("visible").toBool());
    auto *body = guide->findChild<QObject *>(QStringLiteral("txt_103_documentation"));
    QVERIFY(body);
    QVERIFY(body->property("readOnly").toBool());
    auto *directory = guide->findChild<QObject *>(QStringLiteral("lsv_103_documentation_directory"));
    auto *search = guide->findChild<QObject *>(QStringLiteral("le_103_documentation_search"));
    auto *figure = guide->findChild<QObject *>(QStringLiteral("img_103_documentation"));
    QVERIFY(directory && search && figure);
    QTRY_COMPARE(directory->property("count").toInt(), 5);
    QVERIFY(body->property("text").toString().contains(QStringLiteral("总召")));
    QTRY_COMPARE(figure->property("status").toInt(), 1); // Image.Ready, resolved from the bundled resource.

    QVERIFY(search->setProperty("text", QStringLiteral("未收到应答")));
    QTRY_COMPARE(directory->property("count").toInt(), 1);
    QVERIFY(QMetaObject::invokeMethod(search, "accepted"));
    QCOMPARE(guide->property("selectedChapter").toInt(), 2);
    QTRY_COMPARE(body->property("selectedText").toString(), QStringLiteral("未收到应答"));

    QVERIFY(search->setProperty("text", QStringLiteral("FUN,INF,")));
    QTRY_COMPARE(directory->property("count").toInt(), 1);
    QVERIFY(QMetaObject::invokeMethod(search, "accepted"));
    QCOMPARE(guide->property("selectedChapter").toInt(), 3);
    QCOMPARE(guide->property("currentChapter").toMap().value(QStringLiteral("title")).toString(),
             QStringLiteral("CSV 点表"));
    QVERIFY(body->property("text").toString().contains(QStringLiteral("FUN,INF,")));
    QTRY_COMPARE(body->property("selectedText").toString(), QStringLiteral("FUN,INF,"));

    QVERIFY(search->setProperty("text", QStringLiteral("not-a-103-section")));
    QTRY_COMPARE(directory->property("count").toInt(), 0);
    QCOMPARE(guide->property("selectedChapter").toInt(), 3);
    QVERIFY(search->setProperty("text", QString{}));
    QTRY_COMPARE(directory->property("count").toInt(), 5);
    QTRY_VERIFY(body->property("selectedText").toString().isEmpty());
    QVERIFY(QMetaObject::invokeMethod(guide.data(), "selectChapter", 1));
    QVERIFY(body->property("text").toString().contains(QStringLiteral("启动模拟")));
    QTRY_COMPARE(figure->property("status").toInt(), 1);
    QVERIFY(setLanguage(QStringLiteral("en")));
    QTRY_COMPARE(guide->property("currentChapter").toMap().value(QStringLiteral("title")).toString(),
                 QStringLiteral("Station Simulator"));
    QTRY_COMPARE(figure->property("status").toInt(), 1);
    QVERIFY(figure->property("source").toUrl().toString().contains(QStringLiteral("/images/en/")));
    QVERIFY(search->setProperty("text", QStringLiteral("general interrogation")));
    QTRY_VERIFY(directory->property("count").toInt() > 0);
    QVERIFY(QMetaObject::invokeMethod(search, "accepted"));
    QTRY_VERIFY(body->property("selectedText").toString().contains(QStringLiteral("general interrogation"), Qt::CaseInsensitive));
    QVERIFY(!body->property("text").toString().contains(QStringLiteral("简体中文")));
    for (const auto &localized : {qMakePair(QStringLiteral("ja"), QStringLiteral("保護リレーシミュレーター")),
                                  qMakePair(QStringLiteral("ko"), QStringLiteral("장치 시뮬레이터")),
                                  qMakePair(QStringLiteral("fr"), QStringLiteral("Simulateur d’appareil"))}) {
        QVERIFY(setLanguage(localized.first));
        QVERIFY(search->setProperty("text", QString{}));
        QTRY_COMPARE(directory->property("count").toInt(), 5);
        QVERIFY(QMetaObject::invokeMethod(guide.data(), "selectChapter", 1));
        QTRY_COMPARE(guide->property("currentChapter").toMap().value(QStringLiteral("title")).toString(),
                     localized.second);
        QTRY_COMPARE(figure->property("status").toInt(), 1);
        QVERIFY(search->setProperty("text", QStringLiteral("fun,inf,")));
        QTRY_VERIFY(directory->property("count").toInt() > 0);
        QVERIFY(QMetaObject::invokeMethod(search, "accepted"));
        QTRY_COMPARE(body->property("selectedText").toString(), QStringLiteral("fun,inf,"));
    }
    QVERIFY(setLanguage(QStringLiteral("zh-CN")));
    QVERIFY(QMetaObject::invokeMethod(guide.data(), "close"));
}

void Iec103PageTest::presentsAddressedValuesAndBoundedHistory()
{
    Iec103ReadModel values;
    Iec103ReadModel history(true);
    const int valueRole = values.roleNames().key("valueText");
    const int timeRole = values.roleNames().key("deviceTimeText");
    Iec103ReadModel::Row row{32, 1, 9, 2, 0, QStringLiteral("1"), {}, {}, QTime(10, 11)};
    values.store(row);
    row.measurementIndex = 1;
    row.value = QStringLiteral("2");
    values.store(row);
    row.measurementIndex = 0;
    row.value = QStringLiteral("3");
    values.store(row);
    QCOMPARE(values.rowCount(), 2);
    QCOMPARE(values.data(values.index(0), valueRole).toString(), QStringLiteral("3"));
    QCOMPARE(values.data(values.index(1), valueRole).toString(), QStringLiteral("2"));
    QVERIFY(values.data(values.index(1), timeRole).toString().isEmpty());
    values.clear();
    QCOMPARE(values.rowCount(), 0);

    row.deviceTime = QTime(1, 2, 3, 4);
    for (int i = 0; i < 2001; ++i) {
        row.value = QString::number(i);
        history.store(row);
    }
    QCOMPARE(history.rowCount(), 2000);
    QCOMPARE(history.data(history.index(0), valueRole).toString(), QStringLiteral("2000"));
    QCOMPARE(history.data(history.index(1999), valueRole).toString(), QStringLiteral("1"));
    QCOMPARE(history.data(history.index(0), timeRole).toString(), QStringLiteral("01:02:03.004"));
}

#ifdef Q_OS_LINUX
void Iec103PageTest::readsSyntheticStationThroughSerial()
{
    const int peer = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
    QVERIFY(peer >= 0);
    const auto closePeer = qScopeGuard([peer] { close(peer); });
    QVERIFY(grantpt(peer) == 0 && unlockpt(peer) == 0);
    char serialPath[128]{};
    QCOMPARE(ptsname_r(peer, serialPath, sizeof(serialPath)), 0);

    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/Iec103/Iec103MasterPage.qml")));
    QQuickWindow window;
    window.resize(1400, 850);
    QScopedPointer<QObject> pageObject(component.create());
    auto *page = qobject_cast<QQuickItem *>(pageObject.data());
    QVERIFY2(page, qPrintable(component.errorString()));
    page->setParentItem(window.contentItem());
    page->setSize(QSizeF(window.width(), window.height()));
    window.show();
    auto *controller = page->findChild<Iec103MasterController *>();
    auto *interrogate = page->findChild<QQuickItem *>(QStringLiteral("btn_103_interrogate"));
    auto *tabs = page->findChild<QObject *>(QStringLiteral("tab_103_readings"));
    auto *readings = page->findChild<QObject *>(QStringLiteral("lsv_103_readings"));
    QVERIFY(controller && interrogate && tabs && readings);

    const auto send = [peer](const QByteArray &bytes) {
        return write(peer, bytes.constData(), size_t(bytes.size())) == bytes.size();
    };
    QByteArray received;
    const auto takeFrame = [&received, peer] {
        char chunk[256];
        const auto size = read(peer, chunk, sizeof(chunk));
        if (size > 0)
            received.append(chunk, size);
        if (received.size() < 5)
            return QByteArray{};
        const auto length = received.startsWith(char(0x10)) ? 5 : quint8(received.at(1)) + 6;
        if (received.size() < length)
            return QByteArray{};
        const auto frame = received.left(length);
        received.remove(0, length);
        return frame;
    };
    const auto awaitFrame = [&takeFrame] {
        QDeadlineTimer deadline(800);
        do {
            const auto frame = takeFrame();
            if (!frame.isEmpty())
                return frame;
            QTest::qWait(5);
        } while (!deadline.hasExpired());
        return QByteArray{};
    };
    // Synthetic secondary station; no field device or command writes are used.
    const auto reply = [&send](const QByteArray &asdu) {
        return send(PowerComm::Iec103::Iec103Ft12Parser::buildVariableFrame(0x08, 1, asdu));
    };

    QVERIFY(controller->connectSerial(QString::fromLocal8Bit(serialPath), 9600, 0, 1,
                                      QStringLiteral("1"), QStringLiteral("1")));
    QVERIFY(controller->serialOpen() && !controller->linkReady());
    QByteArray frame;
    QVERIFY(!(frame = awaitFrame()).isEmpty());
    QCOMPARE(frame, QByteArray::fromHex("1049014a16"));
    QCOMPARE(controller->diagnostics().value(QStringLiteral("serial")).toString(), QStringLiteral("succeeded"));
    QCOMPARE(controller->diagnostics().value(QStringLiteral("handshake")).toString(), QStringLiteral("pending"));
    // A received, addressed reply is distinct from noise and from no reply.
    QVERIFY(send(QByteArray::fromHex("100b010d16100b020d16")));
    QTRY_COMPARE(controller->diagnostics().value(QStringLiteral("checksumFailures")).toInt(), 1);
    QTRY_COMPARE(controller->diagnostics().value(QStringLiteral("addressMismatches")).toInt(), 1);
    QVERIFY(controller->diagnostics().value(QStringLiteral("lastAcceptedResponse")).toString().isEmpty());
    QVERIFY(send(QByteArray::fromHex("100b010c16")));
    QVERIFY(!(frame = awaitFrame()).isEmpty());
    QCOMPARE(frame, QByteArray::fromHex("1047014816"));
    QVERIFY(send(QByteArray::fromHex("e5")));
    QTRY_VERIFY_WITH_TIMEOUT(controller->linkReady(), 800);
    QCOMPARE(controller->diagnostics().value(QStringLiteral("handshake")).toString(), QStringLiteral("succeeded"));
    QVERIFY(!controller->diagnostics().value(QStringLiteral("lastAcceptedResponse")).toString().isEmpty());
    QVERIFY(interrogate->isEnabled());
    QVERIFY(QMetaObject::invokeMethod(interrogate, "clicked"));
    QVERIFY(controller->scanning());
    QVERIFY(!(frame = awaitFrame()).isEmpty());
    if (frame.startsWith(char(0x10))) {
        QVERIFY((quint8(frame.at(1)) & 0x0f) == 10 || (quint8(frame.at(1)) & 0x0f) == 11);
        QVERIFY(send(QByteArray::fromHex("1009010a16")));
        QVERIFY(!(frame = awaitFrame()).isEmpty());
    }
    QVERIFY(frame.startsWith(char(0x68)));
    QCOMPARE(frame.mid(6, 6), QByteArray::fromHex("07810901ff00"));
    const auto scan = frame.mid(12, 1);
    QCOMPARE(scan.size(), 1);
    QVERIFY(send(QByteArray::fromHex("e5")));

    QVERIFY(!(frame = awaitFrame()).isEmpty());
    QVERIFY(reply(QByteArray::fromHex("01810901a0100200000000") + scan));
    QTRY_COMPARE(readings->property("count").toInt(), 1);
    QCOMPARE(controller->events()->rowCount(), 0);
    QVERIFY(!(frame = awaitFrame()).isEmpty());
    QVERIFY(reply(QByteArray::fromHex("08810a01ff00") + scan));
    QTRY_VERIFY(!controller->scanning());
    QCOMPARE(controller->diagnostics().value(QStringLiteral("interrogation")).toString(), QStringLiteral("succeeded"));
    QCOMPARE(controller->diagnostics().value(QStringLiteral("polling")).toString(), QStringLiteral("succeeded"));
    QVERIFY(!controller->feedbackWarning());

    QVERIFY(!(frame = awaitFrame()).isEmpty());
    QVERIFY(reply(QByteArray::fromHex("09020201a020004003c0")));
    QVERIFY(QMetaObject::invokeMethod(tabs, "tabActivated", 1));
    QTRY_COMPARE(readings->property("count").toInt(), 2);
    QVERIFY(!(frame = awaitFrame()).isEmpty());
    QVERIFY(reply(QByteArray::fromHex("01810101a01002d204170c00")));
    QVERIFY(QMetaObject::invokeMethod(tabs, "tabActivated", 2));
    QTRY_COMPARE(readings->property("count").toInt(), 1);
    const auto *events = controller->events();
    const int timeRole = events->roleNames().key("deviceTimeText");
    QCOMPARE(events->data(events->index(0, 0), timeRole).toString(), QStringLiteral("12:23:01.234"));
    QTRY_VERIFY(controller->logController()->frameTotalCount() >= 10);
    controller->disconnectSerial();
    QVERIFY(!controller->serialOpen());
    QVERIFY(!interrogate->isEnabled());
}

void Iec103PageTest::distinguishesSilenceFromAddressMismatch()
{
    const int silentPeer = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
    QVERIFY(silentPeer >= 0);
    const auto closePeer = qScopeGuard([silentPeer] { close(silentPeer); });
    QVERIFY(grantpt(silentPeer) == 0 && unlockpt(silentPeer) == 0);
    char serialPath[128]{};
    QCOMPARE(ptsname_r(silentPeer, serialPath, sizeof(serialPath)), 0);

    Iec103MasterController controller;
    QVERIFY(controller.connectSerial(QString::fromLocal8Bit(serialPath), 9600, 0, 1,
                                     QStringLiteral("1"), QStringLiteral("1")));
    QTRY_VERIFY_WITH_TIMEOUT(!controller.serialOpen(), 3500);
    const auto timedOut = controller.diagnostics();
    QCOMPARE(timedOut.value(QStringLiteral("handshake")).toString(), QStringLiteral("failed"));
    QCOMPARE(timedOut.value(QStringLiteral("timeouts")).toInt(), 2);
    QCOMPARE(timedOut.value(QStringLiteral("retries")).toInt(), 1);
    QCOMPARE(timedOut.value(QStringLiteral("addressMismatches")).toInt(), 0);
    QCOMPARE(timedOut.value(QStringLiteral("checksumFailures")).toInt(), 0);
    QVERIFY(timedOut.value(QStringLiteral("lastAcceptedResponse")).toString().isEmpty());
    QVERIFY(!timedOut.value(QStringLiteral("lastIssue")).toString().isEmpty());

    QVERIFY(controller.connectSerial(QString::fromLocal8Bit(serialPath), 9600, 0, 1,
                                     QStringLiteral("1"), QStringLiteral("1")));
    QCOMPARE(controller.diagnostics().value(QStringLiteral("timeouts")).toInt(), 0);
    QCOMPARE(controller.diagnostics().value(QStringLiteral("retries")).toInt(), 0);
    QVERIFY(controller.diagnostics().value(QStringLiteral("lastAddressMismatch")).toString().isEmpty());
    QTest::qWait(60);
    const QByteArray reply = QByteArray::fromHex("100b071216");
    QCOMPARE(write(silentPeer, reply.constData(), size_t(reply.size())), qint64(reply.size()));
    QTRY_COMPARE(controller.diagnostics().value(QStringLiteral("addressMismatches")).toInt(), 1);
    const auto mismatch = controller.diagnostics().value(QStringLiteral("lastAddressMismatch")).toString();
    QVERIFY(!mismatch.isEmpty());
    QTRY_VERIFY_WITH_TIMEOUT(!controller.serialOpen(), 3500);
    QCOMPARE(controller.diagnostics().value(QStringLiteral("lastAddressMismatch")).toString(), mismatch);
    QCOMPARE(controller.diagnostics().value(QStringLiteral("addressMismatches")).toInt(), 1);
    QCOMPARE(controller.diagnostics().value(QStringLiteral("checksumFailures")).toInt(), 0);
}

void Iec103PageTest::stationAndMasterStayIndependentWithSeparatePages()
{
    const int masterPeer = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
    QVERIFY(masterPeer >= 0);
    const auto closeMaster = qScopeGuard([masterPeer] { close(masterPeer); });
    const int stationPeer = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
    QVERIFY(stationPeer >= 0);
    const auto closeStation = qScopeGuard([stationPeer] { close(stationPeer); });
    QVERIFY(grantpt(masterPeer) == 0 && unlockpt(masterPeer) == 0);
    QVERIFY(grantpt(stationPeer) == 0 && unlockpt(stationPeer) == 0);
    char masterPath[128]{}, stationPath[128]{};
    QCOMPARE(ptsname_r(masterPeer, masterPath, sizeof(masterPath)), 0);
    QCOMPARE(ptsname_r(stationPeer, stationPath, sizeof(stationPath)), 0);

    QQmlEngine engine;
    QQmlComponent masterComponent(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/Iec103/Iec103MasterPage.qml")));
    QQmlComponent stationComponent(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/Iec103/Iec103StationPage.qml")));
    QQuickWindow masterWindow;
    QQuickWindow stationWindow;
    masterWindow.resize(980, 650);
    stationWindow.resize(980, 650);
    QScopedPointer<QObject> masterOwner(masterComponent.create());
    QScopedPointer<QObject> stationOwner(stationComponent.create());
    auto *masterPage = qobject_cast<QQuickItem *>(masterOwner.data());
    auto *stationPage = qobject_cast<QQuickItem *>(stationOwner.data());
    QVERIFY2(masterPage, qPrintable(masterComponent.errorString()));
    QVERIFY2(stationPage, qPrintable(stationComponent.errorString()));
    masterPage->setParentItem(masterWindow.contentItem());
    masterPage->setSize(QSizeF(masterWindow.width(), masterWindow.height()));
    masterWindow.show();
    stationPage->setParentItem(stationWindow.contentItem());
    stationPage->setSize(QSizeF(stationWindow.width(), stationWindow.height()));
    stationWindow.show();

    const auto find = [masterPage, stationPage](const char *name) {
        if (auto *child = masterPage->findChild<QObject *>(QString::fromLatin1(name)))
            return child;
        return stationPage->findChild<QObject *>(QString::fromLatin1(name));
    };
    auto *master = masterPage->findChild<Iec103MasterController *>();
    auto *station = stationPage->findChild<Iec103StationController *>();
    auto *start = qobject_cast<QQuickItem *>(find("btn_103_station_start"));
    auto *edit = find("btn_103_station_edit_measurement");
    auto *apply = find("btn_103_station_apply_measurement");
    auto *measurementInput = find("le_103_station_measurement");
    auto *toggle = find("btn_103_station_toggle");
    auto *gi = find("btn_103_interrogate");
    QVERIFY(master && station && start && edit && apply && measurementInput && toggle && gi);
    QTRY_VERIFY(start->isVisible());
    QVERIFY(!start->isEnabled()); // Simulator never preselects a physical serial port.
    QVERIFY(!master->serialOpen() && !station->serialOpen());
    QVERIFY(QRectF(0, 0, 980, 650).contains(QRectF(start->mapToScene({}), start->size())));
    QVERIFY(QMetaObject::invokeMethod(edit, "clicked"));
    measurementInput->setProperty("text", QStringLiteral("1.01"));
    QVERIFY(QMetaObject::invokeMethod(apply, "clicked"));
    QVERIFY(station->feedbackWarning());
    measurementInput->setProperty("text", QStringLiteral("0.375"));
    QVERIFY(QMetaObject::invokeMethod(apply, "clicked"));
    QCOMPARE(station->measuredValue(), 0.375);
    QVERIFY(!station->feedbackWarning());

    QVERIFY(station->start(QString::fromLocal8Bit(stationPath), 9600, 0, 1,
                           QStringLiteral("1"), QStringLiteral("1")));
    QTest::qWait(80);
    QVERIFY(!station->linked()); // Opening the port does not make it an established link.
    char idleByte = 0;
    QVERIFY(read(stationPeer, &idleByte, 1) < 0);
    QCOMPARE(station->logController()->frameTotalCount(), 0);

    // Isolated null-modem bridge: both roles use QSerialPort, neither sees a field device.
    QTimer bridge;
    bool bridgeFailed = false;
    connect(&bridge, &QTimer::timeout, this, [&] {
        const auto transfer = [&bridgeFailed](int from, int to) {
            char bytes[512];
            const auto count = read(from, bytes, sizeof(bytes));
            if (count > 0 && write(to, bytes, size_t(count)) != count)
                bridgeFailed = true;
        };
        transfer(masterPeer, stationPeer);
        transfer(stationPeer, masterPeer);
    });
    bridge.start(5);
    QVERIFY(station->serialOpen());
    QVERIFY(master->connectSerial(QString::fromLocal8Bit(masterPath), 9600, 0, 1,
                                  QStringLiteral("1"), QStringLiteral("1")));
    QTRY_VERIFY(master->linkReady() && station->linked());
    QVERIFY(QMetaObject::invokeMethod(gi, "clicked"));
    QTRY_VERIFY(!master->scanning() && !master->feedback().isEmpty());
    QVERIFY(!master->feedbackWarning());
    QTRY_COMPARE(master->indications()->rowCount(), 1);
    QCOMPARE(master->events()->rowCount(), 0); // GI snapshot is not a new SOE.
    QTRY_COMPARE(master->measurements()->rowCount(), 1);
    const auto *measurements = master->measurements();
    const int measurementValue = measurements->roleNames().key("valueText");
    QTRY_COMPARE(measurements->data(measurements->index(0, 0), measurementValue).toDouble(), 0.375);

    QTemporaryDir fixtures;
    QVERIFY(fixtures.isValid());
    const auto csv = [&fixtures](const QString &name, const QByteArray &bytes) {
        QFile file(fixtures.filePath(name));
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size())
            return QUrl{};
        return QUrl::fromLocalFile(file.fileName());
    };
    const auto mapping = csv(QStringLiteral("points.csv"),
        "fun,inf,channel,name,scale,unit\n160,16,,Demo breaker,,\n160,32,1,Demo current,100,A\n");
    QVERIFY(!mapping.isEmpty());
    QVERIFY(master->loadMapping(mapping));
    QTRY_COMPARE(master->mappingCount(), 2);
    const int pointName = measurements->roleNames().key("pointName");
    const int engineeringValue = measurements->roleNames().key("engineeringValue");
    QCOMPARE(measurements->data(measurements->index(0, 0), pointName).toString(), QStringLiteral("Demo current"));
    QCOMPARE(measurements->data(measurements->index(0, 0), engineeringValue).toString(), QStringLiteral("37.5 A"));
    const auto invalid = csv(QStringLiteral("bad.csv"), "fun,inf,channel,name,scale,unit\n160,32,1,Bad,nan,A\n");
    QVERIFY(!invalid.isEmpty() && master->loadMapping(invalid));
    QTRY_VERIFY(!master->mappingLoading() && master->feedbackWarning());
    QCOMPARE(master->mappingName(), QStringLiteral("points.csv"));
    QCOMPARE(master->mappingCount(), 2);

    QVERIFY(master->serialOpen() && station->serialOpen());
    QVERIFY(QMetaObject::invokeMethod(edit, "clicked"));
    measurementInput->setProperty("text", QStringLiteral("-0.25"));
    QVERIFY(QMetaObject::invokeMethod(apply, "clicked"));
    QTRY_COMPARE(measurements->data(measurements->index(0, 0), measurementValue).toDouble(), -0.25);
    QVERIFY(QMetaObject::invokeMethod(toggle, "clicked"));
    QTRY_COMPARE(master->events()->rowCount(), 1);
    QTRY_COMPARE(station->pendingEvents(), 0);
    const auto *events = master->events();
    const int timeRole = events->roleNames().key("deviceTimeText");
    const auto eventIndex = events->index(0, 0);
    QVERIFY(!events->data(eventIndex, timeRole).toString().isEmpty());
    QCOMPARE(events->data(eventIndex, events->roleNames().key("pointName")).toString(), QStringLiteral("Demo breaker"));
    const QString reference = events->data(eventIndex, events->roleNames().key("frameReference")).toString();
    QVERIFY(!reference.isEmpty());
    QTRY_VERIFY(master->logController()->frameTotalCount() > 0);
    QTRY_VERIFY(station->logController()->frameTotalCount() > 0);
    QVERIFY(!bridgeFailed);
    auto *readingTabs = find("tab_103_readings");
    QVERIFY(readingTabs && QMetaObject::invokeMethod(readingTabs, "tabActivated", 2));
    const auto visibleFrameButton = [](auto &&self, QQuickItem *item) -> QQuickItem * {
        if (!item || !item->isVisible())
            return nullptr;
        if (item->objectName() == QStringLiteral("btn_103_event_frame") && item->isEnabled())
            return item;
        for (auto *child : item->childItems()) {
            if (auto *button = self(self, child))
                return button;
        }
        return nullptr;
    };
    QQuickItem *frameButton = nullptr;
    QTRY_VERIFY((frameButton = visibleFrameButton(visibleFrameButton, masterPage)) != nullptr);
    QVERIFY(QMetaObject::invokeMethod(frameButton, "clicked"));
    QCOMPARE(master->logController()->selectedFrameCorrelationId(), reference);
    QCOMPARE(master->logController()->selectedFrameParseState(), QStringLiteral("parsed"));
    QCOMPARE(master->logController()->selectedFrameData().value(QStringLiteral("function")).toString(), QStringLiteral("TI 1"));
    QVERIFY(master->logController()->selectedFrameHex().startsWith(QStringLiteral("68")));
    QFile handbook(QStringLiteral(":/qt/qml/PowerComm/Iec103/docs/iec103master.md"));
    QVERIFY(handbook.open(QIODevice::ReadOnly));
    const QByteArray markdown = handbook.readAll();
    const int exampleStart = markdown.indexOf("```csv\n") + 7;
    QVERIFY(exampleStart >= 7);
    const int exampleEnd = markdown.indexOf("```", exampleStart);
    QVERIFY(exampleEnd > exampleStart);
    const auto manualExample = csv(QStringLiteral("manual.csv"),
                                   markdown.mid(exampleStart, exampleEnd - exampleStart));
    QVERIFY(!manualExample.isEmpty() && master->loadMapping(manualExample));
    QTRY_COMPARE(master->mappingName(), QStringLiteral("manual.csv"));
    QVERIFY(station->editMeasurement(QStringLiteral("0.25")));
    QTRY_COMPARE(measurements->data(measurements->index(0, 0), engineeringValue).toString(),
                 QStringLiteral("25 A"));

    const QString guideEvidence = qEnvironmentVariable("POWERCOMM103_GUIDE_EVIDENCE");
    if (!guideEvidence.isEmpty()) {
        // Opt-in documentation capture, from the same virtual-wire session as the assertions.
        QTest::qWait(150);
        const QImage capture = masterWindow.grabWindow();
        QVERIFY(!capture.isNull());
        QVERIFY(capture.save(guideEvidence));
    }

    QVERIFY(QMetaObject::invokeMethod(masterPage, "requestClose"));
    QVERIFY(!master->serialOpen() && station->serialOpen());
    QVERIFY(QMetaObject::invokeMethod(stationPage, "requestClose"));
    QVERIFY(!station->serialOpen());
}

#endif

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    Iec103PageTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstiec103page.moc"
