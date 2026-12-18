# PowerCommTools 文件解析模块需求设计文档 V2.0

[English](fileanalysisrequirements.md) · **简体中文**

> 适用项目：PowerCommTools  
> 技术栈建议：Qt 6 + QML + C++  
> 模块定位：电力标准化文件解析、浏览、校验、转换与点表映射  
> 核心文件类型：IEC 61850 SCL（SCD/CID/ICD/SSD）+ RCD + 主站点表（XLS/XLSX）
> 扩展文件类型：CIM/E、通用 CSV、厂家自定义点表模板

# 0. 需求审核结论（2026-09-06）

结论：**方向合理，有条件通过；必须按迭代拆分后实施，不能把第 23 章全部 P0 当作一次性交付。**

审核确认的调整：

1. 文件解析、校验与公共工程数据模型属于 PowerCommCore；PowerCommTools 只负责异步调度、页面用例、Model/View 适配和展示，不在产品仓库复制 XML/Excel 解析器。
2. 当前产品已交付 IEC104 Client 和网络工具的部分能力；IEC61850、对点、模拟、文件转换等仍有规划项，不能写成全部“已包含”。
3. 当前浏览交付实现四类只读闭环：SCL（SCD/CID/ICD/SSD）、RCD、主站点表（XLS/XLSX）和 CIM/E；统一覆盖后台解析、多文件标签、分类导航、表格/详情、搜索、状态筛选、三栏拖拽调宽、重新加载与关闭，并按文件结构采用不同浏览信息架构。校验结果使用统一问题模型展示，支持级别/文本筛选和定位回模型节点、相关分类或具体数据行。
4. CSV 浏览、点表转换、文件转换、完整映射编辑和导出仍保留入口但不伪造能力，后续按独立迭代验收。
5. DO 的 FC 不是天然单值；一个 DO 下不同 DA/BDA 可以属于不同 FC，界面应展示解析出的 FC 集合或下钻到属性级，不能把 DO 强行压成一个 FC。
6. 性能数字必须在确定基准硬件、样例结构和统计口径后验收；当前目标先保证解析不占用 GUI 线程，并以专项性能测试补充具体阈值。
7. Core 当前同步解析不支持可靠的中途取消。本阶段避免并发重复打开并丢弃过期结果；“用户可取消解析”需在 Core 提供可中断解析契约后单独验收。

本次范围外但后续设计必须补齐：最近文件的持久化与隐私策略、拖拽/符号链接/超大文件的安全上限、Excel 公式与恶意压缩包输入、映射规则版本化、导出覆盖策略，以及跨平台字体与文件编码验收样例。

---

# 1. 背景与目标

当前 PowerCommTools 已交付 IEC104 Client 与网络诊断的部分能力，并已规划 IEC61850、
对点与模拟相关能力。文件解析模块不应只做“打开 SCD 看 XML”，而应逐步成为整个工具
的数据入口与模型转换中心。

本模块目标：

1. 支持 IEC 61850 SCL 文件解析与模型浏览。
2. 支持 IEC 104 点表文件解析、浏览、模板识别与校验。
3. 建立统一内部数据模型，避免 UI 与具体 Excel/XML 格式强绑定。
4. 支持 IEC 61850 点与 IEC 104 点之间的映射与转换。
5. 支持点表校验、冲突检测、异常筛选与导出。
6. 为后续“对点、批量模拟、104 Server、61850 Server、点表生成”等功能提供标准化数据来源。

核心设计原则：

> 文件格式只是输入，内部统一模型才是核心。

---

# 2. 模块边界

文件解析模块包含以下一级功能：

