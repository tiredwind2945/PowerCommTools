import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import PowerCommTools
import PowerComm.Controls

Item {
    id: root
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
        anchors.fill: parent
        clip: true
        contentWidth: Math.max(width, 1160)
        contentHeight: contentColumn.implicitHeight + 24
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: AppScrollBar {}
        ScrollBar.horizontal: AppScrollBar {}

        ColumnLayout {
            id: contentColumn
            x: 12
            y: 12
            width: page.contentWidth - 24
            spacing: 12

            RowLayout {
                Layout.fillWidth: true
                Layout.preferredHeight: 285
                spacing: 12
                NetworkAdapterCard {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 820
                    controller: controller
                    onExportRequested: exportDialog.open()
                }
                NetworkAdapterDetailCard {
                    Layout.preferredWidth: 330
                    Layout.fillHeight: true
                    controller: controller
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Layout.preferredHeight: 335
                spacing: 12
                RouteTableCard {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: 760
                    controller: controller
                    onExportRequested: exportDialog.open()
                }
                NetworkOverviewCard {
                    Layout.preferredWidth: 390
                    Layout.fillHeight: true
                    controller: controller
                }
            }
            Label {
                Layout.fillWidth: true
                visible: controller.statusMessage.length > 0
                text: controller.statusMessage
                color: text.indexOf(qsTr("失败")) >= 0 ? Theme.danger : Theme.secondaryText
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.Wrap
            }
            NetworkEventLogCard {
                Layout.fillWidth: true
                Layout.preferredHeight: 125
                controller: controller
            }
        }
    }
}
