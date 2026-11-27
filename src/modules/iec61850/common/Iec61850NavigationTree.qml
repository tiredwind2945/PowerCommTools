import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.IEC61850

Item {
    id: root
    required property var rows
    property string searchPlaceholder: qsTr("搜索节点…")
    property int selectedIndex: 5
    property int searchFontPixelSize: 11
    property int rowFontPixelSize: 12
    property int rowHeight: 30
    property var collapsedNodes: ({})
    signal rowActivated(int rowIndex, var rowData)

    // 搜索时直接显示匹配节点，不受其祖先的折叠状态影响。
    readonly property var visibleRows: {
        const text = searchField.text.trim().toLowerCase()
        const source = root.rows || []
        const result = []
        const path = []
        let hiddenBelowDepth = -1
        for (let index = 0; index < source.length; ++index) {
            const row = source[index]
            const depth = row && row.depth !== undefined ? Number(row.depth) : 0
            const label = row && row.label !== undefined ? String(row.label) : ""
            const nextRow = index + 1 < source.length ? source[index + 1] : null
            const hasChildren = nextRow && Number(nextRow.depth) > depth
            path.length = depth
            path.push(label)
            const key = JSON.stringify(path)
            const collapsed = root.collapsedNodes[key] === true

            if (hiddenBelowDepth >= 0 && depth <= hiddenBelowDepth)
                hiddenBelowDepth = -1
            const hidden = hiddenBelowDepth >= 0
            if (text.length > 0 ? label.toLowerCase().indexOf(text) >= 0 : !hidden)
                result.push({ data: row, sourceIndex: index, key: key,
                              hasChildren: hasChildren, collapsed: collapsed })
            if (!hidden && hasChildren && collapsed)
                hiddenBelowDepth = depth
        }
        return result
    }

    function toggleNode(key) {
        const next = Object.assign({}, root.collapsedNodes)
        if (next[key])
            delete next[key]
        else
            next[key] = true
        root.collapsedNodes = next
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 7

        AppTextField {
            id: searchField
            objectName: "le_61850_fullmodel_search"
            Layout.fillWidth: true
            implicitHeight: 30
            placeholderText: root.searchPlaceholder
            font.pixelSize: root.searchFontPixelSize
            leftPadding: 28
            background: Rectangle {
                radius: 5
                color: Theme.surface
                border.color: parent.activeFocus ? Theme.accent : Theme.border
            }
            AppIcon {
                anchors.left: parent.left
                anchors.leftMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                name: "search"
                iconSize: 13
                iconColor: Theme.mutedText
            }
        }

        ListView {
            id: treeView
            objectName: "lsv_61850_fullmodel"
            Layout.fillWidth: true
            Layout.fillHeight: true
            model: root.visibleRows
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: AppScrollBar {
                policy: ScrollBar.AsNeeded
            }

            Label {
                anchors.centerIn: parent
                width: parent.width - 24
                visible: treeView.count === 0
                text: qsTr("没有匹配的节点")
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                color: Theme.mutedText
                font.pixelSize: Theme.fontSmall
            }

            delegate: Rectangle {
                id: treeRow
                required property int index
                required property var modelData
                readonly property var rowData: modelData.data
                readonly property int rowDepth: rowData && rowData.depth !== undefined
                    ? Number(rowData.depth) : 0
                readonly property string rowLabel: rowData && rowData.label !== undefined
                    ? String(rowData.label) : ""
                readonly property string rowIcon: rowData && rowData.icon !== undefined
                    ? String(rowData.icon) : "document"
                width: treeView.width
                height: root.rowHeight
                radius: 4
                color: modelData.sourceIndex === root.selectedIndex ? Theme.accentSoft : mouseArea.containsMouse ? Theme.surfaceMuted : "transparent"

                Row {
                    anchors.fill: parent
                    anchors.leftMargin: treeRow.rowDepth * 15 + 4
                    spacing: 5

                    AppIcon {
                        width: 12
                        height: parent.height
                        visible: treeRow.modelData.hasChildren && searchField.text.trim().length === 0
                        name: "chevron"
                        rotation: treeRow.modelData.collapsed ? 0 : 90
                        iconSize: 10
                        iconColor: Theme.mutedText
                    }
                    AppIcon {
                        width: 14
                        height: parent.height
                        name: treeRow.rowIcon
                        iconSize: 12
                        iconColor: treeRow.modelData.sourceIndex === root.selectedIndex ? Theme.accent : Theme.accentDark
                    }
                    Label {
                        height: parent.height
                        text: treeRow.rowLabel
                        verticalAlignment: Text.AlignVCenter
                        color: treeRow.modelData.sourceIndex === root.selectedIndex ? Theme.accentDark : Theme.secondaryText
                        font.pixelSize: root.rowFontPixelSize
                    }
                }

                MouseArea {
                    id: mouseArea
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        const item = treeRow.modelData
                        root.selectedIndex = item.sourceIndex
                        if (item.hasChildren && searchField.text.trim().length === 0)
                            root.toggleNode(item.key)
                        root.rowActivated(item.sourceIndex, item.data)
                    }
                }
            }
        }
    }
}
