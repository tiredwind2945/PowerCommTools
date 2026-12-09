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
    height: Math.min(implicitHeight, parent ? Math.max(0, parent.height - 24) : implicitHeight)
    implicitWidth: 880
    width: Math.min(implicitWidth, parent ? Math.max(0, parent.width - 32) : implicitWidth)
    FontMetrics { id: formMetrics; font.pixelSize: Theme.fontSmall }
    readonly property real labelColumnWidth: Math.ceil(Math.max(64,
        formMetrics.advanceWidth(minimumField.label), formMetrics.advanceWidth(maximumField.label),
        formMetrics.advanceWidth(measurementField.label), formMetrics.advanceWidth(measurementPercentField.label),
        formMetrics.advanceWidth(amplitudeField.label), formMetrics.advanceWidth(statusField.label),
        formMetrics.advanceWidth(percentField.label)))
    readonly property real unitColumnWidth: Math.max(amplitudeUnit.implicitWidth, statusUnit.implicitWidth)
    modal: true
    title: qsTr("网关数据模拟")
    property string applyError: ""
    function revealError() {
        const view = simulationBody.contentItem
        view.contentY = Math.max(0, simulationForm.implicitHeight - view.height)
    }
    onApplyErrorChanged: if (applyError.length > 0) Qt.callLater(revealError)
    onOpened: simulationBody.contentItem.contentY = 0

    onAboutToShow: {
        const options = targetController.simulationOptions
        minimumField.text = String(options.minimum)
        maximumField.text = String(options.maximum)
        measurementField.text = String(options.measurementIntervalMs / 1000)
        measurementPercentField.text = String(options.measurementChangePercent)
        amplitudeField.text = String(options.measurementAmplitudePercent)
        statusField.text = String(options.statusChangeIntervalMs / 1000)
        percentField.text = String(options.statusChangePercent)
        applyError = ""
    }

    function apply() {
        const fields = [minimumField, maximumField, measurementField, measurementPercentField,
                        amplitudeField, statusField, percentField]
        for (const field of fields) {
            if (field.text.trim().length === 0 || !isFinite(Number(field.text))) {
                applyError = qsTr("请输入有效的数值、比例和周期。")
                return
            }
        }
        if (targetController.saveSimulationOptions({
            minimum: Number(minimumField.text),
            maximum: Number(maximumField.text),
            measurementIntervalMs: Number(measurementField.text) * 1000,
            measurementChangePercent: Number(measurementPercentField.text),
            measurementAmplitudePercent: Number(amplitudeField.text),
            statusChangeIntervalMs: Number(statusField.text) * 1000,
            statusChangePercent: Number(percentField.text)
        })) close()
        else applyError = targetController.errorText
    }

    contentItem: ScrollView {
        id: simulationBody
        objectName: "scv_104srv_simulation_form"
        clip: true
        implicitHeight: simulationForm.implicitHeight
        contentWidth: availableWidth
        contentHeight: simulationForm.implicitHeight
        onContentHeightChanged: if (root.visible && root.applyError.length > 0)
            Qt.callLater(root.revealError)
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical: AppScrollBar { x: simulationBody.width - width }
        ColumnLayout {
            id: simulationForm
            width: simulationBody.availableWidth
            spacing: 12
            Label {
                Layout.fillWidth: true
                text: qsTr("保存参数不会启动模拟。启用后依据已导入点表模拟数据，向所有活动主站上送。")
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.Wrap
            }
            GridLayout {
                Layout.fillWidth: true
                columns: width >= 760 ? 2 : 1
                uniformCellWidths: true
                columnSpacing: 12
                rowSpacing: 12
                Frame {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    padding: 12
                    background: Rectangle {
                        radius: Theme.radiusSmall
                        color: Theme.surfaceMuted
                        border.color: Theme.border
                    }
                    contentItem: ColumnLayout {
                        spacing: 10
                        Label {
                            text: qsTr("遥测设置")
                            color: Theme.primaryText
                            font.pixelSize: Theme.fontSection
                            font.weight: Font.DemiBold
                        }
                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            columnSpacing: 8
                            rowSpacing: 8
                            // 两组共用标签宽度和单位列宽，输入框左右边缘保持对齐。
                            FormField {
                                id: minimumField
                                objectName: "le_104srv_simulation_minimum"
                                Layout.fillWidth: true
                                label: qsTr("下限")
                                labelWidth: root.labelColumnWidth
                                validator: DoubleValidator { notation: DoubleValidator.ScientificNotation }
                            }
                            Item { Layout.preferredWidth: root.unitColumnWidth }
                            FormField {
                                id: maximumField
                                objectName: "le_104srv_simulation_maximum"
                                Layout.fillWidth: true
                                label: qsTr("上限")
                                labelWidth: root.labelColumnWidth
                                validator: DoubleValidator { notation: DoubleValidator.ScientificNotation }
                            }
                            Item { Layout.preferredWidth: root.unitColumnWidth }
                            FormField {
                                id: measurementField
                                objectName: "le_104srv_simulation_measurement_interval"
                                Layout.fillWidth: true
                                label: qsTr("更新周期")
                                labelWidth: root.labelColumnWidth
                                validator: IntValidator { bottom: 1; top: 60 }
                            }
                            Label {
                                Layout.preferredWidth: root.unitColumnWidth
                                text: qsTr("秒（1–60）")
                                color: Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                            }
                            FormField {
                                id: measurementPercentField
                                objectName: "le_104srv_simulation_measurement_percent"
                                Layout.fillWidth: true
                                label: qsTr("变化比例")
                                labelWidth: root.labelColumnWidth
                                validator: IntValidator { bottom: 1; top: 100 }
                            }
                            Label {
                                Layout.preferredWidth: root.unitColumnWidth
                                text: qsTr("%（1–100）")
                                color: Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                            }
                            FormField {
                                id: amplitudeField
                                objectName: "le_104srv_simulation_measurement_amplitude"
                                Layout.fillWidth: true
                                label: qsTr("波动幅度")
                                labelWidth: root.labelColumnWidth
                                validator: DoubleValidator { bottom: 0; top: 100; notation: DoubleValidator.StandardNotation }
                            }
                            Label {
                                id: amplitudeUnit
                                Layout.preferredWidth: root.unitColumnWidth
                                text: qsTr("%量程（0–100）")
                                color: Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: qsTr("每轮按比例随机选点，其余点保持原值；波动幅度按上限与下限之差计算，各点保留原单位。")
                            color: Theme.mutedText
                            font.pixelSize: Theme.fontSmall
                            wrapMode: Text.Wrap
                        }
                    }
                }
                Frame {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    padding: 12
                    background: Rectangle {
                        radius: Theme.radiusSmall
                        color: Theme.surfaceMuted
                        border.color: Theme.border
                    }
                    contentItem: ColumnLayout {
                        spacing: 10
                        Label {
                            text: qsTr("遥信设置")
                            color: Theme.primaryText
                            font.pixelSize: Theme.fontSection
                            font.weight: Font.DemiBold
                        }
                        GridLayout {
                            Layout.fillWidth: true
                            Layout.fillHeight: false
                            columns: 2
                            columnSpacing: 8
                            rowSpacing: 8
                            FormField {
                                id: statusField
                                objectName: "le_104srv_simulation_status_interval"
                                Layout.fillWidth: true
                                label: qsTr("翻转间隔")
                                labelWidth: root.labelColumnWidth
                                validator: IntValidator { bottom: 1; top: 3600 }
                            }
                            Label {
                                id: statusUnit
                                Layout.preferredWidth: root.unitColumnWidth
                                text: qsTr("秒（1–3600）")
                                color: Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                            }
                            FormField {
                                id: percentField
                                objectName: "le_104srv_simulation_status_percent"
                                Layout.fillWidth: true
                                label: qsTr("变化比例")
                                labelWidth: root.labelColumnWidth
                                validator: IntValidator { bottom: 1; top: 100 }
                            }
                            Label {
                                Layout.preferredWidth: root.unitColumnWidth
                                text: qsTr("%（1–100）")
                                color: Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: qsTr("按比例随机翻转合分状态，数量向上取整，同一轮不重复选点。")
                            color: Theme.mutedText
                            font.pixelSize: Theme.fontSmall
                            wrapMode: Text.Wrap
                        }
                        Item { Layout.fillHeight: true }
                    }
                }
            }
            Label {
                Layout.fillWidth: true
                text: qsTr("启动时全部遥测在范围内初始化；无主站时继续更新，点数较多时实际周期可能延长。")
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
            Iec104ErrorLabel { objectName: "lbl_104srv_simulation_error"; message: root.applyError }
        }
    }
    footer: DialogButtonBox {
        padding: 12
        spacing: 8
        alignment: Qt.AlignRight
        background: Rectangle { color: "transparent" }
        AppButton {
            objectName: "btn_104srv_simulation_cancel"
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
