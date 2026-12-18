import PowerComm.Controls
import PowerComm.Services
import PowerComm.Modbus

ToolGuideDialog {
    guideKey: "modbus"
    title: qsTr("PowerCommModbus 使用说明")
    chapters: ModbusGuide.chaptersForLanguage(LanguageService.effectiveLanguage)
}
