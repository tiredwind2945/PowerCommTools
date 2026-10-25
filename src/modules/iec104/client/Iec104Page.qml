import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services
import PowerComm.IEC104

Item {
    id: root
    readonly property alias controller: controller
    readonly property bool connected: controller.connected
    property bool autoScroll: true
    property bool connectionPanelCollapsed: false
    property bool connectionPanelUserExpanded: false

    onConnectedChanged: {
        if (connected && !connectionPanelUserExpanded)
            connectionPanelCollapsed = true
    }

    function triggerConnectionAction() {
        // 已建立连接时断开需要确认；取消连接/取消重连只是停止尝试。
        if (connected)
            disconnectDialog.open()
        else if (controller.connecting || controller.retryPending)
            controller.disconnectFromServer()
        else if (controller.pointDefinitionCount === 0) {
            importDialog.startAfterImport = true
            importDialog.open()
        } else {
            controller.connectToServer(serverAddress.text, Number(serverPort.text))
        }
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

    Iec104PointImportDialog { id: importDialog; targetController: controller }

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
        property string detailName: ""
        property string detailValue: ""
        property string detailQuality: ""
        property int detailQualityRaw: 0
        property string detailTimestamp: ""

        function fill(row) {
            detailIoa = row.ioa
            detailIoaText = row.ioaText
            detailSequence = row.index + 1
            detailPointNo = row.pointNo
            detailType = row.typeName
            detailName = row.pointName
            detailValue = row.pointUnit.length > 0
                ? row.pointValue + " " + row.pointUnit : row.pointValue
            detailQuality = row.qualityText
            detailQualityRaw = row.qualityRaw
            detailTimestamp = row.timestampText
        }

        // 品质位名称由控制器统一解码（与表格“质量”列同一份位定义），
        // 这里只补“无标志”与“未知位”这两种界面文案。
        function qualityFlagText(raw) {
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

    // 高级设置：公共地址、本地绑定 IP 与断线自动重连参数随连接配置保存，
    // 下次启动直接复用；点确定时经控制器校验，校验失败保留弹窗就地提示。
    AppDialog {
        id: advancedDialog
        objectName: "dlg_104_advanced"
        implicitWidth: 420
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        title: qsTr("高级设置")
        property string applyError: ""
        contentItem: ColumnLayout {
            spacing: 8
            FormField {
                id: advancedCommonAddress
                objectName: "le_104_common_address"
                Layout.fillWidth: true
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
            FormField {
                id: advancedLocalAddress
                objectName: "le_104_local_address"
                Layout.fillWidth: true
                label: qsTr("本地 IP")
                text: controller.localAddress
            }
            Label {
                Layout.fillWidth: true
                text: qsTr("多网卡需要指定出口网口时填写；留空由系统自动选择。以上参数随连接配置保存。")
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
                        Number(advancedCommonAddress.text), advancedLocalAddress.text,
                        advancedAutoReconnect.checked,
                        Number(advancedReconnectInterval.text) * 1000)
                    if (message.length === 0)
                        advancedDialog.close()
                    else
                        advancedDialog.applyError = message
                }
            }
        }
        onOpened: {
            applyError = ""
            advancedCommonAddress.text = String(controller.commonAddress)
            advancedLocalAddress.text = controller.localAddress
            advancedAutoReconnect.checked = controller.autoReconnect
            advancedReconnectInterval.text =
                String(Math.round(controller.reconnectIntervalMs / 1000))
        }
    }

    Connections {
        target: controller
        function onConnectionStateChanged() {
            // 自动重连期间保留当前布局，避免短暂掉线导致侧栏来回跳动。
            if (!controller.connected && !controller.connecting && !controller.retryPending) {
                root.connectionPanelCollapsed = false
                root.connectionPanelUserExpanded = false
            }
        }
        function onImportChanged() {
            if (!importDialog.startAfterImport || controller.importing
                    || controller.pointDefinitionCount === 0)
                return
            importDialog.startAfterImport = false
            importDialog.close()
            controller.connectToServer(
                serverAddress.text, Number(serverPort.text))
        }
        function onGeneralInterrogationCompleted(receivedCount) {
            // 总召是常用主动操作：结果必须就地可见，不只写在左侧状态行与日志里。
            dataPanel.showToast(
                qsTr("总召完成，已接收实时数据 %1 点").arg(receivedCount), false)
        }
    }

    Iec104ClientController {
        id: controller
    }

    ColumnLayout {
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
                visible: !communicationLog.investigationExpanded
                SplitView.fillHeight: true
                SplitView.minimumHeight: 320
                spacing: 10

                Panel {
                    objectName: "pnl_104_connection"
                    Layout.preferredWidth: root.connectionPanelCollapsed ? 168 : 260
                    Layout.fillHeight: true
                    contentPadding: 12

                    ScrollView {
                        anchors.fill: parent
                        visible: !root.connectionPanelCollapsed
                        clip: true
                        contentWidth: availableWidth
                        ColumnLayout {
                            width: parent.width
                            spacing: 7

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                Label {
                                    text: qsTr("连接参数")
                                    color: Theme.primaryText
                                    font.pixelSize: Theme.fontSection
                                    font.weight: Font.Bold
                                }
                                Item {
                                    Layout.fillWidth: true
                                }
                                AppButton {
                                    objectName: "btn_104_advanced"
                                    iconName: "settings"
                                    modernIcons: true
                                    windowControlStyle: true
                                    windowControlIconSize: 18
                                    implicitWidth: 32
                                    implicitHeight: 28
                                    enabled: !controller.connecting && !controller.connected
                                             && !controller.retryPending
                                    Accessible.name: qsTr("高级设置")
                                    ToolTip.visible: hovered
                                    ToolTip.delay: 400
                                    ToolTip.text: qsTr("高级设置")
                                    onClicked: advancedDialog.open()
                                }
                                Iec104SidebarToggle {
                                    objectName: "btn_104_connection_collapse"
                                    collapsed: false
                                    description: qsTr("收起连接侧栏")
                                    onClicked: root.connectionPanelCollapsed = true
                                }
                            }

                            FormField {
                                id: serverAddress
                                objectName: "le_104_server_address"
                                Layout.fillWidth: true
                                label: qsTr("服务器 IP")
                                text: controller.serverAddress
                                enabled: !controller.connecting && !controller.connected
                            }
                            FormField {
                                id: serverPort
                                objectName: "le_104_server_port"
                                Layout.fillWidth: true
                                label: qsTr("端口")
                                text: String(controller.serverPort)
                                enabled: !controller.connecting && !controller.connected
                            }

                            // 点表状态与入口：重启后由控制器自动恢复上次点表，
                            // 这里明确显示当前生效的文件，并允许随时更换。
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 6
                                Label {
                                    text: qsTr("点表")
                                    color: Theme.secondaryText
                                    font.pixelSize: Theme.fontSmall
                                }
                                Label {
                                    objectName: "lbl_104_point_table"
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 0
                                    text: controller.importing ? qsTr("正在导入…")
                                          : controller.pointTableName.length > 0
                                            ? controller.pointTableName : qsTr("未导入")
                                    color: controller.pointTableName.length > 0
                                           ? Theme.primaryText : Theme.mutedText
                                    font.pixelSize: Theme.fontSmall
                                    elide: Text.ElideMiddle
                                    ToolTip.visible: pointTableHover.hovered
                                    ToolTip.text: controller.importMessage.length > 0
                                        ? controller.importMessage : text
                                    HoverHandler { id: pointTableHover }
                                }
                                AppButton {
                                    objectName: "btn_104_import_point_table"
                                    subtle: true
                                    implicitHeight: 26
                                    text: controller.pointTableName.length > 0
                                          ? qsTr("更换…") : qsTr("导入…")
                                    enabled: !controller.importing
                                    onClicked: importDialog.open()
                                }
                            }

                            Iec104ErrorLabel {
                                message: controller.errorText
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                AppButton {
                                    objectName: "btn_104_connect"
                                    Layout.fillWidth: true
                                    primary: true
                                    text: root.connected ? qsTr("断开连接")
                                          : controller.connecting ? qsTr("取消连接")
                                          : controller.retryPending ? qsTr("取消重连") : qsTr("连接")
                                    onClicked: root.triggerConnectionAction()
                                }
                            }

                            Label {
                                Layout.fillWidth: true
                                visible: controller.statusDetail.length > 0
                                text: controller.statusDetail
                                color: Theme.mutedText
                                font.pixelSize: Theme.fontSmall
                                wrapMode: Text.Wrap
                            }

                            Label {
                                Layout.topMargin: 4
                                text: qsTr("常用操作")
                                color: Theme.primaryText
                                font.pixelSize: Theme.fontBody
                                font.weight: Font.Bold
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                AppButton {
                                    Layout.fillWidth: true
                                    text: qsTr("发送总召")
                                    iconName: "refresh"
                                    subtle: true
                                    enabled: root.connected
                                    onClicked: controller.requestGeneralInterrogation()
                                }
                                AppButton {
                                    Layout.fillWidth: true
                                    text: qsTr("测试链路")
                                    iconName: "pulse"
                                    subtle: true
                                    enabled: root.connected
                                    onClicked: controller.sendTestFrame()
                                }
                            }
                            Item {
                                Layout.fillHeight: true
                            }
                        }
                    }
                    ColumnLayout {
                        anchors.fill: parent
                        visible: root.connectionPanelCollapsed
                        spacing: 8
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: qsTr("连接")
                                color: Theme.primaryText
                                font.pixelSize: Theme.fontBody
                                font.weight: Font.Bold
                            }
                            Item { Layout.fillWidth: true }
                            Iec104SidebarToggle {
                                objectName: "btn_104_connection_expand"
                                collapsed: true
                                description: qsTr("展开连接侧栏")
                                onClicked: {
                                    root.connectionPanelUserExpanded = true
                                    root.connectionPanelCollapsed = false
                                }
                            }
                        }
                        Iec104StatusPill {
                            Layout.alignment: Qt.AlignHCenter
                            label: controller.stateText
                            fillColor: root.connected ? Theme.successSoft
                                : controller.connecting ? Theme.orangeSoft : Theme.surfaceMuted
                            borderColor: root.connected ? Theme.successBorder
                                : controller.connecting ? Theme.warningBorder : Theme.border
                            dotColor: root.connected ? Theme.success
                                : controller.connecting ? Theme.orange : Theme.mutedText
                            labelColor: root.connected ? Theme.success
                                : controller.connecting ? Theme.orange : Theme.secondaryText
                        }
                        Label {
                            Layout.fillWidth: true
                            text: serverAddress.text + ":" + serverPort.text
                            color: Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                            HoverHandler { id: compactAddressHover }
                            ToolTip.visible: compactAddressHover.hovered
                            ToolTip.text: text
                        }
                        AppButton {
                            objectName: "btn_104_connection_compact_action"
                            Layout.fillWidth: true
                            primary: true
                            text: root.connected ? qsTr("断开连接")
                                  : controller.connecting ? qsTr("取消连接")
                                  : controller.retryPending ? qsTr("取消重连") : qsTr("连接")
                            onClicked: root.triggerConnectionAction()
                        }
                        Iec104ErrorLabel { message: controller.errorText }
                        AppButton {
                            Layout.fillWidth: true
                            text: qsTr("发送总召")
                            subtle: true
                            enabled: root.connected
                            onClicked: controller.requestGeneralInterrogation()
                        }
                        AppButton {
                            Layout.fillWidth: true
                            text: qsTr("测试链路")
                            subtle: true
                            enabled: root.connected
                            onClicked: controller.sendTestFrame()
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

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.margins: 12
                            Label {
                                text: controller.visibleDataCount === controller.totalDataCount
                                    ? qsTr("数据点（已接收 %1 / 共 %2 点）")
                                          .arg(controller.receivedDataCount).arg(controller.totalDataCount)
                                    : qsTr("数据点（显示 %1 / 共 %2 点，已接收 %3 点）")
                                          .arg(controller.visibleDataCount).arg(controller.totalDataCount)
                                          .arg(controller.receivedDataCount)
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
                                objectName: "tab_104_data_type"
                                translationContext: "Iec104Page"
                                titles: [QT_TR_NOOP("遥信"), QT_TR_NOOP("遥测"),
                                         QT_TR_NOOP("遥控"), QT_TR_NOOP("遥调")]
                                onCurrentIndexChanged: {
                                    // 过滤键由模型给出，界面不再硬编码协议字符串。
                                    const values = controller.pointKindKeys()
                                    controller.typeFilter = currentIndex >= 0
                                        && currentIndex < values.length
                                        ? values[currentIndex] : ""
                                }
                            }
                        }

                        TableFilterHeader {
                            id: dataHeader
                            objectName: "header_104_client_data"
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
                            onFilterTextEdited: (column, text) =>
                                controller.setDataColumnFilter(column, text)
                        }

                        ListView {
                            id: tableView
                            objectName: "lsv_104_realtime_data"
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            boundsBehavior: Flickable.StopAtBounds
                            model: controller.realTimeDataModel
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

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.margins: 10
                            AppSwitch {
                                id: autoSwitch
                                checked: root.autoScroll
                                onToggled: root.autoScroll = checked
                            }
                            Label {
                                text: qsTr("自动滚动")
                                color: Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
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
                        controller: controller
                        onDismissed: (showResult, correlationId) => {
                            if (!showResult)
                                return
                            dataPanel.showToast(qsTr("命令已被设备接收 · 查看通信日志"), false)
                        }
                    }

                    // 轻提示：命令成功与“打开操作面板被拒绝”共用一条通道，按类型着色。
                    property string toastText: ""
                    property bool toastIsError: false
                    function showToast(text, isError) {
                        toastText = text
                        toastIsError = isError
                        commandToast.visible = true
                        commandToastTimer.restart()
                    }
                    Rectangle {
                        id: commandToast
                        objectName: "toast_104_command_result"
                        visible: false
                        anchors.top: parent.top
                        anchors.right: parent.right
                        anchors.topMargin: 52
                        anchors.rightMargin: 16
                        z: 30
                        implicitWidth: Math.min(360, commandToastRow.implicitWidth + 24)
                        implicitHeight: 38
                        radius: Theme.radiusSmall
                        color: dataPanel.toastIsError ? Theme.dangerSoft : Theme.successSoft
                        border.color: dataPanel.toastIsError ? Theme.dangerBorder : Theme.successBorder
                        RowLayout {
                            id: commandToastRow
                            anchors.centerIn: parent
                            spacing: 7
                            ModernIcon {
                                name: dataPanel.toastIsError ? "close" : "check"
                                iconSize: Theme.iconControl
                                iconColor: dataPanel.toastIsError ? Theme.danger : Theme.success
                            }
                            Label {
                                text: dataPanel.toastText
                                color: dataPanel.toastIsError ? Theme.danger : Theme.success
                                font.pixelSize: Theme.fontSmall
                                font.weight: Font.DemiBold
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
                SplitView.fillHeight: investigationExpanded
                SplitView.preferredHeight: 260
                SplitView.minimumHeight: 210
                logController: controller.logController
                connectionSummary: controller.connectionSummary
                connectionSummaryDetail: controller.connectionSummaryDetail
                emptyFrameHint: controller.emptyFrameHint
                detailsExpanded: false
                active: root.visible
            }
        }
    }

    Connections {
        target: controller
        function onDataArrived() {
            if (root.autoScroll)
                autoScrollTimer.restart()
        }
    }

    Timer {
        id: autoScrollTimer
        interval: 40
        repeat: false
        onTriggered: tableView.positionViewAtEnd()
    }
}
