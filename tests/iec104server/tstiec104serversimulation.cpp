#include "iec104servercontroller.h"
#include "languageservice.h"

#include <powercomm/iec104/iec104client.h>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QScopeGuard>
#include <QSettings>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QtTest>
#include <cmath>
#include <limits>
#include <memory>

using PowerComm::Iec104::Iec104Client;
using PowerComm::Iec104::PointSample;
using Simulation = Iec104ServerSimulation;
using Options = Iec104ServerSimulationOptions;

namespace {
QString settingsRoot;

bool importTable(Iec104ServerController &controller, const QByteArray &csv)
{
    QTemporaryFile file;
    file.setFileTemplate(QDir::tempPath() + QStringLiteral("/simulationXXXXXX.csv"));
    if (!file.open() || file.write(csv) != csv.size() || !file.flush()) return false;
    if (!controller.importPointTable(QUrl::fromLocalFile(file.fileName()))) return false;
    QElapsedTimer timer;
    timer.start();
    while (controller.importing() && timer.elapsed() < 5000) QTest::qWait(5);
    return !controller.importing() && controller.pointCount() > 0;
}

bool listen(Iec104ServerController &controller)
{
    QTcpServer probe;
    if (!probe.listen(QHostAddress::LocalHost)) return false;
    const auto port = probe.serverPort();
    probe.close();
    return controller.applyAdvancedSettings(QStringLiteral("127.0.0.1"), 1).isEmpty()
        && controller.start(QString::number(port), QStringLiteral("3"));
}

QModelIndex pointIndex(Iec104ServerController &controller, int ioa)
{
    auto *model = controller.pointModel();
    for (int row = 0; row < model->rowCount(); ++row) {
        const auto index = model->index(row, 0);
        if (index.data(Iec104ServerPointModel::IoaRole).toInt() == ioa) return index;
    }
    return {};
}

QByteArray measurementTable(int count)
{
    QByteArray csv("ioa,name,type,unit\n");
    for (int i = 0; i < count; ++i)
        csv += QByteArray::number(1000 + i) + ",measurement,YC,V\n";
    return csv;
}

QVariantMap constantOptions(double value)
{
    auto options = Options{}.toMap();
    options[QStringLiteral("minimum")] = value;
    options[QStringLiteral("maximum")] = value;
    options[QStringLiteral("measurementIntervalMs")] = 1000;
    options[QStringLiteral("statusChangeIntervalMs")] = 3600000;
    return options;
}

struct Samples : QObject {
    QHash<quint32, PointSample> latest;
    QSet<quint32> spontaneous;
    bool testSeen = false;
    int statusSpontaneous = 0;
    QVector<PointSample> statusChanges;
    QVector<PointSample> measurementChanges;
    void attach(Iec104Client &client)
    {
        QObject::connect(&client, &Iec104Client::pointSampleReceived, this,
                         [this](const PointSample &sample) {
            latest.insert(sample.ioa, sample);
            if (sample.causeOfTransmission == 3) {
                spontaneous.insert(sample.ioa);
                if (sample.typeId == 1 || sample.typeId == 30) {
                    ++statusSpontaneous;
                    statusChanges.append(sample);
                }
                if (sample.typeId == 13) measurementChanges.append(sample);
                if (sample.test) testSeen = true;
            }
        });
    }
};
}

class Iec104ServerSimulationTest : public QObject
{
    Q_OBJECT
private slots:
    void init() { QSettings().clear(); }
    void validatesAndPersistsOptions();
    void restoresLegacySimulationOptions_data();
    void restoresLegacySimulationOptions();
    void savesControllerOptionsWithoutListening();
    void generatesBoundedValuesWithFixedSeed();
    void generatesConfiguredMeasurementAmplitude_data();
    void generatesConfiguredMeasurementAmplitude();
    void schedulesWithControlledTimeAndBackpressure();
    void changesConfiguredPointShare_data();
    void changesConfiguredPointShare();
    void validatesControllerAndContinuesAfterSaveFailure();
    void simulatesWholeTableForTwoMasters();
    void flipsStatusAndSendsChangesToTwoMasters_data();
    void flipsStatusAndSendsChangesToTwoMasters();
    void changesMeasurementsForTwoMasters_data();
    void changesMeasurementsForTwoMasters();
    void updatesOfflineAndServesCurrentValuesAfterReconnect();
    void submissionFailurePreservesSnapshot();
    void stopsWhileTransmissionIsPaced();
    void stopsDuringInitializationAndRestartsListener();
    void releasesDuringBackgroundWork();
    void operatesSimulationPage();
    void englishOfflineSimulationFeedback();
};

void Iec104ServerSimulationTest::validatesAndPersistsOptions()
{
    Options options;
    QVERIFY(Options::fromMap({}, &options));
    QCOMPARE(options.minimum, 0.0);
    QCOMPARE(options.maximum, 100.0);
    QCOMPARE(options.measurementIntervalMs, 2000);
    QCOMPARE(options.measurementChangePercent, 100);
    QCOMPARE(options.measurementAmplitudePercent, 1.0);
    QCOMPARE(options.statusChangeIntervalMs, 1000);
    QCOMPARE(options.statusChangePercent, 20);
    QVERIFY(Options::fromMap(constantOptions(42), &options));
    QVERIFY(options.save());
    QCOMPARE(Options::load().toMap(), options.toMap());

    const QList<QPair<QString, QVariant>> badValues{
        {QStringLiteral("minimum"), std::numeric_limits<double>::quiet_NaN()},
        {QStringLiteral("maximum"), std::numeric_limits<double>::infinity()},
        {QStringLiteral("maximum"), 1e39}, {QStringLiteral("minimum"), 101},
        {QStringLiteral("minimum"), QStringLiteral("bad")},
        {QStringLiteral("measurementIntervalMs"), 999},
        {QStringLiteral("measurementIntervalMs"), 60001},
        {QStringLiteral("measurementIntervalMs"), 1000.5},
        {QStringLiteral("statusChangeIntervalMs"), 999},
        {QStringLiteral("statusChangeIntervalMs"), 3600001},
        {QStringLiteral("statusChangePercent"), 0},
        {QStringLiteral("statusChangePercent"), 101},
        {QStringLiteral("statusChangePercent"), 20.5},
        {QStringLiteral("statusChangePercent"), std::numeric_limits<double>::quiet_NaN()},
        {QStringLiteral("statusChangePercent"), std::numeric_limits<double>::infinity()},
        {QStringLiteral("statusChangePercent"), QStringLiteral("bad")},
        {QStringLiteral("measurementChangePercent"), 0},
        {QStringLiteral("measurementChangePercent"), 101},
        {QStringLiteral("measurementChangePercent"), 20.5},
        {QStringLiteral("measurementChangePercent"), std::numeric_limits<double>::quiet_NaN()},
        {QStringLiteral("measurementChangePercent"), std::numeric_limits<double>::infinity()},
        {QStringLiteral("measurementChangePercent"), QStringLiteral("bad")},
        {QStringLiteral("measurementAmplitudePercent"), -0.01},
        {QStringLiteral("measurementAmplitudePercent"), 100.01},
        {QStringLiteral("measurementAmplitudePercent"), std::numeric_limits<double>::quiet_NaN()},
        {QStringLiteral("measurementAmplitudePercent"), std::numeric_limits<double>::infinity()},
        {QStringLiteral("measurementAmplitudePercent"), QStringLiteral("bad")}};
    for (const auto &bad : badValues) {
        auto values = Options{}.toMap();
        values[bad.first] = bad.second;
        QVERIFY2(!Options::fromMap(values, &options), qPrintable(bad.first));
    }
    auto limits = Options{}.toMap();
    limits[QStringLiteral("minimum")] = -3.4e38;
    limits[QStringLiteral("maximum")] = 3.4e38;
    limits[QStringLiteral("measurementIntervalMs")] = 60000;
    limits[QStringLiteral("statusChangeIntervalMs")] = 3600000;
    limits[QStringLiteral("statusChangePercent")] = 100;
    limits[QStringLiteral("measurementChangePercent")] = 100;
    limits[QStringLiteral("measurementAmplitudePercent")] = 100;
    QVERIFY(Options::fromMap(limits, &options));
    QVERIFY(std::isfinite(float(options.minimum)));
    limits[QStringLiteral("statusChangePercent")] = 1;
    limits[QStringLiteral("measurementChangePercent")] = 1;
    limits[QStringLiteral("measurementAmplitudePercent")] = 0;
    QVERIFY(Options::fromMap(limits, &options));
    QSettings settings;
    settings.setValue(QStringLiteral("protocols/iec104/server/simulation/minimum"), 1000);
    settings.sync();
    QCOMPARE(Options::load().toMap(), Options{}.toMap());
}

