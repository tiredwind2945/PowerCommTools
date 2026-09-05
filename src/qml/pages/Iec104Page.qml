import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools

Item {
    id: root
    property bool connected: true
    property bool autoScroll: true

    readonly property var dataRows: [["1", "1001", "M_ME_NA_1", "母线电压 U1", "220.5", "good", "20:14:23"], ["2", "1002", "M_ME_NA_1", "母线电压 U2", "221.3", "good", "20:14:24"], ["3", "1003", "M_ME_NA_1", "母线电流 I1", "125.8", "good", "20:14:25"], ["4", "1004", "M_ME_NA_1", "母线电流 I2", "132.1", "good", "20:14:26"], ["5", "2001", "M_SP_NA_1", "断路器状态 Q1", "分", "good", "20:14:28"], ["6", "2002", "M_SP_NA_1", "断路器状态 Q2", "合", "good", "20:14:30"], ["7", "3001", "M_ST_NA_1", "保护动作", "off", "good", "20:14:32"], ["8", "3002", "M_ST_NA_1", "告警信号", "off", "good", "20:14:34"], ["9", "4001", "C_SC_NA_1", "远方控制", "复位", "good", "20:14:36"], ["10", "4002", "C_SC_NA_1", "遥控命令", "分", "good", "20:14:38"]]
    readonly property var columnWidths: [dataPanel.width * 0.05, dataPanel.width * 0.09, dataPanel.width * 0.15, dataPanel.width * 0.25, dataPanel.width * 0.10, dataPanel.width * 0.12, dataPanel.width * 0.24]

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 8

        PageHeader {
            Layout.fillWidth: true
            title: qsTr("IEC104 客户端")
            subtitle: qsTr("IEC 60870-5-104 规约测试工具，支持主站 / 从站仿真与数据收发")
            iconName: "client"

            Rectangle {
                implicitWidth: statusText.implicitWidth + 34
                implicitHeight: 30
                radius: 15
                color: root.connected ? Theme.successSoft : "#fff2f2"
                border.color: root.connected ? "#c9f3e4" : "#ffd4d4"
                RowLayout {
                    anchors.centerIn: parent
                    spacing: 6
                    AppIcon {
                        name: root.connected ? "check" : "close"
                        iconSize: 12
                        iconColor: root.connected ? Theme.success : Theme.danger
                    }
                    Label {
                        id: statusText
                        text: root.connected ? qsTr("已连接") : qsTr("未连接")
                        color: root.connected ? Theme.success : Theme.danger
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                    }
                }
            }
            AppButton {
                iconName: "more"
                text: ""
                implicitWidth: 36
                leftPadding: 0
                rightPadding: 0
            }
        }

        SectionTabs {
            id: tabs
            Layout.fillWidth: true
            titles: [qsTr("连接"), qsTr("实时数据"), qsTr("点表管理"), qsTr("遥控测试"), qsTr("报文监视")]
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 10

            Panel {
                Layout.preferredWidth: 260
                Layout.fillHeight: true
                contentPadding: 12

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 7

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: qsTr("连接参数")
                            color: Theme.primaryText
                            font.pixelSize: 14
                            font.weight: Font.Bold
                        }
                        Item {
                            Layout.fillWidth: true
                        }
                        AppButton {
                            text: qsTr("保存配置")
                            iconName: "save"
                            implicitHeight: 30
                            font.pixelSize: 11
                        }
                    }

                    FormField {
                        Layout.fillWidth: true
                        label: qsTr("服务器 IP")
                        text: "192.168.1.100"
                    }
                    FormField {
                        Layout.fillWidth: true
                        label: qsTr("端口")
                        text: "2404"
                    }
                    FormField {
                        Layout.fillWidth: true
                        label: qsTr("公共地址 (CA)")
                        text: "1"
                    }
                    FormField {
                        Layout.fillWidth: true
                        label: qsTr("本地地址")
                        text: "100"
                    }
                    FormField {
                        Layout.fillWidth: true
                        label: qsTr("传输原因")
                        text: "TCP"
                    }
                    FormField {
                        Layout.fillWidth: true
                        label: qsTr("连接超时")
                        text: "30"
                        suffix: qsTr("秒")
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.topMargin: 4
                        Rectangle {
                            Layout.preferredWidth: 8
                            Layout.preferredHeight: 8
                            radius: 4
                            color: root.connected ? Theme.success : Theme.mutedText
                        }
                        Label {
                            text: root.connected ? qsTr("已连接") : qsTr("等待连接")
                            color: root.connected ? Theme.success : Theme.secondaryText
                            font.pixelSize: 12
                            font.weight: Font.DemiBold
                        }
                        Item {
                            Layout.fillWidth: true
                        }
                        Label {
                            text: root.connected ? "00:12:36" : "--:--:--"
                            color: Theme.secondaryText
                            font.pixelSize: 11
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        AppButton {
                            Layout.fillWidth: true
                            primary: true
                            text: root.connected ? qsTr("断开连接") : qsTr("连接")
                            onClicked: root.connected = !root.connected
                        }
                        AppButton {
                            text: qsTr("重置")
                            iconName: "refresh"
                            onClicked: root.connected = false
                        }
                    }

                    Label {
                        Layout.topMargin: 4
                        text: qsTr("常用操作")
                        color: Theme.primaryText
                        font.pixelSize: 13
                        font.weight: Font.Bold
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        AppButton {
                            Layout.fillWidth: true
                            text: qsTr("启动测试")
                            iconName: "play"
                            subtle: true
                            enabled: root.connected
                        }
                        AppButton {
                            Layout.fillWidth: true
                            text: qsTr("停止测试")
                            iconName: "stop"
                            subtle: true
                            enabled: root.connected
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        AppButton {
                            Layout.fillWidth: true
                            text: qsTr("清空数据")
                            iconName: "trash"
                            subtle: true
                        }
                        AppButton {
                            Layout.fillWidth: true
                            text: qsTr("导出数据")
                            iconName: "download"
                            subtle: true
                        }
                    }
                    Item {
                        Layout.fillHeight: true
                    }
                }
            }

            Panel {
                id: dataPanel
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentPadding: 0

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.margins: 12
                        Label {
                            text: qsTr("实时数据（共 125 条）")
                            color: Theme.primaryText
                            font.pixelSize: 14
                            font.weight: Font.Bold
                        }
                        Item {
                            Layout.fillWidth: true
                        }
                        TextField {
                            Layout.preferredWidth: 220
                            implicitHeight: 32
                            placeholderText: qsTr("请输入点号、名称或值…")
                            font.pixelSize: 11
                            leftPadding: 30
                            background: Rectangle {
                                radius: 6
                                color: Theme.surface
                                border.color: parent.activeFocus ? Theme.accent : Theme.border
                            }
                            AppIcon {
                                anchors.left: parent.left
                                anchors.leftMargin: 9
                                anchors.verticalCenter: parent.verticalCenter
                                name: "search"
                                iconSize: 14
                                iconColor: Theme.mutedText
                            }
                        }
                        ComboBox {
                            Layout.preferredWidth: 126
                            implicitHeight: 32
                            model: [qsTr("全部类型"), "M_ME_NA_1", "M_SP_NA_1", "C_SC_NA_1"]
                            font.pixelSize: 11
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 34
                        color: "#edf5ff"
                        Row {
                            anchors.fill: parent
                            Repeater {
                                model: ["#", "IOA", qsTr("类型"), qsTr("名称"), qsTr("值"), qsTr("质量"), qsTr("时间")]
                                Rectangle {
                                    width: root.columnWidths[index]
                                    height: 34
                                    color: "transparent"
                                    border.color: Theme.divider
                                    Label {
                                        anchors.fill: parent
                                        anchors.leftMargin: 8
                                        text: modelData
                                        verticalAlignment: Text.AlignVCenter
                                        color: Theme.secondaryText
                                        font.pixelSize: 10
                                        font.weight: Font.DemiBold
                                    }
                                }
                            }
                        }
                    }

                    Flickable {
                        id: tableFlick
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        contentWidth: width
                        contentHeight: tableRows.height
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar {
                            policy: ScrollBar.AsNeeded
                        }

                        Column {
                            id: tableRows
                            width: tableFlick.width
                            Repeater {
                                model: root.dataRows
                                Rectangle {
                                    width: tableRows.width
                                    height: 34
                                    color: index % 2 === 0 ? Theme.surface : "#fbfdff"
                                    border.color: Theme.divider
                                    Row {
                                        anchors.fill: parent
                                        Repeater {
                                            model: modelData
                                            Rectangle {
                                                width: root.columnWidths[index]
                                                height: 34
                                                color: "transparent"
                                                Label {
                                                    anchors.fill: parent
                                                    anchors.leftMargin: 8
                                                    text: index === 5 ? "●  " + modelData : modelData
                                                    color: index === 5 ? Theme.success : Theme.secondaryText
                                                    verticalAlignment: Text.AlignVCenter
                                                    elide: Text.ElideRight
                                                    font.pixelSize: 10
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.leftMargin: 12
                        Layout.rightMargin: 12
                        Layout.preferredHeight: 40
                        AppButton {
                            text: qsTr("刷新")
                            iconName: "refresh"
                            subtle: true
                            implicitHeight: 30
                        }
                        Switch {
                            id: autoSwitch
                            checked: root.autoScroll
                            onToggled: root.autoScroll = checked
                        }
                        Label {
                            text: qsTr("自动滚动")
                            color: Theme.secondaryText
                            font.pixelSize: 11
                        }
                        Item {
                            Layout.fillWidth: true
                        }
                        Label {
                            text: qsTr("接收：125    发送：28    速率：2.3 Kbit/s")
                            color: Theme.secondaryText
                            font.pixelSize: 11
                        }
                    }
                }
            }
        }
    }
}
