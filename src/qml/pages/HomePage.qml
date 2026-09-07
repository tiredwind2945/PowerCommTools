import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools

Item {
    id: root
    signal openPage(string key)

    ListModel {
        id: toolModel
        ListElement {
            toolTitle: "网络工具"
            toolSubtitle: "网络连通、端口扫描、Ping、抓包等"
            toolIcon: "network"
            toolAccent: "#2f7ff0"
            toolSoft: "#e9f3ff"
            targetPage: "network"
        }
        ListElement {
            toolTitle: "IEC104"
            toolSubtitle: "应用层报文模拟收发，支持多种模式"
            toolIcon: "computer"
            toolAccent: "#05b991"
            toolSoft: "#e4fbf4"
            targetPage: "iec104"
        }
        ListElement {
            toolTitle: "IEC61850"
            toolSubtitle: "变电站通信协议 SCL / Report / GOOSE"
            toolIcon: "cube"
            toolAccent: "#7657f6"
            toolSoft: "#f0ebff"
            targetPage: "iec61850"
        }
        ListElement {
            toolTitle: "IEC103"
            toolSubtitle: "电力启动规约（103 / 103 扩展）"
            toolIcon: "table"
            toolAccent: "#ff7a1a"
            toolSoft: "#fff1e7"
            targetPage: "iec103"
        }
        ListElement {
            toolTitle: "文件解析"
            toolSubtitle: "SCD / ICD / CID 配置文件解析"
            toolIcon: "folder"
            toolAccent: "#2286f4"
            toolSoft: "#e8f3ff"
            targetPage: "fileanalysis"
        }
        ListElement {
            toolTitle: "报文监视"
            toolSubtitle: "实时报文、协议解析，支持多种报文格式"
            toolIcon: "pulse"
            toolAccent: "#ec3e73"
            toolSoft: "#ffe9f0"
            targetPage: "monitor"
        }
    }

    Flickable {
        anchors.fill: parent
        contentHeight: contentColumn.implicitHeight + 40
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
        }

        ColumnLayout {
            id: contentColumn
            width: parent.width - 40
            x: 20
            y: 20
            spacing: 14

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 148
                radius: Theme.radiusLarge
                border.color: Theme.border
                clip: true

                Image {
                    anchors.fill: parent
                    source: "qrc:/qt/qml/PowerCommTools/images/homehero.png"
                    fillMode: Image.PreserveAspectCrop
                    horizontalAlignment: Image.AlignRight
                    opacity: 0.92
                }

                Rectangle {
                    anchors.fill: parent
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop {
                            position: 0.0
                            color: "#ffffff"
                        }
                        GradientStop {
                            position: 0.48
                            color: "#f8fcffff"
                        }
                        GradientStop {
                            position: 1.0
                            color: "#25ffffff"
                        }
                    }
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 24
                    anchors.rightMargin: 24
                    spacing: 18

                    Image {
                        Layout.preferredWidth: 58
                        Layout.preferredHeight: 58
                        source: "qrc:/qt/qml/PowerCommTools/images/brandmark.png"
                        fillMode: Image.PreserveAspectFit
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4

                        Label {
                            text: "PowerCommTools"
                            color: "#063f99"
                            font.pixelSize: 25
                            font.weight: Font.Bold
                        }
                        Label {
                            text: qsTr("电力通信测试工具集")
                            color: Theme.primaryText
                            font.pixelSize: 16
                            font.weight: Font.DemiBold
                        }
                        Label {
                            text: qsTr("专注于电力行业通信协议测试、分析与调试，提供专业高效的工具方案")
                            color: Theme.secondaryText
                            font.pixelSize: 12
                        }
                    }

                    Rectangle {
                        Layout.alignment: Qt.AlignTop
                        Layout.topMargin: 4
                        implicitWidth: welcomeRow.implicitWidth + 24
                        implicitHeight: 34
                        radius: 17
                        color: "#e9f3ffcc"
                        border.color: "#d5e8ff"

                        RowLayout {
                            id: welcomeRow
                            anchors.centerIn: parent
                            spacing: 7
                            AppIcon {
                                name: "bell"
                                iconSize: 14
                                iconColor: Theme.mutedText
                            }
                            Label {
                                text: qsTr("欢迎使用 PowerCommTools")
                                color: Theme.secondaryText
                                font.pixelSize: 11
                            }
                        }
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 3
                columnSpacing: 12
                rowSpacing: 12

                Repeater {
                    model: toolModel

                    ToolCard {
                        required property string toolTitle
                        required property string toolSubtitle
                        required property string toolIcon
                        required property string toolAccent
                        required property string toolSoft
                        required property string targetPage
                        Layout.fillWidth: true
                        title: toolTitle
                        subtitle: toolSubtitle
                        iconName: toolIcon
                        cardAccent: toolAccent
                        iconBackground: toolSoft
                        onActivated: root.openPage(targetPage)
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Panel {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 174

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: qsTr("最近使用")
                                color: Theme.primaryText
                                font.pixelSize: 15
                                font.weight: Font.Bold
                            }
                            Item {
                                Layout.fillWidth: true
                            }
                            Label {
                                text: qsTr("查看更多  ›")
                                color: Theme.mutedText
                                font.pixelSize: 11
                            }
                        }

                        Repeater {
                            model: [["computer", "#1677ff", "IEC104 客户端", "2026-09-05 20:14:23"], ["document", "#13b981", "SCD 文件解析", "2026-09-05 19:51:15"], ["pulse", "#ec3e73", "报文监视", "2026-09-05 18:40:28"], ["folder", "#7657f6", "test_config.icd", "2026-09-05 17:22:11"]]
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 9
                                AppIcon {
                                    name: modelData[0]
                                    iconColor: modelData[1]
                                    iconSize: 15
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: modelData[2]
                                    color: Theme.secondaryText
                                    font.pixelSize: 11
                                }
                                Label {
                                    text: modelData[3]
                                    color: Theme.mutedText
                                    font.pixelSize: 10
                                }
                            }
                        }
                    }
                }

                Panel {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 174

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 8
                        Label {
                            text: qsTr("系统信息")
                            color: Theme.primaryText
                            font.pixelSize: 15
                            font.weight: Font.Bold
                        }
                        Repeater {
                            model: [["computer", "操作系统", Qt.platform.os === "windows" ? "Windows 64-bit" : "Linux 64-bit"], ["cube", "Qt 版本", "Qt 6.10 (Qt Quick)"], ["document", "应用版本", "0.1.0"], ["folder", "工作目录", "D:/PowerCommTools"], ["clock", "运行时间", "2 小时 16 分钟"]]
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 9
                                AppIcon {
                                    name: modelData[0]
                                    iconColor: Theme.mutedText
                                    iconSize: 14
                                }
                                Label {
                                    Layout.preferredWidth: 80
                                    text: modelData[1]
                                    color: Theme.secondaryText
                                    font.pixelSize: 11
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: modelData[2]
                                    color: Theme.secondaryText
                                    font.pixelSize: 11
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
