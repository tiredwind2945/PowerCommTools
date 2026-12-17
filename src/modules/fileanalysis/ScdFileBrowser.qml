pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.FileAnalysis
import PowerComm.Controls

SplitView {
    id: root
    required property ScdViewerController controller
    property alias dataObjectTableView: objectTable
    property var dataObjectColumnWidths: ({})
    property bool scdDetailsVisible: true
    property bool compactWorkspace: false
    readonly property bool narrowWorkspace: compactWorkspace && width < 1240

    onNarrowWorkspaceChanged: {
        if (!narrowWorkspace)
            inspectorPopup.close()
    }
    onVisibleChanged: {
        if (!visible)
            inspectorPopup.close()
    }

    Connections {
        target: root.controller
        function onDocumentChanged() { root.expandPrimaryTree() }
    }

    function dataObjectColumnWidth(column) {
        const explicitWidth = root.dataObjectTableView.explicitColumnWidth(column)
        if (explicitWidth >= 0)
            return explicitWidth
        const override = root.dataObjectColumnWidths[column]
        if (override !== undefined)
            return override
        const baseWidth = root.tableColumns[column].width
        return root.compactWorkspace && column === 0
               ? baseWidth + Math.max(0, objectTable.width - root.dataObjectBaseWidth)
               : baseWidth
    }

    function resizeDataObjectColumn(column, width) {
        const resizedWidth = Math.max(56, width)
        root.dataObjectColumnWidths[column] = resizedWidth
        root.dataObjectTableView.setColumnWidth(column, resizedWidth)
    }

    function locateComparisonObject(category, path) {
        searchField.clear()
        const target = root.controller.locateComparisonObject(category, path)
        if (!target.valid)
            return false
        treeView.expandToIndex(target)
        treeView.positionViewAtIndex(target, TableView.Contain)
        return true
    }

    function expandPrimaryTree() {
        Qt.callLater(function() {
            if (treeView.rows > 0)
                treeView.expandRecursively(0, 3)
        })
    }

    readonly property var tableColumns: [
        { "title": qsTr("名称"), "role": "name", "width": 150 },
        { "title": "CDC", "role": "cdc", "width": 64 },
        { "title": "FC", "role": "functionalConstraints", "width": 72 },
        { "title": qsTr("数据类型"), "role": "dataType", "width": 118 },
        { "title": qsTr("描述"), "role": "description", "width": 140 },
        { "title": "DataSet", "role": "dataSets", "width": 140 },
        { "title": qsTr("映射状态"), "role": "mappingStatus", "width": 78 }
    ]

    readonly property int dataObjectBaseWidth: tableColumns.reduce((sum, column) => sum + column.width, 0)

    objectName: "sp_scd_columns"
    orientation: Qt.Horizontal

    handle: Rectangle {
        implicitWidth: 9
        color: "transparent"
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.verticalCenter: parent.verticalCenter
            width: SplitHandle.hovered || SplitHandle.pressed ? 3 : 1
            height: parent.height - 18
            radius: 2
            color: SplitHandle.pressed ? Theme.accent
                   : SplitHandle.hovered ? Theme.controlBorderHover : Theme.border
        }
    }

    Panel {
        objectName: "pnl_scd_tree"
        SplitView.minimumWidth: root.compactWorkspace ? 210 : 240
        SplitView.preferredWidth: root.compactWorkspace ? 228 : SplitView.minimumWidth
        contentPadding: 11

        ColumnLayout {
            anchors.fill: parent
            spacing: 8

            RowLayout {
                Layout.fillWidth: true
                Label {
                    Layout.fillWidth: true
                    text: qsTr("模型树")
                    color: Theme.primaryText
                    font.pixelSize: 15
                    font.weight: Font.Bold
                }
                AppComboBox {
                    Layout.preferredWidth: 108
                    implicitHeight: 30
                    model: [qsTr("逻辑模型")]
                    font.pixelSize: 10
                }
            }

            AppTextField {
                id: searchField
                objectName: "le_scd_search"
                Layout.fillWidth: true
                implicitHeight: 34
                enabled: root.controller.hasDocument
                placeholderText: qsTr("搜索 IED、LD、LN、DO…")
                leftPadding: 31
                font.pixelSize: 11
                onTextChanged: {
                    root.controller.setSearchText(text)
                    root.expandPrimaryTree()
                }
                background: Rectangle {
                    radius: Theme.radiusSmall
                    color: Theme.surface
                    border.color: parent.activeFocus ? Theme.accent : Theme.border
                }
                ModernIcon {
                    anchors.left: parent.left
                    anchors.leftMargin: 9
                    anchors.verticalCenter: parent.verticalCenter
                    name: "search"
                    iconSize: 14
                    iconColor: Theme.mutedText
                }
            }

            TreeView {
                id: treeView
                objectName: "tree_scd_model"
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: root.controller.treeModel
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }

                delegate: Item {
                    id: treeDelegate
                    required property TreeView treeView
                    required property bool isTreeNode
                    required property bool expanded
                    required property bool hasChildren
                    required property int depth
                    required property int row
                    required property int column
                    required property string nodeIcon
                    required property string nodeName
                    required property string nodePath
                    implicitWidth: treeView.width
                    implicitHeight: 29

                    Rectangle {
                        anchors.fill: parent
                        radius: 5
                        color: root.controller.currentLocation === treeDelegate.nodePath ? Theme.accentSoft
                              : treeMouse.containsMouse ? Theme.surfaceMuted : "transparent"
                    }

                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: treeDelegate.depth * 17 + 4
                        anchors.rightMargin: 4
                        spacing: 6

                        AppToolButton {
                            width: 18
                            height: parent.height
                            visible: treeDelegate.isTreeNode && treeDelegate.hasChildren
                            background: Item {}
                            contentItem: ModernIcon {
                                name: "chevron"
                                iconSize: 11
                                rotation: treeDelegate.expanded ? 90 : 0
                                iconColor: Theme.mutedText
                            }
                            onClicked: treeDelegate.treeView.toggleExpanded(treeDelegate.row)
                        }
                        Item {
                            width: 18
                            height: parent.height
                            visible: !treeDelegate.isTreeNode || !treeDelegate.hasChildren
                        }
                        ModernIcon {
                            width: 17
                            height: parent.height
                            name: treeDelegate.nodeIcon
                            iconSize: 15
                            iconColor: root.controller.currentLocation === treeDelegate.nodePath
                                       ? Theme.accent : Theme.accentDark
                        }
                        Label {
                            width: Math.max(30, treeView.width - parent.x - x - 8)
                            height: parent.height
                            text: treeDelegate.nodeName
                            verticalAlignment: Text.AlignVCenter
                            color: root.controller.currentLocation === treeDelegate.nodePath
                                   ? Theme.accentDark : Theme.secondaryText
                            font.pixelSize: 11
                            font.weight: root.controller.currentLocation === treeDelegate.nodePath
                                         ? Font.DemiBold : Font.Normal
                            elide: Text.ElideRight
                        }
                    }

                    MouseArea {
                        id: treeMouse
                        anchors.fill: parent
                        anchors.leftMargin: treeDelegate.depth * 17 + 22
                        hoverEnabled: true
                        onClicked: {
                            root.controller.selectNode(treeDelegate.treeView.index(
                                                      treeDelegate.row,
                                                      treeDelegate.column))
                        }
                        onDoubleClicked: {
                            if (treeDelegate.hasChildren)
                                treeDelegate.treeView.toggleExpanded(treeDelegate.row)
                        }
                    }
                }
            }

            ColumnLayout {
                visible: !root.controller.hasDocument && !root.controller.loading
                Layout.alignment: Qt.AlignHCenter
                spacing: 8
                ModernIcon {
                    Layout.alignment: Qt.AlignHCenter
                    name: "folder"
                    iconSize: 34
                    iconColor: Theme.mutedText
                }
                Label {
                    text: qsTr("打开 SCL 文件开始浏览")
                    color: Theme.mutedText
                    font.pixelSize: 11
                }
            }
        }
    }

    SplitView {
        id: scdContentSplitView
        objectName: "sp_scd_middle_rows"
        orientation: Qt.Vertical
        SplitView.fillWidth: true
        SplitView.minimumWidth: 400

        handle: Rectangle {
            implicitHeight: 9
            color: "transparent"
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width - 18
                height: SplitHandle.hovered || SplitHandle.pressed ? 3 : 1
                radius: 2
                color: SplitHandle.pressed ? Theme.accent
                       : SplitHandle.hovered ? Theme.controlBorderHover : Theme.border
            }
        }

        Panel {
            objectName: "pnl_scd_model_details"
            SplitView.minimumHeight: root.compactWorkspace ? 205 : 220
            SplitView.preferredHeight: root.compactWorkspace
                                       ? Math.min(292, Math.max(220, parent.height * 0.43))
                                       : Math.min(340, Math.max(250, parent.height * 0.49))
            contentPadding: 0

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                RowLayout {
                    Layout.fillWidth: true
                    Layout.margins: root.compactWorkspace ? 8 : 12
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("模型详情")
                        color: Theme.primaryText
                        font.pixelSize: 15
                        font.weight: Font.Bold
                    }
                    AppButton {
                        objectName: "btn_scd_reset_filters"
                        text: qsTr("重置筛选")
                        iconName: "refresh"
                        implicitHeight: 32
                        enabled: searchField.text.length > 0
                        onClicked: searchField.clear()
                    }
                    AppButton {
                        objectName: "btn_scd_toggle_details"
                        text: (root.narrowWorkspace ? inspectorPopup.opened : root.scdDetailsVisible)
                              ? qsTr("隐藏右栏") : qsTr("显示右栏")
                        implicitHeight: 32
                        subtle: true
                        onClicked: {
                            if (root.narrowWorkspace) {
                                if (inspectorPopup.opened)
                                    inspectorPopup.close()
                                else
                                    inspectorPopup.open()
                            } else {
                                root.scdDetailsVisible = !root.scdDetailsVisible
                            }
                        }
                    }
                    AppToolButton {
                        id: copyButton
                        implicitWidth: 30
                        implicitHeight: 30
                        enabled: root.controller.currentLocation.length > 0
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("复制当前位置")
                        onClicked: root.controller.copyText(root.controller.currentLocation)
                        contentItem: ModernIcon {
                            name: "copy"
                            iconSize: 15
                            iconColor: parent.enabled ? Theme.accent : Theme.mutedText
                        }
                        background: Rectangle {
                            radius: Theme.radiusSmall
                            color: copyButton.hovered ? Theme.accentSoft : Theme.surface
                            border.color: Theme.border
                        }
                    }
                }

                Label {
                    Layout.fillWidth: true
                    Layout.leftMargin: 12
                    Layout.rightMargin: 12
                    Layout.bottomMargin: 8
                    text: root.controller.currentLocation.length > 0
                          ? qsTr("当前位置：%1").arg(root.controller.currentLocation)
                          : qsTr("请选择模型节点")
                    color: root.compactWorkspace ? Theme.secondaryText : Theme.mutedText
                    font.pixelSize: 13
                    elide: Text.ElideMiddle
                }

                Rectangle {
                    visible: root.controller.selectionTitle.length > 0
                    Layout.fillWidth: true
                    Layout.leftMargin: 12
                    Layout.rightMargin: 12
                    Layout.bottomMargin: root.compactWorkspace ? 6 : 9
                    Layout.preferredHeight: root.compactWorkspace ? 47 : 66
                    radius: 8
                    color: Theme.surfaceBlue
                    border.color: Theme.border

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: root.compactWorkspace ? 6 : 10
                        spacing: 10
                        Rectangle {
                            Layout.preferredWidth: root.compactWorkspace ? 32 : 42
                            Layout.preferredHeight: root.compactWorkspace ? 32 : 42
                            radius: 8
                            color: Theme.accent
                            Label {
                                anchors.centerIn: parent
                                text: root.controller.selectionKind
                                color: "white"
                                font.pixelSize: root.controller.selectionKind.length > 4 ? 8 : 12
                                font.weight: Font.Bold
                            }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label {
                                text: root.controller.selectionTitle
                                color: Theme.primaryText
                                font.pixelSize: 16
                                font.weight: Font.Bold
                            }
                            Label {
                                Layout.fillWidth: true
                                text: root.controller.selectionSubtitle.length > 0
                                      ? root.controller.selectionSubtitle : qsTr("IEC 61850 SCL 模型节点")
                                color: Theme.secondaryText
                                font.pixelSize: 13
                                elide: Text.ElideRight
                            }
                        }
                        Label {
                            visible: !root.compactWorkspace
                            text: root.controller.selectionKind
                            color: Theme.accentDark
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                            padding: 7
                            background: Rectangle {
                                radius: 6
                                color: Theme.surfaceBlue
                            }
                        }
                    }
                }

                ListView {
                    id: detailsList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.leftMargin: 12
                    Layout.rightMargin: 12
                    Layout.bottomMargin: 12
                    clip: true
                    model: root.controller.detailRows
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }
                    header: Column {
                        width: detailsList.width
                        visible: root.controller.selectionKind === "IED"
                                 || root.controller.selectionKind === "AccessPoint"
                        height: visible ? implicitHeight : 0
                        spacing: 6

                        Label {
                            width: parent.width
                            text: qsTr("通信地址（文件配置）")
                            color: Theme.primaryText
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                        }
                        Label {
                            visible: root.controller.communicationAddresses.length === 0
                            width: parent.width
                            height: visible ? 32 : 0
                            text: qsTr("未配置")
                            color: Theme.mutedText
                            verticalAlignment: Text.AlignVCenter
                        }
                        Flickable {
                            id: addressTable
                            objectName: "tbv_scd_communication"
                            visible: root.controller.communicationAddresses.length > 0
                            width: parent.width
                            height: visible ? addressRows.height + 12 : 0
                            contentWidth: 700
                            contentHeight: addressRows.height
                            clip: true
                            flickableDirection: Flickable.HorizontalFlick
                            boundsBehavior: Flickable.StopAtBounds
                            ScrollBar.horizontal: AppScrollBar { policy: ScrollBar.AsNeeded }

                            Column {
                                id: addressRows
                                width: addressTable.contentWidth
                                Row {
                                    Repeater {
                                        model: ["AccessPoint", qsTr("子网络"), qsTr("IP 地址"),
                                                qsTr("子网掩码"), qsTr("网关")]
                                        Rectangle {
                                            required property string modelData
                                            width: 140
                                            height: 30
                                            color: Theme.surfaceBlue
                                            border.color: Theme.divider
                                            Label {
                                                anchors.fill: parent
                                                leftPadding: 8
                                                rightPadding: 6
                                                text: parent.modelData
                                                color: Theme.secondaryText
                                                font.pixelSize: 12
                                                verticalAlignment: Text.AlignVCenter
                                                elide: Text.ElideRight
                                            }
                                        }
                                    }
                                }
                                Repeater {
                                    model: root.controller.communicationAddresses
                                    Row {
                                        id: addressRow
                                        required property int index
                                        required property var modelData
                                        objectName: "row_scd_communication_" + index
                                        Repeater {
                                            model: [addressRow.modelData.accessPoint,
                                                    addressRow.modelData.subNetwork,
                                                    addressRow.modelData.ip,
                                                    addressRow.modelData.subnet,
                                                    addressRow.modelData.gateway]
                                            Rectangle {
                                                id: addressCell
                                                required property int index
                                                required property string modelData
                                                width: 140
                                                height: 34
                                                color: addressRow.index % 2 ? Theme.tableZebra
                                                                            : Theme.surface
                                                border.color: Theme.divider
                                                Label {
                                                    id: addressValue
                                                    objectName: "lbl_scd_communication_"
                                                                + addressRow.index + "_" + addressCell.index
                                                    anchors.fill: parent
                                                    leftPadding: 8
                                                    rightPadding: 6
                                                    text: parent.modelData || qsTr("未配置")
                                                    color: Theme.secondaryText
                                                    font.pixelSize: 12
                                                    verticalAlignment: Text.AlignVCenter
                                                    elide: Text.ElideMiddle
                                                    ToolTip.visible: addressHover.hovered
                                                    ToolTip.text: text
                                                    HoverHandler { id: addressHover }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        Item { width: 1; height: 6 }
                    }
                    delegate: Rectangle {
                        id: detailRow
                        required property int index
                        required property var modelData
                        width: ListView.view.width
                        height: 36
                        color: index % 2 ? Theme.tableZebra : Theme.surface
                        border.color: Theme.divider
                        RowLayout {
                            anchors.fill: parent
                            spacing: 0
                            Label {
                                Layout.preferredWidth: 108
                                Layout.fillHeight: true
                                leftPadding: 9
                                text: detailRow.modelData.label
                                color: Theme.secondaryText
                                font.pixelSize: 13
                                verticalAlignment: Text.AlignVCenter
                                background: Rectangle { color: Theme.surfaceMuted }
                            }
                            Label {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                leftPadding: 10
                                rightPadding: 7
                                text: detailRow.modelData.value
                                color: detailRow.modelData.link ? Theme.accentDark : Theme.secondaryText
                                font.pixelSize: 14
                                verticalAlignment: Text.AlignVCenter
                                elide: Text.ElideMiddle
                            }
                        }
                    }
                }
            }
        }

        Panel {
            objectName: "pnl_scd_data_objects"
            SplitView.minimumHeight: 150
            SplitView.fillHeight: true
            contentPadding: 0

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                Label {
                    Layout.margins: 12
                    text: qsTr("数据对象列表（Data Objects）")
                    color: Theme.primaryText
                    font.pixelSize: 17
                    font.weight: Font.Bold
                }

                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 36

                    HorizontalHeaderView {
                        id: objectHeader
                        objectName: "tbv_scd_dataobjects_header"
                        anchors.fill: parent
                        syncView: objectTable
                        clip: true
                        resizableColumns: true
                        delegate: Rectangle {
                            id: objectHeaderCell
                            required property int column
                            objectName: "header_scd_dataobjects_" + column
                            implicitHeight: 36
                            color: Theme.surfaceBlue
                            border.color: Theme.divider
                            Label {
                                anchors.fill: parent
                                leftPadding: 9
                                text: root.tableColumns[objectHeaderCell.column].title
                                color: Theme.secondaryText
                                font.pixelSize: 13
                                font.weight: Font.DemiBold
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                    }

                    MouseArea {
                        id: objectHeaderResizeArea
                        objectName: "resize_scd_dataobjects"
                        anchors.fill: parent
                        z: 10
                        hoverEnabled: true
                        preventStealing: true
                        acceptedButtons: Qt.LeftButton
                        property int resizingColumn: -1
                        property int hoveredDivider: -1
                        property real pressSceneX: 0
                        property real pressWidth: 0

                        function dividerColumnAt(positionX) {
                            let rightEdge = -objectTable.contentX
                            for (let column = 0; column < root.tableColumns.length; ++column) {
                                rightEdge += root.dataObjectColumnWidth(column)
                                if (Math.abs(positionX - rightEdge) <= 5)
                                    return column
                            }
                            return -1
                        }

                        cursorShape: resizingColumn >= 0 || hoveredDivider >= 0
                                     ? Qt.SplitHCursor : Qt.ArrowCursor
                        onPressed: function(mouse) {
                            resizingColumn = dividerColumnAt(mouse.x)
                            if (resizingColumn < 0) {
                                mouse.accepted = false
                                return
                            }
                            pressSceneX = mapToItem(root, mouse.x, mouse.y).x
                            pressWidth = root.dataObjectColumnWidth(resizingColumn)
                        }
                        onPositionChanged: function(mouse) {
                            if (pressed && resizingColumn >= 0) {
                                const sceneX = mapToItem(root, mouse.x, mouse.y).x
                                root.resizeDataObjectColumn(resizingColumn,
                                    pressWidth + sceneX - pressSceneX)
                            } else {
                                hoveredDivider = dividerColumnAt(mouse.x)
                            }
                        }
                        onExited: {
                            if (!pressed)
                                hoveredDivider = -1
                        }
                        onReleased: resizingColumn = -1
                        onCanceled: resizingColumn = -1
                    }
                }
                TableView {
                    id: objectTable
                    objectName: "tbv_scd_dataobjects"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: root.controller.dataObjectModel
                    resizableColumns: true
                    columnWidthProvider: column => root.dataObjectColumnWidth(column)
                    onWidthChanged: {
                        if (root.compactWorkspace)
                            forceLayout()
                    }
                    rowHeightProvider: () => 36
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }
                    ScrollBar.horizontal: AppScrollBar { policy: ScrollBar.AsNeeded }
                    delegate: Rectangle {
                        id: objectCell
                        required property int row
                        required property int column
                        required property var display
                        color: row % 2 ? Theme.tableZebra : Theme.surface
                        border.color: Theme.divider
                        Label {
                            anchors.fill: parent
                            leftPadding: 9
                            rightPadding: 6
                            text: objectCell.display
                            color: objectCell.column === 6 ? Theme.mutedText : Theme.secondaryText
                            font.pixelSize: 13
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }
    }

    Item {
        id: inspectorColumn
        visible: !root.narrowWorkspace && root.scdDetailsVisible
        SplitView.preferredWidth: root.compactWorkspace ? 308
                                 : Math.max(360, Math.min(500, root.width * 0.32))
        SplitView.minimumWidth: root.compactWorkspace ? 276 : 350
        ScrollView {
            id: inspectorScroll
            parent: root.narrowWorkspace ? inspectorPopup.contentItem : inspectorColumn
            anchors.fill: parent
            clip: true
            contentWidth: availableWidth
            contentHeight: inspectorContent.implicitHeight
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ScrollBar.vertical: AppScrollBar {}

            ColumnLayout {
                id: inspectorContent
                objectName: "col_scd_related"
                width: inspectorScroll.availableWidth
                height: implicitHeight
                spacing: 7

                Panel {
                    Layout.fillWidth: true
                    Layout.preferredHeight: root.compactWorkspace ? 202 : 230
                    contentPadding: 11
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 8
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: qsTr("关联信息")
                                color: Theme.primaryText
                                font.pixelSize: 17
                                font.weight: Font.Bold
                            }
                            AppToolButton {
                                id: closeInspector
                                objectName: "btn_scd_close_inspector"
                                visible: root.narrowWorkspace
                                Layout.preferredWidth: 24
                                Layout.preferredHeight: 24
                                Accessible.name: qsTr("隐藏右栏")
                                ToolTip.visible: hovered
                                ToolTip.text: qsTr("隐藏右栏")
                                contentItem: ModernIcon {
                                    name: "close"
                                    iconSize: 13
                                    iconColor: Theme.secondaryText
                                }
                                onClicked: inspectorPopup.close()
                            }
                        }
                        GridLayout {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            columns: 2
                            columnSpacing: 8
                            rowSpacing: 8
                            Repeater {
                                model: [
                                    { "icon": "database", "label": "DataSet",
                                      "value": root.controller.dataSetSummary.name || "-",
                                      "note": qsTr("%1 个关联，%2 个成员")
                                              .arg(root.controller.dataSetSummary.count || 0)
                                              .arg(root.controller.dataSetSummary.memberCount || 0) },
                                    { "icon": "report", "label": "Report",
                                      "value": root.controller.reportSummary.name || "-",
                                      "note": root.controller.reportSummary.type || "-" },
                                    { "icon": "settings", "label": "TrgOps",
                                      "value": root.controller.reportSummary.triggerOptions || "-",
                                      "note": qsTr("报告触发条件") },
                                    { "icon": "network", "label": qsTr("通信地址"),
                                      "value": root.controller.communicationSummary.count > 1
                                               ? qsTr("%1 条记录").arg(root.controller.communicationSummary.count)
                                               : root.controller.communicationSummary.ip
                                                 && root.controller.communicationSummary.ip !== "-"
                                                 ? root.controller.communicationSummary.ip : qsTr("未配置"),
                                      "note": root.controller.communicationSummary.count > 1
                                              ? qsTr("文件配置")
                                              : root.controller.communicationSummary.subNetwork || "-" }
                                ]
                                Rectangle {
                                    id: associationCard
                                    required property var modelData
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    radius: 7
                                    color: Theme.surfaceMuted
                                    border.color: Theme.border
                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.margins: root.compactWorkspace ? 6 : 8
                                        spacing: 7
                                        ModernIcon {
                                            name: associationCard.modelData.icon
                                            iconSize: 19
                                            iconColor: Theme.accent
                                        }
                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            spacing: 1
                                            Label {
                                                text: associationCard.modelData.label
                                                color: Theme.secondaryText
                                                font.pixelSize: 13
                                            }
                                            Label {
                                                Layout.fillWidth: true
                                                objectName: associationCard.modelData.icon === "network"
                                                            ? "lbl_scd_communication_summary" : ""
                                                text: associationCard.modelData.value
                                                color: Theme.accentDark
                                                font.pixelSize: 14
                                                font.weight: Font.DemiBold
                                                elide: Text.ElideRight
                                            }
                                            Label {
                                                Layout.fillWidth: true
                                                text: associationCard.modelData.note
                                                color: Theme.mutedText
                                                font.pixelSize: root.compactWorkspace ? 11 : 12
                                                elide: Text.ElideRight
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                Panel {
                    Layout.fillWidth: true
                    Layout.preferredHeight: root.compactWorkspace ? 218 : 278
                    contentPadding: 11
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 8
                        Label {
                            text: qsTr("文件信息")
                            color: Theme.primaryText
                            font.pixelSize: 17
                            font.weight: Font.Bold
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 9
                            visible: !root.compactWorkspace
                            Rectangle {
                                Layout.preferredWidth: 44
                                Layout.preferredHeight: 50
                                radius: 8
                                color: Theme.surfaceBlue
                                ModernIcon {
                                    anchors.centerIn: parent
                                    name: "document"
                                    iconSize: 25
                                    iconColor: Theme.accent
                                }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 3
                                Label {
                                    Layout.fillWidth: true
                                    text: root.controller.fileName || qsTr("未打开文件")
                                    color: Theme.primaryText
                                    font.pixelSize: 15
                                    font.weight: Font.DemiBold
                                    elide: Text.ElideMiddle
                                }
                                Label {
                                    text: root.controller.fileType || "IEC 61850 SCL"
                                    color: Theme.secondaryText
                                    font.pixelSize: 13
                                }
                                Label {
                                    text: qsTr("Edition %1 · %2").arg(root.controller.sclEdition || "-")
                                          .arg(root.controller.fileSize || "-")
                                    color: Theme.mutedText
                                    font.pixelSize: 12
                                }
                            }
                        }
                        Label {
                            visible: root.compactWorkspace
                            Layout.fillWidth: true
                            text: (root.controller.fileType || "IEC 61850 SCL") + " · "
                                  + qsTr("Edition %1 · %2").arg(root.controller.sclEdition || "-")
                                       .arg(root.controller.fileSize || "-")
                            color: Theme.secondaryText
                            font.pixelSize: 12
                            elide: Text.ElideRight
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 1
                            color: Theme.divider
                        }
                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            columnSpacing: 14
                            rowSpacing: 7
                            Repeater {
                                model: [
                                    { "label": qsTr("IED 数量"), "value": root.controller.documentSummary.iedCount || 0 },
                                    { "label": qsTr("LD 数量"), "value": root.controller.documentSummary.logicalDeviceCount || 0 },
                                    { "label": qsTr("LN 数量"), "value": root.controller.documentSummary.logicalNodeCount || 0 },
                                    { "label": qsTr("DO 数量"), "value": root.controller.documentSummary.dataObjectCount || 0 },
                                    { "label": "DataSet", "value": root.controller.documentSummary.dataSetCount || 0 },
                                    { "label": "Report", "value": root.controller.documentSummary.reportCount || 0 }
                                ]
                                RowLayout {
                                    id: fileStatistic
                                    required property var modelData
                                    Layout.fillWidth: true
                                    Label {
                                        Layout.fillWidth: true
                                        text: fileStatistic.modelData.label
                                        color: Theme.secondaryText
                                        font.pixelSize: 13
                                    }
                                    Label {
                                        text: fileStatistic.modelData.value
                                        color: Theme.primaryText
                                        font.pixelSize: 14
                                        font.weight: Font.Bold
                                    }
                                }
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            Layout.topMargin: 2
                            text: root.controller.modifiedTime.length > 0
                                  ? qsTr("修改时间：%1").arg(root.controller.modifiedTime)
                                  : ""
                            color: root.compactWorkspace ? Theme.secondaryText : Theme.mutedText
                            font.pixelSize: 12
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: root.controller.filePath.length > 0
                                  ? qsTr("路径：%1").arg(root.controller.filePath) : ""
                            color: root.compactWorkspace ? Theme.secondaryText : Theme.mutedText
                            font.pixelSize: 12
                            elide: Text.ElideMiddle
                            ToolTip.visible: scdPathHover.hovered
                            ToolTip.text: root.controller.filePath
                            HoverHandler { id: scdPathHover }
                        }
                        Item { Layout.fillHeight: true }
                    }
                }
            }
        }
    }

    Popup {
        id: inspectorPopup
        parent: root
        x: root.width - width
        y: 0
        width: Math.min(320, root.width)
        height: root.height
        padding: 6
        modal: false
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        background: Rectangle {
            radius: Theme.radiusSmall
            color: Theme.windowBackground
            border.color: Theme.controlBorder
        }
    }
}
