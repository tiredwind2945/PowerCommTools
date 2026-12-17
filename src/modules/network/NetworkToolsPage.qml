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
        if (index !== 0 && index !== 1)
            return;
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
        anchors.top: parent.top
        anchors.margins: 12
        width: tabsRow.implicitWidth + 8
        height: 42
        radius: Theme.radius
        color: Theme.surfaceMuted
        border.color: Theme.border

        RowLayout {
            id: tabsRow
            anchors.fill: parent
            anchors.margins: 4
            spacing: 4

            Repeater {
                model: [
                    { label: qsTr("网络检测"), icon: "network" },
                    { label: qsTr("网卡 / IP / 路由"), icon: "computer" }
                ]

                delegate: Button {
                    id: toolTab
                    required property int index
                    required property var modelData

                    objectName: "btn_network_tool_" + index
                    Layout.preferredWidth: Math.max(122, implicitWidth)
                    Layout.fillHeight: true
                    text: modelData.label
                    leftPadding: 10
                    rightPadding: 12
                    hoverEnabled: true
                    readonly property bool selected: root.currentTool === index
                    font.pixelSize: Theme.fontBody
                    font.weight: selected ? Font.DemiBold : Font.Medium
                    background: Rectangle {
                        radius: Theme.radiusSmall
                        color: toolTab.selected ? Theme.surface
                                                : toolTab.hovered ? Theme.surfaceBlue : "transparent"
                        border.color: toolTab.visualFocus ? Theme.accent
                                      : toolTab.selected ? Theme.chipBorder : "transparent"
                    }
                    contentItem: RowLayout {
                        spacing: 7
                        ModernIcon {
                            name: toolTab.modelData.icon
                            iconSize: 17
                            iconColor: toolTab.selected ? Theme.accent : Theme.secondaryText
                        }
                        Label {
                            text: toolTab.text
                            font: toolTab.font
                            color: toolTab.selected ? Theme.accentDark : Theme.secondaryText
                            verticalAlignment: Text.AlignVCenter
                            Layout.fillHeight: true
                        }
                    }
                    ToolTip.visible: hovered && index === 1 && diagnosticsPage.diagnostics.state === "Running"
                    ToolTip.text: qsTr("切换页面会停止当前检测")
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
        onRouteProbeRequested: route => {
            root.selectTool(0);
            diagnosticsPage.useRouteTarget(route);
        }
    }

}
