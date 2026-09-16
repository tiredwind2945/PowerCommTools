import QtQuick
import PowerComm.AppSupport
import PowerComm.IEC61850

ProtocolApplicationWindow {
    id: window
    applicationTitle: "PowerComm61850"
    selectedModeId: "iec61850-client"
    modeSelectorSubtitle: qsTr("选择本次要使用的 IEC 61850 工作端")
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
        }
    ]

    Iec61850Workspace {
        anchors.fill: parent
        currentTool: window.activeModeId.length > 0
                     ? window.activeModeId : window.selectedModeId
        onCloseReady: window.completeClose()
    }
}
