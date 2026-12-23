import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs as Dialogs
import PowerComm.Controls

Item {
    id: root
    required property var targetController
    required property bool canReplace
    property bool serverSide: false
    readonly property bool hasTable: targetController.pointTableName.length > 0
    signal importRequested()
    signal generateRequested()

    function openAt(button) {
        const position = button.mapToItem(root, button.width, button.height)
        menu.popup(Math.max(0, position.x - menu.implicitWidth), position.y)
    }

    onTargetControllerChanged: {
        if (menu) menu.close()
        if (clearDialog) clearDialog.close()
        if (restoreDialog) restoreDialog.close()
        if (saveDialog) saveDialog.close()
        if (saveResult) saveResult.close()
    }

    AppMenu {
        id: menu
        objectName: "menu_104_point_table"
        AppMenuItem {
            objectName: "btn_104_point_table_import"
            text: qsTr("导入本地点表…")
            iconName: "folder"
            enabled: !root.targetController.importing && (!root.serverSide || root.canReplace)
            onTriggered: root.importRequested()
        }
        AppMenuItem {
            objectName: "btn_104_point_table_generate"
            text: qsTr("快速生成点表…")
            iconName: "plus"
            enabled: root.canReplace
            onTriggered: root.generateRequested()
        }
        MenuSeparator {}
        AppMenuItem {
            objectName: "btn_104_point_table_restore"
            text: qsTr("恢复标准示例点表")
            iconName: "refresh"
            enabled: root.canReplace && !root.targetController.examplePointTable
            onTriggered: {
                if (root.hasTable)
                    restoreDialog.open()
                else
                    root.targetController.loadExamplePointTable()
            }
        }
        AppMenuItem {
            objectName: "btn_104_point_table_save"
            text: qsTr("另存示例点表…")
            iconName: "save"
            onTriggered: saveDialog.open()
        }
        MenuSeparator {}
        AppMenuItem {
            objectName: "btn_104_point_table_clear"
            text: qsTr("清空点表")
            iconName: "trash"
            destructive: true
            enabled: root.canReplace && root.hasTable
            onTriggered: clearDialog.open()
        }
    }

    AppDialog {
        id: restoreDialog
        objectName: "dlg_104_restore_point_table"
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: 440
        modal: true
        title: qsTr("恢复标准示例点表？")
        standardButtons: Dialog.Ok | Dialog.Cancel
        contentItem: Label {
            text: qsTr("将用 640 点示例替换“%1”并重置点值，原文件保留。示例仅供模拟，接入现场设备前请更换点表。")
                .arg(root.targetController.pointTableName)
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
        }
        onAccepted: root.targetController.loadExamplePointTable()
    }
    AppDialog {
        id: clearDialog
        objectName: "dlg_104_clear_point_table"
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: 440
        modal: true
        title: qsTr("清空点表？")
        standardButtons: Dialog.Ok | Dialog.Cancel
        contentItem: Label {
            text: root.serverSide
                ? qsTr("将移除当前服务端的点表和点值，保留本地源文件。下次打开时仍为空表。")
                : qsTr("将移除当前连接的点表和实时数据，保留本地源文件、变位/SOE 历史和日志。下次打开时仍为空表。")
            wrapMode: Text.Wrap
        }
        onAccepted: root.targetController.clearPointTable()
    }
    Dialogs.FileDialog {
        id: saveDialog
        title: qsTr("另存 IEC104 标准示例点表")
        fileMode: Dialogs.FileDialog.SaveFile
        nameFilters: [qsTr("CSV 文件 (*.csv)")]
        defaultSuffix: "csv"
        onAccepted: {
            if (!root.targetController.saveExamplePointTable(selectedFile))
                saveResult.showResult(false, qsTr("暂时无法保存，请稍后重试。"))
        }
    }
    Connections {
        target: root.targetController
        function onExamplePointTableSaved(success, message) {
            saveResult.showResult(success, message)
        }
    }
    AppDialog {
        id: saveResult
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: 440
        modal: true
        standardButtons: Dialog.Ok
        function showResult(success, message) {
            title = success ? qsTr("示例点表已保存") : qsTr("保存示例点表失败")
            resultText.text = success
                ? qsTr("当前点表保持不变。编辑 CSV 后可通过“导入本地点表…”载入。")
                : message
            open()
        }
        contentItem: Label {
            id: resultText
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
        }
    }
}
