#include "languageservice.h"
#include "settingsservice.h"

#include <QtTest>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QSettings>
#include <QTemporaryDir>
#include <QFile>
#include <QRegularExpression>
#include <QXmlStreamReader>

class LanguageServiceTest : public QObject
{
    Q_OBJECT
private slots:
    void init() { QSettings().clear(); }
    void resolvesSystemLanguages_data();
    void resolvesSystemLanguages();
    void persistsAndRejectsInvalidSelection();
    void settingsPageRetranslatesInPlace();
    void catalogsPreservePlaceholders();
    void catalogsAreComplete();
    void iec104UiCatalogsResolveAtRuntime();
};

void LanguageServiceTest::resolvesSystemLanguages_data()
{
    QTest::addColumn<QString>("selection");
    QTest::addColumn<QStringList>("languages");
    QTest::addColumn<QString>("expected");
    QTest::newRow("explicit-en") << "en" << QStringList{"zh-CN"} << "en";
    QTest::newRow("explicit-zh") << "zh-CN" << QStringList{"en-US"} << "zh-CN";
    QTest::newRow("simplified") << "system" << QStringList{"zh-Hans-CN"} << "zh-CN";
    QTest::newRow("singapore") << "system" << QStringList{"zh-SG"} << "zh-CN";
    QTest::newRow("traditional") << "system" << QStringList{"zh-Hant-TW"} << "en";
    QTest::newRow("secondary") << "system" << QStringList{"fr-FR", "zh-CN"} << "zh-CN";
    QTest::newRow("priority") << "system" << QStringList{"en-GB", "zh-CN"} << "en";
    QTest::newRow("unsupported") << "system" << QStringList{"de-DE"} << "en";
    QTest::newRow("empty") << "system" << QStringList{} << "en";
    QTest::newRow("malformed") << "system" << QStringList{"not-a-locale"} << "en";
}

void LanguageServiceTest::resolvesSystemLanguages()
{
    QFETCH(QString, selection);
    QFETCH(QStringList, languages);
    QFETCH(QString, expected);
    QCOMPARE(LanguageService::resolveLanguage(selection, languages), expected);
}

void LanguageServiceTest::persistsAndRejectsInvalidSelection()
{
    SettingsService::writeGroup("interface", {{"language", "invalid"}, {"unrelated", 42}});
    const QLocale originalLocale;
    {
        LanguageService service;
        QCOMPARE(service.language(), "system");
        QVERIFY(!service.effectiveLanguage().isEmpty());
        QVERIFY(service.setLanguage("en"));
        QCOMPARE(QCoreApplication::translate("Iec104Page", "连接"), "Connect");
        QSignalSpy changed(&service, &LanguageService::languageChanged);
        QVERIFY(service.setLanguage("en"));
        QCOMPARE(changed.count(), 0);
        for (const QString &invalid : {QString(), QString("fr"), QString("../../bad"), QString("EN")})
            QVERIFY(!service.setLanguage(invalid));
        QCOMPARE(service.language(), "en");
        QCOMPARE(changed.count(), 0);
        QCOMPARE(SettingsService::readGroup("interface").value("language").toString(), "en");
        QVERIFY(service.setLanguage("zh-CN"));
        QCOMPARE(service.effectiveLanguage(), "zh-CN");
        QCOMPARE(QCoreApplication::translate("SettingsPage", "Settings"), QStringLiteral("设置"));
        QCOMPARE(changed.count(), 1);
        QCOMPARE(QLocale().name(), originalLocale.name());
    }
    LanguageService restored;
    QCOMPARE(restored.language(), "zh-CN");
    QCOMPARE(SettingsService::readGroup("interface").value("unrelated").toInt(), 42);
    QVERIFY(restored.setLanguage("system"));
    QCOMPARE(SettingsService::readGroup("interface").value("language").toString(), "system");
}

