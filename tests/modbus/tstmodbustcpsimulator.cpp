#include "modbustcpsimulator.h"

#include <QHostAddress>
#include <QSettings>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>

using PowerComm::Modbus::FunctionCode;
using PowerComm::Modbus::TcpCodec;
using PowerComm::Modbus::TcpRequest;
using PowerComm::Modbus::TcpResponse;

namespace {
int freePort()
{
    QTcpServer listener;
    return listener.listen(QHostAddress::LocalHost) ? int(listener.serverPort()) : 0;
}

class LocalMaster
{
public:
    QTcpSocket socket;
    quint16 transaction = 0;

    bool run(FunctionCode function, quint16 start, quint16 quantity, quint8 unit,
             TcpResponse &response, const QVector<quint16> &values = {})
    {
        TcpRequest request;
        request.transactionId = ++transaction;
        request.unitId = unit;
        request.function = function;
        request.startAddress = start;
        request.quantity = quantity;
        request.values = values;
        const auto bytes = TcpCodec::encodeRequest(request);
        if (!bytes || socket.write(bytes.value()) != bytes.value().size())
            return false;
        PowerComm::Modbus::TcpStreamParser parser;
        QList<QByteArray> frames;
        const auto finished = QTest::qWaitFor([&] {
            frames = parser.appendData(socket.readAll());
            return !frames.isEmpty();
        }, 1500);
        if (!finished || frames.size() != 1)
            return false;
        const auto decoded = TcpCodec::decodeResponse(frames.first(), request);
        if (!decoded)
            return false;
        response = decoded.value();
        return true;
    }
};
}

class ModbusTcpSimulatorTest : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase();
    void init();
    void representsAllFourBanksAndChangesVoltage();
    void writesRequireOptInAndNeverPartiallyChangeRows();
    void validatesSettingsAndRestoresTemplateWithoutListening();
    void periodicChangeStopsAfterManualEditOrStop();
private:
    QTemporaryDir m_settings;
};

void ModbusTcpSimulatorTest::initTestCase()
{
    QVERIFY(m_settings.isValid());
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTests"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_settings.path());
}

void ModbusTcpSimulatorTest::init()
{
    QSettings settings;
    settings.clear();
    settings.sync();
}

void ModbusTcpSimulatorTest::representsAllFourBanksAndChangesVoltage()
{
    ModbusTcpSimulator simulator;
    const int port = freePort();
    QVERIFY(port > 0);
    QVERIFY(!simulator.running());
    QVERIFY(simulator.start(QString::number(port), QStringLiteral("7"), false));
    LocalMaster master;
    master.socket.connectToHost(QHostAddress::LocalHost, quint16(port));
    QTRY_COMPARE(simulator.connectedClients(), 1);

    TcpResponse response;
    QVERIFY(master.run(FunctionCode::ReadHoldingRegisters, 0, 2, 7, response));
    QCOMPARE(response.values, (QVector<quint16>{0x4366, 0x8000})); // 230.5f
    QVERIFY(simulator.editPoint(0, QStringLiteral("250.25")));
    QVERIFY(master.run(FunctionCode::ReadHoldingRegisters, 0, 2, 7, response));
    QCOMPARE(response.values, (QVector<quint16>{0x437a, 0x4000})); // 250.25f
    QVERIFY(master.run(FunctionCode::ReadInputRegisters, 0, 2, 7, response));
    QCOMPARE(response.values, (QVector<quint16>{387, 24}));
    QVERIFY(master.run(FunctionCode::ReadCoils, 0, 2, 7, response));
    QCOMPARE(response.values, (QVector<quint16>{0, 0}));
    QVERIFY(master.run(FunctionCode::ReadDiscreteInputs, 0, 2, 7, response));
    QCOMPARE(response.values, (QVector<quint16>{0, 1}));

    QVERIFY(master.run(FunctionCode::ReadHoldingRegisters, 4, 2, 7, response));
    QVERIFY(response.exception);
    QCOMPARE(response.exceptionCode, 2);
    QVERIFY(master.run(FunctionCode::ReadHoldingRegisters, 0, 1, 8, response));
    QVERIFY(response.exception);
    QCOMPARE(response.exceptionCode, 11);
    QTRY_COMPARE(simulator.logController()->frameTotalCount(), 14);

    simulator.stop();
    QTRY_COMPARE(master.socket.state(), QAbstractSocket::UnconnectedState);
    QCOMPARE(simulator.connectedClients(), 0);
    QVERIFY(!simulator.running());
}

