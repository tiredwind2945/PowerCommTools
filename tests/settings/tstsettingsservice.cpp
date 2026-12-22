#include "settingsservice.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

class SettingsServiceTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void persistsAndMergesValues();
    void removesOnlyRequestedGroup();
    void migratesLegacyGroupAndAddsSchemaVersion();
    void rejectsInvalidGroupsAndVersions();
    void reportsBackendWriteFailure();

private:
    QTemporaryDir m_settingsDirectory;
    QString m_writablePath;
};

void SettingsServiceTest::initTestCase()
{
    QVERIFY(m_settingsDirectory.isValid());
    m_writablePath = m_settingsDirectory.filePath(QStringLiteral("writable"));
    QVERIFY(QDir().mkpath(m_writablePath));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_writablePath);
}

void SettingsServiceTest::init()
{
    QSettings settings;
    settings.clear();
    settings.sync();
    QCOMPARE(settings.status(), QSettings::NoError);
}

void SettingsServiceTest::persistsAndMergesValues()
{
    QVERIFY(SettingsService::writeGroup(
        QStringLiteral("interface"),
        {{QStringLiteral("language"), QStringLiteral("zh-CN")},
         {QStringLiteral("theme"), QStringLiteral("dark")}}));
    QVERIFY(SettingsService::writeGroup(
        QStringLiteral("interface"),
        {{QStringLiteral("language"), QStringLiteral("en")}}));

    const QVariantMap saved = SettingsService::readGroup(QStringLiteral("interface"));
    QCOMPARE(saved.value(QStringLiteral("language")).toString(), QStringLiteral("en"));
    QCOMPARE(saved.value(QStringLiteral("theme")).toString(), QStringLiteral("dark"));
}

void SettingsServiceTest::removesOnlyRequestedGroup()
{
    const QVariantMap values{{QStringLiteral("port"), 2404}};
    QVERIFY(SettingsService::writeGroup("servers/a", values));
    QVERIFY(SettingsService::writeGroup("servers/a/simulation", values));
    QVERIFY(SettingsService::writeGroup("servers/ab", values));
    QVERIFY(!SettingsService::removeGroup(""));
    QVERIFY(!SettingsService::removeGroup("/"));
    QVERIFY(SettingsService::removeGroup("servers/a"));
    QVERIFY(SettingsService::readGroup("servers/a").isEmpty());
    QVERIFY(SettingsService::readGroup("servers/a/simulation").isEmpty());
    QCOMPARE(SettingsService::readGroup("servers/ab"), values);
}

void SettingsServiceTest::migratesLegacyGroupAndAddsSchemaVersion()
{
    QVERIFY(SettingsService::writeGroup(
        QStringLiteral("iec104Client"),
        {{QStringLiteral("serverAddress"), QStringLiteral("127.0.0.2")},
         {QStringLiteral("serverPort"), 2404}}));

    const QVariantMap migrated = SettingsService::readVersionedGroup(
        QStringLiteral("protocols/iec104/client"), 1,
        {QStringLiteral("iec104Client")});
    QCOMPARE(migrated.value(QStringLiteral("serverAddress")).toString(),
             QStringLiteral("127.0.0.2"));
    QCOMPARE(migrated.value(QStringLiteral("schemaVersion")).toInt(), 1);

    const QVariantMap persisted = SettingsService::readGroup(
        QStringLiteral("protocols/iec104/client"));
    QCOMPARE(persisted.value(QStringLiteral("serverPort")).toInt(), 2404);
    QCOMPARE(persisted.value(QStringLiteral("schemaVersion")).toInt(), 1);
}

void SettingsServiceTest::rejectsInvalidGroupsAndVersions()
{
    QVERIFY(SettingsService::readGroup(QString()).isEmpty());
    QVERIFY(!SettingsService::writeGroup(QStringLiteral("  "),
                                         {{QStringLiteral("value"), 1}}));
    QVERIFY(!SettingsService::writeGroup(QStringLiteral("valid"),
                                         {{QString(), 1}}));
    QVERIFY(SettingsService::readVersionedGroup(QStringLiteral("valid"), 0).isEmpty());
    QVERIFY(!SettingsService::writeVersionedGroup(QStringLiteral("valid"), 0,
                                                   {{QStringLiteral("value"), 1}}));
}

void SettingsServiceTest::reportsBackendWriteFailure()
{
    const QString blockedPath = m_settingsDirectory.filePath(QStringLiteral("blocked"));
    QFile blocker(blockedPath);
    QVERIFY(blocker.open(QIODevice::WriteOnly));
    blocker.write("not a directory");
    blocker.close();
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, blockedPath);

    QVERIFY(!SettingsService::writeGroup(
        QStringLiteral("protocols/iec104/client"),
        {{QStringLiteral("serverPort"), 2404}}));
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTests"));
    QCoreApplication::setApplicationName(QStringLiteral("SettingsService"));
    SettingsServiceTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstsettingsservice.moc"
