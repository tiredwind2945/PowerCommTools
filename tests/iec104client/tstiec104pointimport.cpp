#include "iec104pointimporter.h"
#include "iec104clientcontroller.h"
#include "iec104corecontract.h"
#include "iec104servercontroller.h"
#include "iec104settings.h"
#include <xlsxdocument.h>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QScopeGuard>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTcpServer>
#include <QThreadPool>
#include <QUrl>
#include <QtTest>

#include <limits>
#include <optional>
#include <utility>

class Iec104PointImportTest : public QObject
{
    Q_OBJECT
private slots:
    // 统一设置按组织/应用名定位：测试必须使用独立身份，避免读写开发者本机配置。
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTests"));
        QCoreApplication::setApplicationName(QStringLiteral("Iec104PointImport"));
    }
    void validatesWholeFile_data();
    void validatesWholeFile();
    void validatesExamplePointTable();
    void exportsAndReimportsExample();
    void replacesAndClearsExample();
    void generatesReusableQuickCsv_data();
    void generatesReusableQuickCsv();
    void rejectsInvalidQuickCounts_data();
    void rejectsInvalidQuickCounts();
    void detectsCsvEncodingWarning_data();
    void detectsCsvEncodingWarning();
    void importsExcelAddressAndUnit();
    void importsAbsoluteExcelAddresses();
    void importsExcelIdentifierHeaders();
    void importsRcdLikeReferenceServer();
    void importsAutomaticPointNumberingRule();
    void importsFrameworkFieldCorpus();
    void importsFrameworkRtuSamples();
    void importsCsvSetpointRows();
    void retainsClientSamplesAndDefinitions();
    void importsAndServesRealPoints();
    void remembersPointTableFolder();
    void ownerCanCloseWhileParsing();
    void commitsBatchesAndRejectsLateInvalidRow();
};

static QString writeFile(QTemporaryDir &dir, const QByteArray &bytes)
{
    const QString path = dir.filePath("points.csv");
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size()) return {};
    return path;
}

void Iec104PointImportTest::validatesWholeFile_data()
{
    QTest::addColumn<QByteArray>("csv");
    QTest::addColumn<bool>("unique");
    QTest::addColumn<bool>("valid");
    QTest::newRow("bounds") << QByteArray("ioa,name,type,unit\n1,s,YX,\n16777215,v,YC,kV") << true << true;
    QTest::newRow("zero") << QByteArray("ioa,name,type\n0,s,YX") << true << false;
    QTest::newRow("overflow") << QByteArray("ioa,name,type\n16777216,s,YX") << true << false;
    QTest::newRow("duplicate") << QByteArray("ioa,name,type\n1,s,YX\n1,t,YX") << false << false;
    QTest::newRow("server-cross-type") << QByteArray("ioa,name,type\n1,s,YX\n1,t,YC") << true << false;
    QTest::newRow("client-cross-type") << QByteArray("ioa,name,type\n1,s,YX\n1,t,YC") << false << true;
    const QByteArray sharedCounterIoa("ioa,name,type,category\n1,m,YC,\n1,c,YC,IEC104_COUNTER\n");
    QTest::newRow("client-shared-counter-ioa") << sharedCounterIoa << false << true;
    QTest::newRow("server-shared-counter-ioa") << sharedCounterIoa << true << false;
    QTest::newRow("empty-name") << QByteArray("ioa,name,type\n1,,YX") << true << false;
    QTest::newRow("long-name") << (QByteArray("ioa,name,type\n1,") + QByteArray(81, 'x') + ",YX") << true << false;
    QTest::newRow("long-unit") << (QByteArray("ioa,name,type,unit\n1,x,YC,") + QByteArray(17, 'x')) << true << false;
    QTest::newRow("no-data") << QByteArray("ioa,name,type\n") << true << false;
    QTest::newRow("controls-only") << QByteArray("ioa,name,type\n1,s,YK") << true << false;
    QTest::newRow("invalid-type") << QByteArray("ioa,name,type\n1,s,OTHER") << true << false;
    QTest::newRow("invalid-csv") << QByteArray("ioa,name,type\n1,\"s,YX") << true << false;
    QTest::newRow("raw-point-number-header")
        << QByteArray("点号,name,type\n1,s,YX\n1,v,YC") << true << false;
}

void Iec104PointImportTest::validatesWholeFile()
{
    QFETCH(QByteArray, csv); QFETCH(bool, unique); QFETCH(bool, valid);
    QTemporaryDir dir; QVERIFY(dir.isValid());
    const auto result = Iec104PointImporter::read(writeFile(dir, csv), "UTF-8", 10000, unique);
    QCOMPARE(result.error.isEmpty(), valid);
    if (!valid) QVERIFY(result.points.isEmpty());
    if (QByteArray(QTest::currentDataTag()) == "bounds") {
        QCOMPARE(result.points.at(1).unit, QStringLiteral("kV"));
        QVERIFY(result.points.at(1).source.contains(QStringLiteral("3")));
        QVERIFY(!Iec104PointImporter::read(dir.filePath("points.csv"), "UTF-8", 1, unique).error.isEmpty());
    }
}

void Iec104PointImportTest::validatesExamplePointTable()
{
    const auto result = Iec104PointImporter::read(Iec104PointImporter::examplePath(),
                                                   "UTF-8", 640, true, true);
    QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
    QVERIFY(result.isCsvAbsolute);
    QCOMPARE(result.points.size(), 600);
    QCOMPARE(result.controls.size(), 40);
    QCOMPARE(result.skippedRows, 0);
    QCOMPARE(result.overwrittenRows, 0);
    QHash<int, Iec104PointDefinition> byIoa;
    QSet<QString> names;
    for (const auto &point : result.points + result.controls) {
        QVERIFY(!point.name.isEmpty());
        byIoa.insert(point.ioa, point);
        names.insert(point.name);
    }
    QCOMPARE(byIoa.size(), 640);
    QCOMPARE(names.size(), 640);
    using Iec104Shared::PointType;
    const auto checkRange = [&](int first, int count, PointType type) {
        for (int ioa = first; ioa < first + count; ++ioa) {
            QVERIFY2(byIoa.contains(ioa), qPrintable(QString::number(ioa)));
            QCOMPARE(byIoa.value(ioa).type, Iec104Shared::toValue(type));
        }
    };
    checkRange(0x0001, 200, PointType::Yx);
    checkRange(0x4001, 200, PointType::Yc);
    checkRange(0x6001, 20, PointType::Yk);
    checkRange(0x6201, 20, PointType::Yt);
    checkRange(0x10001, 200, PointType::Counter);
    QVERIFY(byIoa.value(1).name.contains(QStringLiteral("断路器")));
    QCOMPARE(byIoa.value(0x4001).unit, QStringLiteral("A"));
    QCOMPARE(byIoa.value(0x6201).unit, QStringLiteral("kV"));
    QCOMPARE(byIoa.value(0x10001).unit, QStringLiteral("kWh"));
}

