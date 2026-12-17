import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools
import PowerComm.Controls

Panel {
    id: root
    required property var controller
    property bool compact: false
    readonly property int rowHeight: compact ? 30 : 34
    readonly property int headerHeight: compact ? 28 : 34
    readonly property int visibleRows: routeList.count
    signal exportRequested()
    contentPadding: compact ? 9 : 12

    function applyFilter() {
        controller.setRouteFilter(adapterFilter.currentValue || "", routeSearch.text)
    }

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
            AppIcon { name: "layers"; iconColor: Theme.accent; iconSize: 24 }
            Label { text: qsTr("IPv4 路由表"); color: Theme.primaryText; font.pixelSize: 17; font.bold: true }
            Item { Layout.fillWidth: true }
            AppComboBox {
                id: adapterFilter
                Layout.preferredWidth: 150
                model: root.controller.adapterChoices
                textRole: "label"
                valueRole: "value"
                translationContext: "NetworkInfoController"
                Accessible.name: qsTr("按网卡筛选路由")
                onCurrentValueChanged: root.applyFilter()
            }
            AppTextField {
                id: routeSearch
                objectName: "le_network_route_search"
                Layout.preferredWidth: 190
                placeholderText: qsTr("搜索目标网络或网关")
                selectByMouse: true
                onTextChanged: root.applyFilter()
            }
            AppButton { text: qsTr("刷新"); iconName: "refresh"; compact: root.compact; enabled: !root.controller.refreshing; onClicked: root.controller.refresh() }
            AppButton { text: qsTr("导出"); iconName: "upload"; compact: root.compact; onClicked: root.exportRequested() }
        }

        Flickable {
            id: routeViewport
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: Math.max(width, 760)
            contentHeight: height
            clip: true
            ScrollBar.horizontal: AppScrollBar {}
            Column {
                width: routeViewport.contentWidth
                height: routeViewport.height
                Rectangle {
                    width: parent.width; height: root.headerHeight; color: Theme.surfaceBlue
                    RowLayout {
                        anchors.fill: parent; spacing: 0
                        TableCell { text: qsTr("目标网络"); cellWidth: 145; font.bold: true }
                        TableCell { text: qsTr("子网掩码"); cellWidth: 125; font.bold: true }
                        TableCell { text: qsTr("网关"); cellWidth: 125; font.bold: true }
                        TableCell { text: qsTr("接口"); cellWidth: 145; font.bold: true }
                        TableCell { text: qsTr("源 IP"); cellWidth: 115; font.bold: true }
                        TableCell { text: qsTr("跃点数"); cellWidth: 55; font.bold: true }
                        TableCell { text: qsTr("类型"); cellWidth: 50; font.bold: true }
                    }
                }
                ListView {
                    id: routeList
                    objectName: "tbv_network_routes"
                    width: parent.width; height: parent.height - root.headerHeight
                    clip: true
                    model: root.controller.routes
                    ScrollBar.vertical: AppScrollBar {}
                    delegate: Rectangle {
                        id: routeRow
                        required property int index
                        required property string cidr
                        required property string subnetMask
                        required property string gateway
                        required property string interfaceName
                        required property string sourceAddress
                        required property int metric
                        required property string routeType
                        width: routeList.width; height: root.rowHeight
                        color: index % 2 ? Theme.surfaceMuted : Theme.surface
                        RowLayout {
                            anchors.fill: parent; spacing: 0
                            TableCell { text: routeRow.cidr; cellWidth: 145 }
                            TableCell { text: routeRow.subnetMask; cellWidth: 125 }
                            TableCell { text: routeRow.gateway; cellWidth: 125 }
                            TableCell { text: routeRow.interfaceName; cellWidth: 145 }
                            TableCell { text: routeRow.sourceAddress; cellWidth: 115 }
                            TableCell { text: routeRow.metric; cellWidth: 55; horizontalAlignment: Text.AlignHCenter }
                            TableCell { text: routeRow.routeType; cellWidth: 50 }
                        }
                    }
                    Label {
                        anchors.centerIn: parent
                        visible: routeList.count === 0 && !root.controller.refreshing
                        text: qsTr("当前未读取到匹配的 IPv4 路由")
                        color: Theme.mutedText
                    }
                }
            }
        }
    }
}

