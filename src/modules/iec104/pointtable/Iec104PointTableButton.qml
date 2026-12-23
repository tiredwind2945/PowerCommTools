import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

// 主按钮仍直达文件导入，右侧箭头提供其他点表操作。
RowLayout {
    id: root
    required property string buttonName
    required property string targetName
    required property bool hasTable
    signal requested(Item menuAnchor)
    spacing: 0

    AppToolButton {
        objectName: root.buttonName
        text: root.hasTable ? qsTr("更换点表") : qsTr("导入点表")
        Accessible.name: root.targetName + " · " + text
        onClicked: root.requested(null)
    }
    AppToolButton {
        id: menuButton
        objectName: root.buttonName + "_menu"
        Layout.preferredWidth: 22
        padding: 2
        Accessible.name: root.targetName + " · " + qsTr("更多点表操作")
        ToolTip.visible: hovered
        ToolTip.delay: 400
        ToolTip.text: qsTr("更多点表操作")
        onClicked: root.requested(menuButton)
        contentItem: ModernIcon {
            name: "chevron-down"
            iconSize: 16
            iconColor: menuButton.enabled ? Theme.accentDark : Theme.mutedText
        }
    }
}
