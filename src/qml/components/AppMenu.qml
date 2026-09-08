import QtQuick
import QtQuick.Controls
import PowerCommTools

Menu {
    padding: 5
    font.pixelSize: Theme.fontBody
    palette.text: Theme.primaryText
    palette.highlight: Theme.accentSoft
    palette.highlightedText: Theme.accentDark
    background: Rectangle {
        implicitWidth: 220
        radius: Theme.radiusSmall
        color: Theme.surface
        border.color: Theme.border
    }
    delegate: AppMenuItem {}
}
