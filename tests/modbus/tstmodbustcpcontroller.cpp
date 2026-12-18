#include "modbustcpcontroller.h"
#include "modbuspresentation.h"

#include <powercomm/modbus/modbustcpserver.h>

#include <QCoreApplication>
#include <QHostAddress>
#include <QSettings>
#include <QStandardPaths>
#include <QTcpServer>
#include <QtTest>

namespace {

// 测试用从站：按请求回显/生成响应，可切换为"收到但不回复"以覆盖超时路径。
class TestSlave : public QObject
{
public:
    explicit TestSlave(QObject *parent = nullptr) : QObject(parent)
    {
        QObject::connect(&m_server, &PowerComm::Modbus::TcpServer::requestReceived, this,
                         [this](quint64 sessionId,
                                const PowerComm::Modbus::TcpRequest &request) {
            ++m_requestCount;
            if (m_silent)
                return;
            PowerComm::Modbus::TcpResponse response;
            response.transactionId = request.transactionId;
            response.unitId = request.unitId;
            response.function = request.function;
            response.startAddress = request.startAddress;
            if (m_exceptionCode != 0) {
                response.exception = true;
                response.exceptionCode = m_exceptionCode;
            } else if (request.function
                           == PowerComm::Modbus::FunctionCode::ReadHoldingRegisters
                       || request.function
                           == PowerComm::Modbus::FunctionCode::ReadInputRegisters) {
                response.quantity = request.quantity;
                for (quint16 index = 0; index < request.quantity; ++index)
                    response.values.append(quint16(m_registerBase + index));
            } else if (request.function
                       == PowerComm::Modbus::FunctionCode::WriteSingleRegister) {
                response.quantity = 1;
                response.values.append(request.values.value(0));
            } else {
                response.quantity = request.quantity;
            }
            m_server.sendResponse(sessionId, response);
        });
    }

    bool start(quint16 port)
    {
        PowerComm::Modbus::TcpServerOptions options;
        options.listenAddress = QStringLiteral("127.0.0.1");
        options.port = port;
        return m_server.start(options).isSuccess();
    }

    void stop() { m_server.stop(); }
    int requestCount() const { return m_requestCount; }
    void setSilent(bool silent) { m_silent = silent; }
    void setExceptionCode(quint8 code) { m_exceptionCode = code; }

private:
    PowerComm::Modbus::TcpServer m_server;
    int m_requestCount = 0;
    quint16 m_registerBase = 1000;
    bool m_silent = false;
    quint8 m_exceptionCode = 0;
};

quint16 reserveFreePort()
{
    QTcpServer probe;
    if (!probe.listen(QHostAddress::LocalHost))
        return 0;
    const quint16 port = probe.serverPort();
    probe.close();
    return port;
}

void clearModbusSettings()
{
    QSettings settings;
    settings.remove(QStringLiteral("protocols/modbus/tcp"));
    settings.remove(QStringLiteral("protocols/modbus/tcprequests"));
    settings.remove(QStringLiteral("protocols/modbus/rtu"));
    settings.sync();
}

} // namespace

class ModbusTcpControllerTest : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanupTestCase();

    void startsDisconnectedWithoutFabricatedData();
    void selectionKeepsTransactionPreviewInSync();
    void validatesConfigurationAndAddressMapping();
    void keepsAddressConventionsAndStoredDecodingUnambiguous();
    void exchangesReadRequestsWithServer();
    void exchangesWriteRequestAndRejectsPolling();
    void reportsExceptionAndTimeout();
};

void ModbusTcpControllerTest::init()
{
    // 连接配置会持久化到统一设置服务；每个用例都从干净状态开始，避免相互影响。
    clearModbusSettings();
}

void ModbusTcpControllerTest::cleanupTestCase()
{
    clearModbusSettings();
}

