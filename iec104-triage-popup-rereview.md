# 问题排查弹窗：对 f65bb60（update some error）的复审

复审方式：逐块核对 `f65bb60` 相对 `d24383f` 的全部改动（客户端/服务端判定、两控制器、QML、测试、文档），并在最新 HEAD 上重跑四个测试套件。

## 一、结论

**这次提交把此前两轮评审（技术 + 用户视角）里可执行的问题基本全部修掉了，且多处修得比建议更好。测试全绿。复审新发现 1 个边界问题（低-中级，见第三节）。**

## 二、逐项确认已解决

| 此前评审点 | f65bb60 的处理 | 评价 |
| --- | --- | --- |
| 时间型场景缺周期驱动 | 全部 emit 点改为 `refreshTriage()`：先算结果、与上次发布的 map 比较、真变了才发 | **比建议更好**。1 秒节拍只在结论真变时通知界面，静态结论（如卡在 TCP）不再每秒重建委托 |
| 断开后误判为连接失败 | 新增 `manual-disconnect` / `link-lost` 场景，`evaluate()` 中排在 attemptFailed 判定**之前**，并有"漏标失败位也兜得住"的测试 | 顺序正确，覆盖到位 |
| 自动判定会给出 connecting / gi-running 但场景目录里没有 | `sceneKeys()` 补齐两键 + 分组新增"进行中" | 修的是真实 bug：此前选择器找不到当前键会退回第一组 |
| 手动查看"不成立"时红绿混排（绿色"不满足"+ 红色"第 1 步失败"） | DoesNotHold 分支清空 excluded、步骤全部置 Skipped、where 标注"手动查看 · 本次会话不成立"，视图用 `conclusionApplies` 收起核对数据与证据 | 客户端与服务端两侧一致，测试断言了步骤状态 |
| Core 在通知失败前清零收帧计数 → "STARTDT 未确认"退化成"端口拒绝" | `m_attemptFrames` 独立累计，不再读 Core 计数 | 正确性修复 |
| 收点数用了跨会话的实时表行数 | `m_sessionIoas` 会话口径 | 正确性修复 |
| idle 第一步画成"进行中" | `makeSteps(-1, {}, 0, …)` | 修复 |
| 服务端运行期错误混入启动失败判定 | `lastError` → `startError`，只在启动动作失败时写入，真正进入监听或 clearError 时清除 | 语义准确，"停止后误报启动失败"消除 |
| 弹窗宽高覆盖用户 resize | 属性改名 `auto*` 避免遮蔽 `Window.minimumWidth/Height`（旧版只是遮蔽属性，窗口真实最小值并未生效——这是对我实现的修正），并真正设置窗口最小尺寸；用户 resize 识别改为与 autoWidth/Height 偏差 >1px（能区分窗口管理器的显示修正，比 syncing 标志稳） | 比原实现更稳 |
| SceneChip 无障碍 | 在 Accessible 基础上补 `activeFocusOnTab` + 回车/空格激活 + 焦点视觉；证据链接同样补齐 | 键盘与读屏都可达 |
| Esc 收起窗口 | `Shortcut { sequences: [StandardKey.Cancel] }`，注释还说明了为何用 sequences 绑定 | 与文档描述一致 |
| 不成立场景的证据/核对数据误导 | `conclusionApplies` 隐藏 | 好 |

测试与文档：场景目录扩到 18 键并有 `catalogCoversTransientScenes`；`manualDisconnectIsNotAFailure` / `droppedSessionIsReportedAsLinkLost` / DoesNotHold 步骤断言齐备；docs/iec104.md 同步。**验证：`iec104triagetest`、`iec104clienttest`、`iec104servertest` 全量、`applicationnavigationtest`（assembles + 在位重翻译）全部通过（exit 0）。**

## 三、复审新发现

### 1.（低-中）掉线后手动查看"STARTDT 未确认"会误判成立

`sceneHolds` 里 `tcpFailure = !input.connected && input.attemptFailed`，未排除 `linkLost`。掉线时控制器把 `attemptFailed` 置 true（非手动断开），而 `m_attemptFrames` 保留了**整个会话**的收帧数（>0）——于是掉线后手动查看"STARTDT 未确认"会显示**成立**，reason 还会说"本次尝试已收到对端的 N 个报文，但没有进入 STARTDT 已确认状态"，与事实相反（该会话确认过 STARTDT，之后才掉线）。自动判定不受影响（link-lost 优先）。`tcp-refused` / `tcp-timeout` 因 `attemptFrames > 0` 恰好不成立，但同属巧合而非设计。

建议：`const bool tcpFailure = !input.connected && input.attemptFailed && !input.linkLost;` 一行修复，并在 `droppedSessionIsReportedAsLinkLost` 里补一条 `evaluateScene("startdt", input)` → DoesNotHold 的断言。

### 2.（提示）`refreshTriage()` 的比较粒度

结论里带时长文案（"已经 X 没有业务数据"）时，每秒 map 都不同、仍会每秒发射——这是预期行为（时长需要刷新），去重只对静态结论生效。当前成本可接受，无需处理；若未来觉得每秒重建结论委托仍多，可把时长文案从"判定身份"里剥离（类似问题排查页面的做法）。

### 3.（遗留，未在本次范围）用户视角评审中的产品级项

healthy 兜底列出未核对项、遥控/遥调覆盖声明、服务端会话历史场景（主站来过又走）——f65bb60 未涉及，仍按原建议排期。
