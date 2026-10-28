#include "iec104triage.h"

#include <QCoreApplication>

namespace Iec104Triage {
namespace {

/// 本工具把 Core 的连接失败按"耗时 + 是否收到过字节"归类，而不是从错误文案猜原因：
///  - 未收到任何字节且很快失败：对端没有服务在响应（拒绝/端口关闭）；
///  - 未收到任何字节且耗时较长：请求没有得到任何回应（超时/被丢弃）；
///  - 收到过字节但没连上：TCP 已通，卡在 STARTDT 或对端不是 104。
constexpr qint64 fastFailureThresholdMs = 1500;
constexpr qint64 interrogationSilenceMs = 15000;
constexpr qint64 freshnessThresholdMs = 60000;
/// 装置时标落后超过该值即认为"报文在送、数据不新"。
constexpr qint64 staleTimestampThresholdMs = 5 * 60 * 1000;
/// 整小时容差：差值落在整小时附近时，时区/时钟比"数据未刷新"更可能。
constexpr qint64 wholeHourToleranceMs = 90 * 1000;
/// 总召完成后观察自发上送的时间窗。
constexpr qint64 spontaneousWindowMs = 60 * 1000;
/// 判定"报文在送"要求数据流仍在此新鲜窗口内；超过则帧流已停，
/// 时标落后只是"没有数据"的另一个表现，不能再声称周期报文在到达。
constexpr qint64 dataFlowFreshnessMs = 2 * 60 * 1000;

QString tr(const char *text)
{
    return QCoreApplication::translate("Iec104Triage", text);
}

QString durationText(qint64 milliseconds)
{
    if (milliseconds < 0)
        return {};
    if (milliseconds < 1000)
        return tr("%1 毫秒").arg(milliseconds);
    return tr("%1 秒").arg(QString::number(double(milliseconds) / 1000.0, 'f', 1));
}

QVector<Step> makeSteps(int failedIndex, const QString &failedText,
                        int doneCount, const QStringList &texts)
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

QVector<Step> pendingSteps(int runningIndex, const QString &runningText,
                           const QStringList &doneTexts = {})
{
    QVector<Step> steps;
    steps.reserve(5);
    for (int index = 0; index < 5; ++index) {
        Step step;
        if (index < runningIndex) {
            step.state = StepState::Done;
            step.text = doneTexts.value(index, QStringLiteral("—"));
        } else if (index == runningIndex) {
            step.state = StepState::Running;
            step.text = runningText;
        } else {
            step.state = StepState::Skipped;
            step.text = QStringLiteral("—");
        }
        steps.append(step);
    }
    return steps;
}

Verdict tcpRefused(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("tcp-refused");
    verdict.severity = Severity::Critical;
    verdict.where = tr("卡在第 1 步 · TCP 建立");
    verdict.headline = tr("连接被立即拒绝");
    verdict.reason = tr("本次尝试在 %1 内失败，且没有收到对端的任何字节——"
                        "说明目标端口上没有可用的 104 服务，或对端/防火墙直接拒绝了连接。")
                         .arg(durationText(input.attemptDurationMs));
    verdict.actions = {tr("确认装置 104 服务已启用，端口确实是 %1。").arg(2404),
                       tr("在本机用 telnet 复测同一端口；同样被拒说明问题不在本工具。"),
                       tr("装置若限制主站 IP，确认本机地址已加入白名单。")};
    verdict.excluded = {{tr("本机网络栈可用"), true},
                        {tr("目标 IP 可路由"), true},
                        {tr("端口无可用服务"), false}};
    verdict.steps = makeSteps(0, tr("被拒绝（未收到任何字节）"), 0, {});
    verdict.boundary = tr("未抓包时无法区分“对端拒绝”与“防火墙拒绝”；两者处理方式相同。");
    return verdict;
}

Verdict tcpTimeout(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("tcp-timeout");
    verdict.severity = Severity::Critical;
    verdict.where = tr("卡在第 1 步 · TCP 建立");
    verdict.headline = tr("连接请求没有得到任何回应（超时）");
    verdict.reason = tr("等了 %1 仍未建立连接，也没收到拒绝——典型的网络不通，"
                        "或路径上的防火墙把请求静默丢弃。")
                         .arg(durationText(input.attemptDurationMs));
    verdict.actions = {tr("先 ping 目标 IP，确认三层可达。"),
                       tr("telnet 目标端口复测：ICMP 通而端口不通，多为防火墙或装置未监听。"),
                       tr("多网卡现场确认本机绑定的网卡正确，必要时在高级设置里指定本地 IP。")};
    verdict.excluded = {{tr("本机已选路"), true},
                        {tr("目标未回应"), false}};
    verdict.steps = makeSteps(0, tr("无响应（超时）"), 0, {});
    verdict.boundary = tr("无抓包时无法区分“防火墙丢弃”与“路由不可达”，建议在装置侧抓包确认 SYN 是否到达。");
    return verdict;
}

Verdict startdt(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("startdt");
    verdict.severity = Severity::Critical;
    verdict.where = tr("卡在第 2 步 · STARTDT");
    verdict.headline = tr("TCP 已通，但启动数据传输没有确认");
    verdict.reason = tr("本次尝试已收到对端的 %1 个报文（说明 TCP 已建立、对端有应用层应答），"
                        "但没有进入 STARTDT 已确认状态。常见于端口被其它服务占用，"
                        "或中间设备只转发 TCP 不透传 104。")
                         .arg(input.attemptReceivedFrames);
    verdict.actions = {tr("确认连的是装置 104 端口，而不是同机上的 Web / 维护端口。"),
                       tr("让对端配合抓包，确认 STARTDT act 是否到达装置。"),
                       tr("若中间有网关 / 串口服务器，确认它原样透传 104。")};
    verdict.excluded = {{tr("TCP 已建立"), true},
                        {tr("对端有应用层应答"), true},
                        {tr("STARTDT 未确认"), false}};
    verdict.steps = makeSteps(1, tr("未确认（已收到对端报文）"), 1, {tr("已建立")});
    verdict.boundary = tr("Core 的 Connecting 同时覆盖 TCP 与 STARTDT；这里用“是否收到过字节”区分，"
                          "仍属推断，需对端抓包确认。");
    return verdict;
}

Verdict giNone(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("gi-none");
    verdict.severity = Severity::Critical;
    verdict.where = tr("卡在第 3–4 步 · 总召");
    // 两条路径到这里：请求被否定（收到了否定确认）与请求被静默丢弃（超时无应答）。
    // 前者证明装置收到了请求，文案不能再说"没有任何应答"。
    const bool rejected = input.interrogationFailed && !input.interrogationTimedOut;
    if (rejected) {
        verdict.headline = tr("总召请求被装置否定");
        verdict.reason = tr("装置对总召请求返回了否定确认：请求到达了，但装置拒绝执行。"
                            "链路本身是通的，最常见的原因是公共地址不一致——装置按自身 CA 过滤，"
                            "对不上就整帧丢弃，或在总召未被允许时直接否定。");
        verdict.excluded = {{tr("TCP 连接正常"), true},
                            {tr("STARTDT 已确认"), true},
                            {tr("链路测试正常"), true},
                            {tr("总召被否定"), false}};
        verdict.steps = makeSteps(3, tr("请求被否定"), 3,
                                  {tr("已建立"), tr("已确认"), tr("已发出"), {}, {}});
    } else {
        const QString waited = input.interrogationElapsedMs >= 0
            ? durationText(input.interrogationElapsedMs)
            : durationText(interrogationSilenceMs);
        verdict.headline = tr("总召请求发出后，装置没有任何应答");
        verdict.reason = tr("请求已发出并等待 %1，既没有激活确认，也没有过程数据；"
                            "同时链路测试正常，说明连接是活的，是装置没有理会这次请求。"
                            "最常见的原因是公共地址不一致：装置按自身 CA 过滤，对不上就整帧丢弃。")
                             .arg(waited);
        verdict.excluded = {{tr("TCP 连接正常"), true},
                            {tr("STARTDT 已确认"), true},
                            {tr("链路测试正常"), true},
                            {tr("总召无任何应答"), false}};
        verdict.steps = makeSteps(3, tr("15 秒内无应答"), 3,
                                  {tr("已建立"), tr("已确认"), tr("已发出"), {}, {}});
    }
    verdict.actions = {tr("核对装置的“主站地址 / 公共地址”，把本工具的公共地址改成一致后重连再总召。"),
                       tr("若装置支持广播地址，可临时用 CA=255 发一次总召；能收到数据就确认是 CA 问题。"),
                       tr("仍无应答时让对端抓包：请求到达但无响应，问题在装置侧参数或通道未投入。")};
    verdict.boundary = rejected
        ? tr("否定确认证明装置收到了请求；拒绝的具体原因需结合装置侧参数与日志定位。")
        : tr("“未见响应”只证明本方没收到；装置是否收到请求需对端抓包才能定论。");
    return verdict;
}

Verdict giAborted(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("gi-aborted");
    verdict.severity = Severity::Critical;
    verdict.where = tr("卡在第 4 步 · 总召过程");
    verdict.headline = tr("总召没有走完就停了（未见结束帧）");
    verdict.reason = input.receivedDataCount > 0
        ? tr("已收到 %1 个点，但总召超时：没有等到激活终止。总召在装置侧没走完，"
             "常见于装置采集忙、通道中断，或本方 t1 到期。")
              .arg(input.receivedDataCount)
        : tr("总召请求已发出，但没有等到激活终止（也没有可用的过程数据）。"
             "总召在装置侧没有完成，先按“中断”处理，不要当成配置差异。");
    verdict.actions = {tr("先等满超时窗口再判断（大站全量总召可能几十秒）。"),
                       tr("检查这段时间是否发生过链路测试失败或断链。"),
                       tr("装置支持分组总召时，按 QOI 1–16 分组逐段发起，避免一次全量超时。")};
    verdict.excluded = {{tr("TCP / STARTDT 正常"), true},
                        {tr("总召未完成"), false},
                        {tr("无激活终止（COT 10）"), false}};
    verdict.steps = makeSteps(3, tr("超时，未见激活终止"), 3,
                              {tr("已建立"), tr("已确认"), tr("已发出"), {}, {}});
    verdict.boundary = tr("“没有结束帧”只对本方观察成立；装置侧是否已完成总召需看装置日志或对端抓包。");
    return verdict;
}

Verdict heartbeat(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("heartbeat");
    verdict.severity = Severity::Warning;
    verdict.where = tr("卡在第 5 步 · 数据更新");
    const QString age = input.lastDataAgeMs >= 0 ? durationText(input.lastDataAgeMs) : QString();
    verdict.headline = age.isEmpty() ? tr("链路正常，但本次会话没有任何业务数据")
                                     : tr("链路正常，但已经 %1 没有业务数据").arg(age);
    verdict.reason = tr("连接与 STARTDT 都正常，累计接收业务数据 %1 条。"
                        "“有心跳”只能证明链路活着，不能证明装置在送数据——"
                        "多数情况是没发起总召，或装置侧没有配置上送点。")
                         .arg(input.receivedDataCount);
    verdict.actions = {tr("先手动发起一次总召：有过程数据 → 问题在装置上送配置；没有 → 按“总召没反应”排查。"),
                       tr("确认装置侧该通道已投入运行，而不是停在调试态。"),
                       tr("点表未导入时数据仍会到，但看不到点名；先导入点表再核对。")};
    verdict.excluded = {{tr("TCP 连接正常"), true},
                        {tr("STARTDT 已确认"), true},
                        {tr("链路测试正常"), true},
                        {tr("无业务数据"), false}};
    verdict.steps = makeSteps(4, age.isEmpty() ? tr("无业务数据") : tr("%1 无数据").arg(age),
                              3,
                              {tr("已建立"), tr("已确认"),
                               input.interrogationCompleted ? tr("已完成") : tr("未发起"), {}});
    verdict.boundary = tr("“有心跳无数据”只说明没有业务帧，不能据此判断装置故障。");
    return verdict;
}

Verdict dropLoop(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("drop-loop");
    verdict.severity = Severity::Critical;
    verdict.where = tr("反复断链（不落在单一步骤）");
    verdict.headline = tr("本次会话已断开 %1 次").arg(input.disconnectCount);
    verdict.reason = tr("会话能建立，但反复断开，总召多次都没走到结束。"
                        "断链前如果都是 I 帧、没有 FIN/RST 到达记录，更像链路中断或对端静默释放；"
                        "本方 t1 到期后对端回收也会呈现同样现象。");
    verdict.actions = {tr("核对两侧超时参数（t1 常见 15s）与 k/w；先按保守值试一次。"),
                       tr("断链时两端同时抓包，确认是否有 RST/FIN 到达——这是区分“对端关闭”与“链路中断”的唯一证据。"),
                       tr("若装置限制最大未确认帧数，与本方 k 值对齐。")};
    verdict.excluded = {{tr("TCP 握手可完成"), true},
                        {tr("STARTDT 可确认"), true},
                        {tr("会话不稳定"), false}};
    verdict.steps = makeSteps(3, tr("多次未完成"), 3,
                              {tr("已建立 ×%1").arg(input.disconnectCount + 1),
                               tr("已确认"), tr("已发出"), {}, {}});
    verdict.boundary = tr("对端 t1/t2/t3 与 k/w 无法直接观测，“疑似确认超时”属推断，请以两侧参数核对为准。");
    return verdict;
}

Verdict giPartial(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("gi-partial");
    verdict.severity = Severity::Warning;
    verdict.where = tr("总召已完成，但点数与点表不一致");
    verdict.headline = tr("总召结束，只收到 %1 / %2 点")
                           .arg(input.giReceivedPoints)
                           .arg(input.giDefinedPoints);
    verdict.reason = tr("已收到激活终止（装置认为总召已完成），本次共收到 %1 个点，"
                        "比点表少 %2 个。缺失的集中在“点表有、装置没送”的范围："
                        "更像两侧点表或配置不一致，而不是链路丢帧（丢帧会表现为序号缺口）。")
                         .arg(input.giReceivedPoints)
                         .arg(input.giMissingPoints);
    if (!input.giMissingExamples.isEmpty()) {
        verdict.reason += tr(" 例如：%1。")
                              .arg(input.giMissingExamples.mid(0, 3).join(QStringLiteral("、")));
    }
    verdict.actions = {tr("导出缺失点清单，与装置实际配置逐段比对。"),
                       tr("改用分组总召（QOI 1–16）逐段发起，确认是否只响应部分组。"),
                       tr("若缺失点集中在同一 IOA 段，检查点表分段与装置地址规划。")};
    verdict.excluded = {{tr("TCP / STARTDT 正常"), true},
                        {tr("总召已完成"), true},
                        {tr("有可比对的点表"), true},
                        {tr("点数与点表不一致"), false}};
    verdict.steps = makeSteps(3, tr("%1 / %2 点").arg(input.giReceivedPoints)
                                     .arg(input.giDefinedPoints),
                              5, {tr("已建立"), tr("已确认"), tr("已发出"),
                                  {}, tr("总召数据已收到")});
    verdict.boundary = tr("结论基于本方点表；点表本身也可能不全，缺失清单需与装置侧核对后才能定责。");
    return verdict;
}

Verdict allInvalid(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("all-invalid");
    verdict.severity = Severity::Warning;
    verdict.where = tr("数据核对（质量位）");
    verdict.headline = tr("数据都在，但没有一个有效点");
    verdict.reason = tr("本次总召收到 %1 个点，其中无效或非当前值占 %2 个，有效点为 0。"
                        "链路与总召都正常，说明装置侧采集或通道没有投入，不是通信问题。")
                         .arg(input.giReceivedPoints)
                         .arg(input.giInvalidQuality);
    verdict.actions = {tr("确认装置侧该通道已投入运行，是否停在检修 / 调试态。"),
                       tr("看装置本地是否同样显示为无效；装置自己也是 IV 就不是主站侧问题。"),
                       tr("刚上电时等采集完成后再总召一次，别急于判故障。"),
                       tr("按采集单元导出 IV/NT 清单，交装置侧定位。")};
    verdict.excluded = {{tr("总召完整"), true},
                        {tr("链路正常"), true},
                        {tr("有效点为 0"), false}};
    verdict.steps = makeSteps(4, tr("全部无效"), 4,
                              {tr("已建立"), tr("已确认"), tr("已发出"), tr("已完成"), {}});
    verdict.boundary = tr("质量位由装置给出；本工具只如实呈现，无法判断采集内部原因。");
    return verdict;
}

Verdict staleTimestamp(const Input &input)
{
    const qint64 age = input.lastTimestampAgeMs;
    const qint64 remainder = age % (60 * 60 * 1000);
    const bool nearWholeHour = remainder <= wholeHourToleranceMs
        || (60 * 60 * 1000 - remainder) <= wholeHourToleranceMs;

    Verdict verdict;
    verdict.sceneKey = QStringLiteral("stale-data");
    verdict.severity = Severity::Warning;
    verdict.where = tr("数据核对（时标新鲜度）");
    verdict.headline = tr("报文在送，但装置时标落后 %1").arg(durationText(age));
    verdict.reason = nearWholeHour
        ? tr("最近一帧的装置时标比本机时间慢约整小时：更像装置时钟或时区设置问题，"
             "而不是数据没有刷新（时区偏差不会破坏分钟秒）。")
        : tr("最近一帧的装置时标落后较多，且差值不是整小时：更像装置侧数据未刷新，"
             "把同一个缓存值反复上送，而不是时区问题。");
    verdict.actions = nearWholeHour
        ? QStringList{tr("检查装置时钟与时区：是否按 UTC 存储、按本地时间上送。"),
                      tr("用本工具发一次对时后再观察时标是否对齐。")}
        : QStringList{tr("连续对比两三个周期的同一帧，确认时标是否推进。"),
                      tr("确认装置采集是否卡死：重启采集或重启装置后再看。"),
                      tr("若只有部分点这样，按采集单元定位，不要查网络。")};
    verdict.excluded = {{tr("报文周期到达"), true},
                        {tr("时标由装置提供"), true},
                        {tr("时标与当前时间不一致"), false}};
    verdict.steps = makeSteps(4, tr("时标落后 %1").arg(durationText(age)), 4,
                              {tr("已建立"), tr("已确认"), tr("已发出"), tr("已完成"), {}});
    verdict.boundary = tr("时标由装置给出；“未刷新”只能说明装置送的是旧时标，不能说明采集完全停止。");
    return verdict;
}

Verdict noSpontaneous(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("no-spontaneous");
    verdict.severity = Severity::Warning;
    verdict.where = tr("总召之后 · 自发上送");
    verdict.headline = tr("总召正常，但 %1 内没有自发上送")
                           .arg(durationText(input.giCompletedAgeMs));
    verdict.reason = tr("总召数据完整，说明采集与链路正常；但观察窗内没有收到 COT 3 的自发报文。"
                        "这只能证明“我们没收到”，不能证明装置没发。");
    verdict.actions = {tr("请现场对某台断路器实际变位（或让装置侧触发 SOE），再观察同一窗口。"),
                       tr("变位时两端抓包：抓包有 COT 3 而本工具没收到，检查公共地址或过滤。"),
                       tr("确认装置侧“变化上送”已投入，而不是只开了总召。")};
    verdict.excluded = {{tr("总召数据完整"), true},
                        {tr("未观察到 COT 3"), false}};
    verdict.steps = makeSteps(4, tr("%1 内无自发帧").arg(durationText(input.giCompletedAgeMs)), 4,
                              {tr("已建立"), tr("已确认"), tr("已发出"), tr("已完成"), {}});
    verdict.boundary = tr("“未见响应 ≠ 对端未发送”：需要对端抓包或现场变位记录才能定论。");
    return verdict;
}

Verdict idle()
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("idle");
    verdict.severity = Severity::Ok;
    verdict.where = tr("尚未开始排查");
    verdict.headline = tr("还没有连接，没有可判定的通信过程");
    verdict.reason = tr("点「连接」后这里给出卡在第几步、原因与下一步动作。"
                        "未连接时不会把“没有报文”当成异常。");
    // 未连接时没有任何步骤在执行：全部按"未开始"呈现，
    // 不能把第一步标成 running（界面会画成"正在建立连接"）。
    verdict.steps = makeSteps(-1, {}, 0, {tr("未开始")});
    verdict.boundary = tr("未发起连接时不下任何通信结论。");
    return verdict;
}

/// 用户主动断开或取消连接：会话正常结束，不能给出任何失败结论。
Verdict manualDisconnect()
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("manual-disconnect");
    verdict.severity = Severity::Ok;
    verdict.where = tr("本次会话已结束");
    verdict.headline = tr("连接由你手动断开或取消，不做失败判定");
    verdict.reason = tr("上一次会话是主动结束的，不是连接失败，也不是装置无响应。"
                        "重新连接后，这里会重新给出卡在哪一步的结论。");
    verdict.actions = {tr("需要继续排查时重新点「连接」，等自动总召结束后再看结论。")};
    verdict.steps = makeSteps(-1, {}, 0, {});
    verdict.boundary = tr("主动断开不构成故障证据；该会话的收发记录仍保留在通信日志里。");
    return verdict;
}

