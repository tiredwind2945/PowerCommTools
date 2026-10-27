#include "iec104triage.h"

#include <QCoreApplication>
#include <QtTest>

using namespace Iec104Triage;

namespace {

/// 一次"快速失败、未收到任何字节"的连接尝试。
Input refusedInput()
{
    Input input;
    input.attemptFailed = true;
    input.attemptDurationMs = 120;
    input.attemptReceivedFrames = 0;
    input.lastError = QStringLiteral("IEC104 连接失败（目标不可达或拒绝）");
    return input;
}

Input connectedInput()
{
    Input input;
    input.connected = true;
    return input;
}

}

/// 覆盖快速排查的判定契约：五步骨架、自动归类、手动查看时的"成立/不成立/证据不足"。
/// 只看会话事实，不解析报文。
class Iec104TriageTest : public QObject
{
    Q_OBJECT

private slots:
    void classifiesFastTcpFailureAsRefused();
    void classifiesSlowTcpFailureAsTimeout();
    void classifiesStartdtWhenPeerSentBytes();
    void classifiesGeneralInterrogationRejected();
    void classifiesGeneralInterrogationTimeout();
    void reportsIdleBeforeAnyConnection();
    void reportsHeartbeatWhenNoData();
    void disconnectLoopOutranksOtherScenes();
    void healthyAfterDataArrives();
    void classifiesPartialInterrogation();
    void ignoresPartialWithoutPointTable();
    void classifiesAllInvalidQuality();
    void keepsPartialWhenSomeQualityValid();
    void classifiesStaleTimestamp();
    void classifiesClockSkewAsTimezone();
    void staleDataRequiresFreshDataFlow();
    void generalInterrogationRejectedHasDistinctWording();
    void classifiesMissingSpontaneous();
    void manualSceneRefusesWhenNotHolding();
    void manualSceneWithoutEvidenceIsInsufficient();
    void alwaysProducesFiveSteps();
    void exposesSceneCatalog();
};

void Iec104TriageTest::classifiesFastTcpFailureAsRefused()
{
    const Verdict verdict = evaluate(refusedInput());
    QCOMPARE(verdict.sceneKey, QStringLiteral("tcp-refused"));
    QCOMPARE(verdict.severity, Severity::Critical);
    QCOMPARE(verdict.steps.size(), 5);
    QCOMPARE(verdict.steps.at(0).state, StepState::Failed);
    QVERIFY(verdict.reason.contains(QStringLiteral("120")));
    QVERIFY(!verdict.actions.isEmpty());
    // 结论不能声称收到了 RST：我们只看到"快速失败"。
    QVERIFY(!verdict.reason.contains(QStringLiteral("RST")));
}

void Iec104TriageTest::classifiesSlowTcpFailureAsTimeout()
{
    Input input = refusedInput();
    input.attemptDurationMs = 21000;
    const Verdict verdict = evaluate(input);
    QCOMPARE(verdict.sceneKey, QStringLiteral("tcp-timeout"));
    QCOMPARE(verdict.steps.at(0).state, StepState::Failed);
}

void Iec104TriageTest::classifiesStartdtWhenPeerSentBytes()
{
    Input input = refusedInput();
    input.attemptReceivedFrames = 2;   // 对端发过 U 帧，说明 TCP 已通
    const Verdict verdict = evaluate(input);
    QCOMPARE(verdict.sceneKey, QStringLiteral("startdt"));
    // TCP 那一步应标记为已完成，失败点在 STARTDT。
    QCOMPARE(verdict.steps.at(0).state, StepState::Done);
    QCOMPARE(verdict.steps.at(1).state, StepState::Failed);
}

void Iec104TriageTest::classifiesGeneralInterrogationRejected()
{
    Input input = connectedInput();
    input.interrogationFailed = true;
    input.interrogationTimedOut = false;
    const Verdict verdict = evaluate(input);
    QCOMPARE(verdict.sceneKey, QStringLiteral("gi-none"));
    QCOMPARE(verdict.steps.at(3).state, StepState::Failed);
}

