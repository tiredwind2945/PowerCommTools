import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Modbus

Item {
    id: root
    property string currentTool: "modbus-tcp"
    property bool showModeTabs: false
    property alias tcpLogController: tcpPage.logController
    property alias rtuLogController: rtuPage.logController
    property alias simulatorLogController: simulatorPage.logController
    signal toolRequested(string toolKey)

    readonly property var toolKeys: ["modbus-tcp", "modbus-rtu", "modbus-tcp-simulator"]

    readonly property bool currentPollingStopped:
        currentTool === "modbus-tcp" ? tcpPage.pollingStoppedOnLeave
        : currentTool === "modbus-rtu" ? rtuPage.pollingStoppedOnLeave : false

    function toolIndex(key) {
        const index = toolKeys.indexOf(key)
        return index >= 0 ? index : 0
    }

    function requestClose() {
        simulatorPage.stopSimulator()
        return true
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        RowLayout {
            visible: root.showModeTabs
            Layout.fillWidth: true
            Layout.leftMargin: 14
            Layout.rightMargin: 14
            Layout.topMargin: 8
            Layout.preferredHeight: 38
            spacing: 10

            SectionTabs {
                objectName: "tab_modbus_modes"
                Layout.preferredWidth: implicitWidth
                titles: [qsTr("TCP 主站"), qsTr("RTU 主站"), qsTr("TCP 设备模拟")]
                tabStatuses: [
                    tcpPage.connected ? qsTr("已连接") : "",
                    rtuPage.connected ? qsTr("已连接") : "",
                    simulatorPage.running ? qsTr("监听中") : ""
                ]
                currentIndex: root.toolIndex(root.currentTool)
                onTabActivated: index => root.toolRequested(root.toolKeys[index])
            }

            Label {
                objectName: "lbl_modbus_polling_stopped"
                visible: root.currentPollingStopped
                Layout.fillWidth: true
                elide: Text.ElideRight
                text: qsTr("切换页签时已停止自动轮询")
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
                ToolTip.visible: truncated && pollingNoticeHover.hovered
                ToolTip.text: text
                HoverHandler { id: pollingNoticeHover }
            }

            Item { visible: !root.currentPollingStopped; Layout.fillWidth: true }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: root.toolIndex(root.currentTool)

            ModbusTcpPage { id: tcpPage }
            ModbusRtuPage { id: rtuPage }
            ModbusTcpSimulatorPage {
                id: simulatorPage
                onMeterTrialRequested: (port, unitId) => {
                    if (tcpPage.prepareMeterTrial(port, unitId)) {
                        simulatorPage.trialBlocked = false
                        root.toolRequested("modbus-tcp")
                    } else {
                        simulatorPage.trialBlocked = true
                    }
                }
            }
        }
    }
}
