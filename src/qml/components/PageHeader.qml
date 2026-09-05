import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools

Item {
    id: root
    required property string title
    property string subtitle: ""
    property string iconName: "document"
    default property alias actions: actionRow.data

    implicitHeight: 60

    RowLayout {
        anchors.fill: parent
        spacing: 12

        Rectangle {
            Layout.preferredWidth: 42
            Layout.preferredHeight: 42
            radius: 11
            color: Theme.surfaceBlue
            border.color: "#c9e2ff"

            AppIcon {
                anchors.centerIn: parent
                name: root.iconName
                iconColor: Theme.accent
                iconSize: 24
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Label {
                text: root.title
                color: Theme.primaryText
                font.pixelSize: 22
                font.weight: Font.Bold
            }
            Label {
                visible: root.subtitle.length > 0
                text: root.subtitle
                color: Theme.mutedText
                font.pixelSize: 12
            }
        }

        RowLayout {
            id: actionRow
            spacing: 8
        }
    }
}