void Iec104ServerSimulationTest::restoresLegacySimulationOptions_data()
{
    QTest::addColumn<int>("version");
    QTest::newRow("version-one") << 1;
    QTest::newRow("version-two") << 2;
}

void Iec104ServerSimulationTest::restoresLegacySimulationOptions()
{
    QFETCH(int, version);
    auto values = constantOptions(12);
    values.remove(QStringLiteral("measurementChangePercent"));
    values.remove(QStringLiteral("measurementAmplitudePercent"));
    if (version == 1) values.remove(QStringLiteral("statusChangePercent"));
    else values[QStringLiteral("statusChangePercent")] = 70;
    values[QStringLiteral("statusChangeIntervalMs")] = 10000;
    QSettings settings;
    const auto prefix = QStringLiteral("protocols/iec104/server/simulation/");
    settings.setValue(prefix + QStringLiteral("schemaVersion"), version);
    for (auto it = values.cbegin(); it != values.cend(); ++it)
        settings.setValue(prefix + it.key(), it.value());
    settings.sync();
    const auto restored = Options::load();
    values[QStringLiteral("statusChangePercent")] = version == 1 ? 20 : 70;
    values[QStringLiteral("measurementChangePercent")] = 100;
    values[QStringLiteral("measurementAmplitudePercent")] = 1.0;
    QCOMPARE(restored.toMap(), values);
    QVERIFY(restored.save());
    settings.sync();
    QCOMPARE(settings.value(prefix + QStringLiteral("schemaVersion")).toInt(), 3);
    QCOMPARE(settings.value(prefix + QStringLiteral("statusChangePercent")).toInt(), version == 1 ? 20 : 70);
    QCOMPARE(settings.value(prefix + QStringLiteral("measurementChangePercent")).toInt(), 100);
    QCOMPARE(settings.value(prefix + QStringLiteral("measurementAmplitudePercent")).toDouble(), 1.0);
    QCOMPARE(settings.value(prefix + QStringLiteral("statusChangeIntervalMs")).toInt(), 10000);
}

void Iec104ServerSimulationTest::savesControllerOptionsWithoutListening()
{
    Iec104ServerController controller;
    QSignalSpy changed(&controller, &Iec104ServerController::simulationChanged);
    const auto options = constantOptions(23);
    QVERIFY(controller.saveSimulationOptions(options));
    QCOMPARE(changed.size(), 1);
    QCOMPARE(controller.simulationOptions(), options);
    QCOMPARE(Options::load().toMap(), options);
    QVERIFY(!controller.running());
    QVERIFY(!controller.simulationActive());
    QCOMPARE(controller.pointCount(), 0);
    QVERIFY(!controller.startSimulation(options));

    auto invalid = options;
    invalid[QStringLiteral("minimum")] = 24;
    QVERIFY(!controller.saveSimulationOptions(invalid));
    QVERIFY(!controller.errorText().isEmpty());
    QCOMPARE(controller.simulationOptions(), options);
    QCOMPARE(Options::load().toMap(), options);
    QCOMPARE(changed.size(), 1);
    Iec104ServerController restored;
    QCOMPARE(restored.simulationOptions(), options);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QFile blocker(dir.filePath(QStringLiteral("file")));
    QVERIFY(blocker.open(QIODevice::WriteOnly));
    blocker.close();
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, blocker.fileName());
    const auto restore = qScopeGuard([] {
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsRoot);
    });
    QVERIFY(!controller.saveSimulationOptions(constantOptions(30)));
    QVERIFY(controller.errorText().contains(QStringLiteral("保存失败")));
    QCOMPARE(controller.simulationOptions(), options);
    QCOMPARE(changed.size(), 1);
    QVERIFY(!controller.simulationActive());
}

void Iec104ServerSimulationTest::generatesBoundedValuesWithFixedSeed()
{
    Options options;
    options.minimum = -10;
    options.maximum = 40;
    QVector<Iec104ServerSimulationPoint> points{{1, 1, 1, false}};
    for (int i = 0; i < 50; ++i) points.append({100 + i, 2, 0, false});
    const auto initial = Simulation::generateBatch(points, options, true, 1234);
    const auto repeated = Simulation::generateBatch(points, options, true, 1234);
    QCOMPARE(initial.first().value, 1.0);
    QVERIFY(!initial.first().transmit);
    QSet<double> initialValues;
    for (int i = 1; i < initial.size(); ++i) {
        QCOMPARE(initial.at(i).value, repeated.at(i).value);
        QVERIFY(initial.at(i).value >= -10 && initial.at(i).value <= 40);
        initialValues.insert(initial.at(i).value);
    }
    QVERIFY(initialValues.size() > 1);
    points = initial;
    for (quint32 seed = 0; seed < 100; ++seed) {
        const auto next = Simulation::generateBatch(points, options, false, seed);
        QCOMPARE(next.first().value, points.first().value == 1 ? 0.0 : 1.0);
        QVERIFY(next.first().transmit);
        for (int i = 1; i < next.size(); ++i) {
            QVERIFY(next.at(i).value >= -10 && next.at(i).value <= 40);
            QVERIFY(std::abs(next.at(i).value - points.at(i).value) <= 0.50001);
        }
        points = next;
    }
    options.minimum = options.maximum = 12.5;
    const auto constant = Simulation::generateBatch(points, options, true, 10);
    for (int i = 1; i < constant.size(); ++i) QCOMPARE(constant.at(i).value, 12.5);
}

