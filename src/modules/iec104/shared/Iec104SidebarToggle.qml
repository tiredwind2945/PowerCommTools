import QtQuick
import QtQuick.Controls
import PowerComm.Controls

AppToolButton {
    id: root

    required property bool collapsed
    required property string description

    implicitWidth: 32
    implicitHeight: 28
    hoverEnabled: true
    Accessible.name: description
    ToolTip.visible: hovered
    ToolTip.delay: 400
    ToolTip.text: description

    contentItem: Item {
        ModernIcon {
            anchors.centerIn: parent
            name: "chevron"
            iconSize: 18
            iconColor: Theme.secondaryText
            rotation: root.collapsed ? 0 : 180
            opacity: root.enabled ? 1 : 0.45
        }
    }
}
