import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.IEC104

AppDialog {
    id: root
    required property Iec104ConnectionModel connections
    property int editingRow: -1
    property bool renameOnly: false
    property string applyError: ""
    signal connectionCreated(int row)
    readonly property bool locked: editingRow >= 0 && (connections.activeController.connected
        || connections.activeController.connecting || connections.activeController.retryPending)
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(440, parent ? parent.width - 32 : 440)
    modal: true
    title: editingRow < 0 ? qsTr("新建连接") : renameOnly ? qsTr("改名") : qsTr("连接设置")
    objectName: "dlg_104_connection_settings"

    function openNew() {
        renameOnly = false
        editingRow = -1
        connectionName.text = connections.suggestedName()
        serverAddress.text = ""
        serverPort.text = "2404"
        commonAddress.text = "1"
        applyError = ""
        open()
    }
    function openExisting(nameOnly) {
        renameOnly = !!nameOnly
        editingRow = connections.activeIndex
        connectionName.text = connections.activeName
        serverAddress.text = connections.activeController.serverAddress
        serverPort.text = String(connections.activeController.serverPort)
        commonAddress.text = String(connections.activeController.commonAddress)
        applyError = ""
        open()
    }
    function openRemove() {
        editingRow = connections.activeIndex
        applyError = ""
        removeDialog.open()
    }
    contentItem: ColumnLayout {
        spacing: 10
        FormField { id: connectionName; label: qsTr("连接名称"); Layout.fillWidth: true }
        FormField {
            id: serverAddress
            visible: !root.renameOnly
            objectName: "le_104_server_address"
            label: qsTr("服务器 IP")
            enabled: !root.locked
            Layout.fillWidth: true
        }
        FormField {
            id: serverPort
            visible: !root.renameOnly
            objectName: "le_104_server_port"
            label: qsTr("端口")
            enabled: !root.locked
            validator: IntValidator { bottom: 1; top: 65535 }
            Layout.fillWidth: true
        }
        FormField {
            id: commonAddress
            visible: root.editingRow < 0
            label: qsTr("公共地址")
            validator: IntValidator { bottom: 0; top: 65535 }
            Layout.fillWidth: true
        }
        Label {
            visible: !root.renameOnly
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: Theme.secondaryText
            text: root.editingRow < 0 ? qsTr("保存后自动加载标准示例点表，不会自动连接。接入现场设备前请更换点表。")
                : root.locked ? qsTr("连接或重连期间只可修改名称。")
                : qsTr("公共地址和重连参数可在高级设置中修改。")
        }
        Iec104ErrorLabel { message: root.applyError }
    }
    footer: DialogButtonBox {
        padding: 12
        spacing: 8
        background: Rectangle { color: "transparent" }
        AppButton {
            visible: root.editingRow >= 0 && !root.renameOnly
            enabled: !root.locked && root.connections.count > 1 && !root.connections.activeController.importing
            text: qsTr("移除连接")
            DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
            onClicked: removeDialog.open()
        }
        AppButton { text: qsTr("取消"); DialogButtonBox.buttonRole: DialogButtonBox.ActionRole; onClicked: root.close() }
        AppButton {
            text: qsTr("保存")
            primary: true
            objectName: "btn_104_save_connection"
            DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
            onClicked: {
                if (root.editingRow < 0 && commonAddress.text.trim().length === 0) {
                    root.applyError = qsTr("请填写公共地址。")
                    return
                }
                const ok = root.renameOnly
                    ? root.connections.renameConnection(root.editingRow, connectionName.text)
                    : root.editingRow < 0
                    ? root.connections.addConnection(connectionName.text, serverAddress.text,
                        Number(serverPort.text), Number(commonAddress.text))
                    : root.connections.configureConnection(root.editingRow, connectionName.text,
                        serverAddress.text, Number(serverPort.text))
                if (ok) {
                    const createdRow = root.editingRow < 0 ? root.connections.count - 1 : -1
                    root.close()
                    if (createdRow >= 0) root.connectionCreated(createdRow)
                } else root.applyError = root.connections.errorText
            }
        }
    }
    AppDialog {
        id: removeDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 420
        modal: true
        title: qsTr("移除连接？")
        standardButtons: Dialog.Ok | Dialog.Cancel
        contentItem: Label {
            text: qsTr("将移除 %1 的连接配置及本次内存中的数据和日志，原点表文件保留。")
                .arg(root.connections.activeName)
            wrapMode: Text.Wrap
        }
        onAccepted: {
            if (root.connections.removeConnection(root.editingRow)) root.close()
            else root.applyError = root.connections.errorText
        }
    }
}
