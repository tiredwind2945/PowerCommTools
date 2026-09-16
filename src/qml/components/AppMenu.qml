import QtQuick
import QtQuick.Controls
import PowerComm.Controls

Menu {
    padding: 6
    font.pixelSize: Theme.fontBody
    palette.text: Theme.primaryText
    palette.highlight: Theme.accentSoft
    palette.highlightedText: Theme.accentDark
    background: Rectangle {
        implicitWidth: 224
        radius: Theme.radius
        color: Theme.surface
        border.color: Theme.border
    }
    delegate: AppMenuItem {}
}
