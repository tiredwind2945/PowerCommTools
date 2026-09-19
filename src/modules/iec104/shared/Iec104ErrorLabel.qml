import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

// 参数校验与运行期错误的统一提示样式；message 为空时不占位。
Label {
    id: root

    property string message: ""

    Layout.fillWidth: true
    visible: message.length > 0
    text: message
    color: Theme.danger
    font.pixelSize: Theme.fontSmall
    wrapMode: Text.Wrap
}
