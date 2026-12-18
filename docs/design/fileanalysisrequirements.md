# PowerCommTools File Analysis: Requirements and Design V2.0

**English** · [简体中文](fileanalysisrequirements.zh-CN.md)

> Project: PowerCommTools
> Proposed stack: Qt 6, QML, C++
> Scope: parsing, browsing, validation, conversion, and point mapping for power-system engineering files
> Primary inputs: IEC 61850 SCL (SCD/CID/ICD/SSD), RCD, and master-station XLS/XLSX point tables
> Extensions: CIM/E, generic CSV, and vendor-specific point table layouts

## 0. Design review decision (2026-09-06)

**Conditionally accepted.** Implement and accept individual iterations; the P0 list in section 23 is not one delivery.

1. PowerCommCore owns parsing, validation, and shared engineering data models. PowerCommTools owns async orchestration, page workflows, Model/View adapters, and rendering. Do not duplicate XML or Excel parsers in the product.
2. The review baseline delivered parts of the IEC 104 client and network diagnostics; some IEC 61850, point verification, simulation, and conversion capabilities were still planned. Do not market planned work as included.
3. The browser baseline includes four read-only input paths: SCL, RCD, master-station XLS/XLSX, and CIM/E. Each uses background parsing, file tabs, category navigation, table/details, search, status filters, resizable columns, reload and close, with presentation suited to the source structure. The shared issue model filters by severity or text and jumps to a model node, related category, or row.
4. CSV viewing, point table conversion, file conversion, full mapping edits, and export were reserved entry points in this review, not shipped workflows. Accept them independently.
5. A data object is not necessarily one FC: its DA/BDA members may have different FCs. Show the actual set or drill into attributes.
6. Accept speed figures against specified hardware, samples, and measurement methods. The immediate target is to keep parsing off the GUI thread, followed by dedicated performance tests.
7. Existing synchronous Core parsing cannot reliably cancel mid-operation. Suppress concurrent duplicate opens and discard stale results. Accept active cancellation separately once Core supplies an interruptible contract.

Future requirements outside this review: recent-file persistence and privacy; safe drag-and-drop, symlink, and file-size limits; Excel formula and hostile compressed input handling; rule versioning; export overwrite policy; and cross-platform fonts and file-encoding fixtures.

## 1. Background and goals

Build an engineering data and conversion entry point, not just an XML viewer. Parse and browse SCL; parse, browse, recognize templates for, and validate IEC 104 point tables; use a common internal model rather than binding the UI to Excel/XML; map between IEC 61850 and IEC 104; detect conflicts, filter issues, and export; feed point comparison, simulation, both protocol servers, and point generation.

> File formats are inputs. The common internal model is the core.

## 2. Module boundary

- **Browse:** IEC 61850 SCL, IEC 104 point tables, CIM/E (P1), and generic spreadsheets (P1).
- **Convert points:** SCL to IEC 104, IEC 104 to the standard internal model, bidirectional SCL/104 mapping, and template conversion.
- **Convert files:** Excel/CSV interchange, standard point table export, JSON, and future formats.
- **Validation results:** SCL, IEC 104, mapping, conflicts, and exceptions.

Do not make SCD Viewer, SCD/CID, CSV/Excel, and CIM/E parallel top-level tabs. That confuses file types with tasks.

## 3. Page information architecture

Navigation: **Browse Files · Convert Points · Convert Files · Validation Results**. Common actions: **Open · Validate · Export ▾ · Generate Point Table**. After opening, recognize SCD/CID/ICD/SSD as SCL; try point-table template detection on XLSX/XLS/CSV; route E/CIM-E files to the CIM/E viewer.

## 4. File-browser behavior

At the top, show file name, type, parse status, validation issues, modified time, and path. Open by picker or drag-and-drop; reuse an existing tab for the same path, offer recent files and reload, close by tab, and allow status notifications to collapse without closing the file. Basic multiple tabs are implemented at this review baseline. Never parse on the QML thread.

## 5. IEC 61850 SCL Viewer

### 5.1 Layout

Use three panes, initially 24% / 38% / 38%: model tree (IED/LD/LN, datasets and reports), model details (properties, data objects and DA/BDA), and related entities (datasets, reports, communication, and mapping summary).

### 5.2 Model tree

