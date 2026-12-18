#include "iec103mapping.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

namespace {

QUrl writeCsv(const QTemporaryDir &directory, const QByteArray &bytes)
{
    QFile file(directory.filePath(QStringLiteral("points.csv")));
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size())
        return {};
    file.close();
    if (file.error() != QFileDevice::NoError)
        return {};
    return QUrl::fromLocalFile(file.fileName());
}

} // namespace

class Iec103MappingTest : public QObject
{
    Q_OBJECT

private slots:
    void readsUtf8AndKeepsMeasurementChannelsSeparate();
    void rejectsMalformedMappingsAtomically_data();
    void rejectsMalformedMappingsAtomically();
    void rejectsNonLocalAndOversizedInputs();
};

void Iec103MappingTest::readsUtf8AndKeepsMeasurementChannelsSeparate()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto url = writeCsv(directory, QByteArray::fromHex("efbbbf")
        + QStringLiteral(" FUN ,INF,名称,组内序号,倍率,单位\r\n"
                         "32,1,总状态,,,\r\n"
                         "32,1,\"电压, A 相\",1,2.5,kV\r\n"
                         "32,1,\"电压\"\" B 相\",2,-0.5,kV\r\n"
                         "255,255,通道上界,127,,\r\n").toUtf8());
    QVERIFY(url.isValid());
    const auto result = Iec103Mapping::read(url);
    QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
    QCOMPARE(result.table.size(), 4);
    const int indicationKey = Iec103Mapping::key(32, 1);
    const int voltageA = Iec103Mapping::key(32, 1, 0);
    const int voltageB = Iec103Mapping::key(32, 1, 1);
    QVERIFY(indicationKey != voltageA && voltageA != voltageB && voltageB != indicationKey);
    QCOMPARE(result.table.value(indicationKey).name, QStringLiteral("总状态"));
    QCOMPARE(result.table.value(indicationKey).scale, 1.0);
    QCOMPARE(result.table.value(voltageA).name, QStringLiteral("电压, A 相"));
    QCOMPARE(result.table.value(voltageA).unit, QStringLiteral("kV"));
    QCOMPARE(result.table.value(voltageA).scale, 2.5);
    QCOMPARE(result.table.value(voltageB).name, QStringLiteral("电压\" B 相"));
    QCOMPARE(result.table.value(voltageB).scale, -0.5);
    QCOMPARE(result.table.value(Iec103Mapping::key(255, 255, 126)).name, QStringLiteral("通道上界"));
    QCOMPARE(Iec103Mapping::key(255, 255, 127), -1);
    QCOMPARE(Iec103Mapping::key(-1, 1, 0), -1);
}

void Iec103MappingTest::rejectsMalformedMappingsAtomically_data()
{
    QTest::addColumn<QByteArray>("bytes");
    const QByteArray prefix = "FUN,INF,name,channel,scale,unit\n0,0,first,1,1,V\n";
    QTest::newRow("duplicate") << prefix + "0,0,same,1,2,A\n";
    QTest::newRow("wrong-address") << prefix + "1,256,invalid,,1,\n";
    QTest::newRow("hex-address") << prefix + "0x03,1,invalid,,1,\n";
    QTest::newRow("channel-zero") << prefix + "1,1,invalid,0,1,\n";
    QTest::newRow("channel-out-of-range") << prefix + "1,1,invalid,128,1,\n";
    QTest::newRow("non-finite-scale") << prefix + "1,1,invalid,2,inf,\n";
    QTest::newRow("blank-name") << prefix + "1,1,,2,1,\n";
    QTest::newRow("long-name") << prefix + "1,1," + QByteArray(257, 'a') + ",2,1,\n";
    QTest::newRow("short-row") << prefix + "1,1,invalid,2,1\n";
    QTest::newRow("unterminated-quote") << prefix + "1,1,\"invalid,2,1,\n";
    QTest::newRow("invalid-utf8") << prefix + "1,1," + QByteArray::fromHex("c3") + ",2,1,\n";
    QTest::newRow("blank-table") << QByteArray("FUN,INF,name\n\n");
    QTest::newRow("duplicate-header-alias")
        << QStringLiteral("FUN,INF,name,名称\n0,0,a,b\n").toUtf8();
    QTest::newRow("duplicate-optional-header-alias")
        << QStringLiteral("FUN,INF,name,channel,组内序号\n0,0,a,1,1\n").toUtf8();
    QTest::newRow("not-a-mapping-schema") << QByteArray("Type;FUN;INF;Color;Text\n1;32;1;0;foo\n");
    QByteArray tooMany = "FUN,INF,name\n";
    for (int i = 0; i < 5001; ++i) {
        tooMany += QByteArray::number(i / 256) + ',' + QByteArray::number(i % 256) + ",p\n";
    }
    QTest::newRow("too-many-mappings") << tooMany;
}

void Iec103MappingTest::rejectsMalformedMappingsAtomically()
{
    QFETCH(QByteArray, bytes);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QUrl url = writeCsv(directory, bytes);
    QVERIFY(url.isValid());
    const auto result = Iec103Mapping::read(url);
    QVERIFY(!result.error.isEmpty());
    QVERIFY(result.table.isEmpty());
}

void Iec103MappingTest::rejectsNonLocalAndOversizedInputs()
{
    auto result = Iec103Mapping::read(QUrl(QStringLiteral("https://example.invalid/points.csv")));
    QVERIFY(!result.error.isEmpty());
    QVERIFY(result.table.isEmpty());
    result = Iec103Mapping::read(QUrl(QStringLiteral("file://example.invalid/share/points.csv")));
    QVERIFY(!result.error.isEmpty());
    QVERIFY(result.table.isEmpty());

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QUrl url = writeCsv(directory, QByteArray(1024 * 1024 + 1, 'a'));
    QVERIFY(url.isValid());
    result = Iec103Mapping::read(url);
    QVERIFY(!result.error.isEmpty());
    QVERIFY(result.table.isEmpty());
}

QTEST_GUILESS_MAIN(Iec103MappingTest)
#include "tstiec103mapping.moc"
