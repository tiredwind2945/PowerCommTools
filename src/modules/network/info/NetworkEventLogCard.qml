import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools
import PowerComm.Controls

Panel {
    id: root
    required property var controller
    property bool expanded: false
    contentPadding: 0

    component TableCell: Label {
        required property real cellWidth
        Layout.minimumWidth: 0
        Layout.preferredWidth: cellWidth
        Layout.maximumWidth: cellWidth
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
        spacing: 0
        NetworkFoldHeader {
            objectName: "btn_network_toggle_events"
            Layout.fillWidth: true
            expanded: root.expanded
            text: qsTr("网络事件日志")
            onClicked: root.expanded = !root.expanded
        }
        Rectangle {
            visible: root.expanded
            Layout.fillWidth: true
            Layout.leftMargin: 12
            Layout.rightMargin: 12
            Layout.preferredHeight: 1
            color: Theme.divider
        }
        RowLayout {
            objectName: "bar_network_event_actions"
            visible: root.expanded
            Layout.fillWidth: true
            Layout.leftMargin: 12
            Layout.rightMargin: 12
            Layout.topMargin: 3
            Layout.bottomMargin: 3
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
            visible: root.expanded
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: 12
            Layout.rightMargin: 12
            Layout.bottomMargin: 10
            Rectangle {
                width: parent.width; height: 30; color: Theme.surfaceBlue
                RowLayout {
                    anchors.fill: parent; spacing: 0
                    TableCell { text: qsTr("时间"); cellWidth: parent.width * .22; font.bold: true }
                    TableCell { text: qsTr("类型"); cellWidth: parent.width * .11; font.bold: true }
                    TableCell { text: qsTr("网卡"); cellWidth: parent.width * .19; font.bold: true }
                    TableCell { text: qsTr("事件描述"); cellWidth: parent.width * .48; font.bold: true }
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
                        TableCell { text: eventRow.time; cellWidth: parent.width * .22 }
                        TableCell {
                            // Retain the exported severity value; translate only its display.
                            text: eventRow.level === "警告" ? qsTr("警告")
                                  : eventRow.level === "信息" ? qsTr("信息") : eventRow.level
                            cellWidth: parent.width * .11
                            color: eventRow.level === "警告" ? Theme.warning : Theme.primaryText
                        }
                        TableCell { text: eventRow.interfaceName; cellWidth: parent.width * .19 }
                        TableCell { text: eventRow.message; cellWidth: parent.width * .48 }
                    }
                }
            }
        }
    }
}
