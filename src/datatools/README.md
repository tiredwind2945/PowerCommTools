# 数据工具

SCD、CIM/E、文件分析和点表查看/转换等功能专属页面与编排放在这里，解析能力来自
PowerCommCore。当前 SCD 模型浏览器通过 Qt 6 的 `PowerComm::SclData` 读取只读浏览模型，
产品侧只负责后台调度、QAbstractItemModel 适配、筛选和展示。
