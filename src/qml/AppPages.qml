pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools

Item {
    id: root

    property int currentIndex: 0
    signal navigate(int index)
    signal closeReady()
    // Navigation metadata and page factories share one ordered registry.
    readonly property var navigationItems: [
        { key: "home", label: qsTr("首页"), icon: "home", page: homePage },
        { key: "network", label: qsTr("网络工具"), icon: "network", page: networkPage },
        { key: "iec104", label: "IEC104", icon: "client", page: iec104Page },
        { key: "iec61850", label: "IEC61850", icon: "cube", page: iec61850Page },
        { key: "iec103", label: "IEC103", icon: "table", page: iec103Page },
        { key: "fileanalysis", label: qsTr("文件解析"), icon: "folder", page: fileAnalysisPage },
        { key: "monitor", label: qsTr("报文监视"), icon: "pulse", page: monitorPage },
        { key: "settings", label: qsTr("设置"), icon: "settings", page: settingsPage }
    ]

    function indexOfPage(key) {
        return navigationItems.findIndex(entry => entry.key === key)
    }

    function openPage(key) {
        const index = indexOfPage(key)
        if (index >= 0)
            navigate(index)
    }

    function pageAt(index) {
        const loader = pageRepeater.itemAt(index)
        return loader ? loader.item : null
    }

    function requestClose() {
        let ready = true
        for (let index = 0; index < navigationItems.length; ++index) {
            const page = pageAt(index)
            if (page && page.requestClose && !page.requestClose())
                ready = false
        }
        return ready
    }

    Component {
        id: homePage
        HomePage { onOpenPage: key => root.openPage(key) }
    }
    Component { id: networkPage; NetworkToolsPage {} }
    Component { id: iec104Page; Iec104Workspace {} }
    Component {
        id: iec61850Page
        Iec61850Workspace { onCloseReady: root.closeReady() }
    }
    Component {
        id: iec103Page
        PlaceholderPage {
            title: "IEC103"
            subtitle: qsTr("IEC 60870-5-103 规约工具工作区")
            iconName: "table"
        }
    }
    Component { id: fileAnalysisPage; FileAnalysisWorkspacePage {} }
    Component {
        id: monitorPage
        PlaceholderPage {
            title: qsTr("报文监视")
            subtitle: qsTr("协议报文监视工作区尚未接入")
            iconName: "pulse"
        }
    }
    Component {
        id: settingsPage
        SettingsPage {}
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: root.currentIndex

        Repeater {
            id: pageRepeater
            // Translation changes labels, never the number or identity of pages.
            model: root.navigationItems.length

            Loader {
                required property int index
                sourceComponent: root.navigationItems[index].page
            }
        }
    }
}
