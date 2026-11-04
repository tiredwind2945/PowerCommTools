import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

Item {
    id: root

    required property var controller
    property bool shown: false
    property int pointIoa: 0
    property int pointType: 0
    property string pointName: ""
    property string pointUnit: ""
    property string pointValue: ""
    property string qualityText: ""
    property bool qualityGood: false
    property bool pointValueOn: false
    property bool closeValue: false
    readonly property int commandTypeId: {
        const types = pointType === 3 ? [45, 46, 47] : [50, 48, 49]
        return commandType.currentIndex >= 0 && commandType.currentIndex < types.length
            ? types[commandType.currentIndex] : types[0]
    }
    readonly property bool directExecution: commandMode.currentIndex === 1
    property string pendingDismissCorrelation: ""
    signal dismissed(bool showResult, string correlationId)

    onControllerChanged: {
        shown = false
        pendingDismissCorrelation = ""
        if (autoDismissTimer) autoDismissTimer.stop()
    }

    objectName: "drawer_104_client_command"
    width: Math.min(380, Math.max(330, parent ? parent.width * 0.38 : 380))
    x: shown && parent ? parent.width - width : (parent ? parent.width + 8 : 0)
    opacity: shown ? 1 : 0
    enabled: shown
    focus: shown
    z: 20

    Behavior on x { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
    Behavior on opacity { NumberAnimation { duration: 140 } }

    // qualityGood 为可选尾参：调用方不传时按“非良好”处理。
    function openForPoint(ioa, type, name, unit, value, quality, valueOn,
                          qualityGood) {
        autoDismissTimer.stop()
        pendingDismissCorrelation = ""
        if (!controller.prepareCommand(ioa, type))
            return false
        pointIoa = ioa
        pointType = type
        pointName = name
        pointUnit = unit
        pointValue = value
        qualityText = quality
        qualityGood = qualityGood === true
        pointValueOn = valueOn === true
        closeValue = pointValueOn
        commandType.currentIndex = 0
        commandMode.currentIndex = 0
        setpointField.text = type === 4 && value !== "—" ? value : ""
        shown = true
        forceActiveFocus()
        return true
    }

    function closeDrawer(showResult) {
        const correlation = controller.commandCorrelationId
        if (!controller.resetCommand())
            return false
        shown = false
        dismissed(showResult, correlation)
        return true
    }

    function commandValue() {
        if (pointType === 3)
            return commandTypeId === 45 ? (closeValue ? 1 : 0) : (closeValue ? 2 : 1)
        return Number(setpointField.text)
    }

    Keys.onEscapePressed: event => {
        if (!controller.commandBusy && !controller.commandSelected) {
            closeDrawer(false)
            event.accepted = true
        }
    }

    Connections {
        target: root.controller
        function onCommandAutoDismissRequested() {
            if (root.shown) {
                root.pendingDismissCorrelation = root.controller.commandCorrelationId
                autoDismissTimer.restart()
            }
        }
    }

    Timer {
        id: autoDismissTimer
        interval: 1500
        onTriggered: {
            if (root.pendingDismissCorrelation.length > 0
                    && root.controller.commandCorrelationId === root.pendingDismissCorrelation)
                root.closeDrawer(true)
            root.pendingDismissCorrelation = ""
        }
    }

    Rectangle {
        anchors.fill: parent
        anchors.leftMargin: 4
        color: Theme.surface
        border.color: Theme.border
        radius: Theme.radius

        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 4
            color: "#1a000000"
            radius: 2
        }

        ScrollView {
            anchors.fill: parent
            anchors.margins: 14
            clip: true
            contentWidth: availableWidth

            ColumnLayout {
                width: parent.width
                spacing: 10

                Label {
                    Layout.fillWidth: true
                    text: root.controller.serverAddress + ":" + root.controller.serverPort
                        + " · CA " + root.controller.commonAddress
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.WrapAnywhere
                }

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        Layout.fillWidth: true
                        text: root.pointType === 4 ? qsTr("遥调操作") : qsTr("遥控操作")
                        color: Theme.primaryText
                        font.pixelSize: Theme.fontSection
                        font.weight: Font.Bold
                    }
                    Item {
                        implicitWidth: 28
                        implicitHeight: 28
                        enabled: !root.controller.commandBusy && !root.controller.commandSelected
                        opacity: enabled ? 1 : 0.35
                        Accessible.name: qsTr("关闭操作面板")
                        ModernIcon {
                            anchors.centerIn: parent
                            name: "close"
                            iconSize: Theme.iconControl
                            iconColor: Theme.secondaryText
                        }
                        TapHandler {
                            enabled: parent.enabled
                            onTapped: root.closeDrawer(false)
                        }
                    }
                }

                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.divider }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 12
                    rowSpacing: 6
                    Label { text: "IOA"; color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                    Label { text: root.pointIoa; color: Theme.primaryText; font.pixelSize: Theme.fontBody }
                    Label { text: qsTr("名称"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                    Label { Layout.fillWidth: true; text: root.pointName; elide: Text.ElideRight; color: Theme.primaryText; font.pixelSize: Theme.fontBody }
                    Label { text: qsTr("当前值"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                    Label { text: root.pointValue + (root.pointUnit.length ? " " + root.pointUnit : ""); color: Theme.primaryText; font.pixelSize: Theme.fontBody }
                    Label { text: qsTr("质量"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                    Label { text: root.qualityText; color: root.qualityGood ? Theme.success : Theme.orange; font.pixelSize: Theme.fontBody }
                }

                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.divider }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 12
                    rowSpacing: 6
                    Label { text: qsTr("命令类型"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                    AppComboBox {
                        id: commandType
                        objectName: "cmb_104_command_type"
                        Layout.fillWidth: true
                        enabled: !root.controller.commandBusy && !root.controller.commandSelected
                        translationContext: "Iec104ClientCommandDrawer"
                        model: root.pointType === 3
                            ? [QT_TR_NOOP("单点遥控 · 45"), QT_TR_NOOP("双点遥控 · 46"), QT_TR_NOOP("升降调节 · 47")]
                            : [QT_TR_NOOP("短浮点 · 50"), QT_TR_NOOP("归一化 · 48"), QT_TR_NOOP("标度化 · 49")]
                    }
                    Label { text: qsTr("执行方式"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                    AppComboBox {
                        id: commandMode
                        objectName: "cmb_104_command_mode"
                        Layout.fillWidth: true
                        enabled: !root.controller.commandBusy && !root.controller.commandSelected
                        translationContext: "Iec104ClientCommandDrawer"
                        model: [QT_TR_NOOP("预置后执行"), QT_TR_NOOP("直接执行")]
                    }
                }

                Label {
                    Layout.fillWidth: true
                    visible: root.controller.errorText.length > 0
                    text: root.controller.errorText
                    color: Theme.danger
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.Wrap
                }

                Label {
                    text: qsTr("命令值")
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontBody
                    font.weight: Font.DemiBold
                }

                RowLayout {
                    Layout.fillWidth: true
                    visible: root.pointType === 3
                    AppButton {
                        Layout.fillWidth: true
                        text: root.commandTypeId === 47 ? qsTr("降") : qsTr("分")
                        primary: !root.closeValue
                        enabled: !root.controller.commandBusy && !root.controller.commandSelected
                        onClicked: root.closeValue = false
                    }
                    AppButton {
                        Layout.fillWidth: true
                        text: root.commandTypeId === 47 ? qsTr("升") : qsTr("合")
                        primary: root.closeValue
                        enabled: !root.controller.commandBusy && !root.controller.commandSelected
                        onClicked: root.closeValue = true
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    visible: root.pointType === 4
                    AppTextField {
                        id: setpointField
                        objectName: "le_104_setpoint_value"
                        Layout.fillWidth: true
                        enabled: !root.controller.commandBusy && !root.controller.commandSelected
                        placeholderText: root.commandTypeId === 48 ? qsTr("归一化值：-1 至 1")
                            : root.commandTypeId === 49 ? qsTr("标度化整数：-32768 至 32767")
                            : qsTr("输入短浮点设定值")
                        validator: DoubleValidator {
                            notation: DoubleValidator.StandardNotation
                            bottom: root.commandTypeId === 48 ? -1 : root.commandTypeId === 49 ? -32768 : -3.4e38
                            top: root.commandTypeId === 48 ? 1 : root.commandTypeId === 49 ? 32767 : 3.4e38
                            decimals: root.commandTypeId === 49 ? 0 : 100
                        }
                    }
                    Label {
                        visible: root.pointUnit.length > 0
                        text: root.pointUnit
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontBody
                    }
                }

                Label {
                    Layout.fillWidth: true
                    visible: root.pointType === 4 && root.commandTypeId === 48
                    text: qsTr("归一化按 1/32768 编码；输入 1 对应最大可表示值。")
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.Wrap
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    visible: !root.directExecution
                    Rectangle {
                        implicitWidth: 24
                        implicitHeight: 24
                        radius: 12
                        color: Theme.accent
                        Label { anchors.centerIn: parent; text: "1"; color: "white"; font.pixelSize: Theme.fontSmall; font.bold: true }
                    }
                    Label { text: qsTr("预置"); color: Theme.primaryText; font.pixelSize: Theme.fontSmall; font.bold: true }
                    Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: root.controller.commandSelected ? Theme.accent : Theme.divider }
                    Rectangle {
                        implicitWidth: 24
                        implicitHeight: 24
                        radius: 12
                        color: root.controller.commandSelected ? Theme.accent : Theme.surfaceMuted
                        border.color: root.controller.commandSelected ? Theme.accent : Theme.border
                        Label { anchors.centerIn: parent; text: "2"; color: root.controller.commandSelected ? "white" : Theme.secondaryText; font.pixelSize: Theme.fontSmall; font.bold: true }
                    }
                    Label { text: qsTr("执行"); color: Theme.primaryText; font.pixelSize: Theme.fontSmall; font.bold: true }
                }

                Label {
                    visible: root.directExecution
                    text: qsTr("直接执行")
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontSmall
                    font.bold: true
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: resultColumn.implicitHeight + 18
                    radius: Theme.radiusSmall
                    color: root.controller.commandFailed ? Theme.dangerSoft
                         : root.controller.commandSucceeded ? Theme.successSoft : Theme.surfaceMuted
                    border.color: root.controller.commandFailed ? Theme.dangerBorder
                                : root.controller.commandSucceeded ? Theme.successBorder : Theme.divider
                    ColumnLayout {
                        id: resultColumn
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        spacing: 4
                        Label {
                            Layout.fillWidth: true
                            text: root.controller.commandStateText
                            color: root.controller.commandFailed ? Theme.danger
                                 : root.controller.commandSucceeded ? Theme.success : Theme.primaryText
                            font.pixelSize: Theme.fontSmall
                            font.weight: Font.DemiBold
                            wrapMode: Text.Wrap
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: root.controller.commandResultText.length > 0
                            text: root.controller.commandResultText
                            color: Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                            wrapMode: Text.Wrap
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: root.controller.commandCorrelationId.length > 0
                            text: qsTr("关联号：%1").arg(root.controller.commandCorrelationId)
                            color: Theme.mutedText
                            font.pixelSize: Theme.fontSmall
                            elide: Text.ElideMiddle
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    AppButton {
                        objectName: "btn_104_command_primary"
                        Layout.fillWidth: true
                        primary: true
                        text: root.controller.commandBusy ? qsTr("等待确认…")
                            : root.controller.commandSelected ? qsTr("发送执行")
                            : root.directExecution ? qsTr("发送执行")
                            : root.controller.commandFailed ? qsTr("重新预置") : qsTr("发送预置")
                        enabled: root.controller.connected && !root.controller.commandBusy
                            && !root.controller.commandSucceeded
                            && (root.pointType !== 4 || setpointField.acceptableInput)
                        onClicked: {
                            const value = root.commandValue()
                            if (root.controller.commandSelected)
                                root.controller.sendTypedExecute(root.commandTypeId, value, false)
                            else if (root.directExecution)
                                root.controller.sendTypedExecute(root.commandTypeId, value, true)
                            else
                                root.controller.sendTypedSelect(root.commandTypeId, value)
                        }
                    }
                    AppButton {
                        objectName: "btn_104_command_cancel"
                        Layout.fillWidth: true
                        text: root.controller.commandSelected ? qsTr("撤销选择") : qsTr("关闭")
                        enabled: !root.controller.commandBusy
                        onClicked: {
                            if (root.controller.commandSelected)
                                root.controller.cancelCommand()
                            else
                                root.closeDrawer(false)
                        }
                    }
                }

                Label {
                    Layout.fillWidth: true
                    text: qsTr("执行确认后自动收起；失败或超时将保留此窗口。")
                    color: Theme.mutedText
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.Wrap
                }
            }
        }
    }
}
