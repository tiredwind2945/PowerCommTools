import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

// 模块内文档中心。正文与 docs/iec104.md 的产品契约保持一致；左侧目录只负责
// 组织和选择文档，不把协议规则或解析逻辑放入 QML。
AppDialog {
    id: guideDialog
    objectName: "dlg_104_documentation"
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(1040, parent ? parent.width - 64 : 1040)
    height: Math.min(760, parent ? parent.height - 64 : 760)
    modal: true
    title: qsTr("IEC104 文档中心")
    standardButtons: Dialog.Close

    property int currentDocumentIndex: 0

    function rowVisible(parentKey) {
        if (parentKey.length === 0)
            return true
        for (let index = 0; index < documentTreeModel.count; ++index) {
            const parentRow = documentTreeModel.get(index)
            if (parentRow.rowKey === parentKey)
                return parentRow.expanded && rowVisible(parentRow.parentKey)
        }
        return false
    }

    component SectionTitle: Label {
        Layout.fillWidth: true
        Layout.topMargin: 6
        color: Theme.primaryText
        font.pixelSize: Theme.fontSection
        font.weight: Font.Bold
        wrapMode: Text.WordWrap
    }

    component RuleText: Label {
        Layout.fillWidth: true
        color: Theme.secondaryText
        font.pixelSize: Theme.fontBody
        lineHeight: 1.4
        wrapMode: Text.WordWrap
    }

    component FormulaCard: Rectangle {
        id: formulaCard
        property string firstFormula: ""
        property string secondFormula: ""
        Layout.fillWidth: true
        implicitHeight: formulaLayout.implicitHeight + 24
        radius: Theme.radiusSmall
        color: Theme.surfaceMuted
        border.color: Theme.border

        ColumnLayout {
            id: formulaLayout
            anchors.fill: parent
            anchors.margins: 12
            spacing: 6
            Label {
                Layout.fillWidth: true
                text: formulaCard.firstFormula
                color: Theme.primaryText
                font.family: "Cascadia Mono"
                font.pixelSize: Theme.fontBody
                wrapMode: Text.Wrap
            }
            Label {
                Layout.fillWidth: true
                visible: formulaCard.secondFormula.length > 0
                text: formulaCard.secondFormula
                color: Theme.primaryText
                font.family: "Cascadia Mono"
                font.pixelSize: Theme.fontBody
                wrapMode: Text.Wrap
            }
        }
    }

    component Callout: Rectangle {
        id: callout
        required property string message
        Layout.fillWidth: true
        Layout.topMargin: 4
        implicitHeight: calloutLabel.implicitHeight + 24
        radius: Theme.radiusSmall
        color: Theme.accentSoft
        border.color: Theme.accent
        Label {
            id: calloutLabel
            anchors.fill: parent
            anchors.margins: 12
            text: callout.message
            color: Theme.accentDark
            font.pixelSize: Theme.fontBody
            font.weight: Font.DemiBold
            wrapMode: Text.WordWrap
        }
    }

    component DocumentPage: ScrollView {
        id: documentPage
        required property string documentTitle
        property string summary: ""
        default property alias documentContents: documentBody.data
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }

        ColumnLayout {
            id: documentBody
            width: documentPage.availableWidth
            spacing: 12

            Label {
                Layout.fillWidth: true
                text: documentPage.documentTitle
                color: Theme.headingText
                font.pixelSize: Theme.fontHeading
                font.weight: Font.Bold
                wrapMode: Text.WordWrap
            }
            Label {
                Layout.fillWidth: true
                visible: documentPage.summary.length > 0
                text: documentPage.summary
                color: Theme.mutedText
                font.pixelSize: Theme.fontBody
                lineHeight: 1.35
                wrapMode: Text.WordWrap
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.bottomMargin: 2
                implicitHeight: 1
                color: Theme.divider
            }
        }
    }

    ListModel {
        id: documentTreeModel
        ListElement { rowKey: "iec104"; parentKey: ""; title: "IEC104"; depth: 0; hasChildren: true; expanded: true; pageIndex: -1; iconName: "document" }
        ListElement { rowKey: "pointtable"; parentKey: "iec104"; title: qsTr("点表与地址"); depth: 1; hasChildren: true; expanded: true; pageIndex: -1; iconName: "folder" }
        ListElement { rowKey: "pointnumbering"; parentKey: "pointtable"; title: qsTr("序号、点号与 IOA"); depth: 2; hasChildren: false; expanded: false; pageIndex: 0; iconName: "document" }
        ListElement { rowKey: "import"; parentKey: "pointtable"; title: qsTr("导入与分段"); depth: 2; hasChildren: false; expanded: false; pageIndex: 1; iconName: "document" }
        ListElement { rowKey: "stability"; parentKey: "pointtable"; title: qsTr("地址稳定性"); depth: 2; hasChildren: false; expanded: false; pageIndex: 2; iconName: "document" }
        ListElement { rowKey: "operation"; parentKey: "iec104"; title: qsTr("操作与排查"); depth: 1; hasChildren: true; expanded: true; pageIndex: -1; iconName: "folder" }
        ListElement { rowKey: "connection"; parentKey: "operation"; title: qsTr("连接与公共地址"); depth: 2; hasChildren: false; expanded: false; pageIndex: 3; iconName: "document" }
        ListElement { rowKey: "control"; parentKey: "operation"; title: qsTr("控制与反馈"); depth: 2; hasChildren: false; expanded: false; pageIndex: 4; iconName: "document" }
        ListElement { rowKey: "quickstart"; parentKey: "operation"; title: qsTr("操作与问题排查"); depth: 2; hasChildren: false; expanded: false; pageIndex: 5; iconName: "document" }
        ListElement { rowKey: "logsession"; parentKey: "operation"; title: qsTr("通信日志与会话"); depth: 2; hasChildren: false; expanded: false; pageIndex: 6; iconName: "document" }
        ListElement { rowKey: "logsave"; parentKey: "operation"; title: qsTr("日志保存与复盘"); depth: 2; hasChildren: false; expanded: false; pageIndex: 7; iconName: "document" }
    }

    contentItem: RowLayout {
        spacing: 0

        Rectangle {
            Layout.preferredWidth: 270
            Layout.fillHeight: true
            color: Theme.surfaceMuted
            radius: Theme.radiusSmall
            border.color: Theme.border

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 6
                    Layout.rightMargin: 6
                    spacing: 9
                    ModernIcon {
                        name: "document"
                        iconSize: 19
                        iconColor: Theme.accent
                    }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("文档目录")
                        color: Theme.primaryText
                        font.pixelSize: Theme.fontSection
                        font.weight: Font.Bold
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 1
                    color: Theme.divider
                }

                ListView {
                    id: documentTree
                    objectName: "lsv_104_documentation_tree"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    model: documentTreeModel
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    spacing: 2
                    ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }

                    delegate: Button {
                        id: treeRow
                        required property int index
                        required property string rowKey
                        required property string parentKey
                        required property string title
                        required property int depth
                        required property bool hasChildren
                        required property bool expanded
                        required property int pageIndex
                        required property string iconName
                        readonly property bool selected:
                            pageIndex >= 0 && pageIndex === guideDialog.currentDocumentIndex
                        objectName: "btn_104_documentation_" + rowKey
                        width: documentTree.width
                        height: visible ? 36 : 0
                        visible: guideDialog.rowVisible(parentKey)
                        hoverEnabled: true
                        leftPadding: 0
                        rightPadding: 0
                        Accessible.name: title

                        background: Rectangle {
                            radius: Theme.radiusSmall
                            color: treeRow.selected ? Theme.accentSoft
                                : treeRow.hovered || treeRow.down ? Theme.surfaceBlue
                                : "transparent"
                            border.width: treeRow.visualFocus ? 1 : 0
                            border.color: Theme.accent
                        }

                        contentItem: RowLayout {
                            spacing: 6
                            Item { Layout.preferredWidth: treeRow.depth * 15 + 2 }
                            ModernIcon {
                                Layout.preferredWidth: 14
                                name: "chevron"
                                visible: treeRow.hasChildren
                                rotation: treeRow.expanded ? 90 : 0
                                iconSize: 11
                                iconColor: Theme.mutedText
                            }
                            Item {
                                Layout.preferredWidth: 14
                                visible: !treeRow.hasChildren
                            }
                            ModernIcon {
                                Layout.preferredWidth: 16
                                name: treeRow.iconName
                                iconSize: 15
                                iconColor: treeRow.selected ? Theme.accent : Theme.accentDark
                            }
                            Label {
                                Layout.fillWidth: true
                                text: treeRow.title
                                color: treeRow.selected ? Theme.accentDark : Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                                font.weight: treeRow.selected ? Font.DemiBold : Font.Normal
                                elide: Text.ElideRight
                            }
                        }

                        onClicked: {
                            if (hasChildren)
                                documentTreeModel.setProperty(index, "expanded", !expanded)
                            else
                                guideDialog.currentDocumentIndex = pageIndex
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.preferredWidth: 1
            Layout.fillHeight: true
            Layout.leftMargin: 12
            Layout.rightMargin: 18
            color: Theme.divider
        }

        StackLayout {
            id: documentStack
            objectName: "stk_104_documentation"
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: guideDialog.currentDocumentIndex

            DocumentPage {
                documentTitle: qsTr("序号、点号与 IOA")
                summary: qsTr("界面显示、点表来源和协议通信分别使用不同字段；三者不能互相替代。")

                SectionTitle { text: qsTr("三个字段必须分开") }
                RuleText {
                    objectName: "lbl_104_guide_sequence_rule"
                    text: qsTr("序号：仅表示当前表格中的行次序，从 1 连续显示；排序、筛选或增删点后可以变化，不参与任何通信计算。")
                }
                RuleText {
                    objectName: "lbl_104_guide_point_rule"
                    text: qsTr("点号：来自原始 Excel/RCD 点表，原样保留，允许从 0 或 1 开始，也允许跳号。CSV 只有绝对 IOA 或通信中动态发现的点没有原始点号，界面显示“—”。")
                }
                RuleText {
                    objectName: "lbl_104_guide_ioa_rule"
                    text: qsTr("IOA：IEC104 实际通信地址。它由原始点号换算或直接取自 CSV，绝不使用界面序号计算。")
                }
                FormulaCard {
                    firstFormula: qsTr("0 基点号：IOA = BaseIOA + 点号")
                    secondFormula: qsTr("1 基点号：IOA = BaseIOA + 点号 - 1")
                }
                Callout {
                    message: qsTr("记忆要点：序号只管显示，点号保留原值，IOA 才用于通信。")
                }
            }

            DocumentPage {
                documentTitle: qsTr("点表导入与地址分段")
                summary: qsTr("规则由程序自动执行，同一份文件在客户端和模拟服务端会得到相同结果。")

                SectionTitle { text: qsTr("点号基准") }
                RuleText {
                    objectName: "lbl_104_guide_import_rule"
                    text: qsTr("遥信、遥测、遥控、遥调四个分组分别判断点号基准：分组内出现点号 0 就按 0 基，否则按 1 基。")
                }
                SectionTitle { text: qsTr("BaseIOA 来源") }
                RuleText {
                    text: qsTr("Excel 声明“104 通道起始位置”时优先作为 BaseIOA；未声明时使用固定分段。RCD 没有独立起始地址时也使用固定分段。")
                }
                FormulaCard {
                    firstFormula: qsTr("遥信 0x0001–0x4000 · 遥测 0x4001–0x6000")
                    secondFormula: qsTr("遥控 0x6001–0x6200 · 遥调 0x6201–0xFFFF")
                }
                RuleText {
                    text: qsTr("使用默认分段时，换算后超出对应段的点会被跳过，即使地址仍在 24 位范围内；导入后请查看摘要中的跳过行和基址判定。")
                }
                RuleText {
                    text: qsTr("Excel 点表声明起始地址时按声明地址换算，不受默认分段上限约束；CSV 直接使用绝对 IOA，仍须符合有效范围。")
                }
                SectionTitle { text: qsTr("绝对地址") }
                RuleText {
                    text: qsTr("CSV 的 IOA 列是绝对地址，直接使用，不再做点号换算；没有原始点号时界面显示“—”。")
                }
                SectionTitle { text: qsTr("文件与失败处理") }
                RuleText {
                    text: qsTr("支持本地 XLS、XLSX、CSV 和 RCD，文件不得超过 32 MiB。CSV 地址列必须命名为 IOA，还需包含 name 和 type；出现冲突的重复 IOA 时整批导入失败。")
                }
                RuleText {
                    text: qsTr("导入失败会保留原点表，并在导入窗口显示原因；修正文件或选择正确编码后重试。导入成功后点表整体替换，请检查点数和跳过行。")
                }
            }

            DocumentPage {
                documentTitle: qsTr("地址稳定性与有效范围")
                summary: qsTr("现场后续加点时，已有通信地址必须保持稳定。")

                SectionTitle { text: qsTr("跳号保留") }
                RuleText {
                    text: qsTr("点号跳号产生的 IOA 地址空洞必须保留，不能按现有行数压缩。后续插入新点时，已有点的 IOA 不应改变，变化的只能是界面序号。")
                }
                SectionTitle { text: qsTr("有效范围") }
                RuleText {
                    text: qsTr("IOA 有效范围为 1–16777215；越界数据不能靠重排或压缩修复。")
                }
                Callout {
                    message: qsTr("禁止使用界面序号计算 IOA，也禁止为了连续显示而重排真实点号。")
                }
            }

            DocumentPage {
                documentTitle: qsTr("连接与公共地址")
                summary: qsTr("TCP 建立成功不代表 IEC104 应用层参数已经匹配。")

                SectionTitle { text: qsTr("参数规则") }
                RuleText {
                    text: qsTr("默认端口为 2404。公共地址（CA）必须与对端一致；本地或监听 IP 仅在需要指定网卡时调整。")
                }
                SectionTitle { text: qsTr("排查顺序") }
                RuleText {
                    text: qsTr("出现已连接但无数据、总召被拒绝或命令被拒绝时，优先核对 CA、点表 IOA 与点类型，再检查对端是否已进入数据传输状态。")
                }
            }

            DocumentPage {
                documentTitle: qsTr("控制与反馈")
                summary: qsTr("遥控、遥调命令与现场反馈是两个阶段，协议确认不等于设备动作完成。")

                SectionTitle { text: qsTr("同地址反馈") }
                RuleText {
                    text: qsTr("普通模拟服务端点表中，遥控与同 IOA 的遥信反馈点、遥调与同 IOA 的遥测反馈点共用地址；给控制行赋值时实际更新对应反馈点。")
                }
                SectionTitle { text: qsTr("规约测试反馈") }
                RuleText {
                    text: qsTr("PowerComm104Test 规约测试的遥控、遥调可分别配置命令 IOA 和关联反馈 IOA；反馈 IOA 必须与命令 IOA 不同。执行成功后按配置的反馈地址上送。")
                }
                SectionTitle { text: qsTr("执行结果") }
                RuleText {
                    text: qsTr("客户端按预置、执行、撤销流程发送命令。激活确认只表示对端已受理协议阶段，最终状态应以遥信或遥测回读为准。")
                }
            }

            DocumentPage {
                documentTitle: qsTr("操作与问题排查")
                summary: qsTr("先确认连接和数据传输状态，再结合点表及通信日志定位问题。")

                SectionTitle { text: qsTr("客户端") }
                RuleText {
                    text: qsTr("填写服务器地址、端口和公共地址，按需导入点表并连接；连接后可执行总召。需要自动恢复时，在连接配置中开启自动重连并设置间隔。")
                }
                SectionTitle { text: qsTr("模拟服务端") }
                RuleText {
                    text: qsTr("先导入点表，配置监听地址、端口和公共地址，再启动监听。等待主站连接并进入 STARTDT 数据传输状态后，可赋值和主动上送。停止监听后可更换点表。")
                }
                SectionTitle { text: qsTr("问题排查") }
                RuleText {
                    text: qsTr("从日志工具栏打开“问题排查”，按连接、数据传输、总召或上送等步骤检查结果与证据。日志中的异常和关联报文可帮助进一步定位。")
                }
                Callout {
                    message: qsTr("排查结论基于本端观察，不能单独证明对端收到、处理或导致了问题；必要时结合对端日志或两端抓包。")
                }
            }

            DocumentPage {
                documentTitle: qsTr("通信日志与会话")
                summary: qsTr("连接组方便查看一次连接过程，单次会话用于区分每次连接尝试。")

                SectionTitle { text: qsTr("客户端连接组") }
                RuleText {
                    text: qsTr("一次有效的手动连接建立一个连接组，后续自动重连沿用该组；每次尝试都有独立会话号，即使尝试未能连上。手动断开后重新连接或主动更换目标时建立新组，即使 IP 相同也是如此。")
                }
                SectionTitle { text: qsTr("筛选范围") }
                RuleText {
                    text: qsTr("可根据记录中的来源按连接组、通道和会话筛选；选择连接组可查看其中各次尝试，再选择单次会话可缩小范围。选项来自已显示的保留记录，待刷新或已淘汰记录不会形成额外选项。")
                }
                RuleText {
                    text: qsTr("服务端按连接会话区分主站；同一 IP 的不同连接仍是不同会话。查看历史记录时，请核对会话和端点，避免混淆重连前后的报文。")
                }
            }

            DocumentPage {
                documentTitle: qsTr("日志保存与复盘")
                summary: qsTr("按需要选择当前筛选导出、现场快照或连续录制，并留意保存范围。")

                SectionTitle { text: qsTr("暂停与导出") }
                RuleText {
                    text: qsTr("暂停显示只停止界面刷新，不停止通信或采集。普通事件或报文导出仅包含冻结时当前筛选下已显示的记录，暂停期间待刷新的记录不在其中。")
                }
                RuleText {
                    text: qsTr("“现场快照”同时保存全部保留和待刷新的事件与报文，不受当前筛选限制；缓存有上限，已清空或淘汰的记录无法找回。")
                }
                SectionTitle { text: qsTr("连续录制与离线查看") }
                RuleText {
                    text: qsTr("长时间值守或复现间歇故障时，可在“导出…”中开始连续录制；录制不受显示筛选和缓存上限影响。请留意录制失败或丢弃提示。")
                }
                RuleText {
                    text: qsTr("通过“更多操作 → 打开离线日志…”打开本产品导出的 JSON、JSONL 分卷或录制目录中的 session.json，继续筛选和查看关联报文。转交录制时请保留摘要及全部分卷；诊断包需先解压。")
                }
            }
        }
    }
}
