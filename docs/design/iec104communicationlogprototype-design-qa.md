# IEC104 通信日志控件原型 Design QA

## 验收上下文

- 视觉参考：`D:/Code/pointmatchguide/doc/images/simu104-advanced.png` 中右下角日志区。
- 行为参考：`CommunicationEventWidget` 与 `FramePreviewWidget` 的时间戳、容量、复制、筛选、导出和清空契约。
- 实现：原型审核后已迁入 `src/services/communicationlog/CommunicationLogPanel.qml`，由公共通信日志 Service 维护。
- 实现截图：
  - `docs/images/iec104communicationlogprototype-events.png`
  - `docs/images/iec104communicationlogprototype-frames.png`
- 并排证据：`docs/images/iec104communicationlogprototype-comparison.png`。
- 实现视口：1220 × 420 px，组件逻辑尺寸 1180 × 380，设备缩放 1。
- 参考图像：1884 × 911 px；比较时裁取右下日志区并等比缩放到实现截图高度，没有拉伸。
- 状态差异：参考截图日志为空；原型使用真实格式的模拟事件和 104 帧，以便审核信息层级与数据密度。

## Findings

- 无 P0/P1/P2 问题。
- [P3] 当前原型使用固定的紧凑工具栏布局。
  - 影响：适合当前桌面端主内容区；窄于约 800 px 时需要折叠部分筛选项。
  - 后续：接入客户端/服务端页面时，按实际面板最小宽度决定是否增加窄屏布局。

## 必查表面

- 字体与层级：正文沿用 Microsoft YaHei，时间与十六进制使用 Consolas；标签、摘要、来源和字节数形成四级层次，长文本尾部省略。
- 间距与布局：保留参考控件的双标签和单列表结构；工具栏、40 px 事件行、50 px 报文行在 380 px 高度内保持可扫读。
- 色彩与令牌：使用项目 `Theme` 的蓝白底色、边框、主蓝、成功绿、告警橙与数据紫，没有引入新主题体系。
- 图像与图标：无位图内容；操作图标复用项目已有 Tabler 图标路径，未新增占位资源。
- 文案与内容：事件和报文分别记录；报文示例覆盖 RX/TX 与 I/S/U 帧，事件示例覆盖连接、链路、命令、数据和告警。

## 交互检查

- 双标签切换后对应列表显隐正确。
- 事件关键字/分类筛选和报文方向/功能筛选已连接到原型数据。
- 自动滚动开关、行选中、复制、导出请求和清空请求具有明确状态反馈。
- QML 创建与离屏渲染无运行期告警。

## 比较历史

### 迭代 1

- 初稿保留了参考控件的双标签结构，并增加搜索、分类、方向和类型筛选。
- 发现默认 Basic `Switch` 与项目蓝白主题不协调，替换为使用 `Theme.accent` 的紧凑开关。
- 最终证据为事件页、报文页和并排比较图；无剩余 P0/P1/P2。

final result: passed
