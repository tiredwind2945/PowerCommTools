pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.FileAnalysis
import PowerComm.Controls

Item {
    id: root

    required property url source
    property bool compactLayout: false
    readonly property bool ready: canvas.ready

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Label {
                visible: !root.compactLayout
                Layout.fillWidth: true
                text: qsTr("DWG 图纸 · 滚轮缩放，按住左键拖动")
                color: Theme.secondaryText
                elide: Text.ElideRight
            }
            AppTextField {
                id: searchField
                objectName: "le_dwg_point_search"
                Layout.preferredWidth: root.compactLayout ? Math.min(240, root.width * 0.24) : 250
                placeholderText: qsTr("输入点位名称")
                enabled: canvas.ready
                onTextChanged: canvas.setSearchText(text)
                onAccepted: canvas.selectNextMatch(1)
            }
            Label {
                Layout.preferredWidth: 82
                horizontalAlignment: Text.AlignHCenter
                text: searchField.text.trim().length === 0
                      ? qsTr("文字定位")
                      : qsTr("%1 个匹配").arg(canvas.matchCount)
                color: canvas.matchCount > 0 ? Theme.success : Theme.secondaryText
            }
            AppButton {
                objectName: "btn_dwg_match_previous"
                text: qsTr("上一个")
                compact: true
                enabled: canvas.matchCount > 0
                onClicked: canvas.selectNextMatch(-1)
            }
            AppButton {
                objectName: "btn_dwg_match_next"
                text: qsTr("定位")
                iconName: "search"
                compact: true
                primary: true
                enabled: canvas.matchCount > 0
                onClicked: canvas.selectNextMatch(1)
            }
            Label {
                visible: canvas.matchCount > 0
                text: canvas.currentMatch > 0
                      ? qsTr("%1 / %2").arg(canvas.currentMatch).arg(canvas.matchCount)
                      : qsTr("— / %1").arg(canvas.matchCount)
                color: Theme.primaryText
            }
            Item { visible: root.compactLayout; Layout.fillWidth: true }
            AppButton {
                objectName: "btn_dwg_zoom_out"
                text: qsTr("缩小")
                compact: true
                enabled: canvas.ready
                onClicked: canvas.zoomBy(1 / 1.25)
            }
            Label {
                Layout.preferredWidth: 48
                horizontalAlignment: Text.AlignHCenter
                text: canvas.zoomPercent > 9999 ? qsTr("局部") : canvas.zoomPercent + "%"
                color: Theme.primaryText
            }
            AppButton {
                objectName: "btn_dwg_zoom_in"
                text: qsTr("放大")
                compact: true
                enabled: canvas.ready
                onClicked: canvas.zoomBy(1.25)
            }
            AppButton {
                objectName: "btn_dwg_fit"
                text: qsTr("适应窗口")
                compact: true
                enabled: canvas.ready
                onClicked: canvas.fitToWindow()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.radiusSmall
            color: "#111a36"
            border.color: Theme.border
            clip: true

            DwgCanvas {
                id: canvas
                objectName: "canvas_dwg_preview"
                anchors.fill: parent
                anchors.margins: 1
                source: root.source
            }

            BusyIndicator {
                anchors.centerIn: parent
                visible: canvas.loading
                running: visible
                width: 44
                height: 44
            }

            ColumnLayout {
                anchors.centerIn: parent
                width: Math.min(560, parent.width - 48)
                visible: !canvas.loading && canvas.errorMessage.length > 0
                spacing: 8

                ModernIcon {
                    Layout.alignment: Qt.AlignHCenter
                    name: "pulse"
                    iconSize: 30
                    iconColor: Theme.danger
                }
                Label {
                    Layout.fillWidth: true
                    text: canvas.errorMessage
                    color: "#ff8da0"
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter
                }
            }

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: statusLabel.implicitHeight + 16
                color: "#c00b1228"
                visible: canvas.statusMessage.length > 0

                Label {
                    id: statusLabel
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.margins: 12
                    text: canvas.currentMatchText.length > 0
                          ? qsTr("已定位：%1").arg(canvas.currentMatchText)
                          : canvas.statusMessage
                    color: "#dbe7f7"
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }
            }
        }
    }
}
