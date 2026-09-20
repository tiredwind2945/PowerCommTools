import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services
import PowerComm.IEC104

AppDialog {
    id: root
    objectName: "dlg_104_point_import"
    required property var targetController
    property bool serverSide: false
    property bool startAfterImport: false
    property url sourceFile
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(600, parent ? parent.width - 32 : 600)
    modal: true
    title: qsTr("导入 IEC104 点表")
    closePolicy: targetController.importing ? Popup.NoAutoClose : Popup.CloseOnEscape
    // Reset the "导入后自动连接/启动" 标记，避免用户取消后再做无关导入时被误触发。
    onClosed: startAfterImport = false

    FileDialog {
        id: filePicker
        title: qsTr("选择点表")
        nameFilters: [qsTr("点表 (*.xlsx *.xls *.csv *.rcd)")]
        onAccepted: root.sourceFile = selectedFile
    }
    contentItem: ColumnLayout {
        spacing: 12
        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: root.serverSide
                ? qsTr("使用所选文件替换当前点表。遥控/遥调按同 IOA 反馈点导入并自动启用；数据初值为 0、质量为 IV（无效）。须停止监听后导入。")
                : qsTr("替换点表描述并导入遥控/遥调定义，保留已收到的反馈值；未回读点显示“待接收”。同一类型按 IOA 匹配名称和单位。")
            color: Theme.secondaryText
        }
        Label {
            Layout.fillWidth: true
            visible: root.startAfterImport
            text: root.startAfterImport
                ? (root.serverSide ? qsTr("导入成功后将自动启动监听。")
                                   : qsTr("导入成功后将自动连接。"))
                : ""
            wrapMode: Text.Wrap
            color: Theme.accent
            font.weight: Font.DemiBold
        }
        RowLayout {
            Layout.fillWidth: true
            Label {
                Layout.fillWidth: true
                text: root.sourceFile.toString().length ? decodeURIComponent(root.sourceFile.toString()) : qsTr("尚未选择文件")
                elide: Text.ElideMiddle
                color: Theme.primaryText
            }
            AppButton { text: qsTr("选择文件…"); enabled: !root.targetController.importing; onClicked: filePicker.open() }
        }
        Label { text: qsTr("地址规则"); color: Theme.primaryText }
        AppComboBox {
            id: addressMode
            Layout.fillWidth: true
            enabled: !root.targetController.importing
            translationContext: "Iec104PointImportDialog"
            model: [
                QT_TR_NOOP("按工程规则换算（遥测进入 0x4000 段，遥控优先使用表头起始地址）"),
                QT_TR_NOOP("点号直接作为 IOA（忽略表头和分段规则）"),
                QT_TR_NOOP("四遥固定分段（IOA = 段基址 + 点号；零号点有效，跳号保留空洞）")
            ]
        }
        RowLayout {
            Layout.fillWidth: true
            visible: addressMode.currentIndex === 2
            Label { text: qsTr("点号基准"); color: Theme.primaryText }
            AppComboBox {
                id: pointNoBase
                Layout.fillWidth: true
                enabled: !root.targetController.importing
                translationContext: "Iec104PointImportDialog"
                model: [QT_TR_NOOP("0 基（点号 0 → 段基址：遥信 0x0001、遥测 0x4001、遥控 0x6001、遥调 0x6201）"),
                        QT_TR_NOOP("1 基（点号 1 → 段基址）")]
            }
        }
        RowLayout {
            Label { text: qsTr("CSV 编码"); color: Theme.primaryText }
            AppComboBox {
                id: encoding
                Layout.fillWidth: true
                enabled: !root.targetController.importing
                model: ["UTF-8", "GB18030"]
            }
        }
        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: qsTr("Excel：识别遥信、遥测、遥控工作表；兼容从 0 开始的点号，零号遥信/遥测会跳过。RCD：导入遥信、遥测、遥控和遥调。CSV：包含 IOA、name、type（YX/YC/YK/YT），可选 unit。Excel 中无效行会跳过并提示，重复地址采用最后一条；CSV 无效数据仍整批拒绝。文件上限 32 MiB。")
            color: Theme.secondaryText
            font.pixelSize: Theme.fontSmall
        }
        Label {
            Layout.fillWidth: true
            visible: root.targetController.importMessage.length > 0
            text: root.targetController.importMessage
            wrapMode: Text.Wrap
            color: Theme.primaryText
            Accessible.role: Accessible.StaticText
        }
        RowLayout {
            Item { Layout.fillWidth: true }
            AppButton { text: qsTr("关闭"); enabled: !root.targetController.importing; onClicked: root.close() }
            AppButton {
                primary: true
                text: root.targetController.importing ? qsTr("正在导入…") : qsTr("开始导入")
                enabled: root.sourceFile.toString().length > 0 && !root.targetController.importing
                onClicked: root.targetController.importPointTable(
                    root.sourceFile, addressMode.currentIndex, encoding.currentText,
                    pointNoBase.currentIndex === 0 ? 0 : 1)
            }
        }
    }
}