void Iec104ServerSimulationTest::generatesConfiguredMeasurementAmplitude_data()
{
    QTest::addColumn<double>("amplitude");
    QTest::newRow("constant") << 0.0;
    QTest::newRow("fractional") << 0.25;
    QTest::newRow("five-percent") << 5.0;
    QTest::newRow("full-range") << 100.0;
}

void Iec104ServerSimulationTest::generatesConfiguredMeasurementAmplitude()
{
    QFETCH(double, amplitude);
    Options options;
    options.measurementAmplitudePercent = amplitude;
    const QVector<Iec104ServerSimulationPoint> points{{1, 2, 0, false},
                                                     {2, 2, 50, false},
                                                     {3, 2, 100, false}};
    bool largeChange = false;
    for (quint32 seed = 0; seed < 20; ++seed) {
        const auto next = Simulation::generateBatch(points, options, false, seed);
        const auto repeated = Simulation::generateBatch(points, options, false, seed);
        for (int i = 0; i < next.size(); ++i) {
            QCOMPARE(next.at(i).value, repeated.at(i).value);
            QVERIFY(next.at(i).value >= 0 && next.at(i).value <= 100);
            const double step = std::abs(next.at(i).value - points.at(i).value);
            QVERIFY(step <= amplitude + 0.00001);
            if (step > 1) largeChange = true;
            if (amplitude == 0) QCOMPARE(next.at(i).value, points.at(i).value);
        }
    }
    if (amplitude > 1) QVERIFY(largeChange);
    options.minimum = options.maximum = 7;
    const auto constant = Simulation::generateBatch(points, options, false, 1234);
    for (const auto &point : constant) QCOMPARE(point.value, 7.0);
}

void Iec104ServerSimulationTest::schedulesWithControlledTimeAndBackpressure()
{
    qint64 clock = 0;
    Simulation simulation(nullptr, [&clock] { return clock; });
    QList<Iec104ServerPoint> snapshot;
    for (int i = 0; i < 205; ++i) {
        Iec104ServerPoint point;
        point.ioa = i + 1;
        point.type = 2;
        snapshot.append(point);
    }
    for (int type : {1, 1, 3, 4}) {
        Iec104ServerPoint point;
        point.ioa = snapshot.size() + 1;
        point.type = type;
        snapshot.append(point);
    }
    QVector<QVector<Iec104ServerSimulationPoint>> batches;
    bool complete = true;
    connect(&simulation, &Simulation::batchReady, this, [&](const auto &batch) {
        batches.append(batch);
        if (complete) simulation.completeBatch();
    });
    Options options;
    options.statusChangeIntervalMs = 10000;
    QVERIFY(simulation.start(snapshot, options));
    QVERIFY(!simulation.start(snapshot, {}));
    QTRY_COMPARE(simulation.state(), Simulation::Running);
    QCOMPARE(batches.size(), 3);
    int count = 0;
    for (const auto &batch : batches) {
        QVERIFY(batch.size() <= 100);
        count += batch.size();
        for (const auto &point : batch) QVERIFY(point.type == 1 || point.type == 2);
    }
    QCOMPARE(count, 207);
    clock = 1999;
    QVERIFY(QMetaObject::invokeMethod(&simulation, "tick"));
    QTest::qWait(10);
    QCOMPARE(batches.size(), 3);
    clock = 10000;
    QVERIFY(QMetaObject::invokeMethod(&simulation, "tick"));
    QTRY_COMPARE(batches.size(), 6); // 同时到期的遥信和遥测合成三个批次。
    QCOMPARE(batches.at(3).size(), 100);
    QCOMPARE(batches.at(3).first().type, 1);
    QVERIFY(batches.at(3).first().transmit);
    int statuses = 0, measurements = 0;
    for (const auto &batch : batches.mid(3)) {
        for (const auto &point : batch) {
            if (point.type == 1) ++statuses;
            if (point.type == 2) ++measurements;
        }
    }
    QCOMPARE(statuses, 1);
    QCOMPARE(measurements, 205);
    complete = false;
    clock = 12000;
    QVERIFY(QMetaObject::invokeMethod(&simulation, "tick"));
    QTRY_COMPARE(batches.size(), 7);
    clock = 100000;
    for (int i = 0; i < 20; ++i) QVERIFY(QMetaObject::invokeMethod(&simulation, "tick"));
    QTest::qWait(10);
    QCOMPARE(batches.size(), 7);
    simulation.stop();
    QCOMPARE(simulation.state(), Simulation::Stopping);
    simulation.completeBatch();
    QCOMPARE(simulation.state(), Simulation::Stopped);
    QTest::qWait(10);
    QCOMPARE(batches.size(), 7);
}

void Iec104ServerSimulationTest::changesConfiguredPointShare_data()
{
    QTest::addColumn<int>("pointType");
    QTest::addColumn<int>("pointCount");
    QTest::addColumn<int>("percent");
    QTest::addColumn<int>("expectedCount");
    const struct { const char *name; int count; int percent; int expected; } cases[]{
        {"none", 0, 20, 0}, {"single", 1, 20, 1}, {"less-than-five", 4, 20, 1},
        {"round-up", 6, 20, 2}, {"one-percent", 10, 1, 1}, {"half", 11, 50, 6},
        {"multiple-batches", 1005, 20, 201}, {"all", 501, 100, 501}};
    for (int type : {1, 2}) {
        for (const auto &test : cases) {
            const auto name = QStringLiteral("%1-%2").arg(type == 1 ? "yx" : "yc", test.name);
            QTest::newRow(qPrintable(name)) << type << test.count << test.percent << test.expected;
        }
    }
}

void Iec104ServerSimulationTest::changesConfiguredPointShare()
{
    QFETCH(int, pointType);
    QFETCH(int, pointCount);
    QFETCH(int, percent);
    QFETCH(int, expectedCount);
    qint64 clock = 0;
    Simulation simulation(nullptr, [&clock] { return clock; });
    QList<Iec104ServerPoint> snapshot;
    QHash<int, double> currentValues;
    for (int i = 0; i < pointCount; ++i) {
        Iec104ServerPoint point;
        point.ioa = 2000 + i;
        point.type = pointType;
        point.value = i % 2;
        snapshot.append(point);
        currentValues.insert(point.ioa, point.value);
    }
    for (int type : {3 - pointType, 3, 4}) {
        Iec104ServerPoint point;
        point.ioa = 100 + type;
        point.type = type;
        snapshot.append(point);
    }
    QVector<QVector<Iec104ServerSimulationPoint>> batches;
    connect(&simulation, &Simulation::batchReady, this, [&](const auto &batch) {
        batches.append(batch);
        if (simulation.state() == Simulation::Initializing)
            for (const auto &point : batch) currentValues[point.ioa] = point.value;
        simulation.completeBatch();
    });
    Options options;
    if (pointType == 1) {
        options.statusChangePercent = percent;
        options.measurementIntervalMs = 60000;
    } else {
        options.measurementChangePercent = percent;
        options.measurementIntervalMs = 1000;
        options.statusChangeIntervalMs = 60000;
    }
    options.measurementAmplitudePercent = 25;
    QVERIFY(simulation.start(snapshot, options));
    QTRY_COMPARE(simulation.state(), Simulation::Running);
    QCOMPARE(currentValues.size(), pointCount + 1);
    batches.clear();
    clock = 999;
    QVERIFY(QMetaObject::invokeMethod(&simulation, "tick"));
    QTest::qWait(10);
    QVERIFY(batches.isEmpty());
    for (int round = 1; round <= 2; ++round) {
        clock = round * 1000;
        QVERIFY(QMetaObject::invokeMethod(&simulation, "tick"));
        QTRY_COMPARE(batches.size(), (expectedCount + Simulation::BatchSize - 1) / Simulation::BatchSize);
        QTest::qWait(10);
        QSet<int> selected;
        for (const auto &batch : batches) {
            QVERIFY(batch.size() <= Simulation::BatchSize);
            for (const auto &point : batch) {
                QCOMPARE(point.type, pointType);
                QVERIFY(point.transmit);
                QVERIFY(!selected.contains(point.ioa));
                selected.insert(point.ioa);
                if (pointType == 1) {
                    QCOMPARE(point.value, currentValues.value(point.ioa) == 1 ? 0.0 : 1.0);
                } else {
                    QVERIFY(point.value >= 0 && point.value <= 100);
                    QVERIFY(std::abs(point.value - currentValues.value(point.ioa)) <= 25.00001);
                }
                currentValues[point.ioa] = point.value;
            }
        }
        QCOMPARE(selected.size(), expectedCount);
        batches.clear();
    }
    simulation.stop();
    QTRY_COMPARE(simulation.state(), Simulation::Stopped);
}

