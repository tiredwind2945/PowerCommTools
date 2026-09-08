#include <QtTest>

#include <QFile>
#include <QGuiApplication>
#include <QJSValue>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QQuickItem>
#include <QQuickWindow>
#include <QImage>
#include <QFontDatabase>
#include <QStandardPaths>
#include "iec104servercontroller.h"
#include "iec104clientcontroller.h"
#include "iec61850servercontroller.h"
#include "languageservice.h"
#include "settingsservice.h"
#include <QSettings>
#include <QTemporaryDir>
#include <QTcpServer>

class ApplicationNavigationTest : public QObject
{
    Q_OBJECT

private slots:
    void assemblesPagesAndRoutesHomeLinks();
    void homeLayoutAndToolEntries();
    void iec61850WorkspaceLayout();
    void languageSwitchPreservesConnectedWorkspace();
};

namespace {

QByteArray iec61850WorkspaceScd()
{
    QByteArray objects;
    for (int index = 1; index <= 12; ++index) {
        objects += QByteArray("<DO name=\"Ind") + QByteArray::number(index)
            + "\" type=\"SPS-T\" desc=\"开关位置 " + QByteArray::number(index) + "\"/>";
    }
    for (int index = 1; index <= 8; ++index) {
        objects += QByteArray("<DO name=\"AnIn") + QByteArray::number(index)
            + "\" type=\"MV-T\" desc=\"测量值 " + QByteArray::number(index) + "\"/>";
    }
    objects += R"(<DO name="SPCSO1" type="SPC-T" desc="断路器分合闸"/>
<DO name="SPCSO2" type="SPC-T" desc="隔离开关分合闸"/>
<DO name="AnOut1" type="APC-T" desc="有功功率设定"/>
<DO name="AnOut2" type="APC-T" desc="无功功率设定"/>)";

    return QByteArray(R"(<SCL xmlns="http://www.iec.ch/61850/2003/SCL" version="2007">
<Header id="workspace-preview"/>
<IED name="PL2201" manufacturer="PowerComm" desc="220 kV 线路保护测控装置">
  <AccessPoint name="S1"><Server><LDevice inst="LD0">
    <LN lnClass="GGIO" inst="1" lnType="GGIO-T"/>
  </LDevice></Server></AccessPoint>
</IED>
<IED name="PT2201" manufacturer="PowerComm" desc="220 kV 母线保护装置">
  <AccessPoint name="S1"><Server><LDevice inst="LD0">
    <LN lnClass="GGIO" inst="1" lnType="GGIO-T"/>
  </LDevice></Server></AccessPoint>
</IED>
<IED name="BCU2201" manufacturer="PowerComm" desc="220 kV 间隔测控装置">
  <AccessPoint name="S1"><Server><LDevice inst="LD0">
    <LN lnClass="GGIO" inst="1" lnType="GGIO-T"/>
  </LDevice></Server></AccessPoint>
</IED>
<DataTypeTemplates>
  <LNodeType id="GGIO-T" lnClass="GGIO">)" + objects + R"(</LNodeType>
  <DOType id="SPS-T" cdc="SPS"><DA name="stVal" bType="BOOLEAN" fc="ST"/></DOType>
  <DOType id="MV-T" cdc="MV"><DA name="mag" bType="Struct" type="AnalogueValue" fc="MX"/></DOType>
  <DOType id="SPC-T" cdc="SPC"><DA name="Oper" bType="Struct" type="BoolOperate" fc="CO"/></DOType>
  <DOType id="APC-T" cdc="APC"><DA name="Oper" bType="Struct" type="FloatOperate" fc="CO"/></DOType>
  <DAType id="AnalogueValue"><BDA name="f" bType="FLOAT32"/></DAType>
  <DAType id="BoolOperate"><BDA name="ctlVal" bType="BOOLEAN"/></DAType>
  <DAType id="FloatOperate"><BDA name="ctlVal" bType="FLOAT32"/></DAType>
</DataTypeTemplates>
</SCL>)");
}

} // namespace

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

