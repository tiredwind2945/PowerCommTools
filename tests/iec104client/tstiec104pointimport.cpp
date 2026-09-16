#include "iec104pointimporter.h"
#include "iec104clientcontroller.h"
#include "iec104servercontroller.h"
#include <xlsxdocument.h>
#include <QFile>
#include <QTemporaryDir>
#include <QTcpServer>
#include <QThreadPool>
#include <QtTest>

class Iec104PointImportTest : public QObject
{
    Q_OBJECT
private slots:
    void validatesWholeFile_data();
    void validatesWholeFile();
    void importsExcelAddressAndUnit();
    void importsRcdLikeReferenceServer();
    void retainsClientSamplesAndDefinitions();
    void importsAndServesRealPoints();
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
    QTest::newRow("empty-name") << QByteArray("ioa,name,type\n1,,YX") << true << false;
    QTest::newRow("long-name") << (QByteArray("ioa,name,type\n1,") + QByteArray(81, 'x') + ",YX") << true << false;
    QTest::newRow("long-unit") << (QByteArray("ioa,name,type,unit\n1,x,YC,") + QByteArray(17, 'x')) << true << false;
    QTest::newRow("no-data") << QByteArray("ioa,name,type\n") << true << false;
    QTest::newRow("controls-only") << QByteArray("ioa,name,type\n1,s,YK") << true << false;
    QTest::newRow("invalid-type") << QByteArray("ioa,name,type\n1,s,OTHER") << true << false;
    QTest::newRow("invalid-csv") << QByteArray("ioa,name,type\n1,\"s,YX") << true << false;
}

void Iec104PointImportTest::validatesWholeFile()
{
    QFETCH(QByteArray, csv); QFETCH(bool, unique); QFETCH(bool, valid);
    QTemporaryDir dir; QVERIFY(dir.isValid());
    const auto result = Iec104PointImporter::read(writeFile(dir, csv), true, "UTF-8", 10000, unique);
    QCOMPARE(result.error.isEmpty(), valid);
    if (!valid) QVERIFY(result.points.isEmpty());
    if (QByteArray(QTest::currentDataTag()) == "bounds") {
        QCOMPARE(result.points.at(1).unit, QStringLiteral("kV"));
        QVERIFY(result.points.at(1).source.contains(QStringLiteral("3")));
        QVERIFY(!Iec104PointImporter::read(dir.filePath("points.csv"), true, "UTF-8", 1, unique).error.isEmpty());
    }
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
    auto result = Iec104PointImporter::read(path, true, "UTF-8", 10000, true);
    QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
    QCOMPARE(result.points.size(), 2);
    QCOMPARE(result.points.at(0).ioa, 1);
    QCOMPARE(result.points.at(1).ioa, 0x4001);
    QCOMPARE(result.points.at(1).unit, QStringLiteral("kV"));
    QCOMPARE(result.skippedRows, 2);
    const auto serverResult = Iec104PointImporter::read(path, true, "UTF-8", 10000, true, true);
    QVERIFY2(serverResult.error.isEmpty(), qPrintable(serverResult.error));
    QCOMPARE(serverResult.controls.size(), 2);
    QCOMPARE(serverResult.controls.at(0).ioa, 0x6000);
    QCOMPARE(serverResult.controls.at(1).ioa, 0x6001);
    const auto direct = Iec104PointImporter::read(path, false, "UTF-8", 10000, true, true);
    QVERIFY2(direct.error.isEmpty(), qPrintable(direct.error));
    QCOMPARE(direct.points.size(), 0);
    QCOMPARE(direct.controls.size(), 1);
    QCOMPARE(direct.controls.first().ioa, 1);
    QCOMPARE(direct.overwrittenRows, 2);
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
        "# 1 6001 IED1LD0/CSWI1$CO$Pos 开关控制 YK 5000 SBO none none p\n"
        "</遥控转发信息>\n"
        "<遥调转发信息>\n"
        "@ sn ytNo reference des type factor offset overtime controlMode associatedPoint priv\n"
        "# 1 6101 IED1LD0/ATCC1$CO$TapChg 分接头设定 YT 1 0 5000 SBO none p\n"
        "</遥调转发信息>\n");
    const QString path = dir.filePath(QStringLiteral("points.rcd"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(rcd), qint64(rcd.size()));
    file.close();
    const auto result = Iec104PointImporter::read(path, true, "UTF-8", 10000, true, true);
    QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
    QCOMPARE(result.points.size(), 2);
    QCOMPARE(result.points.at(0).ioa, 1);
    QCOMPARE(result.points.at(0).name, QStringLiteral("开关位置"));
    QCOMPARE(result.points.at(1).ioa, 0x4002);
    QCOMPARE(result.points.at(1).name, QStringLiteral("A相电压"));
    QCOMPARE(result.controls.size(), 2);
    QCOMPARE(result.controls.at(0).type, 3);
    QCOMPARE(result.controls.at(0).ioa, 6001);
    QCOMPARE(result.controls.at(1).type, 4);
    QCOMPARE(result.controls.at(1).ioa, 6101);
    const auto direct = Iec104PointImporter::read(path, false, "UTF-8", 10000, true, true);
    QVERIFY2(direct.error.isEmpty(), qPrintable(direct.error));
    QCOMPARE(direct.points.at(1).ioa, 2);
}

