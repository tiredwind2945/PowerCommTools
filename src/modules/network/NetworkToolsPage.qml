pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools
import PowerComm.Controls

Item {
    id: root

    property alias diagnostics: diagnosticsPage.diagnostics
    property int currentTool: 0

    function selectTool(index) {
        if (currentTool === 0 && index !== 0)
            diagnosticsPage.diagnostics.stop();
        currentTool = index;
    }

    function openProbe(probeType, interfaceId, sourceIp) {
        selectTool(0);
        diagnosticsPage.openProbe(probeType, interfaceId, sourceIp);
    }

    Rectangle {
        id: toolTabs
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 12
        height: 48
        color: "transparent"

        RowLayout {
            anchors.fill: parent
            spacing: 6

            Repeater {
                model: [
                    { label: qsTr("网络检测"), icon: "network" },
                    { label: qsTr("网卡 / IP / 路由"), icon: "computer" },
                    { label: qsTr("ARP"), icon: "layers" }
                ]

                delegate: Button {
                    id: toolTab
                    required property int index
                    required property var modelData

                    objectName: "btn_network_tool_" + index
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    text: modelData.label
                    leftPadding: 42
                    font.pixelSize: Theme.fontBody
                    font.weight: root.currentTool === index ? Font.DemiBold : Font.Medium
                    palette.buttonText: root.currentTool === index ? "white" : Theme.primaryText
                    background: Rectangle {
                        radius: Theme.radiusSmall
                        color: root.currentTool === toolTab.index ? Theme.accent : Theme.surfaceBlue
                        border.color: root.currentTool === toolTab.index ? Theme.accent : Theme.border
                    }
                    ModernIcon {
                        name: toolTab.modelData.icon
                        iconSize: 19
                        iconColor: root.currentTool === toolTab.index ? "white" : Theme.accent
                        anchors.left: parent.left
                        anchors.leftMargin: Math.max(14, (parent.width - toolTab.contentItem.implicitWidth) / 2 - 16)
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    onClicked: root.selectTool(index)
                }
            }
        }
    }

    NetworkDiagnosticsPage {
        id: diagnosticsPage
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: toolTabs.bottom
        anchors.bottom: parent.bottom
        anchors.topMargin: 6
        visible: root.currentTool === 0
    }

    NetworkInfoPage {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: toolTabs.bottom
        anchors.bottom: parent.bottom
        anchors.topMargin: 6
        visible: root.currentTool === 1
        onProbeRequested: (probeType, interfaceId, sourceIp) => root.openProbe(probeType, interfaceId, sourceIp)
    }

    Panel {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: toolTabs.bottom
        anchors.bottom: parent.bottom
        anchors.margins: 12
        visible: root.currentTool === 2

        ColumnLayout {
            anchors.centerIn: parent
            spacing: 10

            ModernIcon {
                Layout.alignment: Qt.AlignHCenter
                name: "layers"
                iconColor: Theme.accent
                iconSize: 42
            }
            Label {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("ARP 工具")
                color: Theme.primaryText
                font.pixelSize: Theme.fontHeading
                font.bold: true
            }
            Label {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("ARP 查询与诊断将在后续版本提供")
                color: Theme.secondaryText
                font.pixelSize: Theme.fontBody
            }
        }
    }
}