Default to the logical model. Alternatives: XML structure, primary equipment (P1), and IED model. Search IED, LD, LN, DO, DA, DataSet, RCB and `desc`; jump to a match, expand parents, and highlight the keyword.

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

### 5.3 Model details

| Selected node | Fields |
|---|---|
| IED | Name, desc, manufacturer, type, configVersion, AccessPoint/LD/LN totals, and IP/MAC/VLAN if present |
| LD | ldInst, ldName, parent IED, LN count, LN0, associated datasets and RCBs |
| LN | prefix, lnClass, inst, lnType, parent IED/LD, desc, DataSet, Report, SCL Path |
| DO | Name, CDC, FC, type, desc, DA/BDA, associated datasets, IEC 104 mapping state |

The IED details show ConnectedAP rows with access point, subnet, IP, mask, and gateway. Missing fields are **Not configured**. These are file settings, not verified live device addresses. An AccessPoint selection only shows its own rows; the communication card shows the IP for one row and the count for multiple.

### 5.4 Data Object table

Columns: Name, CDC, FC, Data Type, Description, DataSet, Mapping Status. Examples: `A / WYE / MX / AnalogueValue / Phase current / DS_MU01_MX / Mapped`, `Hz / MV / MX / AnalogueValue / System frequency / DS_MU01_MX / Mapped`, and `Pos / DPC / ST / Dbpos / Breaker position / DS_Status / Unmapped`. Double-click a DO or expand to see DA/BDA paths such as:

```text
A.phsA.cVal.mag.f
A.phsA.q
A.phsA.t
```

### 5.5 Related information

- **DataSet:** name, member count, referenced FCDA, and navigation.
- **Report:** RCB name and type (BRCB/URCB), DatSet, configuration-only RptEna, TrgOps, OptFlds, BufTm, IntgPd, and ConfRev. Configuration is not runtime evidence.
- **Communication:** IED, AccessPoint, IP, SubNetwork, MAC, VLAN ID, and APPID if applicable.
- **Point mapping:** summarize how the selected entity maps to the IEC 104 point table. Do not duplicate conversion tools inside the Viewer.

## 6. IEC 104 Point Table Viewer

### 6.1 Purpose and layout

IEC 104 point tables are tabular, not SCL trees. Show current file (`B01_104_PointTable.xlsx` in the example) and template, category/issue filters, search by point name, IOA, description, type, bay or device, and a table. The bottom summary shows total and category counts, IOA conflicts, invalid types and blanks. Selected-point details show IEC 104 address/type and IEC 61850 mapping.

### 6.2 Categories and fields

| Code | Category | Example count |
|---|---|---:|
| — | All | 1286 |
| YX | Indications | 724 |
| YC | Measurements | 312 |
| YK | Controls | 186 |
| YT | Setpoints | 64 |
| SOE | Sequence of events (may be a subtype of indications) | — |
| OTHER | Other | — |
| — | Issues | 6 |

Base columns: row number, category, point name, type, IOA, CA, description, unit and status. Optional columns: scale, offset, deadband, range upper/lower bound, device, bay, source row, source worksheet and notes. Allow users to choose visible columns.

## 7. IEC 104 point table templates

Vendor layouts vary too much for hard-coded column positions. Use JSON templates that can be created, saved, edited, deleted, imported, exported, automatically selected, and set as default.

A template can map the fields pointName, ioa, type, category, commonAddress, unit, description, scale, station, and bay to column names in the selected worksheet. Example with an actual Chinese worksheet name and headers:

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

## 8. Standard internal IEC 104 point model

Normalize the input before presenting it. Expose the model in the application layer as an `Iec104PointModel : QAbstractTableModel` for QML.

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

## 9. Standard internal IEC 61850 model

Parse into structured types rather than storing raw XML for QML to interpret.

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

Suggested point model:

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

## 10. Point conversion

### 10.1 Outcomes

Map an IEC 61850 model into a standard IEC 104 point table. Parse vendor IEC 104 Excel through a template into the standard internal point model.

### 10.2 Layout and mapping records

Use a side-by-side comparison: IEC 61850 IED/LD/LN/DO/DA with CDC/FC/type on one side, IEC 104 name/type/IOA/CA/unit/description on the other, and a Create Mapping action. Provide a mapping-template picker, Auto Match, Generate in Bulk, and Issues Only.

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

