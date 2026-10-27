import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services
import PowerComm.IEC104

Item {
    id: root
    objectName: "page_104_troubleshooting"
    required property var clientController
    required property var serverController
    signal toolRequested(string toolKey)

    readonly property bool clientMode: targetSelector.currentIndex === 0
    // 检查卡为固定实例：level/detail 在各自绑定里求值，统计属性（每帧通知）变化时
    // 只刷新对应文本，不会像聚合数组模型那样触发整批委托销毁重建。

    /// 等级到颜色与文案的统一映射；新增等级时只改这一处。
    function levelTheme(level) {
        if (level === "pass")
            return { color: Theme.success, background: Theme.successSoft, text: qsTr("Normal") }
        if (level === "warning")
            return { color: Theme.warning, background: Theme.orangeSoft, text: qsTr("Check") }
        if (level === "error")
            return { color: Theme.danger, background: Theme.dangerSoft, text: qsTr("Problem") }
        return { color: Theme.mutedText, background: Theme.surfaceMuted, text: qsTr("Not started") }
    }

    component CheckCard: Panel {
        property string title
        property string level
        property string detail
        readonly property string levelText: root.levelTheme(level).text
        Layout.fillWidth: true
        Layout.minimumWidth: 300
        // 高度跟随内容自然高度：长错误文本不再被固定高度裁剪；112 为原有紧凑观感下限。
        implicitHeight: Math.max(112, cardContent.implicitHeight + contentPadding * 2)
        contentPadding: 14
        Accessible.name: title + " — " + levelText

        ColumnLayout {
            id: cardContent
            anchors.fill: parent
            spacing: 8
            RowLayout {
                Layout.fillWidth: true
                Rectangle {
                    Layout.preferredWidth: 9
                    Layout.preferredHeight: 9
                    radius: 5
                    color: root.levelTheme(level).color
                }
                Label {
                    Layout.fillWidth: true
                    text: title
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontBody
                    font.weight: Font.DemiBold
                }
                Rectangle {
                    implicitWidth: checkState.implicitWidth + 18
                    implicitHeight: 24
                    radius: 12
                    color: root.levelTheme(level).background
                    Label {
                        id: checkState
                        anchors.centerIn: parent
                        text: levelText
                        color: root.levelTheme(level).color
                        font.pixelSize: Theme.fontSmall
                        font.weight: Font.DemiBold
                    }
                }
            }
            Label {
                Layout.fillWidth: true
                Layout.fillHeight: true
                text: detail
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.Wrap
                verticalAlignment: Text.AlignTop
            }
        }
    }

    ScrollView {
        id: troubleshootingScroll
        anchors.fill: parent
        anchors.margins: 18
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            width: troubleshootingScroll.availableWidth
            spacing: 10

            RowLayout {
                Layout.fillWidth: true
                Label {
                    text: qsTr("IEC104 troubleshooting")
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontSection
                    font.weight: Font.Bold
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("Live checks based on the current client and server state")
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                    elide: Text.ElideRight
                }
                Label {
                    text: qsTr("Target")
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                }
                AppComboBox {
                    id: targetSelector
                    objectName: "cmb_104_troubleshooting_target"
                    Layout.preferredWidth: 136
                    translationContext: "Iec104TroubleshootingPage"
                    model: [QT_TR_NOOP("Client"), QT_TR_NOOP("Server")]
                    Accessible.name: qsTr("Troubleshooting target")
                }
            }

            Panel {
                Layout.fillWidth: true
                implicitHeight: 76
                contentPadding: 14
                RowLayout {
                    anchors.fill: parent
                    spacing: 10
                    Rectangle {
                        Layout.preferredWidth: 10
                        Layout.preferredHeight: 10
                        radius: 5
                        color: root.clientMode
                               ? (root.clientController.connected ? Theme.success : Theme.mutedText)
                               : (root.serverController.running ? Theme.success : Theme.mutedText)
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 3
                        Label {
                            text: root.clientMode ? root.clientController.stateText
                                                  : root.serverController.stateText
                            color: Theme.primaryText
                            font.pixelSize: Theme.fontBody
                            font.weight: Font.DemiBold
                        }
                        Label {
                            Layout.fillWidth: true
                            text: root.clientMode
                                  ? qsTr("Target %1:%2 · online %3")
                                    .arg(root.clientController.serverAddress)
                                    .arg(root.clientController.serverPort)
                                    .arg(root.clientController.onlineTimeText)
                                  : qsTr("Listen on %1:%2 · %3 clients")
                                    .arg(root.serverController.listenAddress)
                                    .arg(root.serverController.listenPort)
                                    .arg(root.serverController.clientCount)
                            color: Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                            elide: Text.ElideRight
                        }
                    }
                    AppButton {
                        objectName: "btn_104_troubleshooting_open_tool"
                        text: root.clientMode ? qsTr("Open client") : qsTr("Open server")
                        iconName: "arrow"
                        compact: true
                        onClicked: root.toolRequested(root.clientMode
                                                      ? "iec104-client" : "iec104-server")
                    }
                    AppButton {
                        objectName: "btn_104_troubleshooting_open_logs"
                        text: qsTr("View logs")
                        iconName: "document"
                        compact: true
                        onClicked: root.toolRequested("iec104-log")
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: width >= 760 ? 2 : 1
                columnSpacing: 10
                rowSpacing: 10

                CheckCard {
                    objectName: "card_104_troubleshooting_params"
                    title: root.clientMode ? qsTr("Connection parameters")
                                           : qsTr("Listening parameters")
                    level: root.clientMode
                           ? (root.clientController.serverPort > 0
                              && root.clientController.serverPort <= 65535
                              && root.clientController.commonAddress >= 0 ? "pass" : "error")
                           : (root.serverController.listenPort > 0
                              && root.serverController.listenPort <= 65535
                              && root.serverController.commonAddress >= 0 ? "pass" : "error")
                    detail: root.clientMode
                            ? qsTr("Target %1:%2 · common address %3")
                                  .arg(root.clientController.serverAddress)
                                  .arg(root.clientController.serverPort)
                                  .arg(root.clientController.commonAddress)
                            : qsTr("Listen on %1:%2 · common address %3")
                                  .arg(root.serverController.listenAddress)
                                  .arg(root.serverController.listenPort)
                                  .arg(root.serverController.commonAddress)
                }

                CheckCard {
                    objectName: "card_104_troubleshooting_link"
                    title: root.clientMode ? qsTr("TCP and STARTDT")
                                           : qsTr("Listening service")
                    level: root.clientMode
                           ? (root.clientController.connected ? "pass"
                              : root.clientController.connecting ? "warning"
                              : root.clientController.errorText.length > 0 ? "error" : "idle")
                           : (root.serverController.running ? "pass"
                              : root.serverController.busy ? "warning"
                              : root.serverController.errorText.length > 0 ? "error" : "idle")
                    detail: root.clientMode
                            ? (root.clientController.errorText.length > 0
                               ? root.clientController.errorText : root.clientController.stateText)
                            : (root.serverController.errorText.length > 0
                               ? root.serverController.errorText : root.serverController.stateText)
                }

                CheckCard {
                    objectName: "card_104_troubleshooting_traffic"
                    title: root.clientMode ? qsTr("Protocol traffic")
                                           : qsTr("Client sessions")
                    level: root.clientMode
                           ? (root.clientController.receiveCount
                              + root.clientController.sendCount > 0 ? "pass"
                              : root.clientController.connected ? "warning" : "idle")
                           : (root.serverController.activeClientCount > 0 ? "pass"
                              : root.serverController.clientCount > 0 ? "warning"
                              : root.serverController.running ? "warning" : "idle")
                    detail: root.clientMode
                            ? qsTr("Received %1 · sent %2 · %3")
                                  .arg(root.clientController.receiveCount)
                                  .arg(root.clientController.sendCount)
                                  .arg(root.clientController.dataRateText)
                            : qsTr("%1 connected · %2 in data transfer")
                                  .arg(root.serverController.clientCount)
                                  .arg(root.serverController.activeClientCount)
                }

                CheckCard {
                    objectName: "card_104_troubleshooting_points"
                    title: root.clientMode ? qsTr("Point table")
                                           : qsTr("Point table and traffic")
                    level: root.clientMode
                           ? (root.clientController.pointDefinitionCount > 0 ? "pass" : "warning")
                           : (root.serverController.pointCount > 0
                              && root.serverController.receiveCount
                                 + root.serverController.sendCount > 0 ? "pass"
                              : root.serverController.pointCount > 0 ? "warning" : "error")
                    detail: root.clientMode
                            ? (root.clientController.pointDefinitionCount > 0
                               ? qsTr("%1 point definitions loaded; %2 data rows currently visible")
                                     .arg(root.clientController.pointDefinitionCount)
                                     .arg(root.clientController.visibleDataCount)
                               : qsTr("No point table is loaded; received values may lack names"))
                            : qsTr("%1 points · received %2 · sent %3")
                                  .arg(root.serverController.pointCount)
                                  .arg(root.serverController.receiveCount)
                                  .arg(root.serverController.sendCount)
                }
            }

            Panel {
                Layout.fillWidth: true
                implicitHeight: 92
                contentPadding: 14
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 6
                    Label {
                        text: qsTr("Recommended check order")
                        color: Theme.primaryText
                        font.pixelSize: Theme.fontBody
                        font.weight: Font.DemiBold
                    }
                    Label {
                        Layout.fillWidth: true
                        text: root.clientMode
                              ? qsTr("Verify IP, port and common address, then check TCP, STARTDT, general interrogation and received frames.")
                              : qsTr("Load the point table and start listening, then check client connection, STARTDT and general interrogation responses.")
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                        wrapMode: Text.Wrap
                    }
                }
            }
        }
    }
}