void ModbusTcpSimulatorTest::writesRequireOptInAndNeverPartiallyChangeRows()
{
    ModbusTcpSimulator simulator;
    const int port = freePort();
    QVERIFY(simulator.start(QString::number(port), QStringLiteral("1"), false));
    LocalMaster master;
    master.socket.connectToHost(QHostAddress::LocalHost, quint16(port));
    QTRY_COMPARE(simulator.connectedClients(), 1);

    TcpResponse response;
    QVERIFY(master.run(FunctionCode::WriteSingleRegister, 4, 1, 1, response, {500}));
    QCOMPARE(response.exceptionCode, 1);
    QVERIFY(master.run(FunctionCode::ReadHoldingRegisters, 4, 1, 1, response));
    QCOMPARE(response.values, QVector<quint16>{1750});

    simulator.stop();
    QTRY_COMPARE(master.socket.state(), QAbstractSocket::UnconnectedState);
    QVERIFY(simulator.start(QString::number(port), QStringLiteral("1"), true));
    master.socket.connectToHost(QHostAddress::LocalHost, quint16(port));
    QTRY_COMPARE(simulator.connectedClients(), 1);

    QVERIFY(master.run(FunctionCode::WriteSingleCoil, 1, 1, 1, response, {1}));
    QCOMPARE(response.values, QVector<quint16>{1});
    QVERIFY(master.run(FunctionCode::WriteMultipleCoils, 0, 2, 1, response, {1, 0}));
    QVERIFY(!response.exception);
    QVERIFY(master.run(FunctionCode::ReadCoils, 0, 2, 1, response));
    QCOMPARE(response.values, (QVector<quint16>{1, 0}));
    QVERIFY(master.run(FunctionCode::WriteSingleRegister, 4, 1, 1, response, {500}));
    QCOMPARE(response.values, QVector<quint16>{500});
    QVERIFY(master.run(FunctionCode::WriteMultipleRegisters, 2, 2, 1, response, {0x4248, 0}));
    QVERIFY(!response.exception);
    QVERIFY(master.run(FunctionCode::ReadHoldingRegisters, 2, 2, 1, response));
    QCOMPARE(response.values, (QVector<quint16>{0x4248, 0}));
    QVERIFY(master.run(FunctionCode::WriteMultipleRegisters, 4, 2, 1, response, {56, 78}));
    QCOMPARE(response.exceptionCode, 2);
    QVERIFY(master.run(FunctionCode::ReadHoldingRegisters, 4, 1, 1, response));
    QCOMPARE(response.values, QVector<quint16>{500});
}

void ModbusTcpSimulatorTest::validatesSettingsAndRestoresTemplateWithoutListening()
{
    {
        ModbusTcpSimulator simulator;
        QVERIFY(!simulator.start(QStringLiteral("no"), QStringLiteral("1"), true));
        QVERIFY(!simulator.start(QStringLiteral("1502"), QStringLiteral("256"), true));
        QVERIFY(!simulator.editPoint(0, QStringLiteral("NaN")));
        QVERIFY(!simulator.editPoint(5, QStringLiteral("2")));
        QVERIFY(!simulator.running());
        QVERIFY(simulator.editPoint(0, QStringLiteral("244.75")));
        QVERIFY(simulator.editPoint(5, QStringLiteral("1")));
        QVERIFY(simulator.saveTemplate(QStringLiteral("4020"), QStringLiteral("22")));
    }
    {
        ModbusTcpSimulator reopened;
        QCOMPARE(reopened.port(), 4020);
        QCOMPARE(reopened.unitId(), 22);
        const auto rows = reopened.points();
        QCOMPARE(rows.at(0).toMap().value(QStringLiteral("value")).toString(), QStringLiteral("244.75"));
        QCOMPARE(rows.at(5).toMap().value(QStringLiteral("value")).toString(), QStringLiteral("1"));
        QVERIFY(!reopened.running());
        QVERIFY(!reopened.periodic());
    }
}

void ModbusTcpSimulatorTest::periodicChangeStopsAfterManualEditOrStop()
{
    ModbusTcpSimulator simulator;
    QVERIFY(!simulator.setPeriodic(true));
    const int port = freePort();
    QVERIFY(simulator.start(QString::number(port), QStringLiteral("1"), false));
    const auto first = simulator.points().first();
    QVERIFY(simulator.setPeriodic(true));
    QTRY_VERIFY_WITH_TIMEOUT(first != simulator.points().first(), 1500);
    QVERIFY(simulator.editPoint(0, QStringLiteral("230.75")));
    QVERIFY(!simulator.periodic());
    QVERIFY(simulator.setPeriodic(true));
    simulator.stop();
    QVERIFY(!simulator.periodic());
}

QTEST_GUILESS_MAIN(ModbusTcpSimulatorTest)
#include "tstmodbustcpsimulator.moc"
