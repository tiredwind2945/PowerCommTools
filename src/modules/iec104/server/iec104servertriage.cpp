#include "iec104servertriage.h"

#include <QCoreApplication>

namespace Iec104ServerTriage {
namespace {

/// 服务端五步：与客户端不同，子站是被动方，所以"点表就绪"要先于"数据上送"。
constexpr int listeningStep = 0;
constexpr int sessionStep = 1;
constexpr int transferStep = 2;
constexpr int pointTableStep = 3;

QString tr(const char *text)
{
    return QCoreApplication::translate("Iec104ServerTriage", text);
}

QVector<Step> makeSteps(int failedIndex, const QString &failedText, int doneCount,
                        const QStringList &texts)
{
    QVector<Step> steps;
    steps.reserve(5);
    for (int index = 0; index < 5; ++index) {
        Step step;
        if (index == failedIndex) {
            step.state = StepState::Failed;
            step.text = failedText;
        } else if (index < doneCount) {
            step.state = StepState::Done;
            step.text = texts.value(index, QStringLiteral("—"));
        } else {
            step.state = StepState::Skipped;
            step.text = texts.value(index, QStringLiteral("—"));
        }
        steps.append(step);
    }
    return steps;
}

Verdict idle()
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("idle");
    verdict.severity = Severity::Ok;
    verdict.where = tr("尚未开始排查");
    verdict.headline = tr("还没有启动监听，没有可判定的过程");
    verdict.reason = tr("点「启动监听」后这里给出主站能不能连、有没有进入数据传输、数据有没有上送。");
    verdict.steps = makeSteps(-1, {}, 0, {});
    verdict.boundary = tr("未监听时不下任何结论。");
    return verdict;
}

Verdict busy()
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("busy");
    verdict.severity = Severity::Ok;
    verdict.where = tr("正在切换监听状态");
    verdict.headline = tr("正在启动或停止监听，尚无结论");
    verdict.reason = tr("等本次操作结束后再刷新。");
    verdict.steps = makeSteps(-1, {}, 0, {});
    verdict.boundary = tr("状态切换过程中不下结论。");
    return verdict;
}

Verdict startFailed(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("start-failed");
    verdict.severity = Severity::Critical;
    verdict.where = tr("卡在第 1 步 · 监听建立");
    verdict.headline = tr("监听没有启动成功");
    verdict.reason = input.startError.isEmpty()
        ? tr("启动监听失败，但没有拿到具体原因。")
        : tr("启动监听失败：%1").arg(input.startError);
    verdict.actions = {tr("端口被占用时换一个端口，或先停掉占用该端口的程序。"),
                       tr("确认监听地址属于本机网卡；一般留空表示监听全部地址。"),
                       tr("1024 以下端口在部分系统需要提权。")};
    verdict.excluded = {{tr("配置已提交"), true}, {tr("监听未建立"), false}};
    verdict.steps = makeSteps(listeningStep, tr("启动失败"), 0, {});
    verdict.boundary = tr("失败原因来自本端错误码/系统提示，不代表对端网络状况。");
    return verdict;
}

Verdict noSession(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("no-session");
    verdict.severity = Severity::Warning;
    verdict.where = tr("卡在第 2 步 · 主站会话");
    verdict.headline = tr("正在监听，但还没有主站连上来");
    verdict.reason = tr("本端已在 %1 端口监听（允许 %2 个会话），当前连接数 0；"
                        "尚不能判断主站是否尝试连接或原因。")
                         .arg(input.listenPort)
                         .arg(input.maximumClients);
    verdict.actions = {tr("核对主站配置的 IP 与端口是否是本机、本端口。"),
                       tr("在本机防火墙/安全组放行该端口。"),
                       tr("主站若绑定白名单，确认本机地址已加入。")};
    verdict.excluded = {{tr("监听已建立"), true}, {tr("尚无主站连接"), false}};
    verdict.steps = makeSteps(sessionStep, tr("无连接"), 1, {tr("已监听")});
    verdict.boundary = tr("只能在主站侧抓包确认它是否发出连接；本端只能看到“没有连上来”。");
    return verdict;
}

Verdict notActive(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("not-active");
    verdict.severity = Severity::Warning;
    verdict.where = tr("卡在第 3 步 · 数据传输");
    verdict.headline = tr("主站已连接，但没有进入数据传输");
    verdict.reason = tr("当前有 %1 条 TCP 连接，其中 STARTDT 已确认 %2 条。"
                        "连接只是 TCP 层通了，数据传输要等主站发出 STARTDT。")
                         .arg(input.clientCount)
                         .arg(input.activeClientCount);
    verdict.actions = {tr("在主站侧确认已发送启动数据传输（STARTDT）。"),
                       tr("若主站发过 STARTDT 仍无确认，检查本端是否只建立了 TCP。"),
                       tr("确认连上来的确实是 104 主站，而不是端口扫描或其它服务。")};
    verdict.excluded = {{tr("监听已建立"), true}, {tr("已有 TCP 连接"), true},
                        {tr("未进入数据传输"), false}};
    verdict.steps = makeSteps(transferStep, tr("未确认 STARTDT"), 2,
                              {tr("已监听"), tr("%1 条连接").arg(input.clientCount), {}, {}, {}});
    verdict.boundary = tr("STARTDT 由主站发起；本端无法代替主站激活链路。");
    return verdict;
}

