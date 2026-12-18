import QtQuick
import QtQuick.Controls
import PowerComm.AppSupport
import PowerComm.Iec103

ProtocolApplicationWindow {
    id: entry
    objectName: "win_103_entry"
    applicationTitle: "PowerComm103"
    documentationButtonVisible: true
    onDocumentationRequested: guide.open()

    Iec103GuideDialog {
        id: guide
        parent: Overlay.overlay
        anchors.centerIn: parent
    }
    fixedModeTitle: qsTr("选择工作模式")
    minimumWidth: Math.min(980, usableWidth)
    minimumHeight: Math.min(650, usableHeight)
    selectedModeId: "iec103-master"
    modeSelectorSubtitle: qsTr("选择本次要使用的 IEC 60870-5-103 端")

    modeOptions: [
        {
            "modeId": "iec103-master",
            "title": qsTr("主站调试"),
            "description": qsTr("通过串口连接保护装置，查看数据、事件和链路应答"),
            "iconName": "computer",
            "actionText": qsTr("进入主站调试"),
            "bullets": [
                qsTr("查看遥信、遥测和带时标 SOE"),
                qsTr("发起总召并检查链路诊断"),
                qsTr("导入点表，定位原始报文")
            ]
        },
        {
            "modeId": "iec103-station",
            "title": qsTr("装置模拟"),
            "description": qsTr("在隔离测试串口上模拟一台保护装置，供主站联调"),
            "iconName": "database",
            "actionText": qsTr("进入装置模拟"),
            "bullets": [
                qsTr("响应主站总召和轮询"),
                qsTr("手动改变模拟点值"),
                qsTr("变位后生成带时标 SOE")
            ]
        }
    ]

    // Both slots are fixed. Only the entry can open or raise them.
    readonly property Iec103ModeWindow masterWindow: Iec103ModeWindow {
        objectName: "win_103_master"
        roleId: "iec103-master"
        roleTitle: qsTr("主站调试")
        onEntryRequested: entry.showEntry()
    }
    readonly property Iec103ModeWindow stationWindow: Iec103ModeWindow {
        objectName: "win_103_station"
        roleId: "iec103-station"
        roleTitle: qsTr("装置模拟")
        onEntryRequested: entry.showEntry()
    }

    onModeActivated: modeId => {
        const target = modeId === masterWindow.roleId ? masterWindow
            : modeId === stationWindow.roleId ? stationWindow : null
        if (target) {
            target.restoreSession()
            hide()
        }
        activeModeId = ""
        modeSelectorVisible = true
    }

    function showEntry() {
        if (visibility === Window.Minimized) showNormal()
        else show()
        raise()
        requestActivate()
    }

    function workbenchRaise() {
        showEntry()
    }

    function workbenchCanClose() {
        return masterWindow.windowSnapshotsCanClose() && stationWindow.windowSnapshotsCanClose()
    }

    function workbenchRequestClose() {
        if (!workbenchCanClose())
            return
        if (masterWindow.visible)
            masterWindow.close()
        if (stationWindow.visible)
            stationWindow.close()
        if (visible)
            close()
    }
}
