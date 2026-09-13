#include "modbustcpprototypecontroller.h"

#include <QtTest>

class ModbusTcpPrototypeControllerTest : public QObject
{
    Q_OBJECT

private slots:
    void startsDisconnectedWithCoherentPreview();
    void selectionKeepsTransactionAndRowsInSync();
    void validatesConfigurationAndAddressMapping();
    void simulatesConnectedExchange();
};

void ModbusTcpPrototypeControllerTest::startsDisconnectedWithCoherentPreview()
{
    ModbusTcpPrototypeController controller;
    QVERIFY(!controller.connected());
    QVERIFY(controller.prototypeMode());
    QCOMPARE(controller.requests().size(), 4);
    QCOMPARE(controller.responseRows().size(), 8);
    QCOMPARE(controller.logController()->protocolDisplayName(), QStringLiteral("Modbus TCP"));

    const QVariantMap request = controller.selectedRequest();
    QCOMPARE(request.value(QStringLiteral("startAddress")).toString(), QStringLiteral("40001"));
    QCOMPARE(request.value(QStringLiteral("pduOffset")).toInt(), 0);
    const QVariantMap detail = controller.transactionDetail();
    QCOMPARE(detail.value(QStringLiteral("function")).toString().left(4), QStringLiteral("0x03"));
    QVERIFY(detail.value(QStringLiteral("txHex")).toString().endsWith(QStringLiteral("01 03 00 00 00 08")));
    QCOMPARE(detail.value(QStringLiteral("txBytes")).toInt(), 12);
    QCOMPARE(detail.value(QStringLiteral("rxBytes")).toInt(), 25);

    const QVariantMap negativeRow = controller.responseRows().at(3).toMap();
    QCOMPARE(negativeRow.value(QStringLiteral("hexValue")).toString(), QStringLiteral("0xFF9C"));
    QCOMPARE(negativeRow.value(QStringLiteral("unsignedValue")).toString(), QStringLiteral("65436"));
    QCOMPARE(negativeRow.value(QStringLiteral("signedValue")).toString(), QStringLiteral("-100"));
    QCOMPARE(controller.responseRows().at(4).toMap().value(QStringLiteral("floatValue")).toString(),
             QStringLiteral("10.000000"));
    QCOMPARE(controller.responseRows().at(5).toMap().value(QStringLiteral("floatValue")).toString(),
             QStringLiteral("—"));
}

void ModbusTcpPrototypeControllerTest::selectionKeepsTransactionAndRowsInSync()
{
    ModbusTcpPrototypeController controller;
    controller.selectRequestByName(QStringLiteral("写入单个寄存器"));
    QCOMPARE(controller.selectedRequest().value(QStringLiteral("functionCode")).toString(),
             QStringLiteral("06"));
    QCOMPARE(controller.responseRows().size(), 1);
    const QVariantMap detail = controller.transactionDetail();
    QVERIFY(detail.value(QStringLiteral("function")).toString().startsWith(QStringLiteral("0x06")));
    QVERIFY(detail.value(QStringLiteral("txHex")).toString().endsWith(QStringLiteral("01 06 00 00 FF 9C")));
    QVERIFY(detail.value(QStringLiteral("rxHex")).toString().endsWith(QStringLiteral("01 06 00 00 FF 9C")));
}

void ModbusTcpPrototypeControllerTest::validatesConfigurationAndAddressMapping()
{
    ModbusTcpPrototypeController controller;
    controller.setPort(70000);
    controller.setUnitId(256);
    QCOMPARE(controller.port(), 502);
    QCOMPARE(controller.unitId(), 1);
    controller.setHost(QStringLiteral(" 10.0.0.8 "));
    controller.setPort(1502);
    controller.setUnitId(7);
    QCOMPARE(controller.host(), QStringLiteral("10.0.0.8"));
    QCOMPARE(controller.port(), 1502);
    QCOMPARE(controller.unitId(), 7);

    controller.saveSelectedRequest(QStringLiteral("04"), QStringLiteral("30005"), 2);
    QCOMPARE(controller.selectedRequest().value(QStringLiteral("pduOffset")).toInt(), 4);
    QCOMPARE(controller.responseRows().size(), 2);
    QVERIFY(controller.transactionDetail().value(QStringLiteral("txHex")).toString()
        .endsWith(QStringLiteral("07 04 00 04 00 02")));

    controller.saveSelectedRequest(QStringLiteral("03"), QStringLiteral("bad"), 0);
    QVERIFY(controller.statusText().contains(QStringLiteral("无效")));
}

void ModbusTcpPrototypeControllerTest::simulatesConnectedExchange()
{
    ModbusTcpPrototypeController controller;
    controller.sendRequest();
    QCOMPARE(controller.requestCount(), 0);
    QVERIFY(controller.statusText().contains(QStringLiteral("连接")));

    controller.toggleConnection();
    QVERIFY(controller.connected());
    controller.sendRequest();
    QVERIFY(controller.sending());
    QTRY_COMPARE_WITH_TIMEOUT(controller.requestCount(), 1, 1000);
    QVERIFY(!controller.sending());
    QTRY_COMPARE_WITH_TIMEOUT(controller.logController()->frameTotalCount(), 2, 1000);
    QCOMPARE(controller.logController()->eventTotalCount(), 4);
    QVERIFY(controller.statusText().contains(QStringLiteral("MBAP/PDU")));
}

QTEST_MAIN(ModbusTcpPrototypeControllerTest)
#include "tstmodbustcpprototypecontroller.moc"
