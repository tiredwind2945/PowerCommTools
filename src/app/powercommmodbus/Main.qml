import QtQuick
import PowerComm.AppSupport
import PowerComm.Modbus

ProtocolApplicationWindow {
    id: window
    applicationTitle: "PowerCommModbus"
    selectedModeId: "modbus-tcp"
    modeSelectorSubtitle: qsTr("选择本次要使用的 Modbus 调试方式")
    modeOptions: [
        {
            "modeId": "modbus-tcp",
            "title": qsTr("TCP 原型调试"),
            "description": qsTr("使用确定性 MBAP/PDU 与模拟响应验证请求参数和展示流程"),
            "iconName": "network",
            "actionText": qsTr("进入 TCP 调试"),
            "bullets": [
                qsTr("编辑常用读写请求"),
                qsTr("检查 MBAP/PDU 原始字节"),
                qsTr("使用隔离的模拟响应数据")
            ]
        },
        {
            "modeId": "modbus-rtu",
            "title": qsTr("RTU 主站调试"),
            "description": qsTr("通过真实串口发送 RTU 请求，解析响应与 CRC 校验结果"),
            "iconName": "terminal",
            "actionText": qsTr("进入 RTU 调试"),
            "bullets": [
                qsTr("配置串口与帧格式"),
                qsTr("发送 03、04、06、10 请求"),
                qsTr("查看重组帧与通信日志")
            ]
        }
    ]

    ModbusWorkspace {
        anchors.fill: parent
        currentTool: window.activeModeId.length > 0
                     ? window.activeModeId : window.selectedModeId
    }
}
