import QtQuick
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services
import PowerComm.IEC61850

Item {
    id: root
    property string currentTool: "iec61850-client"
    readonly property var snapshotLogControllers: clientPage.logControllers.concat([serverPage.controller.logController])
    signal closeReady()

    readonly property var toolKeys: ["iec61850-client", "iec61850-server", "iec61850-log"]

    function toolIndex(key) {
        const index = toolKeys.indexOf(key)
        return index >= 0 ? index : 0
    }

    function requestClose() {
        const clientReady = clientPage.requestClose()
        const serverReady = serverPage.requestClose()
        return clientReady && serverReady
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: root.toolIndex(root.currentTool)

        Iec61850ClientPage {
            id: clientPage
        }
        Iec61850ServerPage {
            id: serverPage
            onCloseReady: root.closeReady()
        }
        PlaceholderPage {
            objectName: "page_61850_loganalysis"
            title: qsTr("IEC 61850 communication log analysis")
            subtitle: qsTr("Offline log import and frame analysis are not available yet")
            iconName: "document"
        }
    }
}
