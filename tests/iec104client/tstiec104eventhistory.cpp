#include "iec104clientcontroller.h"
#include "iec104eventmodel.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

using PowerComm::Iec104::PointSample;
using PowerComm::Iec104::TimestampKind;

class Iec104EventHistoryTest : public QObject
{
    Q_OBJECT

private slots:
    void recordsUpdatesAndFilters();
    void boundsHistoryAndResetsBaselines();
    void preservesCoreDoublePointAndExportsSnapshot();
    void receivesCounterSamplesThroughCore();
    void escapesCsvAndReportsWriteFailure();
};

void Iec104EventHistoryTest::recordsUpdatesAndFilters()
{
    Iec104EventModel model;
    Iec104EventFilterModel filter;
    filter.setSourceModel(&model);
    const QDateTime received = QDateTime::fromString(QStringLiteral("2026-11-04T08:00:00.000Z"),
                                                    Qt::ISODateWithMs);
    PointSample sample;
    sample.commonAddress = 1;
    sample.ioa = 0x1234;
    sample.typeId = 1;
    sample.causeOfTransmission = 20;
    QVERIFY(model.appendSample(sample, 7, QStringLiteral("breaker"), received));
    sample.singlePoint = true;
    sample.causeOfTransmission = 3;
    sample.timestamp.kind = TimestampKind::Cp24Time2a;
    sample.timestamp.time = QTime(0, 7, 12, 345);
    QVERIFY(model.appendSample(sample, 7, QStringLiteral("breaker"), received.addMSecs(10)));
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(model.index(1).data(Iec104EventModel::SessionRole).toULongLong(), quint64(7));
    QCOMPARE(model.index(1).data(Iec104EventModel::CommonAddressRole).toUInt(), uint(1));
    QCOMPARE(model.index(0).data(Iec104EventModel::PreviousValueRole).toString(), QStringLiteral("—"));
    QCOMPARE(model.index(1).data(Iec104EventModel::PreviousValueRole).toString(), QStringLiteral("分"));
    QCOMPARE(model.index(1).data(Iec104EventModel::ValueRole).toString(), QStringLiteral("合"));
    const QString deviceTime = model.index(1).data(Iec104EventModel::DeviceTimeRole).toString();
    QVERIFY(deviceTime.contains(QStringLiteral("07:12.345")));
    QVERIFY(!deviceTime.contains(QStringLiteral("2000-01-01")));

    sample.test = true;
    sample.singlePoint = false;
    QVERIFY(!model.appendSample(sample, 7, {}, received));
    sample.test = false;
    sample.negative = true;
    QVERIFY(!model.appendSample(sample, 7, {}, received));
    sample.negative = false;
    sample.typeId = 15;
    QVERIFY(!model.appendSample(sample, 7, {}, received));
    QCOMPARE(model.rowCount(), 2);

    filter.setSpontaneousOnly(true);
    QCOMPARE(filter.rowCount(), 1);
    filter.setSearchText(QStringLiteral("0x001234"));
    QCOMPARE(filter.rowCount(), 1);
    filter.setSearchText(QStringLiteral("unknown"));
    QCOMPARE(filter.rowCount(), 0);
    filter.setSearchText(QStringLiteral("breaker"));
    QCOMPARE(filter.rowCount(), 1);

    sample.typeId = 31;
    sample.doublePoint = 2;
    sample.timestamp.kind = TimestampKind::Cp56Time2a;
    sample.timestamp.invalid = true;
    QVERIFY(model.appendSample(sample, 8, QStringLiteral("breaker"), received));
    const QModelIndex newSession = model.index(2);
    QCOMPARE(newSession.data(Iec104EventModel::PreviousValueRole).toString(), QStringLiteral("—"));
    QCOMPARE(newSession.data(Iec104EventModel::ValueRole).toString(), QStringLiteral("合"));
    QVERIFY(newSession.data(Iec104EventModel::DeviceTimeRole).toString().contains(QStringLiteral("无效")));
}

void Iec104EventHistoryTest::boundsHistoryAndResetsBaselines()
{
    Iec104EventModel model;
    PointSample sample;
    sample.typeId = 1;
    sample.ioa = 1;
    const QDateTime received = QDateTime::currentDateTimeUtc();
    for (int i = 0; i <= 10000; ++i) {
        sample.singlePoint = (i % 2) != 0;
        QVERIFY(model.appendSample(sample, 1, {}, received));
    }
    QCOMPARE(model.rowCount(), 9001);
    QCOMPARE(model.droppedCount(), quint64(1000));
    QCOMPARE(model.index(0).data(Iec104EventModel::SequenceRole).toULongLong(), quint64(1001));
    model.clear();
    QCOMPARE(model.rowCount(), 0);
    QCOMPARE(model.droppedCount(), quint64(0));
    QVERIFY(model.appendSample(sample, 1, {}, received));
    QCOMPARE(model.index(0).data(Iec104EventModel::PreviousValueRole).toString(), QStringLiteral("—"));
}

