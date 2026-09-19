import QtQuick
import QtQuick.Controls
import PowerComm.Controls

// 表格右键复制菜单：客户端实时数据表与服务端点表共用。
// 负责右键命中行列、复制单元格/整行；页面专有菜单项通过默认属性追加，
// 语法与普通 AppMenu 子项一致（内置项与追加项之间已有分隔符）。
Item {
    id: root

    /// 目标 ListView。
    required property var target
    /// 表头（TableFilterHeader），用于把横坐标换算成列号。
    required property var header
    /// 不可复制的引导列数量：客户端为 0，服务端的选择列占 1 列。
    property int leadingColumns: 0
    /// function(row) -> string：整行文本（各列以制表符分隔）。
    required property var rowTextProvider
    /// function(text)：写入剪贴板。
    required property var copyHandler

    default property alias pageItems: contextMenu.contentData

    readonly property alias rightClickedItem: internal.rightClickedItem
    readonly property alias rightClickedColumn: internal.rightClickedColumn
    /// 菜单对象：页面可用来主动收起，回归用例用来检查弹出位置。
    readonly property alias menu: contextMenu

    anchors.fill: parent

    function cellTextFor(row, column) {
        if (!row)
            return ""
        const cells = root.rowTextProvider(row).split("\t")
        const index = column - root.leadingColumns
        return index >= 0 && index < cells.length ? cells[index] : ""
    }

    QtObject {
        id: internal
        property var rightClickedItem: null
        property int rightClickedColumn: -1
    }

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: (eventPoint, button) => {
            // 本项可能被声明在与列表同级处（本项坐标即视口坐标），也可能被声明在
            // 列表内部而落在内容层；统一换算到列表视口坐标再往下算。
            const viewport = root.mapToItem(root.target, eventPoint.position.x,
                                            eventPoint.position.y)
            // indexAt()/itemAt() 按文档使用内容坐标，需要补上当前滚动量；
            // 只传视口坐标会让列表在滚动后一律返回 -1，菜单项全部失效。
            const rowIndex = root.target.indexAt(viewport.x,
                                                 viewport.y + root.target.contentY)
            internal.rightClickedItem = rowIndex >= 0
                ? root.target.itemAtIndex(rowIndex) : null
            internal.rightClickedColumn = root.header.columnAt(viewport.x,
                                                               root.target.width)
            // 菜单以列表为父项，popup() 坐标即列表视口坐标，
            // 跟随滚动与尺寸变化保持正确。
            contextMenu.parent = root.target
            const y = Math.min(viewport.y,
                               root.target.height - contextMenu.implicitHeight)
            const x = Math.min(viewport.x,
                               root.target.width - contextMenu.implicitWidth)
            contextMenu.popup(Math.max(0, x), Math.max(0, y))
        }
    }

    AppMenu {
        id: contextMenu

        AppMenuItem {
            text: qsTr("复制内容")
            iconName: "copy"
            enabled: internal.rightClickedItem !== null
                && internal.rightClickedColumn >= root.leadingColumns
            onTriggered: root.copyHandler(
                root.cellTextFor(internal.rightClickedItem,
                                 internal.rightClickedColumn))
        }

        AppMenuItem {
            text: qsTr("复制整行")
            iconName: "copy"
            enabled: internal.rightClickedItem !== null
            onTriggered: root.copyHandler(
                root.rowTextProvider(internal.rightClickedItem))
        }

        MenuSeparator {}
    }
}
