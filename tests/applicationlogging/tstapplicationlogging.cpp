#include "applicationlogging.h"
#include "applicationlogservice.h"

#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

namespace {

Q_LOGGING_CATEGORY(productCategory, "powercommtools.test")
Q_LOGGING_CATEGORY(packetCategory, "powercomm.comm.packet.104")

QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray{};
}

void writeFile(const QString &path, const QByteArray &contents)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(contents), contents.size());
}

quint16 read16(const QByteArray &data, qsizetype offset)
{
    return quint16(quint8(data.at(offset)))
        | quint16(quint8(data.at(offset + 1))) << 8;
}

quint32 read32(const QByteArray &data, qsizetype offset)
{
    return quint32(read16(data, offset))
        | quint32(read16(data, offset + 2)) << 16;
}

} // namespace

class ApplicationLoggingTest final : public QObject
{
    Q_OBJECT

private slots:
    void configuresPlatformCategories();
    void installsWriterAndKeepsPacketsOptIn();
    void appliesEnvironmentOverridesAfterSafeDefaults();
    void prunesByAgeAndCapacityWithoutTouchingUnmanagedFiles();
    void exportsDiagnosticBundleWithoutSettingsOrDocuments();
};

void ApplicationLoggingTest::configuresPlatformCategories()
{
    const auto config = PowerCommTools::Logging::createLogManagerConfig();
    QVERIFY(config.contextCategoryPrefixes.contains(QStringLiteral("powercomm.comm")));
    QVERIFY(config.contextCategoryPrefixes.contains(QStringLiteral("powercommtools")));
    QCOMPARE(config.packetCategorySuffixes.value(QStringLiteral("powercomm.comm.packet.104")),
             QStringLiteral("104"));
    QCOMPARE(config.packetCategorySuffixes.value(QStringLiteral("powercomm.comm.packet.mms")),
             QStringLiteral("mms"));
    QVERIFY(config.performanceCategoryPrefixes.contains(
        QStringLiteral("powercomm.performance")));
    QCOMPARE(config.baseDirectory, PowerCommTools::Logging::applicationLogDirectory());
    const auto policies = PowerCommTools::Logging::applicationLogRetentionPolicies();
    QCOMPARE(policies.size(), 3);
    QCOMPARE(policies.at(0).subdirectory, QStringLiteral("system"));
    QCOMPARE(policies.at(0).maxAgeDays, 30);
    QCOMPARE(policies.at(0).maxBytes, 200LL * 1024 * 1024);
    QCOMPARE(policies.at(1).subdirectory, QStringLiteral("communication"));
    QCOMPARE(policies.at(1).maxAgeDays, 7);
    QCOMPARE(policies.at(1).maxBytes, 500LL * 1024 * 1024);
    QCOMPARE(policies.at(2).subdirectory, QStringLiteral("performance"));
    QCOMPARE(policies.at(2).maxAgeDays, 7);
    QCOMPARE(policies.at(2).maxBytes, 200LL * 1024 * 1024);
    QVERIFY(config.releaseFilterRules.contains(
        QStringLiteral("powercomm.comm.packet.*=false")));
    QVERIFY(config.releaseFilterRules.contains(QStringLiteral("*.debug=false")));
}

void ApplicationLoggingTest::prunesByAgeAndCapacityWithoutTouchingUnmanagedFiles()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QDir root(directory.path());
    writeFile(root.filePath("system/20260815.log"), "expired");
    writeFile(root.filePath("system/20260816.log"), "keep");
    writeFile(root.filePath("system/20260913.log"), "1234");
    writeFile(root.filePath("system/20260914.log"), "5678");
    writeFile(root.filePath("system/notes.txt"), "unmanaged");
    writeFile(root.filePath("communication/20260907_104.log"), "expired");
    writeFile(root.filePath("communication/20260908_104.log"), "keep");

    const QVector<PowerCommTools::Logging::LogRetentionPolicy> policies = {
        {QStringLiteral("system"), 30, 9},
        {QStringLiteral("communication"), 7, 100},
    };
    const auto report = PowerCommTools::Logging::pruneApplicationLogs(
        directory.path(), policies, QDate(2026, 9, 14));
    QCOMPARE(report.removedFileCount, 3);
    QVERIFY(report.errors.isEmpty());
    QVERIFY(!QFile::exists(root.filePath("system/20260815.log")));
    QVERIFY(!QFile::exists(root.filePath("system/20260816.log")));
    QVERIFY(QFile::exists(root.filePath("system/20260913.log")));
    QVERIFY(QFile::exists(root.filePath("system/20260914.log")));
    QVERIFY(QFile::exists(root.filePath("system/notes.txt")));
    QVERIFY(!QFile::exists(root.filePath("communication/20260907_104.log")));
    QVERIFY(QFile::exists(root.filePath("communication/20260908_104.log")));
}