static auto isolatePointTableSettings()
{
    const auto clear = [] { QSettings().remove(QStringLiteral("protocols/iec104")); };
    clear();
    return qScopeGuard(clear);
}

void Iec104PointImportTest::exportsAndReimportsExample()
{
    const auto cleanup = isolatePointTableSettings();
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    Iec104ClientController client;
    Iec104ServerController server;
    QVERIFY(client.loadExamplePointTable());
    QVERIFY(server.loadExamplePointTable());
    QVERIFY(!client.clearPointTable());
    QVERIFY(!server.clearPointTable());
    QVERIFY(!client.generatePointTable(1, 0, 0));
    QVERIFY(!server.generatePointTable(1, 0, 0));
    QTRY_VERIFY(!client.importing() && !server.importing());
    QVERIFY(client.examplePointTable() && server.examplePointTable());
    QCOMPARE(client.pointTableName(), Iec104PointImporter::exampleName());
    QCOMPARE(server.pointTableName(), client.pointTableName());
    QCOMPARE(client.pointDefinitionCount(), 640);
    QCOMPARE(server.pointCount(), 640);
    const auto digest = Iec104Shared::loadServerPointTableDigest();
    QVERIFY(!digest.isEmpty());
    QVERIFY(server.setFeedbackMapping(0x6001, 1));

    const QUrl copy = QUrl::fromLocalFile(dir.filePath(QStringLiteral("示例副本.csv")));
    QSignalSpy saved(&client, &Iec104ClientController::examplePointTableSaved);
    QVERIFY(client.saveExamplePointTable(copy));
    QVERIFY(!client.saveExamplePointTable(copy));
    QTRY_COMPARE(saved.size(), 1);
    QVERIFY2(saved.first().first().toBool(), qPrintable(saved.first().last().toString()));
    QSignalSpy failed(&server, &Iec104ServerController::examplePointTableSaved);
    QVERIFY(server.saveExamplePointTable(QUrl::fromLocalFile(dir.filePath("missing/copy.csv"))));
    QTRY_COMPARE(failed.size(), 1);
    QVERIFY(!failed.first().first().toBool());
    QVERIFY(!failed.first().last().toString().isEmpty());
    QVERIFY(client.pointTableFolder().isEmpty());
    QCOMPARE(Iec104Shared::loadClientConnectionSettings().pointTablePath, Iec104PointImporter::examplePath());
    QCOMPARE(Iec104Shared::loadServerPointTablePath(), Iec104PointImporter::examplePath());

    // 内容相同的本地副本可恢复反馈关联，但不应再以示例身份显示或沿用模拟样本。
    auto *model = client.findChild<Iec104DataModel *>();
    QVERIFY(model);
    model->updateYx(0x6001, true, 0, {});
    QCOMPARE(client.receivedDataCount(), 1);
    QVERIFY(client.importPointTable(copy));
    QVERIFY(server.importPointTable(copy));
    QTRY_VERIFY(!client.importing() && !server.importing());
    QVERIFY(!client.examplePointTable() && !server.examplePointTable());
    QCOMPARE(client.pointDefinitionCount(), 640);
    QCOMPARE(server.pointCount(), 640);
    QCOMPARE(client.receivedDataCount(), 0);
    QCOMPARE(Iec104Shared::loadServerPointTableDigest(), digest);
    QCOMPARE(server.feedbackMapping(0x6001).value("ioa").toInt(), 1);
}

void Iec104PointImportTest::replacesAndClearsExample()
{
    const auto cleanup = isolatePointTableSettings();
    Iec104ClientController client;
    Iec104ServerController server;
    auto *model = client.findChild<Iec104DataModel *>();
    QVERIFY(model);
    model->updateYx(1, true, 0, {});
    QCOMPARE(client.receivedDataCount(), 1);
    QVERIFY(client.loadExamplePointTable());
    QVERIFY(server.loadExamplePointTable());
    QTRY_VERIFY(!client.importing() && !server.importing());
    QCOMPARE(client.receivedDataCount(), 0);
    QVERIFY(server.setFeedbackMapping(0x6001, 1));
    model->updateYx(1, true, 0, {});
    QVERIFY(client.generatePointTable(1, 1, 1));
    QVERIFY(server.generatePointTable(1, 1, 1));
    QTRY_VERIFY(!client.importing() && !server.importing());
    const auto clientPath = Iec104Shared::loadClientConnectionSettings().pointTablePath;
    const auto serverPath = Iec104Shared::loadServerPointTablePath();
    const auto removeGeneratedFiles = qScopeGuard([&] {
        QFile::remove(clientPath);
        QFile::remove(serverPath);
    });
    QVERIFY(!client.examplePointTable() && !server.examplePointTable());
    QCOMPARE(client.pointDefinitionCount(), 3);
    QCOMPARE(client.receivedDataCount(), 0);
    QCOMPARE(server.pointCount(), 3);
    QVERIFY(!server.feedbackMapping(0x6001).value("configured").toBool());
    QVERIFY(!client.connected() && !client.connecting() && !server.busy() && !server.running());

    model->updateYx(1, true, 0, {});
    QVERIFY(client.clearPointTable());
    QVERIFY(server.clearPointTable());
    QCOMPARE(client.totalDataCount(), 0);
    QCOMPARE(server.pointCount(), 0);
    QVERIFY(client.pointTableName().isEmpty() && server.pointTableName().isEmpty());
    QVERIFY(Iec104Shared::loadClientConnectionSettings().pointTablePath.isEmpty());
    QVERIFY(Iec104Shared::loadServerPointTablePath().isEmpty());
    QVERIFY(Iec104Shared::loadServerPointTableDigest().isEmpty());
    QVERIFY(QFileInfo::exists(clientPath) && QFileInfo::exists(serverPath));
}

void Iec104PointImportTest::generatesReusableQuickCsv_data()
{
    QTest::addColumn<int>("statusCount");
    QTest::addColumn<int>("measurementCount");
    QTest::addColumn<int>("counterCount");
    QTest::newRow("all-kinds") << 2 << 3 << 1;
    QTest::newRow("counter-only") << 0 << 0 << 1;
    QTest::newRow("maximum") << Iec104PointImporter::QuickPointLimit << 0 << 0;
}