```text
文件解析
│
├── 文件浏览
│   ├── IEC 61850 SCL Viewer
│   ├── IEC 104 PointTable Viewer
│   ├── CIM/E Viewer（P1）
│   └── 通用表格 Viewer（P1）
│
├── 点表转换
│   ├── SCL → IEC104 点表
│   ├── IEC104 点表 → 标准内部模型
│   ├── SCL ↔ IEC104 映射
│   └── 模板转换
│
├── 文件转换
│   ├── Excel ↔ CSV
│   ├── 标准点表导出
│   ├── JSON 导出
│   └── 其他格式扩展
│
└── 校验结果
    ├── SCL 校验
    ├── 104 点表校验
    ├── 映射校验
    └── 冲突与异常列表
```

不建议把 `SCD Viewer / SCD/CID / CSV/Excel / CIM/E` 作为一级 Tab，因为它们混合了“文件类型”和“功能类型”。

---

# 3. 页面信息架构

顶部统一导航：

```text
[文件浏览] [点表转换] [文件转换] [校验结果]
```

顶部全局操作：

```text
[打开文件] [文件校验] [导出 ▾] [生成点表]
```

打开文件后自动识别类型：

```text
*.scd / *.cid / *.icd / *.ssd
        ↓
IEC 61850 SCL Viewer

*.xlsx / *.xls / *.csv
        ↓
尝试识别 104 点表模板
        ↓
IEC 104 PointTable Viewer

*.e / CIM/E 文件
        ↓
CIM/E Viewer
```

---

# 4. 文件浏览页

## 4.1 文件浏览页通用行为

页面顶部显示：

- 当前文件名
- 文件类型
- 解析状态
- 是否存在校验问题
- 文件修改时间
- 文件路径

支持：

- 文件选择打开（已打开的同路径文件复用原标签）
- 最近打开
- 拖拽打开
- 重新加载
- 通过文件标签关闭文件
- 收起解析或校验状态消息（不关闭文件）
- 多文件标签页（已实现基础版）

解析必须异步执行，禁止阻塞 QML 主线程。

---

# 5. IEC 61850 SCL Viewer

## 5.1 页面布局

采用三栏桌面布局：

```text
┌──────────────┬──────────────────────┬──────────────────────┐
│ 模型树       │ 模型详情             │ 关联信息             │
│              │                      │                      │
│ IED/LD/LN    │ 属性                 │ DataSet              │
│ DataSet      │ Data Objects         │ Report               │
│ Report       │ DA/BDA               │ Communication        │
│              │                      │ 点表映射摘要         │
└──────────────┴──────────────────────┴──────────────────────┘
```

建议比例：

- 左：24%
- 中：38%
- 右：38%

---

## 5.2 模型树

默认提供“逻辑模型”视图。

示例：

```text
IED (P_MU01)
└── AP1
    └── LD0
        ├── LLN0
        ├── LPHD1
        ├── MMXU1
        ├── XCBR1
        └── CSWI1

IED (P_RTU01)
└── AP1
    └── LD0
        ├── LLN0
        └── GGIO1

DataSet
├── DS_MU01_MX
└── DS_Status

ReportControl
├── RP_MMXU1
└── BRCB_Status
```

顶部支持视图切换：

```text
[逻辑模型 ▼]
- 逻辑模型
- XML 结构
- 一次设备模型（P1）
- IED 模型
```

### 搜索

支持按以下字段搜索：

- IED 名
- LD 名
- LN 名
- DO 名
- DA 名
- DataSet 名
- RCB 名
- 描述 desc

搜索结果需支持自动定位、展开父节点、关键字高亮。

---

## 5.3 模型详情

不同节点展示不同属性。

### 选中 IED

显示：

- IED name
- desc
- manufacturer
- type
- configVersion
- AccessPoint 数量
- LD 数量
- LN 数量
- IP/MAC/VLAN 信息（若 Communication 中存在）

IED 的模型详情按文件中的 ConnectedAP 列出各 AccessPoint、子网络、IP、子网掩码和网关，
缺失字段标为“未配置”；这些值是文件配置，不代表设备当前在线地址。选中 AccessPoint 时只显示
该接入点的记录。右侧通信地址卡片在单条记录时显示 IP，多条记录时显示数量。