void ApplicationLoggingTest::exportsDiagnosticBundleWithoutSettingsOrDocuments()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QDir root(directory.path());
    writeFile(root.filePath("system/20260914.log"), "system event");
    writeFile(root.filePath("communication/20260914_104.log"), "packet event");
    writeFile(root.filePath("settings.ini"), "secret setting");
    writeFile(root.filePath("system/readme.txt"), "not a managed log");

    ApplicationLogService service(directory.path(), nullptr);
    QSignalSpy finishedSpy(&service, &ApplicationLogService::diagnosticBundleFinished);
    const QString bundlePath = root.filePath("diagnostics.zip");
    // 导出在后台执行：调用立即返回，完成后经信号通知，期间 busy 为真。
    QVERIFY2(service.exportDiagnosticBundle(QUrl::fromLocalFile(bundlePath)),
             qPrintable(service.errorString()));
    QVERIFY(service.busy());
    QTRY_COMPARE_WITH_TIMEOUT(finishedSpy.count(), 1, 5000);
    QVERIFY2(finishedSpy.at(0).at(0).toBool(), qPrintable(service.errorString()));
    QVERIFY(!service.busy());
    QVERIFY(service.errorString().isEmpty());
    QVERIFY(!QFile::exists(bundlePath + QStringLiteral(".tmp")));

    const QByteArray bundle = readFile(bundlePath);
    QVERIFY(bundle.startsWith("PK\x03\x04"));
    QVERIFY(bundle.contains("diagnostics.txt"));
    QVERIFY(bundle.contains("logs/system/20260914.log"));
    QVERIFY(bundle.contains("logs/communication/20260914_104.log"));
    QVERIFY(bundle.contains("system event"));
    QVERIFY(bundle.contains("packet event"));
    QVERIFY(!bundle.contains("settings.ini"));
    QVERIFY(!bundle.contains("secret setting"));
    QVERIFY(!bundle.contains("readme.txt"));
    const qsizetype endRecord = bundle.lastIndexOf("PK\x05\x06");
    QVERIFY(endRecord >= 0);
    QCOMPARE(read16(bundle, endRecord + 10), quint16(3));
    const quint32 centralSize = read32(bundle, endRecord + 12);
    const quint32 centralOffset = read32(bundle, endRecord + 16);
    // CRC 与数据必须来自同一份内容：条目校验失败会让诊断包在解压时报损坏。
    const auto crc32 = [](const QByteArray &data) {
        quint32 crc = 0xffffffffU;
        for (unsigned char byte : data) {
            crc ^= byte;
            for (int bit = 0; bit < 8; ++bit)
                crc = (crc >> 1) ^ (0xedb88320U & quint32(-qint32(crc & 1U)));
        }
        return crc ^ 0xffffffffU;
    };
    qsizetype position = centralOffset;
    QStringList archivedNames;
    for (int index = 0; index < 3; ++index) {
        QCOMPARE(read32(bundle, position), quint32(0x02014b50));
        const quint32 centralCrc = read32(bundle, position + 16);
        const quint32 entrySize = read32(bundle, position + 24);
        const quint16 nameLength = read16(bundle, position + 28);
        const quint16 extraLength = read16(bundle, position + 30);
        const quint16 commentLength = read16(bundle, position + 32);
        const quint32 localOffset = read32(bundle, position + 42);
        QCOMPARE(read32(bundle, localOffset), quint32(0x04034b50));
        // 本地头必须与中央目录一致，且 CRC 覆盖的就是写入的数据。
        QCOMPARE(read32(bundle, localOffset + 14), centralCrc);
        QCOMPARE(read32(bundle, localOffset + 18), entrySize);
        const quint16 localNameLength = read16(bundle, localOffset + 26);
        const quint16 localExtraLength = read16(bundle, localOffset + 28);
        const qsizetype dataOffset = localOffset + 30 + localNameLength + localExtraLength;
        QCOMPARE(crc32(bundle.mid(dataOffset, qsizetype(entrySize))), centralCrc);
        archivedNames.append(QString::fromUtf8(bundle.mid(position + 46, nameLength)));
        position += 46 + nameLength + extraLength + commentLength;
    }
    QCOMPARE(position, qsizetype(centralOffset + centralSize));
    QCOMPARE(archivedNames,
             QStringList({QStringLiteral("diagnostics.txt"),
                          QStringLiteral("logs/system/20260914.log"),
                          QStringLiteral("logs/communication/20260914_104.log")}));

    // 非法目标仍在调用线程立即拒绝，不进入后台任务。
    QVERIFY(!service.exportDiagnosticBundle(QUrl()));
    QVERIFY(!service.errorString().isEmpty());
    QVERIFY(!service.busy());
}

void ApplicationLoggingTest::appliesEnvironmentOverridesAfterSafeDefaults()
{
    qputenv("QT_LOGGING_RULES", "powercomm.comm.packet.104=true");
    PowerCommTools::Logging::applyStartupFilterRules();
    QVERIFY(packetCategory().isInfoEnabled());
}

void ApplicationLoggingTest::installsWriterAndKeepsPacketsOptIn()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    qunsetenv("QT_LOGGING_RULES");
    PowerCommTools::Logging::applyStartupFilterRules();
    QVERIFY(productCategory().isInfoEnabled());
    QVERIFY(!packetCategory().isInfoEnabled());

    auto config = PowerCommTools::Logging::createLogManagerConfig();
    config.baseDirectory = directory.path();
    PowerComm::Logging::LogManager manager(config);
    QString error;
    QVERIFY2(manager.install(&error), qPrintable(error));
    qCInfo(productCategory) << "product event";
    qCInfo(packetCategory) << "packet should stay disabled";
    manager.uninstall();

    const QString date = QDate::currentDate().toString(QStringLiteral("yyyyMMdd"));
    const QByteArray systemLog = readFile(
        directory.filePath(QStringLiteral("system/%1.log").arg(date)));
    QVERIFY(systemLog.contains("product event"));
    QVERIFY(!QFile::exists(
        directory.filePath(QStringLiteral("communication/%1_104.log").arg(date))));
}

QTEST_GUILESS_MAIN(ApplicationLoggingTest)

#include "tstapplicationlogging.moc"
