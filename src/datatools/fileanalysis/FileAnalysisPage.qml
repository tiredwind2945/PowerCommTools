import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools

Item {
    id: root
    property bool autoScroll: true

    readonly property var treeRows: [[0, "SCL", true, "document"], [1, "Header", false, "document"], [1, "Substation", true, "folder"], [2, "Station (ST01)", true, "folder"], [3, "VoltageLevel (VL01)", true, "folder"], [4, "Bay (BP01)", true, "folder"], [5, "IED (IED1)", true, "computer"], [6, "AccessPoint (AP1)", true, "folder"], [7, "Server", true, "folder"], [8, "LDevice (LD0)", true, "folder"], [9, "LN0", false, "document"], [9, "LPHD1", false, "document"], [9, "XCBR1", false, "document"], [9, "MMXU1", false, "document"], [1, "Communication", false, "folder"], [1, "DataTypeTemplates", false, "folder"]]
    readonly property var messageRows: [["1", "14:23:28.123", "发送", "GOOSE", "128", "01-0C-CD-01-00-01", "01-0C-CD-01-00-00", "开关变位"], ["2", "14:23:28.456", "接收", "SV", "256", "01-0C-CD-04-00-01", "01-0C-CD-04-00-00", "采样值"], ["3", "14:23:29.001", "发送", "MMS", "178", "192.168.1.10", "192.168.1.20", "Read Request"], ["4", "14:23:29.305", "接收", "MMS", "220", "192.168.1.20", "192.168.1.10", "Read Response"], ["5", "14:23:30.112", "发送", "GOOSE", "128", "01-0C-CD-01-00-02", "01-0C-CD-01-00-00", "保护动作"], ["6", "14:23:30.547", "接收", "SV", "256", "01-0C-CD-04-00-02", "01-0C-CD-04-00-00", "采样值"]]

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 8

        PageHeader {
            Layout.fillWidth: true
            title: qsTr("SCD Viewer / 报文监视")
            subtitle: qsTr("SCD / ICD / CID 文件解析、数据模型与协议分析")
            iconName: "document"
            AppButton {
                text: qsTr("打开文件")
                iconName: "folder"
                primary: true
            }
            AppButton {
                text: qsTr("保存视图")
                iconName: "save"
            }
        }

        SectionTabs {
            id: tabs
            Layout.fillWidth: true
            titles: [qsTr("SCD 结构"), qsTr("通信监视"), qsTr("报文解析"), qsTr("Hex 视图")]
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 10

            Panel {
                Layout.preferredWidth: 310
                Layout.fillHeight: true
                contentPadding: 12
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8
                    Label {
                        text: qsTr("SCD 结构树")
                        color: Theme.primaryText
                        font.pixelSize: 14
                        font.weight: Font.Bold
                    }
                    MockTree {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        rows: root.treeRows
                        selectedIndex: 6
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 10

                Panel {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 290
                    contentPadding: 0
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0
                        RowLayout {
                            Layout.fillWidth: true
                            Layout.margins: 11
                            Label {
                                text: qsTr("报文列表（共 256 条）")
                                color: Theme.primaryText
                                font.pixelSize: 14
                                font.weight: Font.Bold
                            }
                            Item {
                                Layout.fillWidth: true
                            }
                            ComboBox {
                                implicitWidth: 106
                                implicitHeight: 30
                                model: [qsTr("全部类型"), "GOOSE", "SV", "MMS"]
                                font.pixelSize: 10
                            }
                            TextField {
                                implicitWidth: 200
                                implicitHeight: 30
                                placeholderText: qsTr("搜索报文内容…")
                                font.pixelSize: 10
                                leftPadding: 28
                                background: Rectangle {
                                    radius: 5
                                    color: Theme.surface
                                    border.color: parent.activeFocus ? Theme.accent : Theme.border
                                }
                                AppIcon {
                                    anchors.left: parent.left
                                    anchors.leftMargin: 8
                                    anchors.verticalCenter: parent.verticalCenter
                                    name: "search"
                                    iconSize: 13
                                    iconColor: Theme.mutedText
                                }
                            }
                            Label {
                                text: qsTr("自动滚动")
                                color: Theme.secondaryText
                                font.pixelSize: 10
                            }
                            Switch {
                                checked: root.autoScroll
                                onToggled: root.autoScroll = checked
                            }
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 30
                            color: "#edf5ff"
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 8
                                Repeater {
                                    model: [["#", 28], ["时间", 88], ["方向", 58], ["类型", 58], ["长度", 52], ["源地址", 134], ["目的地址", 134], ["说明", 110]]
                                    Label {
                                        Layout.preferredWidth: modelData[1]
                                        text: modelData[0]
                                        color: Theme.secondaryText
                                        font.pixelSize: 9
                                        font.weight: Font.DemiBold
                                    }
                                }
                            }
                        }
                        Repeater {
                            model: root.messageRows
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 30
                                color: index % 2 ? "#fbfdff" : Theme.surface
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 8
                                    anchors.rightMargin: 8
                                    Repeater {
                                        model: modelData
                                        Label {
                                            Layout.preferredWidth: [28, 88, 58, 58, 52, 134, 134, 110][index]
                                            text: modelData
                                            color: index === 2 ? (modelData === "接收" ? Theme.success : Theme.accent) : Theme.secondaryText
                                            font.pixelSize: 9
                                            font.weight: index === 2 ? Font.DemiBold : Font.Normal
                                            elide: Text.ElideRight
                                        }
                                    }
                                }
                            }
                        }
                        Item {
                            Layout.fillHeight: true
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 10

                    Panel {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        contentPadding: 12
                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 8
                            RowLayout {
                                Layout.fillWidth: true
                                Label {
                                    text: qsTr("报文详情")
                                    color: Theme.secondaryText
                                    font.pixelSize: 11
                                }
                                Label {
                                    Layout.leftMargin: 18
                                    text: qsTr("协议解析")
                                    color: Theme.secondaryText
                                    font.pixelSize: 11
                                }
                                Label {
                                    Layout.leftMargin: 18
                                    text: qsTr("Hex 数据")
                                    color: Theme.accent
                                    font.pixelSize: 11
                                    font.weight: Font.DemiBold
                                }
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 1
                                color: Theme.border
                            }
                            Repeater {
                                model: [["0000", "61 88 01 0C CD 01 00 01 08 00 27 00 00 13 0A 00", "....'..........."], ["0010", "80 00 28 10 00 01 00 00 00 44 44 01 00 00 00 00", "..(......DD....."], ["0020", "00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00", "................"], ["0030", "00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00", "................"]]
                                RowLayout {
                                    Layout.fillWidth: true
                                    Label {
                                        Layout.preferredWidth: 42
                                        text: modelData[0]
                                        color: Theme.accent
                                        font.pixelSize: 9
                                        font.family: "Consolas"
                                    }
                                    Label {
                                        Layout.fillWidth: true
                                        text: modelData[1]
                                        color: Theme.secondaryText
                                        font.pixelSize: 9
                                        font.family: "Consolas"
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        Layout.preferredWidth: 92
                                        text: modelData[2]
                                        color: Theme.mutedText
                                        font.pixelSize: 9
                                        font.family: "Consolas"
                                        elide: Text.ElideRight
                                    }
                                }
                            }
                            Item {
                                Layout.fillHeight: true
                            }
                        }
                    }

                    Panel {
                        Layout.preferredWidth: 248
                        Layout.fillHeight: true
                        contentPadding: 12
                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 8
                            Label {
                                text: qsTr("报文信息")
                                color: Theme.primaryText
                                font.pixelSize: 14
                                font.weight: Font.Bold
                            }
                            Repeater {
                                model: [["协议类型", "GOOSE"], ["源地址", "01-0C-CD-01-00-01"], ["目的地址", "01-0C-CD-01-00-00"], ["长度", "128"], ["时间", "2026-09-05 14:23:28.123"]]
                                RowLayout {
                                    Layout.fillWidth: true
                                    Label {
                                        Layout.preferredWidth: 66
                                        text: modelData[0]
                                        color: Theme.secondaryText
                                        font.pixelSize: 10
                                    }
                                    Label {
                                        Layout.fillWidth: true
                                        text: modelData[1]
                                        color: Theme.secondaryText
                                        font.pixelSize: 10
                                        elide: Text.ElideRight
                                    }
                                }
                            }
                            Item {
                                Layout.fillHeight: true
                            }
                        }
                    }
                }
            }
        }
    }
}
