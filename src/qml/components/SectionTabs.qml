import QtQuick
import QtQuick.Controls
import PowerComm.Controls

// 分段式页签：浅色凹槽容器 + 白色浮起的活动页签。
TabBar {
    id: root
    required property var titles
    // titles 传"源文"（QT_TR_NOOP），由页签按钮在委托内翻译：
    // 语言切换只更新按钮文本，不重建数组，页签选择得以保留。
    property string translationContext: ""
    // 与 titles 一一对应的可用状态；缺省或越界时页签视为可用。
    property var enabledFlags: []
    // 与 titles 一一对应的悬浮说明；仅在页签被置灰时显示。
    property var tooltips: []
    property var tabCounts: []
    property var tabStatuses: []

    signal tabActivated(int index)

    spacing: 3
    padding: 3
    implicitHeight: 38

    background: Rectangle {
        radius: 10
        color: Theme.surfaceMuted
        border.width: 1
        border.color: Theme.border
    }

    Repeater {
        model: root.titles
        TabButton {
            id: tabButton
            property int tabIndex: index
            readonly property bool active: root.currentIndex === tabIndex
            readonly property bool available: tabIndex >= root.enabledFlags.length
                || root.enabledFlags[tabIndex] !== false
            readonly property string title: root.translationContext.length > 0
                ? qsTranslate(root.translationContext, modelData) : modelData
            readonly property string titleWithCount: tabIndex < root.tabCounts.length
                ? "%1（%2）".arg(title).arg(root.tabCounts[tabIndex] || 0) : title
            readonly property string tabStatus: root.tabStatuses[tabIndex] ?? ""
            text: tabStatus.length > 0 ? "%1 · %2".arg(titleWithCount).arg(tabStatus) : titleWithCount
            onClicked: root.tabActivated(tabIndex)
            enabled: available
            opacity: available ? 1 : 0.4
            implicitHeight: 32
            implicitWidth: Math.max(88, contentItem.implicitWidth + 28)
            font.pixelSize: 13
            font.weight: active ? Font.DemiBold : Font.Medium
            contentItem: Text {
                text: tabButton.text
                color: tabButton.active ? Theme.accentDark : Theme.secondaryText
                font: tabButton.font
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                Behavior on color { ColorAnimation { duration: 120 } }
            }
            background: Rectangle {
                radius: 8
                color: tabButton.active ? Theme.surface
                    : tabButton.hovered ? Theme.surfaceBlue : "transparent"
                border.width: tabButton.active ? 1 : 0
                border.color: Theme.border
            }
            ToolTip.visible: hovered && !available
                && tabIndex < root.tooltips.length
            ToolTip.delay: 400
            ToolTip.text: root.tooltips.length > tabIndex
                ? root.tooltips[tabIndex] : ""
        }
    }
}
