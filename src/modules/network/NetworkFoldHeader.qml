pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

ToolButton {
    id: root
    required property bool expanded
    property string collapseName: text
    implicitHeight: 40
    leftPadding: 12
    rightPadding: 12
    focusPolicy: Qt.StrongFocus
    hoverEnabled: true
    Accessible.name: expanded ? collapseName : text
    Accessible.checkable: true
    Accessible.checked: expanded

    contentItem: RowLayout {
        spacing: 8
        ModernIcon { name: "document"; iconSize: 16; iconColor: Theme.accent }
        Label {
            Layout.fillWidth: true
            text: root.text
            color: Theme.primaryText
            font.pixelSize: 13
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }
        ModernIcon {
            name: root.expanded ? "chevron-up" : "chevron-down"
            iconSize: 16
            iconColor: Theme.secondaryText
        }
    }
    background: Rectangle {
        radius: Theme.radius - 1
        color: root.down ? Theme.accentSoft
               : root.hovered ? Theme.surfaceBlue : "transparent"
        border.color: root.visualFocus ? Theme.accent : "transparent"
        border.width: root.visualFocus ? 2 : 0
    }
}
