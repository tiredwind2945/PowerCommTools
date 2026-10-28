#include "iec104servertriage.h"

#include <QCoreApplication>
#include <QtTest>

using namespace Iec104ServerTriage;

namespace {

Input listening()
{
    Input input;
    input.running = true;
    input.listenPort = 2404;
    input.maximumClients = 5;
    return input;
}

Input activeSession()
{
    Input input = listening();
    input.clientCount = 1;
    input.activeClientCount = 1;
    return input;
}

}

/// 服务端五步判定契约：监听 → 主站会话 → 数据传输 → 点表 → 上送，
/// 以及手动查看时的"成立 / 不成立"。
class Iec104ServerTriageTest : public QObject
{
    Q_OBJECT

private slots:
    void reportsIdleBeforeListening();
    void reportsStartFailureWithReason();
    void reportsNoSessionWhileListening();
    void reportsTcpOnlySession();
    void reportsMissingPointTable();
    void reportsNoUpload();
    void reportsObservedBusinessData();
    void manualSceneRefusesWhenNotHolding();
    void alwaysProducesFiveSteps();
    void exposesSceneCatalog();
};

void Iec104ServerTriageTest::reportsIdleBeforeListening()
{
    const Verdict verdict = evaluate(Input{});
    QCOMPARE(verdict.sceneKey, QStringLiteral("idle"));
    QCOMPARE(verdict.severity, Severity::Ok);
    QCOMPARE(verdict.steps.size(), 5);
}

void Iec104ServerTriageTest::reportsStartFailureWithReason()
{
    Input input;
    input.startError = QStringLiteral("端口 2404 已被占用");
    const Verdict verdict = evaluate(input);
    QCOMPARE(verdict.sceneKey, QStringLiteral("start-failed"));
    QVERIFY(verdict.reason.contains(QStringLiteral("2404")));
    QCOMPARE(verdict.steps.at(0).state, StepState::Failed);
}

void Iec104ServerTriageTest::reportsNoSessionWhileListening()
{
    const Verdict verdict = evaluate(listening());
    QCOMPARE(verdict.sceneKey, QStringLiteral("no-session"));
    QVERIFY(verdict.reason.contains(QStringLiteral("2404")));
    QCOMPARE(verdict.steps.at(1).state, StepState::Failed);
}

void Iec104ServerTriageTest::reportsTcpOnlySession()
{
    Input input = listening();
    input.clientCount = 2;          // 连上来两条，但都没有 STARTDT
    const Verdict verdict = evaluate(input);
    QCOMPARE(verdict.sceneKey, QStringLiteral("not-active"));
    QVERIFY(verdict.reason.contains(QStringLiteral("2")));
    QCOMPARE(verdict.steps.at(2).state, StepState::Failed);
}

void Iec104ServerTriageTest::reportsMissingPointTable()
{
    Input input = activeSession();
    const Verdict verdict = evaluate(input);
    QCOMPARE(verdict.sceneKey, QStringLiteral("no-points"));
    QCOMPARE(verdict.steps.at(3).state, StepState::Failed);
}

void Iec104ServerTriageTest::reportsNoUpload()
{
    Input input = activeSession();
    input.pointCount = 12;
    input.sentFrames = 40; // 控制帧和其他会话帧不能证明业务数据发送。
    const Verdict verdict = evaluate(input);
    QCOMPARE(verdict.sceneKey, QStringLiteral("no-upload"));
    QCOMPARE(verdict.applicability, Applicability::Insufficient);
    QCOMPARE(verdict.steps.at(4).state, StepState::Skipped);
    QVERIFY(verdict.boundary.contains(QStringLiteral("抓包")));
    QCOMPARE(evaluateScene(QStringLiteral("healthy"), input).applicability,
             Applicability::Insufficient);
}

void Iec104ServerTriageTest::reportsObservedBusinessData()
{
    Input input = activeSession();
    input.pointCount = 12;
    input.clientCount = 2;
    input.activeClientCount = 2;
    input.sessionsWithBusinessData = 1;
    input.sentFrames = 40;
    input.receivedFrames = 8;
    const Verdict verdict = evaluate(input);
    QCOMPARE(verdict.sceneKey, QStringLiteral("healthy"));
    QCOMPARE(verdict.severity, Severity::Warning);
    QCOMPARE(verdict.steps.at(4).state, StepState::Skipped);
    QVERIFY(verdict.reason.contains(QStringLiteral("1")));
    QCOMPARE(evaluateScene(QStringLiteral("no-upload"), input).applicability,
             Applicability::Insufficient);
    input.sessionsWithBusinessData = 2;
    QCOMPARE(evaluate(input).steps.at(4).state, StepState::Done);
}

void Iec104ServerTriageTest::manualSceneRefusesWhenNotHolding()
{
    // 本端没启动监听，用户却查看"没有主站连接"：必须说不成立。
    const Verdict verdict = evaluateScene(QStringLiteral("no-session"), Input{});
    QCOMPARE(verdict.applicability, Applicability::DoesNotHold);
    QVERIFY(verdict.headline.contains(QStringLiteral("不满足")));
    QVERIFY(verdict.actions.isEmpty());
    QCOMPARE(verdict.steps.size(), 5);
    // 不成立的场景不能保留假设的失败步骤与已排除结论：
    // 界面会因此同时出现绿色"不成立"和红色"第 N 步失败"。
    QVERIFY(verdict.excluded.isEmpty());
    QVERIFY(verdict.where.contains(QStringLiteral("不成立")));
    for (const Step &step : verdict.steps) {
        QCOMPARE(step.state, StepState::Skipped);
        QCOMPARE(step.text, QStringLiteral("—"));
    }

    // 反过来：监听中确实没有会话时必须成立。
    const Verdict holding = evaluateScene(QStringLiteral("no-session"), listening());
    QCOMPARE(holding.applicability, Applicability::Holds);
}

void Iec104ServerTriageTest::alwaysProducesFiveSteps()
{
    for (const Input &input : {Input{}, listening(), activeSession()}) {
        const Verdict verdict = evaluate(input);
        QCOMPARE(verdict.steps.size(), 5);
        QVERIFY(!verdict.headline.isEmpty());
    }
}

void Iec104ServerTriageTest::exposesSceneCatalog()
{
    const QStringList keys = sceneKeys();
    QCOMPARE(keys.size(), 8);
    for (const QString &key : keys)
        QVERIFY(!sceneTitle(key).isEmpty());
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommTests"));
    QCoreApplication::setApplicationName(QStringLiteral("Iec104ServerTriageTest"));
    Iec104ServerTriageTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstiec104servertriage.moc"
