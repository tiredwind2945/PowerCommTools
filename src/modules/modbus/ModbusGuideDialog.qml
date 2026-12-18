import PowerComm.Controls
import PowerComm.Modbus

ToolGuideDialog {
    guideKey: "modbus"
    title: qsTr("PowerCommModbus 使用说明")
    chapters: ModbusGuide.chapters
}