States: Mapped, Warning, Unmapped, Conflict, and Ignored.

## 11. Automatic mapping

P0: name matching, description similarity, LNClass + DO matching, CDC-based TypeId recommendations, FC-based category recommendations, and template-based IOA allocation.

| Input | Recommended target |
|---|---|
| SPS + ST | Single indication: M_SP_NA_1 / M_SP_TB_1 |
| DPC + ST | Double indication: M_DP_NA_1 / M_DP_TB_1 |
| MV / WYE + MX | Measurement: M_ME_NC_1, configurable default |
| SPC | Single command: C_SC_NA_1 |
| DPC control | Double command: C_DC_NA_1 |

Every recommendation is configurable; none is a hard-coded exclusive result.

## 12. Validation

### 12.1 SCL

P0: XML parses; valid SCL root; duplicate IED names; missing LD/LN keys; unresolved DataSet, FCDA, RCB dataset and DataTypeTemplates references; invalid or missing Communication IPs; duplicate addresses. P1: ConfRev relationships, reasonable TrgOps, BRCB/URCB recommendations, and GOOSE/SV parameter validation.

### 12.2 IEC 104 point tables

P0: missing, invalid or duplicate IOA; invalid CA or TypeId; missing/duplicate names; category and type mismatch; signal/measurement/control type conflicts; duplicate addresses within CA. P1: non-contiguous addresses, missing units, abnormal scaling/ranges, naming checks, and missing bay/device fields.

### 12.3 Mappings

Check one source mapping to multiple targets, many sources on one IOA, incompatible CDC and TypeId, incompatible FC and category, unmapped points, and IOA, name or CA conflicts.

## 13. Validation results

Use a shared display: severity, issue type, file/object, description, suggestion, and locate action. Show totals by error, warning and info (example: 3/12/8). Filter by severity, file type and issue type, double-click to locate, and plan validation report export.

At the review baseline, each file tab already has an issue panel, counts, severity/keyword filters, and navigation to SCD model nodes, RCD/CIM-E records, and master-station sheet categories. Cross-file summaries and report export are deferred to the export iteration. For master-station XLS/XLSX, the right pane shows record details and validation summary only, not duplicate source/mapping fields from the central table. RCD and CIM/E preserve source structure. The button to the right of Reset Filters hides/restores the rightmost panel in all four viewers.

## 14. File conversion

- **P0:** standard IEC 104 table to CSV or Excel; internal point model to JSON; SCL point inventory to Excel.
- **P1:** vendor Excel to standard table; standard table to vendor template; SCL to standard IEC 104 table; CIM/E to common internal model.

## 15. Exports

Top export menu: current list, IEC 61850 model inventory, datasets, reports, IEC 104 table, mappings, validation results, and JSON. Formats: XLSX, CSV, JSON.

## 16. Suggested UI components

Reuse QML components. Do not parse XML or Excel in QML.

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

## 17. Suggested architecture

The suggested layout below is conceptual. In the Tools module, IEC 104 point table, mapping, validation, and file conversion controllers were proposed follow-ups to the SCL viewer. In Core, keep SCL parser/model/validator, IEC 104 table parser/model/template/validator, and mapper/rule/validator under their own domains.

```text
PowerCommTools/src/modules/fileanalysis/
├── FileAnalysisPage.qml
├── SclViewerController
├── SclTreeModel
├── DataObjectTableModel
├── Iec104PointTableController (later)
├── MappingController (later)
├── ValidationController (later)
└── FileConvertController (later)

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

## 18. Suggested controller interfaces

### FileParseController

```cpp
Q_INVOKABLE void openFile(const QUrl &file);
Q_INVOKABLE void closeFile();
Q_INVOKABLE void reload();
Q_INVOKABLE void validateCurrentFile();
```

Properties:

```cpp
Q_PROPERTY(QString fileName READ fileName NOTIFY fileChanged)
Q_PROPERTY(QString fileType READ fileType NOTIFY fileChanged)
Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorChanged)
```

### Iec104PointTableController

```cpp
Q_INVOKABLE void loadTemplate(const QString &templateId);
Q_INVOKABLE void autoDetectTemplate();
Q_INVOKABLE void setCategoryFilter(const QString &category);
Q_INVOKABLE void setSearchText(const QString &text);
Q_INVOKABLE void validate();
Q_INVOKABLE void exportExcel(const QUrl &target);
```

### MappingController

```cpp
Q_INVOKABLE void autoMatch();
Q_INVOKABLE void createMapping(const QString &sclPointId,
                               const QString &iec104PointId);
