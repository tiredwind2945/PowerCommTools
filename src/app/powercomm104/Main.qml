import QtQuick
import PowerComm.AppSupport
import PowerComm.IEC104

ProtocolApplicationWindow {
    id: window
    applicationTitle: "PowerComm104"
    diagnosticLogControllers: workspace.clientLogControllers.concat([workspace.serverLogController])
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
            "description": qsTr("本机监听 2404 端口，维护模拟点表并响应客户端"),
            "iconName": "database",
            "actionText": qsTr("进入服务端"),
            "bullets": [
                qsTr("本机监听 2404 端口"),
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
