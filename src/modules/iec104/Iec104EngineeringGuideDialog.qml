import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

// 面向现场使用的规则摘要。详细设计依据见 docs/iec104pointnumbering.md；
// 修改点号或 IOA 契约时，须同步更新这里的用户可见说明。
AppDialog {
    id: guideDialog
    objectName: "dlg_104_engineering_guide"
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(760, parent ? parent.width - 48 : 760)
    height: Math.min(720, parent ? parent.height - 48 : 720)
    modal: true
    title: qsTr("IEC104 工程规则")
    standardButtons: Dialog.Close

    component SectionTitle: Label {
        Layout.fillWidth: true
        Layout.topMargin: 8
        color: Theme.primaryText
        font.pixelSize: Theme.fontSection
        font.weight: Font.Bold
        wrapMode: Text.WordWrap
    }

    component RuleText: Label {
        Layout.fillWidth: true
        color: Theme.secondaryText
        font.pixelSize: Theme.fontBody
        lineHeight: 1.35
        wrapMode: Text.WordWrap
    }

    contentItem: ScrollView {
        id: guideScroll
        clip: true
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical.policy: ScrollBar.AsNeeded

        ColumnLayout {
            width: guideScroll.availableWidth
            spacing: 10

            Label {
                Layout.fillWidth: true
                text: qsTr("这里说明界面显示与点表导入采用的固定规则。规则由程序自动执行，同一份文件在客户端和模拟服务端会得到相同结果。")
                color: Theme.mutedText
                font.pixelSize: Theme.fontBody
                wrapMode: Text.WordWrap
            }

            SectionTitle { text: qsTr("序号、点号与 IOA") }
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

            Rectangle {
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
                        text: qsTr("0 基点号：IOA = BaseIOA + 点号")
                        color: Theme.primaryText
                        font.family: "Cascadia Mono"
                        font.pixelSize: Theme.fontBody
                    }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("1 基点号：IOA = BaseIOA + 点号 - 1")
                        color: Theme.primaryText
                        font.family: "Cascadia Mono"
                        font.pixelSize: Theme.fontBody
                    }
                }
            }

            SectionTitle { text: qsTr("导入与分段") }
            RuleText {
                objectName: "lbl_104_guide_import_rule"
                text: qsTr("• 遥信、遥测、遥控、遥调四个分组分别判断点号基准：分组内出现点号 0 就按 0 基，否则按 1 基。\n• Excel 声明“104 通道起始位置”时优先作为 BaseIOA；未声明时使用固定分段。\n• 固定分段：遥信 0x0001、遥测 0x4001、遥控 0x6001、遥调 0x6201。\n• CSV 的 IOA 列是绝对地址，直接使用，不再做点号换算。")
            }

            SectionTitle { text: qsTr("现场必须保持的约束") }
            RuleText {
                text: qsTr("• 点号跳号产生的 IOA 地址空洞必须保留，不能按现有行数压缩。后续插入新点时，已有点的 IOA 不应改变。\n• IOA 有效范围为 1–16777215；越界数据不能靠重排或压缩修复。\n• 模拟服务端中，遥控与同 IOA 的遥信反馈点、遥调与同 IOA 的遥测反馈点共用地址；给控制行赋值时实际更新对应反馈点。\n• 公共地址（CA）必须与对端一致；出现已连接但无数据、总召或命令被拒绝时，应优先核对 CA、点表 IOA 和类型。")
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.topMargin: 4
                implicitHeight: reminder.implicitHeight + 24
                radius: Theme.radiusSmall
                color: Theme.accentSoft
                border.color: Theme.accent
                Label {
                    id: reminder
                    anchors.fill: parent
                    anchors.margins: 12
                    text: qsTr("记忆要点：序号只管显示，点号保留原值，IOA 才用于通信。")
                    color: Theme.accentDark
                    font.pixelSize: Theme.fontBody
                    font.weight: Font.DemiBold
                    wrapMode: Text.WordWrap
                }
            }
        }
    }
}