/// 会话曾经建立、之后断开：这是掉线，不是"连接尝试失败"。
/// 反复掉线由 drop-loop 覆盖，这里只解释第一次中断。
Verdict linkLost()
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("link-lost");
    verdict.severity = Severity::Warning;
    verdict.where = tr("连接中断（不落在单一步骤）");
    verdict.headline = tr("已建立的连接断开了");
    verdict.reason = tr("本次会话已经连上并进入数据传输，随后连接被断开。"
                        "断链本身不能说明原因：可能是对端关闭、网络中断，"
                        "也可能是两侧超时参数不一致导致对端回收。");
    verdict.actions = {tr("看断链前的最后几帧：有没有收到 FIN/RST，或长时间没有确认。"),
                       tr("核对两侧 t1/t2/t3 与 k/w；本方 t1 到期也会表现为对端回收。"),
                       tr("已开启自动重连时先等重连结果；反复断开再按“连上又断”排查。")};
    verdict.excluded = {{tr("TCP 曾建立"), true},
                        {tr("STARTDT 曾确认"), true},
                        {tr("会话已中断"), false}};
    verdict.steps = makeSteps(-1, {}, 2, {tr("已建立"), tr("已确认")});
    verdict.boundary = tr("本方只能观察到断开时刻；“对端主动关闭”与“链路中断”需两侧抓包区分。");
    return verdict;
}

