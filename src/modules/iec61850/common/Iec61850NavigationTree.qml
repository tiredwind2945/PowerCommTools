import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.IEC61850

Item {
    id: root
    required property var rows
    property string searchPlaceholder: qsTr("搜索节点…")
    property int selectedIndex: 5
    property int searchFontPixelSize: 11
    property int rowFontPixelSize: 12
    property int rowHeight: 30
    signal rowActivated(int rowIndex, var rowData)

    ColumnLayout {
        anchors.fill: parent
        spacing: 7

        AppTextField {
            Layout.fillWidth: true
            implicitHeight: 30
            placeholderText: root.searchPlaceholder
            font.pixelSize: root.searchFontPixelSize
            leftPadding: 28
            background: Rectangle {
                radius: 5
                color: Theme.surface
                border.color: parent.activeFocus ? Theme.accent : Theme.border
            }
            AppIcon {
                anchors.left: parent.left
                anchors.leftMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                name: "search"
                iconSize: 13
                iconColor: Theme.mutedText
            }
        }

        ListView {
            id: treeView
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: root.rows
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: AppScrollBar {
                policy: ScrollBar.AsNeeded
            }

            delegate: Rectangle {
                id: treeRow
                required property int index
                required property var modelData
                readonly property int rowDepth: modelData && modelData.depth !== undefined
                    ? Number(modelData.depth) : 0
                readonly property string rowLabel: modelData && modelData.label !== undefined
                    ? String(modelData.label) : ""
                readonly property bool rowExpanded: modelData && modelData.expanded !== undefined
                    ? Boolean(modelData.expanded) : false
                readonly property string rowIcon: modelData && modelData.icon !== undefined
                    ? String(modelData.icon) : "document"
                width: treeView.width
                height: root.rowHeight
                radius: 4
                color: index === root.selectedIndex ? Theme.accentSoft : mouseArea.containsMouse ? Theme.surfaceMuted : "transparent"

                Row {
                    anchors.fill: parent
                    anchors.leftMargin: treeRow.rowDepth * 15 + 4
                    spacing: 5

                    AppIcon {
                        width: 12
                        height: parent.height
                        visible: treeRow.rowExpanded
                        name: "chevron"
                        rotation: 90
                        iconSize: 10
                        iconColor: Theme.mutedText
                    }
                    AppIcon {
                        width: 14
                        height: parent.height
                        name: treeRow.rowIcon
                        iconSize: 12
                        iconColor: index === root.selectedIndex ? Theme.accent : Theme.accentDark
                    }
                    Label {
                        height: parent.height
                        text: treeRow.rowLabel
                        verticalAlignment: Text.AlignVCenter
                        color: index === root.selectedIndex ? Theme.accentDark : Theme.secondaryText
                        font.pixelSize: root.rowFontPixelSize
                    }
                }

                MouseArea {
                    id: mouseArea
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        root.selectedIndex = index
                        root.rowActivated(treeRow.index, treeRow.modelData)
                    }
                }
            }
        }
    }
}
