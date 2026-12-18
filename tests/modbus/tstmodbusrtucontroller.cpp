#include "modbusrtucontroller.h"

#include "modbussettings.h"

#include <QCoreApplication>
#include <QSettings>
#include <QStandardPaths>
#include <QtTest>

namespace {

// 用 Core 的 CRC 实现补尾部校验，使用例专注于响应映射而不是手工抄写 CRC。
QByteArray rtuFrame(const QByteArray &body)
{
    QByteArray frame = body;
    const quint16 crc = PowerComm::Modbus::RtuCodec::calculateCrc(frame);
    frame.append(static_cast<char>(crc & 0xff));
    frame.append(static_cast<char>((crc >> 8) & 0xff));
    return frame;
}

} // namespace

class ModbusRtuControllerTest : public QObject
{
    Q_OBJECT

private slots:
    void startsWithoutFabricatedLiveData();
    void encodesEditedParametersWithCrc();
    void onlyAllowsReadRequestsToPoll();
    void reassemblesAndMapsResponse();
    void prefersRecoveredValidFrameOverRejectedCandidates();
    void normalizesWriteSingleQuantity();
    void mapsProtocolAddressInResponseDetails();
    void clearsStaleResponseOnTimeout();
    void reportsExceptionResponse();
    void decodesWriteSingleRegisterEcho();
    void remembersRtuConnectionSettings();
    void reopeningSeparatesLogSessions();
    void explicitAddressAndCustomDecode();
    void persistsNamedRequest();
    void writeRequiresPreparedConfirmation();
};

void ModbusRtuControllerTest::reopeningSeparatesLogSessions()
{
    ModbusRtuController controller;
    controller.updateTransportState(true);
    const QString firstSession = controller.m_logSessionId;
    QVERIFY(!firstSession.isEmpty());
    controller.updateTransportState(true);
    QCOMPARE(controller.m_logSessionId, firstSession);
    const QByteArray raw = QByteArray::fromHex("010304000a01025a60");
    controller.appendRequestLog(controller.selectedRequest(), raw, QStringLiteral("request-1"));
    controller.updateTransportState(false);
    controller.appendConnectionEvent(QStringLiteral("closed"));
    controller.updateTransportState(true);
    QVERIFY(controller.m_logSessionId != firstSession);
    controller.appendRequestLog(controller.selectedRequest(), raw, QStringLiteral("request-2"));
    QTRY_COMPARE(controller.logController()->frameTotalCount(), 2);
    controller.logController()->setSessionFilter(firstSession);
    QCOMPARE(controller.logController()->frameCount(), 1);
    const auto frames = controller.logController()->frameModelObject()->visibleRecords();
    QCOMPARE(frames.first().sessionId, firstSession);
    QTRY_COMPARE(controller.logController()->eventTotalCount(), 3);
    QCOMPARE(controller.logController()->eventCount(), 2);
}

