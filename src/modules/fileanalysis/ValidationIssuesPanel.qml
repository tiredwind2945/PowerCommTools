pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.FileAnalysis
import PowerComm.Controls

Item {
    id: root
    required property var controller
    property bool opened: false
    readonly property var severityValues: ["", "error", "warning", "info"]
    visible: opened
    z: 1000

    function open() {
        severityFilter.currentIndex = 0
        issueSearch.clear()
        root.controller.setValidationSeverityFilter("")
        root.controller.setValidationTextFilter("")
        opened = true
    }

    function close() {
        opened = false
    }

    function severityColor(severity) {
        if (severity === "error")
            return Theme.danger
        if (severity === "warning")
            return Theme.warning
        if (severity === "success")
            return Theme.success
        return Theme.accent
    }

    Rectangle {
        anchors.fill: parent
        color: "#520b2346"
        MouseArea {
            anchors.fill: parent
            onClicked: root.close()
        }
    }

    Rectangle {
        id: panel
        objectName: "pnl_fileanalysis_validation"
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        width: Math.min(root.width, 640, Math.max(500, root.width * 0.44))
        clip: true
        color: Theme.surface
        border.color: Theme.border

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 16
            spacing: 12

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Rectangle {
                    Layout.preferredWidth: 40
                    Layout.preferredHeight: 40
                    radius: 10
                    color: Theme.accentSoft
                    ModernIcon {
                        anchors.centerIn: parent
                        name: "check"
                        iconSize: 22
                        iconColor: Theme.accent
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    spacing: 1
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        text: qsTr("文件校验结果")
                        color: Theme.primaryText
                        font.pixelSize: 20
                        font.weight: Font.Bold
                    }
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        text: qsTr("筛选问题并定位到对应模型节点或数据记录")
                        color: Theme.secondaryText
                        font.pixelSize: 13
                    }
                }

                AppToolButton {
                    objectName: "btn_validation_close"
                    Layout.preferredWidth: 34
                    Layout.preferredHeight: 34
                    text: "×"
                    font.pixelSize: 20
                    onClicked: root.close()
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: [
                        { "label": qsTr("错误"), "value": root.controller.validationSummary.errorCount || 0, "severity": "error" },
                        { "label": qsTr("警告"), "value": root.controller.validationSummary.warningCount || 0, "severity": "warning" },
                        { "label": qsTr("提示"), "value": root.controller.validationSummary.infoCount || 0, "severity": "info" }
                    ]
                    Rectangle {
                        id: summaryCard
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        Layout.preferredHeight: 64
                        radius: 9
                        color: summaryCard.modelData.severity === "error" ? Theme.dangerSoft
                               : summaryCard.modelData.severity === "warning" ? Theme.warningSoft
                                                                              : Theme.accentSoft
                        border.color: summaryCard.modelData.severity === "error" ? Theme.dangerBorder
                                      : summaryCard.modelData.severity === "warning" ? Theme.warningBorder
                                                                                     : Theme.chipBorder
                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 11
                            ModernIcon {
                                name: summaryCard.modelData.severity === "info" ? "document" : "alert"
                                iconSize: 19
                                iconColor: root.severityColor(summaryCard.modelData.severity)
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 0
                                Label {
                                    Layout.fillWidth: true
                                    wrapMode: Text.Wrap
                                    text: summaryCard.modelData.label
                                    color: Theme.secondaryText
                                    font.pixelSize: 12
                                }
                                Label {
                                    text: summaryCard.modelData.value
                                    color: root.severityColor(summaryCard.modelData.severity)
                                    font.pixelSize: 20
                                    font.weight: Font.Bold
                                }
                            }
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                AppTextField {
                    id: issueSearch
                    objectName: "le_validation_search"
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    implicitHeight: 36
                    leftPadding: 32
                    placeholderText: qsTr("搜索规则、对象或问题描述…")
                    font.pixelSize: 13
                    onTextChanged: root.controller.setValidationTextFilter(text)
                    background: Rectangle {
                        radius: Theme.radiusSmall
                        color: Theme.surface
                        border.color: parent.activeFocus ? Theme.accent : Theme.border
                    }
                    ModernIcon {
                        anchors.left: parent.left
                        anchors.leftMargin: 9
                        anchors.verticalCenter: parent.verticalCenter
                        name: "search"
                        iconSize: 15
                        iconColor: Theme.mutedText
                    }
                }

                AppComboBox {
                    id: severityFilter
                    objectName: "cmb_validation_severity"
                    Layout.preferredWidth: 144
                    implicitHeight: 36
                    model: [qsTr("全部级别"), qsTr("错误"), qsTr("警告"), qsTr("提示")]
                    font.pixelSize: 13
                    onActivated: root.controller.setValidationSeverityFilter(
                                     root.severityValues[currentIndex])
                }
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("共显示 %1 个校验条目").arg(root.controller.validationModel.count)
                color: Theme.secondaryText
                font.pixelSize: 13
            }

            ListView {
                id: issueList
                objectName: "lsv_validation_issues"
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 8
                model: root.controller.validationModel
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }

                delegate: Rectangle {
                    id: issueDelegate
                    required property int index
                    required property string severity
                    required property string severityLabel
                    required property string category
                    required property string code
                    required property string title
                    required property string description
                    required property string issueObject
                    required property string suggestion
                    required property string location
                    required property bool locatable
                    width: ListView.view.width
                    height: Math.max(116, issueText.implicitHeight + 20)
                    radius: 9
                    color: issueMouse.containsMouse ? Theme.windowBackground : Theme.surfaceMuted
                    border.color: issueMouse.containsMouse ? Theme.chipBorder : Theme.border

                    Rectangle {
                        anchors.left: parent.left
                        anchors.top: parent.top
                        anchors.bottom: parent.bottom
                        width: 4
                        radius: 2
                        color: root.severityColor(issueDelegate.severity)
                    }

                    ColumnLayout {
                        id: issueText
                        anchors.left: parent.left
                        anchors.right: locateButton.left
                        anchors.top: parent.top
                        anchors.leftMargin: 14
                        anchors.rightMargin: 12
                        anchors.topMargin: 10
                        spacing: 4

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 7
                            Label {
                                text: issueDelegate.code || issueDelegate.category
                                color: root.severityColor(issueDelegate.severity)
                                font.pixelSize: 12
                                font.weight: Font.DemiBold
                            }
                            Label {
                                Layout.fillWidth: true
                                text: issueDelegate.title
                                color: Theme.primaryText
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                                Layout.minimumWidth: 0
                                wrapMode: Text.Wrap
                            }
                            Label {
                                text: issueDelegate.severityLabel
                                color: root.severityColor(issueDelegate.severity)
                                font.pixelSize: 12
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: issueDelegate.description
                            color: Theme.secondaryText
                            font.pixelSize: 13
                            wrapMode: Text.Wrap
                        }
                        Label {
                            Layout.fillWidth: true
                            text: issueDelegate.issueObject.length > 0
                                  ? qsTr("对象：%1").arg(issueDelegate.issueObject)
                                  : qsTr("对象：当前文件")
                            color: Theme.mutedText
                            font.pixelSize: 12
                            wrapMode: Text.Wrap
                        }
                        Label {
                            Layout.fillWidth: true
                            text: issueDelegate.suggestion.length > 0
                                  ? qsTr("建议：%1").arg(issueDelegate.suggestion)
                                  : qsTr("建议：结合规则说明检查源文件")
                            color: Theme.secondaryText
                            font.pixelSize: 12
                            wrapMode: Text.Wrap
                        }
                    }

                    AppButton {
                        id: locateButton
                        objectName: "btn_validation_locate_" + issueDelegate.index
                        anchors.right: parent.right
                        anchors.rightMargin: 10
                        anchors.verticalCenter: parent.verticalCenter
                        text: issueDelegate.locatable ? qsTr("定位") : qsTr("仅提示")
                        subtle: true
                        enabled: issueDelegate.locatable
                        onClicked: {
                            if (root.controller.locateValidationIssue(issueDelegate.index))
                                root.close()
                        }
                    }

                    MouseArea {
                        id: issueMouse
                        anchors.left: parent.left
                        anchors.right: locateButton.left
                        anchors.rightMargin: 6
                        anchors.top: parent.top
                        anchors.bottom: parent.bottom
                        hoverEnabled: true
                        onDoubleClicked: {
                            if (issueDelegate.locatable
                                    && root.controller.locateValidationIssue(issueDelegate.index)) {
                                root.close()
                            }
                        }
                    }
                }
            }

            Label {
                visible: root.controller.validationModel.count === 0
                Layout.alignment: Qt.AlignCenter
                text: qsTr("当前筛选没有校验条目")
                color: Theme.mutedText
                font.pixelSize: 14
                padding: 20
            }
        }
    }
}