void Iec104PointImportTest::generatesReusableQuickCsv()
{
    QFETCH(int, statusCount);
    QFETCH(int, measurementCount);
    QFETCH(int, counterCount);
    std::optional<Iec104PointImportResult> generated;
    Iec104PointImporter importer;
    connect(&importer, &Iec104PointImporter::completed, this,
            [&](const Iec104PointImportResult &result) { generated = result; });
    QVERIFY(importer.generate(statusCount, measurementCount, counterCount));
    QVERIFY(!importer.generate(statusCount, measurementCount, counterCount));
    QTRY_VERIFY(generated.has_value());
    QVERIFY2(generated->error.isEmpty(), qPrintable(generated->error));
    const auto removeGeneratedFile = qScopeGuard([&] { QFile::remove(generated->generatedPath); });
    const QFileInfo file(generated->generatedPath);
    QVERIFY(file.isFile());
    QCOMPARE(file.suffix(), QStringLiteral("csv"));
    QCOMPARE(file.dir().path(), QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation))
                                 .filePath(QStringLiteral("pointtables")));

    const int total = statusCount + measurementCount + counterCount;
    QCOMPARE(generated->points.size(), total);
    const auto reimported = Iec104PointImporter::read(file.absoluteFilePath(), QStringLiteral("UTF-8"),
                                                     Iec104PointImporter::QuickPointLimit, true, true);
    QVERIFY2(reimported.error.isEmpty(), qPrintable(reimported.error));
    QVERIFY(reimported.controls.isEmpty());
    QCOMPARE(reimported.points.size(), total);
    for (int row = 0; row < total; ++row) {
        const auto &point = reimported.points.at(row);
        QCOMPARE(point.ioa, generated->points.at(row).ioa);
        QCOMPARE(point.type, generated->points.at(row).type);
        QVERIFY(!point.name.isEmpty());
        if (row < statusCount) {
            QCOMPARE(point.type, Iec104Shared::toValue(Iec104Shared::PointType::Yx));
            QCOMPARE(point.ioa, 0x0001 + row);
        } else if (row < statusCount + measurementCount) {
            QCOMPARE(point.type, Iec104Shared::toValue(Iec104Shared::PointType::Yc));
            QCOMPARE(point.ioa, 0x4001 + row - statusCount);
        } else {
            QCOMPARE(point.type, Iec104Shared::toValue(Iec104Shared::PointType::Counter));
            QCOMPARE(point.ioa, 0x10001 + row - statusCount - measurementCount);
        }
    }
}

void Iec104PointImportTest::rejectsInvalidQuickCounts_data()
{
    QTest::addColumn<int>("statusCount");
    QTest::addColumn<int>("measurementCount");
    QTest::addColumn<int>("counterCount");
    QTest::newRow("empty") << 0 << 0 << 0;
    QTest::newRow("negative") << -1 << 2 << 1;
    QTest::newRow("over-limit") << Iec104PointImporter::QuickPointLimit << 0 << 1;
    QTest::newRow("overflow") << std::numeric_limits<int>::max()
                              << std::numeric_limits<int>::max() << 3;
}

void Iec104PointImportTest::rejectsInvalidQuickCounts()
{
    QFETCH(int, statusCount);
    QFETCH(int, measurementCount);
    QFETCH(int, counterCount);
    std::optional<Iec104PointImportResult> generated;
    Iec104PointImporter importer;
    connect(&importer, &Iec104PointImporter::completed, this,
            [&](const Iec104PointImportResult &result) { generated = result; });
    QVERIFY(importer.generate(statusCount, measurementCount, counterCount));
    QTRY_VERIFY(generated.has_value());
    QVERIFY(!generated->error.isEmpty());
    QVERIFY(generated->generatedPath.isEmpty());
    QVERIFY(generated->points.isEmpty());
}

void Iec104PointImportTest::detectsCsvEncodingWarning_data()
{
    QTest::addColumn<QByteArray>("bytes");
    QTest::addColumn<bool>("warning");
    QTest::addColumn<bool>("success");
    const QByteArray header("ioa,name,type\n1,");
    const QByteArray suffix(",YX\n");
    QTest::newRow("ascii") << (header + "switch" + suffix) << false << true;
    const auto chinese = header + QStringLiteral("开关").toUtf8() + suffix;
    QTest::newRow("utf8-chinese") << chinese << false << true;
    QTest::newRow("utf8-bom") << (QByteArray::fromHex("efbbbf") + chinese) << false << true;
    QTest::newRow("valid-replacement-character")
        << (header + QByteArray::fromHex("efbfbd") + suffix) << false << true;
    QTest::newRow("gb18030") << (header + QByteArray::fromHex("bfaab9d8") + suffix) << true << false;
    QTest::newRow("utf16-bom") << QByteArray::fromHex("fffe69006f006100") << true << false;
    QTest::newRow("overlong-utf8") << (header + QByteArray::fromHex("c0af") + suffix) << true << false;
    QTest::newRow("truncated-utf8") << (header + QByteArray::fromHex("e4b8")) << true << false;
    QTest::newRow("malformed-csv") << (header + "\"unterminated") << false << false;
}

void Iec104PointImportTest::detectsCsvEncodingWarning()
{
    QFETCH(QByteArray, bytes);
    QFETCH(bool, warning);
    QFETCH(bool, success);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = writeFile(dir, bytes);
    QVERIFY(!path.isEmpty());
    const auto result = Iec104PointImporter::read(path, "UTF-8", 10000, false);
    QCOMPARE(!result.encodingWarning.isEmpty(), warning);
    QCOMPARE(result.error.isEmpty(), success);
    if (!success) QVERIFY(result.points.isEmpty());
    if (QByteArray(QTest::currentDataTag()) == "gb18030") {
        const auto explicitLegacy = Iec104PointImporter::read(path, "GB18030", 10000, false);
        QVERIFY(explicitLegacy.error.isEmpty());
        QVERIFY(explicitLegacy.encodingWarning.isEmpty());
    }
    const auto missing = Iec104PointImporter::read(dir.filePath("missing.csv"), "UTF-8", 10000, false);
    QVERIFY(!missing.error.isEmpty());
    QVERIFY(missing.encodingWarning.isEmpty());
}

void Iec104PointImportTest::importsExcelAddressAndUnit()
{
    QTemporaryDir dir; QVERIFY(dir.isValid());
    const QString path = dir.filePath("points.xlsx");
    QXlsx::Document book;
    QVERIFY(book.addSheet(QStringLiteral("遥信表")));
    book.write(1, 1, QStringLiteral("点号"));
    book.write(1, 2, QStringLiteral("信号名称"));
    book.write(2, 1, 0); book.write(2, 2, QStringLiteral("零号点"));
    book.write(3, 1, 1); book.write(3, 2, QStringLiteral("开关位置"));
    book.write(4, 1, QStringLiteral("bad")); book.write(4, 2, QStringLiteral("跳过行"));
    QVERIFY(book.addSheet(QStringLiteral("遥测表")));
    book.write(1, 1, QStringLiteral("104通道起始位置4001"));
    book.write(2, 1, QStringLiteral("点号"));
    book.write(2, 2, QStringLiteral("信号名称"));
    book.write(2, 3, QStringLiteral("单位"));
    book.write(3, 1, 1); book.write(3, 2, QStringLiteral("母线电压")); book.write(3, 3, "kV");
    QVERIFY(book.addSheet(QStringLiteral("遥控表")));
    book.write(1, 1, QStringLiteral("104通道起始位置6001"));
    book.write(2, 1, QStringLiteral("点号"));
    book.write(2, 2, QStringLiteral("信号名称"));
    book.write(3, 1, 0); book.write(3, 2, QStringLiteral("零号遥控"));
    book.write(4, 1, 1); book.write(4, 2, QStringLiteral("一号遥控"));
    QVERIFY(book.saveAs(path));
    auto result = Iec104PointImporter::read(path, "UTF-8", 10000, true);
    QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
    QCOMPARE(result.points.size(), 3);
    QCOMPARE(result.points.at(0).ioa, 1);
    QCOMPARE(result.points.at(1).ioa, 2);
    QCOMPARE(result.points.at(2).ioa, 0x4001);
    QCOMPARE(result.points.at(2).unit, QStringLiteral("kV"));
    QCOMPARE(result.skippedRows, 1);
    const auto serverResult = Iec104PointImporter::read(path, "UTF-8", 10000, true, true);
    QVERIFY2(serverResult.error.isEmpty(), qPrintable(serverResult.error));
    QCOMPARE(serverResult.controls.size(), 2);
    QCOMPARE(serverResult.controls.at(0).ioa, 0x6001);
    QCOMPARE(serverResult.controls.at(1).ioa, 0x6002);
}

