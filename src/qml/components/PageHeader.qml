import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

Item {
    id: root
    required property string title
    property string subtitle: ""
    property string iconName: "document"
    property bool highlighted: false
    property string badgeText: ""
    default property alias actions: actionRow.data

    implicitHeight: highlighted ? 76 : 60

    Rectangle {
        anchors.fill: parent
        visible: root.highlighted
        radius: Theme.radiusLarge
        border.color: Theme.border
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: Theme.surfaceBlue }
            GradientStop { position: 0.58; color: Theme.surface }
            GradientStop { position: 1; color: Theme.surface }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: root.highlighted ? 12 : 0
        spacing: root.highlighted ? 14 : 12

        Rectangle {
            Layout.preferredWidth: root.highlighted ? 50 : 42
            Layout.preferredHeight: root.highlighted ? 50 : 42
            radius: root.highlighted ? 13 : 11
            color: root.highlighted ? Theme.surface : Theme.surfaceBlue
            border.color: Theme.chipBorder

            AppIcon {
                anchors.centerIn: parent
                name: root.iconName
                iconColor: Theme.accent
                iconSize: root.highlighted ? 28 : Theme.iconPage
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 3

            RowLayout {
                Layout.fillWidth: true
                spacing: 9

                Label {
                    text: root.title
                    color: Theme.primaryText
                    font.pixelSize: root.highlighted ? 24 : 22
                    font.weight: Font.Bold
                }

                Rectangle {
                    visible: root.badgeText.length > 0
                    Layout.preferredWidth: headerBadge.implicitWidth + 16
                    Layout.preferredHeight: 22
                    radius: 11
                    color: Theme.accentSoft
                    border.color: Theme.chipBorder

                    Label {
                        id: headerBadge
                        anchors.centerIn: parent
                        text: root.badgeText
                        color: Theme.accentDark
                        font.pixelSize: Theme.fontSmall
                        font.weight: Font.DemiBold
                    }
                }

                Item { Layout.fillWidth: true }
            }

            Label {
                visible: root.subtitle.length > 0
                Layout.fillWidth: true
                text: root.subtitle
                color: Theme.mutedText
                font.pixelSize: root.highlighted ? 13 : 14
                elide: Text.ElideRight
            }
        }

        RowLayout {
            id: actionRow
            spacing: 8
            Layout.alignment: Qt.AlignVCenter
        }
    }
}
