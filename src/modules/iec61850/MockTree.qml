import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools

Item {
    id: root
    required property var rows
    property string searchPlaceholder: qsTr("搜索节点…")
    property int selectedIndex: 5

    ColumnLayout {
        anchors.fill: parent
        spacing: 7

        AppTextField {
            Layout.fillWidth: true
            implicitHeight: 30
            placeholderText: root.searchPlaceholder
            font.pixelSize: 11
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
                width: treeView.width
                height: 26
                radius: 4
                color: index === root.selectedIndex ? Theme.accentSoft : mouseArea.containsMouse ? "#f6faff" : "transparent"

                Row {
                    anchors.fill: parent
                    anchors.leftMargin: modelData[0] * 15 + 4
                    spacing: 5

                    AppIcon {
                        width: 12
                        height: parent.height
                        name: modelData[2] ? "chevron" : "arrow"
                        rotation: modelData[2] ? 90 : 0
                        iconSize: 10
                        iconColor: Theme.mutedText
                    }
                    AppIcon {
                        width: 14
                        height: parent.height
                        name: modelData[3] || "document"
                        iconSize: 12
                        iconColor: index === root.selectedIndex ? Theme.accent : "#2c7ad6"
                    }
                    Label {
                        height: parent.height
                        text: modelData[1]
                        verticalAlignment: Text.AlignVCenter
                        color: index === root.selectedIndex ? Theme.accentDark : Theme.secondaryText
                        font.pixelSize: 10
                    }
                }

                MouseArea {
                    id: mouseArea
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: root.selectedIndex = index
                }
            }
        }
    }
}