void Iec104TriageTest::classifiesGeneralInterrogationTimeout()
{
    Input input = connectedInput();
    input.interrogationFailed = true;
    input.interrogationTimedOut = true;
    input.receivedDataCount = 642;
    const Verdict verdict = evaluate(input);
    // 超时意味着没有收到结束帧：必须是"中断"，不能混成"部分数据"。
    QCOMPARE(verdict.sceneKey, QStringLiteral("gi-aborted"));
    QVERIFY(verdict.reason.contains(QStringLiteral("642")));
}

void Iec104TriageTest::reportsIdleBeforeAnyConnection()
{
    // 还没连接时不能报"未发现异常"：那会把"没开始"说成"一切正常"。
    const Verdict verdict = evaluate(Input{});
    QCOMPARE(verdict.sceneKey, QStringLiteral("idle"));
    QCOMPARE(verdict.severity, Severity::Ok);
    QCOMPARE(verdict.steps.size(), 5);
}

void Iec104TriageTest::reportsHeartbeatWhenNoData()
{
    Input input = connectedInput();
    const Verdict verdict = evaluate(input);
    QCOMPARE(verdict.sceneKey, QStringLiteral("heartbeat"));
    QCOMPARE(verdict.severity, Severity::Warning);
    QCOMPARE(verdict.steps.at(4).state, StepState::Failed);
}

void Iec104TriageTest::disconnectLoopOutranksOtherScenes()
{
    Input input = connectedInput();
    input.disconnectCount = 3;
    input.receivedDataCount = 100;
    const Verdict verdict = evaluate(input);
    QCOMPARE(verdict.sceneKey, QStringLiteral("drop-loop"));
    QVERIFY(verdict.headline.contains(QStringLiteral("3")));
}

void Iec104TriageTest::healthyAfterDataArrives()
{
    Input input = connectedInput();
    input.interrogationCompleted = true;
    input.receivedDataCount = 1290;
    input.lastDataAgeMs = 800;
    const Verdict verdict = evaluate(input);
    QCOMPARE(verdict.sceneKey, QStringLiteral("healthy"));
    QCOMPARE(verdict.severity, Severity::Ok);
}

void Iec104TriageTest::classifiesPartialInterrogation()
{
    Input input = connectedInput();
    input.interrogationCompleted = true;
    input.giDefinedPoints = 1290;
    input.giReceivedPoints = 1187;
    input.receivedDataCount = 1187;
    input.giMissingPoints = 103;
    input.giMissingExamples = {QStringLiteral("0x004003 主变油温")};
    input.giValidQuality = 1187;

    const Verdict verdict = evaluate(input);
    QCOMPARE(verdict.sceneKey, QStringLiteral("gi-partial"));
    QCOMPARE(verdict.severity, Severity::Warning);
    QVERIFY(verdict.headline.contains(QStringLiteral("1187")));
    QVERIFY(verdict.headline.contains(QStringLiteral("1290")));
    QVERIFY(verdict.reason.contains(QStringLiteral("主变油温")));
    QCOMPARE(verdict.steps.at(3).state, StepState::Failed);
}

void Iec104TriageTest::ignoresPartialWithoutPointTable()
{
    // 没有点表就没有比对基准：不能凭空报"缺 1290 点"。
    Input input = connectedInput();
    input.interrogationCompleted = true;
    input.giReceivedPoints = 1187;
    input.receivedDataCount = 1187;
    input.giDefinedPoints = 0;
    input.giValidQuality = 1187;
    QCOMPARE(evaluate(input).sceneKey, QStringLiteral("healthy"));
}

