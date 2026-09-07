import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools

Dialog {
    id: root
    required property Iec104ServerController controller
    property int originalIoa: -1
    property string validationError: ""
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 420
    modal: true
    title: originalIoa < 0 ? qsTr("新增模拟点") : qsTr("编辑点值")
    closePolicy: Popup.CloseOnEscape

    function openPoint(point) {
        originalIoa = point.ioa === undefined ? -1 : point.ioa
        ioaField.text = originalIoa < 0 ? "" : String(originalIoa)
        typeField.currentIndex = point.type === 2 ? 1 : 0
        nameField.text = point.name || ""
        valueField.text = point.value === undefined ? "0" : String(point.value)
        unitField.text = point.unit || ""
        qualityField.currentIndex = point.quality === 128 ? 1 : point.quality === 16 ? 2 : 0
        validationError = ""
        open()
    }

    contentItem: ColumnLayout {
        spacing: 12
        Label {
            Layout.fillWidth: true
            text: qsTr("保存后更新总召数据源；主动上送需手动触发。")
            color: Theme.secondaryText
            font.pixelSize: 11
            wrapMode: Text.Wrap
        }
        FormField {
            id: ioaField
            objectName: "le_104srv_point_ioa"
            Layout.fillWidth: true
            label: "IOA"
            enabled: root.originalIoa < 0
        }
        RowLayout {
            Label { text: qsTr("类型"); Layout.preferredWidth: 76; color: Theme.secondaryText }
            ComboBox {
                id: typeField
                Layout.fillWidth: true
                enabled: root.originalIoa < 0
                model: [qsTr("遥信 · 单点"), qsTr("遥测 · 浮点")]
            }
        }
        FormField { id: nameField; objectName: "le_104srv_point_name"; Layout.fillWidth: true; label: qsTr("名称") }
        FormField { id: valueField; objectName: "le_104srv_point_value"; Layout.fillWidth: true; label: qsTr("当前值") }
        FormField { id: unitField; Layout.fillWidth: true; label: qsTr("单位"); enabled: typeField.currentIndex === 1 }
        RowLayout {
            Label { text: qsTr("质量"); Layout.preferredWidth: 76; color: Theme.secondaryText }
            ComboBox {
                id: qualityField
                Layout.fillWidth: true
                model: [qsTr("有效"), qsTr("无效 IV"), qsTr("被封锁 BL")]
            }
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
        Button { text: qsTr("取消"); DialogButtonBox.buttonRole: DialogButtonBox.RejectRole }
        Button {
            objectName: "btn_104srv_point_save"
            text: qsTr("保存")
            enabled: !root.controller.sending
            DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
            onClicked: {
                if (root.controller.savePoint(root.originalIoa, ioaField.text,
                        typeField.currentIndex + 1, nameField.text, valueField.text,
                        unitField.text, [0, 128, 16][qualityField.currentIndex]))
                    root.close()
                else
                    root.validationError = root.controller.errorText
            }
        }
        onRejected: root.close()
    }
}
