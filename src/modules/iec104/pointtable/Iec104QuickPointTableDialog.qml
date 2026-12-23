pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.IEC104

AppDialog {
    id: root
    objectName: "dlg_104_quick_point_table"
    required property var targetController
    property bool serverSide: false
    property bool startAfterGeneration: false
    property bool generationPending: false
    property string applyError: ""
    readonly property bool hasPoints: Number(statusCount.text) > 0
        || Number(measurementCount.text) > 0 || Number(counterCount.text) > 0

    signal generated()
    signal importRequested()

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(420, parent ? parent.width - 32 : 420)
    modal: true
    title: qsTr("快速生成点表")
    closePolicy: generationPending ? Popup.NoAutoClose : Popup.CloseOnEscape

    onAboutToShow: {
        generationPending = false
        applyError = ""
        statusCount.text = "200"
        measurementCount.text = "200"
        counterCount.text = "200"
    }
    onOpened: {
        statusCount.forceActiveFocus()
        statusCount.selectAll()
    }
    onClosed: generationPending = false

    function openForStart(start) {
        startAfterGeneration = start
        open()
    }

    function generate() {
        if (!generateButton.enabled)
            return
        applyError = ""
        generationPending = true
        if (!targetController.generatePointTable(Number(statusCount.text),
                                                 Number(measurementCount.text),
                                                 Number(counterCount.text))) {
            generationPending = false
            applyError = targetController.importMessage
        }
    }

    Connections {
        target: root.targetController
        function onImportFinished(success) {
            if (!root.generationPending)
                return
            if (!success) {
                root.generationPending = false
                root.applyError = root.targetController.importMessage
                return
            }
            // 导入完成信号返回后，导入器才清除 loading 状态。
            const controller = root.targetController
            Qt.callLater(function() {
                if (root.visible && root.generationPending && root.targetController === controller) {
                    root.close()
                    root.generated()
                }
            })
        }
    }

    component CountLabel: Label {
        color: Theme.secondaryText
        font.pixelSize: Theme.fontBody
    }
    component CountField: AppTextField {
        Layout.fillWidth: true
        enabled: !root.generationPending
        inputMethodHints: Qt.ImhDigitsOnly
        validator: RegularExpressionValidator { regularExpression: /[0-9]{1,5}/ }
        onAccepted: root.generate()
    }

    contentItem: ColumnLayout {
        spacing: 12
        Label {
            Layout.fillWidth: true
            color: Theme.secondaryText
            wrapMode: Text.Wrap
            text: qsTr("填 0 可跳过该类型，合计须为 1–10000 点。")
        }
        Label {
            Layout.fillWidth: true
            visible: !root.startAfterGeneration && root.targetController.pointTableName.length > 0
            text: qsTr("生成成功后将替换当前点表并重置点值。")
            color: Theme.warningText
            wrapMode: Text.Wrap
        }
        GridLayout {
            Layout.fillWidth: true
            columns: 2
            rowSpacing: 8
            columnSpacing: 12
            CountLabel { id: statusLabel; text: qsTr("遥信数量") }
            CountField {
                id: statusCount
                objectName: "le_104_quick_point_table_status"
                Accessible.name: statusLabel.text
            }
            CountLabel { id: measurementLabel; text: qsTr("遥测数量") }
            CountField {
                id: measurementCount
                objectName: "le_104_quick_point_table_measurement"
                Accessible.name: measurementLabel.text
            }
            CountLabel { id: counterLabel; text: qsTr("遥脉数量") }
            CountField {
                id: counterCount
                objectName: "le_104_quick_point_table_counter"
                Accessible.name: counterLabel.text
            }
        }
        Label {
            Layout.fillWidth: true
            visible: root.generationPending
            text: visible ? root.targetController.importMessage : ""
            color: Theme.secondaryText
            wrapMode: Text.Wrap
        }
        Iec104ErrorLabel { message: root.applyError }
        RowLayout {
            Layout.fillWidth: true
            AppButton {
                objectName: "btn_104_quick_point_table_import"
                text: qsTr("导入现有点表…")
                enabled: !root.generationPending && !root.targetController.importing
                onClicked: {
                    root.close()
                    root.importRequested()
                }
            }
            Item { Layout.fillWidth: true }
            AppButton {
                objectName: "btn_104_quick_point_table_cancel"
                text: qsTr("取消")
                enabled: !root.generationPending
                onClicked: root.close()
            }
            AppButton {
                id: generateButton
                objectName: "btn_104_quick_point_table_generate"
                primary: true
                text: !root.startAfterGeneration ? qsTr("生成点表")
                    : root.serverSide ? qsTr("生成并启动监听") : qsTr("生成并连接")
                enabled: !root.generationPending && !root.targetController.importing
                    && root.hasPoints && statusCount.acceptableInput
                    && measurementCount.acceptableInput && counterCount.acceptableInput
                onClicked: root.generate()
            }
        }
    }
}
