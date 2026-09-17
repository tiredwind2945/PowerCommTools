import QtQuick
import QtQuick.Controls
import PowerComm.Controls

Switch {
    id: control
    implicitHeight: Math.max(32, contentItem.implicitHeight + topPadding + bottomPadding)
    spacing: 8
    padding: 4
    font.pixelSize: Theme.fontBody
    palette.windowText: enabled ? Theme.primaryText : Theme.mutedText
    indicator: Rectangle {
        implicitWidth: 38
        implicitHeight: 22
        x: control.mirrored ? control.width - width - control.rightPadding : control.leftPadding
        y: (control.height - height) / 2
        radius: 11
        opacity: control.enabled ? 1 : 0.45
        color: control.checked ? (control.down ? Theme.accentDark : Theme.accent) : Theme.controlBorder
        border.color: control.hovered ? Theme.accent : color
        Rectangle {
            anchors.fill: parent
            anchors.margins: -3
            radius: 14
            color: "transparent"
            border.color: Theme.accent
            visible: control.visualFocus
        }
        Rectangle {
            x: 3 + control.visualPosition * (parent.width - width - 6)
            y: 3
            width: 16
            height: 16
            radius: 8
            color: Theme.surface
        }
    }
}
