import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools
import PowerComm.Controls

Panel {
    id: root
    required property var controller
    signal exportRequested()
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
        ToolTip.visible: cellHover.hovered && truncated
        ToolTip.text: text
        HoverHandler { id: cellHover }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            AppIcon { name: "computer"; iconColor: Theme.accent; iconSize: 24 }
            Label {
                text: qsTr("网卡列表")
                color: Theme.primaryText
                font.pixelSize: 17
                font.bold: true
            }
            Label {
                text: root.controller.refreshing ? qsTr("正在刷新…") : ""
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
            }
            Item { Layout.fillWidth: true }
            AppButton {
                objectName: "btn_network_adapter_refresh"
                text: qsTr("刷新")
                iconName: "refresh"
                enabled: !root.controller.refreshing
                onClicked: root.controller.refresh()
            }
            AppButton {
                text: qsTr("导出")
                iconName: "upload"
                onClicked: root.exportRequested()
            }
        }

        Flickable {
            id: tableViewport
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: 1050
            contentHeight: height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.horizontal: AppScrollBar {}

            Column {
                width: tableViewport.contentWidth
                height: tableViewport.height

                Rectangle {
                    width: parent.width
                    height: 34
                    color: Theme.surfaceBlue
                    RowLayout {
                        anchors.fill: parent
                        spacing: 0
                        TableCell { text: qsTr("序号"); cellWidth: 50; font.bold: true }
                        TableCell { text: qsTr("网卡名称"); cellWidth: 190; font.bold: true }
                        TableCell { text: qsTr("状态"); cellWidth: 120; font.bold: true }
                        TableCell { text: qsTr("IPv4 地址"); cellWidth: 125; font.bold: true }
                        TableCell { text: qsTr("子网掩码"); cellWidth: 125; font.bold: true }
                        TableCell { text: qsTr("网关"); cellWidth: 125; font.bold: true }
                        TableCell { text: qsTr("MAC 地址"); cellWidth: 150; font.bold: true }
                        TableCell { text: qsTr("DNS"); cellWidth: 110; font.bold: true }
                        TableCell { text: qsTr("速率"); cellWidth: 55; font.bold: true }
                    }
                }

                ListView {
                    id: adapterList
                    objectName: "tbv_network_adapters"
                    width: parent.width
                    height: parent.height - 34
                    clip: true
                    model: root.controller.adapters
                    ScrollBar.vertical: AppScrollBar {}
                    delegate: Rectangle {
                        id: adapterRow
                        required property int index
                        required property string adapterId
                        required property string name
                        required property string stateText
                        required property bool connected
                        required property bool adapterEnabled
                        required property string ipv4Address
                        required property string subnetMask
                        required property string gateway
                        required property string macAddress
                        required property string primaryDns
                        required property string linkSpeed
                        width: adapterList.width
                        height: 36
                        color: root.controller.selectedAdapterId === adapterId
                               ? Theme.accentSoft
                               : index % 2 ? Theme.surfaceMuted : Theme.surface
                        border.color: root.controller.selectedAdapterId === adapterId
                                      ? Theme.accent : "transparent"
                        RowLayout {
                            anchors.fill: parent
                            spacing: 0
                            TableCell { text: adapterRow.index + 1; cellWidth: 50; horizontalAlignment: Text.AlignHCenter }
                            TableCell { text: adapterRow.name; cellWidth: 190 }
                            Item {
                                Layout.preferredWidth: 120
                                Layout.fillHeight: true
                                Rectangle {
                                    width: 8; height: 8; radius: 4
                                    anchors.left: parent.left; anchors.leftMargin: 8
                                    anchors.verticalCenter: parent.verticalCenter
                                    color: adapterRow.connected ? Theme.success
                                          : adapterRow.adapterEnabled ? Theme.warning : Theme.mutedText
                                }
                                Label {
                                    anchors.left: parent.left; anchors.leftMargin: 22
                                    anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter
                                    text: adapterRow.stateText; elide: Text.ElideRight
                                    color: Theme.primaryText; font.pixelSize: Theme.fontSmall
                                }
                            }
                            TableCell { text: adapterRow.ipv4Address; cellWidth: 125 }
                            TableCell { text: adapterRow.subnetMask; cellWidth: 125 }
                            TableCell { text: adapterRow.gateway; cellWidth: 125 }
                            TableCell { text: adapterRow.macAddress; cellWidth: 150 }
                            TableCell { text: adapterRow.primaryDns; cellWidth: 110 }
                            TableCell { text: adapterRow.linkSpeed; cellWidth: 55 }
                        }
                        TapHandler { onTapped: root.controller.selectedAdapterId = adapterRow.adapterId }
                    }
                    Label {
                        anchors.centerIn: parent
                        visible: adapterList.count === 0 && !root.controller.refreshing
                        text: qsTr("未检测到网络接口")
                        color: Theme.mutedText
                    }
                }
            }
        }
    }
}