### 选中 LD

显示：

- ldInst
- ldName
- 所属 IED
- LN 数量
- LN0
- 关联 DataSet
- 关联 RCB

### 选中 LN

显示：

- prefix
- lnClass
- inst
- lnType
- 所属 IED
- 所属 LD
- desc
- DataSet
- Report
- SCL Path

### 选中 DO

显示：

- DO 名称
- CDC
- FC
- 类型
- desc
- DA/BDA 列表
- 当前关联 DataSet
- 是否已映射到 104 点表

---

## 5.4 Data Objects 表格

表头：

```text
名称 | CDC | FC | 数据类型 | 描述 | DataSet | 映射状态
```

示例：

```text
A      WYE   MX   AnalogueValue   相电流      DS_MU01_MX   已映射
Hz     MV    MX   AnalogueValue   系统频率    DS_MU01_MX   已映射
Pos    DPC   ST   Dbpos           断路器位置  DS_Status     未映射
```

双击 DO 或点击展开按钮可查看 DA/BDA：

```text
A.phsA.cVal.mag.f
A.phsA.q
A.phsA.t
```

---

## 5.5 关联信息

右侧显示：

### DataSet

- DataSet 名称
- 成员数量
- 关联 FCDA
- 点击跳转

### Report

- RCB 名称
- BRCB / URCB
- DatSet
- RptEna（配置属性，不代表运行状态）
- TrgOps
- OptFlds
- BufTm
- IntgPd
- ConfRev

### Communication

- IED
- AccessPoint
- IP
- SubNetwork
- MAC
- VLAN ID
- APPID（如适用）

### 点表映射摘要

展示当前节点对应 IEC 104 点表的映射情况，但不在 Viewer 页做完整转换操作。

---

# 6. IEC 104 PointTable Viewer

## 6.1 页面定位

IEC 104 点表本质是“表格型数据”，不能使用 SCL 的树形模型界面。

目标：

> 快速浏览、筛选、校验、定位异常，并为后续映射与对点提供统一点模型。

---

## 6.2 页面布局

```text
┌────────────────────────────────────────────────────────────┐
│ 文件：B01_104_PointTable.xlsx    模板：XX电网104点表       │
│                                                            │
│ [全部] [遥信] [遥测] [遥控] [遥调] [异常]                 │
│                                                            │
│ 搜索：点名 / IOA / 描述 / 类型 / 间隔 / 设备               │
│                                                            │
│ ┌────────────────────────────────────────────────────────┐ │
│ │序号│类别│点名│104类型│IOA│CA│单位│描述│状态           │ │
│ └────────────────────────────────────────────────────────┘ │
│                                                            │
├─────────────────────────────────────┬──────────────────────┤
│ 校验摘要                            │ 当前点详情           │
│                                     │                      │
│ 总点数 / 遥信 / 遥测 / 遥控 / 遥调 │ 104 地址、类型等      │
│ IOA冲突 / 类型异常 / 空字段         │ 61850 映射信息       │
└─────────────────────────────────────┴──────────────────────┘
```

---

## 6.3 点表分类

内部标准分类：

```text
YX   遥信
YC   遥测
YK   遥控
YT   遥调
SOE  SOE（可作为遥信子类）
OTHER
```

顶部快速筛选：

```text
全部 1286
遥信 724
遥测 312
遥控 186
遥调 64
异常 6
```

---

## 6.4 104 点表表格字段

基础字段：

```text
序号
类别
点名
104 类型
IOA
CA
描述
单位
状态
```

扩展字段：

```text
系数
偏移
死区
量程上限
量程下限
设备名
间隔名
源行号
源工作表
备注
```

建议支持用户配置列显示/隐藏。

---

# 7. 104 点表模板系统

不同厂家 Excel 格式差异大，解析器不能写死列号。

必须引入模板配置。

## 7.1 模板结构

