import QtQuick
import PowerComm.AppSupport
import PowerComm.FileAnalysis

ProtocolApplicationWindow {
    applicationTitle: qsTr("PowerCommTools · 文件浏览")
    FileAnalysisWorkspacePage {
        anchors.fill: parent
        desktopLayout: true
    }
}