Verdict connecting()
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("connecting");
    verdict.severity = Severity::Ok;
    verdict.where = tr("正在进行第 1–2 步 · 建立连接");
    verdict.headline = tr("正在建立连接，尚无结论");
    verdict.reason = tr("等待 TCP 建立与 STARTDT 确认。超过 15 秒仍无进展时，会自动给出超时判定。");
    verdict.steps = pendingSteps(0, tr("进行中"));
    verdict.boundary = tr("连接过程中不下结论。");
    return verdict;
}

Verdict giRunning(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("gi-running");
    verdict.severity = Severity::Ok;
    verdict.where = tr("正在第 3–4 步 · 总召进行中");
    verdict.headline = tr("总召进行中，已收到 %1 个点").arg(input.receivedDataCount);
    verdict.reason = tr("等待激活终止。若长时间没有过程数据，按“总召中断”处理。");
    verdict.steps = pendingSteps(3, tr("进行中"),
                                 {tr("已建立"), tr("已确认"), tr("已发出")});
    verdict.boundary = tr("总召过程中不下结论。");
    return verdict;
}

Verdict commandFailed(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("command-failed");
    verdict.severity = Severity::Warning;
    verdict.where = tr("命令执行（不落在五步内）");
    verdict.headline = input.lastCommandFailure.isEmpty()
        ? tr("最近一次控制命令执行失败")
        : input.lastCommandFailure;
    verdict.reason = tr("连接与数据链路正常，失败发生在命令层面：装置返回否定、超时未确认，"
                        "或本方校验未通过。常见原因：装置处于就地 / 检修态、点号或值未被装置接受、"
                        "命令类型不被支持。命令抽屉里有该次命令的完整阶段反馈。");
    verdict.actions = {tr("在命令抽屉核对该次命令的阶段反馈与失败原因。"),
                       tr("确认装置未处于就地 / 检修态，遥控或设点参数与装置侧配置一致。"),
                       tr("需要链路证据时点下方「查看报文」定位该次命令的报文。")};
    verdict.excluded = {{tr("命令已提交"), true},
                        {tr("命令未成功"), false}};
    // 命令不属于五步骨架：链路两步保持完成状态，其余步骤不参与本场景。
    verdict.steps = makeSteps(-1, {}, 2,
                              {tr("已建立"), tr("已确认"), {}, {}, {}});
    verdict.boundary = tr("失败的具体原因以命令抽屉的反馈与装置侧记录为准；"
                          "本窗口只标注“最近一次命令失败”。新的命令提交或重新连接后清除。");
    return verdict;
}