```text
模板名称：XX电网104标准点表

内部字段        Excel列
--------------------------------
pointName       点名称
ioa             信息地址
type            类型标识
category        遥信遥测分类
commonAddress   公共地址
unit            单位
description     信号描述
scale           变比
station         站名
bay             间隔
```

---

## 7.2 模板能力

支持：

- 新建模板
- 保存模板
- 编辑模板
- 删除模板
- 导入模板
- 导出模板
- 自动匹配模板
- 设置默认模板

模板建议保存为 JSON。

示例：

```json
{
  "name": "XX电网104点表",
  "sheet": "遥信",
  "headerRow": 2,
  "columns": {
    "pointName": "点名称",
    "ioa": "信息地址",
    "type": "类型标识",
    "commonAddress": "公共地址",
    "description": "描述"
  }
}
```

---

# 8. IEC 104 标准内部点模型

建议定义统一数据结构，不让 UI 直接依赖 Excel 字段。

```cpp
struct Iec104Point
{
    QString id;

    QString name;
    QString description;

    QString category;      // YX / YC / YK / YT
    QString typeId;        // M_SP_NA_1 / M_ME_NC_1 / C_SC_NA_1 ...

    int ioa = -1;
    int commonAddress = -1;

    QString unit;

    double scale = 1.0;
    double offset = 0.0;

    QString station;
    QString bay;
    QString device;

    QString sourceFile;
    QString sourceSheet;
    int sourceRow = -1;

    QString mappingId;
};
```

建议在 Application 层使用 `Iec104PointModel : QAbstractTableModel` 暴露给 QML。

---

# 9. IEC 61850 标准内部模型

建议内部不要保存成“原始 XML 节点 + QML 动态解析”，而是解析为结构化对象。

核心对象：

```text
SclDocument
IED
AccessPoint
Server
LogicalDevice
LogicalNode
DataObject
DataAttribute
DataSet
FCDA
ReportControlBlock
CommunicationInfo
```

其中点级模型建议包含：

```cpp
struct Iec61850Point
{
    QString id;

    QString ied;
    QString ld;
    QString prefix;
    QString lnClass;
    QString lnInst;

    QString doName;
    QString daPath;

    QString cdc;
    QString fc;
    QString dataType;
    QString description;

    QString fullReference;

    QStringList dataSets;
    QStringList reportControls;

    QString mappingId;
};
```

---

# 10. 点表转换页

## 10.1 页面目标

实现：

```text
IEC 61850 模型
        ↓
      映射
        ↓
IEC 104 标准点表
```

以及：

```text
厂家104 Excel
        ↓
    模板解析
        ↓
IEC104标准内部点模型
```

---

## 10.2 页面布局

建议左右对照：

```text
┌──────────────────────────┬──────────────────────────┐
│ IEC 61850                │ IEC 104                  │
│                          │                          │
│ IED / LD / LN / DO / DA  │ 点名 / 类型 / IOA / CA │
│ CDC / FC / DataType      │ 单位 / 描述             │
│                          │                          │
│       [建立映射 →]       │                          │
└──────────────────────────┴──────────────────────────┘
```

顶部：

```text
映射模板：[电网标准点表模板 ▼]
[自动匹配] [批量生成] [仅显示异常]
```

---

## 10.3 映射关系

每条映射记录：

```cpp
struct PointMapping
{
    QString id;

    QString source61850PointId;
    QString target104PointId;

    QString ruleId;

    QString status;
    QString warning;
};
```

映射状态：

```text
Mapped
Warning
Unmapped
Conflict
Ignored
```

---

# 11. 自动映射规则

P0 支持基础规则：

1. 按名称匹配。
2. 按描述相似度匹配。
3. 按 LNClass + DO 类型匹配。
4. 按 CDC 推荐 104 类型。
5. 按 FC 推荐点类别。
6. 按模板分配 IOA。

示例建议：

