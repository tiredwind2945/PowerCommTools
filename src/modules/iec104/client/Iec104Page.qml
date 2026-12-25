import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services
import PowerComm.IEC104

Item {
    id: root
    readonly property Iec104ClientController controller: connectionModel.activeController
    readonly property alias connections: connectionModel
    readonly property bool connected: controller.connected
    property bool autoScroll: false
    property bool wasConnected: false
    onControllerChanged: {
        // 切换到已连接的卡片时，只同步状态，保留用户当前的日志布局。
        wasConnected = controller?.connected ?? false
        if (!dataHeader || !tableView) return
        triagePopup.visible = false
        importDialog.startAfterImport = false
        importDialog.importInitiated = false
        importDialog.sourceFile = ""
        importDialog.close()
        exampleConnectionDialog.close()
        quickPointTableDialog.close()
        advancedDialog.close()
        disconnectDialog.close()
        clearDataDialog.close()
        pointDetailDialog.close()
        tableMenu.menu.close()
        commandToast.visible = false
        commandToastTimer.stop()
        autoScrollTimer.stop()
        tableView.resetScrollPositions()
        const kinds = controller.pointKindKeys()
        dataTabs.currentIndex = controller.typeFilter === "events"
            ? kinds.length : Math.max(0, kinds.indexOf(controller.typeFilter))
        root.ensureAvailableTab()
        tableView.activeScrollTab = dataTabs.currentIndex
        for (let column = 0; column < dataHeader.filterFields.length; ++column) {
            const field = dataHeader.filterFields[column]
            if (field) field.text = controller.dataColumnFilter(column)
        }
    }

    // 记忆的页签在当前连接的点表里可能没有对应点：回退到遥信页签。
    // 尚未导入点表时不干预，保留用户预先设置的页签与过滤条件。
    function ensureAvailableTab() {
        if (controller.pointDefinitionCount === 0)
            return
        const kinds = controller.pointKindKeys()
        const index = kinds.indexOf(controller.typeFilter)
        if (controller.typeFilter === "events"
            || index < 0 || controller.tabAvailability[index])
            return
        controller.typeFilter = "yx"
        dataTabs.currentIndex = 0
    }

    // 页面切走时收起独立窗口，避免排查窗口停在其它页面上方。
    onVisibleChanged: if (!visible) triagePopup.visible = false

    function triggerConnectionAction() {
        // 已建立连接时断开需要确认；取消连接/取消重连只是停止尝试。
        if (connected)
            disconnectDialog.open()
        else if (controller.connecting || controller.retryPending)
            controller.disconnectFromServer()
        else if (controller.pointDefinitionCount === 0) {
            if (controller.importing) {
                importDialog.startAfterImport = true
                importDialog.open()
            } else {
                quickPointTableDialog.openForStart(true)
            }
        } else {
            connectCurrent()
        }
    }

    function connectCurrent() {
        if (controller.exampleNeedsConfirmation)
            exampleConnectionDialog.open()
        else
            controller.connectToServer(controller.serverAddress, controller.serverPort)
    }

    // 排查窗口与全屏日志互斥：全屏会把工作区收敛成日志，窗口也就没有对照对象了。
    function toggleTriage() {
        if (triagePopup.visible) {
            triagePopup.visible = false
            return
        }
        communicationLog.expanded = false
        triagePopup.showWindow()
    }

    readonly property var columnFractions: [0.05, 0.07, 0.09, 0.13, 0.23, 0.10, 0.11, 0.22]

    // 点详情弹窗里的"字段名 + 值"行。
    component DetailRow : RowLayout {
        id: row
        property string fieldLabel: ""
        property string fieldValue: ""
        spacing: 12
        Label {
            text: row.fieldLabel
            color: Theme.secondaryText
            font.pixelSize: Theme.fontSmall
            Layout.preferredWidth: 96
        }
        Label {
            text: row.fieldValue
            color: Theme.primaryText
            font.pixelSize: Theme.fontBody
            wrapMode: Text.WrapAnywhere
            Layout.fillWidth: true
        }
    }

    AppDialog {
        id: exampleConnectionDialog
        objectName: "dlg_104_example_connection"
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: 440
        modal: true
        title: qsTr("使用示例点表连接远端？")
        standardButtons: Dialog.Ok | Dialog.Cancel
        contentItem: Label {
            text: qsTr("即将连接 %1:%2。示例点名和控制地址可能与现场设备不符。请先导入已核对的现场点表，或确认对端使用相同的模拟点表后再继续。")
                .arg(controller.serverAddress).arg(controller.serverPort)
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
        }
        onAccepted: controller.connectToServer(controller.serverAddress, controller.serverPort)
    }
    Iec104PointTableMenu {
        id: pointTableMenu
        targetController: controller
        canReplace: !controller.importing && !controller.connected && !controller.connecting
            && !controller.retryPending && !controller.commandBusy && !controller.commandSelected
        onImportRequested: importDialog.open()
        onGenerateRequested: quickPointTableDialog.openForStart(false)
    }

    // 导入成功即关闭对话框；摘要带到这里常驻可见，不依赖弹窗内的文字。
    Iec104PointImportDialog {
        id: importDialog
        targetController: controller
        onImported: summary => dataPanel.showToast(summary, false, 6000)
    }
    Iec104QuickPointTableDialog {
        id: quickPointTableDialog
        targetController: controller
        onImportRequested: {
            importDialog.startAfterImport = startAfterGeneration
            importDialog.open()
        }
        onGenerated: {
            dataPanel.showToast(controller.importMessage, false, 6000)
            if (startAfterGeneration)
                root.connectCurrent()
        }
    }

    // 右键"查看点详情"弹窗：展示该点的完整信息与质量位明细。
    AppDialog {
        id: pointDetailDialog
        objectName: "dlg_104_point_detail"
        implicitWidth: 440
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        title: qsTr("点详情")
        standardButtons: Dialog.Close

        property int detailIoa: 0
        property string detailIoaText: ""
        property int detailSequence: 0
        property int detailPointNo: -1
        property string detailType: ""
        property string detailPointKind: ""
        property string detailName: ""
        property string detailValue: ""
        property string detailQuality: ""
        property int detailQualityRaw: 0
        property string detailTimestamp: ""
        property string detailProtocol: ""

        function fill(row) {
            detailIoa = row.ioa
            detailIoaText = row.ioaText
            detailSequence = row.index + 1
            detailPointNo = row.pointNo
            detailType = row.typeName
            detailPointKind = row.pointKind
            detailName = row.pointName
            detailValue = row.pointUnit.length > 0
                ? row.pointValue + " " + row.pointUnit : row.pointValue
            detailQuality = row.qualityText
            detailQualityRaw = row.qualityRaw
            detailTimestamp = row.timestampText
            detailProtocol = row.typeDetail
        }

        // 品质位名称由控制器统一解码（与表格“质量”列同一份位定义），
        // 这里只补“无标志”与“未知位”这两种界面文案。
        function qualityFlagText(raw) {
            if (detailPointKind === "counter")
                return controller.counterQualityFlagText(raw)
            if (raw === 0)
                return qsTr("无（数据正常）")
            const flags = controller.qualityFlagText(raw)
            return flags.length > 0 ? flags : qsTr("未知标志位")
        }

        // 全部字段按"字段名: 值"逐行拼接，供底部"复制全部内容"使用。
        function allDetailsText() {
            return [
                qsTr("序号") + ": " + detailSequence,
                qsTr("点号") + ": " + (detailPointNo >= 0 ? detailPointNo : "—"),
                qsTr("信息对象地址") + ": " + detailIoaText
                    + qsTr("（十进制 %1）").arg(detailIoa),
                qsTr("类型") + ": " + detailType,
                qsTr("名称") + ": " + detailName,
                qsTr("当前值") + ": " + detailValue,
                qsTr("质量描述") + ": " + detailQuality,
                qsTr("质量码") + ": 0x"
                    + ("0" + detailQualityRaw.toString(16).toUpperCase()).slice(-2),
                qsTr("质量位明细") + ": " + qualityFlagText(detailQualityRaw),
                qsTr("协议详情") + ": " + (detailProtocol.length > 0 ? detailProtocol : "—"),
                qsTr("最后更新") + ": " + detailTimestamp
            ].join("\n")
        }

        // 内容层必须显式指定：AppDialog 未设 contentItem 时默认是空 Item，
        // 直接声明子项会全部落在原点相互重叠，弹窗也量不到内容尺寸。
        contentItem: ColumnLayout {
            spacing: 8
            DetailRow { fieldLabel: qsTr("序号"); fieldValue: String(pointDetailDialog.detailSequence) }
            DetailRow { fieldLabel: qsTr("点号"); fieldValue: pointDetailDialog.detailPointNo >= 0 ? String(pointDetailDialog.detailPointNo) : "—" }
            DetailRow {
                fieldLabel: qsTr("信息对象地址")
                fieldValue: pointDetailDialog.detailIoaText
                    + qsTr("（十进制 %1）").arg(pointDetailDialog.detailIoa)
            }
            DetailRow { fieldLabel: qsTr("类型"); fieldValue: pointDetailDialog.detailType }
            DetailRow { fieldLabel: qsTr("名称"); fieldValue: pointDetailDialog.detailName }
            DetailRow { fieldLabel: qsTr("当前值"); fieldValue: pointDetailDialog.detailValue }
            DetailRow { fieldLabel: qsTr("质量描述"); fieldValue: pointDetailDialog.detailQuality }
            DetailRow { fieldLabel: qsTr("质量码"); fieldValue: "0x" + ("0" + pointDetailDialog.detailQualityRaw.toString(16).toUpperCase()).slice(-2) }
            DetailRow { fieldLabel: qsTr("质量位明细"); fieldValue: pointDetailDialog.qualityFlagText(pointDetailDialog.detailQualityRaw) }
            DetailRow {
                // 悬浮说明只能看不能复制，这里给出同一份协议上下文的完整可复制版本。
                visible: pointDetailDialog.detailProtocol.length > 0
                fieldLabel: qsTr("协议详情")
                fieldValue: pointDetailDialog.detailProtocol
            }
            DetailRow { fieldLabel: qsTr("最后更新"); fieldValue: pointDetailDialog.detailTimestamp }
        }

        // 自定义按钮直接声明为 footer 按钮盒的子对象（自动入盒计数并布局）；
        // 经包装属性转发按钮数组不会建立按钮盒父子关系，footer 会整体隐藏。
        footer: DialogButtonBox {
            padding: 12
            spacing: 8
            alignment: Qt.AlignRight
            background: Rectangle { color: "transparent" }
            AppButton {
                objectName: "btn_104_point_detail_copy"
                text: qsTr("复制全部内容")
                iconName: "copy"
                DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
                onClicked: controller.copyToClipboard(
                    pointDetailDialog.allDetailsText())
            }
        }
    }
    // 破坏性操作确认：断开连接与清空实时数据都不可撤销，先确认再执行，
    // 与服务端“停止监听 / 断开客户端”的确认行为保持一致。
    AppDialog {
        id: disconnectDialog
        objectName: "dlg_104_disconnect"
        implicitWidth: 440
        parent: Overlay.overlay
        anchors.centerIn: parent
        title: qsTr("断开连接？")
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        contentItem: Label {
            text: qsTr("将断开与 %1:%2 的连接，当前实时数据保留在表格中；重新连接后会再次总召。")
                .arg(controller.serverAddress).arg(controller.serverPort)
            wrapMode: Text.WordWrap
        }
        onAccepted: controller.disconnectFromServer()
    }
    AppDialog {
        id: clearDataDialog
        objectName: "dlg_104_clear_data"
        implicitWidth: 440
        parent: Overlay.overlay
        anchors.centerIn: parent
        title: qsTr("清空实时数据？")
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        contentItem: Label {
            text: qsTr("将清空表格中的 %1 个实时数据点；已导入的点表定义不受影响。")
                .arg(controller.receivedDataCount)
            wrapMode: Text.WordWrap
        }
        onAccepted: controller.clearData()
    }

    // 高级设置：公共地址与断线自动重连参数随连接配置保存，
    // 下次启动直接复用；点确定时经控制器校验，校验失败保留弹窗就地提示。
    AppDialog {
        id: advancedDialog
        objectName: "dlg_104_advanced"
        implicitWidth: 420
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(implicitWidth, parent ? Math.max(0, parent.width - 32) : implicitWidth)
        height: Math.min(implicitHeight, parent ? Math.max(0, parent.height - 24) : implicitHeight)
        modal: true
        title: qsTr("高级设置")
        property string applyError: ""
        function revealError() {
            const view = advancedBody.contentItem
            view.contentY = Math.max(0, advancedForm.implicitHeight - view.height)
        }
        onApplyErrorChanged: if (applyError.length > 0) Qt.callLater(revealError)
        property int fieldLabelWidth: Math.max(76, Math.ceil(reconnectLabelMetrics.width))
        TextMetrics {
            id: reconnectLabelMetrics
            font.pixelSize: Theme.fontSmall
            text: advancedReconnectInterval.label
        }
        contentItem: ScrollView {
            id: advancedBody
            objectName: "scv_104_advanced_form"
            clip: true
            implicitHeight: advancedForm.implicitHeight
            contentWidth: availableWidth
            contentHeight: advancedForm.implicitHeight
            onContentHeightChanged: if (advancedDialog.visible && advancedDialog.applyError.length > 0)
                Qt.callLater(advancedDialog.revealError)
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ScrollBar.vertical: AppScrollBar { x: advancedBody.width - width }
            ColumnLayout {
                id: advancedForm
                width: advancedBody.availableWidth
                spacing: 8
                FormField {
                    id: advancedCommonAddress
                    objectName: "le_104_common_address"
                    Layout.fillWidth: true
                    labelWidth: advancedDialog.fieldLabelWidth
                    label: qsTr("公共地址 (CA)")
                    text: String(controller.commonAddress)
                    validator: IntValidator { bottom: 0; top: 65535 }
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("须与装置侧 ASDU 公共地址一致；连接失败或无数据时优先核对。")
                    color: Theme.mutedText
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.Wrap
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Label {
                        Layout.preferredWidth: advancedCommonAddress.labelWidth
                        text: qsTr("公共地址长度")
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                    }
                    AppComboBox {
                        id: advancedCaSize
                        objectName: "cmb_104_advanced_ca_size"
                        Layout.fillWidth: true
                        model: ["2 字节（默认）", "1 字节"]
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("选择 1 字节时站地址为 1–254；255 为广播地址。")
                    color: Theme.mutedText
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.Wrap
                }
                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.divider }
                AppCheckBox {
                    id: advancedAutoReconnect
                    objectName: "chk_104_auto_reconnect"
                    text: qsTr("断线后自动重连")
                    checked: controller.autoReconnect
                }
                FormField {
                    id: advancedReconnectInterval
                    objectName: "le_104_reconnect_interval"
                    Layout.fillWidth: true
                    labelWidth: advancedDialog.fieldLabelWidth
                    label: qsTr("自动重连间隔（秒）")
                    text: String(Math.round(controller.reconnectIntervalMs / 1000))
                    enabled: advancedAutoReconnect.checked
                    validator: IntValidator { bottom: 1; top: 300 }
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("关闭后断线保持断开，需要手动重新连接；间隔可设 1–300 秒。")
                    color: Theme.mutedText
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.Wrap
                }
                Iec104ErrorLabel { message: advancedDialog.applyError }
            }
        }
        // 取消与确定都用 ActionRole：同角色按钮按声明顺序排列，
        // 得到稳定的“取消在左、确定在右”。按钮直接声明为 footer 按钮盒
        // 的子对象（自动入盒计数并布局），不经包装属性转发。
        footer: DialogButtonBox {
            padding: 12
            spacing: 8
            alignment: Qt.AlignRight
            background: Rectangle { color: "transparent" }
            AppButton {
                objectName: "btn_104_advanced_cancel"
                text: qsTr("取消")
                DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
                onClicked: advancedDialog.close()
            }
            AppButton {
                objectName: "btn_104_advanced_apply"
                primary: true
                text: qsTr("确定")
                DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
                onClicked: {
                    const message = controller.applyConnectionOptions(
                        Number(advancedCommonAddress.text), controller.localAddress,
                        advancedAutoReconnect.checked,
                        Number(advancedReconnectInterval.text) * 1000,
                        advancedCaSize.currentIndex === 1 ? 1 : 2)
                    if (message.length === 0)
                        advancedDialog.close()
                    else
                        advancedDialog.applyError = message
                }
            }
        }
        onOpened: {
            advancedBody.contentItem.contentY = 0
            applyError = ""
            advancedCommonAddress.text = String(controller.commonAddress)
            advancedCaSize.currentIndex = controller.commonAddressSize === 1 ? 1 : 0
            advancedAutoReconnect.checked = controller.autoReconnect
            advancedReconnectInterval.text =
                String(Math.round(controller.reconnectIntervalMs / 1000))
        }
    }

    Connections {
        target: controller
        function onConnectionStateChanged() {
            const justConnected = controller.connected && !root.wasConnected
            root.wasConnected = controller.connected
            if (justConnected && !communicationLog.expanded)
                communicationLog.collapsed = true
        }
        function onDataAutoScrollRequested(index) {
            autoScrollTimer.followRow(index)
        }
        function onDataCountChanged() {
            // 导入点表或数据变化可能改变页签可用状态：选中的页签被置灰时回退。
            root.ensureAvailableTab()
        }
        function onImportChanged() {
            if (!importDialog.startAfterImport || controller.importing
                    || controller.pointDefinitionCount === 0)
                return
            importDialog.startAfterImport = false
            importDialog.close()
            root.connectCurrent()
        }
        function onGeneralInterrogationCompleted(receivedCount) {
            // 总召是常用主动操作：结果必须就地可见，不只写在左侧状态行与日志里。
            dataPanel.showToast(
                qsTr("总召已结束 · 收到 %1 个应答点").arg(receivedCount), false)
        }
    }

    Iec104ConnectionModel {
        id: connectionModel
    }

    WorkspaceViewport {
        id: workspaceViewport
        objectName: "scv_104_client_workspace"
        anchors.fill: parent
        minimumContentWidth: 1220
        minimumContentHeight: 640
    }

    ColumnLayout {
        parent: workspaceViewport.contentItem
        anchors.fill: parent
        anchors.margins: 18
        spacing: 8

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
                objectName: "pnl_104_client_workspace"
                visible: !communicationLog.expanded
                // 隐藏时不能继续声明 fillHeight，否则 SplitView 仍把剩余空间留给它，
                // 全屏日志会被压回 260 的初始高度。
                SplitView.fillHeight: !communicationLog.expanded
                SplitView.maximumHeight: communicationLog.expanded
                                         ? 0 : Number.POSITIVE_INFINITY
                SplitView.minimumHeight: 320
                spacing: 10

                Iec104ConnectionSidebar {
                    Layout.preferredWidth: 270
                    Layout.fillHeight: true
                    connections: connectionModel
                    onConnectionActionRequested: root.triggerConnectionAction()
                    onPointTableRequested: (row, anchor) => {
                        if (commandDrawer.shown && !commandDrawer.closeDrawer(false))
                            return
                        if (!connectionModel.selectConnection(row))
                            return
                        if (anchor)
                            pointTableMenu.openAt(anchor)
                        else
                            importDialog.open()
                    }
                    onAdvancedRequested: advancedDialog.open()
                    onSelectionRequested: row => {
                        if (commandDrawer.shown && !commandDrawer.closeDrawer(false))
                            return
                        connectionModel.selectConnection(row)
                    }
                }

                Panel {
                    id: dataPanel
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    contentPadding: 0

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0

                        Iec104ExampleNotice { visible: controller.examplePointTable }

                        // 与服务端数据区一致：点数、连接状态药丸与页签放在同一行。
                        RowLayout {
                            Layout.fillWidth: true
                            Layout.margins: 12
                            Label {
                                // 数据页签只按当前页签显示已接收点数；
                                // 变位/SOE 页签记录的是事件条数，不是点数。
                                text: controller.typeFilter === "events"
                                    ? qsTr("变位/SOE（显示 %1 / 保留 %2 条）")
                                          .arg(controller.visibleEventHistoryCount).arg(controller.eventHistoryCount)
                                    : qsTr("已接收 %1 点").arg(controller.activeTabReceivedCount)
                                color: Theme.primaryText
                                font.pixelSize: Theme.fontSection
                                font.weight: Font.Bold
                            }
                            Item {
                                Layout.fillWidth: true
                            }
                            Iec104StatusPill {
                                label: qsTr("%1 · %2")
                                    .arg(controller.stateText).arg(controller.onlineTimeText)
                                fillColor: root.connected ? Theme.successSoft
                                    : controller.connecting ? Theme.orangeSoft : Theme.surfaceMuted
                                borderColor: root.connected ? Theme.successBorder
                                    : controller.connecting ? Theme.warningBorder : Theme.border
                                dotColor: root.connected ? Theme.success
                                    : controller.connecting ? Theme.orange : Theme.mutedText
                                labelColor: root.connected ? Theme.success
                                    : controller.connecting ? Theme.orange : Theme.secondaryText
                            }
                            Item {
                                Layout.fillWidth: true
                            }
                            SectionTabs {
                                id: dataTabs
                                objectName: "tab_104_data_type"
                                currentIndex: controller.typeFilter === "events"
                                    ? controller.pointKindKeys().length
                                    : Math.max(0, controller.pointKindKeys().indexOf(controller.typeFilter))
                                translationContext: "Iec104Page"
                                titles: [QT_TR_NOOP("遥信"), QT_TR_NOOP("遥测"),
                                         QT_TR_NOOP("遥控"), QT_TR_NOOP("遥调"),
                                         QT_TR_NOOP("遥脉"), QT_TR_NOOP("变位/SOE")]
                                // 点表中没有该类点时置灰；悬浮说明给出原因。
                                enabledFlags: controller.tabAvailability
                                tooltips: ["", qsTr("点表中没有遥测点"),
                                           qsTr("点表中没有遥控点"),
                                           qsTr("点表中没有遥调点"),
                                           qsTr("点表中没有遥脉点"),
                                           qsTr("点表中没有遥信点，且暂无变位/SOE 事件")]
                                onCurrentIndexChanged: {
                                    if (tableView)
                                        tableView.switchScrollTab(currentIndex)
                                    const values = controller.pointKindKeys()
                                    controller.typeFilter = currentIndex >= 0
                                        && currentIndex < values.length
                                        ? values[currentIndex] : "events"
                                    if (tableView)
                                        tableView.restoreScrollTab(currentIndex)
                                }
                            }
                        }

                        TableFilterHeader {
                            id: dataHeader
                            objectName: "header_104_client_data"
                            visible: controller.typeFilter !== "events"
                            Layout.fillWidth: true
                            Layout.preferredHeight: Theme.tableHeaderHeight + 31
                            labels: [qsTr("序号"), qsTr("点号"), qsTr("IOA（HEX）"), qsTr("类型"), qsTr("名称"), qsTr("值"), qsTr("质量"), qsTr("时间")]
                            defaultFractions: root.columnFractions
                            minimumColumnWidths: [44, 52, 88, 60, 100, 60, 72, 120]
                            filterEnabledColumns: [false, true, true, true, true, true, true, true]
                            headerObjectNamePrefix: "header_104_client_data_"
                            filterObjectNamePrefix: "le_104_data_column_filter_"
                            filterPlaceholder: qsTr("过滤")
                            filterAccessibleName: qsTr("按%1过滤")
                            loadColumnState: () => Iec104TableLayout.load("client-data-v2")
                            saveColumnState: state => Iec104TableLayout.save(
                                "client-data-v2", state)
                            onFilterTextEdited: (column, text) => {
                                autoScrollTimer.stop()
                                tableView.changingFilter = true
                                controller.setDataColumnFilter(column, text)
                                tableView.changingFilter = false
                            }
                        }

                        ListView {
                            id: tableView
                            objectName: "lsv_104_realtime_data"
                            visible: controller.typeFilter !== "events"
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            boundsBehavior: Flickable.StopAtBounds
                            model: controller.realTimeDataModel
                            property var scrollPositions: ({})
                            property var scrollController: null
                            property int activeScrollTab: -1
                            property int scrollRevision: 0
                            property bool scrollRestorePending: false
                            property bool changingFilter: false
                            Component.onCompleted: {
                                scrollController = root.controller
                                activeScrollTab = dataTabs.currentIndex
                            }

                            function resetScrollPositions() {
                                scrollPositions = ({})
                                scrollController = root.controller
                                activeScrollTab = -1
                                scrollRestorePending = false
                                ++scrollRevision
                            }

                            function switchScrollTab(index) {
                                if (scrollController !== root.controller)
                                    resetScrollPositions()
                                if (!scrollRestorePending && activeScrollTab >= 0
                                        && activeScrollTab < controller.pointKindKeys().length)
                                    scrollPositions[activeScrollTab] = Math.max(0, contentY - originY)
                                activeScrollTab = index
                                scrollRestorePending = true
                                ++scrollRevision
                                autoScrollTimer.stop()
                            }

                            function restoreScrollTab(index) {
                                const revision = scrollRevision
                                Qt.callLater(function() {
                                    if (revision !== tableView.scrollRevision)
                                        return
                                    if (index >= 0 && index < controller.pointKindKeys().length) {
                                        tableView.forceLayout()
                                        const offset = tableView.scrollPositions[index] || 0
                                        tableView.contentY = tableView.originY + Math.min(offset,
                                            Math.max(0, tableView.contentHeight - tableView.height))
                                    }
                                    tableView.scrollRestorePending = false
                                })
                            }
                            ScrollBar.vertical: AppScrollBar {
                                policy: ScrollBar.AsNeeded
                            }

                            function rowText(row) {
                                if (!row)
                                    return ""
                                const valueWithUnit = row.pointUnit.length > 0
                                    ? row.pointValue + " " + row.pointUnit
                                    : row.pointValue
                                const pointNoText = row.pointNo >= 0 ? String(row.pointNo) : "—"
                                return [String(row.index + 1), pointNoText, row.ioaText,
                                        row.typeName, row.pointName, valueWithUnit,
                                        row.qualityText, row.timestampText].join("\t")
                            }

                            // 复制单元格/整行与右键弹出位置由共享组件承担，
                            // 这里只追加本页专有的菜单项。
                            Iec104TableCopyMenu {
                                id: tableMenu
                                objectName: "menu_104_client_table"
                                target: tableView
                                header: dataHeader
                                rowTextProvider: row => tableView.rowText(row)
                                copyHandler: text => controller.copyToClipboard(text)

                                AppMenuItem {
                                    text: tableMenu.rightClickedItem
                                          && tableMenu.rightClickedItem.pointKind === "yt"
                                          ? qsTr("对此点遥调…") : qsTr("对此点遥控…")
                                    iconName: "terminal"
                                    enabled: tableMenu.rightClickedItem !== null
                                        && (tableMenu.rightClickedItem.pointKind === "yk"
                                            || tableMenu.rightClickedItem.pointKind === "yt")
                                    onTriggered: {
                                        const row = tableMenu.rightClickedItem
                                        if (!row) return
                                        if (!commandDrawer.openForPoint(
                                                row.ioa,
                                                row.pointKind === "yk" ? 3 : 4,
                                                row.pointName, row.pointUnit,
                                                row.pointValue, row.qualityText,
                                                row.valueOn, row.qualityGood))
                                            dataPanel.showToast(controller.errorText, true)
                                    }
                                }
                                AppMenuItem {
                                    text: qsTr("查看点详情")
                                    iconName: "report"
                                    enabled: tableMenu.rightClickedItem !== null
                                    onTriggered: {
                                        const row = tableMenu.rightClickedItem
                                        if (!row) return
                                        pointDetailDialog.fill(row)
                                        pointDetailDialog.open()
                                    }
                                }
                                MenuSeparator {}
                                AppMenuItem {
                                    text: qsTr("清空实时数据")
                                    iconName: "trash"
                                    enabled: controller.receivedDataCount > 0
                                    onTriggered: clearDataDialog.open()
                                }
                            }

                            delegate: Rectangle {
                                id: dataRow
                                required property int index
                                required property int pointNo
                                required property int ioa
                                required property string ioaText
                                required property string typeName
                                required property string pointKind
                                required property string pointName
                                required property string pointUnit
                                required property string pointValue
                                required property bool valueOn
                                required property string qualityText
                                required property bool qualityGood
                                required property int qualityRaw
                                required property string timestampText
                                required property string typeDetail
                                required property string qualityDetail
                                required property bool valueUncertain
                                readonly property var cells: [index + 1, pointNo >= 0 ? pointNo : "—", ioaText, typeName,
                                    pointName, pointValue + (pointUnit.length ? " " + pointUnit : ""), qualityText, timestampText]

                                // 行内容整体暴露给屏幕阅读器；不设 role，
                                // 避免 QML 侧角色枚举与平台语义不匹配。
                                Accessible.name: cells.map(cell => String(cell)).join("，")

                                width: tableView.width
                                height: Theme.tableRowHeight
                                color: commandDrawer.shown && commandDrawer.pointIoa === ioa
                                    && (pointKind === "yk" || pointKind === "yt")
                                    ? Theme.accentSoft : index % 2 === 0 ? Theme.surface : Theme.tableZebra
                                border.color: Theme.divider
                                Row {
                                    anchors.fill: parent
                                    Repeater {
                                        model: dataRow.cells
                                        Rectangle {
                                            required property int index
                                            required property var modelData
                                            width: dataHeader.columnWidth(index, tableView.width)
                                            height: Theme.tableRowHeight
                                            color: "transparent"
                                            Iec104ValueCell {
                                                anchors.fill: parent
                                                visible: index === 5
                                                valueText: dataRow.pointValue
                                                unitText: dataRow.pointUnit
                                                isStatus: dataRow.pointKind === "yx"
                                                    || dataRow.pointKind === "yk"
                                                closed: dataRow.valueOn
                                                uncertain: dataRow.valueUncertain
                                                qualityGood: dataRow.qualityGood
                                                hasValue: dataRow.timestampText.length > 0
                                            }
                                            Label {
                                                anchors.fill: parent
                                                anchors.leftMargin: 8
                                                visible: index !== 5
                                                text: modelData
                                                color: index === 6 && dataRow.timestampText.length > 0
                                                    && !dataRow.qualityGood
                                                    ? Theme.warningText : Theme.secondaryText
                                                verticalAlignment: Text.AlignVCenter
                                                elide: Text.ElideRight
                                                font.pixelSize: Theme.fontSmall
                                            }
                                        }
                                    }
                                }
                                // 协议详情只在“类型”(第 3 列) 与“质量”(第 6 列) 悬浮出现。
                                // 每行只建一个处理器与一份弹窗：8 列各建一份会让可见行开销翻八倍。
                                HoverHandler { id: rowHover }
                                ToolTip {
                                    id: detailTip
                                    readonly property int hoveredColumn: rowHover.hovered && dataRow.visible
                                        ? dataHeader.columnAt(rowHover.point.position.x, tableView.width)
                                        : -1
                                    readonly property string detail: {
                                        if (!controller.dataToolTips)
                                            return ""
                                        if (hoveredColumn === 3)
                                            return dataRow.typeDetail
                                        if (hoveredColumn === 6)
                                            return dataRow.qualityDetail
                                        return ""
                                    }
                                    visible: detail.length > 0
                                    delay: 400
                                    text: detail

                                    // 用行内坐标命中列，用窗口坐标贴近鼠标，避免受点表滚动偏移影响。
                                    parent: Overlay.overlay
                                    readonly property point pointerPos: rowHover.point.scenePosition
                                    margins: 8
                                    x: parent && pointerPos.x + 12 + width > parent.width - margins
                                        ? Math.max(margins, pointerPos.x - width - 12) : pointerPos.x + 12
                                    y: parent && pointerPos.y + 16 + height > parent.height - margins
                                        ? Math.max(margins, pointerPos.y - height - 12) : pointerPos.y + 16
                                    horizontalPadding: 12
                                    verticalPadding: 10
                                    implicitWidth: Math.min(380, implicitContentWidth + leftPadding + rightPadding)
                                    readonly property int lineBreak: text.indexOf("\n")
                                    contentItem: ColumnLayout {
                                        spacing: 5
                                        Label {
                                            Layout.fillWidth: true
                                            text: detailTip.lineBreak < 0 ? detailTip.text
                                                : detailTip.text.slice(0, detailTip.lineBreak)
                                            textFormat: Text.PlainText
                                            wrapMode: Text.Wrap
                                            font.pixelSize: Theme.fontBody
                                            font.weight: Font.DemiBold
                                            color: detailTip.hoveredColumn === 3 ? Theme.accentDark
                                                : !dataRow.timestampText.length ? Theme.primaryText
                                                : dataRow.qualityGood ? Theme.successText : Theme.warningText
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            visible: text.length > 0
                                            text: detailTip.lineBreak < 0 ? ""
                                                : detailTip.text.slice(detailTip.lineBreak + 1)
                                            textFormat: Text.PlainText
                                            wrapMode: Text.Wrap
                                            font.pixelSize: Theme.fontBody
                                            lineHeight: 1.3
                                            color: Theme.bodyText
                                        }
                                    }
                                    background: Rectangle {
                                        radius: Theme.radiusSmall
                                        color: Theme.surface
                                        border.color: Theme.chipBorder
                                    }
                                }
                                TapHandler {
                                    acceptedButtons: Qt.LeftButton
                                    onDoubleTapped: {
                                        const commandType = pointKind === "yk" ? 3 : pointKind === "yt" ? 4 : 0
                                        if (commandType === 0)
                                            return
                                        // 命令在途/已预置时打开会被拒绝；错误必须就近呈现，
                                        // 不能只落在左侧连接面板里让用户以为“点了没反应”。
                                        if (!commandDrawer.openForPoint(ioa, commandType, pointName,
                                                                        pointUnit, pointValue,
                                                                        qualityText, valueOn, qualityGood))
                                            dataPanel.showToast(controller.errorText, true)
                                    }
                                }
                            }

                            Label {
                                anchors.centerIn: parent
                                visible: controller.visibleDataCount === 0
                                text: controller.totalDataCount === 0
                                    ? qsTr("点击\"连接\"后自动总召接收数据")
                                    : qsTr("没有符合筛选条件的数据")
                                color: Theme.mutedText
                                font.pixelSize: Theme.fontBody
                            }
                        }

                        Iec104EventHistory {
                            objectName: "pnl_104_event_history"
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            visible: controller.typeFilter === "events"
                            controller: root.controller
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.margins: 10
                            visible: controller.typeFilter !== "events"
                            AppSwitch {
                                text: qsTr("自动滚动")
                                font.pixelSize: Theme.fontSmall
                                palette.windowText: Theme.secondaryText
                                checked: root.autoScroll
                                onToggled: {
                                    root.autoScroll = checked
                                    if (!checked) autoScrollTimer.stop()
                                }
                                ToolTip.visible: hovered
                                ToolTip.delay: 400
                                ToolTip.text: qsTr("开启后，自动滚动到当前列表中最近更新的点。总召应答不会触发滚动。")
                            }
                            Item { Layout.preferredWidth: 6 }
                            // 协议详情浮层：长时间盯表时会成为噪音，允许就地关闭；
                            // 关闭只影响提示，点详情弹窗仍能看到完整信息。
                            AppCheckBox {
                                id: dataToolTipsField
                                objectName: "chk_104_data_tooltips"
                                text: qsTr("悬浮详情")
                                checked: controller.dataToolTips
                                onToggled: controller.setDataToolTips(checked)
                                ToolTip.visible: hovered
                                ToolTip.delay: 400
                                ToolTip.text: qsTr("鼠标停在“类型”或“质量”列时显示 TypeID、传送原因、质量位明细。关闭后点详情弹窗仍可查看。")
                            }
                            Item {
                                Layout.fillWidth: true
                            }
                            Label {
                                text: qsTr("接收：%1    发送：%2    速率：%3")
                                    .arg(controller.receiveCount)
                                    .arg(controller.sendCount)
                                    .arg(controller.dataRateText)
                                color: Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                            }
                        }
                    }

                    Iec104ClientCommandDrawer {
                        id: commandDrawer
                        anchors.top: parent.top
                        anchors.bottom: parent.bottom
                        controller: root.controller
                        onDismissed: (showResult, correlationId) => {
                            if (!showResult)
                                return
                            dataPanel.showToast(qsTr("命令已被设备接收 · 查看通信日志"), false)
                        }
                    }

                    // 轻提示：命令结果、导入摘要与“打开操作面板被拒绝”共用一条通道，按类型着色。
                    // 导入摘要有 2–3 行（点数、跳过行、基址判定），因此提示支持换行与自定义停留时长。
                    property string toastText: ""
                    property bool toastIsError: false
                    function showToast(text, isError, durationMs) {
                        toastText = text
                        toastIsError = isError
                        commandToastTimer.interval = durationMs > 0 ? durationMs : 4000
                        commandToast.visible = true
                        commandToastTimer.restart()
                    }
                    Rectangle {
                        id: commandToast
                        objectName: "toast_104_command_result"
                        readonly property int maximumWidth: 400
                        visible: false
                        anchors.top: parent.top
                        anchors.right: parent.right
                        anchors.topMargin: 52
                        anchors.rightMargin: 16
                        z: 30
                        width: Math.min(maximumWidth, commandToastRow.implicitWidth + 24)
                        implicitHeight: Math.max(38, commandToastRow.implicitHeight + 14)
                        radius: Theme.radiusSmall
                        color: dataPanel.toastIsError ? Theme.dangerSoft : Theme.successSoft
                        border.color: dataPanel.toastIsError ? Theme.dangerBorder : Theme.successBorder
                        RowLayout {
                            id: commandToastRow
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            spacing: 7
                            ModernIcon {
                                Layout.alignment: Qt.AlignTop
                                name: dataPanel.toastIsError ? "close" : "check"
                                iconSize: Theme.iconControl
                                iconColor: dataPanel.toastIsError ? Theme.danger : Theme.success
                            }
                            Label {
                                Layout.fillWidth: true
                                text: dataPanel.toastText
                                color: dataPanel.toastIsError ? Theme.danger : Theme.success
                                font.pixelSize: Theme.fontSmall
                                font.weight: Font.DemiBold
                                wrapMode: Text.WordWrap
                            }
                        }
                    }
                    Timer {
                        id: commandToastTimer
                        interval: 4000
                        onTriggered: commandToast.visible = false
                    }
                }
            }

            CommunicationLogPanel {
                id: communicationLog
                objectName: "pnl_104_client_log"
                expansionEnabled: true
                triageEnabled: true
                triageOpen: triagePopup.visible
                SplitView.fillHeight: expanded
                expandedHeight: 260
                expandedMinimumHeight: 210
                logController: controller.logController
                connectionSummary: controller.connectionSummary
                connectionSummaryDetail: controller.connectionSummaryDetail
                emptyFrameHint: controller.emptyFrameHint
                detailsExpanded: false
                active: root.visible
                onTriageRequested: root.toggleTriage()
            }
        }
    }

    // 问题排查窗口：独立顶层窗口，可拖到主窗口之外，点表与日志继续可用。
    Iec104TriagePopup {
        id: triagePopup
        ownerWindow: root.Window.window
        controller: root.controller
    }

    // 从问题排查定位到报文时，让用户能直接看到定位结果。
    Connections {
        target: communicationLog.logController
        enabled: communicationLog.active && communicationLog.collapsed
        function onViewRequested() {
            communicationLog.collapsed = false
        }
    }

    // 全屏会盖住工作区，两者只能留一个。
    Connections {
        target: communicationLog
        function onExpandedChanged() {
            if (communicationLog.expanded)
                triagePopup.visible = false
        }
    }

    Timer {
        id: autoScrollTimer
        interval: 40
        repeat: false
        // 等待期间筛选结果可能增删行，持久索引会跟随目标行或在其消失时失效。
        property var pendingIndex
        function followRow(index) {
            if (!root.autoScroll || !tableView.visible || tableView.changingFilter
                    || tableView.scrollRestorePending)
                return
            pendingIndex = index
            if (!running) start()
        }
        onTriggered: {
            if (root.autoScroll && tableView.visible && pendingIndex.valid)
                tableView.positionViewAtIndex(pendingIndex.row, ListView.Contain)
        }
    }
}