void Iec104PointImportTest::importsAbsoluteExcelAddresses()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("addresses.xlsx"));
    QXlsx::Document book;
    QVERIFY(book.addSheet(QStringLiteral("遥信")));
    book.write(1, 1, QStringLiteral("点号"));
    book.write(1, 2, QStringLiteral("名称"));
    book.write(2, 1, 0);
    book.write(2, 2, QStringLiteral("开关"));
    QVERIFY(book.addSheet(QStringLiteral("遥测")));
    book.write(1, 1, QStringLiteral("序号"));
    book.write(1, 2, QStringLiteral("IOA"));
    book.write(1, 3, QStringLiteral("监控量名称"));
    book.write(2, 1, 0);
    book.write(2, 2, 1);
    book.write(2, 3, QStringLiteral("电流"));
    book.write(3, 1, 1);
    book.write(3, 2, QStringLiteral("0xFFFFFF"));
    book.write(3, 3, QStringLiteral("电压"));
    QVERIFY(book.addSheet(QStringLiteral("遥调")));
    book.write(1, 1, QStringLiteral("104信息对象地址"));
    book.write(1, 2, QStringLiteral("上报名称"));
    book.write(2, 1, 1);
    book.write(2, 2, QStringLiteral("设定"));
    QVERIFY(book.saveAs(path));

    const auto client = Iec104PointImporter::read(path, "UTF-8", 4, false, true);
    QVERIFY2(client.error.isEmpty(), qPrintable(client.error));
    QCOMPARE(client.points.size(), 3);
    QCOMPARE(client.points.first().pointNo, 0);
    QCOMPARE(client.points.at(1).ioa, 1);
    QCOMPARE(client.points.at(1).pointNo, -1);
    QCOMPARE(client.points.last().ioa, 0xFFFFFF);
    QCOMPARE(client.yxBase.base, 0);
    QCOMPARE(client.ycBase.base, -1);
    QVERIFY(client.baseSummary.contains(QStringLiteral("绝对 IOA")));
    QCOMPARE(client.controls.size(), 1);
    QCOMPARE(client.controls.first().ioa, 1);
    QCOMPARE(client.overwrittenRows, 0);

    // 服务端跨类型按 IOA 去重。摘要统计最终留下的遥测和遥调。
    const auto server = Iec104PointImporter::read(path, "UTF-8", 2, true, true);
    QVERIFY2(server.error.isEmpty(), qPrintable(server.error));
    QCOMPARE(server.yxBase.count, 0);
    QCOMPARE(server.ycBase.count, 1);
    QCOMPARE(server.ytBase.count, 1);
    QCOMPARE(server.overwrittenRows, 2);
    QCOMPARE(server.points.size(), 1);
    QCOMPARE(server.points.first().ioa, 0xFFFFFF);
    QCOMPARE(server.controls.size(), 1);
    QCOMPARE(server.controls.first().name, QStringLiteral("设定"));

    for (const int invalid : {0, 0x1000000}) {
        book.write(2, 1, invalid);
        QVERIFY(book.saveAs(path));
        const auto rejected = Iec104PointImporter::read(path, "UTF-8", 10, true, true);
        QVERIFY(!rejected.error.isEmpty());
        QVERIFY(rejected.points.isEmpty());
        QVERIFY(rejected.controls.isEmpty());
    }
}

void Iec104PointImportTest::importsExcelIdentifierHeaders()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("identifiers.xlsx"));
    QXlsx::Document book;
    for (const auto &sheet : {QStringLiteral("遥控"), QStringLiteral("遥调")}) {
        QVERIFY(book.addSheet(sheet));
        book.write(1, 1, QStringLiteral("序号"));
        book.write(1, 2, QStringLiteral("装置ID"));
        book.write(2, 1, 1);
        book.write(2, 2, sheet + QStringLiteral("点"));
    }
    QVERIFY(book.saveAs(path));
    for (bool server : {false, true}) {
        const auto result = Iec104PointImporter::read(path, QStringLiteral("UTF-8"),
                                                      10000, server, true);
        QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
        QCOMPARE(result.controls.size(), 2);
        QCOMPARE(result.controls.at(0).ioa, 0x6001);
        QCOMPARE(result.controls.at(0).name, QStringLiteral("遥控点"));
        QCOMPARE(result.controls.at(1).ioa, 0x6201);
        QCOMPARE(result.controls.at(1).name, QStringLiteral("遥调点"));
    }
}

