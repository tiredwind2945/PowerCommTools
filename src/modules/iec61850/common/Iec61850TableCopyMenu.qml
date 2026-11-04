import QtQuick
import QtQuick.Controls
import PowerComm.Controls

// IEC 61850 表格右键复制菜单：客户端点表与报告条目表共用。
//
// 与 IEC104 的同名组件职责相同，但 61850 表格只提供"复制对象引用 / 复制整行"：
// 引用是现场跨系统对点时真正需要带走的内容，逐单元格复制没有额外价值。
Item {
    id: root

    /// 目标 ListView。
    required property var target
    /// 委托中承载引用的属性名（点表为 pointReference，报告条目为 entryReference）。
    required property string referenceProperty
    /// function(item) -> string：整行文本（各列以制表符分隔）。
    required property var rowTextProvider
    /// function(text)：写入剪贴板。
    required property var copyHandler

    default property alias pageItems: contextMenu.contentData

    readonly property alias rightClickedItem: internal.rightClickedItem
    /// 菜单对象：页面可用它主动收起，回归用例用来检查弹出位置。
    readonly property alias menu: contextMenu

    anchors.fill: parent

    QtObject {
        id: internal
        property var rightClickedItem: null
    }

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: (eventPoint, button) => {
            // indexAt() 按内容坐标工作，必须补上滚动量，否则滚动后永远命中 -1。
            const viewport = root.mapToItem(root.target, eventPoint.position.x,
                                            eventPoint.position.y)
            const rowIndex = root.target.indexAt(viewport.x,
                                                 viewport.y + root.target.contentY)
            internal.rightClickedItem = rowIndex >= 0 ? root.target.itemAtIndex(rowIndex) : null
            contextMenu.parent = root.target
            const y = Math.min(viewport.y, root.target.height - contextMenu.implicitHeight)
            const x = Math.min(viewport.x, root.target.width - contextMenu.implicitWidth)
            contextMenu.popup(Math.max(0, x), Math.max(0, y))
        }
    }

    AppMenu {
        id: contextMenu

        AppMenuItem {
            text: qsTr("复制对象引用")
            iconName: "copy"
            enabled: internal.rightClickedItem !== null
            onTriggered: {
                const item = internal.rightClickedItem
                if (!item)
                    return
                const reference = item[root.referenceProperty]
                root.copyHandler(reference === undefined ? "" : String(reference))
            }
        }

        AppMenuItem {
            text: qsTr("复制整行")
            iconName: "copy"
            enabled: internal.rightClickedItem !== null
            onTriggered: root.copyHandler(root.rowTextProvider(internal.rightClickedItem))
        }

        MenuSeparator {}
    }
}