void ModbusTcpControllerTest::startsDisconnectedWithoutFabricatedData()
{
    ModbusTcpController controller;
    QVERIFY(!controller.connected());
    QVERIFY(!controller.connecting());
    QVERIFY(!controller.sending());
    QCOMPARE(controller.requests().size(), 4);
    QVERIFY(controller.responseRows().isEmpty());
    QCOMPARE(controller.requestCount(), 0);
    QCOMPARE(controller.exceptionCount(), 0);
    QCOMPARE(controller.logController()->protocolDisplayName(), QStringLiteral("Modbus TCP"));
    QCOMPARE(controller.logController()->eventTotalCount(), 0);
    QCOMPARE(controller.logController()->frameTotalCount(), 0);

    const QVariantMap request = controller.selectedRequest();
    QCOMPARE(request.value(QStringLiteral("startAddress")).toString(), QStringLiteral("40001"));
    QCOMPARE(request.value(QStringLiteral("pduOffset")).toInt(), 0);

    // 未发送时只允许存在"预览"，不得伪造事务 ID 或响应数据。
    const QVariantMap detail = controller.transactionDetail();
    QVERIFY(detail.value(QStringLiteral("txPreview")).toBool());
    QVERIFY(detail.value(QStringLiteral("transactionId")).toString().contains(QStringLiteral("未发送")));
    QVERIFY(detail.value(QStringLiteral("rxHex")).toString().isEmpty());
    QCOMPARE(detail.value(QStringLiteral("rxBytes")).toInt(), 0);
    QCOMPARE(detail.value(QStringLiteral("txBytes")).toInt(), 12);
    QVERIFY(detail.value(QStringLiteral("txHex")).toString().contains(QStringLiteral("03 00 00 00 08")));

    for (const QVariant &entry : controller.requests()) {
        const QVariantMap map = entry.toMap();
        QVERIFY(!map.value(QStringLiteral("name")).toString().isEmpty());
        QVERIFY(map.value(QStringLiteral("pduOffset")).toInt() >= 0);
        QVERIFY(map.value(QStringLiteral("quantity")).toInt() >= 1);
    }
}

void ModbusTcpControllerTest::selectionKeepsTransactionPreviewInSync()
{
    ModbusTcpController controller;
    controller.selectRequestByName(QStringLiteral("写入单个寄存器"));
    QCOMPARE(controller.selectedRequest().value(QStringLiteral("functionCode")).toString(),
             QStringLiteral("06"));
    const QVariantMap detail = controller.transactionDetail();
    QVERIFY(detail.value(QStringLiteral("function")).toString().startsWith(QStringLiteral("0x06")));
    QVERIFY(detail.value(QStringLiteral("txHex")).toString().contains(QStringLiteral("06 00 00 00 00")));
    QCOMPARE(detail.value(QStringLiteral("txBytes")).toInt(), 12);
    QVERIFY(controller.responseRows().isEmpty());

    controller.selectRequestByName(QStringLiteral("读取输入寄存器"));
    QCOMPARE(controller.selectedRequest().value(QStringLiteral("pduOffset")).toInt(), 0);
    QCOMPARE(controller.selectedRequest().value(QStringLiteral("startAddress")).toString(),
             QStringLiteral("30001"));
}

void ModbusTcpControllerTest::validatesConfigurationAndAddressMapping()
{
    ModbusTcpController controller;
    controller.setPort(70000);
    controller.setUnitId(256);
    QCOMPARE(controller.port(), 502);
    QCOMPARE(controller.unitId(), 1);
    controller.setHost(QStringLiteral(" 127.0.0.1 "));
    controller.setPort(1502);
    controller.setUnitId(7);
    QCOMPARE(controller.host(), QStringLiteral("127.0.0.1"));
    QCOMPARE(controller.port(), 1502);
    QCOMPARE(controller.unitId(), 7);

    QVERIFY(controller.saveSelectedRequest(QStringLiteral("04"), QStringLiteral("30005"), 2, QString()));
    QCOMPARE(controller.selectedRequest().value(QStringLiteral("pduOffset")).toInt(), 4);
    QVERIFY(controller.transactionDetail().value(QStringLiteral("txHex")).toString()
                .contains(QStringLiteral("04 00 04 00 02")));

    QVERIFY(!controller.saveSelectedRequest(QStringLiteral("03"), QStringLiteral("bad"), 0, QString()));
    QVERIFY(controller.statusText().contains(QStringLiteral("地址")));
    QVERIFY(!controller.saveSelectedRequest(QStringLiteral("99"), QStringLiteral("40001"), 1, QString()));
    QVERIFY(controller.statusText().contains(QStringLiteral("仅支持功能码")));

    // 写多个寄存器时值数量必须与数量一致，由 Core 校验后回传错误。
    QVERIFY(!controller.saveSelectedRequest(QStringLiteral("10"), QStringLiteral("40100"), 2,
                                           QStringLiteral("1")));
    QVERIFY(controller.statusText().contains(QStringLiteral("数量")));
}