Verdict healthy(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("healthy");
    verdict.severity = Severity::Ok;
    verdict.where = tr("五步均已通过");
    verdict.headline = tr("未发现通信异常");
    verdict.reason = input.receivedDataCount > 0
        ? tr("连接、STARTDT、总召与数据更新均正常，已收到 %1 个数据点。").arg(input.receivedDataCount)
        : tr("连接与 STARTDT 正常。尚未发起总召或没有业务数据时，本页不会断言“正常”，请结合总召结果判断。");
    verdict.excluded = {{tr("TCP 连接正常"), true},
                        {tr("STARTDT 已确认"), true}};
    verdict.steps = makeSteps(-1, {}, 5,
                              {tr("已建立"), tr("已确认"),
                               input.interrogationCompleted ? tr("已完成") : tr("未发起"),
                               input.interrogationCompleted ? tr("已完成") : tr("—"),
                               input.receivedDataCount > 0 ? tr("正常") : tr("—")});
    verdict.boundary = tr("“未发现异常”只代表已观测证据里没有异常，不代表对端设备状态正确。");
    return verdict;
}

Verdict masterKicked(const Input &input)
{
    Verdict verdict;
    verdict.sceneKey = QStringLiteral("master-kicked");
    verdict.applicability = Applicability::Insufficient;
    verdict.severity = Severity::Warning;
    verdict.where = tr("连接被占用 / 顶替（不落在步骤内）");
    verdict.headline = tr("本工具无法从本方日志判断是否挤掉了其他主站");
    verdict.reason = tr("本工具能证明自己连上了，但看不到装置侧还有几条主站连接、"
                        "哪一条被释放。若现场出现“本工具一连，后台主站就断”，"
                        "多半是装置只允许一个主站连接。");
    verdict.actions = {tr("确认后台主站是否必须在线：调试应在停役或检修窗口做。"),
                       tr("若装置支持多连接，确认最大连接数与当前占用数。"),
                       tr("改用服务端模式在本机模拟，完全不占用装置端口。")};
    verdict.steps = makeSteps(-1, {}, input.connected ? 2 : 0,
                              {input.connected ? tr("已建立") : tr("—"),
                               input.connected ? tr("已确认") : tr("—"), {}, {}, {}});
    verdict.boundary = tr("装置侧连接数策略不可见，需要装置侧会话记录或抓包才能定论。");
    return verdict;
}

