import QtQuick
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services
import PowerComm.IEC104

Item {
    id: root
    property string currentTool: "iec104-client"
    readonly property CommunicationLogController clientLogController: clientPage.controller.logController
    readonly property var clientLogControllers: clientPage.connections.logControllers
    readonly property CommunicationLogController serverLogController: serverPage.controller.logController
    readonly property var serverLogControllers: serverPage.instances.logControllers
    readonly property var diagnosticLogControllers: clientLogControllers.concat(serverLogControllers)
    signal toolRequested(string toolKey)

    Component.onCompleted: {
        if (clientPage.connections.initializeFirstConnection())
            serverPage.controller.loadExamplePointTable()
    }

    function openDocumentation() {
        engineeringGuideDialog.open()
    }

    Iec104EngineeringGuideDialog {
        id: engineeringGuideDialog
    }

    readonly property var toolKeys: [
        "iec104-client",
        "iec104-server",
        "iec104-log",
        "iec104-troubleshooting"
    ]

    function toolIndex(key) {
        const index = toolKeys.indexOf(key)
        return index >= 0 ? index : 0
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: root.toolIndex(root.currentTool)

        Iec104Page {
            id: clientPage
        }
        Iec104ServerPage {
            id: serverPage
        }
        Iec104LogAnalysisPage {
            id: logAnalysisPage
            clientLogController: clientPage.controller.logController
            serverLogController: serverPage.controller.logController
        }
        Iec104TroubleshootingPage {
            id: troubleshootingPage
            clientController: clientPage.controller
            serverController: serverPage.controller
            onToolRequested: toolKey => root.toolRequested(toolKey)
        }
    }
}