void ModbusTcpControllerTest::keepsAddressConventionsAndStoredDecodingUnambiguous()
{
    ModbusTcpController controller;
    const auto text = QStringLiteral("40003");
    QCOMPARE(controller.previewOffset(QStringLiteral("03"), text, true), 2);
    QCOMPARE(controller.previewOffset(QStringLiteral("03"), text, false), 40003);
    QCOMPARE(controller.previewOffset(QStringLiteral("03"), QStringLiteral("39999"), true), -1);
    QCOMPARE(controller.previewOffset(QStringLiteral("04"), QStringLiteral("30001"), true), 0);
    QCOMPARE(controller.previewOffset(QStringLiteral("03"), QStringLiteral("65535"), false), 65535);

    const auto f32 = QStringLiteral("Float32");
    QCOMPARE(ModbusShared::decodeRegisters(0x42f6, 0x8000, f32, QStringLiteral("ABCD"), 1),
             QStringLiteral("123.25"));
    QCOMPARE(ModbusShared::decodeRegisters(0x8000, 0x42f6, f32, QStringLiteral("CDAB"), 2),
             QStringLiteral("246.5"));
    QCOMPARE(ModbusShared::decodeRegisters(0xf642, 0x0080, f32, QStringLiteral("BADC"), 1),
             QStringLiteral("123.25"));
    QCOMPARE(ModbusShared::decodeRegisters(0x0080, 0xf642, f32, QStringLiteral("DCBA"), 1),
             QStringLiteral("123.25"));
    QCOMPARE(ModbusShared::decodeRegisters(0xffff, 0xffff, QStringLiteral("Int32"),
                                           QStringLiteral("ABCD"), 0.1), QStringLiteral("-0.1"));
    QCOMPARE(ModbusShared::decodeRegisters(0x7f80, 0, f32, QStringLiteral("ABCD"), 1),
             QStringLiteral("—"));

    QVERIFY(controller.applyRequestEditor(QStringLiteral("03"), text, QStringLiteral("2"),
        QString(), false, f32, QStringLiteral("CDAB"), QStringLiteral("0.5")));
    QVERIFY(controller.saveRequestTemplates());
    ModbusTcpController restored;
    const QVariantMap request = restored.selectedRequest();
    QCOMPARE(request.value(QStringLiteral("startAddress")).toString(), text);
    QCOMPARE(request.value(QStringLiteral("pduOffset")).toInt(), 40003);
    QCOMPARE(request.value(QStringLiteral("reference")).toBool(), false);
    QCOMPARE(request.value(QStringLiteral("byteOrder")).toString(), QStringLiteral("CDAB"));
    QCOMPARE(request.value(QStringLiteral("scale")).toDouble(), 0.5);
}