/// stale-data 的完整前提：装置给了时标、时标明显落后，且数据流仍在到达。
/// 数据流停了说明是"没有数据"，"报文在送"的说法不成立。
bool staleDataApplies(const Input &input)
{
    return input.timestampFromDevice
        && input.lastTimestampAgeMs > staleTimestampThresholdMs
        && input.lastDataAgeMs >= 0
        && input.lastDataAgeMs <= dataFlowFreshnessMs;
}

bool sceneHolds(const QString &key, const Input &input)
{
    // 掉线（linkLost）时 attemptFailed 也为 true，且 attemptReceivedFrames 保留的是
    // 整个会话的收帧数：那不是"连接尝试"的证据，TCP 类失败场景一律不成立。
    const bool tcpFailure = !input.connected && input.attemptFailed
        && !input.linkLost;
    if (key == QLatin1String("tcp-refused")) {
        return tcpFailure && input.attemptReceivedFrames == 0
            && input.attemptDurationMs >= 0 && input.attemptDurationMs < fastFailureThresholdMs;
    }
    if (key == QLatin1String("tcp-timeout")) {
        return tcpFailure && input.attemptReceivedFrames == 0
            && input.attemptDurationMs >= fastFailureThresholdMs;
    }
    if (key == QLatin1String("startdt")) {
        return tcpFailure && input.attemptReceivedFrames > 0;
    }
    if (key == QLatin1String("gi-none")) {
        if (!input.connected)
            return false;
        return (input.interrogationFailed && !input.interrogationTimedOut)
            || (input.interrogationPending && input.receivedDataCount == 0
                && input.interrogationElapsedMs >= interrogationSilenceMs);
    }
    if (key == QLatin1String("gi-aborted")) {
        return input.connected && input.interrogationFailed && input.interrogationTimedOut;
    }
    if (key == QLatin1String("heartbeat")) {
        return input.connected && input.receivedDataCount == 0 && !input.interrogationPending;
    }
    if (key == QLatin1String("gi-partial")) {
        return input.connected && input.interrogationCompleted
            && input.giDefinedPoints > 0 && input.giMissingPoints > 0;
    }
    if (key == QLatin1String("all-invalid")) {
        return input.connected && input.interrogationCompleted
            && input.giReceivedPoints > 0 && input.giInvalidQuality > 0
            && input.giValidQuality == 0;
    }
    if (key == QLatin1String("stale-data")) {
        return input.connected && input.receivedDataCount > 0
            && staleDataApplies(input);
    }
    if (key == QLatin1String("no-spontaneous")) {
        return input.connected && input.receivedDataCount > 0
            && input.giCompletedAgeMs >= spontaneousWindowMs
            && input.spontaneousSinceGi == 0;
    }
    if (key == QLatin1String("drop-loop")) {
        return input.disconnectCount >= 2;
    }
    if (key == QLatin1String("command-failed")) {
        // 命令失败是已发生的事实：即使之后掉线，手动查看也应成立（链路场景在自动判定中优先）。
        return input.lastCommandFailed;
    }
    if (key == QLatin1String("master-kicked")) {
        return false; // 只能给"证据不足"，不允许声称成立
    }
    if (key == QLatin1String("idle")) {
        return !input.connected && !input.connecting && !input.attemptFailed
            && !input.manualDisconnect && input.disconnectCount < 2;
    }
    if (key == QLatin1String("manual-disconnect")) {
        return !input.connected && !input.connecting && input.manualDisconnect;
    }
    if (key == QLatin1String("link-lost")) {
        return !input.connected && !input.connecting && !input.manualDisconnect
            && input.linkLost;
    }
    if (key == QLatin1String("connecting")) {
        return input.connecting && !input.connected && !input.attemptFailed;
    }
    if (key == QLatin1String("gi-running")) {
        return input.connected && input.interrogationPending
            && !(input.interrogationElapsedMs >= interrogationSilenceMs
                 && input.receivedDataCount == 0);
    }
    if (key == QLatin1String("healthy")) {
        return input.connected && !input.interrogationFailed && !input.interrogationPending;
    }
    return false;
}

