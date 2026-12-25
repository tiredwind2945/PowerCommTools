import QtQuick
import PowerComm.AppSupport
import PowerComm.IEC104

ProtocolApplicationWindow {
    applicationTitle: "PowerComm104"
    fixedModeTitle: qsTr("临时服务端 · 端口 %1").arg(page.controller.listenPort)
    diagnosticLogControllers: [page.controller.logController]
    documentationButtonVisible: true
    onDocumentationRequested: guide.open()

    Iec104ServerPage {
        id: page
        anchors.fill: parent
        Component.onCompleted: {
            const port = Qt.application.arguments[2]
            if (port)
                controller.saveConfiguration(port, String(controller.maximumClients))
            controller.loadExamplePointTable()
        }
    }
    Iec104EngineeringGuideDialog { id: guide }
}