void ModbusTcpControllerTest::exchangesReadRequestsWithServer()
{
    const quint16 port = reserveFreePort();
    QVERIFY(port != 0);
    TestSlave slave;
    QVERIFY(slave.start(port));

    ModbusTcpController controller;
    controller.setHost(QStringLiteral("127.0.0.1"));
    controller.setPort(port);
    controller.setUnitId(7);
    QVERIFY(controller.saveConfiguration());
    controller.toggleConnection();
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 3000);

    controller.selectRequestByName(QStringLiteral("读取保持寄存器"));
    QVERIFY(controller.saveSelectedRequest(QStringLiteral("03"), QStringLiteral("40001"), 2, QString()));
    QVERIFY(controller.transactionDetail().value(QStringLiteral("txPreview")).toBool());
    controller.sendRequest();
    QVERIFY(controller.sending());
    QTRY_VERIFY_WITH_TIMEOUT(!controller.sending(), 3000);

    QCOMPARE(controller.requestCount(), 1);
    QCOMPARE(controller.exceptionCount(), 0);
    QCOMPARE(slave.requestCount(), 1);
    QCOMPARE(controller.responseRows().size(), 2);
    const QVariantMap first = controller.responseRows().at(0).toMap();
    QCOMPARE(first.value(QStringLiteral("address")).toString(), QStringLiteral("40001"));
    QCOMPARE(first.value(QStringLiteral("hexValue")).toString(), QStringLiteral("0x03E8"));
    QCOMPARE(first.value(QStringLiteral("unsignedValue")).toString(), QStringLiteral("1000"));
    QCOMPARE(controller.responseRows().at(1).toMap().value(QStringLiteral("address")).toString(),
             QStringLiteral("40002"));

    const QVariantMap detail = controller.transactionDetail();
    QVERIFY(!detail.value(QStringLiteral("txPreview")).toBool());
    QVERIFY(!detail.value(QStringLiteral("transactionId")).toString().contains(QStringLiteral("未发送")));
    QCOMPARE(detail.value(QStringLiteral("txBytes")).toInt(), 12);
    QCOMPARE(detail.value(QStringLiteral("rxBytes")).toInt(), 13);
    QVERIFY(!detail.value(QStringLiteral("rxHex")).toString().isEmpty());
    QVERIFY(detail.value(QStringLiteral("elapsed")).toString().contains(QStringLiteral("ms")));
    QVERIFY(controller.statusText().contains(QStringLiteral("响应")));
    QTRY_COMPARE_WITH_TIMEOUT(controller.logController()->frameTotalCount(), 2, 1000);
    QVERIFY(controller.logController()->eventTotalCount() >= 3);
    const QString firstSession = controller.logController()->frameModelObject()->visibleRecords().first().sessionId;
    QVERIFY(!firstSession.isEmpty());
    controller.toggleConnection();
    QTRY_VERIFY(!controller.connected());
    controller.toggleConnection();
    QTRY_VERIFY(controller.connected());
    controller.sendRequest();
    QTRY_VERIFY(!controller.sending());
    QTRY_COMPARE(controller.logController()->frameTotalCount(), 4);
    const auto frames = controller.logController()->frameModelObject()->visibleRecords();
    QCOMPARE(frames.at(1).sessionId, firstSession);
    QVERIFY(!frames.at(2).sessionId.isEmpty());
    QVERIFY(frames.at(2).sessionId != firstSession);
    QCOMPARE(frames.at(2).sessionId, frames.at(3).sessionId);
    controller.logController()->setSessionFilter(firstSession);
    QCOMPARE(controller.logController()->frameCount(), 2);
    controller.logController()->setSessionFilter({});
    // 远端掉线后的自动重连同样必须创建新会话，而不是仅覆盖手动开关路径。
    const QString secondSession = frames.at(2).sessionId;
    slave.stop();
    QTRY_VERIFY(!controller.connected());
    QVERIFY(slave.start(port));
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 5000);
    controller.sendRequest();
    QTRY_VERIFY(!controller.sending());
    QTRY_COMPARE(controller.logController()->frameTotalCount(), 6);
    const auto reconnectedFrames = controller.logController()->frameModelObject()->visibleRecords();
    QVERIFY(reconnectedFrames.last().sessionId != firstSession);
    QVERIFY(reconnectedFrames.last().sessionId != secondSession);
    controller.logController()->setSessionFilter(secondSession);
    QCOMPARE(controller.logController()->frameCount(), 2);
}

