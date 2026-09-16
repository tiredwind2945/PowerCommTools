import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools
import PowerComm.Controls

Panel {
    id: root
    required property var controller
    contentPadding: 12

    component TableCell: Label {
        required property real cellWidth
        Layout.preferredWidth: cellWidth
        Layout.fillHeight: true
        leftPadding: 8
        rightPadding: 8
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        font.pixelSize: Theme.fontSmall
        color: Theme.primaryText
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 6
        RowLayout {
            Layout.fillWidth: true
            AppIcon { name: "document"; iconColor: Theme.accent; iconSize: 24 }
            Label { text: qsTr("网络事件日志"); color: Theme.primaryText; font.pixelSize: 17; font.bold: true }
            Label {
                Layout.fillWidth: true
                text: qsTr("记录本次页面运行期间发现的网卡和默认路由变化")
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
                elide: Text.ElideRight
            }
            AppButton {
                objectName: "btn_network_event_clear"
                text: qsTr("清空日志")
                iconName: "trash"
                subtle: true
                implicitHeight: 32
                enabled: root.controller.events.count > 0
                Accessible.name: qsTr("清空网络事件日志")
                onClicked: root.controller.events.clear()
            }
        }
        Column {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Rectangle {
                width: parent.width; height: 30; color: Theme.surfaceBlue
                RowLayout {
                    anchors.fill: parent; spacing: 0
                    TableCell { text: qsTr("时间"); cellWidth: 160; font.bold: true }
                    TableCell { text: qsTr("类型"); cellWidth: 70; font.bold: true }
                    TableCell { text: qsTr("网卡"); cellWidth: 200; font.bold: true }
                    TableCell { text: qsTr("事件描述"); cellWidth: Math.max(300, parent.width - 430); font.bold: true }
                }
            }
            ListView {
                id: eventList
                objectName: "tbv_network_events"
                width: parent.width; height: parent.height - 30
                clip: true
                model: root.controller.events
                ScrollBar.vertical: AppScrollBar {}
                onCountChanged: Qt.callLater(positionViewAtEnd)
                delegate: Rectangle {
                    id: eventRow
                    required property int index
                    required property string time
                    required property string level
                    required property string interfaceName
                    required property string message
                    width: eventList.width; height: 30
                    color: index % 2 ? Theme.surfaceMuted : Theme.surface
                    RowLayout {
                        anchors.fill: parent; spacing: 0
                        TableCell { text: eventRow.time; cellWidth: 160 }
                        TableCell { text: eventRow.level; cellWidth: 70; color: eventRow.level === qsTr("警告") ? Theme.warning : Theme.primaryText }
                        TableCell { text: eventRow.interfaceName; cellWidth: 200 }
                        TableCell { text: eventRow.message; cellWidth: Math.max(300, parent.width - 430) }
                    }
                }
            }
        }
    }
}
