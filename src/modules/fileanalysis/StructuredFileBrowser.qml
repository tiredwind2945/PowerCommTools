pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.FileAnalysis
import PowerComm.Controls

Item {
    id: root
    required property FileBrowserController controller
    property bool sourceView: false
    readonly property bool sourceViewAvailable:
        controller.viewerKind !== "pointtable" && controller.sourceRows.length > 0
    readonly property bool showingSourceView: sourceView && sourceViewAvailable
    property bool detailsVisible: true
    property alias searchInput: navigationSearch
    property alias statusInput: statusCombo
    property alias recordsTable: browserTable
    property var columnWidthOverrides: ({})

    function statusColor(status) {
        if (status === qsTr("异常") || status === qsTr("错误"))
            return Theme.danger
        if (status === qsTr("警告"))
            return Theme.warning
        return Theme.success
    }

    function resetFilters() {
        root.searchInput.clear()
        root.statusInput.currentIndex = 0
        root.controller.resetFilters()
    }

    function columnWidthKey(column) {
        return root.controller.viewerKind + "/" + root.controller.selectedSection + "/" + column
    }

    function resolvedColumnWidth(column) {
        const explicitWidth = root.recordsTable.explicitColumnWidth(column)
        if (explicitWidth >= 0)
            return explicitWidth
        const override = root.columnWidthOverrides[root.columnWidthKey(column)]
        if (override !== undefined)
            return override
        return column < root.controller.columns.length ? root.controller.columns[column].width : 100
    }

    function resizeColumn(column, width) {
        const widths = Object.assign({}, root.columnWidthOverrides)
        widths[root.columnWidthKey(column)] = Math.max(56, width)
        root.columnWidthOverrides = widths
        root.recordsTable.forceLayout()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 9

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 70
            radius: Theme.radius
            color: Theme.surface
            border.color: Theme.border

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 12
                spacing: 12

                Rectangle {
                    Layout.preferredWidth: 34
                    Layout.preferredHeight: 34
                    radius: 7
                    color: root.controller.viewerKind === "pointtable" ? Theme.successSoft
                          : root.controller.viewerKind === "cime" ? Theme.purpleSoft
                                                                 : Theme.accentSoft
                    ModernIcon {
                        anchors.centerIn: parent
                        name: root.controller.viewerKind === "cime" ? "network"
                              : root.controller.viewerKind === "pointtable" ? "database"
                                                                            : "document"
                        iconSize: 20
                        iconColor: root.controller.viewerKind === "pointtable" ? Theme.success
                                   : root.controller.viewerKind === "cime" ? Theme.purple
                                                                          : Theme.accent
                    }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Label {
                        Layout.fillWidth: true
                        text: root.controller.fileName || root.controller.documentTitle
                        color: Theme.primaryText
                        font.pixelSize: 16
                        font.weight: Font.Bold
                        elide: Text.ElideMiddle
                    }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("%1 · %2 · 修改时间 %3")
                              .arg(root.controller.fileType || root.controller.viewerKind.toUpperCase())
                              .arg(root.controller.fileSize || "-")
                              .arg(root.controller.modifiedTime || "-")
                        color: Theme.secondaryText
                        font.pixelSize: 13
                        elide: Text.ElideRight
                    }
                    Label {
                        Layout.fillWidth: true
                        text: root.controller.filePath
                        color: Theme.mutedText
                        font.pixelSize: 11
                        elide: Text.ElideMiddle
                        ToolTip.visible: pathHover.hovered
                        ToolTip.text: root.controller.filePath
                        HoverHandler { id: pathHover }
                    }
                }
                Label {
                    text: root.controller.fileType || root.controller.viewerKind.toUpperCase()
                    color: root.controller.viewerKind === "pointtable" ? Theme.successText
                           : root.controller.viewerKind === "cime" ? Theme.purple : Theme.accentDark
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    padding: 8
                    background: Rectangle {
                        radius: 6
                        color: root.controller.viewerKind === "pointtable" ? Theme.successSoft
                              : root.controller.viewerKind === "cime" ? Theme.purpleSoft
                                                                     : Theme.accentSoft
                    }
                }
                Rectangle {
                    Layout.preferredWidth: 1
                    Layout.preferredHeight: 28
                    color: Theme.divider
                }
                Label {
                    text: qsTr("%1 条记录").arg(root.controller.summary.rowCount || 0)
                    color: Theme.secondaryText
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                }
            }
        }

        SplitView {
            id: structuredSplitView
            objectName: "sp_filebrowser_columns"
            orientation: Qt.Horizontal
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
                           : SplitHandle.hovered ? Theme.controlBorderHover : Theme.border
                }
            }

            Panel {
                objectName: "pnl_filebrowser_navigation"
                SplitView.minimumWidth: 220
                SplitView.preferredWidth: SplitView.minimumWidth
                contentPadding: 10

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 8
                    Label {
                        text: root.controller.viewerKind === "pointtable" ? qsTr("工作表")
                              : root.controller.viewerKind === "cime" ? qsTr("模型树")
                                                                     : root.controller.viewerKind === "comtrade" ? qsTr("录波数据")
                              : root.controller.viewerKind === "svg" ? qsTr("图形结构")
                              : root.controller.viewerKind === "ccd" ? qsTr("配置分区") : qsTr("点表分类")
                        color: Theme.primaryText
                        font.pixelSize: 18
                        font.weight: Font.Bold
                    }
                    AppTextField {
                        id: navigationSearch
                        Layout.fillWidth: true
                        implicitHeight: 36
                        placeholderText: root.controller.viewerKind === "cime"
                                         ? qsTr("搜索厂站、点名、mRID…")
                                         : root.controller.viewerKind === "comtrade" || root.controller.viewerKind === "svg"
                                           ? qsTr("搜索当前分类…") : qsTr("搜索点号、描述、Reference…")
                        leftPadding: 32
                        font.pixelSize: 13
                        onTextChanged: root.controller.setSearchText(text)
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
                            iconSize: 15
                            iconColor: Theme.mutedText
                        }
                    }
                    ListView {
                        id: navigationList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: root.controller.navigationItems
                        spacing: 2
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }
                        delegate: Rectangle {
                            id: navigationDelegate
                            required property var modelData
                            width: ListView.view.width
                            height: 38
                            radius: 6
                            color: root.controller.selectedSection === navigationDelegate.modelData.id
                                   ? Theme.accentSoft : navigationMouse.containsMouse
                                                        ? Theme.surfaceMuted : "transparent"
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 9 + navigationDelegate.modelData.level * 18
                                anchors.rightMargin: 9
                                spacing: 8
                                ModernIcon {
                                    name: navigationDelegate.modelData.icon
                                    iconSize: 16
                                    iconColor: root.controller.selectedSection === navigationDelegate.modelData.id
                                               ? Theme.accent : Theme.secondaryText
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: navigationDelegate.modelData.label
                                    color: root.controller.selectedSection === navigationDelegate.modelData.id
                                           ? Theme.accentDark : Theme.primaryText
                                    font.pixelSize: 14
                                    font.weight: root.controller.selectedSection === navigationDelegate.modelData.id
                                                 ? Font.DemiBold : Font.Normal
                                    elide: Text.ElideRight
                                }
                                Label {
                                    text: navigationDelegate.modelData.count
                                    color: root.controller.selectedSection === navigationDelegate.modelData.id
                                           ? Theme.accentDark : Theme.secondaryText
                                    font.pixelSize: 13
                                    font.weight: Font.DemiBold
                                }
                            }
                            MouseArea {
                                id: navigationMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: root.controller.selectSection(navigationDelegate.modelData.id)
                            }
                        }
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 92
                        radius: 8
                        color: Theme.surfaceMuted
                        border.color: Theme.border
                        GridLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            columns: 2
                            rowSpacing: 7
                            columnSpacing: 8
                            Label { text: qsTr("主要分类"); color: Theme.secondaryText; font.pixelSize: 13 }
                            Label { text: root.controller.summary.primaryCount || 0; color: Theme.primaryText; font.pixelSize: 14; font.weight: Font.Bold }
                            Label { text: qsTr("次要分类"); color: Theme.secondaryText; font.pixelSize: 13 }
                            Label { text: root.controller.summary.secondaryCount || 0; color: Theme.primaryText; font.pixelSize: 14; font.weight: Font.Bold }
                            Label { text: qsTr("诊断"); color: Theme.secondaryText; font.pixelSize: 13 }
                            Label {
                                text: (root.controller.summary.errorCount || 0) + " / "
                                      + (root.controller.summary.warningCount || 0)
                                color: (root.controller.summary.errorCount || 0) > 0 ? Theme.danger
                                       : (root.controller.summary.warningCount || 0) > 0
                                         ? Theme.warning : Theme.success
                                font.pixelSize: 14
                                font.weight: Font.Bold
                            }
                        }
                    }
                }
            }

            ColumnLayout {
                objectName: "col_filebrowser_records"
                SplitView.fillWidth: true
                SplitView.minimumWidth: 420
                spacing: 8

                Rectangle {
                    visible: root.controller.viewerKind === "cime"
                    Layout.fillWidth: true
                    Layout.preferredHeight: visible ? 108 : 0
                    radius: Theme.radius
                    color: Theme.surface
                    border.color: Theme.border
                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 13
                        spacing: 13
                        Rectangle {
                            Layout.preferredWidth: 54
                            Layout.preferredHeight: 54
                            radius: 9
                            color: Theme.accent
                            ModernIcon {
                                anchors.centerIn: parent
                                name: "computer"
                                iconSize: 28
                                iconColor: "white"
                            }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            Label {
                                Layout.fillWidth: true
                                text: root.controller.currentSectionTitle
                                color: Theme.primaryText
                                font.pixelSize: 19
                                font.weight: Font.Bold
                                elide: Text.ElideRight
                            }
                            Label {
                                text: qsTr("CIM/E 标准化实体 · PowerCommCore 解析结果")
                                color: Theme.secondaryText
                                font.pixelSize: 14
                            }
                        }
                        Label {
                            text: qsTr("%1 条记录").arg(root.controller.rowCount)
                            color: Theme.accentDark
                            font.pixelSize: 14
                            font.weight: Font.DemiBold
                            padding: 8
                            background: Rectangle { radius: 6; color: Theme.accentSoft }
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 38
                    spacing: 8
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("%1（%2 条）").arg(root.controller.currentSectionTitle)
                              .arg(root.controller.rowCount)
                        color: Theme.primaryText
                        font.pixelSize: 17
                        font.weight: Font.Bold
                        elide: Text.ElideRight
                    }
                    AppComboBox {
                        id: statusCombo
                        visible: root.controller.viewerKind !== "comtrade"
                                 && root.controller.viewerKind !== "svg"
                                 && root.controller.viewerKind !== "ccd"
                        implicitWidth: 105
                        implicitHeight: 34
                        model: [qsTr("全部状态"), qsTr("正常"), qsTr("已识别"),
                            qsTr("警告"), qsTr("错误")]
                        font.pixelSize: 13
                        onActivated: root.controller.setStatusFilter(currentText)
                    }
                    AppButton {
                        text: qsTr("重置筛选")
                        iconName: "refresh"
                        enabled: root.controller.searchText.length > 0
                                 || root.controller.statusFilter.length > 0
                        onClicked: root.resetFilters()
                    }
                    AppButton {
                        objectName: "btn_filebrowser_toggle_details"
                        text: root.detailsVisible ? qsTr("隐藏右栏") : qsTr("显示右栏")
                        subtle: true
                        onClicked: root.detailsVisible = !root.detailsVisible
                    }
                }

                Panel {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    contentPadding: 0
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0
                        HorizontalHeaderView {
                            id: browserHeader
                            objectName: "tbv_filebrowser_header"
                            Layout.fillWidth: true
                            syncView: browserTable
                            clip: true
                            resizableColumns: true
                            delegate: Rectangle {
                                id: browserHeaderCell
                                required property int column
                                objectName: "header_filebrowser_" + column
                                implicitHeight: 34
                                color: Theme.surfaceBlue
                                border.color: Theme.divider
                                Label {
                                    anchors.fill: parent
                                    leftPadding: 9
                                    text: browserHeaderCell.column < root.controller.columns.length
                                          ? root.controller.columns[browserHeaderCell.column].title : ""
                                    color: Theme.secondaryText
                                    font.pixelSize: 13
                                    font.weight: Font.DemiBold
                                    verticalAlignment: Text.AlignVCenter
                                    elide: Text.ElideRight
                                }
                            }
                        }
                        TableView {
                            id: browserTable
                            objectName: "tbv_filebrowser_records"
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: root.controller.tableModel
                            resizableColumns: true
                            columnWidthProvider: columnIndex => root.resolvedColumnWidth(columnIndex)
                            rowHeightProvider: () => 34
                            boundsBehavior: Flickable.StopAtBounds
                            ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }
                            ScrollBar.horizontal: AppScrollBar { policy: ScrollBar.AsNeeded }
                            delegate: Rectangle {
                                id: browserCell
                                required property int row
                                required property int column
                                required property var display
                                required property string status
                                color: root.controller.selectedRow === browserCell.row ? Theme.accentSoft
                                       : browserCell.row % 2 ? Theme.tableZebra : Theme.surface
                                border.color: Theme.divider
                                Label {
                                    anchors.fill: parent
                                    leftPadding: 9
                                    rightPadding: 7
                                    text: browserCell.display
                                    color: browserCell.column === root.controller.columns.length - 1
                                           ? root.statusColor(browserCell.status) : Theme.secondaryText
                                    font.pixelSize: 13
                                    font.weight: browserCell.column === root.controller.columns.length - 1
                                                 ? Font.DemiBold : Font.Normal
                                    verticalAlignment: Text.AlignVCenter
                                    elide: Text.ElideRight
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    onClicked: root.controller.selectRow(browserCell.row)
                                }
                            }
                        }
                        Label {
                            visible: root.controller.rowCount === 0
                            Layout.alignment: Qt.AlignCenter
                            text: qsTr("当前筛选没有记录")
                            color: Theme.mutedText
                            font.pixelSize: 14
                            padding: 18
                        }
                    }
                }
            }

            ColumnLayout {
                objectName: "col_filebrowser_details"
                visible: root.detailsVisible
                SplitView.minimumWidth: visible ? 280 : 0
                SplitView.preferredWidth: visible ? SplitView.minimumWidth : 0
                spacing: 8

                Panel {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    contentPadding: 11
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 8
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: root.showingSourceView ? qsTr("来源字段") : qsTr("记录详情")
                                color: Theme.primaryText
                                font.pixelSize: 18
                                font.weight: Font.Bold
                            }
                            AppButton {
                                objectName: "btn_filebrowser_source_view"
                                visible: root.sourceViewAvailable
                                text: root.showingSourceView ? qsTr("标准视图") : qsTr("来源视图")
                                subtle: true
                                font.pixelSize: 13
                                onClicked: root.sourceView = !root.sourceView
                            }
                        }
                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: root.showingSourceView ? root.controller.sourceRows
                                                          : root.controller.detailRows
                            boundsBehavior: Flickable.StopAtBounds
                            ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }
                            delegate: Rectangle {
                                id: detailDelegate
                                required property int index
                                required property var modelData
                                width: ListView.view.width
                                height: 36
                                color: detailDelegate.index % 2 ? Theme.tableZebra : Theme.surface
                                border.color: Theme.divider
                                RowLayout {
                                    anchors.fill: parent
                                    spacing: 0
                                    Label {
                                        Layout.preferredWidth: 105
                                        Layout.fillHeight: true
                                        leftPadding: 9
                                        text: detailDelegate.modelData.label
                                        color: Theme.secondaryText
                                        font.pixelSize: 13
                                        verticalAlignment: Text.AlignVCenter
                                        background: Rectangle { color: Theme.surfaceMuted }
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        Layout.fillWidth: true
                                        Layout.fillHeight: true
                                        leftPadding: 10
                                        rightPadding: 7
                                        text: detailDelegate.modelData.value === undefined
                                              || detailDelegate.modelData.value === ""
                                              ? "-" : String(detailDelegate.modelData.value)
                                        color: Theme.primaryText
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
                    Layout.fillWidth: true
                    Layout.preferredHeight: 170
                    contentPadding: 11
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 7
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: qsTr("校验摘要")
                                color: Theme.primaryText
                                font.pixelSize: 17
                                font.weight: Font.Bold
                            }
                            Label {
                                text: root.controller.diagnostics.length
                                color: root.controller.diagnostics.length > 0 ? Theme.warning : Theme.success
                                font.pixelSize: 14
                                font.weight: Font.Bold
                            }
                        }
                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: root.controller.diagnostics
                            spacing: 5
                            delegate: RowLayout {
                                id: diagnosticDelegate
                                required property var modelData
                                width: ListView.view.width
                                spacing: 7
                                ModernIcon {
                                    name: "alert"
                                    iconSize: 14
                                    iconColor: diagnosticDelegate.modelData.severity === "error"
                                               ? Theme.danger : Theme.warning
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: diagnosticDelegate.modelData.code + " · "
                                          + diagnosticDelegate.modelData.title
                                    color: Theme.secondaryText
                                    font.pixelSize: 13
                                    elide: Text.ElideRight
                                }
                            }
                        }
                        Label {
                            visible: root.controller.diagnostics.length === 0
                            text: root.controller.summary.validationAvailable === false
                                  ? qsTr("已解析；尚无独立业务校验规则") : qsTr("未发现需要处理的问题")
                            wrapMode: Text.Wrap
                            Layout.fillWidth: true
                            color: root.controller.summary.validationAvailable === false
                                   ? Theme.secondaryText : Theme.success
                            font.pixelSize: 14
                        }
                    }
                }
            }
        }
    }
}
