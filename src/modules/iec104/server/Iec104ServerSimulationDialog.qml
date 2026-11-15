import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

AppDialog {
    id: root
    required property var targetController
    objectName: "dlg_104srv_simulation"
    parent: Overlay.overlay
    anchors.centerIn: parent
    implicitWidth: 480
    modal: true
    title: qsTr("网关数据模拟")
    property string applyError: ""

    onAboutToShow: {
        const options = targetController.simulationOptions
        minimumField.text = String(options.minimum)
        maximumField.text = String(options.maximum)
        measurementField.text = String(options.measurementIntervalMs / 1000)
        statusField.text = String(options.statusChangeIntervalMs / 1000)
        applyError = ""
    }

    function apply() {
        const fields = [minimumField, maximumField, measurementField, statusField]
        for (const field of fields) {
            if (field.text.trim().length === 0 || !isFinite(Number(field.text))) {
                applyError = qsTr("请输入有效的数值和周期。")
                return
            }
        }
        if (targetController.saveSimulationOptions({
            minimum: Number(minimumField.text),
            maximum: Number(maximumField.text),
            measurementIntervalMs: Number(measurementField.text) * 1000,
            statusChangeIntervalMs: Number(statusField.text) * 1000
        })) close()
        else applyError = targetController.errorText
    }

    contentItem: ColumnLayout {
        spacing: 10
        Label {
            Layout.fillWidth: true
            text: qsTr("模拟整份点表中的遥信、遥测，向所有活动主站上送。遥测共用以下范围，各点保留原单位。")
            color: Theme.secondaryText
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
        }
        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 8
            rowSpacing: 10
            // 字段共用同一列，单位单独成列，避免后缀长度改变输入框宽度。
            FormField {
                id: minimumField
                objectName: "le_104srv_simulation_minimum"
                Layout.fillWidth: true
                label: qsTr("遥测下限")
                validator: DoubleValidator { notation: DoubleValidator.ScientificNotation }
            }
            Item {}
            FormField {
                id: maximumField
                objectName: "le_104srv_simulation_maximum"
                Layout.fillWidth: true
                label: qsTr("遥测上限")
                validator: DoubleValidator { notation: DoubleValidator.ScientificNotation }
            }
            Item {}
            FormField {
                id: measurementField
                objectName: "le_104srv_simulation_measurement_interval"
                Layout.fillWidth: true
                label: qsTr("遥测周期")
                validator: IntValidator { bottom: 1; top: 60 }
            }
            Label {
                text: qsTr("秒（1–60）")
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
            }
            FormField {
                id: statusField
                objectName: "le_104srv_simulation_status_interval"
                Layout.fillWidth: true
                label: qsTr("遥信间隔")
                validator: IntValidator { bottom: 1; top: 3600 }
            }
            Label {
                text: qsTr("秒（1–3600）")
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
            }
        }
        Label {
            Layout.fillWidth: true
            text: qsTr("遥测从范围内随机初值开始，每轮波动不超过量程的1%；每个遥信间隔随机翻转一个点。无主站时继续更新，总召返回当前值。")
            color: Theme.mutedText
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
        }
        Label {
            Layout.fillWidth: true
            text: root.targetController.testSubmission
                ? qsTr("本次使用测试位 T=1，主站可能不写入实时库。")
                : qsTr("本次使用正常数据 T=0、有效品质；遥控和遥调不参与自动变化。")
            color: root.targetController.testSubmission ? Theme.orange : Theme.secondaryText
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
        }
        Iec104ErrorLabel { message: root.applyError }
    }
    footer: DialogButtonBox {
        padding: 12
        spacing: 8
        alignment: Qt.AlignRight
        background: Rectangle { color: "transparent" }
        AppButton {
            text: qsTr("取消")
            DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
            onClicked: root.close()
        }
        AppButton {
            objectName: "btn_104srv_simulation_save"
            text: qsTr("保存参数")
            primary: true
            enabled: !root.targetController.simulationActive
            DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
            onClicked: root.apply()
        }
    }
}
