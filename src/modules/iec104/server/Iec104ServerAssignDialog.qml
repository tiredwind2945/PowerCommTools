import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.IEC104

// 服务端点表赋值弹窗：模拟装置改变点值，可选立即以 COT=3 变位上送（可分测试位）。
// 遥控/遥调行与同 IOA 的反馈点共用地址，赋值写入的是反馈点（遥信/遥测），
// 不修改控制允许项。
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

    parent: Overlay.overlay
    anchors.centerIn: parent
    implicitWidth: 460
    modal: true
    title: qsTr("点位赋值")

    /// 以命中行（点表委托或右键菜单的命中项）为上下文打开；非点行返回 false。
    function openForPoint(row) {
        if (!row)
            return false
        if (targetController.simulationActive && row.pointType <= 2)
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
            text: qsTr("遥控/遥调与同 IOA 的反馈点共用地址：赋值写入该反馈点，不影响控制允许项。")
            color: Theme.mutedText
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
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
