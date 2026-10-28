# IEC104 问题排查页面审核报告

审核范围：`src/modules/iec104/Iec104TroubleshootingPage.qml`（工作区"问题排查"页面），并顺带核对了共用的排查窗口 `Iec104TriageView.qml` / `Iec104TriagePopup.qml` 与 C++ 侧 `iec104triage` 的职责边界。本次仅输出审核结论，未修改代码。

---

## 一、性能：检查卡片每帧重建（优先级最高）

### 现象

`Iec104TroubleshootingPage.qml` 用一个 `var` 绑定聚合 4 个检查项：

```16:45:src/modules/iec104/Iec104TroubleshootingPage.qml
    readonly property var checks: clientMode ? [
        {
            title: qsTr("Connection parameters"),
            level: ...
            detail: ... clientController.receiveCount ... clientController.dataRateText ...
```

其中 `receiveCount` / `sendCount` / `dataRateText` 的 NOTIFY 是 `statisticsChanged`，而该信号在 C++ 中是**每收到/发出一帧就发射一次**（`iec104clientcontroller.cpp` 中 `frameReceived`/`frameSent` 直连 `emit statisticsChanged()`），另有 1 秒统计定时器。

### 影响

- 任何一项统计变化 → 整个 `checks` 数组重新求值生成新 JS 数组 → `Repeater` 视为模型重置 → **4 张 `CheckCard` 全部销毁重建**。
- 通信繁忙时（连续总召、周期数据）等于每帧重建全部卡片：CPU/GC 开销、卡片状态（悬停、无障碍焦点）丢失、可能出现视觉闪烁。
- 混合了高频属性（每帧）与低频属性（连接状态），把低频抖动放大成全量刷新。

### 建议（任选其一，按改动量从小到大）

1. **拆成固定 4 个卡片实例**：`CheckCard` 的 `title`/`level`/`detail` 改为卡片内部各自绑定 controller 属性，去掉聚合数组与 `Repeater`。绑定粒度变细后，只有文本真正变化的 Label 会刷新，布局对象复用。
2. 保留 `Repeater`，但模型只放**静态结构**（标题、顺序），`level`/`detail` 由委托内部通过 `clientMode` 分支绑定 controller 属性。
3. 若想保持数据驱动，把易变文本从模型"身份"里剥离（如只把 level 枚举放进模型，detail 在委托里绑定）。

方案 1 最直观且与现有 `CheckCard` 组件形态兼容，推荐优先考虑。

---

## 二、判定逻辑在 QML 中重复实现（架构一致性）

页面的 pass/warning/error 判定（连接参数合法性、流量是否为零、点表是否加载等）是用原始标志在 QML 里推导的；而 `iec104triage.cpp` 已经存在一套确定性判定，并有 `tstiec104triage` 测试覆盖。排查视图 `Iec104TriageView.qml` 顶部注释也明确了项目原则："判定全部来自 C++，QML 只做编排与呈现"。

两个排查入口（页面 vs 问题排查窗口）现在各自维护一套判定，存在以下风险：

- 判定阈值或口径调整时（如端口合法范围、数据新鲜度）只改一处，两个界面结论不一致。
- QML 侧判定无测试覆盖（tests 目录中没有对应用例）。

### 建议

把页面 4 项检查的等级判定下沉到 `Iec104ClientController` / `Iec104ServerController`（如提供 `troubleshootingChecks` QVariantList，或至少把"等级"枚举放到 C++），QML 只负责取数与呈现。等级判定即可纳入现有 C++ 测试体系。

---

## 三、固定卡片高度裁剪长文本（可用性）

```112:117:src/modules/iec104/Iec104TroubleshootingPage.qml
    component CheckCard: Panel {
        required property var check
        Layout.fillWidth: true
        Layout.minimumWidth: 300
        implicitHeight: 112
```

`detail` 支持换行，但卡片高度固定 112。`errorText`（如 Core 返回的连接错误串）可能多行，会被静默裁掉。

### 建议

- 改为按内容自适应：`implicitHeight: 内容列 implicitHeight + 2 * contentPadding`（`Iec104TriageView.qml` 中结论卡已采用这种模式，可直接参考）；
- 或保持固定高度，detail 用 `elide` + `ToolTip` 显示全文。

---

## 四、两个排查入口互不引用（产品层面）

"问题排查"页面（4 张检查卡 + 建议顺序）与"问题排查"窗口（`Iec104TriagePopup`，自动五步判定、证据定位）是平行的两套入口，页面上没有任何指向窗口的入口，也没有展示窗口的自动结论。

### 建议

在页面摘要卡（当前显示 stateText 的 Panel）中增加：自动判定结论一句话摘要（`controller.triage` 的 headline，C++ 已提供）+ "打开问题排查"按钮（复用 `toolRequested` 或新增信号通知页面打开 `triagePopup`）。用户从总览进入深度排查的路径更短，也避免两处结论看似矛盾。

---

## 五、次要优化点

1. **`levelColor` / `levelBackground` / `levelText` 三个 if 链**（91-110 行）：可合并为一张映射表，新增等级时只改一处。改动小、可读性收益明显。
2. **无障碍**：`CheckCard` 的等级状态目前靠"色点 + 文字胶囊"表达，文字胶囊有文本可用；建议给卡片补 `Accessible.name`（标题 + 状态），读屏时无需两次聚焦。
3. **语言切换**：`checks` 内的 `qsTr` 在 `var` 绑定里求值，语言切换事件不会触发该绑定重求值（要等某个依赖属性变化才顺带刷新）。若项目需要运行时切换语言，此页面需关注；若启动时固定语言则可忽略。
4. **排查窗口高度跟随**（`Iec104TriagePopup.qml` 22 行）：`height` 绑定 `triageView.contentHeight`，用户手动拖拽调整高度后，任何结论内容变化都会把高度拉回自然高度，覆盖用户意图。建议窗口打开时定高，仅在内容超过 `minimumHeight` 不足时兜底放大；或检测到用户手动 resize 后停止跟随。

## 六、排查视图内部的小问题（`Iec104TriageView.qml`，非必须）

- `sceneTitles` 绑定内调用 `controller.triageScenes()`，仅在 `controller` 变化时求值；场景标题为静态数据，当前没问题，但同样存在语言切换不刷新的问题。
- `Component.onCompleted` 中手动 `connect(implicitHeightChanged)`（128-131 行）：可改用 `onImplicitHeightChanged` 处理器，语义相同且随对象销毁自动断开，少一处手动生命周期管理。

---

## 结论

| # | 问题 | 级别 | 类型 |
| --- | --- | --- | --- |
| 1 | `checks` 聚合绑定 + 高频 statisticsChanged 导致每帧重建全部卡片 | 高 | 性能 |
| 2 | 页面判定与 C++ triage 平行重复，无测试覆盖 | 中 | 架构一致性 |
| 3 | 固定卡片高度裁剪长错误文本 | 中 | 可用性 |
| 4 | 页面与排查窗口互不引用，缺自动结论摘要入口 | 中 | 产品体验 |
| 5 | 等级映射 if 链 / 无障碍 / i18n 刷新 / 窗口高度覆盖用户 resize | 低 | 细节 |

建议优先处理第 1 项（通信繁忙时的实际性能损耗），第 2、3 项可在同一轮改动中一并处理；第 4、5 项按产品节奏安排。
