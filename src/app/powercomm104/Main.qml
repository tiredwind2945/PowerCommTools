import QtQuick
import QtQuick.Dialogs as Dialogs
import PowerComm.AppSupport
import PowerComm.IEC104

ProtocolApplicationWindow {
    id: window
    applicationTitle: "PowerComm104"
    diagnosticLogControllers: workspace.diagnosticLogControllers
    secondaryActionText: activeModeId === "iec104-server" ? qsTr("新建服务端窗口") : ""
    onSecondaryActionRequested: {
        if (!ServerWindowLauncher.open(workspace.serverPort))
            launchError.open()
    }
    Dialogs.MessageDialog {
        id: launchError
        title: qsTr("新建服务端窗口")
        text: qsTr("无法启动新的 PowerComm104 进程。")
    }
    documentationButtonVisible: true
    onDocumentationRequested: workspace.openDocumentation()
    selectedModeId: "iec104-client"
    modeSelectorSubtitle: qsTr("选择本次要使用的 IEC 60870-5-104 端")
    modeOptions: [
        {
            "modeId": "iec104-client",
            "title": qsTr("客户端调试"),
            "description": qsTr("连接远端 104 服务端，读取点表、收发报文并执行控制"),
            "iconName": "computer",
            "actionText": qsTr("进入客户端"),
            "bullets": [
                qsTr("连接远端 104 服务端"),
                qsTr("读取点表并实时监视数据"),
                qsTr("发送控制命令并查看响应")
            ]
        },
        {
            "modeId": "iec104-server",
            "title": qsTr("模拟服务端"),
            "description": qsTr("在本机监听，维护模拟点表并响应客户端"),
            "iconName": "database",
            "actionText": qsTr("进入服务端"),
            "bullets": [
                qsTr("设置监听端口和最大客户端数"),
                qsTr("维护模拟点表与实时值"),
                qsTr("响应读取、控制与总召请求")
            ]
        }
    ]

    Iec104Workspace {
        id: workspace
        anchors.fill: parent
        currentTool: window.activeModeId.length > 0
                     ? window.activeModeId : window.selectedModeId
    }
}
