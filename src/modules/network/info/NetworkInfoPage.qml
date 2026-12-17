import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import PowerCommTools
import PowerComm.Controls

Item {
    id: root
    readonly property bool compactPage: width < 1200
    signal routeProbeRequested(var route)
    signal probeRequested(string probeType, string interfaceId, string sourceIp)

    NetworkInfoController {
        id: controller
        onProbeRequested: (probeType, interfaceId, sourceIp) =>
                          root.probeRequested(probeType, interfaceId, sourceIp)
    }

    FileDialog {
        id: exportDialog
        title: qsTr("导出网络信息")
        fileMode: FileDialog.SaveFile
        nameFilters: [qsTr("JSON 文件 (*.json)"), qsTr("文本文件 (*.txt)")]
        defaultSuffix: "json"
        onAccepted: controller.exportNetworkInfo(selectedFile)
    }

    Flickable {
        id: page
        anchors { left: parent.left; right: parent.right; top: parent.top; bottom: events.top }
        anchors.bottomMargin: 5
        clip: true
        contentWidth: width
        contentHeight: contentColumn.implicitHeight + (root.compactPage ? 14 : 24)
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: AppScrollBar {}

        ColumnLayout {
            id: contentColumn
            x: 12
            y: root.compactPage ? 7 : 12
            width: page.contentWidth - 24
            spacing: root.compactPage ? 8 : 12

            NetworkOverviewCard {
                Layout.fillWidth: true
                controller: controller
                compact: root.compactPage
                onRouteProbeRequested: route => root.routeProbeRequested(route)
            }
            GridLayout {
                Layout.fillWidth: true
                columns: root.width >= 950 ? 2 : 1
                columnSpacing: 12
                rowSpacing: 12
                NetworkAdapterCard {
                    id: adapterCard
                    Layout.fillWidth: true
                    Layout.preferredHeight: root.compactPage
                                            ? Math.max(178, Math.min(223, visibleRows * 27 + 88))
                                            : Math.max(208, Math.min(245, visibleRows * 36 + 102))
                    compact: root.compactPage
                    Layout.preferredWidth: 720
                    controller: controller
                    onExportRequested: exportDialog.open()
                }
                NetworkAdapterDetailCard {
                    Layout.preferredWidth: 318
                    Layout.fillWidth: root.width < 950
                    Layout.preferredHeight: adapterCard.Layout.preferredHeight
                    controller: controller
                }
            }
            RouteTableCard {
                Layout.fillWidth: true
                Layout.preferredHeight: root.compactPage
                                        ? Math.max(132, Math.min(230, visibleRows * 30 + 86))
                                        : Math.max(142, Math.min(251, visibleRows * 34 + 93))
                compact: root.compactPage
                controller: controller
                onExportRequested: exportDialog.open()
            }
            Label {
                Layout.fillWidth: true
                visible: controller.statusMessage.length > 0
                text: controller.statusMessage
                color: text.indexOf(qsTr("失败")) >= 0 ? Theme.danger : Theme.secondaryText
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.Wrap
            }
        }
    }

    NetworkEventLogCard {
        id: events
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        anchors.bottomMargin: 12
        height: expanded ? Math.min(228, root.height * 0.38) : 40
        controller: controller
    }
}
