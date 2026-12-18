import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services
import PowerComm.Iec103

Item {
    id: root
    objectName: "page_103_station"
    property alias logController: controller.logController
    readonly property bool serialOpen: controller.serialOpen

    function requestClose() {
        controller.stop()
        return true
    }

    Iec103StationController {
        id: controller
        objectName: "controller_103_station"
    }

    component StationCell: Label {
        property bool heading: false
        Layout.fillHeight: true
        leftPadding: 10
        rightPadding: 6
        color: heading ? Theme.primaryText : Theme.secondaryText
        font.pixelSize: Theme.fontSmall
        font.weight: heading ? Font.DemiBold : Font.Normal
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    component PointLine: RowLayout {
        id: line
        required property string pointName
        required property string functionNumber
        required property string informationNumber
        required property string valueText
        property bool heading: false
        property alias actionData: actions.data
        spacing: 0

        StationCell { heading: line.heading; Layout.fillWidth: true; Layout.minimumWidth: 100; text: line.pointName }
        StationCell { heading: line.heading; Layout.preferredWidth: 74; text: line.functionNumber }
        StationCell { heading: line.heading; Layout.preferredWidth: 74; text: line.informationNumber }
        StationCell { heading: line.heading; Layout.preferredWidth: Math.max(120, line.width * 0.20); text: line.valueText }
        Item {
            id: actions
            Layout.preferredWidth: 110
            Layout.fillHeight: true
            StationCell {
                heading: true
                anchors.fill: parent
                visible: line.heading
                text: qsTr("操作")
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 10

        Iec103SerialToolbar {
            serialPorts: controller.serialPorts
            serialOpen: controller.serialOpen
            ready: controller.linked
            statusText: controller.linked ? qsTr("已完成握手")
                : controller.serialOpen ? qsTr("等待主站") : qsTr("未启动")
            connectText: qsTr("启动模拟")
            disconnectText: qsTr("停止模拟")
            portObjectName: "cmb_103_station_port"
            actionObjectName: "btn_103_station_start"
            selectFirstPort: false
            onRefreshRequested: controller.refreshPorts()
            onConnectRequested: (portName, baudRate, parity, stopBits, linkAddress, commonAddress) =>
                controller.start(portName, baudRate, parity, stopBits, linkAddress, commonAddress)
            onDisconnectRequested: controller.stop()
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
                SplitView.minimumHeight: 205
                contentPadding: 10
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.preferredHeight: Theme.buttonHeight
                        Label {
                            text: qsTr("模拟点表")
                            color: Theme.primaryText
                            font.pixelSize: Theme.fontSection
                            font.weight: Font.DemiBold
                        }
                        Item { Layout.fillWidth: true }
                        Label {
                            objectName: "lbl_103_station_pending"
                            color: Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                            text: qsTr("待轮询 SOE：%1").arg(controller.pendingEvents)
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        text: qsTr("仅连接隔离测试串口。修改的是模拟点；变位事件由主站轮询读取。")
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                        ToolTip.text: text
                        ToolTip.visible: truncated && hintHover.hovered
                        HoverHandler { id: hintHover }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: Theme.tableHeaderHeight
                        color: Theme.surfaceBlue
                        radius: 4
                        PointLine {
                            anchors.fill: parent
                            heading: true
                            pointName: qsTr("点位")
                            functionNumber: "FUN"
                            informationNumber: "INF"
                            valueText: qsTr("当前模拟值")
                        }
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 38
                        color: Theme.surface
                        PointLine {
                            anchors.fill: parent
                            pointName: qsTr("断路器位置")
                            functionNumber: "160"
                            informationNumber: "16"
                            valueText: controller.breakerClosed ? qsTr("合") : qsTr("分")
                            actionData: AppButton {
                                objectName: "btn_103_station_toggle"
                                anchors.centerIn: parent
                                compact: true
                                text: controller.breakerClosed ? qsTr("模拟分位") : qsTr("模拟合位")
                                onClicked: controller.editBreaker(!controller.breakerClosed)
                            }
                        }
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 38
                        color: Theme.surfaceMuted
                        PointLine {
                            anchors.fill: parent
                            pointName: qsTr("电流（归一化）")
                            functionNumber: "160"
                            informationNumber: "32"
                            valueText: controller.measuredValue.toFixed(6).replace(/0+$/, "").replace(/\.$/, "")
                            actionData: AppButton {
                                objectName: "btn_103_station_edit_measurement"
                                anchors.centerIn: parent
                                compact: true
                                text: qsTr("改值")
                                onClicked: {
                                    measurementInput.text = String(controller.measuredValue)
                                    measurementEditor.open()
                                }
                            }
                        }
                    }
                    Label {
                        objectName: "lbl_103_station_feedback"
                        visible: text.length > 0
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        text: controller.feedback
                        color: controller.feedbackWarning ? Theme.warning : Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                        ToolTip.text: text
                        ToolTip.visible: truncated && feedbackHover.hovered
                        HoverHandler { id: feedbackHover }
                    }
                    Item { Layout.fillHeight: true }
                }
            }

            CommunicationLogPanel {
                SplitView.fillWidth: true
                collapsed: root.height < 685
                expandedMinimumHeight: 192
                expandedHeight: split.height * 0.32
                logController: controller.logController
                emptyFrameHint: qsTr("模拟装置等待主站查询。FT1.2 是完整帧；「串口字节」是收到的原始字节块。")
            }
        }
    }

    AppDialog {
        id: measurementEditor
        objectName: "dlg_103_station_measurement"
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: parent ? Math.min(410, parent.width - 32) : 410
        modal: true
        title: qsTr("修改模拟遥测值")

        function applyValue() {
            invalid = !controller.editMeasurement(measurementInput.text)
            if (!invalid)
                close()
        }

        property bool invalid: false
        onOpened: {
            invalid = false
            measurementInput.forceActiveFocus()
            measurementInput.selectAll()
        }

        contentItem: ColumnLayout {
            spacing: 8
            Label {
                text: qsTr("FUN 160 / INF 32，归一化值 −1 至 0.999755859375")
                color: Theme.secondaryText
                Layout.fillWidth: true
                wrapMode: Text.Wrap
            }
            AppTextField {
                id: measurementInput
                objectName: "le_103_station_measurement"
                Layout.fillWidth: true
                Accessible.name: qsTr("归一化值")
                onAccepted: measurementEditor.applyValue()
            }
            Label {
                Layout.fillWidth: true
                visible: measurementEditor.invalid
                text: controller.feedback
                color: Theme.warning
                wrapMode: Text.Wrap
            }
        }
        footer: DialogButtonBox {
            alignment: Qt.AlignRight
            padding: 12
            spacing: 8
            AppButton { text: qsTr("取消"); onClicked: measurementEditor.close() }
            AppButton {
                objectName: "btn_103_station_apply_measurement"
                text: qsTr("应用")
                primary: true
                onClicked: measurementEditor.applyValue()
            }
        }
    }
}
