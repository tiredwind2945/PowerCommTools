import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools

Rectangle {
    id: root
    required property var navigationModel
    property int currentIndex: 0
    signal navigate(int index)

    color: Qt.platform.os === "windows" ? Qt.rgba(251 / 255, 253 / 255, 1, 0.82) : Theme.navigationBackground
    border.color: Theme.divider

    ColumnLayout {
        anchors.fill: parent
        anchors.topMargin: 10
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        anchors.bottomMargin: 16
        spacing: 5

        Repeater {
            model: root.navigationModel

            delegate: Button {
                id: navButton
                property var entry: modelData
                property int navIndex: index
                Layout.fillWidth: true
                implicitHeight: 42
                leftPadding: 45
                rightPadding: 10
                text: entry.label
                font.pixelSize: 13
                font.weight: root.currentIndex === navIndex ? Font.DemiBold : Font.Medium
                palette.buttonText: root.currentIndex === navIndex ? "white" : Theme.secondaryText
                onClicked: root.navigate(navIndex)

                background: Rectangle {
                    radius: 8
                    color: root.currentIndex === navButton.navIndex ? Theme.accent : navButton.hovered ? Theme.accentSoft : "transparent"
                }

                contentItem: Text {
                    text: navButton.text
                    color: root.currentIndex === navButton.navIndex ? "white" : Theme.secondaryText
                    font: navButton.font
                    verticalAlignment: Text.AlignVCenter
                    horizontalAlignment: Text.AlignLeft
                }

                AppIcon {
                    anchors.left: parent.left
                    anchors.leftMargin: 15
                    anchors.verticalCenter: parent.verticalCenter
                    name: navButton.entry.icon
                    iconSize: 17
                    iconColor: root.currentIndex === navButton.navIndex ? "white" : Theme.accentDark
                }
            }
        }

        Item {
            Layout.fillHeight: true
        }

        Label {
            Layout.leftMargin: 8
            text: "PowerCommTools\nv0.1.0"
            color: Theme.mutedText
            font.pixelSize: 11
            lineHeight: 1.35
        }
    }
}