void ApplicationNavigationTest::homeLayoutAndToolEntries()
{
    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerCommTools/qml/pages/HomePage.qml")));
    QScopedPointer<QObject> home(component.create());
    QVERIFY2(home, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(home.get());
    QVERIFY(item);
    QQuickWindow window;
    item->setParentItem(window.contentItem());
    QSignalSpy routes(home.get(), SIGNAL(openPage(QString)));
    for (const QSize size : {QSize(1260, 850), QSize(760, 680), QSize(480, 680)}) {
        window.resize(size);
        item->setSize(size);
        window.show();
        QTest::qWait(150);
        int count = 0;
        QList<QQuickItem *> pending = item->childItems();
        while (!pending.isEmpty()) {
            QQuickItem *child = pending.takeLast();
            pending.append(child->childItems());
            if (!child->property("targetPage").isValid())
                continue;
            auto *card = qobject_cast<QQuickItem *>(child);
            QVERIFY(card);
            QVERIFY(card->width() > 250);
            const QPointF origin = card->mapToItem(item, QPointF());
            QVERIFY(origin.x() >= 0);
            QVERIFY(origin.x() + card->width() <= size.width());
            QVERIFY(QMetaObject::invokeMethod(card, "activated"));
            QCOMPARE(routes.takeFirst().at(0).toString(), child->property("targetPage").toString());
            ++count;
        }
        QCOMPARE(count, 6);
        const QImage capture = window.grabWindow();
        QVERIFY(!capture.isNull());
        QVERIFY(capture.save(QStringLiteral("home-%1.png").arg(size.width())));
    }
}

void ApplicationNavigationTest::iec61850WorkspaceLayout()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString modelPath = directory.filePath(QStringLiteral("substation.scd"));
    QFile modelFile(modelPath);
    QVERIFY(modelFile.open(QIODevice::WriteOnly));
    const QByteArray modelContents = iec61850WorkspaceScd();
    QCOMPARE(modelFile.write(modelContents), modelContents.size());
    modelFile.close();

    QQmlEngine engine;
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerCommTools/qml/pages/Iec61850Page.qml")));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(page.get());
    QVERIFY(item);
    auto *controller = page->findChild<Iec61850ServerController *>();
    QVERIFY(controller);

    QQuickWindow window;
    const QSize workspaceSize(1360, 930);
    window.resize(workspaceSize);
    item->setParentItem(window.contentItem());
    item->setSize(workspaceSize);
    window.show();
    controller->openModel(QUrl::fromLocalFile(modelPath));
    QTRY_VERIFY_WITH_TIMEOUT(!controller->loading(), 5000);
    QVERIFY2(controller->hasModel(), qPrintable(controller->errorText()));
    QCOMPARE(controller->iedCount(), 3);
    QCOMPARE(controller->categoryCount(0), 12);
    QCOMPARE(controller->categoryCount(1), 8);
    QCOMPARE(controller->categoryCount(2), 2);
    QCOMPARE(controller->categoryCount(3), 2);
    QTest::qWait(200);

    const QImage capture = window.grabWindow();
    QVERIFY(!capture.isNull());
    QVERIFY(capture.save(QStringLiteral("iec61850-workspace.png")));

    controller->setCategory(2);
    QTRY_COMPARE(controller->visiblePointCount(), 2);
    QTest::qWait(100);
    QVERIFY(window.grabWindow().save(QStringLiteral("iec61850-control-workspace.png")));

    controller->setCategory(3);
    QTRY_COMPARE(controller->visiblePointCount(), 2);
    QTest::qWait(100);
    QVERIFY(window.grabWindow().save(QStringLiteral("iec61850-adjust-workspace.png")));
}

