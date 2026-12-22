import QtQuick
import QtQuick.Layouts
import PowerComm.AppSupport
import PowerComm.IEC61850
import PowerComm.FileAnalysis

ProtocolApplicationWindow {
    id: window
    applicationTitle: "PowerComm61850"
    snapshotLogControllers: protocolWorkspace.snapshotLogControllers
    documentationButtonVisible: true
    onDocumentationRequested: engineeringGuideDialog.open()
    selectedModeId: "iec61850-client"
    modeSelectorSubtitle: qsTr("选择本次要使用的 IEC 61850 工作模式")
    modeOptions: [
        {
            "modeId": "iec61850-client",
            "title": qsTr("客户端调试"),
            "description": qsTr("加载工程模型，连接远端 IED 并读取、控制数据对象"),
            "iconName": "computer",
            "actionText": qsTr("进入客户端"),
            "bullets": [
                qsTr("浏览 IED 与逻辑节点模型"),
                qsTr("读取遥信、遥测与报告"),
                qsTr("执行遥控、遥调操作")
            ]
        },
        {
            "modeId": "iec61850-server",
            "title": qsTr("模拟服务端"),
            "description": qsTr("加载 SCD/ICD/CID 模型，在本机模拟 IED 服务"),
            "iconName": "database",
            "actionText": qsTr("进入服务端"),
            "bullets": [
                qsTr("选择模型中的目标 IED"),
                qsTr("配置 MMS 服务地址"),
                qsTr("维护模拟值并响应客户端")
            ]
        },
        {
            "modeId": "iec61850-files",
            "title": qsTr("文件查看"),
            "description": qsTr("浏览和校验 SCD、CID 等工程文件"),
            "iconName": "folder",
            "actionText": qsTr("进入文件查看"),
            "bullets": [
                qsTr("浏览 IED 与逻辑节点模型"),
                qsTr("查看数据对象和通信配置"),
                qsTr("校验文件并定位问题")
            ]
        }
    ]

    Iec61850EngineeringGuideDialog {
        id: engineeringGuideDialog
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: window.activeModeId === "iec61850-files" ? 1 : 0

        function requestClose() { return protocolWorkspace.requestClose() }

        Iec61850Workspace {
            id: protocolWorkspace
            currentTool: window.activeModeId.length > 0
                         ? window.activeModeId : window.selectedModeId
            onCloseReady: window.completeClose()
        }
        FileAnalysisWorkspacePage { sclOnly: true }
    }
}