Verdict buildScene(const QString &key, const Input &input)
{
    if (key == QLatin1String("tcp-refused"))
        return tcpRefused(input);
    if (key == QLatin1String("tcp-timeout"))
        return tcpTimeout(input);
    if (key == QLatin1String("startdt"))
        return startdt(input);
    if (key == QLatin1String("gi-none"))
        return giNone(input);
    if (key == QLatin1String("gi-aborted"))
        return giAborted(input);
    if (key == QLatin1String("heartbeat"))
        return heartbeat(input);
    if (key == QLatin1String("gi-partial"))
        return giPartial(input);
    if (key == QLatin1String("all-invalid"))
        return allInvalid(input);
    if (key == QLatin1String("stale-data"))
        return staleTimestamp(input);
    if (key == QLatin1String("no-spontaneous"))
        return noSpontaneous(input);
    if (key == QLatin1String("drop-loop"))
        return dropLoop(input);
    if (key == QLatin1String("master-kicked"))
        return masterKicked(input);
    if (key == QLatin1String("idle"))
        return idle();
    if (key == QLatin1String("manual-disconnect"))
        return manualDisconnect();
    if (key == QLatin1String("link-lost"))
        return linkLost();
    if (key == QLatin1String("connecting"))
        return connecting();
    if (key == QLatin1String("gi-running"))
        return giRunning(input);
    return healthy(input);
}

} // namespace