void ModbusTcpControllerTest::exchangesWriteRequestAndRejectsPolling()
{
    const quint16 port = reserveFreePort();
    QVERIFY(port != 0);
    TestSlave slave;
    QVERIFY(slave.start(port));

    ModbusTcpController controller;
    controller.setHost(QStringLiteral("127.0.0.1"));
    controller.setPort(port);
    controller.toggleConnection();
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 3000);

    controller.selectRequestByName(QStringLiteral("写入单个寄存器"));
    QVERIFY(controller.saveSelectedRequest(QStringLiteral("06"), QStringLiteral("40001"), 5,
                                           QStringLiteral("0x00FF")));
    // 写单个寄存器固定 1 个，界面数量必须收敛到实际报文。
    QCOMPARE(controller.selectedRequest().value(QStringLiteral("quantity")).toInt(), 1);
    // 写请求不允许进入自动轮询。
    QVERIFY(!controller.sendPollingRequest());
    QVERIFY(controller.statusText().contains(QStringLiteral("03/04")));

    controller.sendRequest();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.sending(), 3000);
    QCOMPARE(controller.responseRows().size(), 1);
    QCOMPARE(controller.responseRows().at(0).toMap().value(QStringLiteral("hexValue")).toString(),
             QStringLiteral("0x00FF"));
    QCOMPARE(controller.responseRows().at(0).toMap().value(QStringLiteral("address")).toString(),
             QStringLiteral("40001"));

    // 读请求可以自动轮询。
    controller.selectRequestByName(QStringLiteral("读取保持寄存器"));
    QVERIFY(controller.sendPollingRequest());
}

void ModbusTcpControllerTest::reportsExceptionAndTimeout()
{
    const quint16 port = reserveFreePort();
    QVERIFY(port != 0);
    TestSlave slave;
    QVERIFY(slave.start(port));

    ModbusTcpController controller;
    controller.setHost(QStringLiteral("127.0.0.1"));
    controller.setPort(port);
    controller.toggleConnection();
    QTRY_VERIFY_WITH_TIMEOUT(controller.connected(), 3000);

    slave.setExceptionCode(0x02);
    controller.sendRequest();
    QTRY_VERIFY_WITH_TIMEOUT(!controller.sending(), 3000);
    QCOMPARE(controller.exceptionCount(), 1);
    QVERIFY(controller.responseRows().isEmpty());
    QVERIFY(controller.transactionDetail().value(QStringLiteral("exceptionText")).toString()
                .contains(QStringLiteral("0x02")));
    QVERIFY(controller.statusText().contains(QStringLiteral("异常")));

    // 从站收到请求但不回复：客户端必须在请求超时后结算，且不留假响应。
    slave.setExceptionCode(0);
    slave.setSilent(true);
    const int sentBefore = controller.requestCount();
    controller.sendRequest();
    QVERIFY(controller.sending());
    QTRY_VERIFY_WITH_TIMEOUT(!controller.sending(), 6000);
    QCOMPARE(controller.requestCount(), sentBefore + 1);
    QVERIFY(controller.responseRows().isEmpty());
    QVERIFY(controller.statusText().contains(QStringLiteral("失败")));
    QVERIFY(controller.transactionDetail().value(QStringLiteral("rxHex")).toString().isEmpty());

    slave.stop();
}

int main(int argc, char *argv[])
{
    // 统一设置服务使用默认 QSettings；测试改为临时目录中的 INI 并配独立组织/应用名，
    // 既验证持久化又不读写开发机的真实配置。
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTest"));
    QCoreApplication::setApplicationName(QStringLiteral("ModbusTcpControllerTest"));
    QStandardPaths::setTestModeEnabled(true);
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope,
                       QStandardPaths::writableLocation(QStandardPaths::TempLocation));
    ModbusTcpControllerTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstmodbustcpcontroller.moc"
