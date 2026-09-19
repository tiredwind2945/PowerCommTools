import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

// 连接/监听状态药丸：圆点 + 文本 + 圆角底色。
// 颜色由调用方按当前状态给出，客户端连接状态与服务端监听状态共用该结构。
Rectangle {
    id: root

    required property string label
    property color dotColor: Theme.mutedText
    property color labelColor: Theme.secondaryText
    property color fillColor: Theme.surfaceMuted
    property color borderColor: Theme.border

    implicitWidth: pillLabel.implicitWidth + 32
    implicitHeight: 28
    radius: 14
    color: root.fillColor
    border.color: root.borderColor

    RowLayout {
        anchors.centerIn: parent
        spacing: 6

        Rectangle {
            Layout.preferredWidth: 8
            Layout.preferredHeight: 8
            radius: 4
            color: root.dotColor
        }

        Label {
            id: pillLabel
            text: root.label
            color: root.labelColor
            font.pixelSize: Theme.fontSmall
            font.weight: Font.DemiBold
        }
    }
}
