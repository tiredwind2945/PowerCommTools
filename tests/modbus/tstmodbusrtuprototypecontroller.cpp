#include "modbusrtuprototypecontroller.h"

#include <QtTest>

class ModbusRtuPrototypeControllerTest : public QObject
{
    Q_OBJECT

private slots:
    void startsWithoutFabricatedLiveData();
    void encodesEditedParametersWithCrc();
    void onlyAllowsReadRequestsToPoll();
    void reassemblesAndMapsResponse();
    void prefersRecoveredValidFrameOverRejectedCandidates();
};

void ModbusRtuPrototypeControllerTest::startsWithoutFabricatedLiveData()
{
    ModbusRtuPrototypeController controller;
    QVERIFY(!controller.connected());
    QCOMPARE(controller.requests().size(), 4);
    QVERIFY(controller.responseRows().isEmpty());
    QCOMPARE(controller.logController()->eventCount(), 0);
    QCOMPARE(controller.logController()->frameCount(), 0);
    QVERIFY(!controller.pollingReady());
    for (const QVariant &entry : controller.requests()) {
        const QByteArray frame = entry.toMap().value(QStringLiteral("requestBytes")).toByteArray();
        QVERIFY(!frame.isEmpty());
        QVERIFY(PowerComm::Modbus::RtuCodec::hasValidCrc(frame));
    }
}

void ModbusRtuPrototypeControllerTest::encodesEditedParametersWithCrc()
{
    ModbusRtuPrototypeController controller;
    QCOMPARE(controller.requestPreviewHex(1, QStringLiteral("03"),
                                          QStringLiteral("40001"), 10, QString()),
             QStringLiteral("01030000000AC5CD"));
    QCOMPARE(controller.requestPreviewHex(1, QStringLiteral("06"),
                                          QStringLiteral("40001"), 1,
                                          QStringLiteral("1")),
             QStringLiteral("010600000001480A"));
    QCOMPARE(controller.requestPreviewHex(1, QStringLiteral("04"),
                                          QStringLiteral("30001"), 2, QString()),
             QStringLiteral("01040000000271CB"));
    QCOMPARE(controller.requestPreviewHex(1, QStringLiteral("10"),
                                          QStringLiteral("40001"), 2,
                                          QStringLiteral("10, 0x0102")),
             QStringLiteral("01100000000204000A010253FC"));
    QCOMPARE(controller.requestPreviewHex(1, QStringLiteral("10"),
                                          QStringLiteral("40100"), 4,
                                          QStringLiteral("0, 0, 0, 0")),
             QStringLiteral("01100063000408000000000000000032FE"));
    QVERIFY(controller.requestPreviewHex(0, QStringLiteral("03"),
                                         QStringLiteral("40001"), 1,
                                         QString()).isEmpty());
    QVERIFY(controller.requestPreviewHex(1, QStringLiteral("10"),
                                         QStringLiteral("40001"), 2,
                                         QStringLiteral("1")).isEmpty());
}

void ModbusRtuPrototypeControllerTest::onlyAllowsReadRequestsToPoll()
{
    ModbusRtuPrototypeController controller;
    QVERIFY(controller.updateSelectedRequest(1, QStringLiteral("06"),
                                             QStringLiteral("40001"), 1,
                                             QStringLiteral("1")));
    QVERIFY(!controller.addSelectedRequestToPolling());
    QVERIFY(!controller.pollingReady());

    QVERIFY(controller.updateSelectedRequest(1, QStringLiteral("04"),
                                             QStringLiteral("30001"), 2,
                                             QString()));
    QVERIFY(controller.addSelectedRequestToPolling());
    QVERIFY(controller.pollingReady());
    QCOMPARE(controller.pollingRequestName(), QStringLiteral("读取三相电压"));

    QVERIFY(controller.updateSelectedRequest(1, QStringLiteral("04"),
                                             QStringLiteral("30002"), 2,
                                             QString()));
    QVERIFY(!controller.pollingReady());
}

void ModbusRtuPrototypeControllerTest::reassemblesAndMapsResponse()
{
    ModbusRtuPrototypeController controller;
    QVERIFY(controller.updateSelectedRequest(1, QStringLiteral("03"),
                                             QStringLiteral("40001"), 2,
                                             QString()));
    controller.m_pendingRequest = controller.selectedRequest();
    controller.m_pendingCorrelationId = QStringLiteral("test-response");
    controller.m_sending = true;

    const QByteArray response = QByteArray::fromHex("010304000a01025a60");
    controller.handleSerialBytes(response.left(4));
    QVERIFY(controller.responseRows().isEmpty());
    QCOMPARE(controller.receivedFrameCount(), 0);
    controller.handleSerialBytes(response.mid(4));

    QCOMPARE(controller.receivedFrameCount(), 1);
    QCOMPARE(controller.responseRows().size(), 2);
    QCOMPARE(controller.responseRows().at(0).toMap().value(QStringLiteral("address")).toString(),
             QStringLiteral("40001"));
    QCOMPARE(controller.responseRows().at(0).toMap().value(QStringLiteral("rawBytes")).toString(),
             QStringLiteral("00 0A"));
    QCOMPARE(controller.responseRows().at(1).toMap().value(QStringLiteral("parsedValue")).toString(),
             QStringLiteral("25.8"));
    QCOMPARE(controller.lastReceivedHex(), QStringLiteral("01 03 04 00 0A 01 02 5A 60"));
    QVERIFY(controller.statusText().contains(QStringLiteral("CRC 正确")));
    QVERIFY(!controller.sending());

    controller.m_pendingRequest = controller.selectedRequest();
    controller.m_pendingCorrelationId = QStringLiteral("test-bad-crc");
    controller.m_sending = true;
    QByteArray damaged = response;
    damaged[damaged.size() - 1] = static_cast<char>(
        static_cast<quint8>(damaged.at(damaged.size() - 1)) ^ 0x01U);
    controller.handleSerialBytes(damaged);
    QCOMPARE(controller.receivedFrameCount(), 2);
    QVERIFY(controller.responseRows().isEmpty());
    QVERIFY(controller.statusText().contains(QStringLiteral("CRC")));
    QVERIFY(!controller.sending());
}

void ModbusRtuPrototypeControllerTest::prefersRecoveredValidFrameOverRejectedCandidates()
{
    ModbusRtuPrototypeController controller;
    QVERIFY(controller.updateSelectedRequest(1, QStringLiteral("03"),
                                             QStringLiteral("40001"), 2,
                                             QString()));
    controller.m_pendingRequest = controller.selectedRequest();
    controller.m_pendingCorrelationId = QStringLiteral("test-recovered-response");
    controller.m_sending = true;

    const QByteArray response = QByteArray::fromHex("010304000a01025a60");
    QByteArray damaged = response;
    damaged[damaged.size() - 1] = static_cast<char>(
        static_cast<quint8>(damaged.at(damaged.size() - 1)) ^ 0x01U);
    controller.handleSerialBytes(damaged + response);

    QCOMPARE(controller.receivedFrameCount(), 1);
    QCOMPARE(controller.responseRows().size(), 2);
    QCOMPARE(controller.lastReceivedHex(), QStringLiteral("01 03 04 00 0A 01 02 5A 60"));
    QVERIFY(controller.statusText().contains(QStringLiteral("CRC 正确")));
    QVERIFY(!controller.sending());
}

QTEST_APPLESS_MAIN(ModbusRtuPrototypeControllerTest)

#include "tstmodbusrtuprototypecontroller.moc"
