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
    /// 本次导入是否由本对话框发起。启动时的自动恢复不经过这里，
    /// 因此不会在无弹窗时弹出摘要；该标记也不在 onClosed 里清除：
    /// “导入后自动连接”会先由页面关闭弹窗，清掉会让摘要丢失。
    property bool importInitiated: false
    onOpened: importInitiated = false
    /// 导入成功后把摘要交给页面展示：对话框此时已关闭，不能只靠弹窗内的文字。
    signal imported(string summary)

    // 导入成功后对话框没有后续动作可做，直接关闭；失败必须留在原地显示原因，
    // 让用户能更换文件后重试。
    Connections {
        target: root.targetController
        function onImportEncodingWarning(message) {
            if (!root.importInitiated) return
            encodingWarningDialog.message = message
            encodingWarningDialog.open()
        }
        function onImportFinished(success) {
            if (!success || !root.importInitiated)
                return
            root.importInitiated = false
            const summary = root.targetController.importMessage
            root.close()
            if (summary.length > 0)
                root.imported(summary)
        }
    }

    AppDialog {
        id: encodingWarningDialog
        objectName: "dlg_104_import_encoding_warning"
        property string message: ""
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(440, parent ? parent.width - 32 : 440)
        modal: true
        title: qsTr("编码提醒")
        standardButtons: Dialog.Ok
        contentItem: Label {
            text: encodingWarningDialog.message
            color: Theme.primaryText
            wrapMode: Text.Wrap
        }
    }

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
                ? qsTr("使用所选文件替换当前点表。遥控/遥调按同 IOA 反馈点导入并自动启用；数据初值为 0、质量为有效。须停止监听后导入。")
                : root.targetController.examplePointTable
                ? qsTr("使用所选文件替换示例点表，同时清除示例的实时数据。新点位在收到反馈前显示“待接收”。")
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
            AppButton {
                text: qsTr("选择文件…")
                enabled: !root.targetController.importing
                onClicked: {
                    // 回到上次导入点表所在目录；没有历史或目录已失效时由系统对话框决定。
                    const folder = root.targetController.pointTableFolder
                    if (folder && folder.toString().length > 0)
                        filePicker.currentFolder = folder
                    filePicker.open()
                }
            }
        }
        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: qsTr("Excel 优先使用 IOA、104信息对象地址、var104 等绝对地址列。无点号设备清单按类型和行序生成地址，仅供模拟。\nExcel/RCD 点号分组含 0 时按 0 基，否则按 1 基。表头起始地址优先，默认按四遥分段。跳号保留空洞，重复映射保留最后一条。\nCSV 需 IOA、name、type（YX/YC/YK/YT），unit 可选。地址冲突或数据无效时整表拒绝。文件上限 32 MiB。")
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
                objectName: "btn_104_point_import_start"
                primary: true
                text: root.targetController.importing ? qsTr("正在导入…") : qsTr("开始导入")
                enabled: root.sourceFile.toString().length > 0 && !root.targetController.importing
                onClicked: {
                    root.importInitiated = true
                    root.targetController.importPointTable(
                        root.sourceFile, "UTF-8")
                }
            }
        }
    }
}
