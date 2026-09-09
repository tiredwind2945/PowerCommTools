import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools

AppDialog {
    id: root
    required property Iec104ServerController controller
    property int originalIoa: -1
    property int originalType: 3
    property string validationError: ""
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 440
    modal: true
    title: originalIoa < 0 ? qsTr("新增控制映射") : qsTr("编辑控制映射")
    closePolicy: Popup.CloseOnEscape

    function openControl(control) {
        originalIoa = control.ioa === undefined ? -1 : control.ioa
        originalType = control.type === undefined ? 3 : control.type
        ioaField.text = originalIoa < 0 ? "" : String(originalIoa)
        typeField.currentIndex = originalType === 4 ? 1 : 0
        nameField.text = control.name || ""
        feedbackField.text = control.feedbackIoa > 0 ? String(control.feedbackIoa) : ""
        validationError = ""
        open()
    }

    contentItem: ColumnLayout {
        spacing: 12
        Label {
            Layout.fillWidth: true
            text: qsTr("只有已配置的控制地址才会被确认。遥控映射到遥信反馈，遥调映射到遥测反馈；执行成功后更新并上送反馈点。")
            color: Theme.secondaryText
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
        }
        FormField {
            id: ioaField
            objectName: "le_104srv_control_ioa"
            Layout.fillWidth: true
            label: qsTr("控制 IOA")
            enabled: root.originalIoa < 0
        }
        RowLayout {
            Label { text: qsTr("控制类型"); Layout.preferredWidth: 76; color: Theme.secondaryText }
            AppComboBox {
                id: typeField
                Layout.fillWidth: true
                enabled: root.originalIoa < 0
                translationContext: "Iec104ServerControlDialog"
                model: [QT_TR_NOOP("遥控 · 单点"), QT_TR_NOOP("遥调 · 浮点")]
            }
        }
        FormField {
            id: nameField
            objectName: "le_104srv_control_name"
            Layout.fillWidth: true
            label: qsTr("名称")
        }
        FormField {
            id: feedbackField
            objectName: "le_104srv_feedback_ioa"
            Layout.fillWidth: true
            label: typeField.currentIndex === 0 ? qsTr("反馈遥信 IOA") : qsTr("反馈遥测 IOA")
        }
        Label {
            Layout.fillWidth: true
            visible: root.validationError.length > 0
            text: root.validationError
            color: Theme.danger
            wrapMode: Text.Wrap
        }
    }
    footer: DialogButtonBox {
        AppButton { text: qsTr("取消"); DialogButtonBox.buttonRole: DialogButtonBox.RejectRole }
        AppButton {
            objectName: "btn_104srv_control_save"
            text: qsTr("保存")
            primary: true
            DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
            onClicked: {
                if (root.controller.saveControl(root.originalIoa, root.originalType,
                        ioaField.text, typeField.currentIndex + 3, nameField.text,
                        feedbackField.text))
                    root.close()
                else
                    root.validationError = root.controller.errorText
            }
        }
        onRejected: root.close()
    }
}
