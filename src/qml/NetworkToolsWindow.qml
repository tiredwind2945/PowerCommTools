import QtQuick
import PowerComm.AppSupport
import PowerCommTools

ProtocolApplicationWindow {
    applicationTitle: qsTr("PowerCommTools · 网络调试")
    NetworkToolsPage {
        anchors.fill: parent
        function requestClose() {
            diagnostics.stop()
            return true
        }
    }
}
