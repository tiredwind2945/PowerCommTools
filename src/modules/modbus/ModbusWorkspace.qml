import QtQuick
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Modbus

Item {
    id: root
    property string currentTool: "modbus-tcp"
    signal toolRequested(string toolKey)

    readonly property var toolKeys: ["modbus-tcp", "modbus-rtu"]

    function toolIndex(key) {
        const index = toolKeys.indexOf(key)
        return index >= 0 ? index : 0
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: root.toolIndex(root.currentTool)

        ModbusTcpPage {}
        ModbusRtuPage {}
    }
}
