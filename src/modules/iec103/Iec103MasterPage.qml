import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services
import PowerComm.Iec103

Item {
    id: root
    objectName: "page_103_master"
    property alias logController: controller.logController
    readonly property bool serialOpen: controller.serialOpen
    property int viewIndex: 0
    readonly property string linkLabel: controller.linkReady ? qsTr("链路就绪")
        : controller.serialOpen ? qsTr("链路未就绪") : qsTr("未连接")

    function requestClose() {
        if (controller.serialOpen)
            controller.disconnectSerial()
        return true
    }

    Iec103MasterController {
        id: controller
        objectName: "controller_103_master"
    }

    component ReadingRow: RowLayout {
        id: row
        required property var cells
        property bool header: false
        property bool showAction: false
        property string reference: ""
        readonly property real actionWidth: showAction ? 74 : 0
        readonly property var columnFractions: [0.20, 0.06, 0.06, 0.09, 0.06, 0.09, 0.10, 0.10, 0.12]
        spacing: 0
        Repeater {
            model: cells
            Label {
                required property int index
                required property var modelData
                Layout.preferredWidth: index < 9 ? (row.width - row.actionWidth) * row.columnFractions[index] : 1
                Layout.minimumWidth: 0
                Layout.fillWidth: index === 9
                Layout.fillHeight: true
                leftPadding: 10
                rightPadding: 4
                text: String(modelData ?? "")
                color: row.header || index === 0 ? Theme.primaryText : Theme.secondaryText
                font.pixelSize: Theme.fontSmall
                font.weight: row.header ? Font.DemiBold : Font.Normal
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                ToolTip.visible: truncated && cellHover.hovered
                ToolTip.text: text
                HoverHandler { id: cellHover }
            }
        }
        Item {
            visible: row.showAction
            Layout.preferredWidth: row.actionWidth
            Layout.fillHeight: true
            Label {
                visible: row.header
                anchors.centerIn: parent
                text: qsTr("报文")
                color: Theme.primaryText
                font.pixelSize: Theme.fontSmall
                font.weight: Font.DemiBold
            }
            AppButton {
                visible: !row.header
                enabled: row.reference.length > 0
                objectName: row.header ? "" : "btn_103_event_frame"
                anchors.centerIn: parent
                text: qsTr("查看")
                compact: true
                onClicked: {
                    if (controller.showEventFrame(row.reference)) {
                        protocolLog.collapsed = false
                        protocolLog.showDetails(1)
                    }
                }
            }
        }
    }

    Iec103DiagnosticsDialog {
        id: diagnosticsDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        snapshot: visible ? controller.diagnostics : ({})
        serialOpen: controller.serialOpen
    }

    FileDialog {
        id: mappingPicker
        title: qsTr("导入 IEC 103 点表")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("CSV 点表 (*.csv)")]
        onAccepted: controller.loadMapping(selectedFile)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 10

        Iec103SerialToolbar {
            serialPorts: controller.serialPorts
            serialOpen: controller.serialOpen
            ready: controller.linkReady
            statusText: root.linkLabel
            connectText: qsTr("连接串口")
            disconnectText: qsTr("断开串口")
            portObjectName: "cmb_103_port"
            actionObjectName: "btn_103_connect"
            onRefreshRequested: controller.refreshPorts()
            onConnectRequested: (portName, baudRate, parity, stopBits, linkAddress, commonAddress) =>
                controller.connectSerial(portName, baudRate, parity, stopBits, linkAddress, commonAddress)
            onDisconnectRequested: controller.disconnectSerial()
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
                SplitView.minimumHeight: 155
                contentPadding: 10
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        SectionTabs {
                            objectName: "tab_103_readings"
                            Layout.preferredWidth: implicitWidth
                            titles: [qsTr("遥信"), qsTr("遥测"), qsTr("SOE")]
                            currentIndex: root.viewIndex
                            onTabActivated: index => root.viewIndex = index
                        }
                        Label {
                            objectName: "lbl_103_feedback"
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                            text: controller.feedback
                            color: controller.feedbackWarning ? Theme.warning : Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                            ToolTip.visible: truncated && feedbackHover.hovered
                            ToolTip.text: text
                            HoverHandler { id: feedbackHover }
                        }
                        AppButton {
                            objectName: "btn_103_import_mapping"
                            iconName: "folder"
                            compact: true
                            enabled: !controller.mappingLoading
                            text: controller.mappingLoading ? qsTr("导入中…") : qsTr("导入点表")
                            onClicked: mappingPicker.open()
                        }
                        AppButton {
                            visible: controller.mappingCount > 0
                            compact: true
                            enabled: !controller.mappingLoading
                            text: qsTr("卸载点表")
                            onClicked: controller.clearMapping()
                        }
                        AppButton {
                            objectName: "btn_103_link_diagnostics"
                            compact: true
                            text: qsTr("通信诊断")
                            onClicked: diagnosticsDialog.open()
                        }
                        AppButton {
                            objectName: "btn_103_interrogate"
                            Layout.preferredWidth: Math.max(110, implicitWidth)
                            text: controller.scanning ? qsTr("总召进行中…") : qsTr("总召")
                            primary: true
                            enabled: controller.linkReady && !controller.scanning
                            onClicked: controller.interrogate()
                        }
                    }

                    Label {
                        visible: controller.mappingCount > 0
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        text: qsTr("点表：%1 · %2 点").arg(controller.mappingName).arg(controller.mappingCount)
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                        ToolTip.visible: truncated && mappingHover.hovered
                        ToolTip.text: text
                        HoverHandler { id: mappingHover }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: Theme.tableHeaderHeight
                        color: Theme.surfaceBlue
                        radius: 4
                        ReadingRow {
                            anchors.fill: parent
                            header: true
                            showAction: root.viewIndex === 2
                            cells: [qsTr("点名"), "FUN", "INF", root.viewIndex === 1 ? qsTr("组内序号") : "TI",
                                    "COT", qsTr("原始值"), qsTr("工程值"), qsTr("品质"),
                                    qsTr("装置时标"), qsTr("接收时间")]
                        }
                    }

                    ListView {
                        id: readings
                        objectName: "lsv_103_readings"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: [controller.indications, controller.measurements, controller.events][root.viewIndex]
                        ScrollBar.vertical: ScrollBar {}
                        delegate: Rectangle {
                            required property int index
                            required property int fun
                            required property int inf
                            required property int typeId
                            required property int cause
                            required property int measurementIndex
                            required property string valueText
                            required property string qualityText
                            required property string deviceTimeText
                            required property string receivedTimeText
                            required property string pointName
                            required property string engineeringValue
                            required property string frameReference
                            width: ListView.view.width
                            height: 34
                            color: index % 2 === 0 ? Theme.surface : Theme.surfaceMuted
                            ReadingRow {
                                anchors.fill: parent
                                showAction: root.viewIndex === 2
                                reference: frameReference
                                cells: [pointName || "—", fun, inf,
                                        root.viewIndex === 1 ? measurementIndex + 1 : typeId,
                                        cause, valueText, engineeringValue || "—", qualityText || "—",
                                        deviceTimeText || "—", receivedTimeText]
                            }
                        }
                        Label {
                            anchors.centerIn: parent
                            visible: readings.count === 0
                            text: controller.serialOpen ? qsTr("当前页暂无数据") : qsTr("连接串口后查看装置数据")
                            color: Theme.secondaryText
                        }
                    }
                }
            }

            CommunicationLogPanel {
                id: protocolLog
                SplitView.fillWidth: true
                collapsed: root.height < 685
                expandedMinimumHeight: 192
                expandedHeight: split.height * 0.32
                logController: controller.logController
                emptyFrameHint: qsTr("FT1.2 显示校验通过的完整帧；「串口字节」保留实际收到的原始字节块。")
            }
        }
    }
}
