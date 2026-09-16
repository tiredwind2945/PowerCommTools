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
    readonly property var checks: clientMode ? [
        {
            title: qsTr("Connection parameters"),
            level: clientController.serverPort > 0 && clientController.serverPort <= 65535
                   && clientController.commonAddress >= 0 ? "pass" : "error",
            detail: qsTr("Target %1:%2 · common address %3")
                    .arg(clientController.serverAddress)
                    .arg(clientController.serverPort)
                    .arg(clientController.commonAddress)
        },
        {
            title: qsTr("TCP and STARTDT"),
            level: clientController.connected ? "pass"
                   : clientController.connecting ? "warning"
                   : clientController.errorText.length > 0 ? "error" : "idle",
            detail: clientController.errorText.length > 0
                    ? clientController.errorText : clientController.stateText
        },
        {
            title: qsTr("Protocol traffic"),
            level: clientController.receiveCount + clientController.sendCount > 0 ? "pass"
                   : clientController.connected ? "warning" : "idle",
            detail: qsTr("Received %1 · sent %2 · %3")
                    .arg(clientController.receiveCount)
                    .arg(clientController.sendCount)
                    .arg(clientController.dataRateText)
        },
        {
            title: qsTr("Point table"),
            level: clientController.pointDefinitionCount > 0 ? "pass" : "warning",
            detail: clientController.pointDefinitionCount > 0
                    ? qsTr("%1 point definitions loaded; %2 data rows currently visible")
                        .arg(clientController.pointDefinitionCount)
                        .arg(clientController.visibleDataCount)
                    : qsTr("No point table is loaded; received values may lack names")
        }
    ] : [
        {
            title: qsTr("Listening parameters"),
            level: serverController.listenPort > 0 && serverController.listenPort <= 65535
                   && serverController.commonAddress >= 0 ? "pass" : "error",
            detail: qsTr("Listen on %1:%2 · common address %3")
                    .arg(serverController.listenAddress)
                    .arg(serverController.listenPort)
                    .arg(serverController.commonAddress)
        },
        {
            title: qsTr("Listening service"),
            level: serverController.running ? "pass"
                   : serverController.busy ? "warning"
                   : serverController.errorText.length > 0 ? "error" : "idle",
            detail: serverController.errorText.length > 0
                    ? serverController.errorText : serverController.stateText
        },
        {
            title: qsTr("Client sessions"),
            level: serverController.activeClientCount > 0 ? "pass"
                   : serverController.clientCount > 0 ? "warning"
                   : serverController.running ? "warning" : "idle",
            detail: qsTr("%1 connected · %2 in data transfer")
                    .arg(serverController.clientCount)
                    .arg(serverController.activeClientCount)
        },
        {
            title: qsTr("Point table and traffic"),
            level: serverController.pointCount > 0
                   && serverController.receiveCount + serverController.sendCount > 0 ? "pass"
                   : serverController.pointCount > 0 ? "warning" : "error",
            detail: qsTr("%1 points · received %2 · sent %3")
                    .arg(serverController.pointCount)
                    .arg(serverController.receiveCount)
                    .arg(serverController.sendCount)
        }
    ]

    function levelColor(level) {
        if (level === "pass") return Theme.success
        if (level === "warning") return Theme.warning
        if (level === "error") return Theme.danger
        return Theme.mutedText
    }

    function levelBackground(level) {
        if (level === "pass") return Theme.successSoft
        if (level === "warning") return Theme.orangeSoft
        if (level === "error") return Theme.dangerSoft
        return Theme.surfaceMuted
    }

    function levelText(level) {
        if (level === "pass") return qsTr("Normal")
        if (level === "warning") return qsTr("Check")
        if (level === "error") return qsTr("Problem")
        return qsTr("Not started")
    }

    component CheckCard: Panel {
        required property var check
        Layout.fillWidth: true
        Layout.minimumWidth: 300
        implicitHeight: 112
        contentPadding: 14

        ColumnLayout {
            anchors.fill: parent
            spacing: 8
            RowLayout {
                Layout.fillWidth: true
                Rectangle {
                    Layout.preferredWidth: 9
                    Layout.preferredHeight: 9
                    radius: 5
                    color: root.levelColor(check.level)
                }
                Label {
                    Layout.fillWidth: true
                    text: check.title
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontBody
                    font.weight: Font.DemiBold
                }
                Rectangle {
                    implicitWidth: checkState.implicitWidth + 18
                    implicitHeight: 24
                    radius: 12
                    color: root.levelBackground(check.level)
                    Label {
                        id: checkState
                        anchors.centerIn: parent
                        text: root.levelText(check.level)
                        color: root.levelColor(check.level)
                        font.pixelSize: Theme.fontSmall
                        font.weight: Font.DemiBold
                    }
                }
            }
            Label {
                Layout.fillWidth: true
                Layout.fillHeight: true
                text: check.detail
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

                Repeater {
                    model: root.checks
                    delegate: CheckCard {
                        required property var modelData
                        check: modelData
                    }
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
