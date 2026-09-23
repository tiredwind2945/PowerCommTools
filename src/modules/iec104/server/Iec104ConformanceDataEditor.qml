import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

GridLayout {
    id: root
    objectName: "ctl_104test_data_editor"
    property int typeId: 1
    property bool ioaHex: true
    readonly property bool command: (typeId >= 45 && typeId <= 51)
        || (typeId >= 58 && typeId <= 64)
    readonly property int commandBaseType: typeId >= 58 && typeId <= 64 ? typeId - 13 : typeId
    readonly property bool singlePoint: typeId === 1 || typeId === 30
        || (command && commandBaseType === 45)
    readonly property bool doublePoint: typeId === 3 || typeId === 31
        || (command && commandBaseType === 46)
    readonly property bool timedMonitoring: typeId === 30 || typeId === 31
    readonly property bool timedCommand: command && typeId >= 58
    readonly property bool measurement: [9, 11, 13, 21].indexOf(typeId) >= 0
    readonly property bool overflowApplicable: !singlePoint && !doublePoint
        && typeId !== 15 && typeId !== 20 && typeId !== 21
    readonly property int defaultIoa: defaultIoaForType(typeId)
    readonly property real ioaValue: parseIoa(ioa.text)
    readonly property real lastIoa: ioaValue + count.value - 1
    readonly property bool ioaAddressValid: !isNaN(ioaValue)
        && ioaValue >= 0 && ioaValue <= 0xFFFFFF
    readonly property bool ioaValid: ioaAddressValid
        && (!command || ioaValue >= 1)
        && count.value >= 1 && count.value <= 127 && lastIoa <= 0xFFFFFF
    readonly property real feedbackIoaValue: parseHexIoa(feedbackIoa.text)
    readonly property bool feedbackIoaValid: !command
        || (!isNaN(feedbackIoaValue) && feedbackIoaValue >= 1
            && feedbackIoaValue <= 0xFFFFFF && feedbackIoaValue !== ioaValue)
    readonly property real numericValue: Number(numberValue.text)
    readonly property bool numericValuePresent: numberValue.text.trim().length > 0
        && !isNaN(numericValue) && isFinite(numericValue)
    readonly property bool commandValueValid: !command || singlePoint || doublePoint
        || (numericValuePresent
            && (commandBaseType !== 47 || (numericValue >= -64 && numericValue <= 63
                                           && Math.floor(numericValue) === numericValue))
            && (commandBaseType !== 48 || (numericValue >= -1
                                           && numericValue <= 0.999969482421875))
            && (commandBaseType !== 49 || (numericValue >= -32768 && numericValue <= 32767
                                           && Math.floor(numericValue) === numericValue))
            && (commandBaseType !== 51 || (numericValue >= 0 && numericValue <= 4294967295
                                           && Math.floor(numericValue) === numericValue)))
    readonly property bool valid: ioaValid && feedbackIoaValid && commandValueValid
    readonly property var options: ({
        typeId: typeId, ioa: ioaAddressValid ? ioaValue : -1,
        feedbackIoa: feedbackIoaValid ? feedbackIoaValue : -1,
        value: singlePoint ? singleValue.currentIndex : doublePoint ? doubleValue.currentIndex : numericValue,
        feedbackTypeId: feedbackTypeIdForType(typeId),
        requireSelect: commandBaseType === 51 ? false : commandMode.currentIndex === 0,
        qualifier: commandBaseType === 51 ? 0 : commandQualifier.value,
        count: command ? 1 : count.value, sequence: command ? false : sequence.currentIndex === 1,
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

    function normalizedIoaText(value) {
        const text = value.trim()
        return ioaHex && text.toLowerCase().indexOf("0x") === 0
            ? text.slice(2) : text
    }

    function defaultIoaForType(value) {
        const base = value >= 58 && value <= 64 ? value - 13 : value
        return base === 45 || base === 46 ? 0x006001
            : base === 47 ? 0x006101
            : base >= 48 && base <= 50 ? 0x006201
            : base === 51 ? 0x006301
            : [9, 11, 13, 21].indexOf(value) >= 0 ? 0x004001 : 0x000001
    }

    function parseIoa(value) {
        const text = normalizedIoaText(value)
        if (text.length === 0)
            return NaN
        const pattern = ioaHex ? /^[0-9a-fA-F]+$/ : /^[0-9]+$/
        if (!pattern.test(text))
            return NaN
        return parseInt(text, ioaHex ? 16 : 10)
    }

    function parseHexIoa(value) {
        let text = value.trim()
        if (text.toLowerCase().indexOf("0x") === 0)
            text = text.slice(2)
        if (text.length === 0 || !/^[0-9a-fA-F]+$/.test(text))
            return NaN
        return parseInt(text, 16)
    }

    function formatHex(value) {
        if (isNaN(value))
            return "—"
        return "0x" + ("000000" + Math.floor(value).toString(16).toUpperCase()).slice(-6)
    }

    function formatDecimal(value) {
        if (isNaN(value))
            return "—"
        return Math.floor(value).toLocaleString(Qt.locale("zh_CN"), "f", 0)
    }

    function setIoaValue(value) {
        ioa.text = ioaHex
            ? ("000000" + Math.floor(value).toString(16).toUpperCase()).slice(-6)
            : String(Math.floor(value))
    }

    function switchIoaBase(useHex) {
        if (ioaHex === useHex)
            return
        const value = ioaValue
        ioaHex = useHex
        if (!isNaN(value) && value >= 0 && value <= 0xFFFFFF)
            setIoaValue(value)
        else
            ioa.text = ""
    }

    function restoreDefaultIoa() {
        ioaHex = true
        setIoaValue(defaultIoa)
    }

    function restoreCommandDefaults() {
        ioaHex = true
        setIoaValue(defaultIoaForType(typeId))
        setFeedbackIoaValue(defaultFeedbackIoaForType(typeId))
        singleValue.currentIndex = 0
        doubleValue.currentIndex = commandBaseType === 46 ? 1 : 2
        numberValue.text = "0"
        commandMode.currentIndex = commandBaseType === 51 ? 1 : 0
        commandQualifier.value = 0
    }

    function defaultFeedbackIoaForType(value) {
        const feedbackType = feedbackTypeIdForType(value)
        return feedbackType === 1 || feedbackType === 3 ? 0x000001
            : feedbackType === 5 ? 0x002001 : 0x004001
    }

    function feedbackTypeIdForType(value) {
        const base = value >= 58 && value <= 64 ? value - 13 : value
        return base === 45 ? 1 : base === 46 ? 3 : base === 47 ? 5
            : base === 48 ? 9 : base === 49 ? 11 : base === 50 ? 13
            : base === 51 ? 7 : 0
    }

    function feedbackTypeCode(value) {
        const type = feedbackTypeIdForType(value)
        return type === 1 ? "M_SP_NA_1" : type === 3 ? "M_DP_NA_1"
            : type === 5 ? "M_ST_NA_1" : type === 7 ? "M_BO_NA_1"
            : type === 9 ? "M_ME_NA_1" : type === 11 ? "M_ME_NB_1"
            : type === 13 ? "M_ME_NC_1" : "—"
    }

    function commandKindText() {
        return commandBaseType === 45 ? qsTr("单点遥控命令 IOA")
            : commandBaseType === 46 ? qsTr("双点遥控命令 IOA")
            : commandBaseType === 47 ? qsTr("步调节命令 IOA")
            : commandBaseType === 51 ? qsTr("位串命令 IOA")
            : qsTr("遥调命令 IOA")
    }

    function setFeedbackIoaValue(value) {
        feedbackIoa.text = ("000000" + Math.floor(value).toString(16).toUpperCase()).slice(-6)
    }

    function ioaErrorText() {
        const text = normalizedIoaText(ioa.text)
        if (text.length === 0)
            return qsTr("请输入信息对象地址")
        if (isNaN(ioaValue))
            return ioaHex ? qsTr("仅支持十六进制字符 0–9、A–F")
                          : qsTr("仅支持十进制数字 0–9")
        if (!ioaAddressValid)
            return qsTr("地址须在 0–16,777,215 之间")
        return qsTr("连续对象地址超出 24 位范围")
    }

    onTypeIdChanged: {
        // 直接按新的 typeId 计算，避免依赖属性在同一变更通知内仍保留旧值。
        const baseType = typeId >= 58 && typeId <= 64 ? typeId - 13 : typeId
        const isCommand = (typeId >= 45 && typeId <= 51) || (typeId >= 58 && typeId <= 64)
        setIoaValue(defaultIoaForType(typeId))
        setFeedbackIoaValue(defaultFeedbackIoaForType(typeId))
        singleValue.currentIndex = isCommand && baseType === 45 ? 0 : 1
        doubleValue.currentIndex = isCommand && baseType === 46 ? 1 : 2
        numberValue.text = typeId === 9 || typeId === 21 ? "0.5"
            : typeId === 13 ? "112.5" : (typeId === 5 || isCommand) ? "0" : "100"
        commandMode.currentIndex = baseType === 51 ? 1 : 0
        commandQualifier.value = 0
    }

    Item {
        Layout.columnSpan: 4
        Layout.fillWidth: true
        implicitHeight: configurationLayout.implicitHeight + (root.command ? 20 : 10)

        Rectangle {
            anchors.fill: parent
            visible: root.command
            radius: Theme.radiusSmall
            color: Theme.surfaceBlue
            border.width: 1
            border.color: root.valid ? Theme.accent : Theme.dangerBorder
        }

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            y: configurationLayout.y + ioaHeader.y - 10
            height: parent.height - y
            visible: !root.command
            radius: Theme.radiusSmall
            color: Theme.surfaceMuted
            border.width: 1
            border.color: root.ioaValid ? Theme.successBorder : Theme.dangerBorder
        }

        GridLayout {
            id: configurationLayout
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: root.command ? 10 : 0
            columns: 3
            columnSpacing: 12
            rowSpacing: root.command ? 4 : 10

            RowLayout {
                id: ioaHeader
                Layout.row: root.command ? 0 : 2
                Layout.column: 0
                Layout.columnSpan: root.command ? 1 : 2
                Layout.fillWidth: true
                Layout.preferredWidth: root.command ? 540 : -1
                Layout.preferredHeight: Theme.controlHeight
                Layout.leftMargin: root.command ? 0 : 10
                Layout.topMargin: root.command ? 0 : 4
                spacing: 8

                Label {
                    text: root.command
                        ? root.commandKindText()
                        : qsTr("信息对象地址（IOA）")
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontSmall
                    font.weight: Font.DemiBold
                    verticalAlignment: Text.AlignVCenter
                }
                Rectangle {
                    Layout.preferredWidth: 58
                    Layout.preferredHeight: 20
                    radius: 10
                    color: Theme.accentSoft
                    Label {
                        anchors.centerIn: parent
                        text: qsTr("24 位地址")
                        color: Theme.accentDark
                        font.pixelSize: Theme.fontSmall
                    }
                }
                Item { Layout.fillWidth: true }
            }

            Label {
                Layout.row: 0
                Layout.column: 1
                Layout.fillWidth: true
                Layout.preferredWidth: 180
                Layout.preferredHeight: Theme.controlHeight
                Layout.topMargin: root.command ? 0 : 4
                visible: root.command
                text: root.feedbackTypeIdForType(root.typeId) === 1
                      || root.feedbackTypeIdForType(root.typeId) === 3
                    ? qsTr("遥信反馈 IOA") : qsTr("遥测反馈 IOA")
                color: Theme.primaryText
                font.pixelSize: Theme.fontSmall
                font.weight: Font.DemiBold
                verticalAlignment: Text.AlignVCenter
            }

            RowLayout {
                Layout.row: root.command ? 0 : 2
                Layout.column: 2
                Layout.fillWidth: true
                Layout.preferredWidth: 180
                Layout.preferredHeight: Theme.controlHeight
                spacing: 8

                Label {
                    visible: root.command
                    text: qsTr("初始反馈值")
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                    verticalAlignment: Text.AlignVCenter
                }
                Item { Layout.fillWidth: true }
                AppButton {
                    objectName: "btn_104test_ioa_restore"
                    text: qsTr("恢复默认")
                    compact: true
                    subtle: true
                    Accessible.name: qsTr("恢复当前卡片默认值")
                    onClicked: {
                        if (root.command)
                            root.restoreCommandDefaults()
                        else
                            root.restoreDefaultIoa()
                    }
                }
                Item {
                    visible: !root.command
                    Layout.preferredWidth: 10
                    Layout.fillHeight: true
                }
            }

            Label {
                Layout.row: 0
                Layout.column: 0
                visible: !root.command
                text: qsTr("对象地址编码（SQ）")
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
            }
            Label {
                Layout.row: 0
                Layout.column: 1
                visible: !root.command
                text: qsTr("测试值")
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
            }
            Label {
                Layout.row: 0
                Layout.column: 2
                visible: !root.command
                text: qsTr("对象数")
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
            }

            AppComboBox {
                id: sequence
                objectName: "cmb_104test_sq"
                Layout.row: 1
                Layout.column: 0
                Layout.preferredWidth: 180
                Layout.maximumWidth: 180
                Layout.preferredHeight: 31
                visible: !root.command
                model: [qsTr("0 · 每个对象携带 IOA"),
                        qsTr("1 · 后续地址连续递增")]
                font.pixelSize: Theme.fontSmall
            }

            RowLayout {
                Layout.row: root.command ? 1 : 3
                Layout.column: 0
                Layout.columnSpan: root.command ? 1 : 3
                Layout.fillWidth: root.command
                Layout.preferredWidth: root.command ? 540 : 560
                Layout.maximumWidth: root.command ? 1000000 : 560
                Layout.preferredHeight: Theme.controlHeight
                Layout.alignment: Qt.AlignLeft
                Layout.leftMargin: root.command ? 0 : 10
                spacing: 8

                Rectangle {
                    Layout.preferredWidth: 190
                    Layout.fillHeight: true
                    radius: Theme.radiusSmall
                    color: Theme.surface
                    border.width: 1
                    border.color: Theme.controlBorder

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 2
                        spacing: 2

                        Button {
                            objectName: "btn_104test_ioa_hex"
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            padding: 0
                            hoverEnabled: true
                            Accessible.name: qsTr("使用十六进制输入 IOA")
                            contentItem: Label {
                                text: qsTr("十六进制")
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                color: root.ioaHex ? "white" : Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                                font.weight: Font.DemiBold
                            }
                            background: Rectangle {
                                radius: 4
                                color: root.ioaHex ? Theme.accent
                                    : parent.hovered ? Theme.surfaceBlue : "transparent"
                            }
                            onClicked: root.switchIoaBase(true)
                        }
                        Button {
                            objectName: "btn_104test_ioa_decimal"
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            padding: 0
                            hoverEnabled: true
                            Accessible.name: qsTr("使用十进制输入 IOA")
                            contentItem: Label {
                                text: qsTr("十进制")
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                color: root.ioaHex ? Theme.secondaryText : "white"
                                font.pixelSize: Theme.fontSmall
                                font.weight: Font.DemiBold
                            }
                            background: Rectangle {
                                radius: 4
                                color: !root.ioaHex ? Theme.accent
                                    : parent.hovered ? Theme.surfaceBlue : "transparent"
                            }
                            onClicked: root.switchIoaBase(false)
                        }
                    }
                }

                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    AppTextField {
                        id: ioa
                        objectName: "le_104test_ioa"
                        anchors.fill: parent
                        text: "000001"
                        leftPadding: root.ioaHex ? 32 : 10
                        placeholderText: root.ioaHex ? qsTr("000000–FFFFFF")
                                                     : qsTr("0–16777215")
                        Accessible.name: root.ioaHex ? qsTr("IOA 十六进制地址")
                                                     : qsTr("IOA 十进制地址")
                        validator: RegularExpressionValidator {
                            regularExpression: root.ioaHex
                                ? /(?:0[xX])?[0-9a-fA-F]{0,6}/
                                : /[0-9]{0,8}/
                        }
                        onEditingFinished: {
                            if (root.ioaAddressValid)
                                root.setIoaValue(root.ioaValue)
                        }
                    }
                    Label {
                        visible: root.ioaHex
                        anchors.left: parent.left
                        anchors.leftMargin: 10
                        anchors.verticalCenter: parent.verticalCenter
                        text: "0x"
                        color: Theme.secondaryText
                        font.family: "Consolas"
                        font.pixelSize: Theme.fontBody
                    }
                }
            }

            Item {
                Layout.row: 1
                Layout.column: 1
                Layout.fillWidth: true
                Layout.preferredWidth: 180
                Layout.preferredHeight: Theme.controlHeight
                visible: root.command

                AppTextField {
                    id: feedbackIoa
                    objectName: "le_104test_feedback_ioa"
                    anchors.fill: parent
                    text: "000001"
                    leftPadding: 32
                    placeholderText: qsTr("000000–FFFFFF")
                    Accessible.name: root.feedbackTypeIdForType(root.typeId) === 1
                                     || root.feedbackTypeIdForType(root.typeId) === 3
                        ? qsTr("遥信反馈 IOA") : qsTr("遥测反馈 IOA")
                    validator: RegularExpressionValidator {
                        regularExpression: /(?:0[xX])?[0-9a-fA-F]{0,6}/
                    }
                    onEditingFinished: {
                        if (!isNaN(root.feedbackIoaValue)
                                && root.feedbackIoaValue >= 0
                                && root.feedbackIoaValue <= 0xFFFFFF)
                            root.setFeedbackIoaValue(root.feedbackIoaValue)
                    }
                }
                Label {
                    anchors.left: parent.left
                    anchors.leftMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    text: "0x"
                    color: Theme.secondaryText
                    font.family: "Consolas"
                    font.pixelSize: Theme.fontSmall
                }
            }

            ColumnLayout {
                Layout.row: 1
                Layout.column: root.command ? 2 : 1
                Layout.fillWidth: root.command
                Layout.preferredWidth: 180
                Layout.maximumWidth: 180
                Layout.preferredHeight: root.command ? Theme.controlHeight : 31
                spacing: 0
                AppComboBox {
                    id: singleValue
                    objectName: "cmb_104test_status_value"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: root.singlePoint
                    font.pixelSize: Theme.fontSmall
                    model: [qsTr("0 · 分"), qsTr("1 · 合")]
                    currentIndex: 1
                }
                AppComboBox {
                    id: doubleValue
                    objectName: "cmb_104test_double_value"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: root.doublePoint
                    font.pixelSize: Theme.fontSmall
                    model: [qsTr("0 · 中间态"), qsTr("1 · 分"), qsTr("2 · 合"), qsTr("3 · 不确定")]
                    currentIndex: 2
                }
                AppTextField {
                    id: numberValue
                    objectName: "le_104test_measurement_value"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: !root.singlePoint && !root.doublePoint
                    text: "100"
                    font.pixelSize: Theme.fontSmall
                }
            }

            SpinBox {
                id: count
                objectName: "spb_104test_count"
                Layout.row: 1
                Layout.column: 2
                Layout.preferredWidth: 180
                Layout.maximumWidth: 180
                Layout.preferredHeight: 31
                implicitHeight: 31
                visible: !root.command
                from: 1
                to: 127
                value: 1
                editable: true
                font.pixelSize: Theme.fontSmall
            }

            RowLayout {
                Layout.row: root.command ? 2 : 4
                Layout.column: 0
                Layout.columnSpan: root.command ? 1 : 3
                Layout.fillWidth: true
                Layout.leftMargin: root.command ? 0 : 10
                visible: root.ioaValid
                spacing: 18
                Label {
                    text: qsTr("十六进制") + "  " + root.formatHex(root.ioaValue)
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                }
                Label {
                    text: qsTr("十进制") + "  " + root.formatDecimal(root.ioaValue)
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("本次占用") + "  "
                        + (count.value === 1 ? root.formatHex(root.ioaValue)
                           : root.formatHex(root.ioaValue) + " – " + root.formatHex(root.lastIoa))
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                    elide: Text.ElideRight
                }
            }

            Label {
                Layout.row: root.command ? 2 : 4
                Layout.column: 0
                Layout.columnSpan: root.command ? 1 : 3
                Layout.fillWidth: true
                Layout.leftMargin: root.command ? 0 : 10
                visible: !root.ioaValid
                text: root.ioaErrorText()
                color: Theme.danger
                font.pixelSize: Theme.fontSmall
                elide: Text.ElideRight
            }

            Label {
                Layout.row: 2
                Layout.column: 1
                Layout.fillWidth: true
                visible: root.command
                text: root.feedbackIoaValid
                    ? (qsTr("反馈类型") + "  " + root.feedbackTypeCode(root.typeId)
                       + "    " + qsTr("十进制") + "  " + root.formatDecimal(root.feedbackIoaValue))
                    : (root.feedbackIoaValue === root.ioaValue
                       ? qsTr("反馈 IOA 不能与命令 IOA 相同")
                       : qsTr("反馈 IOA 必须在 1–16,777,215 之间"))
                color: root.feedbackIoaValid ? Theme.secondaryText : Theme.danger
                font.pixelSize: Theme.fontSmall
                elide: Text.ElideRight
            }

            Label {
                Layout.row: 2
                Layout.column: 2
                Layout.fillWidth: true
                visible: root.command
                text: qsTr("必填 · 独立配置")
                color: Theme.accentDark
                font.pixelSize: Theme.fontSmall
                horizontalAlignment: Text.AlignRight
            }

            RowLayout {
                Layout.row: 3
                Layout.column: 0
                Layout.columnSpan: 3
                Layout.fillWidth: true
                visible: root.command
                spacing: 10

                Label { text: qsTr("执行方式"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                AppComboBox {
                    id: commandMode
                    objectName: "cmb_104test_command_mode"
                    Layout.preferredWidth: 190
                    model: [qsTr("预置后执行（SBO）"), qsTr("允许直接执行")]
                    enabled: root.commandBaseType !== 51
                    currentIndex: root.commandBaseType === 51 ? 1 : 0
                    font.pixelSize: Theme.fontSmall
                }
                Label {
                    text: root.commandBaseType >= 48 && root.commandBaseType <= 50 ? "QL" : "QU"
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                }
                SpinBox {
                    id: commandQualifier
                    objectName: "spb_104test_command_qualifier"
                    from: 0
                    to: root.commandBaseType >= 48 && root.commandBaseType <= 50 ? 127
                        : root.commandBaseType === 51 ? 0 : 31
                    value: 0
                    editable: true
                    enabled: root.commandBaseType !== 51
                    implicitWidth: 105
                    implicitHeight: Theme.controlHeight
                    font.pixelSize: Theme.fontSmall
                }
                Label {
                    text: root.timedCommand ? qsTr("命令携带 CP56Time2a，接收后校验并显示")
                                            : qsTr("无命令时标")
                    color: root.timedCommand ? Theme.accentDark : Theme.mutedText
                    font.pixelSize: Theme.fontSmall
                }
                Item { Layout.fillWidth: true }
            }
        }
    }
    Label {
        objectName: "lbl_104test_sq_help"
        Layout.columnSpan: 4
        Layout.fillWidth: true
        visible: !root.command
        text: count.value === 1
            ? qsTr("单对象时 SQ=0/1 没有压缩差异，仅用于验证 SQ 标志。")
            : sequence.currentIndex === 1
              ? qsTr("SQ=1：仅首个对象携带 IOA，后续对象地址按 IOA + 1 连续递增。")
              : qsTr("SQ=0：每个对象携带完整 IOA；当前测试点仍按起始 IOA 连续生成。")
        color: Theme.secondaryText
        wrapMode: Text.Wrap
        font.pixelSize: Theme.fontSmall
    }
    Label {
        Layout.columnSpan: 4; Layout.fillWidth: true
        text: root.typeId === 5 ? qsTr("步位置 -64…63；可设置瞬变位。")
            : root.typeId === 7 ? qsTr("32 位串：0…4294967295，也可输入 0x 十六进制。")
            : root.typeId === 15 ? qsTr("累计量：-2147483648…2147483647；BCR 为序号、进位、调整和无效位。")
            : root.typeId === 20 ? qsTr("成组单点：低 16 位为状态，高 16 位为变位检出。")
            : root.typeId === 9 || root.typeId === 21 ? qsTr("归一化值范围：-1…0.999969482421875。")
            : root.typeId === 11 ? qsTr("标度化值范围：-32768…32767（整数）。")
            : root.command ? qsTr("命令执行成功后更新独立反馈 IOA；双点使用 0–3 状态，步调节按升/降修改位置，设点与位串保持各自线值编码。")
            : qsTr("自发上送 COT=3；总召返回已配置的类型、值、品质和时标。")
        color: Theme.secondaryText; wrapMode: Text.Wrap; font.pixelSize: Theme.fontSmall
    }
    Flow {
        Layout.columnSpan: 4; Layout.fillWidth: true
        visible: !root.command
        spacing: 10
        AppCheckBox { id: iv; text: "IV"; visible: root.typeId !== 21 && root.typeId !== 15; font.pixelSize: Theme.fontSmall; implicitHeight: 28; padding: 2; spacing: 5 }
        AppCheckBox { id: nt; text: "NT"; visible: root.typeId !== 21 && root.typeId !== 15; font.pixelSize: Theme.fontSmall; implicitHeight: 28; padding: 2; spacing: 5 }
        AppCheckBox { id: sb; text: "SB"; visible: root.typeId !== 21 && root.typeId !== 15; font.pixelSize: Theme.fontSmall; implicitHeight: 28; padding: 2; spacing: 5 }
        AppCheckBox { id: bl; text: "BL"; visible: root.typeId !== 21 && root.typeId !== 15; font.pixelSize: Theme.fontSmall; implicitHeight: 28; padding: 2; spacing: 5 }
        AppCheckBox {
            id: overflow
            objectName: "chk_104test_overflow"
            text: "OV"
            visible: root.overflowApplicable
            font.pixelSize: Theme.fontSmall
            implicitHeight: 28
            padding: 2
            spacing: 5
        }
        AppCheckBox { id: testFlag; objectName: "chk_104test_test"; text: "TEST"; font.pixelSize: Theme.fontSmall; implicitHeight: 28; padding: 2; spacing: 5 }
        AppCheckBox { id: transientFlag; text: qsTr("瞬变位"); visible: root.typeId === 5; font.pixelSize: Theme.fontSmall; implicitHeight: 28; padding: 2; spacing: 5 }
        Label { text: "BCR"; visible: root.typeId === 15; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
        AppTextField { id: counterQuality; width: 100; text: "0"; visible: root.typeId === 15; placeholderText: "0…255"; font.pixelSize: Theme.fontSmall }
        Label { text: qsTr("电能组"); visible: root.typeId === 15; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
        SpinBox { id: counterGroup; from: 1; to: 4; value: 1; visible: root.typeId === 15; implicitHeight: Theme.controlHeight; font.pixelSize: Theme.fontSmall }
    }
    Label { text: "CP56Time2a"; visible: root.timedMonitoring; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
    AppTextField {
        id: timestamp; Layout.columnSpan: 3; Layout.fillWidth: true; visible: root.timedMonitoring
        placeholderText: qsTr("留空使用本机时间；或 2026-09-21T12:30:00.000")
        font.pixelSize: Theme.fontSmall
    }
    RowLayout {
        Layout.columnSpan: 4; visible: root.timedMonitoring
        AppCheckBox { id: timeInvalid; text: qsTr("时间无效 IV"); font.pixelSize: Theme.fontSmall; implicitHeight: 28; padding: 2; spacing: 5 }
        AppCheckBox { id: summerTime; text: qsTr("夏令时 SU"); font.pixelSize: Theme.fontSmall; implicitHeight: 28; padding: 2; spacing: 5 }
    }
    Label {
        Layout.columnSpan: 4; Layout.fillWidth: true
        text: root.command
            ? qsTr("启动监听后由实验室主站发起命令。预置有效期 30 秒；执行必须匹配同一会话、类型、IOA、值和限定词。成功执行后以 COT=3 自发上送反馈。")
            : qsTr("多对象使用连续 IOA 和相同值；单帧最大 249 字节。缓存遥信事件可选择原事件时标并设置 NT=1 后上送。")
        color: Theme.secondaryText; wrapMode: Text.Wrap; font.pixelSize: Theme.fontSmall
    }
}