QStringList sceneKeys()
{
    // connecting / gi-running 也是 evaluate() 能给出的结论，必须出现在目录里：
    // 否则选择器找不到当前键，会把"正在连接"显示成"未连接 / 连不上"。
    return {QStringLiteral("idle"),
            QStringLiteral("manual-disconnect"), QStringLiteral("link-lost"),
            QStringLiteral("connecting"), QStringLiteral("gi-running"),
            QStringLiteral("tcp-refused"), QStringLiteral("tcp-timeout"),
            QStringLiteral("startdt"), QStringLiteral("gi-none"),
            QStringLiteral("gi-aborted"), QStringLiteral("gi-partial"),
            QStringLiteral("all-invalid"), QStringLiteral("stale-data"),
            QStringLiteral("no-spontaneous"), QStringLiteral("heartbeat"),
            QStringLiteral("drop-loop"), QStringLiteral("master-kicked"),
            QStringLiteral("command-failed"), QStringLiteral("healthy")};
}

QString sceneTitle(const QString &sceneKey)
{
    if (sceneKey == QLatin1String("tcp-refused"))
        return tr("TCP 连接被拒绝");
    if (sceneKey == QLatin1String("tcp-timeout"))
        return tr("TCP 连接无响应");
    if (sceneKey == QLatin1String("startdt"))
        return tr("STARTDT 未确认");
    if (sceneKey == QLatin1String("gi-none"))
        return tr("总召没有反应");
    if (sceneKey == QLatin1String("gi-aborted"))
        return tr("总召中断");
    if (sceneKey == QLatin1String("gi-partial"))
        return tr("总召部分数据");
    if (sceneKey == QLatin1String("all-invalid"))
        return tr("数据全无效");
    if (sceneKey == QLatin1String("stale-data"))
        return tr("时标不刷新");
    if (sceneKey == QLatin1String("no-spontaneous"))
        return tr("变位不上送");
    if (sceneKey == QLatin1String("heartbeat"))
        return tr("只有心跳没有数据");
    if (sceneKey == QLatin1String("drop-loop"))
        return tr("连上又断");
    if (sceneKey == QLatin1String("master-kicked"))
        return tr("我一连主站就断");
    if (sceneKey == QLatin1String("idle"))
        return tr("未连接");
    if (sceneKey == QLatin1String("manual-disconnect"))
        return tr("已手动断开");
    if (sceneKey == QLatin1String("link-lost"))
        return tr("连接中断");
    if (sceneKey == QLatin1String("connecting"))
        return tr("正在连接");
    if (sceneKey == QLatin1String("gi-running"))
        return tr("总召进行中");
    if (sceneKey == QLatin1String("command-failed"))
        return tr("控制命令失败");
    return tr("未发现异常");
}

