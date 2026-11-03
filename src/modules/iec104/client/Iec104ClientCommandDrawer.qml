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
                        text: qsTr("分")
                        primary: !root.closeValue
                        enabled: !root.controller.commandBusy && !root.controller.commandSelected
                        onClicked: root.closeValue = false
                    }
                    AppButton {
                        Layout.fillWidth: true
                        text: qsTr("合")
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
                        placeholderText: qsTr("输入短浮点设定值")
                        // 量程与短浮点一致：控制器兜底拦截窄化溢出，这里挡住明显越界输入。
                        validator: DoubleValidator {
                            notation: DoubleValidator.StandardNotation
                            bottom: -3.4e38
                            top: 3.4e38
                        }
                    }
                    Label {
                        visible: root.pointUnit.length > 0
                        text: root.pointUnit
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontBody
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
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
                            : root.controller.commandFailed ? qsTr("重新预置") : qsTr("发送预置")
                        enabled: root.controller.connected && !root.controller.commandBusy
                            && !root.controller.commandSucceeded
                            && (root.pointType !== 4 || setpointField.acceptableInput)
                        onClicked: {
                            if (root.pointType === 3) {
                                if (root.controller.commandSelected)
                                    root.controller.sendRemoteExecute(root.closeValue)
                                else
                                    root.controller.sendRemoteSelect(root.closeValue)
                            } else {
                                const value = Number(setpointField.text)
                                if (root.controller.commandSelected)
                                    root.controller.sendSetpointExecute(value)
                                else
                                    root.controller.sendSetpointSelect(value)
                            }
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