Q_INVOKABLE void removeMapping(const QString &mappingId);
Q_INVOKABLE void generate104Points();
Q_INVOKABLE void validateMappings();
```

## 19. Async work and performance

Large files can have tens of thousands of points. Run I/O and parsing in the background, publish model notifications to the UI, expand tree nodes on demand, use `QAbstractTableModel` instead of tens of thousands of QML items, index search in the background or debounce it, show progress, and support cancellation once Core provides the needed contract.

Proposed targets, subject to measured hardware: 5 MB SCD initial parse within three seconds; 10,000 Excel rows visible within two seconds; 50,000-point table scroll without obvious stalls. Do not claim these as measured results.

## 20. Errors

Use in-app notifications and error panels, not multiple system message boxes. Example: “Could not parse file: XML tag not closed on line 302” with Details and Reopen. For unknown Excel templates, offer Select Template and Create Template.

## 21. States and colors

Success/mapped: green. Warning: orange. Error/conflict: red. Unmapped/unprocessed: gray. Selection/primary action: blue. Use Theme consistently; never hard-code page colors.

## 22. Integration with other modules

Provide normalized internal data to IEC 104 and IEC 61850 clients/servers, point verification, batch simulation, point table validation, comparison, and engineering configuration. Examples: IEC 104 table → Iec104PointModel → seed IEC 104 server points; SCD → Iec61850PointModel → seed the IEC 61850 server.

## 23. P0 / P1 / P2

P0 is the full first product release scope, not one sprint. Accept each capability in section 25 separately. Disable or clearly label unimplemented UI; never present mock data as completed behavior.

- **P0 browse:** basic SCD/CID/ICD parsing and logical tree; IED/LD/LN/DO, dataset and report browsing; IEC 104 Excel/CSV import, table viewer, templates.
- **P0 validation:** basic SCL reference checks, duplicate IOA, invalid TypeId and empty fields.
- **P0 mapping/export:** manual SCL/104 mappings, mapping states, basic auto-match, standard IEC 104 generation, Excel/CSV/JSON.
- **P1:** SSD, CIM/E viewer, file tabs (basic tabs delivered, drag sorting and tear-out deferred), better template detection, advanced mapping, SCL network validation, GOOSE/SV inspection, address continuity, bulk field edits, and file comparison.
- **P2:** vendor template plugins, naming rules, AI-assisted field matching, historical SCD comparison, project-level batch work, point-table revisions, and point verification task generation.

## 24. Acceptance criteria

- **SCL viewer:** open valid SCD/CID/ICD; list IED, LD, LN and DO; show CDC, FC, type and desc; expose dataset and RCB links; search and locate; load large files without freezing.
- **IEC 104 viewer:** open XLSX/XLS/CSV, map template columns to Iec104PointModel, filter YX/YC/YK/YT, search IOA/name/description, and identify duplicate IOA or invalid type.
- **Mapping:** create 61850-to-104 links; show unmapped, warning, and conflict; run basic auto-matching; export the converted IEC 104 table.

## 25. Suggested implementation order

1. FileParsePage, top navigation, and empty page scaffolding.
2. SclParser and internal model.
3. SclTreeModel and SclViewer.
4. Excel/CSV reader and standard Iec104Point.
5. IEC 104 templates and Iec104PointTableViewer.
6. Shared ValidationIssue model and results.
7. PointMapping and MappingPage.
8. Automatic mapping and IEC 104 point generation.
9. Export, performance, and UI polish.

Finish each phase before moving on. Keep parsing, use-case logic, and QML separate.

## 26. Product goal

Become an **engineering data center for power-system models and point tables**, not just a generic file opener. Normalize SCL to an IEC 61850 model, 104 sheets and CSV to an IEC 104 model, and CIM/E to a CIM model. Join the 61850 and 104 paths through point mapping; bring CIM in at the normalized engineering data layer. Feed point verification, simulation, and export from that common data.
