import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PowerCommTools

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

    FileDialog {
        id: filePicker
        title: qsTr("选择点表")
        nameFilters: [qsTr("点表 (*.xlsx *.xls *.csv)")]
        onAccepted: root.sourceFile = selectedFile
    }
    contentItem: ColumnLayout {
        spacing: 12
        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: root.serverSide
                ? qsTr("新增遥信、遥测数据点及同地址遥控，不覆盖已有地址。数据点初值为 0、质量为 IV（无效）；遥控 IOA 必须存在同地址遥信，否则整批拒绝。须停止监听后导入。")
                : qsTr("替换点表描述，保留已收到的数值；未收到数据的点显示“待接收”。同一类型按 IOA 匹配名称和单位。")
            color: Theme.secondaryText
        }
        Label {
            Layout.fillWidth: true
            visible: root.startAfterImport
            text: qsTr("导入成功后将自动启动监听。")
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
            model: [QT_TR_NOOP("按表头起始地址 + 点号 − 1；无起始地址时直接使用点号"), QT_TR_NOOP("点号直接作为 IOA（忽略表头起始地址）")]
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
            text: qsTr("Excel：使用遥信、遥测、遥控工作表，包含点号、信号名称，可选单位列。CSV：包含 IOA、name、type（YX/YC/YK），可选 unit；逗号分隔。客户端只使用遥信/遥测；服务端要求每个遥控存在同 IOA 遥信，并自动建立联动。当前不接入遥调。变比不自动作用于收发值。重复地址或无效数据会整批拒绝。文件上限 32 MiB。")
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
                onClicked: root.targetController.importPointTable(root.sourceFile, addressMode.currentIndex === 0, encoding.currentText)
            }
        }
    }
}
