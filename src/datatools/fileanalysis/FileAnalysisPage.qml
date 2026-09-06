pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PowerCommTools
import "../../qml/components"

Item {
    id: root

    property bool embedded: false
    property bool sessionActive: true
    property string sourceFileUrl: ""
    readonly property bool structuredActive: fileBrowserController.viewerKind.length > 0
    readonly property var activeController: structuredActive ? fileBrowserController : controller
    readonly property bool loading: activeController.loading
    readonly property bool hasDocument: activeController.hasDocument
    readonly property string fileName: activeController.fileName.length > 0
                                               ? activeController.fileName
                                               : root.fileNameFromUrl(sourceFileUrl)
    readonly property string filePath: activeController.filePath
    readonly property string fileType: activeController.fileType.length > 0
                                               ? activeController.fileType
                                               : root.fileSuffix(sourceFileUrl)
    readonly property int validationErrorCount:
        activeController.validationSummary.errorCount || 0
    readonly property int validationWarningCount:
        activeController.validationSummary.warningCount || 0
    property alias dataObjectTableView: objectTable
    property var dataObjectColumnWidths: ({})
    property bool scdDetailsVisible: true
    signal requestOpen()

    onSessionActiveChanged: {
        if (!sessionActive)
            validationPanel.close()
    }

    function fileNameFromUrl(fileUrl) {
        if (!fileUrl || fileUrl.length === 0)
            return qsTr("打开文件")
        const parts = fileUrl.toString().split("/")
        return decodeURIComponent(parts[parts.length - 1])
    }

    function fileSuffix(fileUrl) {
        const name = root.fileNameFromUrl(fileUrl)
        const separator = name.lastIndexOf(".")
        return separator >= 0 ? name.substring(separator + 1).toUpperCase() : ""
    }

    function dataObjectColumnWidth(column) {
        const explicitWidth = root.dataObjectTableView.explicitColumnWidth(column)
        if (explicitWidth >= 0)
            return explicitWidth
        const override = root.dataObjectColumnWidths[column]
        return override !== undefined ? override : root.tableColumns[column].width
    }

    function resizeDataObjectColumn(column, width) {
        const resizedWidth = Math.max(56, width)
        root.dataObjectColumnWidths[column] = resizedWidth
        root.dataObjectTableView.setColumnWidth(column, resizedWidth)
    }

    function openSelectedFile(fileUrl) {
        sourceFileUrl = fileUrl.toString()
        const path = fileUrl.toString().toLowerCase()
        if (path.endsWith(".scd") || path.endsWith(".cid")
                || path.endsWith(".icd") || path.endsWith(".ssd")) {
            fileBrowserController.closeFile()
            controller.openFile(fileUrl)
        } else {
            controller.closeFile()
            fileBrowserController.openFile(fileUrl)
        }
    }

    function closeCurrentFile() {
        if (structuredActive)
            fileBrowserController.closeFile()
        else
            controller.closeFile()
    }

    function resetDocument() {
        validationPanel.close()
        closeCurrentFile()
        sourceFileUrl = ""
    }

    function validateDocument() {
        if (!activeController.hasDocument || activeController.loading)
            return
        activeController.validateCurrentFile()
        validationPanel.open()
    }

    function reloadDocument() {
        if (activeController.hasDocument && !activeController.loading)
            activeController.reload()
    }

    function requestOpenFile() {
        if (embedded)
            requestOpen()
        else
            openDialog.open()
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

    ScdViewerController {
        id: controller

        onDocumentChanged: root.expandPrimaryTree()
    }

    FileBrowserController {
        id: fileBrowserController
    }

    FileDialog {
        id: openDialog
        title: qsTr("打开工程数据文件")
        nameFilters: [
            qsTr("支持的文件 (*.scd *.cid *.icd *.ssd *.rcd *.e *.cime *.xls *.xlsx)"),
            qsTr("SCL 文件 (*.scd *.cid *.icd *.ssd)"),
            qsTr("RCD 文件 (*.rcd)"),
            qsTr("CIM/E 文件 (*.e *.cime)"),
            qsTr("主站点表 (*.xls *.xlsx)"),
            qsTr("所有文件 (*)")
        ]
        onAccepted: root.openSelectedFile(selectedFile)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: root.embedded ? 0 : 16
        spacing: 8

        PageHeader {
            visible: !root.embedded
            Layout.fillWidth: true
            title: qsTr("文件解析")
            subtitle: qsTr("电力标准化文件解析、校验与点表转换工具")
            iconName: "document"
            highlighted: true
            badgeText: qsTr("SCD · RCD · CIM/E · 点表")

            AppButton {
                objectName: "btn_fileanalysis_open"
                text: qsTr("打开文件")
                iconName: "folder"
                primary: true
                enabled: !root.activeController.loading
                onClicked: openDialog.open()
            }
            AppButton {
                objectName: "btn_fileanalysis_validate"
                text: qsTr("文件校验")
                iconName: "check"
                enabled: root.activeController.hasDocument && !root.activeController.loading
                onClicked: {
                    root.activeController.validateCurrentFile()
                    validationPanel.open()
                }
            }
            AppButton {
                text: qsTr("重新加载")
                iconName: "refresh"
                enabled: root.activeController.hasDocument && !root.activeController.loading
                onClicked: root.reloadDocument()
            }
            AppButton {
                text: qsTr("生成点表")
                iconName: "report"
                primary: true
                enabled: false
                ToolTip.visible: hovered
                ToolTip.text: qsTr("将在点表转换阶段提供")
            }
        }

        Rectangle {
            visible: root.activeController.loading || root.activeController.errorMessage.length > 0
                     || root.activeController.statusMessage.length > 0
            Layout.fillWidth: true
            Layout.preferredHeight: 34
            radius: Theme.radiusSmall
            color: root.activeController.errorMessage.length > 0 ? "#fff1f3"
                                                       : root.activeController.loading ? Theme.accentSoft
                                                                            : Theme.surfaceMuted
            border.color: root.activeController.errorMessage.length > 0 ? "#fecdd6" : Theme.border

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 11
                anchors.rightMargin: 11
                spacing: 8

                BusyIndicator {
                    visible: root.activeController.loading
                    running: visible
                    Layout.preferredWidth: 18
                    Layout.preferredHeight: 18
                }
                ModernIcon {
                    visible: !root.activeController.loading
                    name: root.activeController.errorMessage.length > 0 ? "pulse" : "check"
                    iconSize: 16
                    iconColor: root.activeController.errorMessage.length > 0 ? Theme.danger : Theme.success
                }
                Label {
                    Layout.fillWidth: true
                    text: root.activeController.errorMessage.length > 0 ? root.activeController.errorMessage
                                                              : root.activeController.statusMessage
                    color: root.activeController.errorMessage.length > 0 ? Theme.danger : Theme.secondaryText
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }
                ToolButton {
                    id: statusCloseButton
                    objectName: "btn_fileanalysis_status_close"
                    visible: root.activeController.hasDocument && !root.activeController.loading
                    Layout.preferredWidth: 28
                    Layout.preferredHeight: 28
                    Layout.maximumHeight: 28
                    Layout.alignment: Qt.AlignVCenter
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("收起此消息")
                    contentItem: ModernIcon {
                        name: "close"
                        iconSize: 13
                        iconColor: Theme.mutedText
                    }
                    background: Rectangle {
                        radius: 5
                        color: statusCloseButton.hovered ? Theme.surface : "transparent"
                    }
                    onClicked: root.activeController.dismissStatusMessage()
                }
            }
        }

        StructuredFileBrowser {
            visible: root.hasDocument && root.structuredActive
            Layout.fillWidth: true
            Layout.fillHeight: true
            controller: fileBrowserController
        }

        Rectangle {
            objectName: "pnl_fileanalysis_empty"
            visible: !root.hasDocument
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.radius
            color: Theme.surface
            border.color: Theme.border

            ColumnLayout {
                anchors.centerIn: parent
                width: Math.min(420, parent.width - 40)
                spacing: 10

                BusyIndicator {
                    visible: root.loading
                    running: visible
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 42
                    Layout.preferredHeight: 42
                }
                Rectangle {
                    visible: !root.loading
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 62
                    Layout.preferredHeight: 62
                    radius: 16
                    color: Theme.accentSoft
                    ModernIcon {
                        anchors.centerIn: parent
                        name: "document"
                        iconSize: 30
                        iconColor: Theme.accent
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: root.loading ? qsTr("正在解析文件…") : qsTr("还没有打开文件")
                    horizontalAlignment: Text.AlignHCenter
                    color: Theme.primaryText
                    font.pixelSize: 18
                    font.weight: Font.Bold
                }
                Label {
                    Layout.fillWidth: true
                    text: root.loading
                          ? root.fileName
                          : qsTr("打开 SCD、RCD、CIM/E 或主站点表开始浏览")
                    horizontalAlignment: Text.AlignHCenter
                    color: Theme.secondaryText
                    font.pixelSize: 13
                    elide: Text.ElideMiddle
                }
                AppButton {
                    objectName: "btn_fileanalysis_empty_open"
                    visible: !root.loading
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("打开文件")
                    iconName: "folder"
                    primary: true
                    onClicked: root.requestOpenFile()
                }
            }
        }

        SplitView {
            id: scdSplitView
            objectName: "sp_scd_columns"
            orientation: Qt.Horizontal
            visible: root.hasDocument && !root.structuredActive
            Layout.fillWidth: true
            Layout.fillHeight: true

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
                           : SplitHandle.hovered ? "#8bbcff" : Theme.border
                }
            }

            Panel {
                objectName: "pnl_scd_tree"
                SplitView.minimumWidth: 240
                SplitView.preferredWidth: SplitView.minimumWidth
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
                        ComboBox {
                            Layout.preferredWidth: 108
                            implicitHeight: 30
                            model: [qsTr("逻辑模型")]
                            font.pixelSize: 10
                        }
                    }

                    TextField {
                        id: searchField
                        objectName: "le_scd_search"
                        Layout.fillWidth: true
                        implicitHeight: 34
                        enabled: controller.hasDocument
                        placeholderText: qsTr("搜索 IED、LD、LN、DO…")
                        leftPadding: 31
                        font.pixelSize: 11
                        onTextChanged: {
                            controller.setSearchText(text)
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
                        model: controller.treeModel
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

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
                                color: controller.currentLocation === treeDelegate.nodePath ? Theme.accentSoft
                                      : treeMouse.containsMouse ? "#f5f9ff" : "transparent"
                            }

                            Row {
                                anchors.fill: parent
                                anchors.leftMargin: treeDelegate.depth * 17 + 4
                                anchors.rightMargin: 4
                                spacing: 6

                                ToolButton {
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
                                    iconColor: controller.currentLocation === treeDelegate.nodePath
                                               ? Theme.accent : "#2f72c4"
                                }
                                Label {
                                    width: Math.max(30, treeView.width - parent.x - x - 8)
                                    height: parent.height
                                    text: treeDelegate.nodeName
                                    verticalAlignment: Text.AlignVCenter
                                    color: controller.currentLocation === treeDelegate.nodePath
                                           ? Theme.accentDark : Theme.secondaryText
                                    font.pixelSize: 11
                                    font.weight: controller.currentLocation === treeDelegate.nodePath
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
                                    controller.selectNode(treeDelegate.treeView.index(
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
                        visible: !controller.hasDocument && !controller.loading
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
                               : SplitHandle.hovered ? "#8bbcff" : Theme.border
                    }
                }

                Panel {
                    objectName: "pnl_scd_model_details"
                    SplitView.minimumHeight: 220
                    SplitView.preferredHeight: Math.min(340, Math.max(250, parent.height * 0.49))
                    contentPadding: 0

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.margins: 12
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
                                text: root.scdDetailsVisible ? qsTr("隐藏右栏")
                                                             : qsTr("显示右栏")
                                implicitHeight: 32
                                subtle: true
                                onClicked: root.scdDetailsVisible = !root.scdDetailsVisible
                            }
                            ToolButton {
                                id: copyButton
                                implicitWidth: 30
                                implicitHeight: 30
                                enabled: controller.currentLocation.length > 0
                                ToolTip.visible: hovered
                                ToolTip.text: qsTr("复制当前位置")
                                onClicked: controller.copyText(controller.currentLocation)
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
                            text: controller.currentLocation.length > 0
                                  ? qsTr("当前位置：%1").arg(controller.currentLocation)
                                  : qsTr("请选择模型节点")
                            color: Theme.mutedText
                            font.pixelSize: 13
                            elide: Text.ElideMiddle
                        }

                        Rectangle {
                            visible: controller.selectionTitle.length > 0
                            Layout.fillWidth: true
                            Layout.leftMargin: 12
                            Layout.rightMargin: 12
                            Layout.bottomMargin: 9
                            Layout.preferredHeight: 66
                            radius: 8
                            color: Theme.surfaceBlue
                            border.color: "#d4e7fb"

                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 10
                                Rectangle {
                                    Layout.preferredWidth: 42
                                    Layout.preferredHeight: 42
                                    radius: 8
                                    color: Theme.accent
                                    Label {
                                        anchors.centerIn: parent
                                        text: controller.selectionKind
                                        color: "white"
                                        font.pixelSize: controller.selectionKind.length > 4 ? 8 : 12
                                        font.weight: Font.Bold
                                    }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2
                                    Label {
                                        text: controller.selectionTitle
                                        color: Theme.primaryText
                                        font.pixelSize: 16
                                        font.weight: Font.Bold
                                    }
                                    Label {
                                        Layout.fillWidth: true
                                        text: controller.selectionSubtitle.length > 0
                                              ? controller.selectionSubtitle : qsTr("IEC 61850 SCL 模型节点")
                                        color: Theme.secondaryText
                                        font.pixelSize: 13
                                        elide: Text.ElideRight
                                    }
                                }
                                Label {
                                    text: controller.selectionKind
                                    color: Theme.accentDark
                                    font.pixelSize: 13
                                    font.weight: Font.DemiBold
                                    padding: 7
                                    background: Rectangle {
                                        radius: 6
                                        color: "#dceeff"
                                    }
                                }
                            }
                        }

                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.leftMargin: 12
                            Layout.rightMargin: 12
                            Layout.bottomMargin: 12
                            clip: true
                            model: controller.detailRows
                            boundsBehavior: Flickable.StopAtBounds
                            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                            delegate: Rectangle {
                                id: detailRow
                                required property int index
                                required property var modelData
                                width: ListView.view.width
                                height: 36
                                color: index % 2 ? "#fbfdff" : Theme.surface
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
                                        background: Rectangle { color: "#f4f8fd" }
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
                                    color: "#edf5ff"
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
                            model: controller.dataObjectModel
                            resizableColumns: true
                            columnWidthProvider: column => root.dataObjectColumnWidth(column)
                            rowHeightProvider: () => 36
                            boundsBehavior: Flickable.StopAtBounds
                            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                            ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AsNeeded }
                            delegate: Rectangle {
                                id: objectCell
                                required property int row
                                required property int column
                                required property var display
                                color: row % 2 ? "#fbfdff" : Theme.surface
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

            ColumnLayout {
                objectName: "col_scd_related"
                visible: root.scdDetailsVisible
                SplitView.preferredWidth: visible
                                          ? Math.max(360, Math.min(500, root.width * 0.32)) : 0
                SplitView.minimumWidth: visible ? 350 : 0
                spacing: 9

                Panel {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 230
                    contentPadding: 11
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 8
                        Label {
                            text: qsTr("关联信息")
                            color: Theme.primaryText
                            font.pixelSize: 17
                            font.weight: Font.Bold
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
                                      "value": controller.dataSetSummary.name || "-",
                                      "note": qsTr("%1 个关联，%2 个成员")
                                              .arg(controller.dataSetSummary.count || 0)
                                              .arg(controller.dataSetSummary.memberCount || 0) },
                                    { "icon": "report", "label": "Report",
                                      "value": controller.reportSummary.name || "-",
                                      "note": controller.reportSummary.type || "-" },
                                    { "icon": "settings", "label": "TrgOps",
                                      "value": controller.reportSummary.triggerOptions || "-",
                                      "note": qsTr("报告触发条件") },
                                    { "icon": "network", "label": qsTr("通信地址"),
                                      "value": controller.communicationSummary.ip || "-",
                                      "note": controller.communicationSummary.subNetwork || "-" }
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
                                        anchors.margins: 8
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
                                                font.pixelSize: 12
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
                    Layout.fillHeight: true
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
                                    text: controller.fileName || qsTr("未打开文件")
                                    color: Theme.primaryText
                                    font.pixelSize: 15
                                    font.weight: Font.DemiBold
                                    elide: Text.ElideMiddle
                                }
                                Label {
                                    text: controller.fileType || "IEC 61850 SCL"
                                    color: Theme.secondaryText
                                    font.pixelSize: 13
                                }
                                Label {
                                    text: qsTr("Edition %1 · %2").arg(controller.sclEdition || "-")
                                          .arg(controller.fileSize || "-")
                                    color: Theme.mutedText
                                    font.pixelSize: 12
                                }
                            }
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
                                    { "label": qsTr("IED 数量"), "value": controller.documentSummary.iedCount || 0 },
                                    { "label": qsTr("LD 数量"), "value": controller.documentSummary.logicalDeviceCount || 0 },
                                    { "label": qsTr("LN 数量"), "value": controller.documentSummary.logicalNodeCount || 0 },
                                    { "label": qsTr("DO 数量"), "value": controller.documentSummary.dataObjectCount || 0 },
                                    { "label": "DataSet", "value": controller.documentSummary.dataSetCount || 0 },
                                    { "label": "Report", "value": controller.documentSummary.reportCount || 0 }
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
                            text: controller.modifiedTime.length > 0
                                  ? qsTr("修改时间：%1").arg(controller.modifiedTime)
                                  : ""
                            color: Theme.mutedText
                            font.pixelSize: 12
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: controller.filePath.length > 0
                                  ? qsTr("路径：%1").arg(controller.filePath) : ""
                            color: Theme.mutedText
                            font.pixelSize: 12
                            elide: Text.ElideMiddle
                            ToolTip.visible: scdPathHover.hovered
                            ToolTip.text: controller.filePath
                            HoverHandler { id: scdPathHover }
                        }
                        Item { Layout.fillHeight: true }
                    }
                }
            }
        }
    }

    ValidationIssuesPanel {
        id: validationPanel
        anchors.fill: parent
        controller: root.activeController
    }
}