void Iec104ServerSimulationTest::validatesControllerAndContinuesAfterSaveFailure()
{
    Iec104ServerController controller;
    QVERIFY(!controller.startSimulation({}));
    QVERIFY(importTable(controller, "ioa,name,type\n6001,command,YK\n"));
    QVERIFY(listen(controller));
    QTRY_VERIFY(controller.running());
    QVERIFY(!controller.startSimulation({}));
    QVERIFY(controller.errorText().contains(QStringLiteral("没有可模拟")));
    controller.stop();
    QTRY_VERIFY(!controller.busy());
    QVERIFY(importTable(controller, "ioa,name,type\n1001,value,YC\n"));
    QVERIFY(listen(controller));
    QTRY_VERIFY(controller.running());
    auto invalid = constantOptions(1);
    invalid[QStringLiteral("minimum")] = 2;
    QVERIFY(!controller.startSimulation(invalid));

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QFile blocker(dir.filePath(QStringLiteral("file")));
    QVERIFY(blocker.open(QIODevice::WriteOnly));
    blocker.close();
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, blocker.fileName());
    const auto restore = qScopeGuard([] {
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsRoot);
    });
    QVERIFY(controller.startSimulation(constantOptions(17)));
    QTRY_COMPARE(controller.simulationState(), int(Simulation::Running));
    QVERIFY(controller.errorText().contains(QStringLiteral("保存失败")));
    QCOMPARE(pointIndex(controller, 1001).data(Iec104ServerPointModel::ValueRole).toDouble(), 17.0);
    QVERIFY(!controller.saveSimulationOptions(constantOptions(30)));
    QCOMPARE(controller.simulationOptions(), constantOptions(17));
    controller.stop();
    QTRY_VERIFY(!controller.busy());
    QVERIFY(!controller.simulationActive());
}

void Iec104ServerSimulationTest::simulatesWholeTableForTwoMasters()
{
    Iec104ServerController controller;
    auto csv = measurementTable(205);
    csv += "2001,status,YX,\n6001,command,YK,\n7001,setpoint,YT,\n";
    QVERIFY(importTable(controller, csv));
    QVERIFY(controller.assignStatusValue(2001, true, 0, false, false));
    QVERIFY(listen(controller));
    QTRY_VERIFY(controller.running());
    Iec104Client first, second;
    Samples firstSamples, secondSamples;
    firstSamples.attach(first);
    secondSamples.attach(second);
    first.connectTo(QStringLiteral("127.0.0.1"), controller.listenPort());
    second.connectTo(QStringLiteral("127.0.0.1"), controller.listenPort());
    QTRY_COMPARE(controller.activeClientCount(), 2);
    controller.filterPoints(3);
    controller.selectPoint(6001, true);
    controller.setTestSubmission(true);
    QVERIFY(controller.startSimulation(constantOptions(42)));
    QVERIFY(!controller.startSimulation({}));
    QVERIFY(!controller.sendSelected(QStringLiteral("0")));
    QVERIFY(!controller.assignStatusValue(2001, false, 0, false, false));
    QVERIFY(!controller.assignMeasurementValue(1000, 77, 0, true, false));
    controller.setTestSubmission(false);
    QVERIFY(controller.testSubmission());
    QTRY_COMPARE(controller.simulationState(), int(Simulation::Running));
    QTRY_COMPARE_WITH_TIMEOUT(firstSamples.spontaneous.size(), 205, 10000);
    QTRY_COMPARE_WITH_TIMEOUT(secondSamples.spontaneous.size(), 205, 10000);
    QVERIFY(firstSamples.testSeen);
    QVERIFY(secondSamples.testSeen);
    QCOMPARE(firstSamples.statusSpontaneous, 0);
    controller.filterPoints(0);
    for (int ioa = 1000; ioa < 1205; ++ioa) {
        QCOMPARE(pointIndex(controller, ioa).data(Iec104ServerPointModel::ValueRole).toDouble(), 42.0);
        QCOMPARE(firstSamples.latest.value(ioa).measurement, 42.0);
        QCOMPARE(secondSamples.latest.value(ioa).quality, quint8(0));
    }
    QVERIFY(pointIndex(controller, 2001).data(Iec104ServerPointModel::ValueOnRole).toBool());
    QVERIFY(!pointIndex(controller, 6001).data(Iec104ServerPointModel::ValueOnRole).toBool());
    QCOMPARE(pointIndex(controller, 7001).data(Iec104ServerPointModel::ValueRole).toDouble(), 0.0);
    first.sendGeneralInterrogation();
    QTRY_VERIFY(firstSamples.latest.contains(2001));
    QVERIFY(firstSamples.latest.value(2001).value.toBool());
    QCOMPARE(firstSamples.latest.value(2001).quality, quint8(0));
    controller.stopSimulation();
    QTRY_VERIFY(!controller.simulationActive());
    QVERIFY(controller.running());
    controller.stop();
    QTRY_VERIFY(!controller.busy());
}

void Iec104ServerSimulationTest::flipsStatusAndSendsChangesToTwoMasters_data()
{
    QTest::addColumn<int>("statusCount");
    QTest::addColumn<int>("percent");
    QTest::addColumn<int>("expectedCount");
    QTest::addColumn<bool>("soeEnabled");
    QTest::newRow("single") << 1 << 20 << 1 << false;
    QTest::newRow("round-up") << 6 << 20 << 2 << false;
    QTest::newRow("half") << 11 << 50 << 6 << false;
    QTest::newRow("all") << 5 << 100 << 5 << false;
    QTest::newRow("soe") << 5 << 100 << 5 << true;
}

