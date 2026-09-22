import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services

ColumnLayout {
    id: root

    required property var controller
    property int typeId: 45
    property real commandIoa: 0
    property real initialFeedbackIoa: 0
    property real initialValue: 0

    objectName: "pnl_104test_feedback"
    spacing: 6

    readonly property bool remoteControl: typeId === 45
    readonly property bool configured: controller.conformanceFeedbackConfigured
        && controller.conformanceFeedbackIoa === Math.round(initialFeedbackIoa)
    readonly property bool submitted: configured && controller.conformanceFeedbackSubmitted
    readonly property real feedbackValue: configured
        ? controller.conformanceFeedbackValue : initialValue
    readonly property int feedbackQuality: configured
        ? controller.conformanceFeedbackQuality : 0x80
    readonly property int feedbackIoa: configured
        ? controller.conformanceFeedbackIoa : Math.round(initialFeedbackIoa)

    function ioaText(value) {
        const number = Math.max(0, Math.round(Number(value)))
        return "0x" + number.toString(16).toUpperCase().padStart(6, "0")
    }

    function numericText(value) {
        return Number(value).toFixed(6).replace(/\.?0+$/, "")
    }

    function valueText() {
        return remoteControl ? (feedbackValue !== 0 ? qsTr("合") : qsTr("分"))
            : numericText(feedbackValue)
    }

    function qualityText() {
        if ((feedbackQuality & 0x80) !== 0)
            return qsTr("IV · 无效")
        if (feedbackQuality === 0)
            return qsTr("品质正常")
        return qsTr("品质 0x%1").arg(feedbackQuality.toString(16).toUpperCase().padStart(2, "0"))
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 58
        radius: Theme.radiusSmall
        color: root.submitted ? Theme.successSoft : Theme.surfaceMuted
        border.color: root.submitted ? Theme.successBorder : Theme.divider

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            spacing: 12

            ColumnLayout {
                Layout.minimumWidth: 145
                spacing: 3
                Label {
                    text: root.remoteControl ? qsTr("当前遥信反馈") : qsTr("当前遥测反馈")
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                }
                RowLayout {
                    spacing: 7
                    Label {
                        objectName: "lbl_104test_feedback_value"
                        text: root.valueText()
                        color: root.submitted ? Theme.successText : Theme.primaryText
                        font.pixelSize: Theme.fontSection
                        font.weight: Font.DemiBold
                    }
                    Rectangle {
                        visible: root.remoteControl
                        implicitWidth: 22
                        implicitHeight: 22
                        radius: 11
                        color: Theme.surface
                        Label {
                            anchors.centerIn: parent
                            text: root.feedbackValue !== 0 ? "1" : "0"
                            color: root.submitted ? Theme.successText : Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                            font.weight: Font.DemiBold
                        }
                    }
                }
            }

            Rectangle {
                Layout.preferredWidth: 1
                Layout.preferredHeight: 30
                color: Theme.divider
            }

            RowLayout {
                Layout.minimumWidth: 92
                spacing: 6
                Rectangle {
                    implicitWidth: 7
                    implicitHeight: 7
                    radius: 4
                    color: root.feedbackQuality === 0 ? Theme.success : Theme.mutedText
                }
                Label {
                    text: root.qualityText()
                    color: root.feedbackQuality === 0 ? Theme.successText : Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                }
            }

            ColumnLayout {
                Layout.minimumWidth: 112
                spacing: 2
                Label { text: "IOA"; color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                Label {
                    text: root.ioaText(root.feedbackIoa)
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontSmall
                    font.family: "Consolas"
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Label { text: qsTr("上送类型"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                Label {
                    text: (root.remoteControl ? "M_SP_NA_1" : "M_ME_NC_1") + " · COT=3"
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontSmall
                    font.family: "Consolas"
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }

            ColumnLayout {
                Layout.minimumWidth: 96
                spacing: 2
                Label {
                    text: root.submitted ? controller.conformanceFeedbackUpdatedAt : "—"
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontSmall
                    font.family: "Consolas"
                    Layout.alignment: Qt.AlignRight
                }
                Label {
                    text: root.submitted ? qsTr("已自发上送")
                        : controller.running ? qsTr("等待主站执行") : qsTr("尚未上送")
                    color: root.submitted ? Theme.successText : Theme.mutedText
                    font.pixelSize: Theme.fontSmall
                    Layout.alignment: Qt.AlignRight
                }
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.leftMargin: 2
        spacing: 7

        Label { text: root.remoteControl ? qsTr("最近遥控") : qsTr("最近遥调"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
        Label {
            text: root.submitted
                ? root.remoteControl ? (root.feedbackValue !== 0 ? qsTr("控合（1）") : qsTr("控分（0）"))
                    : root.numericText(root.feedbackValue)
                : qsTr("暂无")
            color: root.submitted ? Theme.primaryText : Theme.mutedText
            font.pixelSize: Theme.fontSmall
            font.weight: root.submitted ? Font.DemiBold : Font.Normal
        }
        Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: 14; color: Theme.divider }
        Label { text: qsTr("映射"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
        Label {
            text: root.ioaText(root.commandIoa) + " → " + root.ioaText(root.feedbackIoa)
            color: Theme.primaryText
            font.pixelSize: Theme.fontSmall
            font.family: "Consolas"
        }
        Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: 14; color: Theme.divider }
        Repeater {
            model: [qsTr("预置确认"), qsTr("执行成功"), qsTr("反馈已更新")]
            delegate: RowLayout {
                required property int index
                required property string modelData
                spacing: 5
                Label {
                    text: modelData
                    color: root.submitted ? Theme.successText : Theme.mutedText
                    font.pixelSize: Theme.fontSmall
                    font.weight: root.submitted ? Font.DemiBold : Font.Normal
                }
                ModernIcon {
                    visible: index < 2
                    name: "chevron"
                    iconSize: 11
                    iconColor: Theme.mutedText
                }
            }
        }
        Item { Layout.fillWidth: true }
        Label {
            text: root.submitted ? qsTr("可在通信日志查看关联报文") : qsTr("开始监听时自动配置受检点")
            color: Theme.secondaryText
            font.pixelSize: Theme.fontSmall
        }
    }
}
