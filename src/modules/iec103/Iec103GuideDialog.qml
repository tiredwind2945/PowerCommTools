import PowerComm.Controls
import PowerComm.Iec103

ToolGuideDialog {
    guideKey: "103"
    title: qsTr("PowerComm103 使用说明")
    chapters: Iec103Guide.chapters
}