```text
SPS + ST
→ 遥信
→ M_SP_NA_1 / M_SP_TB_1

DPC + ST
→ 双点遥信
→ M_DP_NA_1 / M_DP_TB_1

MV / WYE + MX
→ 遥测
→ M_ME_NC_1（默认推荐，可配置）

SPC
→ 单点遥控
→ C_SC_NA_1

DPC 控制
→ 双点遥控
→ C_DC_NA_1
```

所有推荐规则必须可配置，不应硬编码为唯一结果。

---

# 12. 校验功能

## 12.1 SCL 校验

P0：

- XML 是否可解析
- SCL 根节点是否合法
- IED name 重复
- LD/LN 关键属性缺失
- DataSet 引用不存在
- FCDA 引用无效
- RCB 引用 DataSet 不存在
- Communication 中 IP 缺失/非法
- 重复网络地址
- DataTypeTemplates 引用缺失

P1：

- ConfRev 关系检查
- RCB TrgOps 合理性检查
- BRCB / URCB 使用建议
- GOOSE/SV 参数校验

---

## 12.2 104 点表校验

P0：

- IOA 为空
- IOA 非法
- IOA 重复
- CA 非法
- 104 TypeId 非法
- 点名为空
- 点名重复
- 类型与类别不一致
- 遥信/遥测/遥控类型冲突
- 同一 CA 下地址冲突

P1：

- IOA 地址不连续提醒
- 单位缺失
- 系数异常
- 量程异常
- 点名规范检查
- 间隔/设备字段缺失

---

## 12.3 映射校验

- 一个 61850 点映射多个 104 点
- 多个 61850 点映射同一 IOA
- CDC 与 104 TypeId 不兼容
- FC 与点类别不兼容
- 未映射
- IOA 冲突
- 点名重复
- CA 冲突

---

# 13. 校验结果页

统一展示所有问题：

```text
严重级别 | 类型 | 文件/对象 | 描述 | 建议 | 定位
```

严重级别：

```text
Error
Warning
Info
```

页面顶部统计：

```text
错误 3
告警 12
提示 8
```

支持：

- 按级别筛选
- 按文件类型筛选
- 按问题类型筛选
- 双击定位到 Viewer
- 导出校验报告

当前阶段已实现每个文件标签独立的校验问题面板、错误/警告/提示统计、按级别与关键字
筛选，以及 SCD 模型节点、RCD/CIM-E 数据记录和主站工作表分类定位。校验报告导出与
跨文件汇总留待后续导出迭代实现。

主站 XLS/XLSX 浏览的右侧区域只保留记录详情和校验摘要；不再提供与中间表格重复的来源字段和字段映射模块。RCD 与 CIM/E 仍可查看其原始结构来源。SCD、RCD、主站点表和 CIM/E 浏览页的最右侧信息栏均可通过“重置筛选”右侧的按钮隐藏或恢复。

---

# 14. 文件转换页

P0：

- 标准 104 点表 → CSV
- 标准 104 点表 → Excel
- 内部点模型 → JSON
- SCL 点清单 → Excel

P1：

- 厂家 Excel → 标准点表
- 标准点表 → 厂家模板
- SCL → 标准 104 点表
- CIM/E → 标准内部模型

---

# 15. 导出设计

顶部“导出”菜单：

```text
导出当前列表
导出 IEC 61850 模型清单
导出 DataSet
导出 Report
导出 IEC104 点表
导出映射关系
导出校验结果
导出 JSON
```

输出格式：

```text
.xlsx
.csv
.json
```

---

# 16. UI 组件建议

建议抽离统一 QML 组件：

```text
FileParsePage.qml
ToolHeader.qml
TopActionBar.qml
ToolTabBar.qml
SearchBox.qml
ModelTree.qml
PropertyTable.qml
DataTable.qml
FilterChip.qml
StatusBadge.qml
StatisticCard.qml
IssuePanel.qml
FileInfoCard.qml
TemplateSelector.qml
MappingTable.qml
```

