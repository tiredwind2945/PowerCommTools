import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services
import PowerComm.Modbus

Item {
    id: root
    objectName: "page_modbus_tcp_simulator"

    property alias logController: simulator.logController
    readonly property bool running: simulator.running
    property bool trialBlocked: false
    signal meterTrialRequested(int port, int unitId)
    readonly property int bankColumn: Math.max(108, Math.floor(width * 0.14))
    readonly property int addressColumn: Math.max(80, Math.floor(width * 0.11))
    readonly property int typeColumn: Math.max(130, Math.floor(width * 0.14))
    readonly property int valueColumn: Math.max(112, Math.floor(width * 0.16))

    function stopSimulator() {
        simulator.stop()
    }

    ModbusTcpSimulator {
        id: simulator
        objectName: "controller_modbus_tcp_simulator"
    }

    component TableCell: Label {
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        font.pixelSize: Theme.fontSmall
        color: Theme.secondaryText
        leftPadding: 10
        rightPadding: 6
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 10

        Panel {
            id: settingsPanel
            readonly property bool compactToolbar: width - 2 * contentPadding
                                                     < settingsFields.implicitWidth
                                                       + settingsActions.implicitWidth
                                                       + toolbar.columnSpacing

            Layout.fillWidth: true
            Layout.preferredHeight: compactToolbar ? 100 : 66
            contentPadding: 10

            GridLayout {
                id: toolbar
                anchors.fill: parent
                columns: settingsPanel.compactToolbar ? 1 : 2
                columnSpacing: 10
                rowSpacing: 6

                RowLayout {
                    id: settingsFields
                    Layout.fillWidth: true
                    spacing: 10

                    Label {
                        text: qsTr("仅本机 127.0.0.1")
                        color: Theme.primaryText
                        font.pixelSize: Theme.fontSmall
                        font.weight: Font.DemiBold
                    }

                    Label {
                        text: qsTr("端口")
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                    }
                    AppTextField {
                        id: portInput
                        objectName: "le_modbus_simulator_port"
                        Layout.preferredWidth: 76
                        enabled: !simulator.running
                        text: String(simulator.port)
                        validator: IntValidator { bottom: 1; top: 65535 }
                        Accessible.name: qsTr("监听端口")
                    }
                    Label {
                        text: qsTr("单元号")
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                    }
                    AppTextField {
                        id: unitInput
                        objectName: "le_modbus_simulator_unit"
                        Layout.preferredWidth: 62
                        enabled: !simulator.running
                        text: String(simulator.unitId)
                        validator: IntValidator { bottom: 0; top: 255 }
                        Accessible.name: qsTr("单元号")
                    }
                    AppCheckBox {
                        id: allowWrites
                        text: qsTr("允许主站写模拟值")
                        enabled: !simulator.running
                        checked: false
                    }
                    Item { Layout.fillWidth: true }
                }

                RowLayout {
                    id: settingsActions
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                    spacing: 10

                    AppButton {
                        objectName: "btn_modbus_simulator_save"
                        iconName: "save"
                        compact: true
                        text: qsTr("保存模板")
                        onClicked: simulator.saveTemplate(portInput.text, unitInput.text)
                    }
                    AppButton {
                        objectName: "btn_modbus_simulator_trial"
                        compact: true
                        enabled: simulator.running
                        text: qsTr("用主站试读")
                        onClicked: root.meterTrialRequested(simulator.port, simulator.unitId)
                    }
                    Rectangle {
                        Layout.preferredWidth: listenerStatus.implicitWidth + 34
                        Layout.preferredHeight: 30
                        radius: 15
                        color: simulator.running ? Theme.successSoft : Theme.surfaceMuted
                        border.color: simulator.running ? Theme.successBorder : Theme.border

                        RowLayout {
                            anchors.centerIn: parent
                            spacing: 7

                            Rectangle {
                                Layout.preferredWidth: 8
                                Layout.preferredHeight: 8
                                radius: 4
                                color: simulator.running ? Theme.success : Theme.mutedText
                            }
                            Label {
                                id: listenerStatus
                                objectName: "lbl_modbus_simulator_listener_status"
                                text: simulator.running
                                      ? qsTr("监听中 · %1 个连接").arg(simulator.connectedClients)
                                      : qsTr("未监听")
                                color: simulator.running ? Theme.success : Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                                font.weight: Font.DemiBold
                            }
                        }
                    }
                    AppButton {
                        objectName: "btn_modbus_simulator_listener"
                        Layout.preferredWidth: Math.max(122, implicitWidth)
                        primary: !simulator.running
                        text: simulator.running ? qsTr("停止监听") : qsTr("启动监听")
                        onClicked: {
                            root.trialBlocked = false
                            if (simulator.running) {
                                simulator.stop()
                                allowWrites.checked = false
                            } else {
                                simulator.start(portInput.text, unitInput.text, allowWrites.checked)
                            }
                        }
                    }
                }
            }
        }

        Label {
            objectName: "lbl_modbus_simulator_feedback"
            visible: text.length > 0
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            elide: Text.ElideRight
            color: root.trialBlocked ? Theme.warning : Theme.secondaryText
            font.pixelSize: Theme.fontSmall
            text: root.trialBlocked
                  ? qsTr("请先断开 TCP 主站现有连接，或退出上一场试读。")
                  : simulator.status
            Accessible.name: text
            ToolTip.visible: truncated && statusHover.hovered
            ToolTip.text: text
            HoverHandler { id: statusHover }
        }

        SplitView {
            id: split
            Layout.fillWidth: true
            Layout.fillHeight: true
            orientation: Qt.Vertical
            handle: Rectangle {
                implicitHeight: 8
                color: SplitHandle.hovered ? Theme.accentSoft : Theme.windowBackground
            }

            Panel {
                SplitView.fillWidth: true
                SplitView.fillHeight: true
                SplitView.minimumHeight: 142
                contentPadding: 10

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 6

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: qsTr("电表点表")
                            color: Theme.primaryText
                            font.pixelSize: Theme.fontSection
                            font.weight: Font.DemiBold
                        }
                        Item { Layout.fillWidth: true }
                        AppSwitch {
                            objectName: "swt_modbus_simulator_periodic"
                            text: qsTr("电压每秒变化")
                            checked: simulator.periodic
                            enabled: simulator.running
                            onToggled: simulator.setPeriodic(checked)
                        }
                        AppButton {
                            text: qsTr("恢复模板")
                            enabled: !simulator.running
                            onClicked: simulator.resetTemplate()
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        text: qsTr("试读电压：主站功能码 03，报文偏移 0，数量 2（Float32 ABCD）")
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                        ToolTip.visible: truncated && readHintHover.hovered
                        ToolTip.text: text
                        HoverHandler { id: readHintHover }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: Theme.tableHeaderHeight
                        color: Theme.surfaceBlue
                        radius: 4

                        RowLayout {
                            anchors.fill: parent
                            spacing: 0
                            TableCell { Layout.fillWidth: true; Layout.preferredWidth: 160; text: qsTr("点位") }
                            TableCell { Layout.preferredWidth: root.bankColumn; text: qsTr("数据区") }
                            TableCell { Layout.preferredWidth: root.addressColumn; text: qsTr("报文偏移") }
                            TableCell { Layout.preferredWidth: root.typeColumn; text: qsTr("类型") }
                            TableCell { Layout.preferredWidth: root.valueColumn; text: qsTr("当前值") }
                            TableCell { Layout.preferredWidth: 95; text: qsTr("操作") }
                        }
                    }

                    ListView {
                        objectName: "lsv_modbus_simulator_points"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: simulator.points
                        ScrollBar.vertical: ScrollBar {}

                        delegate: Rectangle {
                            required property int index
                            required property var modelData
                            width: ListView.view.width
                            height: 38
                            color: index % 2 === 0 ? Theme.surface : Theme.surfaceMuted

                            RowLayout {
                                anchors.fill: parent
                                spacing: 0

                                TableCell { Layout.fillWidth: true; Layout.preferredWidth: 160; text: modelData.name; color: Theme.primaryText }
                                TableCell { Layout.preferredWidth: root.bankColumn; text: modelData.bank }
                                TableCell { Layout.preferredWidth: root.addressColumn; text: modelData.address }
                                TableCell { Layout.preferredWidth: root.typeColumn; text: modelData.format }
                                TableCell {
                                    Layout.preferredWidth: root.valueColumn
                                    text: modelData.unit.length ? modelData.value + " " + modelData.unit : modelData.value
                                    color: Theme.primaryText
                                    font.weight: Font.DemiBold
                                }
                                Item {
                                    Layout.preferredWidth: 95
                                    Layout.fillHeight: true
                                    AppButton {
                                        objectName: "btn_modbus_simulator_edit_" + index
                                        anchors.centerIn: parent
                                        compact: true
                                        text: qsTr("改值")
                                        Accessible.name: qsTr("修改%1").arg(modelData.name)
                                        onClicked: {
                                            editor.pointIndex = index
                                            editor.title = qsTr("修改 %1").arg(modelData.name)
                                            editor.pointInfo = qsTr("%1 · %2 · 偏移 %3")
                                                .arg(modelData.bank).arg(modelData.format).arg(modelData.address)
                                            valueInput.text = modelData.value
                                            editor.invalid = false
                                            editor.open()
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            CommunicationLogPanel {
                objectName: "pnl_modbus_simulator_log"
                SplitView.fillWidth: true
                collapsed: root.height < 685
                expandedMinimumHeight: 190
                expandedHeight: split.height * 0.31
                logController: simulator.logController
            }
        }
    }

    AppDialog {
        id: editor
        objectName: "dlg_modbus_simulator_edit_point"
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(410, parent ? parent.width - 32 : 410)
        modal: true

        property int pointIndex: -1
        property string pointInfo: ""
        property bool invalid: false

        function apply() {
            invalid = !simulator.editPoint(pointIndex, valueInput.text)
            if (!invalid)
                close()
        }

        onOpened: {
            valueInput.forceActiveFocus()
            valueInput.selectAll()
        }

        contentItem: ColumnLayout {
            spacing: 10
            Label {
                Layout.fillWidth: true
                text: editor.pointInfo
                color: Theme.secondaryText
                wrapMode: Text.WordWrap
            }
            AppTextField {
                id: valueInput
                objectName: "le_modbus_simulator_value"
                Layout.fillWidth: true
                Accessible.name: qsTr("模拟值")
                onAccepted: editor.apply()
            }
            Label {
                Layout.fillWidth: true
                visible: editor.invalid
                text: simulator.status
                color: Theme.warning
                wrapMode: Text.WordWrap
            }
            Label {
                Layout.fillWidth: true
                visible: editor.pointIndex === 0 && simulator.periodic && !editor.invalid
                text: qsTr("手动改电压会停止周期变化。")
                color: Theme.secondaryText
                wrapMode: Text.WordWrap
            }
        }

        footer: DialogButtonBox {
            padding: 12
            spacing: 8
            alignment: Qt.AlignRight
            background: Rectangle { color: "transparent" }
            AppButton {
                text: qsTr("取消")
                DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
                onClicked: editor.close()
            }
            AppButton {
                objectName: "btn_modbus_simulator_apply_value"
                text: qsTr("应用")
                primary: true
                DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
                onClicked: editor.apply()
            }
        }
    }
}