void ApplicationNavigationTest::languageSwitchPreservesConnectedWorkspace()
{
    QQmlEngine engine;
    auto *language = engine.singletonInstance<LanguageService *>("PowerCommTools", "LanguageService");
    QVERIFY(language);
    QVERIFY(language->setLanguage("en"));
    QQmlComponent component(&engine, QUrl("qrc:/qt/qml/PowerCommTools/qml/AppPages.qml"));
    QScopedPointer<QObject> pages(component.create());
    QVERIFY2(pages, qPrintable(component.errorString()));
    const auto workspace = [&]() -> QObject * {
        QVariant index;
        if (!QMetaObject::invokeMethod(pages.get(), "indexOfPage", Q_RETURN_ARG(QVariant, index),
                                      Q_ARG(QVariant, QString("iec104")))) return nullptr;
        QVariant result;
        if (!QMetaObject::invokeMethod(pages.get(), "pageAt", Q_RETURN_ARG(QVariant, result),
                                      Q_ARG(QVariant, index))) return nullptr;
        return result.canConvert<QObject *>() ? result.value<QObject *>() : result.value<QJSValue>().toQObject();
    };
    QTRY_VERIFY(workspace());
    QObject *iec104 = workspace();
    auto *server = iec104->findChild<Iec104ServerController *>();
    auto *client = iec104->findChild<Iec104ClientController *>();
    QVERIFY(server);
    QVERIFY(client);
    auto *filter = iec104->findChild<QObject *>("cmb_104_data_type");
    auto *connectButton = iec104->findChild<QObject *>("btn_104_connect");
    QVERIFY(filter);
    QVERIFY(connectButton);
    QTcpServer probe;
    QVERIFY(probe.listen(QHostAddress::LocalHost));
    const auto port = probe.serverPort();
    probe.close();
    QVERIFY(server->savePoint(-1, "1001", 1, "breaker", "1", "", 0));
    server->selectPoint(1001, true);
    QVERIFY(server->start("127.0.0.1", QString::number(port), "1", "2"));
    QTRY_VERIFY(server->running());
    QVERIFY(client->connectToServer("127.0.0.1", port, "", 1));
    QTRY_VERIFY(client->connected());
    QTRY_COMPARE(server->activeClientCount(), 1);
    QTRY_COMPARE(client->totalDataCount(), 1);
    QVERIFY(filter->setProperty("currentIndex", 1));
    QCOMPARE(client->typeFilter(), "yx");
    auto *data = client->realTimeDataModel();
    const int typeRole = data->roleNames().key("typeName");
    const int valueRole = data->roleNames().key("pointValue");
    const QString value = data->data(data->index(0, 0), valueRole).toString();
    QSignalSpy rowsChanged(data, &QAbstractItemModel::dataChanged);
    QSignalSpy rowsReset(data, &QAbstractItemModel::modelReset);
    for (int repeat = 0; repeat < 3; ++repeat) {
        QVERIFY(language->setLanguage("zh-CN"));
        QTRY_COMPARE(connectButton->property("text").toString(), QStringLiteral("断开连接"));
        QCOMPARE(client->stateText(), QStringLiteral("已连接"));
        QCOMPARE(server->stateText(), QStringLiteral("监听中"));
        QCOMPARE(data->data(data->index(0, 0), typeRole).toString(), QStringLiteral("遥信"));
        QVERIFY(language->setLanguage("en"));
        QTRY_COMPARE(connectButton->property("text").toString(), "Disconnect");
        QCOMPARE(client->stateText(), "Connected");
        QCOMPARE(server->stateText(), "Listening");
        QCOMPARE(data->data(data->index(0, 0), typeRole).toString(), "Indications");
        QCOMPARE(filter->property("displayText").toString(), "Indications");
        QCOMPARE(filter->property("currentIndex").toInt(), 1);
        QCOMPARE(client->typeFilter(), "yx");
        QCOMPARE(workspace(), iec104);
        QCOMPARE(iec104->findChild<Iec104ClientController *>(), client);
        QCOMPARE(iec104->findChild<Iec104ServerController *>(), server);
        QCOMPARE(client->realTimeDataModel(), data);
        QCOMPARE(data->data(data->index(0, 0), valueRole).toString(), value);
        QCOMPARE(server->selectedCount(), 1);
        QCOMPARE(server->pointCount(), 1);
        QCOMPARE(server->activeClientCount(), 1);
        QVERIFY(client->connected());
    }
    QVERIFY(!rowsChanged.isEmpty());
    QVERIFY(rowsReset.isEmpty());
    client->disconnectFromServer();
    server->stop();
    QTRY_VERIFY(!server->running() && !server->busy());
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
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTests"));
    QCoreApplication::setApplicationName(QStringLiteral("ApplicationNavigation"));
    QTemporaryDir settings;
    if (!settings.isValid()) return 1;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
    SettingsService::writeGroup("interface", {{"language", "zh-CN"}});
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    ApplicationNavigationTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstapplicationnavigation.moc"
