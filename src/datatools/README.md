# 数据工具

SCD、RCD、CIM/E、文件分析和点表查看/转换等功能专属页面与编排放在这里，解析能力来自
PowerCommCore。当前文件浏览器通过 Qt 6 的 `PowerComm::Data` 读取 SCL（SCD/ICD/CID/SSD）、RCD、CIM/E、
XLS/XLSX 主站点表、COMTRADE CFG/DAT 和 SVG，产品侧只负责后台调度、QAbstractItemModel 适配、筛选和展示。Core
校验结果统一适配为 `ValidationIssueModel`，支持按级别和文本筛选，并定位回模型树、点表
分类或具体数据行。`FileAnalysisWorkspacePage` 负责多文件标签交互，每个 `FileAnalysisPage`
创建独立的 `FileAnalysisSession`，由会话拥有控制器、统一分派格式并管理加载/关闭状态。
模型、筛选、选中位置与校验状态随各会话独立保存。SCD 布局放在 `ScdFileBrowser`，
结构化布局放在 `StructuredFileBrowser`；结构化展示适配、文档值类型和表格 Model 分别放在
`filebrowseradapter`、`browserdocument` 和 `browsertablemodel` 中。

CFG 或 DAT 均可打开，自动匹配同目录、同基本名且扩展名大小写不限的唯一配对文件；
缺少配对或存在多个候选时显示错误。录波浏览提供文件信息、通道、采样率和采样数据表，
模拟量为 Core 返回的 a × 原始值 + b，不额外换算一次/二次值或通道时偏。
SVG 默认在 `SvgFileBrowser` 显示原图，可通过按钮或滚轮缩放、拖动平移和适应窗口；
缩放百分比以适应窗口为基准。可切换到节点与属性视图，切换保留当前缩放，重新加载恢复原图。
原图由 Qt SVG 图像插件按当前缩放和屏幕像素密度异步重绘，仅为可见区域分配图像，
避免放大固定尺寸位图导致细线和文字失真。原始线宽及固定线宽语义保持不变；
缩放和平移重绘期间保留上一帧，完成后替换；加载指示仅在尚无画面时显示，
切换或关闭文件时清除旧帧。显示失败时提供错误提示，仍可查看结构。
结构视图提供文档顺序节点、父节点索引、分组、命名空间、文本和属性浏览，不执行脚本。
这两类格式执行 Core 解析合法性检查，尚无独立业务校验规则。
