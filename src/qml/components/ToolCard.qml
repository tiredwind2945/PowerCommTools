import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

Rectangle {
    id: root
    required property string title
    required property string subtitle
    required property string iconName
    property color cardAccent: Theme.accent
    property color iconBackground: Theme.accentSoft
    signal activated

    implicitHeight: 94
    radius: Theme.radius
    color: mouseArea.containsMouse ? "#f9fcff" : Theme.surface
    border.color: mouseArea.containsMouse ? "#b9d9ff" : Theme.border

    RowLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 12

        Rectangle {
            Layout.preferredWidth: 52
            Layout.preferredHeight: 52
            radius: 13
            color: root.iconBackground

            AppIcon {
                anchors.centerIn: parent
                name: root.iconName
                iconColor: root.cardAccent
                iconSize: 27
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Label {
                Layout.fillWidth: true
                elide: Text.ElideRight
                text: root.title
                color: "#243247"
                font.pixelSize: 15
                font.weight: Font.Bold
            }
            Label {
                Layout.fillWidth: true
                text: root.subtitle
                color: "#596579"
                font.pixelSize: 13
                wrapMode: Text.WordWrap
                maximumLineCount: 2
                elide: Text.ElideRight
            }
        }

        Rectangle {
            Layout.preferredWidth: 28
            Layout.preferredHeight: 28
            radius: 14
            color: Theme.surfaceBlue

            AppIcon {
                anchors.centerIn: parent
                name: "chevron"
                iconColor: Theme.accent
                iconSize: 14
            }
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.activated()
    }
}
