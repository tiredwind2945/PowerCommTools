import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools

Item {
    id: root

    readonly property var treeRows: [[0, "substation", true, "cube"], [1, "IED (IED1)", true, "computer"], [2, "LD0", true, "folder"], [3, "LLN0", false, "document"], [3, "LPHD1", false, "document"], [3, "Pbay1", true, "folder"], [4, "XCBR1", false, "document"], [4, "XSWI1", false, "document"], [4, "MMXU1", false, "document"], [4, "PTOC1", false, "document"], [4, "PDIS1", false, "document"], [4, "GGIO1", false, "document"], [3, "bay2", false, "folder"], [3, "bay3", false, "folder"], [1, "IED2", false, "computer"], [1, "IED3", false, "computer"]]
    readonly property var reportRows: [["1", "RPT001", "BRCB1", "DataSet1", "dchg", "good", "20:14:20"], ["2", "RPT002", "BRCB2", "DataSet2", "qchg", "good", "20:14:21"], ["3", "RPT003", "URCB1", "DataSet3", "period", "good", "20:14:22"], ["4", "RPT004", "URCB2", "DataSet4", "gi", "good", "20:14:22"], ["5", "RPT005", "BRCB3", "DataSet5", "dchg", "good", "20:14:24"], ["6", "RPT006", "URCB3", "DataSet6", "period", "good", "20:14:25"]]

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 8

        PageHeader {
            Layout.fillWidth: true
            title: qsTr("IEC61850 模型浏览")
            subtitle: qsTr("IEC 61850 变电站自动化模型浏览、数据解析和 Report 订阅 / 监视分析")
            iconName: "cube"
            AppButton {
                text: qsTr("导入 SCD")
                iconName: "download"
            }
            AppButton {
                text: qsTr("导出模型")
                iconName: "upload"
            }
            AppButton {
                text: qsTr("生成 Report")
                iconName: "report"
                primary: true
            }
        }

        SectionTabs {
            id: tabs
            Layout.fillWidth: true
            titles: [qsTr("模型浏览"), qsTr("数据集"), "RCA / RCB", qsTr("报告 (Report)"), qsTr("数据模拟")]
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
                        text: qsTr("模型树")
                        color: Theme.primaryText
                        font.pixelSize: 14
                        font.weight: Font.Bold
                    }
                    MockTree {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        rows: root.treeRows
                        searchPlaceholder: qsTr("搜索 LN、DO、节点…")
                        selectedIndex: 6
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    Layout.minimumHeight: 310
                    Layout.preferredHeight: 310
                    Layout.maximumHeight: 310
                    spacing: 10

                    Panel {
                        Layout.preferredWidth: 300
                        Layout.fillHeight: true
                        contentPadding: 12
                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 8
                            Label {
                                text: qsTr("数据对象属性")
                                color: Theme.primaryText
                                font.pixelSize: 14
                                font.weight: Font.Bold
                            }
                            Repeater {
                                model: [["名称", "XCBR1"], ["完整路径", "IED1/LD0/bay1/XCBR1"], ["描述", "Circuit breaker"], ["类", "LN (Logical Node)"], ["实例", "1"], ["SCL 引用", "#XCBR1"], ["配置版本", "2026-09-05 20:14:23"]]
                                Item {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 30
                                    FormField {
                                        anchors.fill: parent
                                        label: modelData[0]
                                        text: modelData[1]
                                        readOnly: true
                                    }
                                }
                            }
                            Item {
                                Layout.fillHeight: true
                            }
                        }
                    }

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
                                    text: qsTr("属性")
                                    color: Theme.accent
                                    font.pixelSize: 12
                                    font.weight: Font.DemiBold
                                }
                                Label {
                                    Layout.leftMargin: 24
                                    text: qsTr("数据集")
                                    color: Theme.mutedText
                                    font.pixelSize: 12
                                }
                                Label {
                                    Layout.leftMargin: 24
                                    text: qsTr("报告控制块")
                                    color: Theme.mutedText
                                    font.pixelSize: 12
                                }
                            }
                            PropertyTable {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                rows: [["LNClass", "XCBR"], ["lnType", "XCBRType"], ["inst", "1"], ["desc", "Circuit breaker"], ["lnNs", "http://www.iec.ch/61850/2003/SCL"], ["prefix", ""], ["writable", "true"], ["configRev", "2026-09-05"]]
                            }
                        }
                    }
                }

                Panel {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    contentPadding: 0
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0
                        Label {
                            Layout.margins: 12
                            text: qsTr("Report 报告列表（共 6 条）")
                            color: Theme.primaryText
                            font.pixelSize: 14
                            font.weight: Font.Bold
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 30
                            color: "#edf5ff"
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                Repeater {
                                    model: [["#", 30], ["报告 ID", 90], ["RCB 名称", 90], ["数据集", 100], ["触发条件", 90], ["状态", 70], ["时间", 120]]
                                    Label {
                                        Layout.preferredWidth: modelData[1]
                                        text: modelData[0]
                                        color: Theme.secondaryText
                                        font.pixelSize: 10
                                        font.weight: Font.DemiBold
                                    }
                                }
                            }
                        }
                        Repeater {
                            model: root.reportRows
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 29
                                color: index % 2 ? "#fbfdff" : Theme.surface
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 10
                                    anchors.rightMargin: 10
                                    Repeater {
                                        model: modelData
                                        Label {
                                            Layout.preferredWidth: [30, 90, 90, 100, 90, 70, 120][index]
                                            text: index === 5 ? "●  " + modelData : modelData
                                            color: index === 5 ? Theme.success : Theme.secondaryText
                                            font.pixelSize: 10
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
            }
        }
    }
}
