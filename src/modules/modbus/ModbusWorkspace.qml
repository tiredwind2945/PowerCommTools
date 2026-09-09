import QtQuick
import QtQuick.Layouts
import PowerCommTools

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

        PlaceholderPage {
            objectName: "page_modbus_tcp"
            title: qsTr("Modbus TCP 调试")
            subtitle: qsTr("Modbus TCP 客户端调试工具尚未接入")
            iconName: "network"
        }
        PlaceholderPage {
            objectName: "page_modbus_rtu"
            title: qsTr("Modbus RTU 调试")
            subtitle: qsTr("Modbus RTU 串口调试工具尚未接入")
            iconName: "link"
        }
    }
}