void Iec104ServerSimulationTest::flipsStatusAndSendsChangesToTwoMasters()
{
    QFETCH(int, statusCount);
    QFETCH(int, percent);
    QFETCH(int, expectedCount);
    QFETCH(bool, soeEnabled);
    Iec104ServerController controller;
    auto csv = measurementTable(3);
    for (int i = 0; i < statusCount; ++i)
        csv += QByteArray::number(2001 + i) + ",status,YX,\n";
    QVERIFY(importTable(controller, csv));
    QVERIFY(controller.applyAdvancedSettings(QStringLiteral("127.0.0.1"), 1, 2, soeEnabled).isEmpty());
    QVERIFY(listen(controller));
    QTRY_VERIFY(controller.running());
    Iec104Client first, second;
    Samples firstSamples, secondSamples;
    firstSamples.attach(first);
    secondSamples.attach(second);
    first.connectTo(QStringLiteral("127.0.0.1"), controller.listenPort());
    second.connectTo(QStringLiteral("127.0.0.1"), controller.listenPort());
    QTRY_COMPARE(controller.activeClientCount(), 2);
    auto options = constantOptions(42);
    options[QStringLiteral("statusChangeIntervalMs")] = 1000;
    options[QStringLiteral("statusChangePercent")] = percent;
    QVERIFY(controller.startSimulation(options));
    QTRY_COMPARE(controller.simulationState(), int(Simulation::Running));
    QVERIFY(!pointIndex(controller, 2001).data(Iec104ServerPointModel::ValueOnRole).toBool());
    QCOMPARE(firstSamples.statusSpontaneous, 0);
    QCOMPARE(secondSamples.statusSpontaneous, 0);

    QHash<int, bool> currentValues;
    for (int round = 1; round <= 2; ++round) {
        QTRY_COMPARE_WITH_TIMEOUT(firstSamples.statusSpontaneous, round * expectedCount, 5000);
        QTRY_COMPARE_WITH_TIMEOUT(secondSamples.statusSpontaneous, round * expectedCount, 5000);
        const auto changes = firstSamples.statusChanges.mid((round - 1) * expectedCount, expectedCount);
        QSet<int> selected;
        for (const auto &sample : changes) {
            const int ioa = int(sample.ioa);
            QVERIFY(!selected.contains(ioa));
            selected.insert(ioa);
            QCOMPARE(sample.value.toBool(), !currentValues.value(ioa));
            currentValues[ioa] = sample.value.toBool();
        }
        QCOMPARE(selected.size(), expectedCount);
        for (const auto *samples : {&firstSamples, &secondSamples}) {
            QSet<int> received;
            for (const auto &sample : samples->statusChanges.mid((round - 1) * expectedCount, expectedCount)) {
                QVERIFY(!received.contains(int(sample.ioa)));
                received.insert(int(sample.ioa));
                QCOMPARE(sample.typeId, quint8(soeEnabled ? 30 : 1));
                if (soeEnabled) {
                    QCOMPARE(sample.timestamp.kind, PowerComm::Iec104::TimestampKind::Cp56Time2a);
                    QVERIFY(sample.timestamp.date.isValid());
                    QVERIFY(sample.timestamp.time.isValid());
                }
                QCOMPARE(sample.causeOfTransmission, quint8(3));
                QCOMPARE(sample.value.toBool(), currentValues.value(int(sample.ioa)));
                QCOMPARE(sample.quality, quint8(0));
                QVERIFY(!sample.test);
            }
            QCOMPARE(received, selected);
        }
        for (int i = 0; i < statusCount; ++i)
            QCOMPARE(pointIndex(controller, 2001 + i).data(Iec104ServerPointModel::ValueOnRole).toBool(),
                     currentValues.value(2001 + i));
    }
    controller.stopSimulation();
    QTRY_VERIFY(!controller.simulationActive());
    firstSamples.latest.clear();
    first.sendGeneralInterrogation();
    QTRY_COMPARE(firstSamples.latest.size(), statusCount + 3);
    for (int i = 0; i < statusCount; ++i) {
        const auto sample = firstSamples.latest.value(2001 + i);
        QCOMPARE(sample.typeId, quint8(1));
        QCOMPARE(sample.value.toBool(), currentValues.value(2001 + i));
    }
    QCOMPARE(firstSamples.statusSpontaneous, 2 * expectedCount);
    controller.stop();
    QTRY_VERIFY(!controller.busy());
}

void Iec104ServerSimulationTest::changesMeasurementsForTwoMasters_data()
{
    QTest::addColumn<int>("pointCount");
    QTest::addColumn<int>("percent");
    QTest::addColumn<int>("expectedCount");
    QTest::addColumn<double>("amplitude");
    QTest::newRow("twenty-percent") << 6 << 20 << 2 << 5.0;
    QTest::newRow("fractional-amplitude") << 11 << 50 << 6 << 0.25;
    QTest::newRow("zero-amplitude") << 5 << 100 << 5 << 0.0;
    QTest::newRow("full-amplitude") << 11 << 1 << 1 << 100.0;
}

void Iec104ServerSimulationTest::changesMeasurementsForTwoMasters()
{
    QFETCH(int, pointCount);
    QFETCH(int, percent);
    QFETCH(int, expectedCount);
    QFETCH(double, amplitude);
    Iec104ServerController controller;
    QVERIFY(importTable(controller, measurementTable(pointCount)));
    QVERIFY(listen(controller));
    QTRY_VERIFY(controller.running());
    Iec104Client first, second;
    Samples firstSamples, secondSamples;
    firstSamples.attach(first);
    secondSamples.attach(second);
    first.connectTo(QStringLiteral("127.0.0.1"), controller.listenPort());
    second.connectTo(QStringLiteral("127.0.0.1"), controller.listenPort());
    QTRY_COMPARE(controller.activeClientCount(), 2);
    auto options = Options{}.toMap();
    options[QStringLiteral("measurementIntervalMs")] = 1000;
    options[QStringLiteral("measurementChangePercent")] = percent;
    options[QStringLiteral("measurementAmplitudePercent")] = amplitude;
    QVERIFY(controller.startSimulation(options));
    QTRY_COMPARE(controller.simulationState(), int(Simulation::Running));
    QTRY_COMPARE(firstSamples.measurementChanges.size(), pointCount);
    QTRY_COMPARE(secondSamples.measurementChanges.size(), pointCount);
    QHash<int, double> currentValues;
    for (int i = 0; i < pointCount; ++i)
        currentValues[1000 + i] = firstSamples.latest.value(1000 + i).measurement;
    firstSamples.measurementChanges.clear();
    secondSamples.measurementChanges.clear();
    QTRY_COMPARE_WITH_TIMEOUT(firstSamples.measurementChanges.size(), expectedCount, 5000);
    QTRY_COMPARE_WITH_TIMEOUT(secondSamples.measurementChanges.size(), expectedCount, 5000);
    QSet<int> selected;
    for (const auto &sample : firstSamples.measurementChanges) {
        const int ioa = int(sample.ioa);
        QVERIFY(!selected.contains(ioa));
        selected.insert(ioa);
        QVERIFY(sample.measurement >= 0 && sample.measurement <= 100);
        QVERIFY(std::abs(sample.measurement - currentValues.value(ioa)) <= amplitude + 0.00001);
        if (amplitude == 0) QCOMPARE(double(sample.measurement), currentValues.value(ioa));
        currentValues[ioa] = sample.measurement;
    }
    QCOMPARE(selected.size(), expectedCount);
    for (const auto *samples : {&firstSamples, &secondSamples}) {
        QSet<int> received;
        for (const auto &sample : samples->measurementChanges) {
            QVERIFY(!received.contains(int(sample.ioa)));
            received.insert(int(sample.ioa));
            QCOMPARE(sample.typeId, quint8(13));
            QCOMPARE(sample.causeOfTransmission, quint8(3));
            QCOMPARE(double(sample.measurement), currentValues.value(int(sample.ioa)));
            QCOMPARE(sample.quality, quint8(0));
            QVERIFY(!sample.test);
        }
        QCOMPARE(received, selected);
    }
    for (int i = 0; i < pointCount; ++i) {
        const auto index = pointIndex(controller, 1000 + i);
        QVERIFY(std::abs(index.data(Iec104ServerPointModel::ValueRole).toDouble()
                         - currentValues.value(1000 + i)) < 0.00001);
    }
    controller.stopSimulation();
    QTRY_VERIFY(!controller.simulationActive());
    firstSamples.latest.clear();
    first.sendGeneralInterrogation();
    QTRY_COMPARE(firstSamples.latest.size(), pointCount);
    for (int i = 0; i < pointCount; ++i)
        QCOMPARE(double(firstSamples.latest.value(1000 + i).measurement), currentValues.value(1000 + i));
    controller.stop();
    QTRY_VERIFY(!controller.busy());
}

