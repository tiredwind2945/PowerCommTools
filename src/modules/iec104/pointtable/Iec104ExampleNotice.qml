import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

Label {
    objectName: "lbl_104_example_point_table"
    Layout.fillWidth: true
    text: qsTr("IEC104 标准示例点表 · 仅供模拟，接入现场设备前请更换点表并核对 IOA。")
    color: Theme.warningText
    font.pixelSize: Theme.fontSmall
    horizontalAlignment: Text.AlignHCenter
    padding: 6
    wrapMode: Text.Wrap
    background: Rectangle { color: Theme.orangeSoft }
}