禁止在页面 QML 中直接解析 XML / Excel。

---

# 17. 推荐代码架构

```text
PowerCommTools/src/modules/fileanalysis/
├── FileAnalysisPage.qml
├── SclViewerController
├── SclTreeModel
├── DataObjectTableModel
├── Iec104PointTableController（后续）
├── MappingController（后续）
├── ValidationController（后续）
└── FileConvertController（后续）

PowerCommCore/
    ├── scl/
    │   ├── SclParser
    │   ├── SclModel
    │   └── SclValidator
    │
    ├── iec104/
    │   ├── PointTableParser
    │   ├── PointTableModel
    │   ├── PointTableTemplate
    │   └── PointTableValidator
    │
    └── mapping/
        ├── PointMapper
        ├── MappingRule
        └── MappingValidator
```

---

# 18. Controller 接口建议

## FileParseController

```cpp
Q_INVOKABLE void openFile(const QUrl &file);
Q_INVOKABLE void closeFile();
Q_INVOKABLE void reload();
Q_INVOKABLE void validateCurrentFile();
```

属性：

```cpp
Q_PROPERTY(QString fileName READ fileName NOTIFY fileChanged)
Q_PROPERTY(QString fileType READ fileType NOTIFY fileChanged)
Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorChanged)
```

---

## Iec104PointTableController

```cpp
Q_INVOKABLE void loadTemplate(const QString &templateId);
Q_INVOKABLE void autoDetectTemplate();
Q_INVOKABLE void setCategoryFilter(const QString &category);
Q_INVOKABLE void setSearchText(const QString &text);
Q_INVOKABLE void validate();
Q_INVOKABLE void exportExcel(const QUrl &target);
```

---

## MappingController

```cpp
Q_INVOKABLE void autoMatch();
Q_INVOKABLE void createMapping(const QString &sclPointId,
                               const QString &iec104PointId);
Q_INVOKABLE void removeMapping(const QString &mappingId);
Q_INVOKABLE void generate104Points();
Q_INVOKABLE void validateMappings();
```

---

# 19. 异步与性能要求

大型 SCD/Excel 文件可能包含数万点，必须考虑性能。

要求：

1. 文件 IO 和解析在后台线程执行。
2. QML 主线程只接收模型变更通知。
3. TreeModel 使用懒加载/按需展开。
4. 表格使用 `QAbstractTableModel`，禁止一次性创建数万 QML Item。
5. 搜索采用后台索引或延迟触发。
6. 解析进度可视化。
7. 用户可取消解析。

建议性能目标：

- 5 MB SCD：3 秒内完成初步解析
- 10,000 行 Excel：2 秒内可显示首屏
- 50,000 点表：滚动无明显卡顿

实际指标需按目标硬件测试调整。

---

# 20. 错误处理

文件无法解析时：

```text
文件解析失败
原因：第 302 行 XML 标签未闭合

[查看详情] [重新打开]
```

Excel 模板无法识别：

```text
未能自动识别点表模板

[选择模板] [新建模板]
```

禁止直接弹出大量系统 MessageBox，应统一使用应用内通知和错误面板。

---

# 21. 状态与颜色规范

```text
成功 / 已映射     绿色
警告              橙色
错误 / 冲突       红色
未映射 / 未处理   灰色
选中 / 主操作     蓝色
```

颜色通过统一 Theme 管理，禁止页面硬编码颜色值。

---

# 22. 与其他模块的联动

文件解析模块生成的内部标准数据应可直接提供给：

```text
IEC104 Client / Server
IEC61850 Client / Server
对点工具
批量模拟设备
点表检查
文件对比
工程配置
```

例如：

```text
104 点表
  ↓
Iec104PointModel
  ↓
IEC104 Server 模拟点初始化
```

以及：

```text
SCD
 ↓
Iec61850PointModel
 ↓
61850 Server 模拟模型
```

---

