import QtQuick
import QtQuick.Controls
import PowerComm.AppSupport
import PowerComm.Modbus

ProtocolApplicationWindow {
    id: window
    applicationTitle: "PowerCommModbus"
    documentationButtonVisible: true
    onDocumentationRequested: guide.open()

    ModbusGuideDialog {
        id: guide
        parent: Overlay.overlay
        anchors.centerIn: parent
    }
    showModeInTitleBar: false
    minimumWidth: Math.min(980, usableWidth)
    minimumHeight: Math.min(650, usableHeight)
    selectedModeId: "modbus-tcp"
    modeSelectorSubtitle: qsTr("选择本次要使用的 Modbus 调试方式")
    diagnosticLogControllers: [workspace.tcpLogController, workspace.rtuLogController,
                               workspace.simulatorLogController]
    modeOptions: [
        {
            "modeId": "modbus-tcp",
            "title": qsTr("TCP 主站调试"),
            "description": qsTr("通过 TCP 连接从站，读取数据、单次写入或核对事务"),
            "iconName": "network",
            "actionText": qsTr("进入 TCP 主站"),
            "bullets": [
                qsTr("发送真实的 TCP 读写请求"),
                qsTr("检查 MBAP/PDU 原始字节"),
                qsTr("查看响应和异常日志")
            ]
        },
        {
            "modeId": "modbus-rtu",
            "title": qsTr("RTU 主站调试"),
            "description": qsTr("通过真实串口发送 RTU 请求，解析响应与 CRC 校验结果"),
            "iconName": "terminal",
            "actionText": qsTr("进入 RTU 主站"),
            "bullets": [
                qsTr("配置串口与帧格式"),
                qsTr("发送 03、04、06、10 请求"),
                qsTr("查看重组帧与通信日志")
            ]
        },
        {
            "modeId": "modbus-tcp-simulator",
            "title": qsTr("TCP 设备模拟"),
            "description": qsTr("在本机模拟电表，供主站读值和核对地址"),
            "iconName": "table",
            "actionText": qsTr("进入设备模拟"),
            "bullets": [
                qsTr("从内置电表模板开始"),
                qsTr("手动改值或周期改变电压"),
                qsTr("监听仅限本机，不连现场")
            ]
        }
    ]

    ModbusWorkspace {
        id: workspace
        anchors.fill: parent
        currentTool: window.activeModeId.length > 0
                     ? window.activeModeId : window.selectedModeId
        showModeTabs: window.activeModeId.length > 0
        onToolRequested: toolKey => window.activateMode(toolKey)
    }
}