void Iec104ServerSimulationTest::updatesOfflineAndServesCurrentValuesAfterReconnect()
{
    Iec104ServerController controller;
    QVERIFY(importTable(controller, measurementTable(3)));
    QVERIFY(listen(controller));
    QTRY_VERIFY(controller.running());
    QVERIFY(controller.startSimulation(constantOptions(57)));
    QTRY_COMPARE(controller.simulationState(), int(Simulation::Running));
    QSignalSpy updates(controller.pointModel(), &QAbstractItemModel::dataChanged);
    QTRY_VERIFY_WITH_TIMEOUT(updates.size() > 0, 3000);
    QCOMPARE(controller.activeClientCount(), 0);
    QCOMPARE(controller.sendCount(), quint32(0));
    QVERIFY(controller.simulationStatus().contains(QStringLiteral("等待主站")));
    Iec104Client client;
    Samples samples;
    samples.attach(client);
    client.connectTo(QStringLiteral("127.0.0.1"), controller.listenPort());
    QTRY_COMPARE(controller.activeClientCount(), 1);
    client.sendGeneralInterrogation();
    QTRY_COMPARE(samples.latest.size(), 3);
    QCOMPARE(samples.latest.value(1000).measurement, 57.0);
    QVERIFY(!samples.latest.value(1000).test);
    client.disconnect();
    QTRY_COMPARE(controller.activeClientCount(), 0);
    updates.clear();
    QTRY_VERIFY_WITH_TIMEOUT(updates.size() > 0, 3000);
    QVERIFY(controller.simulationActive());
    samples.latest.clear();
    client.connectTo(QStringLiteral("127.0.0.1"), controller.listenPort());
    QTRY_COMPARE(controller.activeClientCount(), 1);
    client.sendGeneralInterrogation();
    QTRY_COMPARE(samples.latest.size(), 3);
    QCOMPARE(samples.latest.value(1002).measurement, 57.0);
    controller.stop();
    QTRY_VERIFY(!controller.busy());
    QVERIFY(!controller.simulationActive());
    Iec104ServerController restored;
    QCOMPARE(restored.simulationOptions(), constantOptions(57));
    QVERIFY(!restored.simulationActive());
}

void Iec104ServerSimulationTest::submissionFailurePreservesSnapshot()
{
    Iec104ServerController controller;
    QVERIFY(importTable(controller, measurementTable(2)));
    QVERIFY(listen(controller));
    QTRY_VERIFY(controller.running());
    Iec104Client client;
    Samples samples;
    samples.attach(client);
    client.connectTo(QStringLiteral("127.0.0.1"), controller.listenPort());
    QTRY_COMPARE(controller.activeClientCount(), 1);
    auto *core = controller.findChild<PowerComm::Iec104::Iec104Server *>();
    QVERIFY(core);
    const auto inject = std::make_shared<bool>(true);
    const auto updatesRemaining = std::make_shared<int>(2);
    const auto failureClock = std::make_shared<QElapsedTimer>();
    const auto nextSubmissionDelay = std::make_shared<qint64>(-1);
    // 在快照受理后、真实发送回调交付前注入提交失败，验证产品层失败契约。
    connect(core, &PowerComm::Iec104::Iec104Server::pointUpdateFinished, this,
            [core, inject, updatesRemaining, failureClock](quint64, const PowerComm::Error &) {
        if (!*inject || --*updatesRemaining != 0) return;
        *inject = false;
        failureClock->start();
        const PowerComm::Error error{PowerComm::ErrorDomain::Iec104,
            PowerComm::ErrorCode::InvalidState, QStringLiteral("injected queue full"), {}};
        emit core->pointSubmitted(1000, 0, error);
    });
    connect(core, &PowerComm::Iec104::Iec104Server::pointSubmitted, this,
            [failureClock, nextSubmissionDelay](int ioa, quint64, const PowerComm::Error &error) {
        if (ioa == 1001 && !error && failureClock->isValid())
            *nextSubmissionDelay = failureClock->elapsed();
    });
    auto options = constantOptions(33);
    options[QStringLiteral("measurementIntervalMs")] = 60000;
    QVERIFY(controller.startSimulation(options));
    QTRY_COMPARE(controller.simulationState(), int(Simulation::Running));
    QVERIFY(!*inject);
    QVERIFY(*nextSubmissionDelay >= 1000);
    QVERIFY(controller.errorText().contains(QStringLiteral("injected queue full")));
    const auto index = pointIndex(controller, 1000);
    QCOMPARE(index.data(Iec104ServerPointModel::ValueRole).toDouble(), 33.0);
    QVERIFY(index.data(Iec104ServerPointModel::PendingRole).toBool());
    samples.latest.clear();
    client.sendGeneralInterrogation();
    QTRY_VERIFY(samples.latest.contains(1000));
    QCOMPARE(samples.latest.value(1000).measurement, 33.0);
    QCOMPARE(samples.latest.value(1000).causeOfTransmission, quint8(20));
    QCOMPARE(index.data(Iec104ServerPointModel::QualityRole).toInt(), 0);
    controller.stop();
    QTRY_VERIFY(!controller.busy());
}

