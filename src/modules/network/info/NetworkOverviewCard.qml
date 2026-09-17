import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools
import PowerComm.Controls

Panel {
    id: root
    required property var controller
    contentPadding: 12
    readonly property var summary: controller.summary
    readonly property var result: controller.routeQueryResult

    ColumnLayout {
        anchors.fill: parent
        spacing: 6
        RowLayout {
            Layout.fillWidth: true
            AppIcon { name: "pulse"; iconColor: Theme.accent; iconSize: 24 }
            Label { text: qsTr("网络概览与路由查询"); color: Theme.primaryText; font.pixelSize: 17; font.bold: true }
        }
        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 8
            rowSpacing: 3
            Label { text: qsTr("默认出口"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
            Label { text: root.summary.defaultInterface || "-"; color: Theme.primaryText; font.pixelSize: Theme.fontBody; elide: Text.ElideRight; Layout.fillWidth: true }
            Label { text: qsTr("当前源 IP"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
            RowLayout {
                Layout.fillWidth: true
                Label { text: root.summary.sourceIp || "-"; color: Theme.primaryText; font.pixelSize: Theme.fontBody; Layout.fillWidth: true }
                AppButton { text: qsTr("复制"); subtle: true; implicitHeight: 26; enabled: root.summary.sourceIp !== undefined && root.summary.sourceIp !== "-"; onClicked: root.controller.copyText(root.summary.sourceIp) }
            }
            Label { text: qsTr("默认网关"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
            Label { text: root.summary.gateway || "-"; color: Theme.primaryText; font.pixelSize: Theme.fontBody }
            Label { text: qsTr("默认路由"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
            Label { text: root.summary.defaultRoute || "-"; color: Theme.primaryText; font.pixelSize: Theme.fontBody; elide: Text.ElideRight; Layout.fillWidth: true }
            Label { text: qsTr("活动网卡"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
            Label { text: "%1 / %2".arg(root.summary.activeCount || 0).arg(root.summary.adapterCount || 0); color: Theme.success; font.pixelSize: Theme.fontBody; font.bold: true }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: healthLabel.implicitHeight + 14
            radius: Theme.radiusSmall
            color: root.summary.warning ? Theme.warningSoft : Theme.successSoft
            border.color: root.summary.warning ? Theme.warning : Theme.success
            Label {
                id: healthLabel
                anchors.fill: parent
                anchors.margins: 7
                text: root.summary.health || qsTr("正在读取网络状态…")
                color: root.summary.warning ? Theme.warningText : Theme.successText
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.Wrap
            }
        }
        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.divider }
        Label { text: qsTr("目标 IP 路由查询"); color: Theme.primaryText; font.pixelSize: Theme.fontBody; font.bold: true }
        RowLayout {
            Layout.fillWidth: true
            AppTextField {
                id: targetIp
                objectName: "le_network_route_target"
                Layout.fillWidth: true
                placeholderText: qsTr("例如 192.168.1.200")
                selectByMouse: true
                onAccepted: root.controller.queryRoute(text)
            }
            AppButton {
                objectName: "btn_network_route_query"
                text: qsTr("查询")
                primary: true
                iconName: "search"
                onClicked: root.controller.queryRoute(targetIp.text)
            }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 68
            radius: Theme.radiusSmall
            color: Theme.surfaceMuted
            border.color: root.result.success === false ? Theme.danger : Theme.divider
            Label {
                anchors.fill: parent
                anchors.margins: 8
                text: root.result.success === true
                    ? qsTr("目标：%1\n匹配：%2 · 下一跳：%3\n出口：%4 · 源 IP：%5 · Metric：%6")
                        .arg(root.result.targetIp).arg(root.result.matchedNetwork)
                        .arg(root.result.gateway).arg(root.result.interfaceName)
                        .arg(root.result.sourceIp).arg(root.result.metric)
                    : root.result.error || qsTr("输入目标 IPv4 地址，查看系统实际出口。")
                color: root.result.success === false ? Theme.danger : Theme.secondaryText
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.Wrap
                verticalAlignment: Text.AlignVCenter
            }
        }
    }
}
