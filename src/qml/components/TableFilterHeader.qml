pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

Item {
    id: root

    required property var labels
    required property var defaultFractions
    property var minimumColumnWidths: []
    property var filterEnabledColumns: []
    property var currentFractions: []
    // 被右键菜单隐藏的列索引。隐藏列宽度归零后把其份额按比例
    // 分给其余可见列，columnWidth/columnAt 因此无需感知隐藏状态。
    property var hiddenColumns: []
    // Repeater 委托创建时登记各列过滤输入框引用，供 clearColumnFilter 使用。
    property var filterFields: []
    // 列布局持久化钩子：由页面提供读写回调，表头自身不依赖服务模块。
    // loadColumnState 返回 { fractions: [...], hidden: [...] }。
    property var loadColumnState: null
    property var saveColumnState: null
    // 恢复完成前不写回，避免初始默认值覆盖已保存布局。
    property bool columnStateReady: false
    property bool filtersVisible: true
    property string headerObjectNamePrefix
    property string filterObjectNamePrefix
    property string filterPlaceholder
    property string filterAccessibleName
    /// 列可见性菜单：页面用于主动收起，回归用例用于检查弹出位置。
    readonly property alias columnVisibilityMenu: columnMenu

    implicitHeight: Theme.tableHeaderHeight + (filtersVisible ? 31 : 0)

    signal filterTextEdited(int column, string text)

    function normalizedFractions(source) {
        const count = root.labels.length
        let result = []
        let total = 0
        for (let column = 0; column < count; ++column) {
            const value = column < source.length && Number(source[column]) > 0
                ? Number(source[column]) : 1
            result.push(value)
            total += value
        }
        if (total <= 0)
            return result
        for (let column = 0; column < result.length; ++column)
            result[column] /= total
        return result
    }

    function effectiveFractions() {
        return root.currentFractions.length === root.labels.length
            ? root.currentFractions : root.normalizedFractions(root.defaultFractions)
    }

    function columnWidth(column, availableWidth) {
        const fractions = root.effectiveFractions()
        return column >= 0 && column < fractions.length
            ? availableWidth * fractions[column] : 0
    }

    function columnAt(x, availableWidth) {
        const fractions = root.effectiveFractions()
        let offset = 0
        for (let column = 0; column < fractions.length; ++column) {
            offset += availableWidth * fractions[column]
            if (x < offset)
                return column
        }
        return fractions.length > 0 ? fractions.length - 1 : -1
    }

    function minimumWidth(column) {
        return column < root.minimumColumnWidths.length
            ? Number(root.minimumColumnWidths[column]) : 48
    }

    function isColumnHidden(column) {
        return root.hiddenColumns.includes(column)
    }

    // 清空一列的过滤框并同步通知外部（Controller）清除该列过滤条件，
    // 避免列被隐藏后残留一个不可见的过滤条件。
    function clearColumnFilter(column) {
        const field = root.filterFields[column]
        if (!field || field.text.length === 0)
            return
        field.text = ""
        root.filterTextEdited(column, "")
    }

    function visibleColumnCount() {
        return root.labels.length - root.hiddenColumns.length
    }

    // 隐藏一列：该列份额清零后按比例摊给剩余可见列，保持总份额为 1。
    // 至少保留一个可见列。
    function hideColumn(column) {
        if (column < 0 || column >= root.labels.length || isColumnHidden(column))
            return
        if (visibleColumnCount() <= 1)
            return
        clearColumnFilter(column)
        const fractions = root.effectiveFractions().slice()
        fractions[column] = 0
        let total = 0
        for (const value of fractions)
            total += value
        if (total <= 0)
            return
        for (let index = 0; index < fractions.length; ++index)
            fractions[index] /= total
        root.currentFractions = fractions
        root.hiddenColumns = root.hiddenColumns.concat([column])
        syncColumnActions()
    }

    // 恢复单个隐藏列：该列回到默认份额，可见列保持相对比例让出空间，
    // 整体仍归一化到 1。
    function showColumn(column) {
        if (!isColumnHidden(column))
            return
        const defaults = root.normalizedFractions(root.defaultFractions)
        const fractions = root.effectiveFractions().slice()
        const share = defaults[column]
        const visibleScale = Math.max(0, 1 - share)
        let total = 0
        for (let index = 0; index < fractions.length; ++index) {
            fractions[index] = index === column
                ? share : fractions[index] * visibleScale
            total += fractions[index]
        }
        if (total > 0)
            for (let index = 0; index < fractions.length; ++index)
                fractions[index] /= total
        root.currentFractions = fractions
        root.hiddenColumns = root.hiddenColumns.filter(
            hiddenColumn => hiddenColumn !== column)
        syncColumnActions()
    }

    // 恢复全部隐藏列。
    function showAllColumns() {
        const hidden = root.hiddenColumns.slice()
        for (const column of hidden)
            showColumn(column)
        syncColumnActions()
    }

    // 回写列菜单各 Action 的勾选状态：条目被点击后 Action.checked 的
    // 声明式绑定即失效，hiddenColumns 后续变化不再自动同步，这里按
    // 当前显隐状态强制刷新。
    function syncColumnActions() {
        for (let column = 0; column < root.labels.length; ++column) {
            const item = columnMenu.itemAt(column)
            const action = item ? item.action : null
            if (action && action.checkable)
                action.checked = !isColumnHidden(column)
        }
    }

    function filterEnabled(column) {
        return root.filterEnabledColumns.length === 0
            || column >= root.filterEnabledColumns.length
            || Boolean(root.filterEnabledColumns[column])
    }

    function resizeBoundary(column, requestedWidth) {
        if (column < 0 || column >= root.labels.length - 1 || root.width <= 0)
            return
        if (isColumnHidden(column) || isColumnHidden(column + 1))
            return
        const currentWidth = root.columnWidth(column, root.width)
        const nextWidth = root.columnWidth(column + 1, root.width)
        const combinedWidth = currentWidth + nextWidth
        const minimumCurrent = root.minimumWidth(column)
        const minimumNext = root.minimumWidth(column + 1)
        if (combinedWidth < minimumCurrent + minimumNext)
            return
        const adjustedWidth = Math.max(minimumCurrent,
            Math.min(requestedWidth, combinedWidth - minimumNext))
        const fractions = root.effectiveFractions().slice()
        fractions[column] = adjustedWidth / root.width
        fractions[column + 1] = (combinedWidth - adjustedWidth) / root.width
        root.currentFractions = fractions
    }

    function validStoredFractions(stored) {
        if (!stored || stored.length !== root.labels.length)
            return null
        const fractions = []
        let total = 0
        for (let index = 0; index < stored.length; ++index) {
            const value = Number(stored[index])
            if (!isFinite(value) || value < 0)
                return null
            fractions.push(value)
            total += value
        }
        if (total <= 0)
            return null
        for (let index = 0; index < fractions.length; ++index)
            fractions[index] /= total
        return fractions
    }

    function validStoredHidden(stored) {
        if (!stored)
            return []
        const hidden = []
        for (let index = 0; index < stored.length; ++index) {
            const column = Number(stored[index])
            if (column >= 0 && column < root.labels.length && !hidden.includes(column))
                hidden.push(column)
        }
        // 至少保留一列可见：保存值被外部破坏时回退为全部可见。
        return hidden.length < root.labels.length ? hidden : []
    }

    function scheduleColumnStateSave() {
        if (!root.columnStateReady || !root.saveColumnState)
            return
        columnStateTimer.restart()
    }

    function persistColumnState() {
        if (!root.saveColumnState)
            return
        root.saveColumnState({
            fractions: root.currentFractions,
            hidden: root.hiddenColumns
        })
    }

    Timer {
        id: columnStateTimer
        interval: 400
        onTriggered: root.persistColumnState()
    }

    onCurrentFractionsChanged: scheduleColumnStateSave()
    onHiddenColumnsChanged: scheduleColumnStateSave()

    Component.onCompleted: {
        const stored = root.loadColumnState ? root.loadColumnState() : null
        const storedFractions = stored ? validStoredFractions(stored.fractions) : null
        currentFractions = storedFractions ? storedFractions
                                           : normalizedFractions(defaultFractions)
        hiddenColumns = stored ? validStoredHidden(stored.hidden) : []
        columnStateReady = true
    }

    Row {
        anchors.fill: parent

        Repeater {
            model: root.labels

            Rectangle {
                id: headerCell
                required property int index
                required property var modelData
                objectName: root.headerObjectNamePrefix + index
                visible: !root.isColumnHidden(headerCell.index)
                width: root.columnWidth(index, root.width)
                height: root.height
                color: root.filtersVisible ? Theme.surface : Theme.surfaceBlue
                border.color: Theme.divider

                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    height: Theme.tableHeaderHeight
                    color: Theme.surfaceBlue

                    Label {
                        anchors.fill: parent
                        leftPadding: 9
                        rightPadding: 7
                        text: headerCell.modelData
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                        font.weight: Font.DemiBold
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                    }

                    // 右键表头标签区弹出列可见性菜单；列宽拖拽把手
                    // 只接受左键，右键在把手区域内仍会落到这里。
                    MouseArea {
                        acceptedButtons: Qt.RightButton
                        anchors.fill: parent
                        cursorShape: Qt.ArrowCursor
                        onClicked: mouse => {
                            const position = mapToItem(root, mouse.x, mouse.y)
                            columnMenu.popup(position.x, position.y)
                        }
                    }
                }

                AppTextField {
                    id: filterField
                    objectName: root.filterObjectNamePrefix + headerCell.index
                    Component.onCompleted: root.filterFields[headerCell.index] = filterField
                    visible: root.filtersVisible && root.filterEnabled(headerCell.index)
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.margins: 3
                    height: 25
                    leftPadding: 6
                    rightPadding: 5
                    placeholderText: root.filterPlaceholder
                    font.pixelSize: Theme.fontSmall
                    Accessible.name: root.filterAccessibleName.length > 0
                        ? root.filterAccessibleName.arg(headerCell.modelData) : ""
                    onTextEdited: root.filterTextEdited(headerCell.index, text)
                    background: Rectangle {
                        radius: 4
                        color: parent.activeFocus ? Theme.accentSoft
                            : parent.hovered ? Theme.surfaceBlue : Theme.surfaceMuted
                    }
                }

                MouseArea {
                    id: resizeHandle
                    property real pressPosition: 0
                    property real pressWidth: 0
                    acceptedButtons: Qt.LeftButton
                    visible: headerCell.index < root.labels.length - 1
                    anchors.top: parent.top
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    width: 9
                    z: 2
                    hoverEnabled: true
                    cursorShape: Qt.SplitHCursor
                    preventStealing: true
                    onPressed: mouse => {
                        pressPosition = mapToItem(root, mouse.x, mouse.y).x
                        pressWidth = headerCell.width
                    }
                    onPositionChanged: mouse => {
                        if (!pressed)
                            return
                        const position = mapToItem(root, mouse.x, mouse.y).x
                        root.resizeBoundary(headerCell.index,
                            pressWidth + position - pressPosition)
                    }

                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.top: parent.top
                        anchors.bottom: parent.bottom
                        width: resizeHandle.containsMouse || resizeHandle.pressed ? 2 : 1
                        color: resizeHandle.containsMouse || resizeHandle.pressed
                            ? Theme.accent : Theme.divider
                    }
                }
            }
        }
    }

    // 右键表头弹出的列可见性菜单：逐列勾选显示/隐藏，
    // 末项一键恢复全部列。动态列条目用 Action 注入：AppMenu 设置了
    // delegate，Item 型条目经 insertItem 会被自身与 delegate 克隆
    // 各渲染一份造成重影；Action 不可视，由 delegate 唯一渲染。
    AppMenu {
        id: columnMenu

        Instantiator {
            model: root.labels

            delegate: Action {
                required property int index
                required property var modelData
                text: modelData
                checkable: true
                checked: !root.isColumnHidden(index)
                enabled: root.isColumnHidden(index) || root.visibleColumnCount() > 1
                onTriggered: {
                    if (checked)
                        root.showColumn(index)
                    else
                        root.hideColumn(index)
                    // 勾选动作会破坏 checked 的声明式绑定，按最终状态回写。
                    checked = !root.isColumnHidden(index)
                }
            }

            onObjectAdded: (index, object) => columnMenu.insertAction(index, object)
            onObjectRemoved: (index, object) => columnMenu.removeAction(object)
        }

        MenuSeparator {}

        AppMenuItem {
            text: qsTr("显示全部列")
            iconName: "eye"
            enabled: root.hiddenColumns.length > 0
            onTriggered: root.showAllColumns()
        }
    }
}