void Iec104PointImportTest::importsRcdLikeReferenceServer()
{
    QTemporaryDir dir; QVERIFY(dir.isValid());
    const QByteArray rcd = QByteArrayLiteral(
        "<!Entity=RCD>\n"
        "<遥信转发信息>\n"
        "@ sn yxNo reference des alias type negative timeTag priv\n"
        "# 1 1 IED1LD0/GGIO1$ST$Ind1$stVal 开关位置 SW1 YX N true p\n"
        "</遥信转发信息>\n"
        "<遥测转发信息>\n"
        "@ sn ycNo reference des alias type timeTag factor offset threshold priv\n"
        "# 1 2 IED1LD0/MMXU1$MX$PhV$phsA$cVal$mag$f A相电压 UA YC false 1 0 0.1 p\n"
        "</遥测转发信息>\n"
        "<遥控转发信息>\n"
        "@ sn ykNo reference des type overtime controlMode associatedLockPoint associatedLockState priv\n"
        "# 1 1 IED1LD0/CSWI1$CO$Pos 开关控制 YK 5000 SBO none none p\n"
        "</遥控转发信息>\n"
        "<遥调转发信息>\n"
        "@ sn ytNo reference des type factor offset overtime controlMode associatedPoint priv\n"
        "# 1 1 IED1LD0/ATCC1$CO$TapChg 分接头设定 YT 1 0 5000 SBO none p\n"
        "</遥调转发信息>\n");
    const QString path = dir.filePath(QStringLiteral("points.rcd"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(rcd), qint64(rcd.size()));
    file.close();
    const auto result = Iec104PointImporter::read(path, "UTF-8", 10000, true, true);
    QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
    QCOMPARE(result.points.size(), 2);
    QCOMPARE(result.points.at(0).ioa, 1);
    QCOMPARE(result.points.at(0).name, QStringLiteral("开关位置"));
    QCOMPARE(result.points.at(1).ioa, 0x4002);
    QCOMPARE(result.points.at(1).name, QStringLiteral("A相电压"));
    QCOMPARE(result.controls.size(), 2);
    QCOMPARE(result.controls.at(0).type, 3);
    QCOMPARE(result.controls.at(0).ioa, 0x6001);
    QCOMPARE(result.controls.at(1).type, 4);
    QCOMPARE(result.controls.at(1).ioa, 0x6201);
}

void Iec104PointImportTest::importsAutomaticPointNumberingRule()
{
    // Excel：0 基固定分段——零号点有效，跳号保留空洞，越段点跳过且不压缩。
    QTemporaryDir dir; QVERIFY(dir.isValid());
    const QString path = dir.filePath("points.xlsx");
    QXlsx::Document book;
    QVERIFY(book.addSheet(QStringLiteral("遥信表")));
    book.write(1, 1, QStringLiteral("点号"));
    book.write(1, 2, QStringLiteral("信号名称"));
    book.write(2, 1, 0); book.write(2, 2, QStringLiteral("零号遥信"));
    book.write(3, 1, 1); book.write(3, 2, QStringLiteral("一号遥信"));
    book.write(4, 1, 3); book.write(4, 2, QStringLiteral("三号遥信"));
    book.write(5, 1, 7); book.write(5, 2, QStringLiteral("七号遥信"));
    book.write(6, 1, 0x4000); book.write(6, 2, QStringLiteral("越段遥信"));
    QVERIFY(book.addSheet(QStringLiteral("遥测表")));
    book.write(1, 1, QStringLiteral("点号"));
    book.write(1, 2, QStringLiteral("信号名称"));
    book.write(2, 1, 1); book.write(2, 2, QStringLiteral("一号遥测"));
    QVERIFY(book.saveAs(path));
    const auto result = Iec104PointImporter::read(path, "UTF-8", 10000, true);
    QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
    QCOMPARE(result.points.size(), 5);
    // 点号 0 → 段基址 0x0001；点号 3/7 → 0x0004/0x0008（空洞保留）；
    // 点号 0x4000 越出遥信段，跳过且后续地址不前移。
    QCOMPARE(result.points.at(0).ioa, 0x0001);
    QCOMPARE(result.points.at(0).pointNo, 0);
    QCOMPARE(result.points.at(1).ioa, 0x0002);
    QCOMPARE(result.points.at(2).ioa, 0x0004);
    QCOMPARE(result.points.at(3).ioa, 0x0008);
    QCOMPARE(result.points.at(4).type, 2);
    QCOMPARE(result.points.at(4).ioa, 0x4001);
    QCOMPARE(result.skippedRows, 1);

    // RCD：四类型使用默认分段；各分组出现点号 0 时独立判为 0 基。
    const QString rcdPath = dir.filePath(QStringLiteral("points.rcd"));
    QFile rcdFile(rcdPath);
    QVERIFY(rcdFile.open(QIODevice::WriteOnly));
    const QByteArray rcd = QByteArrayLiteral(
        "<!Entity=RCD>\n"
        "<遥信转发信息>\n"
        "@ sn yxNo reference des alias type negative timeTag priv\n"
        "# 1 0 IED1/GGIO1$ST$Ind1$stVal 零号遥信 SW1 YX N true p\n"
        "# 2 1 IED1/GGIO1$ST$Ind2$stVal 一号遥信 SW2 YX N true p\n"
        "</遥信转发信息>\n"
        "<遥调转发信息>\n"
        "@ sn ytNo reference des type factor offset overtime controlMode associatedPoint priv\n"
        "# 1 0 IED1/ATCC1$CO$TapChg 零号遥调 YT 1 0 5000 SBO none p\n"
        "</遥调转发信息>\n");
    QCOMPARE(rcdFile.write(rcd), qint64(rcd.size()));
    rcdFile.close();
    const auto zeroBased = Iec104PointImporter::read(rcdPath, "UTF-8", 10000, true, true);
    QVERIFY2(zeroBased.error.isEmpty(), qPrintable(zeroBased.error));
    QCOMPARE(zeroBased.points.size(), 2);
    QCOMPARE(zeroBased.points.at(0).ioa, 0x0001);
    QCOMPARE(zeroBased.points.at(1).ioa, 0x0002);
    QCOMPARE(zeroBased.controls.size(), 1);
    QCOMPARE(zeroBased.controls.at(0).type, 4);
    QCOMPARE(zeroBased.controls.at(0).ioa, 0x6201);
    QCOMPARE(zeroBased.controls.at(0).pointNo, 0);

    // 极端 RCD 点号必须在 64 位地址计算后按段上限跳过，不能溢出为负 IOA。
    const QString overflowPath = dir.filePath(QStringLiteral("overflow.rcd"));
    QFile overflowFile(overflowPath);
    QVERIFY(overflowFile.open(QIODevice::WriteOnly));
    const QByteArray overflowRcd = QByteArrayLiteral(
        "<!Entity=RCD>\n"
        "<遥测转发信息>\n"
        "@ sn ycNo reference des alias type timeTag factor offset threshold priv\n"
        "# 1 2147483647 IED1/MMXU1$MX$PhV 越界遥测 UA YC false 1 0 0.1 p\n"
        "</遥测转发信息>\n"
        "<遥控转发信息>\n"
        "@ sn ykNo reference des type overtime controlMode associatedLockPoint associatedLockState priv\n"
        "# 1 2147483647 IED1/CSWI1$CO$Pos 越界遥控 YK 5000 SBO none none p\n"
        "</遥控转发信息>\n");
    QCOMPARE(overflowFile.write(overflowRcd), qint64(overflowRcd.size()));
    overflowFile.close();
    const auto overflow = Iec104PointImporter::read(
        overflowPath, "UTF-8", 10000, true, true);
    QVERIFY(!overflow.error.isEmpty());
    QVERIFY(overflow.points.isEmpty());
    QVERIFY(overflow.controls.isEmpty());
    QCOMPARE(overflow.skippedRows, 2);
}

void Iec104PointImportTest::importsFrameworkFieldCorpus()
{
    const QString corpusPath = QStringLiteral(POWERCOMM_FRAMEWORK_TEST_DATA_DIR);
    QDirIterator iterator(corpusPath,
                          {QStringLiteral("*.xls"), QStringLiteral("*.xlsx"),
                           QStringLiteral("*.rcd")},
                          QDir::Files, QDirIterator::Subdirectories);
    QStringList files;
    while (iterator.hasNext())
        files.append(iterator.next());
    QVERIFY2(!files.isEmpty(), qPrintable(QStringLiteral("未找到现场点表：%1").arg(corpusPath)));

    struct Sample {
        int yx;
        int yc;
        int yk;
        QString firstYx;
        QString firstYc;
        QString firstUnit;
        QString firstYk;
    };
    const QString sichuan = QStringLiteral("stations/四川时代/点表数据 (3).xlsx");
    const QString firePanel = QStringLiteral("stations/合阳变/消防主机.xls");
    const QString deviceList = QStringLiteral("stations/合阳变/合阳前端设备点表.xlsx");
    bool checkedDeviceList = false;
    QHash<QString, Sample> expected = {
        {sichuan, {77, 80, 32, QStringLiteral("2#10KV西门红外双鉴状态"),
                   QStringLiteral("蓄电池温度"), {}, QStringLiteral("2#10kV风机2控制")}},
        {QStringLiteral("stations/建安两座站/建安开关站104点表-20260622.xlsx"),
         {53, 10, 12, QStringLiteral("水浸传感器1_电缆层_水浸告警"),
          QStringLiteral("温湿度传感器1_电缆层西_温度"), QStringLiteral("℃"),
          QStringLiteral("风机1_35kV开关室风机1_开关")}},
        {QStringLiteral("stations/建安两座站/南明开关站104点表-20260616.xlsx"),
         {50, 10, 12, QStringLiteral("水浸1状态_电缆层_报警状态"),
          QStringLiteral("电缆层温湿度1温度"), QStringLiteral("%"), QStringLiteral("吊灯壁灯")}},
        {firePanel, {95, 0, 0, QStringLiteral("comstate"), {}, {}, {}}}
    };
    const QDir corpus(corpusPath);
    QStringList failures;
    for (const QString &path : std::as_const(files)) {
        const auto result = Iec104PointImporter::read(
            path, QStringLiteral("UTF-8"), 10000, true, true);
        const int imported = result.points.size() + result.controls.size();
        if (!result.error.isEmpty() || imported == 0) {
            failures.append(QStringLiteral("%1：%2")
                                .arg(QFileInfo(path).fileName(),
                                     result.error.isEmpty()
                                         ? QStringLiteral("未导入任何点") : result.error));
            continue;
        }
        for (const auto &point : result.points)
            QVERIFY(point.ioa >= 1 && point.ioa <= 0xFFFFFF);
        for (const auto &point : result.controls)
            QVERIFY(point.ioa >= 1 && point.ioa <= 0xFFFFFF);
        qInfo().noquote() << QFileInfo(path).fileName()
                          << "imported" << imported
                          << "skipped" << result.skippedRows
                          << "overwritten" << result.overwrittenRows;
        const auto clientResult = Iec104PointImporter::read(
            path, QStringLiteral("UTF-8"), 50000, false, true);
        if (!clientResult.error.isEmpty()
            || clientResult.points.size() + clientResult.controls.size() == 0) {
            failures.append(QStringLiteral("%1（客户端）：%2")
                                .arg(QFileInfo(path).fileName(), clientResult.error));
            continue;
        }

        const QString relativePath = corpus.relativeFilePath(path);
        if (relativePath == deviceList) {
            for (const auto *side : {&result, &clientResult}) {
                QCOMPARE(side->yxBase.count, 61);
                QCOMPARE(side->ycBase.count, 83);
                QCOMPARE(side->ykBase.count, 24);
                QCOMPARE(side->ytBase.count, 18);
                QCOMPARE(side->points.size(), 144);
                QCOMPARE(side->controls.size(), 42);
                QCOMPARE(side->skippedRows, 2);
                QCOMPARE(side->overwrittenRows, 0);
                QVERIFY(side->baseSummary.contains(QStringLiteral("模拟 IOA")));
                QCOMPARE(side->points.first().ioa, 1);
                QCOMPARE(side->points.first().pointNo, -1);
                QVERIFY(side->points.first().name.contains(QStringLiteral("围墙1/报警")));
                QCOMPARE(side->points.at(62).ioa, 0x4002);
                QVERIFY(side->points.at(62).name.contains(QStringLiteral("温湿度传感器1/中控舱/湿度")));
                QCOMPARE(side->controls.first().ioa, 0x6001);
                QCOMPARE(side->controls.at(24).ioa, 0x6201);
                QCOMPARE(side->controls.at(24).pointNo, -1);
                QVERIFY(side->controls.at(24).name.startsWith(QStringLiteral("[模拟地址]")));
            }
            checkedDeviceList = true;
            continue;
        }
        if (!expected.contains(relativePath))
            continue;
        const auto sample = expected.take(relativePath);
        for (const auto *side : {&result, &clientResult}) {
            QCOMPARE(side->yxBase.count, sample.yx);
            QCOMPARE(side->ycBase.count, sample.yc);
            QCOMPARE(side->ykBase.count, sample.yk);
            QCOMPARE(side->ytBase.count, 0);
            QCOMPARE(side->points.size(), sample.yx + sample.yc);
            QCOMPARE(side->controls.size(), sample.yk);
            QCOMPARE(side->skippedRows, 0);
            QCOMPARE(side->overwrittenRows, 0);
            QCOMPARE(side->points.first().ioa, 1);
            QCOMPARE(side->points.first().name, sample.firstYx);
            if (relativePath == firePanel) {
                QCOMPARE(side->points.first().pointNo, 0);
                QCOMPARE(side->points.at(1).name, QStringLiteral("中控舱_复合探测器_火警"));
                QCOMPARE(side->points.last().ioa, 95);
                continue;
            }
            const auto &firstYc = side->points.at(sample.yx);
            QCOMPARE(firstYc.ioa, 0x4001);
            QCOMPARE(firstYc.name, sample.firstYc);
            QCOMPARE(firstYc.unit, sample.firstUnit);
            QCOMPARE(side->controls.first().ioa, 0x6001);
            QCOMPARE(side->controls.first().name, sample.firstYk);
            if (relativePath == sichuan) {
                // 三组地址各跳过一个 IOA，导入后不得按行号补齐。
                QCOMPARE(side->points.at(72).ioa, 73);
                QCOMPARE(side->points.at(73).ioa, 75);
                QCOMPARE(side->points.at(sample.yx + 47).ioa, 16432);
                QCOMPARE(side->points.at(sample.yx + 48).ioa, 16434);
                QCOMPARE(side->controls.at(28).ioa, 24605);
                QCOMPARE(side->controls.at(29).ioa, 24607);
            }
        }
    }
    QVERIFY2(failures.isEmpty(), qPrintable(failures.join(QLatin1Char('\n'))));
    QVERIFY2(checkedDeviceList, qPrintable(deviceList));
    QVERIFY2(expected.isEmpty(), qPrintable(QStringLiteral("缺少现场点表：%1")
                                                 .arg(expected.keys().join(QStringLiteral("、")))));
}

void Iec104PointImportTest::importsFrameworkRtuSamples()
{
    const QDir corpus(QStringLiteral(POWERCOMM_FRAMEWORK_TEST_DATA_DIR));
    struct Sample { const char *path; int yx; int yc; int yk; int yt; const char *firstYx; };
    const Sample samples[] = {
        {"stations/怀安变/怀安变.xlsx", 423, 161, 76, 19, "声光报警器-状态"},
        {"stations/朝阳变/朝阳变辅控点表1.xlsx", 339, 1006, 8, 0, "1号主变油色谱氢气告警"},
    };
    for (const auto &sample : samples) {
        const QString path = corpus.filePath(QString::fromUtf8(sample.path));
        for (const bool server : {false, true}) {
            const auto result = Iec104PointImporter::read(path, QStringLiteral("UTF-8"),
                                                         server ? 10000 : 50000, server, true);
            QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
            QCOMPARE(result.yxBase.count, sample.yx);
            QCOMPARE(result.ycBase.count, sample.yc);
            QCOMPARE(result.ykBase.count, sample.yk);
            QCOMPARE(result.ytBase.count, sample.yt);
            QCOMPARE(result.skippedRows, 0);
            QCOMPARE(result.overwrittenRows, 0);
            QCOMPARE(result.points.first().pointNo, 0);
            QCOMPARE(result.points.first().ioa, 0x0001);
            QCOMPARE(result.points.first().name, QString::fromUtf8(sample.firstYx));
            QCOMPARE(result.points.at(sample.yx).ioa, 0x4001);
            QCOMPARE(result.controls.first().ioa, 0x6001);
            if (sample.yt) {
                const auto &setpoint = result.controls.at(sample.yk);
                QCOMPARE(setpoint.ioa, 0x6201);
                QCOMPARE(setpoint.name, QStringLiteral("空调控制器1#35kv开关室东1#温度设定"));
            }
            for (const auto &point : result.points)
                QVERIFY(point.ioa >= 1 && point.ioa <= 0xFFFFFF);
            for (const auto &point : result.controls)
                QVERIFY(point.ioa >= 1 && point.ioa <= 0xFFFFFF);
        }
    }
}

void Iec104PointImportTest::importsCsvSetpointRows()
{
    QTemporaryDir dir; QVERIFY(dir.isValid());
    const QString path = writeFile(dir,
        "ioa,name,type,unit\n1001,breaker,YX,\n2001,voltage,YC,kV\n3001,control,YK,\n4001,setpoint,YT,MW\n");
    const auto result = Iec104PointImporter::read(path, "UTF-8", 10000, true, true);
    QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
    QCOMPARE(result.points.size(), 2);
    QCOMPARE(result.controls.size(), 2);
    QCOMPARE(result.controls.at(0).type, 3);
    QCOMPARE(result.controls.at(1).type, 4);
    QCOMPARE(result.controls.at(1).ioa, 4001);
    QCOMPARE(result.controls.at(1).pointNo, -1); // CSV 只有绝对 IOA，无原始点号
    QCOMPARE(result.controls.at(1).unit, QStringLiteral("MW"));

    // 中文类型别名“遥调”同样识别；CSV 绝对 IOA 不做段基址换算。
    QTemporaryDir zhDir; QVERIFY(zhDir.isValid());
    const QString zhPath = writeFile(zhDir, "ioa,name,type\n5001, valve,遥调\n");
    const auto zh = Iec104PointImporter::read(zhPath, "UTF-8", 10000, true, true);
    QVERIFY2(zh.error.isEmpty(), qPrintable(zh.error));
    QCOMPARE(zh.controls.size(), 1);
    QCOMPARE(zh.controls.at(0).type, 4);
    QCOMPARE(zh.controls.at(0).ioa, 5001);
}

void Iec104PointImportTest::retainsClientSamplesAndDefinitions()
{
    Iec104DataModel model;
    model.updateYc(2, 12.5f, 0, {});
    model.setPointDefinitions({{1, 1, -1, "switch", {}, {}}, {2, 2, -1, "voltage", "kV", {}}});
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(model.index(0).data(Iec104DataModel::QualityRole).toString(), QStringLiteral("待接收"));
    QCOMPARE(model.index(0).data(Iec104DataModel::ValueRole).toString(), QStringLiteral("—"));
    QCOMPARE(model.index(1).data(Iec104DataModel::ValueRole).toString(), QStringLiteral("12.5"));
    QCOMPARE(model.index(1).data(Iec104DataModel::UnitRole).toString(), QStringLiteral("kV"));
    model.clear();
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(model.index(1).data(Iec104DataModel::QualityRole).toString(), QStringLiteral("待接收"));
    model.updateYx(1, true, 0, {});
    QCOMPARE(model.index(0).data(Iec104DataModel::NameRole).toString(), QStringLiteral("switch"));

    Iec104DataModel commandModel;
    commandModel.setPointDefinitions({{6001, 3, -1, "control", {}, {}},
                                      {6101, 4, -1, "setpoint", "kV", {}}});
    commandModel.updateYx(6001, true, 0, {});
    commandModel.updateYc(6101, 112.5f, 0, {});
    QCOMPARE(commandModel.rowCount(), 2);
    QCOMPARE(commandModel.index(0).data(Iec104DataModel::PointKindRole).toString(), QStringLiteral("yk"));
    QCOMPARE(commandModel.index(0).data(Iec104DataModel::ValueRole).toString(), QStringLiteral("合"));
    QCOMPARE(commandModel.index(1).data(Iec104DataModel::PointKindRole).toString(), QStringLiteral("yt"));
    QCOMPARE(commandModel.index(1).data(Iec104DataModel::ValueRole).toString(), QStringLiteral("112.5"));
}

void Iec104PointImportTest::importsAndServesRealPoints()
{
    QTemporaryDir dir; QVERIFY(dir.isValid());
    const QString path = writeFile(dir, "ioa,name,type,unit\n1001,breaker,YX,\n2001,voltage,YC,kV\n3001,control,YK,\n");
    Iec104ServerController server;
    Iec104ClientController client;
    QVERIFY(server.importPointTable(QUrl::fromLocalFile(path)));
    QVERIFY(!server.importPointTable(QUrl::fromLocalFile(path)));
    QVERIFY(!server.start("2404", "2"));
    QTRY_VERIFY_WITH_TIMEOUT(!server.importing(), 5000);
    QCOMPARE(server.pointCount(), 3);
    QVERIFY(client.importPointTable(QUrl::fromLocalFile(path)));
    QTRY_VERIFY_WITH_TIMEOUT(!client.importing(), 5000);
    QCOMPARE(client.totalDataCount(), 3);
    QVERIFY(server.importMessage().contains(QStringLiteral("1 个遥控/遥调")));
    QVERIFY(server.importPointTable(QUrl::fromLocalFile(path)));
    QTRY_VERIFY_WITH_TIMEOUT(!server.importing(), 5000);
    QCOMPARE(server.pointCount(), 3);
    QCOMPARE(server.pointModel()->index(1, 0).data(Iec104ServerPointModel::ValueRole).toString(), QStringLiteral("0"));

    const QString invalidPath = dir.filePath(QStringLiteral("invalidcontrols.csv"));
    QFile invalidFile(invalidPath);
    QVERIFY(invalidFile.open(QIODevice::WriteOnly));
    const QByteArray invalidCsv("ioa,name,type\n0,invalid point,YX\n3001,control,YK\n");
    QCOMPARE(invalidFile.write(invalidCsv), qint64(invalidCsv.size()));
    invalidFile.close();
    QVERIFY(server.importPointTable(QUrl::fromLocalFile(invalidPath)));
    QTRY_VERIFY_WITH_TIMEOUT(!server.importing(), 5000);
    QCOMPARE(server.pointCount(), 3);
    QVERIFY(!server.importMessage().isEmpty());

    QTcpServer probe; QVERIFY(probe.listen(QHostAddress::LocalHost, 0));
    const int port = probe.serverPort(); probe.close();
    QVERIFY(server.applyAdvancedSettings(QStringLiteral("127.0.0.1"), 1).isEmpty());
    QVERIFY(server.start(QString::number(port), "2"));
    QTRY_VERIFY_WITH_TIMEOUT(server.running(), 5000);
    QVERIFY(!server.importPointTable(QUrl::fromLocalFile(path)));
    QVERIFY(client.connectToServer("127.0.0.1", port));
    QTRY_VERIFY_WITH_TIMEOUT(client.connected(), 5000);
    QVERIFY(!client.loadExamplePointTable());
    QVERIFY(!server.loadExamplePointTable());
    QVERIFY(!client.clearPointTable());
    QVERIFY(!server.clearPointTable());
    auto *model = client.realTimeDataModel();
    // 点值只能来自导入或协议，导入初值为 0：断言该值经总召进入客户端模型。
    QTRY_COMPARE_WITH_TIMEOUT(model->index(1, 0).data(Iec104DataModel::ValueRole).toString(), QStringLiteral("0"), 5000);
    QCOMPARE(model->index(1, 0).data(Iec104DataModel::NameRole).toString(), QStringLiteral("voltage"));
    QCOMPARE(model->index(1, 0).data(Iec104DataModel::UnitRole).toString(), QStringLiteral("kV"));
    // 服务端导入点表后初值质量为有效，总召应答必须让客户端看到可用的品质。
    QVERIFY(model->index(0, 0).data(Iec104DataModel::QualityGoodRole).toBool());
    QCOMPARE(model->index(0, 0).data(Iec104DataModel::QualityRole).toString(),
             QStringLiteral("有效"));
    QVERIFY(client.importPointTable(QUrl("https://invalid/points.csv")));
    QTRY_VERIFY_WITH_TIMEOUT(!client.importing(), 5000);
    // The server publishes the imported YK row as its mapped YX feedback point.
    QCOMPARE(client.totalDataCount(), 3);
    QCOMPARE(model->index(1, 0).data(Iec104DataModel::NameRole).toString(), QStringLiteral("voltage"));
    client.disconnectFromServer();
    server.stop(); QTRY_VERIFY_WITH_TIMEOUT(!server.busy(), 5000);
}

void Iec104PointImportTest::remembersPointTableFolder()
{
    QTemporaryDir dir; QVERIFY(dir.isValid());
    const QString path = writeFile(dir, "ioa,name,type\n1001,breaker,YX\n");
    QVERIFY(!path.isEmpty());
    const QUrl expected = QUrl::fromLocalFile(QFileInfo(path).absolutePath());

    // 清掉历史记录，先验证“无历史时为空”的语义。
    QSettings settings;
    settings.remove(QStringLiteral("protocols/iec104/pointtable"));
    settings.sync();

    Iec104ClientController client;
    QVERIFY(client.pointTableFolder().isEmpty());
    QVERIFY(client.importPointTable(QUrl::fromLocalFile(path)));
    QTRY_VERIFY_WITH_TIMEOUT(!client.importing(), 5000);
    QCOMPARE(client.pointTableFolder(), expected);

    // 新实例等价于重启：目录必须来自统一设置，而不是进程内缓存。
    Iec104ClientController restartedClient;
    QCOMPARE(restartedClient.pointTableFolder(), expected);

    // 服务端复用同一份记录，选择点表时也回到该目录。
    Iec104ServerController server;
    QVERIFY(server.importPointTable(QUrl::fromLocalFile(path)));
    QTRY_VERIFY_WITH_TIMEOUT(!server.importing(), 5000);
    QCOMPARE(server.pointTableFolder(), expected);

    settings.remove(QStringLiteral("protocols/iec104/pointtable"));
    settings.sync();
}

void Iec104PointImportTest::commitsBatchesAndRejectsLateInvalidRow()
{
    QTemporaryDir dir; QVERIFY(dir.isValid());
    QByteArray csv("ioa,name,type\n");
    for (int ioa = 1; ioa <= 401; ++ioa)
        csv += QByteArray::number(ioa) + ",signal,YX\n";
    const auto path = writeFile(dir, csv);
    Iec104ServerController server;
    bool observedIntermediateCommit = false;
    connect(&server, &Iec104ServerController::pointsChanged, &server, [&] {
        if (server.pointCount() > 0 && server.pointCount() < 401) {
            observedIntermediateCommit = true;
            QVERIFY(server.importing());
            QVERIFY(!server.start("2404", "2"));
        }
    });
    QVERIFY(server.importPointTable(QUrl::fromLocalFile(path)));
    QTRY_VERIFY_WITH_TIMEOUT(!server.importing(), 5000);
    QVERIFY(observedIntermediateCommit);
    QCOMPARE(server.pointCount(), 401);
    // A valid prefix must not be committed when a later row is invalid.
    QVERIFY(!writeFile(dir, "ioa,name,type\n900,new,YX\n901,,YC").isEmpty());
    QVERIFY(server.importPointTable(QUrl::fromLocalFile(path)));
    QTRY_VERIFY_WITH_TIMEOUT(!server.importing(), 5000);
    QCOMPARE(server.pointCount(), 401);
}

void Iec104PointImportTest::ownerCanCloseWhileParsing()
{
    QTemporaryDir dir; QVERIFY(dir.isValid());
    const auto path = writeFile(dir, "ioa,name,type\n1,point,YX");
    {
        Iec104ClientController controller;
        QVERIFY(controller.importPointTable(QUrl::fromLocalFile(path)));
    }
    QVERIFY(QThreadPool::globalInstance()->waitForDone(5000));
    QCoreApplication::processEvents();
}

QTEST_GUILESS_MAIN(Iec104PointImportTest)
#include "tstiec104pointimport.moc"
