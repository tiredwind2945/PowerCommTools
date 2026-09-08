import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools

ColumnLayout {
    id: root
    spacing: 0
    signal closeReady()

    function requestClose() {
        const clientReady = clientPage.requestClose()
        const serverReady = serverPage.requestClose()
        return clientReady && serverReady
    }

    SectionTabs {
        id: tabs
        objectName: "tab_61850_role"
        Layout.fillWidth: true
        Layout.leftMargin: 18
        Layout.rightMargin: 18
        titles: [qsTr("客户端 Client"), qsTr("服务端 Server")]
    }

    StackLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        currentIndex: tabs.currentIndex

        Iec61850ClientPage {
            id: clientPage
        }
        Iec61850Page {
            id: serverPage
            onCloseReady: root.closeReady()
        }
    }
}
