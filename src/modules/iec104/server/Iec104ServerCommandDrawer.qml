import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

Item {
    id: root

    required property var controller
    readonly property bool shown: controller.commandVisible
    property string pendingDismissCorrelation: ""

    objectName: "drawer_104_server_command"
    width: Math.min(360, Math.max(320, parent ? parent.width * 0.36 : 360))
    x: shown && parent ? parent.width - width : (parent ? parent.width + 8 : 0)
    opacity: shown ? 1 : 0
    enabled: shown
    z: 20

    Behavior on x { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
    Behavior on opacity { NumberAnimation { duration: 140 } }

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
                root.controller.dismissCommand()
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

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("收到%1命令").arg(root.controller.commandTypeText)
                        color: Theme.primaryText
                        font.pixelSize: Theme.fontSection
                        font.weight: Font.Bold
                    }
                    Item {
                        implicitWidth: 28
                        implicitHeight: 28
                        Accessible.name: qsTr("关闭命令面板")
                        ModernIcon {
                            anchors.centerIn: parent
                            name: "close"
                            iconSize: Theme.iconControl
                            iconColor: Theme.secondaryText
                        }
                        TapHandler { onTapped: root.controller.dismissCommand() }
                    }
                }

                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.divider }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 12
                    rowSpacing: 7
                    Label { text: "IOA"; color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                    Label { text: root.controller.commandIoa; color: Theme.primaryText; font.pixelSize: Theme.fontBody }
                    Label { text: qsTr("名称"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                    Label { Layout.fillWidth: true; text: root.controller.commandPointName; color: Theme.primaryText; font.pixelSize: Theme.fontBody; elide: Text.ElideRight }
                    Label { text: qsTr("来源"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                    Label {
                        Layout.fillWidth: true
                        text: root.controller.commandEndpoint.length > 0
                            ? qsTr("会话 %1 · %2").arg(root.controller.commandSessionKey)
                                                       .arg(root.controller.commandEndpoint)
                            : qsTr("会话 %1").arg(root.controller.commandSessionKey)
                        color: Theme.primaryText
                        font.pixelSize: Theme.fontBody
                        elide: Text.ElideMiddle
                    }
                    Label { text: qsTr("命令"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                    Label { Layout.fillWidth: true; text: root.controller.commandDescription; color: Theme.primaryText; font.pixelSize: Theme.fontBody; wrapMode: Text.Wrap }
                    Label { text: qsTr("响应方式"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                    Label { text: qsTr("按当前受检点映射自动校验并确认"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall; wrapMode: Text.Wrap }
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: serverStateLabel.implicitHeight + 22
                    radius: Theme.radiusSmall
                    readonly property bool dangerState: root.controller.commandRejected
                                                        || !root.controller.commandKnown
                    color: root.controller.commandApplied ? Theme.successSoft
                         : dangerState ? Theme.dangerSoft
                         : Theme.surfaceMuted
                    border.color: root.controller.commandApplied ? Theme.successBorder
                                : dangerState ? Theme.dangerBorder
                                : Theme.divider
                    Label {
                        id: serverStateLabel
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.margins: 11
                        text: root.controller.commandStateText
                        color: root.controller.commandApplied ? Theme.success
                             : (parent.dangerState) ? Theme.danger
                             : Theme.primaryText
                        font.pixelSize: Theme.fontSmall
                        font.weight: Font.DemiBold
                        wrapMode: Text.Wrap
                    }
                }

                Label {
                    Layout.fillWidth: true
                    text: qsTr("关联号：%1").arg(root.controller.commandCorrelationId)
                    color: Theme.mutedText
                    font.pixelSize: Theme.fontSmall
                    elide: Text.ElideMiddle
                }

                Label {
                    Layout.fillWidth: true
                    text: qsTr("执行并更新反馈值或撤销确认后自动收起；被拒绝的命令将保留，便于核对日志。")
                    color: Theme.mutedText
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.Wrap
                }

                Item { Layout.fillHeight: true }
            }
        }
    }
}