void LanguageServiceTest::settingsPageRetranslatesInPlace()
{
    SettingsService::writeGroup("interface", {{"language", "en"}});
    QQmlEngine engine;
    auto *service = engine.singletonInstance<LanguageService *>("PowerComm.Services", "LanguageService");
    QVERIFY(service);
    QQmlComponent component(&engine, QUrl("qrc:/qt/qml/PowerComm/Services/SettingsPage.qml"));
    QScopedPointer<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    QObject *combo = page->findChild<QObject *>("cmb_settings_language");
    QObject *openLogs = page->findChild<QObject *>("btn_settings_openlogs");
    QObject *exportDiagnostics = page->findChild<QObject *>("btn_settings_exportdiagnostics");
    QVERIFY(combo);
    QVERIFY(openLogs);
    QVERIFY(exportDiagnostics);
    QCOMPARE(page->property("title").toString(), "Settings");
    QCOMPARE(combo->property("currentIndex").toInt(), 2);
    QCOMPARE(openLogs->property("text").toString(), "Open log directory");
    QCOMPARE(exportDiagnostics->property("text").toString(), "Export diagnostic bundle");
    for (int repeat = 0; repeat < 3; ++repeat) {
        combo->setProperty("currentIndex", 1);
        QVERIFY(QMetaObject::invokeMethod(combo, "activated", Q_ARG(int, 1)));
        QTRY_COMPARE(page->property("title").toString(), QStringLiteral("设置"));
        QTRY_COMPARE(openLogs->property("text").toString(), QStringLiteral("打开日志目录"));
        QCOMPARE(exportDiagnostics->property("text").toString(), QStringLiteral("导出诊断包"));
        QCOMPARE(service->language(), "zh-CN");
        QVERIFY(service->setLanguage("en"));
        QTRY_COMPARE(page->property("title").toString(), "Settings");
        QCOMPARE(combo->property("currentIndex").toInt(), 2);
        QCOMPARE(page->findChild<QObject *>("cmb_settings_language"), combo);
    }
}

void LanguageServiceTest::catalogsPreservePlaceholders()
{
    LanguageService service;
    QVERIFY(service.setLanguage("en"));
    const QString source = QStringLiteral("接收：%1    发送：%2    速率：%3");
    QCOMPARE(QCoreApplication::translate("Iec104Page", source.toUtf8()).arg(2).arg(3).arg("4 bit/s"),
             "RX: 2    TX: 3    Rate: 4 bit/s");
    QCOMPARE(QCoreApplication::translate("NetworkDiagnosticsPage", "网络检测设置"),
             "Network test settings");
    QCOMPARE(QCoreApplication::translate("FileAnalysisPage", "文件解析"),
             "File analysis");
    QCOMPARE(QCoreApplication::translate("Iec61850ClientPage", "遥信"),
             "Indications");
    QCOMPARE(QCoreApplication::translate("SettingsPage", "Missing English source"), "Missing English source");
}

void LanguageServiceTest::catalogsAreComplete()
{
    const auto placeholders = [](const QString &text) {
        QStringList result;
        auto matches = QRegularExpression(QStringLiteral("%L?(?:[1-9][0-9]?|n)")).globalMatch(text);
        while (matches.hasNext()) result.append(matches.next().captured());
        result.sort();
        return result;
    };
    for (const QString &catalog : {QString("powercommtoolsen"), QString("powercommtoolszhcn")}) {
        QFile file(":/testtranslations/" + catalog + ".ts");
        QVERIFY(file.open(QIODevice::ReadOnly));
        QXmlStreamReader xml(&file);
        QString source;
        int count = 0;
        while (!xml.atEnd()) {
            xml.readNext();
            if (!xml.isStartElement()) continue;
            if (xml.name() == QStringLiteral("source")) source = xml.readElementText();
            if (xml.name() == QStringLiteral("translation")) {
                QVERIFY2(xml.attributes().value("type").isEmpty(), qPrintable(source));
                const auto translated = xml.readElementText();
                QVERIFY2(!translated.isEmpty(), qPrintable(source));
                QCOMPARE(placeholders(translated), placeholders(source));
                if (catalog == QStringLiteral("powercommtoolsen")
                    && source.contains(QRegularExpression(QStringLiteral("[\\x{3400}-\\x{9fff}]")))) {
                    QVERIFY2(!translated.contains(
                                 QRegularExpression(QStringLiteral("[\\x{3400}-\\x{9fff}]"))),
                             qPrintable(source));
                }
                ++count;
            }
        }
        QVERIFY2(!xml.hasError(), qPrintable(xml.errorString()));
        QVERIFY(count > 0);
    }
}

