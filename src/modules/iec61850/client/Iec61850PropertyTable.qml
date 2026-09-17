import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services
import PowerComm.IEC61850

Item {
    id: root
    required property var rows
    property string firstHeader: qsTr("属性名")
    property string secondHeader: qsTr("值")

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 30
            color: Theme.surfaceBlue
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                Label {
                    Layout.preferredWidth: 112
                    text: root.firstHeader
                    color: Theme.secondaryText
                    font.pixelSize: 10
                    font.weight: Font.DemiBold
                }
                Label {
                    Layout.fillWidth: true
                    text: root.secondHeader
                    color: Theme.secondaryText
                    font.pixelSize: 10
                    font.weight: Font.DemiBold
                }
            }
        }

        Repeater {
            model: root.rows
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 28
                color: index % 2 ? Theme.tableZebra : Theme.surface
                border.color: Theme.divider
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    Label {
                        Layout.preferredWidth: 112
                        text: modelData[0]
                        color: Theme.secondaryText
                        font.pixelSize: 10
                        elide: Text.ElideRight
                    }
                    Label {
                        Layout.fillWidth: true
                        text: modelData[1]
                        color: Theme.secondaryText
                        font.pixelSize: 10
                        elide: Text.ElideRight
                    }
                }
            }
        }
        Item {
            Layout.fillHeight: true
        }
    }
}
