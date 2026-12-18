import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

ItemDelegate {
    id: option
    property bool selected: false
    property string leadingIcon: ""
    implicitHeight: 40
    hoverEnabled: true
    leftPadding: 10
    rightPadding: 10
    font.pixelSize: Theme.fontBody

    background: Rectangle {
        radius: Theme.radiusSmall
        color: option.hovered || option.down || option.highlighted
               ? Theme.surfaceBlue : "transparent"
    }

    contentItem: RowLayout {
        spacing: 12

        ModernIcon {
            visible: option.leadingIcon.length > 0
            name: option.leadingIcon
            iconSize: 24
            iconColor: option.selected || option.hovered
                       ? Theme.accentDark : Theme.secondaryText
        }
        Text {
            Layout.fillWidth: true
            text: option.text
            color: option.selected ? Theme.accentDark : Theme.primaryText
            font.family: option.font.family
            font.pixelSize: option.font.pixelSize
            font.italic: option.font.italic
            font.weight: option.selected ? Font.DemiBold : Font.Normal
            elide: Text.ElideRight
        }
        ModernIcon {
            name: "check"
            iconSize: 16
            visible: option.selected
            iconColor: Theme.accent
        }
    }
}
