import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools
import PowerComm.Controls

Panel {
    id: root
    required property var controller
    property bool compact: false
    readonly property int rowHeight: compact ? 27 : 36
    readonly property int headerHeight: compact ? 28 : 34
    readonly property int visibleRows: adapterList.count
    signal exportRequested()
    contentPadding: compact ? 9 : 12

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
                compact: root.compact
                enabled: !root.controller.refreshing
                onClicked: root.controller.refresh()
            }
            AppButton {
                text: qsTr("导出")
                iconName: "upload"
                compact: root.compact
                onClicked: root.exportRequested()
            }
        }

        Flickable {
            id: tableViewport
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: width
            contentHeight: height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            interactive: false

            Column {
                width: tableViewport.contentWidth
                height: tableViewport.height

                Rectangle {
                    width: parent.width
                    height: root.headerHeight
                    color: Theme.surfaceBlue
                    RowLayout {
                        anchors.fill: parent
                        spacing: 0
                        TableCell { text: qsTr("网卡名称"); cellWidth: tableViewport.width * 0.25; font.bold: true }
                        TableCell { text: qsTr("状态"); cellWidth: tableViewport.width * 0.15; font.bold: true }
                        TableCell { text: qsTr("IPv4 地址"); cellWidth: tableViewport.width * 0.20; font.bold: true }
                        TableCell { text: qsTr("子网掩码"); cellWidth: tableViewport.width * 0.20; font.bold: true }
                        TableCell { text: qsTr("网关"); cellWidth: tableViewport.width * 0.20; font.bold: true }
                    }
                }

                ListView {
                    id: adapterList
                    objectName: "tbv_network_adapters"
                    width: parent.width
                    height: parent.height - root.headerHeight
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
                        width: adapterList.width
                        height: root.rowHeight
                        color: root.controller.selectedAdapterId === adapterId
                               ? Theme.accentSoft
                               : index % 2 ? Theme.surfaceMuted : Theme.surface
                        border.color: root.controller.selectedAdapterId === adapterId
                                      ? Theme.accent : "transparent"
                        RowLayout {
                            anchors.fill: parent
                            spacing: 0
                            TableCell { text: adapterRow.name; cellWidth: tableViewport.width * 0.25 }
                            Item {
                                Layout.preferredWidth: tableViewport.width * 0.15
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
                            TableCell { text: adapterRow.ipv4Address; cellWidth: tableViewport.width * 0.20 }
                            TableCell { text: adapterRow.subnetMask; cellWidth: tableViewport.width * 0.20 }
                            TableCell { text: adapterRow.gateway; cellWidth: tableViewport.width * 0.20 }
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
