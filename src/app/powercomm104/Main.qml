import QtQuick
import PowerComm.AppSupport
import PowerComm.IEC104

ProtocolApplicationWindow {
    applicationTitle: "PowerComm104"

    Iec104Workspace {
        anchors.fill: parent
    }
}