# 23. P0 / P1 / P2 优先级

本章的 P0 表示模块首个产品版本的总体范围，不表示一次开发迭代。每个子能力仍按第 25 章
拆分验收；未实现能力在界面中必须禁用或明确标注，不得以示例数据伪装完成。

## P0 — 首版必须完成

### 文件浏览
- SCD/CID/ICD 基础解析
- SCL 逻辑树
- IED/LD/LN/DO 浏览
- DataSet 浏览
- Report 浏览
- 104 Excel/CSV 导入
- 104 表格 Viewer
- 104 模板配置

### 校验
- 基础 SCL 引用检查
- IOA 重复检查
- 104 类型检查
- 空字段检查

### 映射
- 手工建立 SCL ↔ 104 映射
- 映射状态显示
- 基础自动映射
- 生成标准 104 点表

### 导出
- Excel
- CSV
- JSON

---

## P1 — 第二阶段

- SSD 支持
- CIM/E Viewer
- 多文件标签页（基础版已交付，拖动排序与跨窗口拆分待后续）
- 104 模板自动识别增强
- 高级映射规则
- SCL 网络配置检查
- GOOSE/SV 信息查看
- 地址连续性分析
- 批量编辑点表字段
- 文件对比

---

## P2 — 后续扩展

- 厂家模板插件机制
- 点名规则引擎
- AI 辅助字段匹配
- SCD 与历史版本差异分析
- 工程级批量文件处理
- 点表版本管理
- 自动生成对点任务

---

# 24. 验收标准

## SCL Viewer

1. 能打开合法 SCD/CID/ICD。
2. 能正确列出 IED、LD、LN、DO。
3. 能查看 CDC、FC、类型、描述。
4. 能查看 DataSet 和 RCB 关联。
5. 搜索后能定位模型节点。
6. 大文件打开时 UI 不冻结。

## IEC104 Viewer

1. 能打开 xlsx/xls/csv。
2. 能通过模板映射列。
3. 能转换为统一 Iec104PointModel。
4. 能按 YX/YC/YK/YT 分类筛选。
5. 能搜索 IOA、点名、描述。
6. 能识别 IOA 重复和类型异常。

## 点表映射

1. 能将 61850 点与 104 点建立映射。
2. 能显示未映射、告警、冲突。
3. 能进行基础自动匹配。
4. 能导出映射后的 104 点表。

---

# 25. 推荐 AI 实现顺序

不要一次让 AI 实现整个模块，建议按以下顺序拆任务：

```text
阶段 1
FileParsePage + 顶部导航 + 空页面框架

阶段 2
SclParser + 内部 SCL Model

阶段 3
SclTreeModel + SclViewer UI

阶段 4
Excel/CSV Reader + Iec104Point 标准模型

阶段 5
104 模板系统 + Iec104PointTableViewer

阶段 6
ValidationIssue 统一模型 + 校验页

阶段 7
PointMapping + MappingPage

阶段 8
自动匹配规则 + 生成 104 点表

阶段 9
导出 + 性能优化 + UI 精修
```

每个阶段完成后再进入下一阶段，避免 AI 把解析、业务逻辑和 QML 写在同一个文件中。

---

# 26. 最终产品定位

文件解析模块最终不应只是：

> “打开各种文件查看内容。”

而应成为：

> **电力模型与点表的数据中心。**

统一流程：

```text
SCD / CID / ICD       104 Excel / CSV       CIM/E
      │                     │                  │
      ▼                     ▼                  ▼
IEC61850标准模型       IEC104标准点模型      CIM模型
      │                     │                  │
      └──────────┬──────────┘                  │
                 ▼                             │
              点表映射                         │
                 ▼                             │
            标准化工程数据  ◀──────────────────┘
                 │
       ┌─────────┼─────────┐
       ▼         ▼         ▼
      对点      模拟      导出
```

这是本模块后续持续扩展时应保持的核心架构方向。
