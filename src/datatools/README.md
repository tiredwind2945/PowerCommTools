# 数据工具

SCD、RCD、CIM/E、文件分析和点表查看/转换等功能专属页面与编排放在这里，解析能力来自
PowerCommCore。当前文件浏览器通过 Qt 6 的 `PowerComm::Data` 读取 SCL、RCD、CIM/E 和
XLS/XLSX 主站点表，产品侧只负责后台调度、QAbstractItemModel 适配、筛选和展示。Core
校验结果统一适配为 `ValidationIssueModel`，支持按级别和文本筛选，并定位回模型树、点表
分类或具体数据行。`FileAnalysisWorkspacePage` 负责多文件标签和活动会话切换，每个
`FileAnalysisPage` 会话独立保存控制器、模型、筛选、选中位置与校验状态。
