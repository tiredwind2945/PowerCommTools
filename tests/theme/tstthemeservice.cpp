#include "settingsservice.h"
#include "themeservice.h"

#include <QCoreApplication>
#include <QDir>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

class ThemeServiceTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void defaultsToLightWithoutSavedMode();
    void persistsAcceptedMode();
    void rejectsInvalidModeWithoutChangingState();
    void ignoresSettingSameMode();
    void restoresSavedMode();
    void fallsBackWhenSavedModeIsInvalid();
    void treatsModeNamesCaseSensitively();
    void followsWorkbenchWithoutOverwritingStandaloneSettings();

private:
    QTemporaryDir m_settingsDirectory;
    QString m_writablePath;
};

void ThemeServiceTest::initTestCase()
{
    QVERIFY(m_settingsDirectory.isValid());
    m_writablePath = m_settingsDirectory.filePath(QStringLiteral("writable"));
    QVERIFY(QDir().mkpath(m_writablePath));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_writablePath);
}

void ThemeServiceTest::init()
{
    QSettings settings;
    settings.clear();
    settings.sync();
    QCOMPARE(settings.status(), QSettings::NoError);
}

void ThemeServiceTest::defaultsToLightWithoutSavedMode()
{
    ThemeService service;
    QCOMPARE(service.mode(), QStringLiteral("light"));
}

void ThemeServiceTest::persistsAcceptedMode()
{
    ThemeService service;
    QSignalSpy spy(&service, &ThemeService::modeChanged);

    QVERIFY(service.setMode(QStringLiteral("dark")));
    QCOMPARE(service.mode(), QStringLiteral("dark"));
    QCOMPARE(spy.count(), 1);

    ThemeService restored;
    QCOMPARE(restored.mode(), QStringLiteral("dark"));
}

void ThemeServiceTest::rejectsInvalidModeWithoutChangingState()
{
    ThemeService service;
    QSignalSpy spy(&service, &ThemeService::modeChanged);

    QVERIFY(!service.setMode(QString()));
    QVERIFY(!service.setMode(QStringLiteral("neon")));
    QCOMPARE(service.mode(), QStringLiteral("light"));
    QCOMPARE(spy.count(), 0);

    ThemeService restored;
    QCOMPARE(restored.mode(), QStringLiteral("light"));
}

void ThemeServiceTest::ignoresSettingSameMode()
{
    ThemeService service;
    QSignalSpy spy(&service, &ThemeService::modeChanged);

    QVERIFY(service.setMode(QStringLiteral("light")));
    QCOMPARE(spy.count(), 0);
    QCOMPARE(service.mode(), QStringLiteral("light"));
}

void ThemeServiceTest::restoresSavedMode()
{
    QVERIFY(SettingsService::writeGroup(
        QStringLiteral("interface"),
        {{QStringLiteral("themeMode"), QStringLiteral("standard")}}));

    ThemeService service;
    QCOMPARE(service.mode(), QStringLiteral("standard"));
}

void ThemeServiceTest::fallsBackWhenSavedModeIsInvalid()
{
    QVERIFY(SettingsService::writeGroup(
        QStringLiteral("interface"),
        {{QStringLiteral("themeMode"), QStringLiteral("unknown")}}));

    ThemeService service;
    QCOMPARE(service.mode(), QStringLiteral("light"));
}

void ThemeServiceTest::treatsModeNamesCaseSensitively()
{
    QVERIFY(ThemeService::isValidMode(QStringLiteral("dark")));
    QVERIFY(ThemeService::isValidMode(QStringLiteral("standard")));
    QVERIFY(ThemeService::isValidMode(QStringLiteral("light")));
    QVERIFY(!ThemeService::isValidMode(QStringLiteral("Dark")));
    QVERIFY(!ThemeService::isValidMode(QString()));
}

void ThemeServiceTest::followsWorkbenchWithoutOverwritingStandaloneSettings()
{
    ThemeService service;
    QVERIFY(service.setMode(QStringLiteral("standard")));
    QSignalSpy changes(&service, &ThemeService::modeChanged);
    QSignalSpy management(&service, &ThemeService::workbenchManagedChanged);

    QVERIFY(!service.workbenchManaged());
    QVERIFY(!service.applyWorkbenchMode(QStringLiteral("invalid")));
    QVERIFY(!service.workbenchManaged());
    QVERIFY(service.applyWorkbenchMode(QStringLiteral("dark")));
    QVERIFY(service.workbenchManaged());
    QCOMPARE(management.count(), 1);
    QCOMPARE(service.mode(), QStringLiteral("dark"));
    QVERIFY(!service.setMode(QStringLiteral("standard")));
    QVERIFY(service.applyWorkbenchMode(QStringLiteral("dark")));
    QCOMPARE(changes.count(), 1);
    QVERIFY(service.applyWorkbenchMode(QStringLiteral("light")));
    QCOMPARE(changes.count(), 2);
    QCOMPARE(service.mode(), QStringLiteral("light"));

    ThemeService standalone;
    QCOMPARE(standalone.mode(), QStringLiteral("standard"));
    QVERIFY(!standalone.workbenchManaged());
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTests"));
    QCoreApplication::setApplicationName(QStringLiteral("ThemeService"));
    ThemeServiceTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstthemeservice.moc"