Verdict noPoints(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("no-points");
    verdict.severity = Severity::Warning;
    verdict.where = tr("卡在第 4 步 · 点表就绪");
    verdict.headline = tr("会话已激活，但还没有导入点表");
    verdict.reason = tr("已有主站会话进入数据传输，本端点表为空。"
                        "基于点表的总召数据和点值上送缺少数据源。");
    verdict.actions = {tr("先停止监听，导入点表后再启动（监听中不允许换表）。"),
                       tr("点表需包含主站要读的点号与类型，否则总召仍为空。")};
    verdict.excluded = {{tr("已有活动会话"), true}, {tr("点表为空"), false}};
    verdict.steps = makeSteps(pointTableStep, tr("未导入"), 3,
                              {tr("已监听"), tr("已连接"), tr("已激活"), {}, {}});
    verdict.boundary = tr("点表为空是本端观察到的配置状态，不能据此判断主站侧情况。");
    return verdict;
}

Verdict noUpload(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("no-upload");
    verdict.severity = Severity::Warning;
    verdict.where = tr("第 5 步 · 数据上送待确认");
    verdict.applicability = Applicability::Insufficient;
    verdict.headline = tr("尚未观察到当前活动会话发送业务数据");
    verdict.reason = tr("已激活会话 %1 条、点表 %2 点；当前活动会话中没有观察到业务数据帧。"
                        "监听周期累计发送报文 %3 条，其中可能包含控制帧或其他会话的报文。")
                         .arg(input.activeClientCount)
                         .arg(input.pointCount)
                         .arg(input.sentFrames);
    verdict.actions = {tr("让主站发起一次站总召，观察本端是否出现应答。"),
                       tr("核对公共地址（CA）是否与主站一致：不一致的请求会被丢弃。"),
                       tr("手动赋值一个点并选择立即上送，验证上送链路。")};
    verdict.excluded = {{tr("已有活动会话"), true}, {tr("点表不为空"), true}};
    verdict.steps = makeSteps(-1, {}, 4,
                              {tr("已监听"), tr("已连接"), tr("已激活"),
                               tr("%1 点").arg(input.pointCount), tr("证据不足")});
    verdict.boundary = tr("未观察到不等于没有发送；请结合本端日志及两端抓包确认请求和响应。");
    return verdict;
}

Verdict healthy(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("healthy");
    verdict.severity = input.sessionsWithBusinessData < input.activeClientCount
        ? Severity::Warning : Severity::Ok;
    verdict.where = tr("已观察到本端发送业务数据");
    verdict.headline = tr("部分已观察项目未发现异常");
    verdict.reason = tr("监听中，活动会话 %1 条，其中 %2 条观察到本端发送业务数据帧；"
                        "点表 %3 点。其他会话及主站处理结果仍需核实。")
                         .arg(input.activeClientCount)
                         .arg(input.sessionsWithBusinessData)
                         .arg(input.pointCount);
    verdict.excluded = {{tr("监听已建立"), true}, {tr("主站已激活"), true},
                        {tr("已观察到本端业务数据发送"), true}};
    verdict.steps = makeSteps(-1, {}, input.sessionsWithBusinessData == input.activeClientCount ? 5 : 4,
                              {tr("已监听"), tr("%1 条连接").arg(input.clientCount),
                               tr("已激活"), tr("%1 点").arg(input.pointCount),
                               tr("%1/%2 条会话已观察到").arg(input.sessionsWithBusinessData).arg(input.activeClientCount)});
    verdict.boundary = tr("本端发送帧不代表主站已经收到或正确处理；未观察到的会话仍需核实。");
    return verdict;
}

bool sceneHolds(const QString &key, const Input &input)
{
    if (key == QLatin1String("idle")) {
        return !input.running && !input.busy && input.startError.isEmpty();
    }
    if (key == QLatin1String("busy"))
        return input.busy;
    if (key == QLatin1String("start-failed")) {
        return !input.running && !input.busy && !input.startError.isEmpty();
    }
    if (key == QLatin1String("no-session"))
        return input.running && input.clientCount == 0;
    if (key == QLatin1String("not-active")) {
        return input.running && input.clientCount > 0 && input.activeClientCount == 0;
    }
    if (key == QLatin1String("no-points")) {
        return input.running && input.activeClientCount > 0 && input.pointCount == 0;
    }
    if (key == QLatin1String("no-upload")) {
        return input.running && input.activeClientCount > 0 && input.pointCount > 0
            && input.sessionsWithBusinessData == 0;
    }
    if (key == QLatin1String("healthy")) {
        return input.running && input.activeClientCount > 0 && input.pointCount > 0
            && input.sessionsWithBusinessData > 0;
    }
    return false;
}

