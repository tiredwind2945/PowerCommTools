import QtQuick
import QtQuick.Controls
import PowerComm.Controls

Button {
    id: root
    property bool primary: false
    property bool subtle: false
    property bool compact: false
    property bool forcedHover: false
    property string iconName: ""
    property bool modernIcons: false
    property color accentColor: Theme.accent

    implicitHeight: compact ? Theme.controlHeight : Theme.buttonHeight
    leftPadding: iconName.length > 0 ? (compact ? 32 : 36) : (compact ? 12 : 14)
    rightPadding: compact ? 12 : 14
    font.pixelSize: compact ? Theme.fontSmall : Theme.fontBody
    font.weight: Font.DemiBold
    palette.buttonText: primary ? "white" : (subtle ? Theme.secondaryText : Theme.accentDark)

    background: Rectangle {
        radius: Theme.radiusSmall
        color: root.down ? (root.primary ? Theme.accentDark : Theme.accentSoft) : (root.hovered || root.forcedHover) ? (root.primary ? "#2c86ff" : "#f0f6ff") : root.primary ? root.accentColor : root.subtle ? Theme.surfaceMuted : Theme.surface
        border.width: root.visualFocus ? 2 : 1
        border.color: root.visualFocus ? Theme.accentDark : root.primary ? root.accentColor : Theme.border
        opacity: root.enabled ? 1.0 : 0.48
    }

    AppIcon {
        visible: root.iconName.length > 0 && !root.modernIcons
        name: root.iconName
        iconSize: root.compact ? Theme.iconSmall : Theme.iconControl
        iconColor: root.primary ? "white" : root.accentColor
        anchors.left: parent.left
        anchors.leftMargin: root.compact ? 10 : 12
        anchors.verticalCenter: parent.verticalCenter
    }
    ModernIcon {
        visible: root.iconName.length > 0 && root.modernIcons
        name: root.iconName
        iconSize: root.compact ? Theme.iconSmall : Theme.iconControl
        iconColor: root.primary ? Theme.surface : root.accentColor
        opacity: root.enabled ? 1 : 0.45
        anchors.left: parent.left
        anchors.leftMargin: root.compact ? 10 : 12
        anchors.verticalCenter: parent.verticalCenter
    }
}