void ModbusRtuControllerTest::startsWithoutFabricatedLiveData()
{
    ModbusRtuController controller;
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

void ModbusRtuControllerTest::encodesEditedParametersWithCrc()
{
    ModbusRtuController controller;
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

void ModbusRtuControllerTest::onlyAllowsReadRequestsToPoll()
{
    ModbusRtuController controller;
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

void ModbusRtuControllerTest::reassemblesAndMapsResponse()
{
    ModbusRtuController controller;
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
    // 未选择串口时通道标识也必须有效，否则通信日志会静默丢弃记录。
    QTRY_COMPARE(controller.logController()->frameTotalCount(), 1);
    QTRY_COMPARE(controller.logController()->eventTotalCount(), 1);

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

void ModbusRtuControllerTest::prefersRecoveredValidFrameOverRejectedCandidates()
{
    ModbusRtuController controller;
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

void ModbusRtuControllerTest::normalizesWriteSingleQuantity()
{
    ModbusRtuController controller;
    // 写单个寄存器只编码一个值，界面数量必须收敛，否则副标题与请求日志会声称写了 5 个。
    QVERIFY(controller.updateSelectedRequest(1, QStringLiteral("06"),
                                             QStringLiteral("40001"), 5,
                                             QStringLiteral("1")));
    QCOMPARE(controller.selectedRequest().value(QStringLiteral("quantity")).toInt(), 1);
    QVERIFY(controller.selectedRequest().value(QStringLiteral("subtitle")).toString()
                .endsWith(QStringLiteral("1 个")));
    QCOMPARE(controller.requestPreviewHex(1, QStringLiteral("06"), QStringLiteral("40001"), 5,
                                          QStringLiteral("1")),
             QStringLiteral("010600000001480A"));

    // 读请求的数量仍然按用户输入编码。
    QVERIFY(controller.updateSelectedRequest(1, QStringLiteral("03"),
                                             QStringLiteral("40001"), 5, QString()));
    QCOMPARE(controller.selectedRequest().value(QStringLiteral("quantity")).toInt(), 5);
}

void ModbusRtuControllerTest::mapsProtocolAddressInResponseDetails()
{
    ModbusRtuController controller;
    QVERIFY(controller.updateSelectedRequest(1, QStringLiteral("03"),
                                             QStringLiteral("40009"), 2, QString()));
    controller.m_pendingRequest = controller.selectedRequest();
    controller.m_sending = true;
    controller.handleSerialBytes(rtuFrame(QByteArray::fromHex("010304006400c8")));

    QCOMPARE(controller.responseRows().size(), 2);
    const QVariantMap first = controller.responseRows().at(0).toMap();
    QCOMPARE(first.value(QStringLiteral("address")).toString(), QStringLiteral("40009"));
    QCOMPARE(first.value(QStringLiteral("protocolAddress")).toInt(), 8);
    QVERIFY(first.value(QStringLiteral("protocolAddressText")).toString()
                .contains(QStringLiteral("8（从 40001 起）")));
    const QVariantMap second = controller.responseRows().at(1).toMap();
    QCOMPARE(second.value(QStringLiteral("address")).toString(), QStringLiteral("40010"));
    QCOMPARE(second.value(QStringLiteral("protocolAddress")).toInt(), 9);
}

void ModbusRtuControllerTest::clearsStaleResponseOnTimeout()
{
    ModbusRtuController controller;
    QVERIFY(controller.updateSelectedRequest(1, QStringLiteral("03"),
                                             QStringLiteral("40001"), 2, QString()));
    controller.m_pendingRequest = controller.selectedRequest();
    controller.m_sending = true;
    controller.handleSerialBytes(QByteArray::fromHex("010304000a01025a60"));
    QCOMPARE(controller.responseRows().size(), 2);
    QCOMPARE(controller.receivedFrameCount(), 1);

    // 下一轮请求超时后，上一轮的响应不能继续冒充本轮结果。
    controller.m_pendingRequest = controller.selectedRequest();
    controller.m_sending = true;
    controller.m_responseTimer.start();
    QTest::qWait(1200);

    QVERIFY(!controller.sending());
    QVERIFY(controller.responseRows().isEmpty());
    QVERIFY(controller.lastReceivedHex().isEmpty());
    QVERIFY(controller.statusText().contains(QStringLiteral("超时")));
    QCOMPARE(controller.receivedFrameCount(), 1);
}

void ModbusRtuControllerTest::reportsExceptionResponse()
{
    ModbusRtuController controller;
    QVERIFY(controller.updateSelectedRequest(1, QStringLiteral("03"),
                                             QStringLiteral("40001"), 1, QString()));
    controller.m_pendingRequest = controller.selectedRequest();
    controller.m_pendingCorrelationId = QStringLiteral("test-exception");
    controller.m_sending = true;

    controller.handleSerialBytes(rtuFrame(QByteArray::fromHex("018302")));

    QCOMPARE(controller.receivedFrameCount(), 1);
    QVERIFY(controller.responseRows().isEmpty());
    QVERIFY2(controller.statusText().contains(QStringLiteral("0x02")),
             qPrintable(controller.statusText()));
    QVERIFY(!controller.sending());
    QTRY_COMPARE(controller.logController()->eventTotalCount(), 1);
}

void ModbusRtuControllerTest::decodesWriteSingleRegisterEcho()
{
    ModbusRtuController controller;
    QVERIFY(controller.updateSelectedRequest(1, QStringLiteral("06"),
                                             QStringLiteral("40001"), 1,
                                             QStringLiteral("0x00FF")));
    controller.m_pendingRequest = controller.selectedRequest();
    controller.m_sending = true;

    controller.handleSerialBytes(rtuFrame(QByteArray::fromHex("0106000000ff")));

    QCOMPARE(controller.responseRows().size(), 1);
    const QVariantMap row = controller.responseRows().at(0).toMap();
    QCOMPARE(row.value(QStringLiteral("address")).toString(), QStringLiteral("40001"));
    QCOMPARE(row.value(QStringLiteral("protocolAddress")).toInt(), 0);
    QCOMPARE(row.value(QStringLiteral("rawValue")).toString(), QStringLiteral("255"));
    QCOMPARE(row.value(QStringLiteral("rawBytes")).toString(), QStringLiteral("00 FF"));
    QCOMPARE(row.value(QStringLiteral("status")).toString(), QStringLiteral("写入确认"));
    QVERIFY(!controller.sending());
    QTRY_COMPARE(controller.logController()->frameTotalCount(), 1);
}

void ModbusRtuControllerTest::remembersRtuConnectionSettings()
{
    ModbusShared::RtuConnectionSettings settings;
    settings.portName = QStringLiteral("POWERCOMMTOOLS_TEST_COM9");
    settings.baudRate = 19200;
    settings.frameFormat = QStringLiteral("8-E-1");
    settings.rs485Mode = true;
    QVERIFY(ModbusShared::saveRtuConnectionSettings(settings));

    const ModbusShared::RtuConnectionSettings loaded =
        ModbusShared::loadRtuConnectionSettings();
    QCOMPARE(loaded.portName, settings.portName);
    QCOMPARE(loaded.baudRate, 19200);
    QCOMPARE(loaded.frameFormat, QStringLiteral("8-E-1"));
    QVERIFY(loaded.rs485Mode);

    // 恢复默认，避免影响后续用例的默认串口参数。
    QVERIFY(ModbusShared::saveRtuConnectionSettings(ModbusShared::RtuConnectionSettings{}));
    const ModbusShared::RtuConnectionSettings cleared =
        ModbusShared::loadRtuConnectionSettings();
    QVERIFY(cleared.portName.isEmpty());
    QCOMPARE(cleared.baudRate, 9600);
    QCOMPARE(cleared.frameFormat, QStringLiteral("8-N-1"));
    QVERIFY(!cleared.rs485Mode);
}

void ModbusRtuControllerTest::explicitAddressAndCustomDecode()
{
    ModbusRtuController controller;
    // Same numeric input has two different meanings, and mode is never inferred.
    QVERIFY(controller.configureRequest(1, "03", "40001", 2, "", false,
                                        "Float32", "CDAB", 2.0));
    QCOMPARE(controller.selectedRequest().value(QStringLiteral("requestBytes")).toByteArray().mid(2, 2),
             QByteArray::fromHex("9c41"));
    QVERIFY(!controller.configureRequest(1, "03", "5", 2, "", true,
                                         "Float32", "CDAB", 2.0));
    QVERIFY(!controller.configureRequest(1, "03", "40001", 3, "", true,
                                         "Float32", "CDAB", 2.0));
    QVERIFY(controller.configureRequest(1, "03", "40001", 2, "", true,
                                        "Float32", "CDAB", 2.0));
    QCOMPARE(controller.selectedRequest().value(QStringLiteral("requestBytes")).toByteArray().mid(2, 2),
             QByteArray::fromHex("0000"));
    controller.m_pendingRequest = controller.selectedRequest();
    controller.m_sending = true;
    controller.handleSerialBytes(rtuFrame(QByteArray::fromHex("01030400004148")));
    QCOMPARE(controller.responseRows().size(), 1);
    const auto row = controller.responseRows().first().toMap();
    QCOMPARE(row.value(QStringLiteral("dataType")).toString(), QStringLiteral("Float32"));
    QCOMPARE(row.value(QStringLiteral("byteOrder")).toString(), QStringLiteral("CDAB"));
    QCOMPARE(row.value(QStringLiteral("parsedValue")).toString(), QStringLiteral("25"));
    QCOMPARE(row.value(QStringLiteral("rawBytes")).toString(), QStringLiteral("00 00 41 48"));
    QCOMPARE(row.value(QStringLiteral("unit")).toString(), QStringLiteral("—"));
}

void ModbusRtuControllerTest::persistsNamedRequest()
{
    const auto group = QStringLiteral("protocols/modbus/rturequests");
    QSettings().remove(group);
    ModbusRtuController editor;
    editor.addRequest();
    QVERIFY(editor.configureRequest(7, "04", "12", 2, "", false,
                                    "Int32", "DCBA", 0.1));
    QVERIFY(!editor.saveRequests(QStringLiteral("读取三相电压")));
    QVERIFY(editor.saveRequests(QStringLiteral("试验表计")));
    ModbusRtuController restart;
    QSettings().remove(group);
    restart.selectRequestByName(QStringLiteral("试验表计"));
    const auto request = restart.selectedRequest();
    QCOMPARE(request.value(QStringLiteral("name")).toString(), QStringLiteral("试验表计"));
    QCOMPARE(request.value(QStringLiteral("slave")).toInt(), 7);
    QCOMPARE(request.value(QStringLiteral("reference")).toBool(), false);
    QCOMPARE(request.value(QStringLiteral("startAddress")).toString(), QStringLiteral("12"));
    QCOMPARE(request.value(QStringLiteral("dataType")).toString(), QStringLiteral("Int32"));
    QCOMPARE(request.value(QStringLiteral("order")).toString(), QStringLiteral("DCBA"));
    QCOMPARE(request.value(QStringLiteral("scale")).toDouble(), 0.1);
    QVERIFY(!restart.pollingReady());
}

void ModbusRtuControllerTest::writeRequiresPreparedConfirmation()
{
    ModbusRtuController controller;
    QCOMPARE(controller.prepareWrite(), QString());
    QVERIFY(controller.configureRequest(7, "06", "12", 1, "0x0102", false,
                                        "UInt16", "ABCD", 1.0));
    // Fake only the frontend state; no serial device is opened.
    controller.updateTransportState(true);
    const auto previousStatus = controller.statusText();
    controller.sendRequest();
    QCOMPARE(controller.statusText(), previousStatus);
    QVERIFY(controller.m_confirmedWrite.isEmpty());
    const auto summary = controller.prepareWrite();
    QVERIFY(summary.contains(QStringLiteral("从站 7")));
    QVERIFY(summary.contains(QStringLiteral("报文偏移 12")));
    QVERIFY(summary.contains(QStringLiteral("0x0102")));
    controller.updateTransportState(false);
    controller.updateTransportState(true);
    controller.sendPreparedWrite();
    QCOMPARE(controller.statusText(), previousStatus);
    QVERIFY(controller.m_confirmedWrite.isEmpty());
    QVERIFY(!controller.sending());
}

int main(int argc, char *argv[])
{
    // 超时用例依赖真实定时器与事件循环，因此显式创建 QCoreApplication；
    // 设置服务改为临时目录中的 INI 并配独立组织/应用名，避免读写开发机的真实配置。
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTest"));
    QCoreApplication::setApplicationName(QStringLiteral("ModbusRtuControllerTest"));
    QStandardPaths::setTestModeEnabled(true);
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope,
                       QStandardPaths::writableLocation(QStandardPaths::TempLocation));
    ModbusRtuControllerTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstmodbusrtucontroller.moc"
