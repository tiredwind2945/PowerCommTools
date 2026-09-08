import QtQuick
import QtQuick.Controls
import PowerCommTools

MenuItem {
    id: control
    implicitHeight: Math.max(34, implicitContentHeight + topPadding + bottomPadding)
    font.pixelSize: Theme.fontBody
    palette.text: enabled ? Theme.primaryText : Theme.mutedText
    palette.highlightedText: enabled ? Theme.accentDark : Theme.mutedText
    palette.buttonText: enabled ? Theme.primaryText : Theme.mutedText
    background: Rectangle {
        radius: 4
        color: control.enabled && (control.highlighted || control.hovered || control.down)
               ? Theme.accentSoft : "transparent"
        border.width: control.visualFocus ? 1 : 0
        border.color: Theme.accent
    }
}
