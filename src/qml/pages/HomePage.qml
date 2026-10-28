import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools
import PowerComm.Controls

Item {
    id: root
    signal openPage(string key)

    // 卡片配色引用 Theme 令牌，保证三种主题模式下均协调；
    // 因此使用 JS 数组而非 ListElement（后者无法绑定单例颜色）。
    readonly property var toolModel: [
        {
            "toolTitle": QT_TR_NOOP("网络工具"),
            "toolSubtitle": QT_TR_NOOP("网卡与路由、Ping、TCP / UDP 连通测试"),
            "toolIcon": "network",
            "toolAccent": Theme.accent,
            "toolSoft": Theme.accentSoft,
            "targetPage": "network"
        },
        {
            "toolTitle": "IEC104",
            "toolSubtitle": QT_TR_NOOP("客户端 / 服务端通信测试与点表模拟"),
            "toolIcon": "client",
            "toolAccent": Theme.success,
            "toolSoft": Theme.successSoft,
            "targetPage": "iec104"
        },
        {
            "toolTitle": "IEC61850",
            "toolSubtitle": QT_TR_NOOP("客户端调试与 IED 模拟 · 四遥 / 报告 / 遥控"),
            "toolIcon": "cube",
            "toolAccent": Theme.purple,
            "toolSoft": Theme.purpleSoft,
            "targetPage": "iec61850"
        },
        {
            "toolTitle": "IEC103",
            "toolSubtitle": QT_TR_NOOP("IEC 60870-5-103 · 功能尚未接入"),
            "toolIcon": "table",
            "toolAccent": Theme.orange,
            "toolSoft": Theme.orangeSoft,
            "targetPage": "iec103"
        },
        {
            "toolTitle": QT_TR_NOOP("文件解析"),
            "toolSubtitle": QT_TR_NOOP("SCL、CIM/E、点表与录波等工程文件查看"),
            "toolIcon": "folder",
            "toolAccent": Theme.accent,
            "toolSoft": Theme.accentSoft,
            "targetPage": "fileanalysis"
        },
        {
            "toolTitle": QT_TR_NOOP("报文监视"),
            "toolSubtitle": QT_TR_NOOP("独立报文监视工作区 · 功能尚未接入"),
            "toolIcon": "pulse",
            "toolAccent": Theme.pink,
            "toolSoft": Theme.pinkSoft,
            "targetPage": "monitor"
        }
    ]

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
                color: Theme.headingText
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
                        color: Theme.headingText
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
                            iconColor: Theme.neutralMuted
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 5
                            Label {
                                Layout.fillWidth: true
                                text: qsTr("最近使用记录尚未接入")
                                color: Theme.bodyText
                                font.pixelSize: 14
                                wrapMode: Text.WordWrap
                            }
                            Label {
                                Layout.fillWidth: true
                                text: qsTr("请从上方选择工具；已打开的工作区可通过左侧导航返回。")
                                color: Theme.neutralText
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
