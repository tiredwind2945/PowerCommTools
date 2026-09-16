import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools
import PowerComm.Controls

Panel {
    id: root
    required property var controller
    contentPadding: 12

    readonly property var adapter: controller.selectedAdapter

    ColumnLayout {
        anchors.fill: parent
        spacing: 6
        RowLayout {
            Layout.fillWidth: true
            AppIcon { name: "report"; iconColor: Theme.accent; iconSize: 24 }
            Label {
                text: qsTr("网卡详情")
                color: Theme.primaryText
                font.pixelSize: 17
                font.bold: true
            }
            Item { Layout.fillWidth: true }
        }

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: width
            contentHeight: detailColumn.implicitHeight
            clip: true
            ScrollBar.vertical: AppScrollBar {}

            ColumnLayout {
                id: detailColumn
                width: parent.width
                spacing: 3
                Repeater {
                    model: [
                        {label: qsTr("网卡名称"), value: root.adapter.name || "-", copy: false},
                        {label: qsTr("状态"), value: root.adapter.stateText || "-", copy: false},
                        {label: qsTr("IPv4 地址"), value: root.adapter.ipv4Address || "-", copy: true},
                        {label: qsTr("子网掩码"), value: root.adapter.subnetMask || "-", copy: true},
                        {label: qsTr("默认网关"), value: root.adapter.gateway || "-", copy: true},
                        {label: qsTr("MAC 地址"), value: root.adapter.macAddress || "-", copy: true},
                        {label: qsTr("首选 DNS"), value: root.adapter.primaryDns || "-", copy: true},
                        {label: qsTr("备用 DNS"), value: root.adapter.secondaryDns || "-", copy: true},
                        {label: qsTr("连接速度"), value: root.adapter.linkSpeed || "-", copy: false},
                        {label: qsTr("接口索引"), value: root.adapter.interfaceIndex || "-", copy: false},
                        {label: qsTr("DHCP"), value: root.adapter.dhcpText || "-", copy: false},
                        {label: qsTr("描述"), value: root.adapter.description || "-", copy: false}
                    ]
                    delegate: RowLayout {
                        id: detailRow
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.minimumHeight: 27
                        Label {
                            text: detailRow.modelData.label
                            color: Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                            Layout.preferredWidth: 76
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 25
                            color: Theme.surfaceMuted
                            radius: Theme.radiusSmall
                            border.color: Theme.divider
                            Label {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: detailRow.modelData.copy ? 48 : 8
                                verticalAlignment: Text.AlignVCenter
                                text: detailRow.modelData.value
                                color: Theme.primaryText
                                font.pixelSize: Theme.fontSmall
                                elide: Text.ElideRight
                                ToolTip.visible: valueHover.hovered && truncated
                                ToolTip.text: text
                                HoverHandler { id: valueHover }
                            }
                            AppToolButton {
                                visible: detailRow.modelData.copy && detailRow.modelData.value !== "-"
                                anchors.right: parent.right
                                anchors.verticalCenter: parent.verticalCenter
                                width: 44; height: 25
                                text: qsTr("复制")
                                Accessible.name: qsTr("复制%1").arg(detailRow.modelData.label)
                                onClicked: root.controller.copyText(detailRow.modelData.value)
                            }
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            AppButton {
                objectName: "btn_network_use_ping"
                text: qsTr("用此网卡 Ping")
                iconName: "terminal"
                primary: true
                Layout.fillWidth: true
                enabled: root.adapter.testable === true
                onClicked: root.controller.requestProbe("ping")
            }
            AppButton {
                objectName: "btn_network_use_tcp"
                text: qsTr("用此网卡测 TCP")
                iconName: "link"
                Layout.fillWidth: true
                enabled: root.adapter.testable === true
                onClicked: root.controller.requestProbe("tcp")
            }
        }
    }
}
