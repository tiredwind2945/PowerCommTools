#include "iec104corecontract.h"
#include "iec104datamodel.h"

#include <QCoreApplication>
#include <QtTest>

namespace {

PowerComm::Iec104::PointSample statusSample(int typeId, quint32 ioa, int doublePoint,
                                            int cot = 3, bool test = false)
{
    PowerComm::Iec104::PointSample sample;
    sample.typeId = quint8(typeId);
    sample.ioa = ioa;
    sample.isStatus = true;
    sample.doublePoint = quint8(doublePoint);
    sample.singlePoint = doublePoint == 1;
    sample.quality = 0;
    sample.causeOfTransmission = quint8(cot);
    sample.commonAddress = 1;
    sample.test = test;
    return sample;
}

PowerComm::Iec104::PointSample measurementSample(int typeId, quint32 ioa, double value)
{
    PowerComm::Iec104::PointSample sample;
    sample.typeId = quint8(typeId);
    sample.ioa = ioa;
    sample.isStatus = false;
    sample.measurement = value;
    sample.quality = 0;
    sample.causeOfTransmission = 3;
    sample.commonAddress = 1;
    return sample;
}

}

/// 覆盖四遥表的显示契约：双点四态、类型/质量两列的协议上下文。
/// 协议字节与状态机由 Core 负责，这里不重复验证。
class Iec104DataModelTest : public QObject
{
    Q_OBJECT

private slots:
    void doublePointKeepsUncertainAndFaultStates();
    void typeDetailCarriesProtocolContext();
    void qualityDetailCarriesFlagsAndUpdateTime();
    void testAndCounterSamplesDoNotTouchRealtimeValues();
};

void Iec104DataModelTest::doublePointKeepsUncertainAndFaultStates()
{
    Iec104DataModel model;
    model.updateSample(statusSample(31, 0x6001, 2));
    QCOMPARE(model.rowCount(), 1);
    // 双点遥信的 2/3 不能折叠成“分”：现场会把异常位置误判为分闸。
    QCOMPARE(model.index(0).data(Iec104DataModel::ValueRole).toString(),
             QStringLiteral("不确定"));
    QCOMPARE(model.index(0).data(Iec104DataModel::ValueOnRole).toBool(), false);
    QCOMPARE(model.index(0).data(Iec104DataModel::ValueUncertainRole).toBool(), true);

    model.updateSample(statusSample(31, 0x6001, 3));
    QCOMPARE(model.index(0).data(Iec104DataModel::ValueRole).toString(),
             QStringLiteral("故障"));
    QCOMPARE(model.index(0).data(Iec104DataModel::ValueUncertainRole).toBool(), true);

    model.updateSample(statusSample(31, 0x6001, 1));
    QCOMPARE(model.index(0).data(Iec104DataModel::ValueRole).toString(),
             QStringLiteral("合"));
    QCOMPARE(model.index(0).data(Iec104DataModel::ValueOnRole).toBool(), true);
    QCOMPARE(model.index(0).data(Iec104DataModel::ValueUncertainRole).toBool(), false);

    model.updateSample(statusSample(31, 0x6001, 0));
    QCOMPARE(model.index(0).data(Iec104DataModel::ValueRole).toString(),
             QStringLiteral("分"));

    // 单点遥信保持既有行为：1 合、0 分，且没有“不确定”语义。
    model.updateSample(statusSample(1, 0x6002, 1));
    QCOMPARE(model.index(1).data(Iec104DataModel::ValueRole).toString(),
             QStringLiteral("合"));
    QCOMPARE(model.index(1).data(Iec104DataModel::ValueUncertainRole).toBool(), false);
}

void Iec104DataModelTest::typeDetailCarriesProtocolContext()
{
    Iec104DataModel model;
    model.updateSample(statusSample(30, 0x6001, 1));
    const QString timed = model.index(0).data(Iec104DataModel::TypeDetailRole).toString();
    QVERIFY2(timed.contains(QStringLiteral("M_SP_TB_1")), qPrintable(timed));
    QVERIFY2(timed.contains(QStringLiteral("30")), qPrintable(timed));
    QVERIFY2(timed.contains(QStringLiteral("CP56Time2a")), qPrintable(timed));
    QVERIFY2(timed.contains(QStringLiteral("自发")), qPrintable(timed));
    QVERIFY2(timed.contains(QStringLiteral("公共地址")), qPrintable(timed));

    // 无时标类型与站召唤原因码都要如实反映，否则用户分不清时标来源。
    model.updateSample(statusSample(1, 0x6002, 1, 20));
    const QString untimed = model.index(1).data(Iec104DataModel::TypeDetailRole).toString();
    QVERIFY2(untimed.contains(QStringLiteral("M_SP_NA_1")), qPrintable(untimed));
    QVERIFY2(untimed.contains(QStringLiteral("无时标")), qPrintable(untimed));
    QVERIFY2(untimed.contains(QStringLiteral("响应站召唤")), qPrintable(untimed));

    // 旧接口写入的行没有协议上下文，不能编造浮层内容。
    Iec104DataModel legacy;
    legacy.updateYx(0x6003, true, 0, {});
    QCOMPARE(legacy.index(0).data(Iec104DataModel::TypeDetailRole).toString(), QString());
}

void Iec104DataModelTest::qualityDetailCarriesFlagsAndUpdateTime()
{
    Iec104DataModel model;
    // 有效品质：质量码为 0x00，浮层仍要给出最后更新时标。
    model.updateYx(0x6010, false, 0, {});
    const QString fresh = model.index(0).data(Iec104DataModel::QualityDetailRole).toString();
    QVERIFY2(fresh.contains(QStringLiteral("0x00")), qPrintable(fresh));
    QVERIFY2(fresh.contains(QStringLiteral("最后更新")), qPrintable(fresh));

    PowerComm::Iec104::PointSample invalid = statusSample(30, 0x6011, 1);
    invalid.quality = 0x80; // IV 无效
    model.updateSample(invalid);
    const QString bad = model.index(1).data(Iec104DataModel::QualityDetailRole).toString();
    QVERIFY2(bad.contains(QStringLiteral("0x80")), qPrintable(bad));
    QVERIFY2(bad.contains(QStringLiteral("无效")), qPrintable(bad));
    QVERIFY2(bad.contains(QStringLiteral("最后更新")), qPrintable(bad));
}

void Iec104DataModelTest::testAndCounterSamplesDoNotTouchRealtimeValues()
{
    Iec104DataModel model;
    model.updateSample(statusSample(30, 0x6020, 1));
    QCOMPARE(model.index(0).data(Iec104DataModel::ValueRole).toString(),
             QStringLiteral("合"));

    // TEST 位数据只用于链路核对：不能覆盖实时值。
    QVERIFY(!model.updateSample(statusSample(30, 0x6020, 0, 3, true)));
    QCOMPARE(model.index(0).data(Iec104DataModel::ValueRole).toString(),
             QStringLiteral("合"));
    QCOMPARE(model.rowCount(), 1);

    // 累计量不进入四遥表，避免与遥测混排造成误读。
    QVERIFY(!model.updateSample(measurementSample(15, 0x9001, 4242.0)));
    QCOMPARE(model.rowCount(), 1);

    // 遥测仍按原有格式呈现。
    QVERIFY(model.updateSample(measurementSample(13, 0x4001, 12.5)));
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(model.index(1).data(Iec104DataModel::ValueRole).toString(),
             QStringLiteral("12.5"));
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommTests"));
    QCoreApplication::setApplicationName(QStringLiteral("Iec104DataModelTest"));
    Iec104DataModelTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstiec104datamodel.moc"
