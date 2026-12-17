pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools
import PowerComm.Controls

Panel {
    id: root
    required property var controller
    signal routeProbeRequested(var route)
    property bool compact: false
    contentPadding: compact ? 10 : 12
    implicitHeight: routeLayout.implicitHeight + contentPadding * 2
    readonly property var summary: controller.summary
    readonly property var result: controller.routeQueryResult
    readonly property bool currentResult: result.targetIp === targetIp.text.trim()
    readonly property bool matched: currentResult && result.success === true

    ColumnLayout {
        id: routeLayout
        anchors.fill: parent
        spacing: root.compact ? 6 : 9

        RowLayout {
            Layout.fillWidth: true
            ModernIcon { name: "network"; iconSize: 18; iconColor: Theme.accent }
            Label {
                text: qsTr("目标 IP 路由查询")
                color: Theme.primaryText
                font.pixelSize: 16
                font.weight: Font.DemiBold
            }
            Item { Layout.fillWidth: true }
            Label {
                text: root.summary.defaultInterface && root.summary.defaultInterface !== "-"
                      ? qsTr("默认出口：%1").arg(root.summary.defaultInterface)
                      : qsTr("无默认路由，仍可查询直连目标")
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
            }
        }

        RowLayout {
            Layout.fillWidth: true
            AppTextField {
                id: targetIp
                objectName: "le_network_route_target"
                Layout.preferredWidth: 265
                Layout.fillWidth: root.width < 700
                placeholderText: qsTr("输入目标 IPv4 地址")
                Accessible.name: qsTr("目标 IP 路由查询")
                selectByMouse: true
                onAccepted: if (text.trim().length && !root.controller.refreshing)
                                root.controller.queryRoute(text)
            }
            AppButton {
                objectName: "btn_network_route_query"
                text: qsTr("查询")
                primary: true
                iconName: "search"
                enabled: targetIp.text.trim().length > 0 && !root.controller.refreshing
                onClicked: root.controller.queryRoute(targetIp.text)
            }
            AppButton {
                objectName: "btn_network_route_probe"
                text: qsTr("用此网卡检测")
                iconName: "network"
                enabled: root.result.success === true
                         && root.result.targetIp === targetIp.text.trim() && !root.controller.refreshing
                onClicked: root.routeProbeRequested(root.result)
            }
            Item { Layout.fillWidth: true; visible: root.width >= 700 }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: resultRow.implicitHeight + (root.compact ? 12 : 18)
            radius: Theme.radiusSmall
            color: root.currentResult && root.result.success === false ? Theme.dangerSoft : Theme.surfaceMuted
            border.color: Theme.divider
            GridLayout {
                id: resultRow
                anchors.fill: parent
                anchors.margins: root.compact ? 6 : 9
                columns: root.matched ? (root.width >= 740 ? 4 : 2) : 1
                columnSpacing: 14
                rowSpacing: 6
                uniformCellWidths: root.matched

                Repeater {
                    model: root.matched ? [
                        { label: qsTr("出口网卡"), value: root.result.interfaceName },
                        { label: qsTr("源 IP"), value: root.result.sourceIp },
                        { label: qsTr("下一跳"), value: root.result.gateway },
                        { label: qsTr("匹配路由"), value: root.result.matchedNetwork }
                    ] : []
                    ColumnLayout {
                        id: routeDetail
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 3
                        Label {
                            text: routeDetail.modelData.label
                            color: Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                        }
                        Label {
                            Layout.fillWidth: true
                            text: routeDetail.modelData.value || "—"
                            textFormat: Text.PlainText
                            color: Theme.primaryText
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }
                    }
                }

                Label {
                    visible: !root.matched
                    Layout.fillWidth: true
                    text: root.currentResult && root.result.success === false
                          ? root.result.error : qsTr("根据本机 IPv4 路由表匹配出口，不会向目标发包。")
                    textFormat: Text.PlainText
                    color: root.currentResult && root.result.success === false ? Theme.danger : Theme.secondaryText
                    wrapMode: Text.Wrap
                    font.pixelSize: Theme.fontBody
                }
            }
        }
        Rectangle {
            visible: root.matched
            Layout.fillWidth: true
            Layout.preferredHeight: arpContent.implicitHeight + (root.compact ? 12 : 16)
            radius: Theme.radiusSmall
            color: Theme.surfaceMuted
            border.color: Theme.divider

            ColumnLayout {
                id: arpContent
                anchors.fill: parent
                anchors.margins: root.compact ? 6 : 8
                spacing: root.compact ? 3 : 5

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("ARP 邻居缓存 · %1").arg(root.result.arpIp || "—")
                        textFormat: Text.PlainText
                        color: Theme.primaryText
                        font.weight: Font.DemiBold
                    }
                    Label {
                        visible: !!root.result.arpReadAt
                        text: qsTr("快照 %1").arg(root.result.arpReadAt || "")
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                    }
                    AppButton {
                        objectName: "btn_network_refresh_route_cache"
                        text: root.controller.refreshing ? qsTr("正在读取…") : qsTr("刷新快照")
                        compact: true
                        subtle: true
                        enabled: !root.controller.refreshing
                        onClicked: root.controller.refreshRoute(targetIp.text)
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: root.result.arpMac
                          ? qsTr("MAC：%1 · 缓存记录不等于设备在线").arg(root.result.arpMac)
                          : (root.result.arpState || "")
                    textFormat: Text.PlainText
                    color: Theme.secondaryText
                    wrapMode: Text.Wrap
                }
                Label {
                    visible: !!root.result.arpPreviousMac
                    Layout.fillWidth: true
                    text: qsTr("MAC 与上次查询不同（原为 %1），请核对设备或地址冲突。")
                          .arg(root.result.arpPreviousMac || "")
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    color: Theme.warningText
                }
            }
        }
        Label {
            Layout.fillWidth: true
            visible: root.summary.warning === true
            text: root.summary.health || ""
            color: Theme.warningText
            wrapMode: Text.Wrap
            font.pixelSize: Theme.fontSmall
        }
    }
}