void Iec104ServerSimulationTest::stopsWhileTransmissionIsPaced()
{
    Iec104ServerController controller;
    QVERIFY(importTable(controller, measurementTable(3)));
    QVERIFY(listen(controller));
    QTRY_VERIFY(controller.running());
    Iec104Client client;
    client.connectTo(QStringLiteral("127.0.0.1"), controller.listenPort());
    QTRY_COMPARE(controller.activeClientCount(), 1);
    auto *core = controller.findChild<PowerComm::Iec104::Iec104Server *>();
    QVERIFY(core);
    QSignalSpy submissions(core, &PowerComm::Iec104::Iec104Server::pointSubmitted);
    connect(core, &PowerComm::Iec104::Iec104Server::pointSubmitted, &controller,
            [&controller](int, quint64, const PowerComm::Error &) { controller.stopSimulation(); });
    QVERIFY(controller.startSimulation(constantOptions(18)));
    QTRY_VERIFY(!controller.simulationActive());
    QCOMPARE(submissions.size(), 1);
    QTest::qWait(40);
    QCOMPARE(submissions.size(), 1);
    QVERIFY(controller.running());
    for (int ioa = 1000; ioa < 1003; ++ioa)
        QCOMPARE(pointIndex(controller, ioa).data(Iec104ServerPointModel::ValueRole).toDouble(), 18.0);
    controller.stop();
    QTRY_VERIFY(!controller.busy());
}

void Iec104ServerSimulationTest::stopsDuringInitializationAndRestartsListener()
{
    Iec104ServerController controller;
    QVERIFY(importTable(controller, measurementTable(205)));
    QVERIFY(listen(controller));
    QTRY_VERIFY(controller.running());
    QVERIFY(controller.startSimulation(constantOptions(42)));
    controller.stopSimulation();
    QTRY_VERIFY(!controller.simulationActive());
    QCOMPARE(pointIndex(controller, 1000).data(Iec104ServerPointModel::ValueRole).toDouble(), 0.0);

    auto *simulation = controller.findChild<Simulation *>();
    QVERIFY(simulation);
    bool stoppedInBatch = false;
    const auto connection = connect(simulation, &Simulation::batchReady, this, [&](const auto &) {
        if (stoppedInBatch) return;
        stoppedInBatch = true;
        controller.stop();
        QVERIFY(controller.busy());
        QVERIFY(controller.simulationActive());
    });
    QVERIFY(controller.startSimulation(constantOptions(42)));
    QTRY_VERIFY(stoppedInBatch);
    QTRY_VERIFY(!controller.busy());
    QVERIFY(!controller.running());
    QVERIFY(!controller.simulationActive());
    QCOMPARE(pointIndex(controller, 1000).data(Iec104ServerPointModel::ValueRole).toDouble(), 42.0);
    QCOMPARE(pointIndex(controller, 1204).data(Iec104ServerPointModel::ValueRole).toDouble(), 0.0);
    disconnect(connection);
    QVERIFY(listen(controller));
    QTRY_VERIFY(controller.running());
    QVERIFY(controller.startSimulation(constantOptions(56)));
    QTRY_COMPARE(controller.simulationState(), int(Simulation::Running));
    QCOMPARE(pointIndex(controller, 1204).data(Iec104ServerPointModel::ValueRole).toDouble(), 56.0);
    controller.stopSimulation();
    QTRY_VERIFY(!controller.simulationActive());
    QVERIFY(controller.assignMeasurementValue(1000, 12, 0, false, false));
    QTest::qWait(30);
    QCOMPARE(pointIndex(controller, 1000).data(Iec104ServerPointModel::ValueRole).toDouble(), 12.0);
    controller.stop();
    QTRY_VERIFY(!controller.busy());
}

void Iec104ServerSimulationTest::releasesDuringBackgroundWork()
{
    auto controller = std::make_unique<Iec104ServerController>();
    QVERIFY(importTable(*controller, measurementTable(1000)));
    QVERIFY(listen(*controller));
    QTRY_VERIFY(controller->running());
    QVERIFY(controller->startSimulation({}));
    QPointer<Simulation> simulation(controller->findChild<Simulation *>());
    QVERIFY(simulation);
    controller.reset();
    QVERIFY(simulation.isNull());
    QTest::qWait(30);
}

