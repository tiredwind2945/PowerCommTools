import QtQuick
import QtQuick.Controls
import PowerComm.Controls

TabBar {
    id: root
    required property var titles

    spacing: 2
    background: Rectangle {
        color: "transparent"
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: Theme.border
        }
    }

    Repeater {
        model: root.titles
        TabButton {
            property int tabIndex: index
            text: modelData
            implicitHeight: 42
            implicitWidth: Math.max(104, contentItem.implicitWidth + 34)
            font.pixelSize: 14
            font.weight: root.currentIndex === tabIndex ? Font.DemiBold : Font.Medium
            palette.buttonText: root.currentIndex === tabIndex ? Theme.accent : Theme.secondaryText
            contentItem: Text {
                text: parent.text
                color: root.currentIndex === parent.tabIndex ? Theme.accent : Theme.secondaryText
                font: parent.font
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
            }
            background: Rectangle {
                color: root.currentIndex === tabIndex ? Theme.surface : Theme.surfaceMuted
                radius: 7
                border.color: Theme.border
                Rectangle {
                    visible: root.currentIndex === tabIndex
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    height: 2
                    color: Theme.accent
                }
            }
        }
    }
}
