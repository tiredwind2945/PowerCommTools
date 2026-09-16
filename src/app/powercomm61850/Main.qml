import QtQuick
import PowerComm.AppSupport
import PowerComm.IEC61850

ProtocolApplicationWindow {
    id: window
    applicationTitle: "PowerComm61850"

    Iec61850Workspace {
        anchors.fill: parent
        onCloseReady: window.completeClose()
    }
}
