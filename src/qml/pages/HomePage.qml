import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools
import PowerComm.Controls

Item {
    id: root
    signal openPage(string key)

    ListModel {
        id: toolModel
        ListElement {
            toolTitle: QT_TR_NOOP("网络工具")
            toolSubtitle: QT_TR_NOOP("网卡与路由、Ping、TCP / UDP 连通测试")
            toolIcon: "network"
            toolAccent: "#2f7ff0"
            toolSoft: "#e9f3ff"
            targetPage: "network"
        }
        ListElement {
            toolTitle: "IEC104"
            toolSubtitle: QT_TR_NOOP("客户端 / 服务端通信测试与点表模拟")
            toolIcon: "client"
            toolAccent: "#05b991"
            toolSoft: "#e4fbf4"
            targetPage: "iec104"
        }
        ListElement {
            toolTitle: "IEC61850"
            toolSubtitle: QT_TR_NOOP("模型与报告界面预览 · 协议通信尚未接入")
            toolIcon: "cube"
            toolAccent: "#7657f6"
            toolSoft: "#f0ebff"
            targetPage: "iec61850"
        }
        ListElement {
            toolTitle: "IEC103"
            toolSubtitle: QT_TR_NOOP("IEC 60870-5-103 · 功能尚未接入")
            toolIcon: "table"
            toolAccent: "#ff7a1a"
            toolSoft: "#fff1e7"
            targetPage: "iec103"
        }
        ListElement {
            toolTitle: QT_TR_NOOP("文件解析")
            toolSubtitle: QT_TR_NOOP("SCL、CIM/E、点表与录波等工程文件查看")
            toolIcon: "folder"
            toolAccent: "#2286f4"
            toolSoft: "#e8f3ff"
            targetPage: "fileanalysis"
        }
        ListElement {
            toolTitle: QT_TR_NOOP("报文监视")
            toolSubtitle: QT_TR_NOOP("独立报文监视工作区 · 功能尚未接入")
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

        ScrollBar.vertical: AppScrollBar {
            policy: ScrollBar.AsNeeded
        }

        ColumnLayout {
            id: contentColumn
            width: parent.width - 40
            x: 20
            y: 20
            spacing: 14

            Label {
                text: qsTr("工具入口")
                color: "#243247"
                font.pixelSize: 16
                font.weight: Font.DemiBold
                Layout.topMargin: 6
            }

            GridLayout {
                Layout.fillWidth: true
                columns: width >= 1000 ? 3 : width >= 650 ? 2 : 1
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
                        title: qsTranslate("HomePage", toolTitle)
                        subtitle: qsTranslate("HomePage", toolSubtitle)
                        iconName: toolIcon
                        cardAccent: toolAccent
                        iconBackground: toolSoft
                        onActivated: root.openPage(targetPage)
                    }
                }
            }

            Panel {
                Layout.fillWidth: true
                Layout.preferredHeight: 156
                Layout.topMargin: 6

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 10
                    Label {
                        text: qsTr("最近使用")
                        color: "#243247"
                        font.pixelSize: 16
                        font.weight: Font.DemiBold
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 14
                        AppIcon {
                            name: "clock"
                            iconSize: 26
                            iconColor: "#697589"
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 5
                            Label {
                                Layout.fillWidth: true
                                text: qsTr("最近使用记录尚未接入")
                                color: "#3e4b5e"
                                font.pixelSize: 14
                                wrapMode: Text.WordWrap
                            }
                            Label {
                                Layout.fillWidth: true
                                text: qsTr("请从上方选择工具；已打开的工作区可通过左侧导航返回。")
                                color: "#596579"
                                font.pixelSize: 13
                                wrapMode: Text.WordWrap
                            }
                        }
                    }
                }
            }
        }
    }
}