namespace {
// 104 工作区实际会显示的翻译上下文：
//  - 模块自身的 Iec104* 上下文；
//  - powercomm104 独立程序入口 Main.qml（三个独立程序共用该上下文）；
//  - 页面内嵌的共享组件：通信日志面板/控制器/导出器、应用窗壳与启动模式选择。
bool isIec104UiContext(const QString &context)
{
    return context.startsWith(QStringLiteral("Iec104"))
        || context == QStringLiteral("Main")
        || context == QStringLiteral("CommunicationLogPanel")
        || context == QStringLiteral("CommunicationLogController")
        || context == QStringLiteral("CommunicationLogExporter")
        || context == QStringLiteral("ProtocolApplicationWindow")
        || context == QStringLiteral("ThemeModeList")
        || context == QStringLiteral("StartupModeSelector");
}

/// 读取目录中的 {上下文, 源文本, 译文} 条目。
QVector<QStringList> readCatalogEntries(const QString &catalog)
{
    QVector<QStringList> entries;
    QFile file(QStringLiteral(":/testtranslations/%1.ts").arg(catalog));
    if (!file.open(QIODevice::ReadOnly))
        return entries;
    QXmlStreamReader xml(&file);
    QString context;
    QString source;
    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement())
            continue;
        if (xml.name() == QStringLiteral("name"))
            context = xml.readElementText();
        else if (xml.name() == QStringLiteral("source"))
            source = xml.readElementText();
        else if (xml.name() == QStringLiteral("translation")) {
            const QString translation = xml.readElementText();
            if (isIec104UiContext(context) && !source.isEmpty())
                entries.append({context, source, translation});
        }
    }
    return entries;
}
} // namespace

void LanguageServiceTest::iec104UiCatalogsResolveAtRuntime()
{
    // 目录里有译文不等于运行时能命中：逐条用与 qsTr()/tr() 相同的 (上下文, 源文本)
    // 查询，确认取到的是目录中的译文，而不是静默回退到中文源文本。
    const auto verifyCatalog = [](const QString &catalog, const QString &language) {
        const auto entries = readCatalogEntries(catalog);
        QVERIFY(entries.size() > 300);
        LanguageService service;
        QVERIFY(service.setLanguage(language));
        for (const QStringList &entry : entries) {
            const QString context = entry.at(0);
            const QString source = entry.at(1);
            const QString expected = entry.at(2);
            const QString actual = QCoreApplication::translate(
                context.toUtf8().constData(), source.toUtf8().constData());
            QVERIFY2(actual == expected,
                     qPrintable(QStringLiteral("%1 :: %2 => %3（目录 %4）")
                                    .arg(context, source, actual, expected)));
        }
    };
    verifyCatalog(QStringLiteral("powercommtoolsen"), QStringLiteral("en"));
    verifyCatalog(QStringLiteral("powercommtoolszhcn"), QStringLiteral("zh-CN"));
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName("PowerCommToolsTests");
    QCoreApplication::setApplicationName("LanguageService");
    QTemporaryDir settings;
    if (!settings.isValid()) return 1;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
    QQuickStyle::setStyle("Basic");
    LanguageServiceTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstlanguageservice.moc"
