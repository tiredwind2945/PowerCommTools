import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.IEC104

// 服务端点表赋值弹窗：模拟装置改变点值，可选立即以 COT=3 变位上送（可分测试位）。
// 控制点可关联已有的遥信/遥测；赋值写入当前关联的反馈点。
AppDialog {
    id: root
    objectName: "dlg_104srv_assign"
    required property var targetController

    // 四遥类型编号与控制器/模型一致：1 遥信、2 遥测、3 遥控、4 遥调。
    readonly property bool isStatusPoint: pointType === 1 || pointType === 3
    readonly property bool isControlPoint: pointType === 3 || pointType === 4
    /// 品质描述词（QDS）可选值，与 Iec104Shared::qualityFlagText 的位定义一致。
    readonly property var qualityCodes: [0, 128, 64, 32, 16, 1]

    property int pointIoa: 0
    property string pointIoaText: ""
    property int pointType: 1
    property string pointName: ""
    property string pointUnit: ""
    property string pointValueText: ""
    property string pointQualityText: ""
    property bool pointStatusValue: false
    property string applyError: ""
    property var feedback: ({})
    property bool choosingFeedback: false
    property int selectedFeedbackIoa: 0

    function refreshFeedback() {
        feedback = targetController.feedbackMapping(pointIoa)
        if (feedback.valid) {
            if (isStatusPoint)
                statusField.currentIndex = Number(feedback.value) === 0 ? 0 : 1
            else
                measurementField.text = String(feedback.value)
        }
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    implicitWidth: 460
    modal: true
    title: qsTr("点位赋值")

    function canOpenForPoint(row) {
        return Boolean(row) && row.pointType !== 5
            && (!targetController.simulationActive || row.pointType > 2)
    }

    /// 以点表委托或右键菜单的命中项为上下文打开。
    function openForPoint(row) {
        if (!canOpenForPoint(row))
            return false
        pointIoa = row.ioa
        pointIoaText = row.ioaText
        pointType = row.pointType
        pointName = row.pointName
        pointUnit = row.unit
        pointValueText = row.pointValue
        pointQualityText = row.qualityText
        pointStatusValue = row.valueOn === true
        applyError = ""
        choosingFeedback = false
        selectedFeedbackIoa = 0
        feedback = targetController.feedbackMapping(pointIoa)
        feedbackSearch.text = ""
        statusField.currentIndex = pointStatusValue ? 1 : 0
        measurementField.text = isStatusPoint ? "" : String(row.pointValue)
        spontaneousField.checked = true
        qualityField.currentIndex = 0
        open()
        return true
    }

    function apply() {
        applyError = ""
        if (!isStatusPoint) {
            const text = measurementField.text.trim()
            if (text.length === 0 || isNaN(Number(text))) {
                applyError = qsTr("请输入有效的点值。")
                return
            }
        }
        const quality = qualityCodes[qualityField.currentIndex]
        const ok = isStatusPoint
            ? targetController.assignStatusValue(pointIoa, statusField.currentIndex === 1,
                                                 quality, spontaneousField.checked,
                                                 testField.checked)
            : targetController.assignMeasurementValue(pointIoa, Number(measurementField.text),
                                                      quality, spontaneousField.checked,
                                                      testField.checked)
        if (ok)
            close()
        else
            applyError = targetController.errorText
    }

    contentItem: ColumnLayout {
        spacing: 10
        RowLayout {
            Layout.fillWidth: true
            Label {
                Layout.fillWidth: true
                text: root.pointName.length > 0 ? root.pointName : qsTr("未命名点")
                color: Theme.primaryText
                font.pixelSize: Theme.fontBody
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            Label {
                text: root.targetController.pointTypeText(root.pointType)
                color: Theme.accent
                font.pixelSize: Theme.fontSmall
            }
        }
        Label {
            Layout.fillWidth: true
            text: qsTr("IOA %1（十进制 %2） · 当前值 %3 · 质量 %4")
                .arg(root.pointIoaText).arg(root.pointIoa)
                .arg(root.pointValueText).arg(root.pointQualityText)
            color: Theme.secondaryText
            font.pixelSize: Theme.fontSmall
            elide: Text.ElideRight
        }
        Label {
            Layout.fillWidth: true
            visible: root.isControlPoint
            text: qsTr("赋值写入当前关联的反馈点；遥控执行成功时也更新该反馈点。")
            color: Theme.mutedText
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
        }
        ColumnLayout {
            Layout.fillWidth: true
            visible: root.isControlPoint
            spacing: 6
            Label {
                text: qsTr("反馈关联")
                color: Theme.secondaryText
                font.pixelSize: Theme.fontBody
            }
            Label {
                objectName: "lbl_104srv_feedback_mapping"
                Layout.fillWidth: true
                text: !root.feedback.valid ? qsTr("关联点无效，请重新选择")
                    : root.feedback.configured
                      ? qsTr("%1 · 点号 %2 · %3").arg(root.feedback.ioaText)
                            .arg(root.feedback.pointNo >= 0 ? root.feedback.pointNo : "—")
                            .arg(root.feedback.name)
                      : qsTr("默认使用命令的同一 IOA：%1").arg(root.feedback.ioaText || "")
                color: Theme.primaryText
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.Wrap
            }
            RowLayout {
                AppButton {
                    objectName: "btn_104srv_feedback_choose"
                    text: root.choosingFeedback ? qsTr("收起") : qsTr("选择反馈点")
                    compact: true
                    onClicked: {
                        root.choosingFeedback = !root.choosingFeedback
                        if (root.choosingFeedback)
                            root.targetController.searchFeedbackPoints(root.pointIoa, feedbackSearch.text)
                    }
                }
                AppButton {
                    objectName: "btn_104srv_feedback_default"
                    text: qsTr("恢复同 IOA")
                    compact: true
                    enabled: root.feedback.configured === true
                    onClicked: {
                        if (root.targetController.setFeedbackMapping(root.pointIoa, 0)) {
                            root.refreshFeedback()
                            root.choosingFeedback = false
                            root.applyError = ""
                        } else root.applyError = root.targetController.errorText
                    }
                }
            }
            AppTextField {
                id: feedbackSearch
                objectName: "le_104srv_feedback_search"
                Layout.fillWidth: true
                visible: root.choosingFeedback
                placeholderText: qsTr("搜索点号、IOA 或名称")
                onTextChanged: if (root.choosingFeedback) {
                    root.selectedFeedbackIoa = 0
                    root.targetController.searchFeedbackPoints(root.pointIoa, text)
                }
            }
            ListView {
                id: feedbackList
                objectName: "lsv_104srv_feedback_points"
                Layout.fillWidth: true
                Layout.preferredHeight: root.choosingFeedback ? 150 : 0
                visible: root.choosingFeedback
                clip: true
                model: root.targetController.feedbackPointModel
                ScrollBar.vertical: ScrollBar { }
                delegate: ItemDelegate {
                    objectName: "btn_104srv_feedback_candidate"
                    required property int ioa
                    required property string ioaText
                    required property int pointNo
                    required property string pointName
                    width: feedbackList.width
                    text: (pointNo >= 0 ? qsTr("点号 %1 · ").arg(pointNo) : "")
                          + ioaText + " · " + pointName
                    highlighted: ioa === root.selectedFeedbackIoa
                    onClicked: root.selectedFeedbackIoa = ioa
                }
            }
            RowLayout {
                visible: root.choosingFeedback
                Label {
                    Layout.fillWidth: true
                    text: root.selectedFeedbackIoa ? qsTr("已选择 IOA %1").arg(root.selectedFeedbackIoa)
                                                   : qsTr("请选择反馈点")
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                }
                AppButton {
                    objectName: "btn_104srv_feedback_save"
                    text: qsTr("保存关联")
                    compact: true
                    enabled: root.selectedFeedbackIoa > 0
                    onClicked: {
                        if (root.targetController.setFeedbackMapping(root.pointIoa, root.selectedFeedbackIoa)) {
                            root.refreshFeedback()
                            root.choosingFeedback = false
                            root.applyError = ""
                        } else root.applyError = root.targetController.errorText
                    }
                }
            }
            Label {
                Layout.fillWidth: true
                text: qsTr("关联单独保存；更改关联会取消该遥控已完成的预置。")
                color: Theme.mutedText
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.Wrap
            }
        }
        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.divider }
        RowLayout {
            Layout.fillWidth: true
            visible: root.isStatusPoint
            Label { Layout.preferredWidth: 76; text: qsTr("点值"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
            AppComboBox {
                id: statusField
                objectName: "cbb_104srv_assign_value"
                Layout.fillWidth: true
                translationContext: "Iec104ServerAssignDialog"
                model: [QT_TR_NOOP("分"), QT_TR_NOOP("合")]
            }
        }
        FormField {
            id: measurementField
            objectName: "le_104srv_assign_measurement"
            Layout.fillWidth: true
            visible: !root.isStatusPoint
            label: qsTr("点值")
            suffix: root.pointUnit
            // 量程与短浮点一致：控制器兜底拦截窄化溢出，这里挡住明显越界输入。
            validator: DoubleValidator {
                notation: DoubleValidator.StandardNotation
                bottom: -3.4e38
                top: 3.4e38
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Label { Layout.preferredWidth: 76; text: qsTr("质量"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
            AppComboBox {
                id: qualityField
                objectName: "cbb_104srv_assign_quality"
                Layout.fillWidth: true
                translationContext: "Iec104ServerAssignDialog"
                model: [QT_TR_NOOP("有效"), QT_TR_NOOP("无效"), QT_TR_NOOP("非当前值"),
                        QT_TR_NOOP("被替代"), QT_TR_NOOP("被封锁"), QT_TR_NOOP("溢出")]
            }
        }
        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.divider }
        AppCheckBox {
            id: spontaneousField
            objectName: "chk_104srv_assign_spontaneous"
            text: qsTr("立即变位上送（COT=3）")
            checked: true
        }
        Label {
            Layout.fillWidth: true
            text: qsTr("不勾选时只更新总召数据源，主站下次总召才看到该值。")
            color: Theme.mutedText
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
        }
        AppCheckBox {
            id: testField
            objectName: "chk_104srv_assign_test"
            text: qsTr("测试位（T=1）")
            enabled: spontaneousField.checked && !root.targetController.simulationActive
            checked: root.targetController.testSubmission
            onToggled: root.targetController.testSubmission = checked
            ToolTip.visible: hovered
            ToolTip.delay: 400
            ToolTip.text: qsTr("本次立即变位在 COT 中置测试位 T=1；主站可能按测试数据处理而不写入实时库。")
        }
        Iec104ErrorLabel { message: root.applyError }
    }

    footer: DialogButtonBox {
        padding: 12
        spacing: 8
        alignment: Qt.AlignRight
        background: Rectangle { color: "transparent" }
        AppButton {
            objectName: "btn_104srv_assign_cancel"
            text: qsTr("取消")
            DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
            onClicked: root.close()
        }
        AppButton {
            objectName: "btn_104srv_assign_apply"
            primary: true
            text: qsTr("确定")
            DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
            onClicked: root.apply()
        }
    }
}
