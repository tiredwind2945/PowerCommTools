import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

Item {
    id: root
    required property string title
    required property string subtitle
    property string iconName: "document"

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 12

        PageHeader {
            Layout.fillWidth: true
            title: root.title
            subtitle: root.subtitle
            iconName: root.iconName
        }

        Panel {
            Layout.fillWidth: true
            Layout.fillHeight: true
            ColumnLayout {
                anchors.centerIn: parent
                spacing: 12
                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 72
                    Layout.preferredHeight: 72
                    radius: 20
                    color: Theme.accentSoft
                    AppIcon {
                        anchors.centerIn: parent
                        name: root.iconName
                        iconColor: Theme.accent
                        iconSize: 34
                    }
                }
                Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: root.title
                    color: Theme.primaryText
                    font.pixelSize: 20
                    font.weight: Font.Bold
                }
                Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("基础界面入口已预留，后续按开发优先级接入功能。")
                    color: Theme.secondaryText
                    font.pixelSize: 13
                }
            }
        }
    }
}