void Iec104TriageTest::classifiesAllInvalidQuality()
{
    Input input = connectedInput();
    input.interrogationCompleted = true;
    input.giReceivedPoints = 1290;
    input.receivedDataCount = 1290;
    input.giInvalidQuality = 1290;
    input.giValidQuality = 0;
    const Verdict verdict = evaluate(input);
    QCOMPARE(verdict.sceneKey, QStringLiteral("all-invalid"));
    QVERIFY(verdict.reason.contains(QStringLiteral("1290")));
}

void Iec104TriageTest::keepsPartialWhenSomeQualityValid()
{
    Input input = connectedInput();
    input.interrogationCompleted = true;
    input.giReceivedPoints = 1290;
    input.receivedDataCount = 1290;
    input.giInvalidQuality = 1289;
    input.giValidQuality = 1;
    input.giDefinedPoints = 1290;
    input.giMissingPoints = 0;
    // 只要有一个有效点，就不能断言"全部无效"。
    QCOMPARE(evaluate(input).sceneKey, QStringLiteral("healthy"));
}

void Iec104TriageTest::classifiesStaleTimestamp()
{
    Input input = connectedInput();
    input.interrogationCompleted = true;
    input.receivedDataCount = 1290;
    input.timestampFromDevice = true;
    input.lastTimestampAgeMs = 18 * 60 * 1000;   // 18 分钟，且不是整小时
    input.lastDataAgeMs = 3000;                 // 帧流仍在到达，"报文在送"前提成立
    input.giCompletedAgeMs = 1000;
    input.spontaneousSinceGi = 5;

    const Verdict verdict = evaluate(input);
    QCOMPARE(verdict.sceneKey, QStringLiteral("stale-data"));
    QVERIFY(verdict.reason.contains(QStringLiteral("未刷新")));
}

void Iec104TriageTest::classifiesClockSkewAsTimezone()
{
    Input input = connectedInput();
    input.interrogationCompleted = true;
    input.receivedDataCount = 1290;
    input.timestampFromDevice = true;
    input.lastTimestampAgeMs = 60 * 60 * 1000 + 2000;  // 整小时 + 2 秒
    input.lastDataAgeMs = 3000;
    input.giCompletedAgeMs = 1000;
    input.spontaneousSinceGi = 5;

    const Verdict verdict = evaluate(input);
    QCOMPARE(verdict.sceneKey, QStringLiteral("stale-data"));
    // 同一个检查，两种解释必须分开写，否则会误导现场去重启采集。
    QVERIFY(verdict.reason.contains(QStringLiteral("时区")));
}

void Iec104TriageTest::staleDataRequiresFreshDataFlow()
{
    // 时标落后 18 分钟，但数据流本身 10 分钟前就停了：
    // "报文在送"前提不成立，不能再按"时标不刷新"误导现场去查采集。
    Input input = connectedInput();
    input.interrogationCompleted = true;
    input.receivedDataCount = 1290;
    input.timestampFromDevice = true;
    input.lastTimestampAgeMs = 18 * 60 * 1000;
    input.lastDataAgeMs = 10 * 60 * 1000;
    input.giCompletedAgeMs = 1000;
    input.spontaneousSinceGi = 5;
    QCOMPARE(evaluate(input).sceneKey, QStringLiteral("healthy"));

    // 手动查看同一场景也必须明确说不成立。
    const Verdict manual = evaluateScene(QStringLiteral("stale-data"), input);
    QCOMPARE(manual.applicability, Applicability::DoesNotHold);
}

