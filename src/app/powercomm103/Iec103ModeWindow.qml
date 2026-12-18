import QtQuick
import QtQuick.Controls
import PowerComm.AppSupport
import PowerComm.Iec103

ProtocolApplicationWindow {
    id: window
    required property string roleId
    required property string roleTitle
    property bool sessionOpen: false
    signal entryRequested()

    applicationTitle: "PowerComm103"
    documentationButtonVisible: true
    onDocumentationRequested: guide.open()

    Iec103GuideDialog {
        id: guide
        initialChapter: window.roleId === "iec103-station" ? 1 : 0
        parent: Overlay.overlay
        anchors.centerIn: parent
    }
    fixedModeTitle: roleTitle
    minimumWidth: Math.min(980, usableWidth)
    minimumHeight: Math.min(650, usableHeight)
    visible: false
    transientParent: null
    diagnosticLogControllers: modePage.item ? [modePage.item.logController] : []
    secondaryActionText: qsTr("模式入口")
    onSecondaryActionRequested: entryRequested()

    function restoreSession() {
        sessionOpen = true
        if (visibility === Window.Minimized) showNormal()
        else show()
        raise()
        requestActivate()
    }

    Loader {
        id: modePage
        anchors.fill: parent
        active: window.sessionOpen
        sourceComponent: window.roleId === "iec103-station" ? stationPage : masterPage
        function requestClose() {
            if (item && !item.requestClose())
                return false
            window.sessionOpen = false
            return true
        }
    }

    Component { id: masterPage; Iec103MasterPage {} }
    Component { id: stationPage; Iec103StationPage {} }
}