void Iec104PointImportTest::retainsClientSamplesAndDefinitions()
{
    Iec104DataModel model;
    model.updateYc(2, 12.5f, 0, {});
    model.setPointDefinitions({{1, 1, "switch", {}, {}}, {2, 2, "voltage", "kV", {}}});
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
    commandModel.setPointDefinitions({{6001, 3, "control", {}, {}},
                                      {6101, 4, "setpoint", "kV", {}}});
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
    QVERIFY(!server.start("127.0.0.1", "2404", "1", "2"));
    QVERIFY(!server.savePoint(-1, "9", 1, "blocked", "0", {}, 0));
    QTRY_VERIFY_WITH_TIMEOUT(!server.importing(), 5000);
    QCOMPARE(server.pointCount(), 3);
    QVERIFY(client.importPointTable(QUrl::fromLocalFile(path)));
    QTRY_VERIFY_WITH_TIMEOUT(!client.importing(), 5000);
    QCOMPARE(client.totalDataCount(), 3);
    QVERIFY(server.importMessage().contains(QStringLiteral("1 个遥控/遥调")));
    QVERIFY(server.savePoint(2001, "2001", 2, "voltage", "12.5", "kV", 0));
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
    QVERIFY(server.savePoint(2001, "2001", 2, "voltage", "12.5", "kV", 0));

    QTcpServer probe; QVERIFY(probe.listen(QHostAddress::LocalHost, 0));
    const int port = probe.serverPort(); probe.close();
    QVERIFY(server.start("127.0.0.1", QString::number(port), "1", "2"));
    QTRY_VERIFY_WITH_TIMEOUT(server.running(), 5000);
    QVERIFY(!server.importPointTable(QUrl::fromLocalFile(path)));
    QVERIFY(client.connectToServer("127.0.0.1", port, {}, 1));
    QTRY_VERIFY_WITH_TIMEOUT(client.connected(), 5000);
    auto *model = client.realTimeDataModel();
    QTRY_COMPARE_WITH_TIMEOUT(model->index(1, 0).data(Iec104DataModel::ValueRole).toString(), QStringLiteral("12.5"), 5000);
    QCOMPARE(model->index(1, 0).data(Iec104DataModel::NameRole).toString(), QStringLiteral("voltage"));
    QCOMPARE(model->index(1, 0).data(Iec104DataModel::UnitRole).toString(), QStringLiteral("kV"));
    QVERIFY(!model->index(0, 0).data(Iec104DataModel::QualityGoodRole).toBool());
    QVERIFY(client.importPointTable(QUrl("https://invalid/points.csv")));
    QTRY_VERIFY_WITH_TIMEOUT(!client.importing(), 5000);
    // The server publishes the imported YK row as its mapped YX feedback point.
    QCOMPARE(client.totalDataCount(), 3);
    QCOMPARE(model->index(1, 0).data(Iec104DataModel::NameRole).toString(), QStringLiteral("voltage"));
    client.disconnectFromServer();
    server.stop(); QTRY_VERIFY_WITH_TIMEOUT(!server.busy(), 5000);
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
            QVERIFY(!server.start("127.0.0.1", "2404", "1", "2"));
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
