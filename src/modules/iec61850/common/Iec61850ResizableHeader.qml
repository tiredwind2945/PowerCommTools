pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import PowerComm.Controls
import PowerComm.IEC61850

Item {
    id: root

    required property var labels
    required property var defaultFractions
    property var minimumColumnWidths: []
    property var currentFractions: []
    property bool filtersVisible: true
    property string headerObjectNamePrefix
    property string filterObjectNamePrefix
    property string filterPlaceholder
    property string filterAccessibleName

    implicitHeight: Theme.tableHeaderHeight + (filtersVisible ? 31 : 0)

    signal filterTextEdited(int column, string text)

    // 列过滤防抖：大点表下每个字符都会触发代理模型全量重过滤，逐字符提交会明显卡顿。
    // 同一列连续输入只提交最后一次，不同列各自保留待提交内容。
    property var pendingFilters: ({})
    // 与输入框同步保存当前内容，以便切换目标时可立即应用尚在防抖中的输入。
    property var filterTexts: ({})
    function queueFilter(column, text) {
        filterTexts[column] = text
        pendingFilters[column] = text
        filterDelay.restart()
    }
    function applyCurrentFilters() {
        filterDelay.stop()
        pendingFilters = ({})
        for (let column = 0; column < root.labels.length; ++column)
            root.filterTextEdited(column, root.filterTexts[column] || "")
    }
    Timer {
        id: filterDelay
        interval: 200
        onTriggered: {
            const pending = root.pendingFilters
            root.pendingFilters = ({})
            const columns = Object.keys(pending)
            for (let index = 0; index < columns.length; ++index)
                root.filterTextEdited(Number(columns[index]), pending[columns[index]])
        }
    }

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

    function minimumWidth(column) {
        return column < root.minimumColumnWidths.length
            ? Number(root.minimumColumnWidths[column]) : 48
    }

    function resizeBoundary(column, requestedWidth) {
        if (column < 0 || column >= root.labels.length - 1 || root.width <= 0)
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

    Component.onCompleted: currentFractions = normalizedFractions(defaultFractions)

    Row {
        anchors.fill: parent

        Repeater {
            model: root.labels

            Rectangle {
                id: headerCell
                required property int index
                required property var modelData
                objectName: root.headerObjectNamePrefix + index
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
                }

                AppTextField {
                    objectName: root.filterObjectNamePrefix + headerCell.index
                    visible: root.filtersVisible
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
                    onTextEdited: root.queueFilter(headerCell.index, text)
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
}
