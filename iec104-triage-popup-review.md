# IEC104 问题排查弹窗（Triage 窗口）专项审核报告

审核对象：用户截图的"问题排查"独立窗口。
- 外壳：`src/modules/iec104/client/Iec104TriagePopup.qml`
- 内容：`src/modules/iec104/client/Iec104TriageView.qml`（客户端/服务端共用）
- 判定：`src/modules/iec104/client/iec104triage.cpp`、`src/modules/iec104/server/iec104servertriage.cpp`
- 集成：`iec104clientcontroller.cpp` / `iec104servercontroller.h` 的 triage 接口

总体评价：架构是对的——判定全部在 C++、输入是确定性事实（不猜日志文案）、自动/手动严格分离、每个结论带"证据边界"声明、有 `tstiec104triage` / `tstiec104servertriage` 测试覆盖。本次发现的问题集中在**时间驱动缺失**和几处判定文案/前提不严谨。

---

## 一、高优先级：时间型判定缺少周期驱动，结论会"冻结"（客户端）

`triageChanged` 只在 4 个离散事件发射：连接状态变化（:130）、总召错误/结束（:161）、会话首次收到业务数据（:248）、提交总召（:903）。而 `evaluate()` 里有多个**依赖时间流逝**的场景：

| 场景 | 触发条件 | 问题 |
| --- | --- | --- |
| `gi-none`（总召没反应） | 总召挂起 ≥15 秒且 0 数据 | 15 秒到点时没有任何事件发射 `triageChanged`，界面一直停在"总召进行中"，直到用户恰好做了别的操作 |
| `no-spontaneous`（变位不上送） | 总召完成 ≥60 秒且观察窗内 0 自发 | 同上：现场最典型的"安安静静等结果"情形恰恰没有任何事件，该结论**根本不会出现** |
| `stale-data`（时标不刷新） | 最近装置时标落后 >5 分钟 | 同上 |
| 各结论中的时长文案 | "等了 X 秒""已经 X 没有数据" | 数值在两次事件之间冻结不刷新 |

`connecting` 场景文案承诺"超过 15 秒仍无进展时会自动给出超时判定"，实际靠 Core 自身超时错误兜底，成立；但上面三类是纯 UI 侧断链。

### 建议

客户端在**连接期间**用低频定时器（1–5 秒，建议复用现有 `m_statisticsTimer` 的 1 秒节拍或新建 5 秒定时器）重发 `triageChanged`；断开后停止。`evaluate()` 本身是纯函数、成本为毫秒级字符串构建，频率可接受。服务端判定无时间型条件，不需要。

---

## 二、中优先级：`stale-data` 的"报文在送"前提未校验（客户端）

`iec104triage.cpp:630` 只检查 `timestampFromDevice && lastTimestampAgeMs > 5min`，**没有校验 `lastDataAgeMs`**。如果数据流在 10 分钟前就停了（最后一帧时标自然也落后 10 分钟），同样落进 `stale-data`，但结论 headline 写"报文在送，但装置时标落后"、excluded 断言"报文周期到达 = true"——前提是错的，此时真正的问题更接近"没有数据"。`sceneHolds` 同样未校验，手动查看也会误判成立。

### 建议

条件补充 `lastDataAgeMs` 处于新鲜窗口（如 ≤60 秒）才允许 `stale-data`；否则优先归入"没有业务数据"分支。需同步调整 `tstiec104triage` 用例。

---

## 三、中优先级：运行时切换语言后窗口文案不刷新

控制器 `eventFilter` 收到 `LanguageChange` 时重发了 `connectionStateChanged` / `statisticsChanged` / `commandStateChanged`（`iec104clientcontroller.cpp:297-302`），**唯独没有 `triageChanged`**。C++ 结论文本是 `evaluate()` 时用 `QCoreApplication::translate` 构建的，视图的 `sceneTitles` 绑定又只依赖 `controller`——连接状态下切语言，窗口里旧语言的结论、场景标题会一直停留到下一次判定变化。

### 建议

`LanguageChange` 分支补 `emit triageChanged()`（客户端与服务端控制器都要）；`sceneTitles` 增加刷新途径。此项涉及翻译行为的测试约束（项目规则：不主动改翻译相关内容），**待你确认后再动**。

---

## 四、低优先级

1. **弹窗宽度同样覆盖用户手动 resize**：`Iec104TriagePopup.qml:17` 的 `width` 绑定 `ownerWindow.width * 0.62`，主窗口尺寸变化时会把用户拖过的宽度拉回。与已修复的高度同类，可用相同 `userResized` 守卫处理。
2. **SceneChip 无障碍**：场景小胶囊是 `Rectangle + MouseArea`，无 `Accessible.name`/role、键盘不可激活（下拉框可作替代路径）。建议补 `Accessible.role: Button` + name + `Accessible.onPressAction`。
3. **`triage()` / `triageSceneKey()` 无缓存**：每次读取都完整跑一遍 `evaluate()`（翻译查找 + 字符串构建）。当前调用频率低（事件驱动），影响小；若按第一节加周期刷新，建议顺手在控制器缓存最近一次 `triageInput()` 的判定结果，事件到时统一重算。
4. **`gi-none` 文案以偏概全**：该场景同时覆盖"总召被否定"（`interrogationFailed && !timedOut`）和"15 秒静默"两种情况，但 headline/reason/步骤文案（`15 秒内无应答`）只描述了静默情形；被否定（COT 7 拒绝）时文案与事实不符——"没有任何应答"其实是"收到了否定确认"。
5. **`giRunning` 步骤文案不一致**：`pendingSteps()` 已完成步骤不填文本，第 1–3 步显示"—"；而 `gi-none`/`heartbeat` 同位置能显示"已建立/已确认/已发出"。属展示不一致，可让 `pendingSteps` 接受已完成文本或复用 `makeSteps`。
6. **服务端 `busy` 场景**：五步全部 Skipped，与"正在切换状态"的语义相比少了进行中标记；极小，可忽略。

---

## 五、确认无问题的部分（本轮核实过）

- 服务端控制器 `triageDetails/triageEvidence/locateTriageEvidence/copyTriageMissingList` 均有空实现兜底，共用视图不会因缺属性报错。
- 总召完成路径（`generalInterrogationFinished` → `finishInterrogationWindow`）会发射 `triageChanged`，GI 结束后的首次重算正常。
- 缺失点示例截断（C++ 50 个、界面 8 个 + "复制清单"取全量前 50）边界一致。
- 弹窗高度（上一轮已修）：打开时按内容定高、内容变化跟随、用户手动 resize 后不再覆盖——行为正确。

## 结论

| # | 问题 | 级别 | 位置 |
| --- | --- | --- | --- |
| 1 | 时间型判定无周期驱动，gi-none/no-spontaneous/stale-data 出不来、时长冻结 | 高 | 客户端控制器 |
| 2 | stale-data 未校验数据流是否仍在，"报文在送"前提可能为假 | 中 | `iec104triage.cpp` |
| 3 | 切语言后窗口结论/场景标题不刷新 | 中 | 两个控制器 + 视图 |
| 4 | 宽度覆盖用户 resize；SceneChip 无障碍；triage() 无缓存；gi-none/giRunning 文案 | 低 | 弹窗/视图/判定 |

建议按 1 → 2 → 3 顺序处理（1、2 纯逻辑 + 测试可覆盖；3 涉及翻译约束需你点头）。第 4 项可随手带上。
