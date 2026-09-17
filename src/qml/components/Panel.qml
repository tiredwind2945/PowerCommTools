import QtQuick
import PowerComm.Controls

Rectangle {
    id: root
    default property alias content: contentItem.data
    property int contentPadding: 16

    color: Theme.surface
    radius: Theme.radius
    border.color: Theme.border
    border.width: 1

    Rectangle {
        z: -1
        anchors.fill: parent
        anchors.topMargin: 3
        anchors.leftMargin: 1
        anchors.rightMargin: -1
        anchors.bottomMargin: -3
        radius: parent.radius
        color: Theme.accentDark
        opacity: 0.045
    }

    Item {
        id: contentItem
        anchors.fill: parent
        anchors.margins: root.contentPadding
    }
}
