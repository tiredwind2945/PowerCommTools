pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services
import PowerComm.IEC61850

Item {
    id: root

    function requestClose() {
        return sessionManager.requestClose()
    }

    readonly property Iec61850ClientController controller: sessionManager.activeController
    readonly property var logControllers: sessionManager.logControllers
    readonly property bool connected: controller.connected
    property bool wasAssociated: false
    readonly property bool autoRefresh: controller.autoRefresh
    property int selectedDataIndex: 0
    property int selectedReportIndex: -1
    property bool pointDetailsVisible: true
    readonly property bool compactWidth: width < 900
    readonly property bool compactHeight: height < 565
    readonly property bool inlinePointDetails: pointDetailsVisible && !compactWidth
    readonly property string currentIedName: controller.currentIedName.length > 0
        ? controller.currentIedName : qsTr("未选择 IED")
    property var selectedPointDetails: controller.pointDetails(selectedDataIndex)
    function refreshSelectedPointDetails() {
        selectedPointDetails = controller.pointDetails(selectedDataIndex)
    }
    onSelectedDataIndexChanged: refreshSelectedPointDetails()
    Connections {
        target: controller
        function onStateChanged() {
            // 浏览、读点和报告操作也会通知状态变化，只在 MMS 关联成功时收起一次。
            const justAssociated = controller.connected && !root.wasAssociated
            root.wasAssociated = controller.connected
            if (justAssociated && !communicationLog.expanded)
                communicationLog.collapsed = true
        }
        function onPointsChanged() { root.refreshSelectedPointDetails() }
        function onPointValueReceived(visibleRow) {
            if (root.stackedIndex !== 0 || visibleRow < 0)
                return
            root.selectedDataIndex = visibleRow
            dataList.positionViewAtIndex(visibleRow, ListView.Contain)
        }
        function onControlContextChanged() { root.refreshSelectedPointDetails() }
        function onFilterChanged() {
            // 过滤会改变可见行与对象的对应关系，不能沿用旧行号读取其他点。
            if (root.stackedIndex === 0)
                root.selectedDataIndex = -1
        }
        // 输入框被用户编辑后声明式绑定即失效：由控制器变化反向同步，
        // 否则切换 IED/访问点后地址仍指向上一次手工输入的值。
        function onAddressTextChanged() {
            if (addressField.text !== controller.addressText)
                addressField.text = controller.addressText
        }
        function onConfigurationChanged() {
            if (portField.text !== controller.portText)
                portField.text = controller.portText
        }
        function onLocalAddressSelectionChanged() {
            if (localAddressBox.currentIndex !== controller.localAddressIndex)
                localAddressBox.currentIndex = controller.localAddressIndex
        }
        function onReportsChanged() {
            if (root.selectedReportIndex >= controller.visibleReportCount)
                root.selectedReportIndex = -1
        }
    }
    Connections {
        target: controller.reportModel
        // 筛选和重建会改变行号对应的报告，不能让旧选择指向另一项。
        function onRowsAboutToBeRemoved() { root.selectedReportIndex = -1 }
        function onRowsAboutToBeInserted() { root.selectedReportIndex = -1 }
        function onModelAboutToBeReset() { root.selectedReportIndex = -1 }
        function onLayoutAboutToBeChanged() { root.selectedReportIndex = -1 }
    }
    Connections {
        target: controller.pointModel
        function onRowsRemoved() {
            if (root.stackedIndex === 0)
                root.selectedDataIndex = -1
        }
        function onRowsInserted() {
            if (root.stackedIndex === 0)
                root.selectedDataIndex = -1
        }
        function onModelReset() {
            if (root.stackedIndex === 0)
                root.selectedDataIndex = -1
        }
        function onLayoutChanged() {
            if (root.stackedIndex === 0)
                root.selectedDataIndex = -1
        }
    }
    // 遥控确认框只展示 controller 的决议结果，不另行推导控制值与来源。
    readonly property var controlPreview: {
        const preview = controller.controlPreview(selectedDataIndex,
            controlValueBox.currentIndex === 1, controlEncodingBox.currentIndex - 1)
        preview.contextRevision = controller.controlContextRevision
        return preview
    }
    property var confirmedControlPreview: ({})
    readonly property var controlConfirmRows: {
        const preview = root.confirmedControlPreview
        if (!preview.valid) {
            return [
                [qsTr("控制对象"), root.selectedPointDetails.reference || "—"],
                [qsTr("描述"), root.selectedPointDetails.description || "—"],
                [qsTr("无法执行"), preview.error || qsTr("当前对象不支持遥控")]
            ]
        }
        const valueText = preview.encoding === "doublePoint"
            ? (preview.value === 2 ? qsTr("合闸（双点 ctlVal = 2）")
                                   : qsTr("分闸（双点 ctlVal = 1）"))
            : (preview.value === true ? qsTr("合闸（BOOLEAN true）")
                                      : qsTr("分闸（BOOLEAN false）"))
        const modeText = !preview.selectionRequired
            ? qsTr("直接控制（Direct Operate）")
            : preview.selectMode === "normalSelect"
                ? qsTr("普通安全控制（SBO + Operate）")
                : qsTr("增强安全控制（SBOw + Operate）")
        return [
            [qsTr("控制对象"), root.selectedPointDetails.reference || "—"],
            [qsTr("MMS 控制对象"), preview.domain + " / " + preview.object],
            [qsTr("控制值"), valueText],
            [qsTr("控制模式"), modeText],
            [qsTr("控制来源"), qsTr("orCat = %1 · 标识 %2")
                .arg(preview.originCategory).arg(preview.originIdentifier)]
        ]
    }
    readonly property var categoryLabels: [qsTr("遥信"), qsTr("遥测"), qsTr("遥控"), qsTr("遥调")]
    readonly property var fullModelRows: controller.modelTreeRows
    property bool reportsVisible: false
    // 当前工作区页索引：0 遥信/遥测、1 报告、2 遥控、3 遥调。
    // 只有遥控/遥调页需要可见点选项，其余页面不应触发该列表的全量重建。
    readonly property int stackedIndex: root.reportsVisible ? 1
        : [0, 0, 2, 3][controller.category]
    // 报告、遥控、遥调视图依赖在途请求，自动刷新会让这些页面的按钮长期不可用：
    // 进入时临时暂停刷新（不改写用户保存的开关偏好），回到数据页后恢复。
    onStackedIndexChanged: {
        const commandView = stackedIndex !== 0
        if (commandView && !controller.autoRefreshSuspended && controller.autoRefresh) {
            controller.setAutoRefreshSuspended(true)
        } else if (!commandView && controller.autoRefreshSuspended) {
            controller.setAutoRefreshSuspended(false)
        }
    }

    function selectIed(index) {
        if (!sessionManager.selectIed(index))
            return
        // 地址由控制器按新 IED 的 SCL 地址重置，输入框经 onAddressTextChanged 同步。
        selectedDataIndex = 0
        selectedReportIndex = -1
    }

    function selectCategory(category) {
        reportsVisible = false
        selectedDataIndex = 0
        controller.category = category
    }

    function toggleReports() {
        reportsVisible = !reportsVisible
        selectedDataIndex = 0
    }

    Iec61850ClientSessionManager {
        id: sessionManager
        objectName: "manager_61850_client_sessions"
        onActiveChanged: {
            const active = sessionManager.activeController
            // 切换到已关联的 IED 时保留当前日志布局。
            root.wasAssociated = active.connected
            // 列筛选和报告搜索属于当前工作区；切换会话后立即应用当前输入，
            // 包括仍在防抖等待中的内容，避免延迟任务写入错误的会话。
            dataHeader.applyCurrentFilters()
            active.setReportSearchText(reportSearch.text)
            root.selectedDataIndex = -1
            root.selectedReportIndex = -1
            root.confirmedControlPreview = ({})
            operateDialog.close()
            adjustDialog.close()
            addressField.text = active.addressText
            portField.text = active.portText
            localAddressBox.currentIndex = active.localAddressIndex
            root.selectedPointDetails = active.pointDetails(root.selectedDataIndex)
            if ((root.reportsVisible || active.category >= 2) && active.autoRefresh)
                active.setAutoRefreshSuspended(true)
        }
    }

    FileDialog {
        id: modelFileDialog
        title: qsTr("选择 IEC 61850 工程模型")
        nameFilters: [qsTr("SCL 模型 (*.scd *.icd *.cid)"), qsTr("所有文件 (*)")]
        onAccepted: controller.openModel(selectedFile)
    }

    // 现场交付物：导出的是"当前看到的顺序和范围"，便于与后台/厂家逐行比对。
    FileDialog {
        id: pointExportDialog
        objectName: "dlg_61850_client_pointexport"
        title: qsTr("导出点表")
        fileMode: FileDialog.SaveFile
        nameFilters: [qsTr("CSV 文件 (*.csv)"), qsTr("所有文件 (*)")]
        defaultSuffix: "csv"
        onAccepted: controller.exportPoints(selectedFile)
    }

    FileDialog {
        id: reportEntryExportDialog
        objectName: "dlg_61850_client_entryexport"
        title: qsTr("导出报告条目")
        fileMode: FileDialog.SaveFile
        nameFilters: [qsTr("CSV 文件 (*.csv)"), qsTr("所有文件 (*)")]
        defaultSuffix: "csv"
        onAccepted: controller.exportReportEntries(selectedFile)
    }


    component WorkspaceNavigation: RowLayout {
        id: navigation
        property string selectorObjectName
        property string reportButtonObjectName
        property bool compactCategories: width < 640
        spacing: 6

        Label {
            visible: !navigation.compactCategories && controller.autoRefresh && controller.autoRefreshSuspended
            text: qsTr("自动刷新已暂停")
            color: Theme.mutedText
            font.pixelSize: Theme.fontSmall
        }
        AppButton {
            objectName: navigation.reportButtonObjectName
            Layout.maximumWidth: Math.max(96, navigation.width * 0.42)
            text: qsTr("报告订阅  %1").arg(controller.reportCount)
            iconName: "document"
            compact: true
            primary: root.reportsVisible
            subtle: !root.reportsVisible
            onClicked: root.toggleReports()
        }
        Iec61850CategorySelector {
            objectName: navigation.selectorObjectName
            visible: !navigation.compactCategories
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            labels: root.categoryLabels
            counts: controller.categoryCounts
            category: controller.category
            categoryActive: !root.reportsVisible
            onCategorySelected: category => root.selectCategory(category)
        }
        AppComboBox {
            objectName: navigation.selectorObjectName + "_compact"
            visible: navigation.compactCategories
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            model: root.categoryLabels.map((label, index) =>
                "%1（%2）".arg(label).arg(controller.categoryCounts[index] || 0))
            currentIndex: root.reportsVisible ? -1 : controller.category
            displayText: currentIndex >= 0 ? currentText : qsTr("报告订阅  %1").arg(controller.reportCount)
            onActivated: category => root.selectCategory(category)
        }
        // 宽窗口保留详情侧栏；窄窗口从同一个入口打开详情对话框。
        AppToolButton {
            objectName: "btn_61850_client_pointdetails"
            visible: root.stackedIndex === 0 && !root.inlinePointDetails
            implicitWidth: 32
            implicitHeight: 32
            leftPadding: 0
            rightPadding: 0
            hoverEnabled: true
            Accessible.name: qsTr("展开详情")
            ToolTip.visible: hovered
            ToolTip.delay: 400
            ToolTip.text: qsTr("展开详情")
            contentItem: Item {
                AppIcon {
                    anchors.centerIn: parent
                    name: "chevron"
                    iconSize: 14
                    iconColor: Theme.secondaryText
                }
            }
            onClicked: {
                if (root.compactWidth)
                    compactPointDetails.open()
                else
                    root.pointDetailsVisible = true
            }
        }
    }

    AppDialog {
        id: connectionSettingsDialog
        objectName: "dlg_61850_client_connectionsettings"
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: 440
        title: qsTr("连接设置")
        modal: true
        standardButtons: Dialog.Close
        contentItem: GridLayout {
            columns: 3
            columnSpacing: 8
            rowSpacing: 14
            Label { text: qsTr("端口"); color: Theme.secondaryText }
            AppTextField {
                id: portField
                objectName: "le_61850_client_port"
                Layout.fillWidth: true
                text: controller.portText
                onTextEdited: controller.portText = text
                enabled: !root.connected && !controller.connecting && !controller.loading
                validator: IntValidator { bottom: 1; top: 65535 }
            }
            Item { Layout.preferredWidth: 28 }
            Label { text: qsTr("本地网卡"); color: Theme.secondaryText }
            AppComboBox {
                id: localAddressBox
                objectName: "cmb_61850_client_localaddress"
                Layout.fillWidth: true
                model: controller.localAddressOptions
                currentIndex: controller.localAddressIndex
                translationContext: "Iec61850ClientController"
                onActivated: index => controller.setLocalAddressIndex(index)
                enabled: !root.connected && !controller.connecting && !controller.loading
            }
            AppToolButton {
                objectName: "btn_61850_client_rescanlocal"
                implicitWidth: 28
                implicitHeight: 28
                enabled: !root.connected && !controller.connecting && !controller.loading
                onClicked: controller.refreshLocalAddressOptions()
                contentItem: AppIcon {
                    name: "refresh"
                    iconSize: Theme.iconSmall
                    iconColor: Theme.secondaryText
                }
            }
        }
    }

    AppDialog {
        id: fullModelDialog
        objectName: "dlg_61850_client_fullmodel"
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: 620
        implicitHeight: 660
        title: qsTr("%1 完整模型").arg(root.currentIedName)
        modal: true
        standardButtons: Dialog.Close
        contentItem: ColumnLayout {
            spacing: 10
            Label {
                Layout.fillWidth: true
                text: qsTr("按 LD / LN / DO / DA 查看协议层级；主工作区仍以 IED 的四遥信息为中心。")
                color: Theme.secondaryText
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            Iec61850NavigationTree {
                Layout.fillWidth: true
                Layout.fillHeight: true
                rows: root.fullModelRows
                selectedIndex: 4
                searchPlaceholder: qsTr("搜索 LD / LN / DO / DA…")
                searchFontPixelSize: 12
                rowFontPixelSize: 13
                rowHeight: 34
            }
        }
    }

    AppDialog {
        id: mismatchDialog
        objectName: "dlg_61850_client_mismatch"
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: 580
        title: qsTr("模型差异")
        modal: true
        standardButtons: Dialog.Close
        contentItem: ColumnLayout {
            spacing: 10
            Label {
                Layout.fillWidth: true
                text: qsTr("远端模型与工程模型不一致时会禁止写入、遥控和报告控制。以下差异用于判断是 SCD 版本不符，还是连到了另一台装置。")
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.WordWrap
            }
            Label {
                id: mismatchText
                Layout.fillWidth: true
                Layout.topMargin: 2
                text: controller.modelMismatchDetail
                color: Theme.primaryText
                font.pixelSize: Theme.fontSmall
                font.family: "Cascadia Mono"
                wrapMode: Text.WrapAnywhere
            }
        }
    }

    AppDialog {
        id: operateDialog
        objectName: "dlg_61850_client_operate"
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: 460
        title: qsTr("确认执行遥控")
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        // 预览无效时不允许确认；展示内容与提交命令同源。
        onAboutToShow: {
            root.confirmedControlPreview = root.controlPreview
            const ok = standardButton(Dialog.Ok)
            if (ok)
                ok.enabled = root.confirmedControlPreview.valid
        }
        contentItem: ColumnLayout {
            spacing: 10
            Label {
                Layout.fillWidth: true
                text: root.confirmedControlPreview.valid
                    ? qsTr("将通过 IEC 61850 Control 服务按下列参数执行遥控。")
                    : qsTr("当前选择无法生成遥控命令，请返回修改控制对象或控制值类型。")
                color: root.confirmedControlPreview.valid ? Theme.primaryText : Theme.danger
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
            }
            Iec61850PropertyTable {
                Layout.fillWidth: true
                Layout.preferredHeight: 174
                firstHeader: qsTr("参数")
                secondHeader: qsTr("值")
                rows: root.controlConfirmRows
            }
        }
        onAccepted: controller.operateConfirmedPoint(root.selectedDataIndex,
            controlValueBox.currentIndex === 1, controlEncodingBox.currentIndex - 1,
            root.confirmedControlPreview)
    }

    AppDialog {
        id: adjustDialog
        objectName: "dlg_61850_client_adjust"
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: 460
        title: qsTr("确认执行遥调")
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        contentItem: ColumnLayout {
            spacing: 10
            Label {
                Layout.fillWidth: true
                text: qsTr("将向所选遥调点写入新设定值，并在成功后回读确认。")
                color: Theme.primaryText
                font.weight: Font.DemiBold
            }
            Iec61850PropertyTable {
                Layout.fillWidth: true
                Layout.preferredHeight: 150
                firstHeader: qsTr("参数")
                secondHeader: qsTr("值")
                rows: [
                    [qsTr("遥调对象"), root.selectedPointDetails.reference || "—"],
                    [qsTr("描述"), root.selectedPointDetails.description || "—"],
                    [qsTr("设点值"), adjustValueField.text],
                    [qsTr("写入约束"), (root.selectedPointDetails.fc || "—") + " · " + (root.selectedPointDetails.cdc || "—")]
                ]
            }
        }
        onAccepted: controller.writePoint(root.selectedDataIndex, adjustValueField.text)
    }

    AppDialog {
        id: compactIeds
        objectName: "dlg_61850_client_compact_ieds"
        anchors.centerIn: parent
        width: Math.min(460, root.width - 20)
        height: Math.min(560, root.height - 14)
        title: qsTr("IED 列表")
        standardButtons: Dialog.Close
        modal: true
    }

    AppDialog {
        id: compactPointDetails
        objectName: "dlg_61850_client_compact_details"
        anchors.centerIn: parent
        width: Math.min(480, root.width - 20)
        height: Math.min(560, root.height - 14)
        title: qsTr("对象详情")
        standardButtons: Dialog.Close
        modal: true
    }

    Panel {
        parent: root.compactWidth ? compactIeds.contentItem : iedDock
        anchors.fill: parent
        contentPadding: 0

        Iec61850IedTree {
            objectName: "tree_61850_client_ieds"
            anchors.fill: parent
            iedModel: controller.iedModel
            title: qsTr("IED 列表")
            statusText: qsTr("%1 个 · %2/10")
                        .arg(controller.iedCount).arg(sessionManager.activeConnectionCount)
            // 在线浏览时没有工程文件，文件栏必须说明模型来自远端，而不是“尚未加载”。
            fileName: controller.hasModel ? controller.fileName
                : controller.iedCount > 0
                  ? qsTr("在线浏览模型（未加载 SCD / ICD / CID）")
                  : qsTr("尚未加载 SCD / ICD / CID")
            currentIedName: root.currentIedName
            iedCount: controller.iedCount
            hasModel: controller.hasModel
            interactionEnabled: !controller.loading
            viewMode: "client"
            clientConnected: controller.connected
            clientConnecting: controller.connecting
            clientIedStates: sessionManager.iedStates
            showFullModelAction: true
            searchObjectName: "le_61850_client_iedsearch"
            listObjectName: "lsv_61850_client_ieds"
            searchPlaceholder: qsTr("搜索 IED 名称或描述…")
            emptyText: qsTr("加载模型后在这里选择要连接的 IED")
            noMatchText: qsTr("没有匹配的 IED")
            footerText: controller.currentIedName.length > 0
                ? qsTr("已选择 %1").arg(controller.currentIedName)
                : qsTr("未选择 IED")
            fullModelActionText: qsTr("查看完整模型")
            fullModelActionObjectName: "btn_61850_client_fullmodel"
            onSearchTextEdited: text => sessionManager.setIedSearchText(text)
            onIedActivated: row => root.selectIed(row)
            onFullModelRequested: fullModelDialog.open()
        }
    }

    Panel {
        objectName: "panel_61850_client_pointdetails"
        parent: root.compactWidth ? compactPointDetails.contentItem : detailsDock
        anchors.fill: parent
        contentPadding: 12

        ColumnLayout {
            anchors.fill: parent
            spacing: 10
            RowLayout {
                Layout.fillWidth: true
                Label {
                    Layout.fillWidth: true
                    text: qsTr("对象详情")
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontSection
                    font.weight: Font.Bold
                }
                AppToolButton {
                    implicitWidth: 28
                    implicitHeight: 28
                    hoverEnabled: true
                    Accessible.name: qsTr("收起详情")
                    ToolTip.visible: hovered
                    ToolTip.delay: 400
                    ToolTip.text: qsTr("收起详情")
                    contentItem: AppIcon {
                        name: "chevron"
                        iconSize: 13
                        rotation: 180
                        iconColor: Theme.secondaryText
                    }
                    onClicked: {
                        if (root.compactWidth)
                            compactPointDetails.close()
                        else
                            root.pointDetailsVisible = false
                    }
                }
            }
            Flickable {
                id: pointDetailsScroll
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                contentWidth: width
                contentHeight: pointDetailsContent.implicitHeight
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }

                ColumnLayout {
                    id: pointDetailsContent
                    width: pointDetailsScroll.width
                    spacing: 10
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Label {
                            Layout.fillWidth: true
                            text: dataList.currentItem ? dataList.currentItem.pointReference : "—"
                            color: Theme.accentDark
                            font.pixelSize: Theme.fontSmall
                            font.family: "Consolas"
                            wrapMode: Text.WrapAnywhere
                        }
                        AppToolButton {
                            objectName: "btn_61850_client_copyreference"
                            implicitWidth: 26
                            implicitHeight: 26
                            enabled: dataList.currentItem !== null
                            onClicked: controller.copyToClipboard(
                                dataList.currentItem.pointReference)
                            ToolTip.visible: hovered
                            ToolTip.delay: 400
                            ToolTip.text: qsTr("复制对象引用")
                            contentItem: AppIcon {
                                name: "copy"
                                iconSize: Theme.iconSmall
                                iconColor: Theme.secondaryText
                            }
                        }
                    }
                    Iec61850PropertyTable {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 30 + rows.length * 28
                        rows: dataList.currentItem ? [
                            ["Functional constraint", dataList.currentItem.functionalConstraint],
                            ["Common data class", dataList.currentItem.commonDataClass],
                            ["Basic type", dataList.currentItem.basicType],
                            ["Description", dataList.currentItem.pointName],
                            [qsTr("单位"), dataList.currentItem.unit || "—"],
                            [qsTr("装置品质"), dataList.currentItem.deviceQualityText],
                            [qsTr("装置时标"), dataList.currentItem.deviceTimeText
                                + (dataList.currentItem.deviceTimeWarning
                                    ? qsTr("（时钟失步/故障）") : "")],
                            [qsTr("本机读取结果"), dataList.currentItem.qualityText],
                            [qsTr("本地接收时间"), dataList.currentItem.updatedTime]
                        ] : []
                    }
                    // 变位信息单独一行，避免为它再加一列挤压表宽。
                    Label {
                        Layout.fillWidth: true
                        text: dataList.currentItem
                            ? qsTr("变位 %1 次 · 最近 %2 · 上一次 %3")
                                .arg(dataList.currentItem.changeCount)
                                .arg(dataList.currentItem.lastChangeTime)
                                .arg(dataList.currentItem.previousValue)
                            : ""
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
    }

    ScrollView {
        id: workspaceScroll
        objectName: "scv_61850_client_workspace"
        anchors.fill: parent
        anchors.margins: root.compactWidth || root.compactHeight ? 8 : 18
        clip: true
        contentWidth: availableWidth
        contentHeight: Math.max(height, root.compactHeight ? 570 : 0)
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }

    ColumnLayout {
        id: workspace
        width: workspaceScroll.availableWidth
        height: workspaceScroll.contentHeight
        spacing: 8

        Panel {
            Layout.fillWidth: true
            Layout.preferredHeight: root.compactWidth ? connectionBar.implicitHeight + 20 : 58
            contentPadding: 10
            GridLayout {
                id: connectionBar
                anchors.fill: parent
                columns: root.compactWidth ? 6 : 9
                rowSpacing: 6
                columnSpacing: 9

                Label {
                    Layout.row: 0
                    Layout.column: 0
                    text: qsTr("远端 IED")
                    color: Theme.mutedText
                    font.pixelSize: Theme.fontSmall
                }
                AppTextField {
                    id: addressField
                    Layout.row: 0
                    Layout.column: 1
                    Layout.columnSpan: root.compactWidth ? (accessPointBox.visible ? 2 : 3) : 1
                    objectName: "le_61850_client_address"
                    // 窄窗口下允许压缩，最小窗口（1120）里不能把“连接 IED”挤出可视区。
                    Layout.preferredWidth: root.compactWidth ? 120 : 154
                    Layout.minimumWidth: root.compactWidth ? 75 : 104
                    Layout.fillWidth: root.compactWidth
                    Layout.maximumWidth: 200
                    text: controller.addressText
                    // 用户输入即写回控制器，切换 IED/访问点时由控制器给出新的 SCL 地址。
                    onTextEdited: controller.addressText = text
                    enabled: !root.connected && !controller.connecting && !controller.loading
                }
                AppComboBox {
                    id: accessPointBox
                    Layout.row: 0
                    Layout.column: root.compactWidth ? 3 : 2
                    objectName: "cmb_61850_client_accesspoint"
                    Layout.preferredWidth: root.compactWidth ? 80 : 168
                    Layout.minimumWidth: root.compactWidth ? 58 : 96
                    Layout.maximumWidth: 220
                    // 单个访问点的工程不需要选择；多个访问点或 A/B 网时才出现。
                    visible: controller.accessPointOptions.length > 1
                    model: controller.accessPointOptions
                    currentIndex: controller.accessPointIndex
                    enabled: !root.connected && !controller.connecting && !controller.loading
                    onActivated: index => controller.accessPointIndex = index
                }
                AppButton {
                    objectName: "btn_61850_client_model"
                    Layout.row: 0
                    Layout.column: root.compactWidth ? 4 : 3
                    Layout.columnSpan: root.compactWidth ? (2) : 1
                    // 不在按钮里放完整文件名：长文件名会把右侧连接按钮挤出可视区，
                    // 当前文件名由左侧 IED 列表的文件栏显示。
                    text: controller.hasModel ? qsTr("更换模型…") : qsTr("加载模型…")
                    iconName: "folder"
                    compact: true
                    subtle: true
                    Layout.maximumWidth: 132
                    enabled: sessionManager.modelReplacementAllowed && !controller.loading
                    onClicked: modelFileDialog.open()
                    ToolTip.visible: hovered && controller.hasModel
                    ToolTip.delay: 400
                    ToolTip.text: controller.fileName
                }
                AppButton {
                    objectName: "btn_61850_client_compact_ieds"
                    Layout.row: root.compactWidth ? 1 : 0
                    Layout.column: root.compactWidth ? 0 : 4
                    Layout.columnSpan: root.compactWidth ? (2) : 1
                    text: qsTr("IED 列表")
                    compact: true
                    subtle: true
                    visible: root.compactWidth
                    onClicked: compactIeds.open()
                }
                AppButton {
                    objectName: "btn_61850_client_connectionsettings"
                    Layout.row: root.compactWidth ? 1 : 0
                    Layout.column: root.compactWidth ? 2 : 5
                    iconName: "settings"
                    modernIcons: true
                    windowControlStyle: true
                    windowControlIconSize: 18
                    implicitWidth: 32
                    implicitHeight: 28
                    Accessible.name: qsTr("连接设置")
                    ToolTip.visible: hovered
                    ToolTip.delay: 400
                    ToolTip.text: qsTr("连接设置")
                    onClicked: connectionSettingsDialog.open()
                }
                Item {
                    Layout.row: root.compactWidth ? 1 : 0
                    Layout.column: root.compactWidth ? 3 : 6
                    Layout.fillWidth: true
                }
                Rectangle {
                    Layout.row: root.compactWidth ? 1 : 0
                    Layout.column: root.compactWidth ? 4 : 7
                    implicitWidth: Math.min(connectionStatus.implicitWidth, root.compactWidth ? 88 : 190) + 36
                    implicitHeight: 30
                    radius: 15
                    color: root.connected ? Theme.successSoft : Theme.surfaceMuted
                    border.color: root.connected ? Theme.successBorder : Theme.border
                    RowLayout {
                        anchors.centerIn: parent
                        spacing: 6
                        Rectangle {
                            Layout.preferredWidth: 8
                            Layout.preferredHeight: 8
                            radius: 4
                            color: root.connected ? Theme.success : Theme.mutedText
                        }
                        Label {
                            id: connectionStatus
                            // IED 名可能很长：限制宽度并省略，避免把右侧连接按钮挤出可视区。
                            Layout.maximumWidth: root.compactWidth ? 88 : 190
                            text: root.connected ? qsTr("%1 · 已关联").arg(root.currentIedName)
                                                 : controller.stateText
                            color: root.connected ? Theme.success : Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }
                    }
                }
                // 模型对象数与 IED 数已在点表底部与 IED 列表标题展示，工具条不再重复占位。
                AppButton {
                    objectName: "btn_61850_client_connect"
                    Layout.row: root.compactWidth ? 1 : 0
                    Layout.column: root.compactWidth ? 5 : 8
                    enabled: !controller.loading
                    text: root.connected ? qsTr("断开连接")
                        : controller.connecting ? qsTr("取消连接") : qsTr("连接 IED")
                    iconName: root.connected || controller.connecting ? "stop" : "play"
                    primary: !root.connected && !controller.connecting
                    compact: true
                    accentColor: root.connected || controller.connecting
                        ? Theme.danger : Theme.accent
                    onClicked: {
                        sessionManager.clearError()
                        if (root.connected || controller.connecting)
                            controller.disconnectFromIed()
                        else
                            controller.connectToIed(addressField.text, portField.text,
                                localAddressBox.currentIndex > 0 ? localAddressBox.currentText : "")
                    }
                }
            }
        }

        Rectangle {
            visible: sessionManager.errorText.length > 0 || controller.errorText.length > 0 || controller.statusText.length > 0
            Layout.fillWidth: true
            Layout.preferredHeight: visible ? 36 : 0
            radius: Theme.radiusSmall
            color: sessionManager.errorText.length > 0 || controller.errorText.length > 0 ? Theme.dangerSoft : Theme.surfaceBlue
            border.color: sessionManager.errorText.length > 0 || controller.errorText.length > 0 ? Theme.danger : Theme.border

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 11
                anchors.rightMargin: 11
                spacing: 8

                AppIcon {
                    name: sessionManager.errorText.length > 0 || controller.errorText.length > 0 ? "question" : "bell"
                    iconSize: Theme.iconSmall
                    iconColor: sessionManager.errorText.length > 0 || controller.errorText.length > 0 ? Theme.danger : Theme.accent
                }
                Label {
                    Layout.fillWidth: true
                    text: sessionManager.errorText.length > 0 ? sessionManager.errorText
                        : controller.errorText.length > 0 ? controller.errorText : controller.statusText
                    color: sessionManager.errorText.length > 0 || controller.errorText.length > 0 ? Theme.danger : Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                    elide: Text.ElideRight
                }
                // 模型不一致会禁用写入/遥控/报告，必须能进一步查看两侧差异。
                AppButton {
                    objectName: "btn_61850_client_mismatchdetail"
                    visible: controller.modelMismatchDetail.length > 0
                    text: qsTr("差异详情")
                    compact: true
                    subtle: true
                    onClicked: mismatchDialog.open()
                }
            }
        }

        SplitView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            orientation: Qt.Vertical
            handle: Rectangle {
                implicitWidth: 6
                implicitHeight: 8
                color: SplitHandle.hovered ? Theme.accentSoft : Theme.windowBackground
            }

            RowLayout {
                SplitView.fillHeight: true
                SplitView.minimumHeight: root.compactHeight ? 390 : 360
                spacing: 10

                Item {
                    id: iedDock
                    visible: !root.compactWidth
                    Layout.preferredWidth: 265
                    Layout.minimumWidth: 220
                    Layout.maximumWidth: 340
                    Layout.fillHeight: true
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 0

                    StackLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        currentIndex: root.stackedIndex

                        RowLayout {
                            spacing: 10

                            Panel {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                contentPadding: 0

                                ColumnLayout {
                                    anchors.fill: parent
                                    spacing: 0
                                    GridLayout {
                                        id: dataNavigation
                                        Layout.fillWidth: true
                                        Layout.margins: 8
                                        columns: width >= 830 ? 2 : 1
                                        rowSpacing: 4
                                        columnSpacing: 8
                                        Label {
                                            objectName: "lbl_61850_client_data_title"
                                            Layout.fillWidth: true
                                            Layout.minimumWidth: dataNavigation.columns === 2 ? 172 : 0
                                            elide: Text.ElideRight
                                            text: controller.category === 0
                                                ? qsTr("%1 · 遥信数据  ·  %2 项").arg(root.currentIedName).arg(controller.visiblePointCount)
                                                : qsTr("%1 · 遥测数据  ·  %2 项").arg(root.currentIedName).arg(controller.visiblePointCount)
                                            color: Theme.primaryText
                                            font.pixelSize: Theme.fontSection
                                            font.weight: Font.Bold
                                        }
                                        WorkspaceNavigation {
                                            Layout.fillWidth: true
                                            selectorObjectName: "cmb_61850_client_category"
                                            reportButtonObjectName: "btn_61850_client_reports"
                                        }
                                    }
                                    Iec61850ResizableHeader {
                                        id: dataHeader
                                        objectName: "header_61850_client_points"
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: Theme.tableHeaderHeight + 31
                                        // 装置品质/时标来自装置自己的 q/t；“本机读取结果”只表示本工具是否读到值。
                                        labels: [qsTr("描述"), qsTr("对象引用"), "FC", "CDC", qsTr("当前值"),
                                            qsTr("装置品质"), qsTr("装置时标"), qsTr("本机读取"),
                                            qsTr("本地接收时间")]
                                        defaultFractions: [0.16, 0.24, 0.05, 0.06, 0.12, 0.11, 0.12, 0.07, 0.07]
                                        minimumColumnWidths: [80, 130, 40, 44, 72, 62, 86, 54, 72]
                                        headerObjectNamePrefix: "header_61850_client_points_"
                                        filterObjectNamePrefix: "le_61850_client_pointfilter_"
                                        filterPlaceholder: qsTr("过滤")
                                        filterAccessibleName: qsTr("按%1过滤")
                                        onFilterTextEdited: (column, text) =>
                                            sessionManager.activeController.setPointColumnFilter(column, text)
                                    }
                                    ListView {
                                        id: dataList
                                        objectName: controller.category === 0
                                            ? "lsv_61850_client_signal" : "lsv_61850_client_telemetry"
                                        Layout.fillWidth: true
                                        Layout.fillHeight: true
                                        model: controller.pointModel
                                        currentIndex: root.selectedDataIndex
                                        clip: true
                                        boundsBehavior: Flickable.StopAtBounds
                                        ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }

                                        function rowText(row) {
                                            return row ? row.cells.join("\t") : ""
                                        }

                                        // 引用要能带走：现场对点常需要把它贴给后台或厂家。
                                        Iec61850TableCopyMenu {
                                            objectName: "menu_61850_client_points"
                                            target: dataList
                                            referenceProperty: "pointReference"
                                            rowTextProvider: row => dataList.rowText(row)
                                            copyHandler: text => controller.copyToClipboard(text)
                                        }

                                        delegate: Rectangle {
                                            id: dataRow
                                            required property int index
                                            required property string pointName
                                            required property string pointReference
                                            required property string functionalConstraint
                                            required property string commonDataClass
                                            required property string basicType
                                            required property string pointValue
                                            required property string unit
                                            required property string qualityText
                                            required property int qualityState
                                            required property int changeCount
                                            required property string updatedTime
                                            required property string deviceQualityText
                                            required property int deviceQualityState
                                            required property string deviceTimeText
                                            required property bool deviceTimeWarning
                                            // 变位次数并进读取结果列：单独加一列会挤掉最小窗口下的其他列。
                                            readonly property string statusCell: qualityText
                                                + (changeCount > 0 ? "  ×" + changeCount : "")
                                            readonly property var cells: [pointName, pointReference,
                                                functionalConstraint, commonDataClass,
                                                unit.length > 0 ? pointValue + " " + unit : pointValue,
                                                deviceQualityText,
                                                deviceTimeWarning ? deviceTimeText + " ⚠" : deviceTimeText,
                                                statusCell, updatedTime]
                                            width: dataList.width
                                            height: Theme.tableRowHeight
                                            color: index === root.selectedDataIndex || dataHover.hovered ? Theme.accentSoft
                                                : index % 2 ? Theme.tableZebra : Theme.surface
                                            border.width: activeFocus ? 2 : 0
                                            border.color: Theme.accent
                                            activeFocusOnTab: true
                                            Accessible.role: Accessible.Button
                                            Accessible.name: qsTr("%1，%2，当前值 %3")
                                                .arg(pointName).arg(pointReference).arg(pointValue)
                                            Row {
                                                anchors.fill: parent
                                                Repeater {
                                                    model: parent.parent.cells
                                                    Label {
                                                        required property int index
                                                        required property var modelData
                                                        width: dataHeader.columnWidth(index, dataList.width)
                                                        height: Theme.tableRowHeight
                                                        leftPadding: 10
                                                        rightPadding: 6
                                                        text: (index === 5 || index === 7)
                                                            ? "●  " + modelData : modelData
                                                        // 5 装置品质、6 装置时标、7 本机读取，按状态着色而非译文：
                                                        // 1 良好 / 2 可疑或无效 / 3 试验或封锁，与本机读取状态分开判断。
                                                        color: index === 5
                                                            ? (dataRow.deviceQualityState === 1 ? Theme.success
                                                                : dataRow.deviceQualityState === 2 ? Theme.danger
                                                                : dataRow.deviceQualityState === 3 ? Theme.warning
                                                                : Theme.mutedText)
                                                            : index === 6
                                                                ? (dataRow.deviceTimeWarning ? Theme.danger : Theme.secondaryText)
                                                                : index === 7
                                                                    ? (dataRow.qualityState === 1 ? Theme.success : Theme.mutedText)
                                                                    : index === 4 ? Theme.primaryText : Theme.secondaryText
                                                        font.pixelSize: Theme.fontSmall
                                                        font.family: index === 1 ? "Cascadia Mono" : "Segoe UI"
                                                        verticalAlignment: Text.AlignVCenter
                                                        elide: Text.ElideRight
                                                    }
                                                }
                                            }
                                            MouseArea {
                                                anchors.fill: parent
                                                onClicked: root.selectedDataIndex = dataRow.index
                                                // 双击整行等于“看这条的详情”：先选中再展开详情面板，已展开时不再重复动作。
                                                onDoubleClicked: {
                                                    root.selectedDataIndex = dataRow.index
                                                    root.pointDetailsVisible = true
                                                }
                                            }
                                            HoverHandler { id: dataHover }
                                            Keys.onReturnPressed: root.selectedDataIndex = dataRow.index
                                            Keys.onSpacePressed: root.selectedDataIndex = dataRow.index
                                        }
                                        Label {
                                            anchors.centerIn: parent
                                            width: parent.width - 32
                                            visible: dataList.count === 0
                                            text: !controller.hasModel && !root.connected
                                                ? qsTr("请先加载 SCD、ICD 或 CID 模型，或连接 IED")
                                                : controller.pointCount === 0
                                                    ? qsTr("当前 IED 中没有可归类的四遥数据")
                                                    : qsTr("当前分类或搜索条件下没有数据")
                                            color: Theme.mutedText
                                            font.pixelSize: Theme.fontBody
                                            horizontalAlignment: Text.AlignHCenter
                                            wrapMode: Text.WordWrap
                                        }
                                    }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        Layout.leftMargin: 11
                                        Layout.rightMargin: 11
                                        Layout.preferredHeight: 40
                                        AppButton {
                                            text: qsTr("读取所选")
                                            iconName: "download"
                                            compact: true
                                            enabled: root.connected && root.selectedDataIndex >= 0
                                                && root.selectedDataIndex < controller.visiblePointCount
                                                && !controller.busy
                                            onClicked: controller.readPoint(root.selectedDataIndex)
                                        }
                                        AppButton {
                                            text: qsTr("批量读取")
                                            iconName: "refresh"
                                            compact: true
                                            subtle: true
                                            enabled: root.connected && controller.visiblePointCount > 0
                                                && !controller.busy
                                            onClicked: controller.readVisiblePoints()
                                        }
                                        AppSwitch {
                                            checked: root.autoRefresh
                                            onToggled: controller.autoRefresh = checked
                                        }
                                        Label { text: qsTr("自动刷新 · 1 s"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                                        Item { Layout.fillWidth: true }
                                        AppButton {
                                            objectName: "btn_61850_client_exportpoints"
                                            text: qsTr("导出点表")
                                            iconName: "download"
                                            compact: true
                                            subtle: true
                                            enabled: controller.visiblePointCount > 0
                                            onClicked: pointExportDialog.open()
                                        }
                                        Label { text: qsTr("显示 %1 / %2 项").arg(controller.visiblePointCount).arg(controller.pointCount); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                                    }
                                }
                            }

                            Item {
                                id: detailsDock
                                visible: root.inlinePointDetails
                                Layout.preferredWidth: 278
                                Layout.minimumWidth: 250
                                Layout.maximumWidth: 330
                                Layout.fillHeight: true
                            }
                        }

                        ColumnLayout {
                            spacing: 8
                            Panel {
                                Layout.fillWidth: true
                                Layout.preferredHeight: reportNavigation.implicitHeight + 16
                                contentPadding: 8
                                GridLayout {
                                    id: reportNavigation
                                    anchors.fill: parent
                                    columns: width >= 900 ? 2 : 1
                                    rowSpacing: 4
                                    columnSpacing: 8
                                    SectionTabs {
                                        Layout.fillWidth: reportNavigation.columns === 1
                                        id: reportTabs
                                        objectName: "tab_61850_client_reports"
                                        titles: [qsTr("报告控制块"), qsTr("报告条目")]
                                        tabCounts: [controller.reportCount, controller.reportEntryCount]
                                    }
                                    WorkspaceNavigation {
                                        Layout.fillWidth: true
                                        selectorObjectName: "cmb_61850_client_report_category"
                                        reportButtonObjectName: "btn_61850_client_exit_reports"
                                    }
                                }
                            }
                            StackLayout {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                currentIndex: reportTabs.currentIndex
                                Panel {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    contentPadding: 0
                                    ColumnLayout {
                                        anchors.fill: parent
                                        spacing: 0
                                        RowLayout {
                                            Layout.fillWidth: true
                                            Layout.margins: 11
                                            Layout.preferredHeight: Theme.controlHeight
                                            Label {
                                                Layout.fillWidth: true
                                                text: qsTr("%1 · 报告控制块  ·  %2 项").arg(root.currentIedName).arg(controller.visibleReportCount)
                                                color: Theme.primaryText
                                                font.pixelSize: Theme.fontSection
                                                font.weight: Font.Bold
                                                elide: Text.ElideRight
                                            }
                                            // 订阅与 GI 只保留页脚一处入口，避免同一动作两个按钮语义不一致。
                                            AppTextField {
                                                id: reportSearch
                                                objectName: "le_61850_reportsearch"
                                                Layout.preferredWidth: 190
                                                Layout.minimumWidth: 120
                                                placeholderText: qsTr("搜索 RCB…")
                                                font.pixelSize: Theme.fontSmall
                                                onTextEdited: controller.setReportSearchText(text)
                                            }
                                        }
                                        RowLayout {
                                            Layout.fillWidth: true
                                            Layout.leftMargin: 11
                                            Layout.rightMargin: 11
                                            Layout.bottomMargin: 8
                                            AppCheckBox {
                                                objectName: "chk_61850_client_selectvisiblereports"
                                                text: qsTr("全选当前结果")
                                                tristate: true
                                                checkState: controller.selectedVisibleReportCount === 0 ? Qt.Unchecked
                                                    : controller.selectedVisibleReportCount === controller.controllableVisibleReportCount
                                                        ? Qt.Checked : Qt.PartiallyChecked
                                                nextCheckState: function() {
                                                    return controller.selectedVisibleReportCount === controller.controllableVisibleReportCount
                                                        ? Qt.Unchecked : Qt.Checked
                                                }
                                                enabled: controller.controllableVisibleReportCount > 0 && !controller.busy
                                                onClicked: controller.selectVisibleReports(
                                                    controller.selectedVisibleReportCount < controller.controllableVisibleReportCount)
                                            }
                                            Label {
                                                text: qsTr("已选 %1 项").arg(controller.selectedReportCount)
                                                color: Theme.secondaryText
                                                font.pixelSize: Theme.fontSmall
                                            }
                                            AppButton {
                                                objectName: "btn_61850_client_subscribeselected"
                                                text: qsTr("启用所选")
                                                compact: true
                                                primary: true
                                                enabled: root.connected && controller.reportOperationsAllowed && controller.selectedReportCount > 0 && !controller.busy
                                                onClicked: controller.setSelectedReportsEnabled(true)
                                            }
                                            AppButton {
                                                objectName: "btn_61850_client_unsubscribeselected"
                                                text: qsTr("取消所选订阅")
                                                compact: true
                                                subtle: true
                                                enabled: root.connected && controller.reportOperationsAllowed && controller.selectedReportCount > 0 && !controller.busy
                                                onClicked: controller.setSelectedReportsEnabled(false)
                                            }
                                            Item { Layout.fillWidth: true }
                                            AppCheckBox {
                                                objectName: "chk_61850_client_reportrestore"
                                                text: qsTr("重连后恢复订阅")
                                                checked: controller.autoRestoreReports
                                                enabled: root.connected && !controller.busy
                                                onClicked: controller.autoRestoreReports = checked
                                            }
                                        }
                                        Iec61850ResizableHeader {
                                            id: reportHeader
                                            objectName: "header_61850_client_reports"
                                            Layout.fillWidth: true
                                            Layout.preferredHeight: Theme.tableHeaderHeight
                                            labels: [qsTr("RCB 对象引用"), qsTr("类型"), qsTr("数据集"), qsTr("触发选项"), qsTr("状态"), qsTr("最后报告")]
                                            defaultFractions: [0.22, 0.14, 0.15, 0.18, 0.13, 0.18]
                                            minimumColumnWidths: [110, 58, 76, 84, 64, 82]
                                            filtersVisible: false
                                            headerObjectNamePrefix: "header_61850_client_reports_"
                                        }
                                        ListView {
                                            id: reportList
                                            objectName: "lsv_61850_client_reports"
                                            Layout.fillWidth: true
                                            Layout.fillHeight: true
                                            model: controller.reportModel
                                            currentIndex: root.selectedReportIndex
                                            clip: true
                                            delegate: Rectangle {
                                                id: reportRow
                                                required property int index
                                                required property string rcb
                                                required property string kind
                                                required property string dataset
                                                required property string trigger
                                                required property string state
                                                required property bool subscribed
                                                required property bool selected
                                                required property bool controllable
                                                required property string failure
                                                required property string updated
                                                readonly property var cells: [rcb, kind, dataset, trigger, state, updated]
                                                width: reportList.width
                                                height: 44
                                                color: index === root.selectedReportIndex ? Theme.accentSoft
                                                    : index % 2 ? Theme.tableZebra : Theme.surface
                                                border.color: Theme.divider
                                                Row {
                                                    anchors.fill: parent
                                                    Repeater {
                                                        model: parent.parent.cells
                                                        Label {
                                                            required property int index
                                                            required property var modelData
                                                            width: reportHeader.columnWidth(index, reportList.width)
                                                            height: 44
                                                            leftPadding: index === 0 ? 36 : 9
                                                            rightPadding: 5
                                                            text: index === 4 ? "●  " + modelData : modelData
                                                            color: index === 4
                                                                ? (reportRow.failure.length > 0 ? Theme.danger
                                                                   : reportRow.subscribed ? Theme.success : Theme.mutedText)
                                                                : Theme.secondaryText
                                                            font.pixelSize: Theme.fontSmall
                                                            verticalAlignment: Text.AlignVCenter
                                                            elide: index === 0 ? Text.ElideMiddle : Text.ElideRight
                                                        }
                                                    }
                                                }
                                                MouseArea {
                                                    anchors.fill: parent
                                                    onClicked: root.selectedReportIndex = reportRow.index
                                                }
                                                AppCheckBox {
                                                    objectName: "chk_61850_client_reportselection"
                                                    anchors.left: parent.left
                                                    anchors.leftMargin: 5
                                                    anchors.verticalCenter: parent.verticalCenter
                                                    width: 28
                                                    z: 1
                                                    checked: reportRow.selected
                                                    enabled: reportRow.controllable && !controller.busy
                                                    onClicked: controller.setReportSelected(reportRow.index, checked)
                                                }
                                                HoverHandler { id: reportHover }
                                                ToolTip.visible: reportHover.hovered
                                                ToolTip.delay: 400
                                                ToolTip.text: reportRow.rcb + "\n" + reportRow.state
                                            }
                                        }
                                        RowLayout {
                                            Layout.fillWidth: true
                                            Layout.margins: 12
                                            Label {
                                                Layout.fillWidth: true
                                                text: reportList.currentItem
                                                    ? qsTr("选中 %1 · %2").arg(reportList.currentItem.rcb).arg(reportList.currentItem.state)
                                                    : controller.visibleReportCount > 0
                                                      ? qsTr("请选择报告控制块")
                                                      : controller.reportCount > 0
                                                        ? qsTr("没有匹配的报告控制块") : qsTr("当前 IED 没有报告控制块")
                                                color: Theme.secondaryText
                                                font.pixelSize: Theme.fontSmall
                                                elide: Text.ElideRight
                                            }
                                            Label {
                                                text: qsTr("状态为本机订阅结果，未回读 RptEna")
                                                color: Theme.mutedText
                                                font.pixelSize: Theme.fontSmall
                                            }
                                            AppButton {
                                                objectName: "btn_61850_client_subscribe"
                                                text: reportList.currentItem && reportList.currentItem.subscribed
                                                    ? qsTr("取消订阅") : qsTr("启用订阅")
                                                compact: true
                                                primary: !(reportList.currentItem && reportList.currentItem.subscribed)
                                                enabled: root.connected && controller.reportOperationsAllowed
                                                    && reportList.currentItem && reportList.currentItem.controllable && !controller.busy
                                                onClicked: controller.setReportEnabled(root.selectedReportIndex,
                                                    !(reportList.currentItem && reportList.currentItem.subscribed))
                                            }
                                            AppButton {
                                                text: qsTr("完整性扫描 GI")
                                                iconName: "refresh"
                                                compact: true
                                                enabled: root.connected && controller.reportOperationsAllowed && reportList.currentItem
                                                    && reportList.currentItem.subscribed && !controller.busy
                                                onClicked: controller.triggerGeneralInterrogation(root.selectedReportIndex)
                                            }
                                        }
                                    }
                                }

                                Panel {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    contentPadding: 0
                                    ColumnLayout {
                                        anchors.fill: parent
                                        spacing: 0
                                        RowLayout {
                                            Layout.fillWidth: true
                                            Layout.margins: 11
                                            Layout.preferredHeight: Theme.controlHeight
                                            Label {
                                                Layout.fillWidth: true
                                                text: qsTr("%1 · 当前连接的报告条目  ·  %2 条")
                                                    .arg(root.currentIedName).arg(controller.reportEntryCount)
                                                color: Theme.primaryText
                                                font.pixelSize: Theme.fontSection
                                                font.weight: Font.Bold
                                                elide: Text.ElideRight
                                            }
                                            Label {
                                                text: qsTr("装置时标优先；未上送时显示“—”")
                                                color: Theme.mutedText
                                                font.pixelSize: Theme.fontSmall
                                            }
                                            AppButton {
                                                objectName: "btn_61850_client_clearentries"
                                                text: qsTr("清空")
                                                compact: true
                                                subtle: true
                                                enabled: controller.reportEntryCount > 0
                                                onClicked: controller.clearReportEntries()
                                            }
                                            AppButton {
                                                objectName: "btn_61850_client_exportentries"
                                                text: qsTr("导出条目")
                                                iconName: "download"
                                                compact: true
                                                subtle: true
                                                enabled: controller.reportEntryCount > 0
                                                onClicked: reportEntryExportDialog.open()
                                            }
                                        }
                                        Iec61850ResizableHeader {
                                            id: entryHeader
                                            objectName: "header_61850_client_entries"
                                            Layout.fillWidth: true
                                            Layout.preferredHeight: Theme.tableHeaderHeight
                                            labels: [qsTr("装置时标"), qsTr("本地接收"), qsTr("成员引用"),
                                                     qsTr("值"), qsTr("上送原因"), "SqNum"]
                                            defaultFractions: [0.22, 0.22, 0.28, 0.12, 0.10, 0.06]
                                            minimumColumnWidths: [128, 128, 150, 56, 56, 48]
                                            filtersVisible: false
                                            headerObjectNamePrefix: "header_61850_client_entries_"
                                        }
                                        ListView {
                                            id: entryList
                                            objectName: "lsv_61850_client_entries"
                                            Layout.fillWidth: true
                                            Layout.fillHeight: true
                                            clip: true
                                            model: controller.reportEntryModel
                                            ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }

                                            Label {
                                                objectName: "lbl_61850_client_reportempty"
                                                parent: entryList
                                                anchors.centerIn: entryList
                                                width: Math.min(implicitWidth, Math.max(0, entryList.width - 24))
                                                visible: controller.reportEntryCount === 0
                                                text: controller.connecting
                                                    ? qsTr("正在建立 MMS 关联，尚不能查看本次连接的报告。")
                                                    : !root.connected
                                                      ? qsTr("当前没有 MMS 关联。请先查看连接状态和通信日志。")
                                                      : !controller.reportOperationsAllowed
                                                        ? (controller.modelMismatchDetail.length > 0
                                                            ? qsTr("MMS 已关联，但模型不一致，报告操作受限。请查看模型差异。")
                                                            : qsTr("MMS 已关联，但在线模型尚未通过核验，报告操作受限。"))
                                                        : qsTr("当前没有保留的报告条目。请核对控制块的本机订阅结果、触发条件及是否清空过条目；空表不代表装置未发送。")
                                                color: Theme.mutedText
                                                font.pixelSize: Theme.fontSmall
                                                horizontalAlignment: Text.AlignHCenter
                                                wrapMode: Text.WordWrap
                                            }

                                            function rowText(row) {
                                                return row ? row.cells.join("\t") : ""
                                            }

                                            Iec61850TableCopyMenu {
                                                objectName: "menu_61850_client_entries_table"
                                                target: entryList
                                                referenceProperty: "entryReference"
                                                rowTextProvider: row => entryList.rowText(row)
                                                copyHandler: text => controller.copyToClipboard(text)
                                            }

                                            delegate: Rectangle {
                                                id: entryRow
                                                required property int index
                                                required property string deviceTime
                                                required property string receivedTime
                                                required property string entryReference
                                                required property string entryValue
                                                required property string entryReason
                                                required property string entrySequence
                                                required property bool bufferOverflow
                                                // 缓冲溢出是现场最需要看见的异常：标在值前面而不是只留日志。
                                                readonly property string valueCell: bufferOverflow
                                                    ? "⚠ " + entryValue : entryValue
                                                readonly property var cells: [deviceTime, receivedTime,
                                                    entryReference, valueCell, entryReason, entrySequence]
                                                width: entryList.width
                                                height: 40
                                                color: index % 2 ? Theme.tableZebra : Theme.surface
                                                border.color: Theme.divider
                                                Row {
                                                    anchors.fill: parent
                                                    Repeater {
                                                        model: parent.parent.cells
                                                        Label {
                                                            required property int index
                                                            required property var modelData
                                                            width: entryHeader.columnWidth(index, entryList.width)
                                                            height: 40
                                                            leftPadding: 9
                                                            rightPadding: 5
                                                            text: modelData
                                                            color: (entryRow.bufferOverflow && index === 3)
                                                                ? Theme.danger : Theme.secondaryText
                                                            font.pixelSize: Theme.fontSmall
                                                            font.family: index === 2 ? "Cascadia Mono" : "Segoe UI"
                                                            verticalAlignment: Text.AlignVCenter
                                                            elide: Text.ElideRight
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        RowLayout {
                            spacing: 10
                            Panel {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                contentPadding: 14
                                ColumnLayout {
                                    anchors.fill: parent
                                    spacing: 12
                                    Label {
                                        Layout.fillWidth: true
                                        text: qsTr("控制对象")
                                        color: Theme.primaryText
                                        font.pixelSize: Theme.fontSection
                                        font.weight: Font.Bold
                                    }
                                    WorkspaceNavigation { Layout.fillWidth: true }
                                    Iec61850PointPicker {
                                        id: controlTarget
                                        objectName: "picker_61850_control_target"
                                        Layout.fillWidth: true
                                        optionLabels: root.stackedIndex === 2 ? controller.visiblePointOptions : []
                                        onActivated: index => {
                                            if (root.stackedIndex === 2)
                                                root.selectedDataIndex = index
                                        }
                                    }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            Label { text: qsTr("控制值类型"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                                            AppComboBox {
                                                id: controlEncodingBox
                                                Layout.fillWidth: true
                                                model: [qsTr("自动（按 SCL）"), "SPC Boolean", qsTr("DPC 双点")]
                                            }
                                        }
                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            Label { text: qsTr("期望终态"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                                            AppComboBox {
                                                id: controlValueBox
                                                Layout.fillWidth: true
                                                model: [qsTr("分闸 off"), qsTr("合闸 on")]
                                            }
                                        }
                                    }
                                    Iec61850PropertyTable {
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 174
                                        firstHeader: qsTr("互锁与状态检查")
                                        secondHeader: qsTr("结果")
                                        rows: [
                                            [qsTr("当前值"), root.selectedPointDetails.value || "—"],
                                            [qsTr("描述"), root.selectedPointDetails.description || "—"],
                                            [qsTr("公共数据类"), root.selectedPointDetails.cdc || "—"],
                                            [qsTr("互锁检查"), qsTr("随命令请求")],
                                            [qsTr("连接状态"), controller.stateText]
                                        ]
                                    }
                                    Label {
                                        objectName: "lbl_61850_client_selectedcontrol"
                                        Layout.fillWidth: true
                                        visible: controller.hasSelectedControl
                                        text: qsTr("已选择：%1。请先取消选择或等待超时后再选择其他对象。")
                                            .arg(controller.selectedControlReference)
                                        color: Theme.mutedText
                                        font.pixelSize: Theme.fontSmall
                                        wrapMode: Text.WordWrap
                                    }
                                    Item { Layout.fillHeight: true }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        Item { Layout.fillWidth: true }
                                        AppButton {
                                            text: qsTr("仅选择 Select")
                                            compact: true
                                            subtle: true
                                            enabled: root.connected && root.selectedDataIndex >= 0
                                                && controlTarget.selectedIndex === root.selectedDataIndex && !controller.busy
                                            onClicked: controller.operatePoint(root.selectedDataIndex,
                                                controlValueBox.currentIndex === 1, true,
                                                controlEncodingBox.currentIndex - 1)
                                        }
                                        AppButton {
                                            objectName: "btn_61850_client_cancelselect"
                                            text: qsTr("取消选择")
                                            compact: true
                                            subtle: true
                                            enabled: root.connected && controller.hasSelectedControl && !controller.busy
                                            onClicked: controller.cancelSelectedControl()
                                        }
                                        AppButton {
                                            objectName: "btn_61850_client_operate"
                                            text: qsTr("选择并执行")
                                            iconName: "play"
                                            primary: true
                                            compact: true
                                            enabled: root.connected && root.selectedDataIndex >= 0
                                                && controlTarget.selectedIndex === root.selectedDataIndex && !controller.busy
                                            onClicked: operateDialog.open()
                                        }
                                    }
                                }
                            }
                            Panel {
                                visible: !root.compactWidth
                                Layout.preferredWidth: 320
                                Layout.fillHeight: true
                                contentPadding: 14
                                ColumnLayout {
                                    anchors.fill: parent
                                    spacing: 10
                                    Label { text: qsTr("命令顺序（静态说明）"); color: Theme.primaryText; font.pixelSize: Theme.fontSection; font.weight: Font.Bold }
                                    Repeater {
                                        model: [
                                            ["1", qsTr("Select 选择"), qsTr("由设备控制模型决定是否需要")],
                                            ["2", qsTr("Operate 执行"), qsTr("互锁检查随命令发送")],
                                            ["3", qsTr("结果确认"), qsTr("按状态点值或报告人工确认")]
                                        ]
                                        RowLayout {
                                            id: controlStepRow
                                            required property int index
                                            required property var modelData
                                            Layout.fillWidth: true
                                            spacing: 9
                                            Rectangle {
                                                Layout.preferredWidth: 25
                                                Layout.preferredHeight: 25
                                                radius: 13
                                                // 静态顺序说明：不表示任何一步已经完成。
                                                color: Theme.accentSoft
                                                Label { anchors.centerIn: parent; text: controlStepRow.modelData[0]; color: Theme.accent; font.weight: Font.Bold; font.pixelSize: 11 }
                                            }
                                            ColumnLayout {
                                                Layout.fillWidth: true
                                                spacing: 1
                                                Label { text: controlStepRow.modelData[1]; color: Theme.primaryText; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold }
                                                Label { text: controlStepRow.modelData[2]; color: Theme.mutedText; font.pixelSize: 10 }
                                            }
                                        }
                                    }
                                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.divider }
                                    Label { text: qsTr("安全提示"); color: Theme.primaryText; font.pixelSize: Theme.fontBody; font.weight: Font.DemiBold }
                                    Label {
                                        Layout.fillWidth: true
                                        text: qsTr("默认启用二次确认，不提供连续控制；互锁检查随 Control 命令发送，最终动作结果仍应通过状态点或报告确认。")
                                        color: Theme.secondaryText
                                        font.pixelSize: Theme.fontSmall
                                        wrapMode: Text.WordWrap
                                    }
                                    Item { Layout.fillHeight: true }
                                }
                            }
                        }

                        RowLayout {
                            spacing: 10

                            Panel {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                contentPadding: 14

                                ColumnLayout {
                                    anchors.fill: parent
                                    spacing: 12
                                    Label {
                                        Layout.fillWidth: true
                                        text: qsTr("遥调对象")
                                        color: Theme.primaryText
                                        font.pixelSize: Theme.fontSection
                                        font.weight: Font.Bold
                                    }
                                    WorkspaceNavigation { Layout.fillWidth: true }
                                    Iec61850PointPicker {
                                        id: adjustTarget
                                        objectName: "picker_61850_adjust_target"
                                        Layout.fillWidth: true
                                        optionLabels: root.stackedIndex === 3 ? controller.visiblePointOptions : []
                                        onActivated: index => {
                                            if (root.stackedIndex === 3)
                                                root.selectedDataIndex = index
                                        }
                                    }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            Label { text: qsTr("当前值"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                                            AppTextField { Layout.fillWidth: true; text: root.selectedPointDetails.value || "—"; readOnly: true }
                                        }
                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            Label { text: qsTr("目标设点"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                                            AppTextField {
                                                id: adjustValueField
                                                objectName: "le_61850_client_adjustvalue"
                                                Layout.fillWidth: true
                                                text: "0"
                                                validator: DoubleValidator { decimals: 1000; locale: "C" }
                                            }
                                        }
                                    }
                                    Iec61850PropertyTable {
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 174
                                        firstHeader: qsTr("约束与属性")
                                        secondHeader: qsTr("值")
                                        rows: [
                                            [qsTr("功能约束"), root.selectedPointDetails.fc || "—"],
                                            [qsTr("公共数据类"), root.selectedPointDetails.cdc || "—"],
                                            [qsTr("基本类型"), root.selectedPointDetails.type || "—"],
                                            [qsTr("描述"), root.selectedPointDetails.description || "—"],
                                            [qsTr("连接状态"), controller.stateText]
                                        ]
                                    }
                                    Item { Layout.fillHeight: true }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        Label {
                                            Layout.fillWidth: true
                                            text: qsTr("写入前将校验范围、权限和设备控制模型")
                                            color: Theme.mutedText
                                            font.pixelSize: Theme.fontSmall
                                        }
                                        AppButton {
                                            objectName: "btn_61850_client_adjust"
                                            text: qsTr("写入设点")
                                            iconName: "play"
                                            primary: true
                                            compact: true
                                            enabled: root.connected && root.selectedDataIndex >= 0
                                                && adjustTarget.selectedIndex === root.selectedDataIndex && !controller.busy
                                            onClicked: adjustDialog.open()
                                        }
                                    }
                                }
                            }

                            Panel {
                                visible: !root.compactWidth
                                Layout.preferredWidth: 320
                                Layout.fillHeight: true
                                contentPadding: 14

                                ColumnLayout {
                                    anchors.fill: parent
                                    spacing: 10
                                    Label { text: qsTr("写入顺序（静态说明）"); color: Theme.primaryText; font.pixelSize: Theme.fontSection; font.weight: Font.Bold }
                                    Repeater {
                                        model: [
                                            ["1", qsTr("值类型校验"), qsTr("必须与 SCL 基本类型一致")],
                                            ["2", qsTr("SetPoint 写入"), qsTr("由设备控制模型决定是否接受")],
                                            ["3", qsTr("回读验证"), qsTr("写入成功后自动回读该点")]
                                        ]
                                        RowLayout {
                                            id: adjustStepRow
                                            required property int index
                                            required property var modelData
                                            Layout.fillWidth: true
                                            spacing: 9
                                            Rectangle {
                                                Layout.preferredWidth: 25
                                                Layout.preferredHeight: 25
                                                radius: 13
                                                // 静态顺序说明：不表示任何一步已经完成。
                                                color: Theme.purpleSoft
                                                Label { anchors.centerIn: parent; text: adjustStepRow.modelData[0]; color: Theme.purple; font.weight: Font.Bold; font.pixelSize: 11 }
                                            }
                                            ColumnLayout {
                                                Layout.fillWidth: true
                                                spacing: 1
                                                Label { text: adjustStepRow.modelData[1]; color: Theme.primaryText; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold }
                                                Label { text: adjustStepRow.modelData[2]; color: Theme.mutedText; font.pixelSize: 10 }
                                            }
                                        }
                                    }
                                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.divider }
                                    Label { text: qsTr("操作原则"); color: Theme.primaryText; font.pixelSize: Theme.fontBody; font.weight: Font.DemiBold }
                                    Label {
                                        Layout.fillWidth: true
                                        text: qsTr("遥调与遥控分开呈现，避免把连续量设点误认为开关量操作；每次写入都保留确认和回读。")
                                        color: Theme.secondaryText
                                        font.pixelSize: Theme.fontSmall
                                        wrapMode: Text.WordWrap
                                    }
                                    Item { Layout.fillHeight: true }
                                }
                            }
                        }
                    }
                }
            }

            CommunicationLogPanel {
                id: communicationLog
                expandedHeight: 260
                collapsed: root.compactHeight
                expandedMinimumHeight: 210
                logController: controller.logController
                detailsExpanded: false
                Connections {
                    target: communicationLog.logController
                    enabled: communicationLog.visible && communicationLog.collapsed
                    function onViewRequested() {
                        communicationLog.collapsed = false
                    }
                }
            }
        }
    }
    }
}