void Iec104TriageTest::generalInterrogationRejectedHasDistinctWording()
{
    // 被否定 = 装置收到了请求并明确拒绝，文案不能再说"没有任何应答"。
    Input input = connectedInput();
    input.interrogationFailed = true;
    input.interrogationTimedOut = false;
    const Verdict verdict = evaluate(input);
    QCOMPARE(verdict.sceneKey, QStringLiteral("gi-none"));
    QVERIFY(verdict.headline.contains(QStringLiteral("否定")));
    QVERIFY(!verdict.reason.contains(QStringLiteral("没有任何应答")));
    QVERIFY(verdict.boundary.contains(QStringLiteral("收到了请求")));

    // 静默路径保持原有措辞。
    Input silent = connectedInput();
    silent.interrogationPending = true;
    silent.interrogationElapsedMs = 20 * 1000;
    const Verdict quiet = evaluate(silent);
    QCOMPARE(quiet.sceneKey, QStringLiteral("gi-none"));
    QVERIFY(quiet.headline.contains(QStringLiteral("没有任何应答")));
}

void Iec104TriageTest::classifiesMissingSpontaneous()
{
    Input input = connectedInput();
    input.interrogationCompleted = true;
    input.receivedDataCount = 1290;
    input.giValidQuality = 1290;
    input.giCompletedAgeMs = 70 * 1000;
    input.spontaneousSinceGi = 0;

    const Verdict verdict = evaluate(input);
    QCOMPARE(verdict.sceneKey, QStringLiteral("no-spontaneous"));
    QVERIFY(verdict.boundary.contains(QStringLiteral("未见响应")));

    // 观察窗未结束前不下结论。
    input.giCompletedAgeMs = 30 * 1000;
    QCOMPARE(evaluate(input).sceneKey, QStringLiteral("healthy"));
}

void Iec104TriageTest::manualSceneRefusesWhenNotHolding()
{
    // 会话卡在 TCP，用户却手动查看"总召没反应"：必须明确说不成立。
    const Verdict verdict = evaluateScene(QStringLiteral("gi-none"), refusedInput());
    QCOMPARE(verdict.applicability, Applicability::DoesNotHold);
    QVERIFY(verdict.headline.contains(QStringLiteral("不满足")));
    QVERIFY(verdict.reason.contains(QStringLiteral("不成立")));
    QVERIFY(verdict.actions.isEmpty());
    QCOMPARE(verdict.steps.size(), 5);

    // 反过来：场景成立时不能被误标。
    Input giInput = connectedInput();
    giInput.interrogationFailed = true;
    const Verdict holding = evaluateScene(QStringLiteral("gi-none"), giInput);
    QCOMPARE(holding.applicability, Applicability::Holds);
}

void Iec104TriageTest::manualSceneWithoutEvidenceIsInsufficient()
{
    // "我一连主站就断"无法从本方日志判断，只能给证据不足。
    const Verdict verdict = evaluateScene(QStringLiteral("master-kicked"), connectedInput());
    QCOMPARE(verdict.applicability, Applicability::Insufficient);
    QVERIFY(!verdict.boundary.isEmpty());
}

void Iec104TriageTest::alwaysProducesFiveSteps()
{
    const QVector<Input> inputs{refusedInput(), connectedInput()};
    for (const Input &input : inputs) {
        const Verdict verdict = evaluate(input);
        QCOMPARE(verdict.steps.size(), 5);
    }
}

void Iec104TriageTest::exposesSceneCatalog()
{
    const QStringList keys = sceneKeys();
    QVERIFY(keys.contains(QStringLiteral("tcp-refused")));
    QVERIFY(keys.contains(QStringLiteral("gi-aborted")));
    QVERIFY(keys.contains(QStringLiteral("gi-partial")));
    QVERIFY(keys.contains(QStringLiteral("all-invalid")));
    QVERIFY(keys.contains(QStringLiteral("stale-data")));
    QVERIFY(keys.contains(QStringLiteral("no-spontaneous")));
    QVERIFY(keys.contains(QStringLiteral("idle")));
    QCOMPARE(keys.size(), 14);
    for (const QString &key : keys)
        QVERIFY(!sceneTitle(key).isEmpty());
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PowerCommTests"));
    QCoreApplication::setApplicationName(QStringLiteral("Iec104TriageTest"));
    Iec104TriageTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tstiec104triage.moc"
