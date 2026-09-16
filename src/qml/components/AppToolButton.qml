import QtQuick
import QtQuick.Controls
import PowerComm.Controls

ToolButton {
    id: control
    implicitWidth: Math.max(30, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(30, implicitContentHeight + topPadding + bottomPadding)
    padding: 5
    font.pixelSize: Theme.fontBody
    palette.buttonText: enabled ? Theme.accentDark : Theme.mutedText
    background: Rectangle {
        radius: Theme.radiusSmall
        color: control.down || control.checked ? Theme.accentSoft
               : control.hovered ? Theme.surfaceBlue : "transparent"
        border.width: control.visualFocus ? 2 : 0
        border.color: Theme.accent
    }
}