bool isManualOnlyScene(const QString &sceneKey)
{
    return sceneKey == QLatin1String("master-kicked");
}

Verdict evaluate(const Input &input)
{
    // 断链反复时它是最需要先解决的问题，优先于其它判定。
    if (input.disconnectCount >= 2)
        return dropLoop(input);
    // 主动断开/取消连接不是失败：必须排在失败判定之前，否则会拿整个会话时长
    // 和清零后的收帧数判成"连接无响应"。
    if (!input.connected && !input.connecting && input.manualDisconnect)
        return manualDisconnect();
    // 会话曾建立后断开属掉线：不能退化成"连接无响应"（Core 已把收帧计数清零）。
    if (!input.connected && !input.connecting && !input.manualDisconnect && input.linkLost)
        return linkLost();
    if (!input.connected && input.attemptFailed) {
        if (input.attemptReceivedFrames > 0)
            return startdt(input);
        if (input.attemptDurationMs >= fastFailureThresholdMs)
            return tcpTimeout(input);
        return tcpRefused(input);
    }
    if (input.connecting && !input.connected)
        return connecting();
    // 从未连接过：不能给"未发现异常"，那会把"还没开始"说成"一切正常"。
    if (!input.connected && !input.attemptFailed)
        return idle();
    if (input.connected) {
        if (input.interrogationFailed)
            return input.interrogationTimedOut ? giAborted(input) : giNone(input);
        if (input.interrogationPending) {
            if (input.interrogationElapsedMs >= interrogationSilenceMs
                && input.receivedDataCount == 0) {
                return giNone(input);
            }
            return giRunning(input);
        }
        if (input.receivedDataCount == 0)
            return heartbeat(input);
        // 数据到了之后按"严重程度 → 完整性 → 新鲜度 → 自发上送"的顺序判定，
        // 一次只给一条结论，避免界面同时抛多个问题。
        if (input.giInvalidQuality > 0 && input.giValidQuality == 0)
            return allInvalid(input);
        if (input.giDefinedPoints > 0 && input.giMissingPoints > 0)
            return giPartial(input);
        if (staleDataApplies(input)) {
            return staleTimestamp(input);
        }
        if (input.giCompletedAgeMs >= spontaneousWindowMs
            && input.spontaneousSinceGi == 0) {
            return noSpontaneous(input);
        }
        // 命令失败优先于 healthy，但排在链路与数据核对之后：链路断了命令失败是必然，
        // 数据不完整比单次命令失败更根本，先修更底层的问题。
        if (input.lastCommandFailed)
            return commandFailed(input);
    }
    return healthy(input);
}

Verdict evaluateScene(const QString &sceneKey, const Input &input)
{
    Verdict verdict = buildScene(sceneKey, input);
    if (sceneKey == QLatin1String("master-kicked"))
        return verdict; // 永远只给"证据不足"

    if (sceneHolds(sceneKey, input)) {
        verdict.applicability = Applicability::Holds;
        return verdict;
    }

    // 手动查看但不成立：保留五步骨架说明"这个场景对应哪几步"，但必须清掉
    // "假设成立时"的失败步骤与已排除结论——否则界面会同时出现绿色的
    // "本次会话不满足该情况"和红色的"第 1 步失败 / 端口无可用服务"。
    verdict.applicability = Applicability::DoesNotHold;
    verdict.severity = Severity::Ok;
    verdict.where = tr("手动查看 · 本次会话不成立");
    verdict.excluded.clear();
    for (Step &step : verdict.steps) {
        step.state = StepState::Skipped;
        step.text = QStringLiteral("—");
    }
    QString observed;
    if (input.connected) {
        observed = tr("本次会话已连接（STARTDT 已确认）");
        if (input.receivedDataCount > 0)
            observed += tr("，已收到 %1 个数据点").arg(input.receivedDataCount);
        else
            observed += tr("，尚未收到业务数据");
    } else if (input.attemptFailed) {
        observed = tr("本次会话的连接尝试已失败（耗时 %1，收到对端字节 %2）")
                       .arg(durationText(input.attemptDurationMs))
                       .arg(input.attemptReceivedFrames);
    } else if (input.connecting) {
        observed = tr("本次会话正在建立连接");
    } else {
        observed = tr("本次会话尚未发起连接");
    }
    verdict.headline = tr("本次会话不满足该情况");
    verdict.reason = tr("%1，因此“%2”不成立。%3")
                         .arg(observed, sceneTitle(sceneKey), verdict.reason);
    verdict.actions.clear();
    verdict.boundary = tr("手动查看只按该场景的规则重算，不借用自动判定的证据。");
    return verdict;
}

} // namespace Iec104Triage
