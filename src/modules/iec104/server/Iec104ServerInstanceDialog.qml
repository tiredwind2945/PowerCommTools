import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.IEC104

AppDialog {
    id: root
    required property Iec104ServerInstanceModel instances
    property int targetRow: -1
    property bool copying: false
    property string applyError: ""
    signal instanceCreated()
    objectName: "dlg_104srv_instance"
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(440, parent ? Math.max(0, parent.width - 32) : 440)
    modal: true
    title: copying ? qsTr("复制服务端配置") : targetRow < 0 ? qsTr("新建服务端") : qsTr("编辑服务端")

    function openNew(copy = false) {
        copying = copy
        targetRow = copy ? instances.activeIndex : -1
        nameField.text = instances.suggestedName()
        portField.text = String(instances.suggestedPort())
        maximumField.text = copy ? String(instances.activeController.maximumClients) : "5"
        applyError = ""
        open()
    }

    function openExisting() {
        copying = false
        targetRow = instances.activeIndex
        nameField.text = instances.activeName
        portField.text = String(instances.activeController.listenPort)
        maximumField.text = String(instances.activeController.maximumClients)
        applyError = ""
        open()
    }

    function openRemove() {
        targetRow = instances.activeIndex
        applyError = ""
        removeDialog.open()
    }

    function dismiss() {
        removeDialog.close()
        close()
    }

    function save() {
        const creating = targetRow < 0
        const port = Number(portField.text)
        const maximum = Number(maximumField.text)
        const ok = copying ? instances.copyInstance(targetRow, nameField.text, port)
            : creating ? instances.addInstance(nameField.text, port, maximum)
            : instances.configureInstance(targetRow, nameField.text, port, maximum)
        if (!ok) {
            applyError = instances.errorText
            return
        }
        close()
        if (creating) instanceCreated()
    }

    contentItem: ColumnLayout {
        spacing: 10
        FormField {
            id: nameField
            objectName: "le_104srv_instance_name"
            Layout.fillWidth: true
            label: qsTr("服务端名称")
        }
        FormField {
            id: portField
            objectName: "le_104srv_instance_port"
            Layout.fillWidth: true
            label: qsTr("监听端口")
            validator: IntValidator { bottom: 1; top: 65535 }
        }
        FormField {
            id: maximumField
            objectName: "le_104srv_instance_maximum"
            Layout.fillWidth: true
            label: qsTr("最大客户端")
            validator: IntValidator { bottom: 1; top: 10 }
            readOnly: root.copying
        }
        Label {
            Layout.fillWidth: true
            text: root.copying
                ? qsTr("沿用“%1”的配置并重新导入点表，点值和日志不复制。").arg(root.instances.activeName)
                : root.targetRow < 0 ? qsTr("保存后可导入点表，再手动启动监听。")
                : qsTr("各服务端使用不同的端口。监听 IP 和公共地址可在高级配置中修改。")
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            color: Theme.secondaryText
        }
        Iec104ErrorLabel { message: root.applyError }
    }
    footer: DialogButtonBox {
        padding: 12
        spacing: 8
        background: Rectangle { color: "transparent" }
        AppButton {
            objectName: "btn_104srv_remove_instance"
            text: qsTr("移除服务端")
            visible: root.targetRow >= 0 && !root.copying
            enabled: root.instances.count > 1
            DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
            onClicked: root.openRemove()
        }
        AppButton {
            text: qsTr("取消")
            DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
            onClicked: root.close()
        }
        AppButton {
            objectName: "btn_104srv_save_instance"
            text: qsTr("保存")
            primary: true
            DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
            onClicked: root.save()
        }
    }

    AppDialog {
        id: removeDialog
        objectName: "dlg_104srv_remove_instance"
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: root.width
        modal: true
        title: qsTr("移除服务端？")
        standardButtons: Dialog.Ok | Dialog.Cancel
        contentItem: ColumnLayout {
            Label {
                Layout.fillWidth: true
                text: qsTr("将移除“%1”（端口 %2）的配置及内存中的数据和日志，保留原点表文件。")
                    .arg(root.instances.activeName).arg(root.instances.activeController.listenPort)
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                color: Theme.primaryText
            }
        }
        onAccepted: {
            if (root.instances.removeInstance(root.targetRow))
                root.close()
            else
                root.applyError = root.instances.errorText
        }
    }
}
