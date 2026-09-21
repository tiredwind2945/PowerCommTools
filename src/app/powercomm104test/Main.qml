import QtQuick
import PowerComm.AppSupport
import PowerComm.IEC104

ProtocolApplicationWindow {
    id: window
    applicationTitle: qsTr("IEC 104 服务端规约测试配合工具")
    themeModes: ["light", "dark"]

    Iec104ServerConformancePage {
        anchors.fill: parent
        onCloseReady: window.completeClose()
    }
}