void Iec104ServerSimulationTest::operatesSimulationPage()
{
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC104/Iec104ServerPage.qml")));
    std::unique_ptr<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    QQuickWindow window;
    window.resize(1260, 780);
    auto *item = qobject_cast<QQuickItem *>(page.get());
    QVERIFY(item);
    item->setParentItem(window.contentItem());
    item->setSize(QSizeF(1260, 780));
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto *controller = page->findChild<Iec104ServerController *>();
    auto *button = page->findChild<QObject *>(QStringLiteral("swt_104srv_simulation"));
    auto *settings = page->findChild<QObject *>(QStringLiteral("btn_104srv_simulation_settings"));
    auto *dialog = page->findChild<QObject *>(QStringLiteral("dlg_104srv_simulation"));
    auto *save = page->findChild<QObject *>(QStringLiteral("btn_104srv_simulation_save"));
    auto *minimum = page->findChild<QObject *>(QStringLiteral("le_104srv_simulation_minimum"));
    auto *maximum = page->findChild<QObject *>(QStringLiteral("le_104srv_simulation_maximum"));
    auto *measurementInterval = page->findChild<QObject *>(
        QStringLiteral("le_104srv_simulation_measurement_interval"));
    auto *measurementPercent = page->findChild<QObject *>(
        QStringLiteral("le_104srv_simulation_measurement_percent"));
    auto *amplitude = page->findChild<QObject *>(
        QStringLiteral("le_104srv_simulation_measurement_amplitude"));
    auto *statusInterval = page->findChild<QObject *>(
        QStringLiteral("le_104srv_simulation_status_interval"));
    auto *percent = page->findChild<QObject *>(QStringLiteral("le_104srv_simulation_status_percent"));
    auto *status = page->findChild<QObject *>(QStringLiteral("lbl_104srv_simulation_status"));
    QVERIFY(controller && button && settings && dialog && save && minimum && maximum
            && measurementInterval && measurementPercent && amplitude && statusInterval && percent && status);
    QVERIFY(!button->property("enabled").toBool());
    QVERIFY(settings->property("enabled").toBool());
    QVERIFY(!controller->running());
    QCOMPARE(controller->pointCount(), 0);
    QVERIFY(QMetaObject::invokeMethod(settings, "clicked"));
    QTRY_VERIFY(dialog->property("visible").toBool());
    QCOMPARE(minimum->property("text").toString(), QStringLiteral("0"));
    QCOMPARE(measurementInterval->property("text").toString(), QStringLiteral("2"));
    QCOMPARE(measurementPercent->property("text").toString(), QStringLiteral("100"));
    QCOMPARE(amplitude->property("text").toString(), QStringLiteral("1"));
    QCOMPARE(statusInterval->property("text").toString(), QStringLiteral("1"));
    QCOMPARE(percent->property("text").toString(), QStringLiteral("20"));
    minimum->setProperty("text", QStringLiteral("200"));
    QVERIFY(QMetaObject::invokeMethod(save, "clicked"));
    QVERIFY(dialog->property("visible").toBool());
    QVERIFY(!controller->simulationActive());
    minimum->setProperty("text", QStringLiteral("58"));
    maximum->setProperty("text", QStringLiteral("58"));
    measurementInterval->setProperty("text", QStringLiteral("1"));
    statusInterval->setProperty("text", QStringLiteral("1"));
    percent->setProperty("text", QStringLiteral("0"));
    QVERIFY(QMetaObject::invokeMethod(save, "clicked"));
    QVERIFY(dialog->property("visible").toBool());
    QVERIFY(!controller->errorText().isEmpty());
    percent->setProperty("text", QStringLiteral("40"));
    measurementPercent->setProperty("text", QStringLiteral("0"));
    QVERIFY(QMetaObject::invokeMethod(save, "clicked"));
    QVERIFY(dialog->property("visible").toBool());
    measurementPercent->setProperty("text", QStringLiteral("30"));
    amplitude->setProperty("text", QStringLiteral("101"));
    QVERIFY(QMetaObject::invokeMethod(save, "clicked"));
    QVERIFY(dialog->property("visible").toBool());
    amplitude->setProperty("text", QStringLiteral("2.5"));
    QVERIFY(QMetaObject::invokeMethod(save, "clicked"));
    QTRY_VERIFY(!dialog->property("visible").toBool());
    QVERIFY(!controller->running());
    QVERIFY(!controller->simulationActive());
    QCOMPARE(Options::load().toMap(), controller->simulationOptions());
    QVERIFY(QMetaObject::invokeMethod(settings, "clicked"));
    QTRY_VERIFY(dialog->property("visible").toBool());
    QCOMPARE(minimum->property("text").toString(), QStringLiteral("58"));
    QCOMPARE(measurementInterval->property("text").toString(), QStringLiteral("1"));
    QCOMPARE(percent->property("text").toString(), QStringLiteral("40"));
    QCOMPARE(measurementPercent->property("text").toString(), QStringLiteral("30"));
    QCOMPARE(amplitude->property("text").toString(), QStringLiteral("2.5"));
    QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
    QTRY_VERIFY(!dialog->property("visible").toBool());
    QVERIFY(importTable(*controller, measurementTable(3)));
    QVERIFY(listen(*controller));
    QTRY_VERIFY(button->property("enabled").toBool());
    QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
    QTRY_COMPARE(controller->simulationState(), int(Simulation::Running));
    QVERIFY(button->property("checked").toBool());
    QVERIFY(!settings->property("enabled").toBool());
    QCOMPARE(controller->simulationOptions().value(QStringLiteral("measurementIntervalMs")).toInt(), 1000);
    QCOMPARE(controller->simulationOptions().value(QStringLiteral("statusChangeIntervalMs")).toInt(), 1000);
    QCOMPARE(controller->simulationOptions().value(QStringLiteral("statusChangePercent")).toInt(), 40);
    QCOMPARE(controller->simulationOptions().value(QStringLiteral("measurementChangePercent")).toInt(), 30);
    QCOMPARE(controller->simulationOptions().value(QStringLiteral("measurementAmplitudePercent")).toDouble(), 2.5);
    QCOMPARE(status->property("text").toString(), controller->simulationStatus());
    auto *send = page->findChild<QObject *>(QStringLiteral("btn_104srv_send"));
    auto *test = page->findChild<QObject *>(QStringLiteral("chk_104srv_testflag"));
    QVERIFY(send && test);
    QVERIFY(!send->property("enabled").toBool());
    QVERIFY(!test->property("enabled").toBool());
    item->setVisible(false);
    QVERIFY(controller->simulationActive());
    item->setVisible(true);
    QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
    QTRY_VERIFY(!controller->simulationActive());
    QVERIFY(!button->property("checked").toBool());
    QVERIFY(controller->running());
    QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
    QTRY_COMPARE(controller->simulationState(), int(Simulation::Running));
    QVERIFY(button->property("checked").toBool());
    QVERIFY(!dialog->property("visible").toBool());
    QVERIFY(QMetaObject::invokeMethod(button, "clicked"));
    QTRY_VERIFY(!controller->simulationActive());
    controller->stop();
    QTRY_VERIFY(!controller->busy());
    QCOMPARE(warnings.size(), 0);
}

void Iec104ServerSimulationTest::englishOfflineSimulationFeedback()
{
    LanguageService language;
    QVERIFY(language.setLanguage(QStringLiteral("en")));
    QQmlEngine engine;
    QSignalSpy warnings(&engine, &QQmlEngine::warnings);
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/qt/qml/PowerComm/IEC104/Iec104ServerPage.qml")));
    std::unique_ptr<QObject> page(component.create());
    QVERIFY2(page, qPrintable(component.errorString()));
    QQuickWindow window;
    window.resize(1120, 720);
    auto *item = qobject_cast<QQuickItem *>(page.get());
    QVERIFY(item);
    item->setParentItem(window.contentItem());
    item->setSize(QSizeF(1120, 720));
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const auto find = [&](const char *name) { return page->findChild<QObject *>(QString::fromLatin1(name)); };
    auto *controller = page->findChild<Iec104ServerController *>();
    auto *endpoint = find("lbl_104srv_effective");
    auto *status = find("lbl_104srv_simulation_status");
    auto *settings = find("btn_104srv_simulation_settings");
    auto *dialog = find("dlg_104srv_simulation");
    auto *save = find("btn_104srv_simulation_save");
    auto *minimum = find("le_104srv_simulation_minimum");
    auto *error = find("lbl_104srv_simulation_error");
    QVERIFY(controller && endpoint && status && settings && dialog && save && minimum && error);
    const auto text = [](QObject *object) { return object->property("text").toString(); };
    QVERIFY(!controller->running());
    QCOMPARE(text(endpoint), QStringLiteral("Configured 0.0.0.0:2404 · CA 1"));
    QVERIFY(text(status).startsWith(QStringLiteral("Simulation stopped")));
    QVERIFY(QMetaObject::invokeMethod(settings, "clicked"));
    QTRY_VERIFY(dialog->property("visible").toBool());
    QCOMPARE(dialog->property("title").toString(), QStringLiteral("Gateway data simulation"));
    QCOMPARE(minimum->property("label").toString(), QStringLiteral("Minimum"));
    QCOMPARE(text(save), QStringLiteral("Save settings"));

    minimum->setProperty("text", QString());
    QVERIFY(QMetaObject::invokeMethod(save, "clicked"));
    QCOMPARE(text(error), QStringLiteral("Enter valid numbers, percentages, and intervals."));
    minimum->setProperty("text", QStringLiteral("200"));
    QVERIFY(QMetaObject::invokeMethod(save, "clicked"));
    QVERIFY(text(error).startsWith(QStringLiteral("Check the simulation range and intervals.")));
    QVERIFY(dialog->property("visible").toBool());
    minimum->setProperty("text", QStringLiteral("42"));
    QVERIFY(QMetaObject::invokeMethod(save, "clicked"));
    QTRY_VERIFY(!dialog->property("visible").toBool());
    QVERIFY(!controller->running() && !controller->simulationActive());
    QVERIFY(QMetaObject::invokeMethod(settings, "clicked"));
    QTRY_VERIFY(dialog->property("visible").toBool());
    QCOMPARE(text(minimum), QStringLiteral("42"));
    QVERIFY(text(error).isEmpty());
    QCOMPARE(warnings.size(), 0);
}

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommToolsTests"));
    QCoreApplication::setApplicationName(QStringLiteral("Iec104ServerSimulation"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QTemporaryDir settings;
    if (!settings.isValid()) return 1;
    settingsRoot = settings.path();
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsRoot);
    Iec104ServerSimulationTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstiec104serversimulation.moc"