Verdict buildScene(const QString &key, const Input &input)
{
    if (key == QLatin1String("idle"))
        return idle();
    if (key == QLatin1String("busy"))
        return busy();
    if (key == QLatin1String("start-failed"))
        return startFailed(input);
    if (key == QLatin1String("no-session"))
        return noSession(input);
    if (key == QLatin1String("not-active"))
        return notActive(input);
    if (key == QLatin1String("no-points"))
        return noPoints(input);
    if (key == QLatin1String("no-upload"))
        return noUpload(input);
    return healthy(input);
}

} // namespace

QStringList sceneKeys()
{
    return {QStringLiteral("idle"), QStringLiteral("busy"),
            QStringLiteral("start-failed"), QStringLiteral("no-session"),
            QStringLiteral("not-active"), QStringLiteral("no-points"),
            QStringLiteral("no-upload"), QStringLiteral("healthy")};
}

QString sceneTitle(const QString &sceneKey)
{
    if (sceneKey == QLatin1String("idle"))
        return tr("未启动监听");
    if (sceneKey == QLatin1String("busy"))
        return tr("正在切换状态");
    if (sceneKey == QLatin1String("start-failed"))
        return tr("监听启动失败");
    if (sceneKey == QLatin1String("no-session"))
        return tr("没有主站连接");
    if (sceneKey == QLatin1String("not-active"))
        return tr("未进入数据传输");
    if (sceneKey == QLatin1String("no-points"))
        return tr("未导入点表");
    if (sceneKey == QLatin1String("no-upload"))
        return tr("业务数据证据不足");
    return tr("已观察到业务数据发送");
}

Verdict evaluate(const Input &input)
{
    if (input.busy)
        return busy();
    if (!input.running && !input.startError.isEmpty())
        return startFailed(input);
    if (!input.running)
        return idle();
    if (input.clientCount == 0)
        return noSession(input);
    if (input.activeClientCount == 0)
        return notActive(input);
    if (input.pointCount == 0)
        return noPoints(input);
    if (input.sessionsWithBusinessData == 0)
        return noUpload(input);
    return healthy(input);
}

Verdict evaluateScene(const QString &sceneKey, const Input &input)
{
    Verdict verdict = buildScene(sceneKey, input);
    if (sceneHolds(sceneKey, input)) {
        if (sceneKey != QLatin1String("no-upload"))
            verdict.applicability = Applicability::Holds;
        return verdict;
    }

    if (sceneKey == QLatin1String("healthy") && input.running
        && input.activeClientCount > 0 && input.pointCount > 0
        && input.sessionsWithBusinessData == 0) {
        verdict = noUpload(input);
        verdict.sceneKey = sceneKey;
        return verdict;
    }
    if (sceneKey == QLatin1String("no-upload") && input.running
        && input.pointCount > 0 && input.sessionsWithBusinessData > 0
        && input.sessionsWithBusinessData < input.activeClientCount) {
        verdict = healthy(input);
        verdict.sceneKey = sceneKey;
        verdict.applicability = Applicability::Insufficient;
        return verdict;
    }

    // 不成立时不能保留该场景"假设成立时"的失败步骤与已排除结论：
    // 那会让界面同时出现绿色"不满足该情况"和红色的"第 N 步失败"。
    verdict.applicability = Applicability::DoesNotHold;
    verdict.severity = Severity::Ok;
    verdict.where = tr("手动查看 · 本次会话不成立");
    verdict.excluded.clear();
    for (Step &step : verdict.steps) {
        step.state = StepState::Skipped;
        step.text = QStringLiteral("—");
    }
    QString observed;
    if (!input.running) {
        observed = input.startError.isEmpty() ? tr("本端尚未启动监听")
                                             : tr("本端监听启动失败");
    } else if (input.clientCount == 0) {
        observed = tr("本端正在监听，但没有主站连接");
    } else if (input.activeClientCount == 0) {
        observed = tr("有 %1 条连接，但都未进入数据传输").arg(input.clientCount);
    } else if (input.pointCount == 0) {
        observed = tr("已激活会话，但没有导入点表");
    } else {
        observed = tr("已激活会话、点表 %1 点，%2 条会话观察到业务数据帧")
                       .arg(input.pointCount).arg(input.sessionsWithBusinessData);
    }
    verdict.headline = tr("本次会话不满足该情况");
    verdict.reason = tr("%1，因此“%2”不成立。%3").arg(observed, sceneTitle(sceneKey),
                                                     verdict.reason);
    verdict.actions.clear();
    verdict.boundary = tr("手动查看只按该场景的规则重算，不借用自动判定的证据。");
    return verdict;
}

} // namespace Iec104ServerTriage