void Iec104EventHistoryTest::preservesCoreDoublePointAndExportsSnapshot()
{
    Iec104ClientController controller;
    controller.setTypeFilter(QStringLiteral("yx"));
    auto *client = controller.findChild<PowerComm::Iec104::Iec104Client *>();
    QVERIFY(client);
    const auto send = [client](quint8 dpi) {
        QByteArray asdu = QByteArray::fromHex("03010300010001000000");
        asdu[9] = char(dpi);
        return QMetaObject::invokeMethod(client, "onWorkerAsduReceived", Qt::DirectConnection,
                                         Q_ARG(QByteArray, asdu));
    };
    const QStringList values{QStringLiteral("中间态"), QStringLiteral("分"),
                             QStringLiteral("合"), QStringLiteral("不确定")};
    for (int dpi = 0; dpi < values.size(); ++dpi) {
        QVERIFY(send(quint8(dpi)));
        QCOMPARE(controller.realTimeDataModel()->index(0, 0).data(Iec104DataModel::ValueRole).toString(),
                 values.at(dpi));
        QCOMPARE(controller.eventHistoryModel()->index(dpi, 0).data(Iec104EventModel::ValueRole).toString(),
                 values.at(dpi));
    }
    QCOMPARE(controller.eventHistoryCount(), 4);
    QCOMPARE(controller.eventHistoryModel()->index(2, 0).data(Iec104EventModel::PreviousValueRole).toString(),
             QStringLiteral("分"));

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("events.csv"));
    QVERIFY(!controller.exportEventHistory(QUrl(QStringLiteral("https://example.invalid/events.csv"))));
    QVERIFY(controller.exportEventHistory(QUrl::fromLocalFile(path)));
    QVERIFY(controller.eventExporting());
    QVERIFY(send(1)); // 保存冻结时的四条，之后的样本不应进入文件。
    QTRY_VERIFY_WITH_TIMEOUT(!controller.eventExporting(), 5000);
    QVERIFY2(controller.eventExportMessage().contains(QStringLiteral("4")),
             qPrintable(controller.eventExportMessage()));
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray contents = file.readAll();
    QVERIFY(contents.contains("sequence,session,common_address"));
    QCOMPARE(contents.count('\n'), 5);
    QCOMPARE(controller.eventHistoryCount(), 5);
}

void Iec104EventHistoryTest::escapesCsvAndReportsWriteFailure()
{
    Iec104EventModel model;
    PointSample sample;
    sample.typeId = 1;
    sample.ioa = 5;
    QVERIFY(model.appendSample(sample, 1, QStringLiteral("A,\"开关\""), QDateTime::currentDateTimeUtc()));
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("events.csv"));
    QVERIFY(Iec104EventModel::writeCsv(model.snapshot(), path).isEmpty());
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QVERIFY(file.readAll().contains(QStringLiteral("\"A,\"\"开关\"\"\"").toUtf8()));
    QVERIFY(!Iec104EventModel::writeCsv(model.snapshot(), directory.path()).isEmpty());
}

void Iec104EventHistoryTest::receivesCounterSamplesThroughCore()
{
    Iec104ClientController controller;
    controller.setTypeFilter(QStringLiteral("counter"));
    auto *client = controller.findChild<PowerComm::Iec104::Iec104Client *>();
    QVERIFY(client);
    const auto send = [client](const char *hex) {
        const QByteArray asdu = QByteArray::fromHex(hex);
        return QMetaObject::invokeMethod(client, "onWorkerAsduReceived", Qt::DirectConnection,
                                         Q_ARG(QByteArray, asdu));
    };
    QVERIFY(send("0f0103000100019000010000017f")); // TI15，16777217，SQ=31/CY/CA
    auto *model = controller.realTimeDataModel();
    QCOMPARE(model->rowCount(), 1);
    QCOMPARE(model->index(0, 0).data(Iec104DataModel::ValueRole).toString(), QStringLiteral("16777217"));
    QVERIFY(model->index(0, 0).data(Iec104DataModel::QualityGoodRole).toBool());
    QVERIFY(send("1001030001000190000000008080393007")); // TI16，int32 最小值，IV
    QCOMPARE(model->index(0, 0).data(Iec104DataModel::ValueRole).toString(), QStringLiteral("-2147483648"));
    QVERIFY(!model->index(0, 0).data(Iec104DataModel::QualityGoodRole).toBool());
    QVERIFY(send("250103000100019000ffffff7f013930070efe081a")); // TI37，int32 最大值
    QCOMPARE(model->index(0, 0).data(Iec104DataModel::ValueRole).toString(), QStringLiteral("2147483647"));
    QVERIFY(model->index(0, 0).data(Iec104DataModel::QualityGoodRole).toBool());
    QVERIFY(model->index(0, 0).data(Iec104DataModel::TimestampRole).toString().contains(QStringLiteral("2026-08-30")));
    QVERIFY(send("0f01830001000190000000000000")); // TEST 不覆盖累计值。
    QCOMPARE(model->index(0, 0).data(Iec104DataModel::ValueRole).toString(), QStringLiteral("2147483647"));
    QCOMPARE(controller.eventHistoryCount(), 0);
}

QTEST_GUILESS_MAIN(Iec104EventHistoryTest)
#include "tstiec104eventhistory.moc"
