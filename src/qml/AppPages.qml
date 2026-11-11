pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools
import PowerComm.Services
import PowerComm.IEC104
import PowerComm.IEC61850
import PowerComm.Modbus
import PowerComm.FileAnalysis

Item {
    id: root

    property int currentIndex: 0
    property string currentIec104Tool: "iec104-client"
    property string currentIec61850Tool: "iec61850-client"
    property string currentModbusTool: "modbus-tcp"
    readonly property string currentSubPage: currentIndex === indexOfPage("iec104")
                                                ? currentIec104Tool
                                                : currentIndex === indexOfPage("iec61850")
                                                  ? currentIec61850Tool
                                                  : currentIndex === indexOfPage("modbus")
                                                    ? currentModbusTool : ""
    readonly property var subPageSelections: ({
        "iec104": currentIec104Tool,
        "iec61850": currentIec61850Tool,
        "modbus": currentModbusTool
    })
    signal navigate(int index)
    signal closeReady()
    // Navigation metadata and page factories share one ordered registry.
    readonly property var navigationItems: [
        { key: "home", label: qsTr("首页"), icon: "home", page: homePage },
        { key: "network", label: qsTr("网络工具"), icon: "network", page: networkPage },
        {
            key: "iec104",
            label: "IEC104",
            icon: "client",
            page: iec104Page,
            children: [
                { key: "iec104-client", label: qsTr("Client"), icon: "client" },
                { key: "iec104-server", label: qsTr("Server simulator"), icon: "cube" },
                { key: "iec104-log", label: qsTr("Log analysis"), icon: "document" },
                { key: "iec104-troubleshooting", label: qsTr("Troubleshooting"), icon: "question" }
            ]
        },
        {
            key: "iec61850",
            label: "IEC 61850",
            icon: "cube",
            page: iec61850Page,
            children: [
                { key: "iec61850-client", label: qsTr("Client"), icon: "client" },
                { key: "iec61850-server", label: qsTr("IED simulator"), icon: "cube" },
                { key: "iec61850-log", label: qsTr("Log analysis"), icon: "document" }
            ]
        },
        { key: "iec103", label: "IEC103", icon: "table", page: iec103Page },
        {
            key: "modbus",
            label: "Modbus",
            icon: "terminal",
            page: modbusPage,
            children: [
                { key: "modbus-tcp", label: qsTr("TCP 调试"), icon: "network" },
                { key: "modbus-rtu", label: qsTr("RTU 调试"), icon: "link" }
            ]
        },
        { key: "fileanalysis", label: qsTr("文件解析"), icon: "folder", page: fileAnalysisPage },
        { key: "monitor", label: qsTr("报文监视"), icon: "pulse", page: monitorPage },
        { key: "settings", label: qsTr("设置"), icon: "settings", page: settingsPage }
    ]

    function indexOfPage(key) {
        return navigationItems.findIndex(entry => entry.key === key)
    }

    function openPage(key) {
        const index = indexOfPage(key)
        if (index >= 0) {
            navigate(index)
            return
        }

        for (let parentIndex = 0; parentIndex < navigationItems.length; ++parentIndex) {
            const children = navigationItems[parentIndex].children || []
            if (children.some(child => child.key === key)) {
                openSubPage(navigationItems[parentIndex].key, key)
                return
            }
        }
    }

    function openSubPage(parentKey, childKey) {
        const index = indexOfPage(parentKey)
        if (index < 0)
            return

        const children = navigationItems[index].children || []
        if (!children.some(child => child.key === childKey))
            return

        if (parentKey === "iec104")
            currentIec104Tool = childKey
        else if (parentKey === "iec61850")
            currentIec61850Tool = childKey
        else if (parentKey === "modbus")
            currentModbusTool = childKey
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

    function openCurrentDocumentation() {
        const page = pageAt(currentIndex)
        if (page && page.openDocumentation)
            page.openDocumentation()
    }

    Component {
        id: homePage
        HomePage { onOpenPage: key => root.openPage(key) }
    }
    Component { id: networkPage; NetworkToolsPage {} }
    Component {
        id: iec104Page
        Iec104Workspace {
            currentTool: root.currentIec104Tool
            onToolRequested: toolKey => root.currentIec104Tool = toolKey
        }
    }
    Component {
        id: iec61850Page
        Iec61850Workspace {
            currentTool: root.currentIec61850Tool
            onCloseReady: root.closeReady()
        }
    }
    Component {
        id: iec103Page
        PlaceholderPage {
            title: "IEC103"
            subtitle: qsTr("IEC 60870-5-103 规约工具工作区")
            iconName: "table"
        }
    }
    Component {
        id: modbusPage
        ModbusWorkspace {
            currentTool: root.currentModbusTool
            onToolRequested: toolKey => root.currentModbusTool = toolKey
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
        SettingsPage {
            onOpenLogDirectoryRequested: {
                const succeeded = ApplicationLogService.openLogDirectory()
                setLogOperationResult(succeeded ? "opened" : "failed",
                                      ApplicationLogService.errorString)
            }
            onExportDiagnosticBundleRequested: target => {
                if (ApplicationLogService.exportDiagnosticBundle(target))
                    setLogOperationResult("exporting", "")
                else
                    setLogOperationResult("failed", ApplicationLogService.errorString)
            }
            Connections {
                target: ApplicationLogService
                function onDiagnosticBundleFinished(ok, message) {
                    setLogOperationResult(ok ? "exported" : "failed", message)
                }
            }
        }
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
