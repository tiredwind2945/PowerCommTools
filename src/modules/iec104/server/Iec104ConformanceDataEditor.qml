import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

GridLayout {
    id: root
    property int typeId: 1
    readonly property bool singlePoint: typeId === 1 || typeId === 30
    readonly property bool doublePoint: typeId === 3 || typeId === 31
    readonly property bool timed: typeId === 30 || typeId === 31
    readonly property bool measurement: [9, 11, 13, 21].indexOf(typeId) >= 0
    readonly property bool overflowApplicable: !singlePoint && !doublePoint
        && typeId !== 15 && typeId !== 20 && typeId !== 21
    readonly property var options: ({
        typeId: typeId, ioa: Number(ioa.text),
        value: singlePoint ? singleValue.currentIndex : doublePoint ? doubleValue.currentIndex : Number(numberValue.text),
        count: count.value, sequence: sequence.currentIndex === 1,
        quality: typeId === 21 ? 0 : typeId === 15 ? Number(counterQuality.text)
            : (iv.checked ? 128 : 0) | (nt.checked ? 64 : 0) | (sb.checked ? 32 : 0)
                | (bl.checked ? 16 : 0) | (overflowApplicable && overflow.checked ? 1 : 0),
        test: testFlag.checked, "transient": transientFlag.checked,
        counterGroup: counterGroup.value,
        timestamp: timestamp.text, timeInvalid: timeInvalid.checked, summerTime: summerTime.checked
    })
    columns: 4
    columnSpacing: 12
    rowSpacing: 10
    onTypeIdChanged: {
        ioa.text = [9, 11, 13, 21].indexOf(typeId) >= 0 ? "0x004001" : "0x000001"
        numberValue.text = typeId === 9 || typeId === 21 ? "0.5" : typeId === 13 ? "112.5" : typeId === 5 ? "0" : "100"
    }
    Label { text: qsTr("信息地址 IOA"); color: Theme.secondaryText }
    AppTextField {
        id: ioa
        objectName: "le_104test_ioa"
        Layout.fillWidth: true
        text: "0x000001"
        placeholderText: qsTr("十进制或 0x 十六进制")
    }
    Label { text: "SQ"; color: Theme.secondaryText }
    AppComboBox { id: sequence; objectName: "cmb_104test_sq"; Layout.fillWidth: true; model: ["0", "1"] }
    Label { text: qsTr("测试值"); color: Theme.secondaryText }
    ColumnLayout {
        Layout.fillWidth: true
        AppComboBox {
            id: singleValue; objectName: "cmb_104test_status_value"
            Layout.fillWidth: true; visible: root.singlePoint
            model: [qsTr("0 · 分"), qsTr("1 · 合")]; currentIndex: 1
        }
        AppComboBox {
            id: doubleValue; objectName: "cmb_104test_double_value"
            Layout.fillWidth: true; visible: root.doublePoint
            model: [qsTr("0 · 中间态"), qsTr("1 · 分"), qsTr("2 · 合"), qsTr("3 · 不确定")]; currentIndex: 2
        }
        AppTextField {
            id: numberValue; objectName: "le_104test_measurement_value"
            Layout.fillWidth: true; visible: !root.singlePoint && !root.doublePoint; text: "100"
        }
    }
    Label { text: qsTr("对象数"); color: Theme.secondaryText }
    SpinBox { id: count; objectName: "spb_104test_count"; Layout.fillWidth: true; from: 1; to: 127; value: 1; editable: true }
    Label {
        Layout.columnSpan: 4; Layout.fillWidth: true
        text: root.typeId === 5 ? qsTr("步位置 -64…63；可设置瞬变位。")
            : root.typeId === 7 ? qsTr("32 位串：0…4294967295，也可输入 0x 十六进制。")
            : root.typeId === 15 ? qsTr("累计量：-2147483648…2147483647；BCR 为序号、进位、调整和无效位。")
            : root.typeId === 20 ? qsTr("成组单点：低 16 位为状态，高 16 位为变位检出。")
            : root.typeId === 9 || root.typeId === 21 ? qsTr("归一化值范围：-1…0.999969482421875。")
            : root.typeId === 11 ? qsTr("标度化值范围：-32768…32767（整数）。")
            : qsTr("自发上送 COT=3；总召返回已配置的类型、值、品质和时标。")
        color: Theme.secondaryText; wrapMode: Text.Wrap; font.pixelSize: Theme.fontSmall
    }
    Flow {
        Layout.columnSpan: 4; Layout.fillWidth: true
        spacing: 10
        AppCheckBox { id: iv; text: "IV"; visible: root.typeId !== 21 && root.typeId !== 15 }
        AppCheckBox { id: nt; text: "NT"; visible: root.typeId !== 21 && root.typeId !== 15 }
        AppCheckBox { id: sb; text: "SB"; visible: root.typeId !== 21 && root.typeId !== 15 }
        AppCheckBox { id: bl; text: "BL"; visible: root.typeId !== 21 && root.typeId !== 15 }
        AppCheckBox {
            id: overflow
            objectName: "chk_104test_overflow"
            text: "OV"
            visible: root.overflowApplicable
        }
        AppCheckBox { id: testFlag; objectName: "chk_104test_test"; text: "TEST" }
        AppCheckBox { id: transientFlag; text: qsTr("瞬变位"); visible: root.typeId === 5 }
        Label { text: "BCR"; visible: root.typeId === 15; color: Theme.secondaryText }
        AppTextField { id: counterQuality; width: 100; text: "0"; visible: root.typeId === 15; placeholderText: "0…255" }
        Label { text: qsTr("电能组"); visible: root.typeId === 15; color: Theme.secondaryText }
        SpinBox { id: counterGroup; from: 1; to: 4; value: 1; visible: root.typeId === 15 }
    }
    Label { text: "CP56Time2a"; visible: root.timed; color: Theme.secondaryText }
    AppTextField {
        id: timestamp; Layout.columnSpan: 3; Layout.fillWidth: true; visible: root.timed
        placeholderText: qsTr("留空使用本机时间；或 2026-09-21T12:30:00.000")
    }
    RowLayout {
        Layout.columnSpan: 4; visible: root.timed
        AppCheckBox { id: timeInvalid; text: qsTr("时间无效 IV") }
        AppCheckBox { id: summerTime; text: qsTr("夏令时 SU") }
    }
    Label {
        Layout.columnSpan: 4; Layout.fillWidth: true
        text: qsTr("多对象使用连续 IOA 和相同值；单帧最大 249 字节。缓存遥信事件可选择原事件时标并设置 NT=1 后上送。")
        color: Theme.secondaryText; wrapMode: Text.Wrap; font.pixelSize: Theme.fontSmall
    }
}
