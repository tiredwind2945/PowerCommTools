import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services
import PowerComm.IEC104

Item {
    id: root
    readonly property alias instances: instanceModel
    readonly property Iec104ServerController controller: instanceModel.activeController
    property bool connectionPanelCollapsed: false
    property bool connectionPanelUserExpanded: false
    readonly property var columnFractions: [0.06, 0.06, 0.08, 0.10, 0.09, 0.20, 0.15, 0.11, 0.15]

    // 排查窗口与全屏日志互斥：全屏会把工作区收敛成日志，窗口也就没有对照对象了。
    function toggleTriage() {
        if (triagePopup.visible) {
            triagePopup.visible = false
            return
        }
        communicationLog.expanded = false
        triagePopup.showWindow()
    }

    // 页面切走时收起独立窗口，避免排查窗口停在其它页面上方。
    onVisibleChanged: if (!visible) triagePopup.visible = false

    function startCurrentInstance() {
        if (instanceModel.count === 1)
            controller.start(portField.text, maximumField.text)
        else
            controller.start(String(controller.listenPort), String(controller.maximumClients))
    }

    function triggerListeningAction() {
        if (controller.running)
            stopDialog.open()
        else if (controller.pointCount === 0)
            quickPointTableDialog.openForStart(true)
        else
            startCurrentInstance()
    }

    Iec104ServerInstanceModel { id: instanceModel }

    onControllerChanged: {
        if (!pointView || !controller) return
        // 同一会话号可出现在不同监听器上。切换时撤销旧页面尚未确认的操作。
        triagePopup.visible = false
        importDialog.startAfterImport = false
        importDialog.importInitiated = false
        importDialog.sourceFile = ""
        importDialog.close()
        quickPointTableDialog.generationPending = false
        quickPointTableDialog.close()
        advancedDialog.close()
        stopDialog.close()
        disconnectDialog.close()
        assignDialog.close()
        simulationDialog.close()
        pointMenu.menu.close()
        targetField.popup.close()
        serverDetails.contentItem.contentY = 0
        connectionPanelCollapsed = false
        connectionPanelUserExpanded = false
        pointView.scrollRevision++
        pointView.scrollRestorePending = false
        pointView.activeScrollTab = -1
        pointView.scrollPositions = ({})
        dataTabs.currentIndex = Math.max(0, controller.pointFilterType - 1)
        pointView.activeScrollTab = dataTabs.currentIndex
        for (let column = 0; column < pointHeader.filterFields.length; ++column) {
            const field = pointHeader.filterFields[column]
            if (field) field.text = controller.pointColumnFilter(column)
        }
    }
    Connections {
        target: controller
        function onSessionsChanged() {
            if (instanceModel.count === 1 && controller.running && controller.activeClientCount > 0
                    && !root.connectionPanelUserExpanded)
                root.connectionPanelCollapsed = true
        }
        function onStateChanged() {
            if (!controller.running && !controller.busy) {
                root.connectionPanelCollapsed = false
                root.connectionPanelUserExpanded = false
            }
        }
    }
    Iec104PointTableMenu {
        id: pointTableMenu
        targetController: controller
        serverSide: true
        canReplace: !controller.running && !controller.busy && !controller.importing
            && !controller.sending && !controller.simulationActive
        onImportRequested: importDialog.open()
        onGenerateRequested: quickPointTableDialog.openForStart(false)
    }
    Iec104PointImportDialog {
        id: importDialog
        targetController: controller
        serverSide: true
        onClosed: {
            if (!controller.importing)
                startAfterImport = false
        }
    }
    Iec104QuickPointTableDialog {
        id: quickPointTableDialog
        targetController: controller
        serverSide: true
        onImportRequested: {
            importDialog.startAfterImport = startAfterGeneration
            importDialog.open()
        }
        onGenerated: if (startAfterGeneration) root.startCurrentInstance()
    }
    // 点表赋值入口：双击行或右键“赋值…”打开，模拟装置改变点值。
    Iec104ServerAssignDialog {
        id: assignDialog
        targetController: controller
    }
    Iec104ServerSimulationDialog {
        id: simulationDialog
        targetController: controller
    }
    Connections {
        target: controller
        function onImportChanged() {
            if (!importDialog.startAfterImport || controller.importing)
                return
            importDialog.startAfterImport = false
            if (controller.pointCount === 0)
                return
            importDialog.close()
            root.startCurrentInstance()
        }
    }
    // 高级配置仅在当前应用会话生效。校验失败时保留弹窗并就地提示。
    AppDialog {
        id: advancedDialog
        objectName: "dlg_104srv_advanced"
        implicitWidth: 480
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(implicitWidth, parent ? Math.max(0, parent.width - 32) : implicitWidth)
        height: Math.min(implicitHeight, parent ? Math.max(0, parent.height - 24) : implicitHeight)
        modal: true
        title: qsTr("高级配置")
        property string applyError: ""
        function revealError() {
            const view = advancedBody.contentItem
            view.contentY = Math.max(0, advancedForm.implicitHeight - view.height)
        }
        onApplyErrorChanged: if (applyError.length > 0) Qt.callLater(revealError)
        contentItem: ScrollView {
            id: advancedBody
            objectName: "scv_104srv_advanced_form"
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
                    id: advancedListenAddress
                    objectName: "le_104srv_advanced_address"
                    Layout.fillWidth: true
                    label: qsTr("监听 IP")
                    text: controller.listenAddress
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("仅 IPv4；0.0.0.0 监听全部网卡。仅当前会话生效，不写入配置。")
                    color: Theme.mutedText
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.Wrap
                }
                FormField {
                    id: advancedCa
                    objectName: "le_104srv_advanced_ca"
                    Layout.fillWidth: true
                    label: qsTr("公共地址 (CA)")
                    text: String(controller.commonAddress)
                    validator: IntValidator { bottom: 0; top: 65535 }
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("须与主站侧 ASDU 公共地址一致；不匹配时总召与命令会被拒绝。仅当前会话生效。")
                    color: Theme.mutedText
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.Wrap
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Label {
                        Layout.preferredWidth: advancedCa.labelWidth
                        text: qsTr("公共地址长度")
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                    }
                    AppComboBox {
                        id: advancedCaSize
                        objectName: "cmb_104srv_advanced_ca_size"
                        Layout.fillWidth: true
                        model: ["2 字节（默认）", "1 字节"]
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("选择 1 字节时站地址为 0–254；255 为广播地址。")
                    color: Theme.mutedText
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.Wrap
                }
                AppCheckBox {
                    id: advancedSoe
                    objectName: "chk_104srv_advanced_soe"
                    text: qsTr("启用 SOE")
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("遥信自发上送携带本机时标（CP56Time2a）。仅当前应用会话生效。")
                    color: Theme.mutedText
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.Wrap
                }
                Iec104ErrorLabel { message: advancedDialog.applyError }
            }
        }
        // 取消与确定都用 ActionRole：同角色按钮按声明顺序排列，
        // 得到稳定的“取消在左、确定在右”。按钮直接声明为 footer 按钮盒的子对象。
        footer: DialogButtonBox {
            padding: 12
            spacing: 8
            alignment: Qt.AlignRight
            background: Rectangle { color: "transparent" }
            AppButton {
                objectName: "btn_104srv_advanced_cancel"
                text: qsTr("取消")
                DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
                onClicked: advancedDialog.close()
            }
            AppButton {
                objectName: "btn_104srv_advanced_apply"
                primary: true
                text: qsTr("确定")
                DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
                onClicked: {
                    const message = controller.applyAdvancedSettings(
                        advancedListenAddress.text, Number(advancedCa.text),
                        advancedCaSize.currentIndex === 1 ? 1 : 2, advancedSoe.checked)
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
            advancedListenAddress.text = controller.listenAddress
            advancedCa.text = String(controller.commonAddress)
            advancedCaSize.currentIndex = controller.commonAddressSize === 1 ? 1 : 0
            advancedSoe.checked = controller.soeEnabled
        }
    }
    AppDialog {
        id: stopDialog
        objectName: "dlg_104srv_stop"
        implicitWidth: 440
        parent: Overlay.overlay
        anchors.centerIn: parent
        title: qsTr("停止监听？")
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        contentItem: Label {
            text: qsTr("将断开 %1 个客户端，保留当前点表。").arg(controller.clientCount)
            wrapMode: Text.WordWrap
        }
        onAccepted: controller.stop()
    }
    AppDialog {
        id: disconnectDialog
        implicitWidth: 440
        property string sessionKey: ""
        property string endpoint: ""
        parent: Overlay.overlay
        anchors.centerIn: parent
        title: qsTr("断开客户端？")
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        contentItem: Label {
            text: qsTr("断开 %1，服务继续监听。").arg(disconnectDialog.endpoint)
            wrapMode: Text.WordWrap
        }
        onAccepted: controller.disconnectClient(sessionKey)
    }

    WorkspaceViewport {
        id: workspaceViewport
        objectName: "scv_104srv_workspace"
        anchors.fill: parent
        minimumContentWidth: 1120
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

            ColumnLayout {
                objectName: "pnl_104srv_workspace"
                visible: !communicationLog.expanded
                // 隐藏时不能继续声明 fillHeight，否则剩余空间仍归它，全屏日志会被压回初始高度。
                SplitView.fillHeight: !communicationLog.expanded
                SplitView.maximumHeight: communicationLog.expanded
                                         ? 0 : Number.POSITIVE_INFINITY
                SplitView.minimumHeight: 320
                spacing: 8
                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 10
                    Panel {
                        objectName: "pnl_104srv_connection"
                        Layout.preferredWidth: root.connectionPanelCollapsed ? 168 : 286
                        Layout.fillHeight: true
                        contentPadding: 12
                        ColumnLayout {
                            id: listenerControls
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            visible: !root.connectionPanelCollapsed
                            spacing: 6
                            Iec104ServerInstanceList {
                                instances: instanceModel
                                maximumListHeight: Math.max(96, Math.min(260, listenerControls.parent.height * 0.48))
                                onPointTableRequested: anchor => {
                                    if (anchor)
                                        pointTableMenu.openAt(anchor)
                                    else
                                        importDialog.open()
                                }
                                onAdvancedRequested: advancedDialog.open()
                                onCollapseRequested: root.connectionPanelCollapsed = true
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                AppButton {
                                    objectName: "btn_104srv_listen"
                                    Layout.fillWidth: true
                                    primary: !controller.running
                                    text: controller.busy ? controller.stateText : controller.running ? qsTr("停止监听") : qsTr("启动监听")
                                    enabled: !controller.busy && !controller.importing
                                    onClicked: root.triggerListeningAction()
                                }
                                AppButton {
                                    objectName: "btn_104srv_advanced"
                                    iconName: "settings"
                                    modernIcons: true
                                    windowControlStyle: true
                                    windowControlIconSize: 18
                                    implicitWidth: 32
                                    implicitHeight: 28
                                    enabled: !controller.running && !controller.busy
                                    Accessible.name: qsTr("高级配置")
                                    ToolTip.visible: hovered
                                    ToolTip.delay: 400
                                    ToolTip.text: qsTr("高级配置")
                                    onClicked: advancedDialog.open()
                                }
                            }
                            Label {
                                objectName: "lbl_104srv_effective"
                                Layout.fillWidth: true
                                text: (controller.running ? qsTr("监听 %1:%2 · CA %3")
                                                          : qsTr("配置端点 %1:%2 · CA %3"))
                                    .arg(controller.listenAddress)
                                    .arg(controller.listenPort)
                                    .arg(controller.commonAddress)
                                color: Theme.mutedText
                                font.pixelSize: Theme.fontSmall
                                horizontalAlignment: Text.AlignHCenter
                                elide: Text.ElideRight
                            }
                        }
                        ScrollView {
                            id: serverDetails
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: listenerControls.bottom
                            anchors.topMargin: 6
                            anchors.bottom: parent.bottom
                            visible: !root.connectionPanelCollapsed
                            contentWidth: availableWidth
                            clip: true
                            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                            ColumnLayout {
                                width: serverDetails.availableWidth
                                spacing: 7
                                Iec104ErrorLabel { message: controller.errorText }
                                // 单站保留直接修改参数的入口。多站通过卡片统一编辑，避免重复显示。
                                FormField {
                                    id: portField
                                    visible: instanceModel.count === 1
                                    objectName: "le_104srv_port"
                                    Layout.fillWidth: true
                                    label: qsTr("端口")
                                    text: String(controller.listenPort)
                                    enabled: !controller.running && !controller.busy
                                }
                                FormField {
                                    id: maximumField
                                    visible: instanceModel.count === 1
                                    objectName: "le_104srv_maximum"
                                    Layout.fillWidth: true
                                    label: qsTr("最大客户端")
                                    text: String(controller.maximumClients)
                                    enabled: portField.enabled
                                }
                                // 点表：与客户端同款字段，现场可直接确认服务端当前用的是哪张表。
                                // 导入要求先停止监听，因此监听中禁用入口并在浮层说明原因。
                                FormField {
                                    objectName: "lbl_104srv_point_table"
                                    visible: instanceModel.count === 1
                                    Layout.fillWidth: true
                                    label: qsTr("点表")
                                    display: true
                                    readOnly: true
                                    text: controller.importing ? qsTr("正在导入…")
                                                               : controller.pointTableName
                                    placeholderText: qsTr("未导入")
                                    onDoubleClicked: {
                                        if (pointTableAction.enabled && !controller.importing)
                                            importDialog.open()
                                    }
                                    readonly property string detailText: {
                                        const base = controller.importMessage.length > 0
                                            ? controller.importMessage
                                            : controller.pointTableName.length > 0
                                                ? controller.pointTableName
                                                : qsTr("未选择点表文件")
                                        return base + "\n"
                                            + (pointTableAction.enabled
                                               ? qsTr("双击字段或点右侧图标更换点表")
                                               : qsTr("停止监听后可更换点表"))
                                    }
                                    toolTipText: detailText

                                    AppToolButton {
                                        id: pointTableAction
                                        objectName: "btn_104srv_import_point_table"
                                        Layout.preferredWidth: 26
                                        Layout.preferredHeight: 26
                                        visible: !controller.importing
                                        padding: 0
                                        // 监听中与参数编辑同一条红线：先停止监听再换表。
                                        enabled: pointTableMenu.canReplace
                                        Accessible.name: controller.pointTableName.length > 0
                                                         ? qsTr("更换点表") : qsTr("选择点表")
                                        onClicked: pointTableMenu.openAt(pointTableAction)
                                        contentItem: Item {
                                            ModernIcon {
                                                anchors.centerIn: parent
                                                name: controller.pointTableName.length > 0
                                                      ? "swap" : "folder-plus"
                                                iconSize: 18
                                                iconColor: pointTableAction.enabled
                                                           ? (pointTableAction.hovered
                                                              ? Theme.accent : Theme.secondaryText)
                                                           : Theme.mutedText
                                            }
                                        }
                                    }
                                    Item {
                                        Layout.preferredWidth: 26
                                        Layout.preferredHeight: 26
                                        visible: controller.importing
                                        BusyIndicator {
                                            anchors.centerIn: parent
                                            width: 16
                                            height: 16
                                            running: parent.visible
                                            palette.dark: Theme.accent
                                            palette.mid: Theme.divider
                                        }
                                    }
                                }
                                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.divider }
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 4
                                    Label {
                                        text: qsTr("响应设置")
                                        font.pixelSize: Theme.fontBody
                                        font.bold: true
                                        color: Theme.primaryText
                                    }
                                    Item { Layout.fillWidth: true }
                                    AppToolButton {
                                        id: responseSettingsToggle
                                        implicitWidth: 28
                                        implicitHeight: 28
                                        checkable: true
                                        checked: false
                                        Accessible.name: checked ? qsTr("收起响应设置") : qsTr("展开响应设置")
                                        ToolTip.visible: hovered
                                        ToolTip.delay: 400
                                        ToolTip.text: Accessible.name
                                        contentItem: Item {
                                            ModernIcon {
                                                anchors.centerIn: parent
                                                name: "chevron"
                                                iconSize: 18
                                                iconColor: Theme.secondaryText
                                                rotation: responseSettingsToggle.checked ? 90 : 0
                                            }
                                        }
                                    }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    visible: responseSettingsToggle.checked
                                    spacing: 7
                                    AppCheckBox {
                                        text: qsTr("自动响应总召")
                                        checked: controller.automaticInterrogation
                                        onToggled: controller.automaticInterrogation = checked
                                    }
                                    AppCheckBox {
                                        text: qsTr("应答时钟同步")
                                        checked: controller.clockSyncResponse
                                        onToggled: controller.clockSyncResponse = checked
                                    }
                                }
                                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.divider }
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 4
                                    Label {
                                        text: qsTr("数据模拟")
                                        font.pixelSize: Theme.fontBody
                                        font.bold: true
                                        color: Theme.primaryText
                                    }
                                    Item { Layout.fillWidth: true }
                                    AppButton {
                                        objectName: "btn_104srv_simulation_settings"
                                        iconName: "settings"
                                        modernIcons: true
                                        windowControlStyle: true
                                        windowControlIconSize: 18
                                        implicitWidth: 28
                                        implicitHeight: 28
                                        enabled: !controller.simulationActive
                                        Accessible.name: qsTr("模拟参数")
                                        ToolTip.visible: hovered
                                        ToolTip.delay: 400
                                        ToolTip.text: qsTr("设置并保存数据模拟参数")
                                        onClicked: simulationDialog.open()
                                    }
                                    AppToolButton {
                                        id: simulationSectionToggle
                                        implicitWidth: 28
                                        implicitHeight: 28
                                        checkable: true
                                        checked: false
                                        Accessible.name: checked ? qsTr("收起数据模拟") : qsTr("展开数据模拟")
                                        ToolTip.visible: hovered
                                        ToolTip.delay: 400
                                        ToolTip.text: Accessible.name
                                        contentItem: Item {
                                            ModernIcon {
                                                anchors.centerIn: parent
                                                name: "chevron"
                                                iconSize: 18
                                                iconColor: Theme.secondaryText
                                                rotation: simulationSectionToggle.checked ? 90 : 0
                                            }
                                        }
                                    }
                                }
                                AppSwitch {
                                    Layout.fillWidth: true
                                    visible: simulationSectionToggle.checked
                                    objectName: "swt_104srv_simulation"
                                    text: controller.simulationState === 3
                                        ? qsTr("正在停止…") : qsTr("启用模拟")
                                    Accessible.name: qsTr("数据模拟")
                                    checked: controller.simulationActive
                                        && controller.simulationState !== 3
                                    enabled: controller.simulationState !== 3
                                        && (controller.simulationActive
                                            || (controller.running && !controller.busy
                                                && !controller.importing && !controller.sending
                                                && (controller.tabAvailability[0]
                                                    || controller.tabAvailability[1])))
                                    onClicked: {
                                        if (controller.simulationActive)
                                            controller.stopSimulation()
                                        else
                                            controller.startSimulation(controller.simulationOptions)
                                        // 启动失败或停止仍在收尾时，开关始终显示控制器的实际状态。
                                        checked = Qt.binding(function() {
                                            return controller.simulationActive
                                                && controller.simulationState !== 3
                                        })
                                    }
                                    HoverHandler { id: simulationSwitchHover }
                                    ToolTip.visible: simulationSwitchHover.hovered
                                    ToolTip.delay: 400
                                    ToolTip.text: controller.simulationActive
                                        ? qsTr("关闭后停止新增模拟数据，保留当前点值和监听；已提交的报文可能继续送达。")
                                        : qsTr("使用已保存参数模拟全部遥信、遥测；请先导入点表并启动监听，齿轮入口可提前设置参数。")
                                }
                                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.divider }
                                RowLayout {
                                    Label { text: qsTr("客户端会话"); font.pixelSize: Theme.fontBody; font.bold: true; color: Theme.primaryText }
                                    Item { Layout.fillWidth: true }
                                    Label { text: controller.clientCount + " / " + controller.maximumClients; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                                }
                                Repeater {
                                    model: controller.sessionModel
                                    delegate: Rectangle {
                                        required property string sessionKey
                                        required property string endpoint
                                        required property bool sessionActive
                                        Layout.fillWidth: true
                                        implicitHeight: 64
                                        color: Theme.surfaceMuted
                                        radius: 6
                                        border.color: Theme.divider
                                        ColumnLayout {
                                            anchors.fill: parent
                                            anchors.margins: 8
                                            RowLayout {
                                                Label { Layout.fillWidth: true; text: endpoint; elide: Text.ElideRight; color: Theme.primaryText; font.pixelSize: Theme.fontSmall }
                                                AppButton {
                                                    text: qsTr("断开")
                                                    compact: true
                                                    enabled: controller.running
                                                    onClicked: {
                                                        disconnectDialog.sessionKey = sessionKey
                                                        disconnectDialog.endpoint = endpoint
                                                        disconnectDialog.open()
                                                    }
                                                }
                                            }
                                            Label {
                                                text: sessionActive ? qsTr("传输中 · STARTDT") : qsTr("已连接 · 等待 STARTDT")
                                                color: sessionActive ? Theme.success : Theme.orange
                                                font.pixelSize: Theme.fontSmall
                                            }
                                        }
                                    }
                                }
                                Label {
                                    Layout.fillWidth: true
                                    visible: controller.clientCount === 0
                                    text: controller.running ? qsTr("等待主站连接…") : qsTr("启动监听后，在此显示接入的主站。")
                                    color: Theme.secondaryText
                                    wrapMode: Text.Wrap
                                    font.pixelSize: Theme.fontSmall
                                }
                                Item { Layout.fillHeight: true }
                            }
                        }
                        ColumnLayout {
                            anchors.fill: parent
                            visible: root.connectionPanelCollapsed
                            spacing: 8
                            RowLayout {
                                Layout.fillWidth: true
                                Label {
                                    text: qsTr("监听")
                                    color: Theme.primaryText
                                    font.pixelSize: Theme.fontBody
                                    font.weight: Font.Bold
                                }
                                Item { Layout.fillWidth: true }
                                Iec104SidebarToggle {
                                    objectName: "btn_104srv_connection_expand"
                                    collapsed: true
                                    description: qsTr("展开监听侧栏")
                                    onClicked: {
                                        root.connectionPanelUserExpanded = true
                                        root.connectionPanelCollapsed = false
                                    }
                                }
                            }
                            Iec104StatusPill {
                                Layout.alignment: Qt.AlignHCenter
                                label: controller.stateText
                                fillColor: controller.running ? Theme.successSoft
                                    : controller.busy ? Theme.orangeSoft : Theme.surfaceMuted
                                borderColor: controller.running ? Theme.successBorder
                                    : controller.busy ? Theme.warningBorder : Theme.border
                                dotColor: controller.running ? Theme.success
                                    : controller.busy ? Theme.orange : Theme.mutedText
                                labelColor: controller.running ? Theme.success
                                    : controller.busy ? Theme.orange : Theme.secondaryText
                            }
                            Label {
                                objectName: "lbl_104srv_compact_effective"
                                Layout.fillWidth: true
                                text: controller.listenAddress + ":" + controller.listenPort
                                    + " · CA " + controller.commonAddress
                                color: Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                                horizontalAlignment: Text.AlignHCenter
                                elide: Text.ElideRight
                                HoverHandler { id: compactAddressHover }
                                ToolTip.visible: compactAddressHover.hovered
                                ToolTip.text: text
                            }
                            AppButton {
                                objectName: "btn_104srv_connection_compact_action"
                                Layout.fillWidth: true
                                primary: !controller.running
                                text: controller.busy ? controller.stateText
                                      : controller.running ? qsTr("停止监听") : qsTr("启动监听")
                                enabled: !controller.busy && !controller.importing
                                onClicked: root.triggerListeningAction()
                            }
                            Iec104ErrorLabel { message: controller.errorText }
                            Label {
                                Layout.fillWidth: true
                                text: qsTr("%1 / %2 个连接")
                                    .arg(controller.clientCount).arg(controller.maximumClients)
                                color: Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                                horizontalAlignment: Text.AlignHCenter
                            }
                            AppButton {
                                Layout.fillWidth: true
                                visible: controller.clientCount > 0
                                text: qsTr("查看会话")
                                subtle: true
                                onClicked: {
                                    root.connectionPanelUserExpanded = true
                                    root.connectionPanelCollapsed = false
                                }
                            }
                            Label {
                                Layout.fillWidth: true
                                visible: controller.running && controller.clientCount === 0
                                text: qsTr("等待主站连接…")
                                color: Theme.mutedText
                                font.pixelSize: Theme.fontSmall
                                wrapMode: Text.Wrap
                            }
                            Item { Layout.fillHeight: true }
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
                            RowLayout {
                                Layout.fillWidth: true
                                Layout.margins: 12
                                Label {
                                    text: instanceModel.count > 1
                                        ? qsTr("端口 %1 · 数据点 %2").arg(controller.listenPort).arg(controller.pointCount)
                                        : qsTr("数据点 %1").arg(controller.pointCount)
                                    color: Theme.primaryText
                                    font.pixelSize: Theme.fontSection
                                    font.weight: Font.DemiBold
                                }
                                Item { Layout.fillWidth: true }
                                Iec104StatusPill {
                                    label: qsTr("%1 · %2 个连接")
                                        .arg(controller.stateText).arg(controller.clientCount)
                                    fillColor: controller.running ? Theme.successSoft
                                        : controller.busy ? Theme.orangeSoft : Theme.surfaceMuted
                                    borderColor: controller.running ? Theme.successBorder
                                        : controller.busy ? Theme.warningBorder : Theme.border
                                    dotColor: controller.running ? Theme.success
                                        : controller.busy ? Theme.orange : Theme.mutedText
                                    labelColor: controller.running ? Theme.success
                                        : controller.busy ? Theme.orange : Theme.secondaryText
                                }
                                Item { Layout.fillWidth: true }
                                SectionTabs {
                                    id: dataTabs
                                    objectName: "tab_104srv_data_type"
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 320
                                    Layout.maximumWidth: Math.min(560, implicitWidth)
                                    translationContext: "Iec104ServerPage"
                                    titles: [QT_TR_NOOP("遥信"), QT_TR_NOOP("遥测"),
                                             QT_TR_NOOP("遥控"), QT_TR_NOOP("遥调"),
                                             QT_TR_NOOP("遥脉")]
                                    // 点表中没有该类点时置灰，悬浮说明给出原因；
                                    // 重新导入导致当前类别消失时，跟随控制器回退到非空类别。
                                    enabledFlags: controller.tabAvailability
                                    tooltips: [qsTr("点表中没有遥信点"),
                                               qsTr("点表中没有遥测点"),
                                               qsTr("点表中没有遥控点"),
                                               qsTr("点表中没有遥调点"),
                                               qsTr("点表中没有遥脉点")]
                                    // 过滤类型 0 = 全部、1..4 = 四遥、5 = 遥脉；
                                    // 页签索引从 0 开始对应遥信。
                                    onCurrentIndexChanged: {
                                        if (pointView)
                                            pointView.switchScrollTab(currentIndex)
                                        controller.filterPoints(currentIndex >= 0 ? currentIndex + 1 : 0)
                                        if (pointView)
                                            pointView.restoreScrollTab(currentIndex)
                                    }
                                }
                            }
                            Item {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                ColumnLayout {
                                    anchors.fill: parent
                                    spacing: 0
                                        TableFilterHeader {
                                            id: pointHeader
                                            objectName: "header_104srv_points"
                                            Layout.fillWidth: true
                                            Layout.preferredHeight: Theme.tableHeaderHeight + 31
                                            labels: [qsTr("选择"), qsTr("序号"), qsTr("点号"), qsTr("IOA（HEX）"), qsTr("类型"), qsTr("名称"), qsTr("当前值"), qsTr("质量"), qsTr("提交时间")]
                                            defaultFractions: root.columnFractions
                                            minimumColumnWidths: [48, 44, 52, 88, 60, 90, 72, 64, 90]
                                            filterEnabledColumns: [false, false, true, true, true, true, true, true, true]
                                            headerObjectNamePrefix: "header_104srv_points_"
                                            filterObjectNamePrefix: "le_104srv_pointfilter_"
                                            filterPlaceholder: qsTr("过滤")
                                            filterAccessibleName: qsTr("按%1过滤")
                                            loadColumnState: () => Iec104TableLayout.load("server-points-v2")
                                            saveColumnState: state => Iec104TableLayout.save(
                                                "server-points-v2", state)
                                            onFilterTextEdited: (column, text) =>
                                                controller.setPointColumnFilter(column, text)
                                        }
                                        ListView {
                                            id: pointView
                                            objectName: "lsv_104srv_points"
                                            Layout.fillWidth: true
                                            Layout.fillHeight: true
                                            clip: true
                                            model: controller.pointModel
                                            property var scrollPositions: ({})
                                            property int activeScrollTab: -1
                                            property int scrollRevision: 0
                                            property bool scrollRestorePending: false
                                            Component.onCompleted: activeScrollTab = dataTabs.currentIndex

                                            function switchScrollTab(index) {
                                                if (!scrollRestorePending && activeScrollTab >= 0)
                                                    scrollPositions[activeScrollTab] = Math.max(0, contentY - originY)
                                                activeScrollTab = index
                                                scrollRestorePending = true
                                                ++scrollRevision
                                            }

                                            function restoreScrollTab(index) {
                                                const revision = scrollRevision
                                                Qt.callLater(function() {
                                                    if (revision !== pointView.scrollRevision)
                                                        return
                                                    if (index >= 0) {
                                                        pointView.forceLayout()
                                                        const offset = pointView.scrollPositions[index] || 0
                                                        pointView.contentY = pointView.originY + Math.min(offset,
                                                            Math.max(0, pointView.contentHeight - pointView.height))
                                                    }
                                                    pointView.scrollRestorePending = false
                                                })
                                            }
                                            ScrollBar.vertical: AppScrollBar {}
                                            // 第 0 列是选择框，没有可复制文本，
                                            // 数据列从第 1 列开始。
                                            function rowText(row) {
                                                if (!row)
                                                    return ""
                                                const valueWithUnit = row.unit.length > 0
                                                    ? row.pointValue + " " + row.unit
                                                    : row.pointValue
                                                const pointNoText = row.pointNo >= 0 ? String(row.pointNo) : "—"
                                                return [String(row.index + 1), pointNoText, row.ioaText,
                                                        controller.pointTypeText(row.pointType),
                                                        row.pointName, valueWithUnit,
                                                        row.qualityText,
                                                        row.submittedTime].join("\t")
                                            }

                                            // 复制与右键弹出位置由共享组件承担，
                                            // 这里只追加本页专有的菜单项。
                                            Iec104TableCopyMenu {
                                                objectName: "menu_104_server_table"
                                                id: pointMenu
                                                target: pointView
                                                header: pointHeader
                                                leadingColumns: 1
                                                rowTextProvider: row => pointView.rowText(row)
                                                copyHandler: text => controller.copyToClipboard(text)

                                                AppMenuItem {
                                                    text: qsTr("赋值…")
                                                    enabled: assignDialog.canOpenForPoint(pointMenu.rightClickedItem)
                                                    onTriggered: assignDialog.openForPoint(
                                                        pointMenu.rightClickedItem)
                                                }
                                                AppMenuItem {
                                                    text: qsTr("全选")
                                                    onTriggered: controller.selectVisible(true)
                                                }
                                                AppMenuItem {
                                                    text: qsTr("全不选")
                                                    onTriggered: controller.selectVisible(false)
                                                }
                                            }
                                            delegate: Rectangle {
                                                id: pointRow
                                                required property int index
                                                required property int ioa
                                                required property string ioaText
                                                required property int pointNo
                                                required property int pointType
                                                required property string pointName
                                                required property string pointValue
                                                required property string unit
                                                required property string qualityText
                                                required property bool qualityGood
                                                required property bool pointSelected
                                                required property bool pending
                                                required property string submittedTime
                                                required property bool valueOn
                                                width: pointView.width
                                                height: Theme.tableRowHeight
                                                color: pointSelected ? Theme.accentSoft : index % 2 ? Theme.tableZebra : Theme.surface
                                                // 双击行进入赋值；单击不拦截，勾选框仍可正常点击。
                                                TapHandler {
                                                    enabled: assignDialog.canOpenForPoint(pointRow)
                                                    acceptedButtons: Qt.LeftButton
                                                    onDoubleTapped: assignDialog.openForPoint(pointRow)
                                                }
                                                Row {
                                                    anchors.fill: parent
                                                    AppCheckBox {
                                                        objectName: "chk_104srv_pointselect"
                                                        width: pointHeader.columnWidth(0, pointView.width)
                                                        height: parent.height
                                                        checked: pointSelected
                                                        onToggled: controller.selectPoint(ioa, checked)
                                                        Accessible.name: qsTr("选择 IOA %1").arg(ioaText)
                                                    }
                                                    Repeater {
                                                        model: [String(index + 1), pointNo >= 0 ? String(pointNo) : "—",
                                                                ioaText, controller.pointTypeText(pointType), pointName,
                                                                pointValue + (unit.length ? " " + unit : "") + (pending ? " *" : ""),
                                                                qualityText, submittedTime]
                                                        Item {
                                                            required property int index
                                                            required property string modelData
                                                            width: pointHeader.columnWidth(index + 1, pointView.width)
                                                            height: Theme.tableRowHeight
                                                            Iec104ValueCell {
                                                                anchors.fill: parent
                                                                visible: index === 5
                                                                valueText: pointRow.pointValue
                                                                unitText: pointRow.unit
                                                                isStatus: pointRow.pointType === 1
                                                                    || pointRow.pointType === 3
                                                                closed: pointRow.valueOn
                                                                qualityGood: pointRow.qualityGood
                                                                pending: pointRow.pending
                                                            }
                                                            Label {
                                                                anchors.fill: parent
                                                                leftPadding: 8
                                                                visible: index !== 5
                                                                text: modelData
                                                                elide: Text.ElideRight
                                                                verticalAlignment: Text.AlignVCenter
                                                                color: index === 6 && !pointRow.qualityGood
                                                                    ? Theme.warningText : Theme.secondaryText
                                                                font.pixelSize: Theme.fontSmall
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                }

                                // 仅在“已导入点表但筛选结果为空”时提示；
                                // 未导入点表时保持空白，不展示引导文字。
                                Label {
                                    anchors.centerIn: parent
                                    visible: controller.pointCount > 0
                                        && controller.visiblePointCount === 0
                                    text: qsTr("没有符合筛选条件的数据")
                                    color: Theme.secondaryText
                                    font.pixelSize: Theme.fontBody
                                }
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                Layout.leftMargin: 10
                                Layout.rightMargin: 10
                                Layout.topMargin: 6
                                Label {
                                    objectName: "lbl_104srv_simulation_status"
                                    Layout.fillWidth: true
                                    text: controller.simulationStatus
                                    color: Theme.secondaryText
                                    font.pixelSize: Theme.fontSmall
                                    wrapMode: Text.Wrap
                                }
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                Layout.margins: 10
                                AppButton { text: qsTr("全选"); compact: true; onClicked: controller.selectVisible(true) }
                                AppButton { text: qsTr("取消选择"); compact: true; onClicked: controller.selectVisible(false) }
                                Label { text: qsTr("已选 %1").arg(controller.selectedCount); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                                Item { Layout.fillWidth: true }
                                AppComboBox {
                                    id: targetField
                                    objectName: "cmb_104srv_target"
                                    Layout.preferredWidth: 170
                                    model: controller.sendTargets
                                    currentValue: controller.sendTargetKey
                                    onActivated: controller.sendTargetKey = String(currentValue)
                                    displayText: currentIndex < 0 ? qsTr("请重新选择目标")
                                        : qsTranslate(translationContext, currentText)
                                    translationContext: "Iec104ServerSessionModel"
                                    textRole: "text"
                                    valueRole: "key"
                                    enabled: controller.activeClientCount > 0 && !controller.sending
                                        && !controller.simulationActive
                                }
                                // 上送与赋值的立即变位共用同一测试位开关：置 COT 的 TEST 位，
                                // 供现场在不影响装置数据的前提下核对链路。
                                AppCheckBox {
                                    objectName: "chk_104srv_testflag"
                                    text: qsTr("测试位（T=1）")
                                    checked: controller.testSubmission
                                    enabled: !controller.simulationActive
                                    onToggled: controller.testSubmission = checked
                                    ToolTip.visible: hovered
                                    ToolTip.delay: 400
                                    ToolTip.text: qsTr("本地主动上送（含赋值的立即变位）在 COT 中置测试位 T=1，供现场核对链路；主站可能按测试数据处理而不写入实时库，核对完请取消勾选。")
                                }
                                AppButton {
                                    objectName: "btn_104srv_send"
                                    primary: true
                                    text: controller.sending ? qsTr("提交中…") : qsTr("上送选中")
                                    enabled: controller.running && controller.activeClientCount > 0
                                        && controller.sendTargetKey.length > 0
                                        && controller.selectedCount > 0 && !controller.sending
                                        && !controller.simulationActive
                                    // 按钮只重发已有点值，不改值：说明清楚，避免与双击行的“赋值”混淆。
                                    ToolTip.visible: hovered
                                    ToolTip.delay: 400
                                    ToolTip.text: qsTr("把表格中勾选的点（1–100 个）当前值和品质，以自发上送（COT=3）发给左侧选择的目标主站；不改变点值，需要改值请双击该行赋值。")
                                    onClicked: controller.sendSelected(controller.sendTargetKey)
                                }
                            }

                        }
                        Iec104ServerCommandDrawer {
                            anchors.top: parent.top
                            anchors.bottom: parent.bottom
                            controller: root.controller
                        }
                    }
                }
            }

            CommunicationLogPanel {
                id: communicationLog
                objectName: "pnl_104srv_log"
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

    // 问题排查浮层：非模态、贴右上，底部日志保持可见可筛，便于边看边核对。
    // 与客户端共用同一个独立窗口，只是分组换成服务端五步。
    Iec104TriagePopup {
        id: triagePopup
        ownerWindow: root.Window.window
        controller: root.controller
        groups: [
            { label: qsTr("没启动 / 启动失败"),
              keys: ["idle", "busy", "start-failed"] },
            { label: qsTr("主站连不上"), keys: ["no-session"] },
            { label: qsTr("连上但没数据"),
              keys: ["not-active", "no-points", "no-upload"] },
            { label: qsTr("未发现异常"), keys: ["healthy"] }
        ]
    }

    // 重新导入点表后，控制器可能把筛选类别回退到非空类别：
    // 同步页签选中状态，避免高亮页签与表格内容不一致。用带判断的命令式赋值，
    // 避免与 onCurrentIndexChanged 形成属性绑定环。
    Connections {
        target: controller
        function onPointsChanged() {
            // 0 = 全部：没有对应页签，保持当前高亮和筛选。
            if (controller.pointFilterType === 0)
                return
            const index = controller.pointFilterType - 1
            if (dataTabs.currentIndex !== index)
                dataTabs.currentIndex = index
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
}
