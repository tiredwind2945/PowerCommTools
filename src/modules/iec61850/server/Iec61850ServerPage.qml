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
    objectName: "page_61850_server"
    readonly property alias controller: controller
    readonly property var categoryLabels: [qsTr("遥信"), qsTr("遥测"), qsTr("遥控"), qsTr("遥调")]
    readonly property var categoryDataLabels: [qsTr("遥信数据"), qsTr("遥测数据"), qsTr("遥控数据"), qsTr("遥调数据")]
    property string lastCleanupFailure
    property bool modelStartupHandled: false
    property bool pointDetailsVisible: true
    property int editingPointIndex: -1
    signal closeReady()

    function initializeModelOnFirstVisit() {
        if (!visible || !enabled || modelStartupHandled)
            return
        modelStartupHandled = true
        if (!controller.hasModel && !controller.loading && !controller.restoreLastModel())
            modelDialog.open()
    }

    onVisibleChanged: Qt.callLater(root.initializeModelOnFirstVisit)
    onEnabledChanged: Qt.callLater(root.initializeModelOnFirstVisit)
    Component.onCompleted: Qt.callLater(root.initializeModelOnFirstVisit)

    function requestClose() {
        return controller.requestClose()
    }

    Iec61850ServerController { id: controller }
    FileDialog {
        id: modelDialog
        objectName: "dlg_61850_server_model"
        title: qsTr("加载 IEC 61850 模型")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("SCL 模型 (*.scd *.icd *.cid)"), qsTr("所有文件 (*)")]
        onAccepted: controller.openModel(selectedFile)
    }
    AppDialog {
        id: stopDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: 440
        title: qsTr("停止 IEC 61850 服务？")
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        contentItem: Label {
            text: controller.cleanupNetworkOnStop
                ? qsTr("将断开 %1 个客户端，并移除本次添加的辅助 IP；可能再次请求管理员权限。当前模型和模拟值表将保留。").arg(controller.clientCount)
                : qsTr("将断开 %1 个客户端；本次添加的辅助 IP 将保留。当前模型和模拟值表将保留。").arg(controller.clientCount)
            wrapMode: Text.WordWrap
            color: Theme.primaryText
        }
        onAccepted: controller.stop()
    }
    AppDialog {
        id: startErrorDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: 460
        title: qsTr("IEC 61850 操作失败")
        modal: true
        standardButtons: Dialog.Ok
        contentItem: Label {
            text: controller.errorText
            wrapMode: Text.WordWrap
            color: Theme.primaryText
        }
    }
    AppDialog {
        id: cleanupFailureDialog
        objectName: "dlg_61850_cleanupfailure"
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: 520
        title: qsTr("辅助 IP 清理失败")
        modal: true
        standardButtons: Dialog.NoButton
        closePolicy: Popup.NoAutoClose
        contentItem: ColumnLayout {
            spacing: 12
            Label {
                Layout.fillWidth: true
                text: root.lastCleanupFailure
                color: Theme.danger
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
            }
            Label {
                Layout.fillWidth: true
                text: qsTr("可以保留本次添加的辅助 IP 直接退出，地址与恢复记录会留给下次启动或手动清理；重试会再次请求管理员权限。")
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.WordWrap
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Item { Layout.fillWidth: true }
                AppButton {
                    text: qsTr("取消")
                    compact: true
                    subtle: true
                    onClicked: cleanupFailureDialog.close()
                }
                AppButton {
                    objectName: "btn_61850_retrycleanup"
                    text: qsTr("重试清理")
                    compact: true
                    onClicked: {
                        cleanupFailureDialog.close()
                        controller.retryNetworkCleanup()
                    }
                }
                AppButton {
                    objectName: "btn_61850_closekeepaddresses"
                    text: qsTr("保留地址并退出")
                    compact: true
                    primary: true
                    onClicked: {
                        cleanupFailureDialog.close()
                        controller.closeKeepingNetworkAddresses()
                    }
                }
            }
        }
    }
    AppDialog {
        id: reportStateDialog
        objectName: "dlg_61850_server_reportstates"
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: 780
        implicitHeight: 480
        title: qsTr("%1 · 报告状态").arg(controller.currentIedName)
        modal: true
        standardButtons: Dialog.Close
        contentItem: ColumnLayout {
            spacing: 8
            Label {
                Layout.fillWidth: true
                text: qsTr("仅显示当前 IED 在线会话中观察到的报告启停状态；未观察到的控制块状态未知。")
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.WordWrap
            }
            ListView {
                id: reportStateList
                objectName: "lsv_61850_server_reportstates"
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: controller.reportStateModel
                delegate: Rectangle {
                    id: reportRow
                    required property int index
                    required property string associationId
                    required property string remoteIp
                    required property string accessPoint
                    required property string reportReference
                    required property bool stateKnown
                    required property bool reportEnabled
                    required property string changedAt
                    width: reportStateList.width
                    height: 66
                    color: index % 2 ? Theme.tableZebra : Theme.surface
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 2
                        Label {
                            Layout.fillWidth: true
                            text: reportRow.reportReference || qsTr("尚未观察到报告状态")
                            color: reportRow.stateKnown ? Theme.primaryText : Theme.mutedText
                            font.pixelSize: Theme.fontSmall
                            elide: Text.ElideMiddle
                        }
                        Label {
                            Layout.fillWidth: true
                            text: qsTr("客户端 %1 · 会话 %2 · 访问点 %3 · %4%5")
                                .arg(reportRow.remoteIp || "—")
                                .arg(reportRow.associationId)
                                .arg(reportRow.accessPoint || "—")
                                .arg(!reportRow.stateKnown ? qsTr("未知")
                                     : reportRow.reportEnabled ? qsTr("已启用") : qsTr("已停用"))
                                .arg(reportRow.changedAt ? " · " + reportRow.changedAt : "")
                            color: Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                            elide: Text.ElideRight
                        }
                    }
                }
                Label {
                    objectName: "lbl_61850_server_noreportsessions"
                    anchors.centerIn: parent
                    visible: reportStateList.count === 0
                    text: qsTr("当前 IED 没有在线客户端")
                    color: Theme.mutedText
                    font.pixelSize: Theme.fontBody
                }
            }
        }
    }
    AppDialog {
        id: fullModelDialog
        objectName: "dlg_61850_server_fullmodel"
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: 620
        implicitHeight: 660
        title: qsTr("%1 完整模型").arg(controller.currentIedName)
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
                rows: controller.modelTreeRows
                selectedIndex: 4
                searchPlaceholder: qsTr("搜索 LD / LN / DO / DA…")
                searchFontPixelSize: 12
                rowFontPixelSize: 13
                rowHeight: 34
            }
        }
    }
    Connections {
        target: controller
        function onCloseReady() { root.closeReady() }
        function onSelectionChanged() { root.clearPointSelection() }
        // 关闭过程中辅助 IP 清理失败：必须让用户决定“保留地址退出”还是“重试清理”，
        // 否则非管理员账号会陷入“永远关不掉”的循环。
        function onNetworkCleanupFailedOnClose(message) {
            root.lastCleanupFailure = message
            cleanupFailureDialog.open()
        }
    }
    Connections {
        target: controller.pointModel
        function onRowsAboutToBeRemoved() { root.clearPointSelection() }
        function onRowsAboutToBeInserted() { root.clearPointSelection() }
        function onModelAboutToBeReset() { root.clearPointSelection() }
        function onLayoutAboutToBeChanged() { root.clearPointSelection() }
    }

    function clearPointSelection() {
        pointList.currentIndex = -1
        editingPointIndex = -1
    }
    Iec61850NetworkConfigDialog {
        id: networkConfigDialog
        controller: root.controller
        listenPortText: portField.text
    }

    component DataCell: Label {
        property real cellWidth: 100
        width: cellWidth
        height: Theme.tableRowHeight
        leftPadding: 10
        rightPadding: 6
        color: Theme.secondaryText
        font.pixelSize: Theme.fontSmall
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    // Preserve the usable widths of the IED list, category strip and detail pane.
    // On small logical screens the viewport scrolls instead of painting panels on top of each other.
    WorkspaceViewport {
        id: workspaceViewport
        objectName: "scv_61850_server_workspace"
        anchors.fill: parent
        readonly property real pageMargin: 18
        minimumContentWidth: 2 * pageMargin + Math.max(
            toolbarRow.implicitWidth + 20,
            iedPanel.Layout.preferredWidth + serverCategories.implicitWidth + 150
            + (detailPanel.visible ? detailPanel.Layout.preferredWidth + 10 : 42))
        minimumContentHeight: 2 * pageMargin + toolbarPanel.Layout.preferredHeight
            + workspaceRow.SplitView.minimumHeight + serverLog.SplitView.minimumHeight + 16
            + (statusBanner.visible ? statusBanner.Layout.preferredHeight + 8 : 0)
    }

    ColumnLayout {
        parent: workspaceViewport.contentItem
        anchors.fill: parent
        anchors.margins: workspaceViewport.pageMargin
        spacing: 8

        Panel {
            id: toolbarPanel
            Layout.fillWidth: true
            Layout.preferredHeight: 58
            contentPadding: 10
            RowLayout {
                id: toolbarRow
                anchors.fill: parent
                spacing: 9
                AppButton {
                    objectName: "btn_61850_loadmodel"
                    text: controller.loading ? qsTr("正在解析…") : qsTr("加载模型")
                    iconName: "folder"
                    compact: true
                    enabled: !controller.loading && !controller.running && !controller.busy
                    onClicked: modelDialog.open()
                }
                Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: 24; color: Theme.divider }
                Label { text: qsTr("当前 IED"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                Label {
                    Layout.preferredWidth: 118
                    text: controller.currentIedName || qsTr("未选择")
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontBody
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
                Item { Layout.fillWidth: true }
                Rectangle {
                    implicitWidth: statusLabel.implicitWidth + 34
                    implicitHeight: 30
                    radius: 15
                    color: controller.running && controller.networkHealthy ? Theme.successSoft
                        : controller.running ? Theme.dangerSoft
                        : controller.busy ? Theme.orangeSoft : Theme.surfaceMuted
                    border.color: controller.running && controller.networkHealthy ? Theme.successBorder
                        : controller.running ? Theme.danger
                        : controller.busy ? Theme.warningBorder : Theme.border
                    RowLayout {
                        anchors.centerIn: parent
                        spacing: 6
                        Rectangle {
                            Layout.preferredWidth: 8
                            Layout.preferredHeight: 8
                            radius: 4
                            color: controller.running && controller.networkHealthy ? Theme.success
                                : controller.running ? Theme.danger
                                : controller.busy ? Theme.orange : Theme.mutedText
                        }
                        Label {
                            id: statusLabel
                            text: qsTr("%1 · %2 个连接").arg(controller.stateText).arg(controller.clientCount)
                            color: controller.running && controller.networkHealthy ? Theme.success
                                : controller.running ? Theme.danger
                                : controller.busy ? Theme.orange : Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                            font.weight: Font.DemiBold
                        }
                    }
                }
                Label { text: qsTr("服务地址"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                Label {
                    // 运行态要能直接报出本次实际生效的地址，而不是“由配置决定”。
                    Layout.maximumWidth: 360
                    text: controller.activeServiceAddresses.length > 0
                        ? (controller.activeServiceAdapter.length > 0
                            ? controller.activeServiceAdapter + qsTr("：") : QString())
                          + controller.activeServiceAddresses.join("、")
                        : qsTr("未配置（启动时按 SCD 选择）")
                    color: controller.activeServiceAddresses.length > 0
                        ? Theme.primaryText : Theme.mutedText
                    font.pixelSize: Theme.fontSmall
                    elide: Text.ElideRight
                    ToolTip.visible: serviceAddressHover.hovered
                        && controller.activeServiceAddresses.length > 0
                    ToolTip.delay: 400
                    ToolTip.text: controller.activeServiceAddresses.join("\n")
                    HoverHandler { id: serviceAddressHover }
                }
                Label { text: qsTr("端口"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                AppTextField {
                    id: portField
                    objectName: "le_61850_listenport"
                    Layout.preferredWidth: 72
                    text: String(controller.listenPort)
                    validator: IntValidator { bottom: 1; top: 65535 }
                    enabled: !controller.running && !controller.busy
                }
                AppButton {
                    objectName: "btn_61850_server"
                    text: controller.busy ? controller.stateText
                        : controller.running ? qsTr("停止服务") : qsTr("启动服务")
                    iconName: controller.running ? "stop" : "play"
                    primary: !controller.running
                    compact: true
                    enabled: !controller.loading && !controller.busy && controller.hasModel
                    onClicked: {
                        if (controller.running) {
                            stopDialog.open()
                        } else {
                            if (controller.prepareNetworkConfiguration())
                                networkConfigDialog.open()
                            else
                                startErrorDialog.open()
                        }
                    }
                }
            }
        }

        Rectangle {
            id: statusBanner
            objectName: "banner_61850_server_status"
            property bool dismissed: false
            visible: !dismissed && (controller.errorText.length > 0 || controller.statusText.length > 0)
            Layout.fillWidth: true
            Layout.preferredHeight: visible ? 36 : 0
            radius: Theme.radiusSmall
            color: controller.errorText.length > 0 ? Theme.dangerSoft : Theme.surfaceBlue
            border.color: controller.errorText.length > 0 ? Theme.danger : Theme.border

            Connections {
                target: controller
                function onMessageChanged() { statusBanner.dismissed = false }
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 11
                anchors.rightMargin: 11
                spacing: 8

                AppIcon {
                    name: controller.errorText.length > 0 ? "question" : "bell"
                    iconSize: Theme.iconSmall
                    iconColor: controller.errorText.length > 0 ? Theme.danger : Theme.accent
                }
                Label {
                    Layout.fillWidth: true
                    text: controller.errorText.length > 0
                        ? controller.errorText : controller.statusText
                    color: controller.errorText.length > 0 ? Theme.danger : Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                    elide: Text.ElideRight
                }
                AppButton {
                    objectName: "btn_61850_server_reselectmodel"
                    visible: controller.errorText.length > 0 && !controller.hasModel
                    enabled: !controller.loading && !controller.busy
                    text: qsTr("重新选择模型")
                    compact: true
                    subtle: true
                    onClicked: modelDialog.open()
                }
                AppToolButton {
                    implicitWidth: 28
                    implicitHeight: 28
                    hoverEnabled: true
                    Accessible.name: qsTr("关闭")
                    ToolTip.visible: hovered
                    ToolTip.delay: 400
                    ToolTip.text: qsTr("关闭")
                    contentItem: AppIcon { name: "close"; iconSize: 12; iconColor: Theme.secondaryText }
                    onClicked: statusBanner.dismissed = true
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
                id: workspaceRow
                SplitView.fillHeight: true
                SplitView.minimumHeight: 310
                spacing: 10

                Panel {
                    id: iedPanel
                    Layout.preferredWidth: 265
                    Layout.minimumWidth: 220
                    Layout.maximumWidth: 340
                    Layout.fillHeight: true
                    contentPadding: 0

                    Iec61850IedTree {
                        anchors.fill: parent
                        iedModel: controller.iedModel
                        title: qsTr("IED 列表")
                        statusText: qsTr("%1 个").arg(controller.iedCount)
                        fileName: controller.fileName || qsTr("尚未加载 SCD / ICD / CID")
                        currentIedName: controller.currentIedName
                        iedCount: controller.iedCount
                        hasModel: controller.hasModel
                        interactionEnabled: !controller.busy
                        viewMode: "server"
                        activeIedNames: controller.activeIedNames
                        iedSessionCounts: controller.iedSessionCounts
                        showFullModelAction: true
                        searchObjectName: "le_61850_iedsearch"
                        listObjectName: "lsv_61850_ieds"
                        searchPlaceholder: qsTr("搜索 IED 名称或描述…")
                        emptyText: qsTr("加载模型后在这里选择要模拟的 IED")
                        noMatchText: qsTr("没有匹配的 IED")
                        footerText: controller.currentIedName
                            ? qsTr("已选择 %1").arg(controller.currentIedName) : qsTr("未选择 IED")
                        fullModelActionText: qsTr("查看完整模型")
                        fullModelActionObjectName: "btn_61850_server_fullmodel"
                        onSearchTextEdited: text => controller.setIedSearchText(text)
                        onIedActivated: row => controller.selectIed(row)
                        onFullModelRequested: fullModelDialog.open()
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 0
                    Panel {
                        id: pointPanel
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
                                    text: qsTr("%1 · %2 · %3 项")
                                        .arg(controller.currentIedName || qsTr("未选择 IED"))
                                        .arg(root.categoryDataLabels[controller.category])
                                        .arg(controller.visiblePointCount)
                                    color: Theme.primaryText
                                    font.pixelSize: Theme.fontSection
                                    font.weight: Font.Bold
                                    elide: Text.ElideRight
                                }
                                Iec61850CategorySelector {
                                    id: serverCategories
                                    objectName: "cmb_61850_category"
                                    labels: root.categoryLabels
                                    counts: controller.categoryCounts
                                    category: controller.category
                                    onCategorySelected: category => controller.category = category
                                }
                                // 详情展开后由面板标题旁的收起按钮负责收起，这里只在收起状态露出展开入口。
                                AppToolButton {
                                    objectName: "btn_61850_server_pointdetails"
                                    visible: !root.pointDetailsVisible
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
                                    onClicked: root.pointDetailsVisible = !root.pointDetailsVisible
                                }
                            }
                        Iec61850ResizableHeader {
                            id: pointHeader
                            objectName: "header_61850_points"
                            Layout.fillWidth: true
                            Layout.preferredHeight: Theme.tableHeaderHeight + 31
                            labels: [qsTr("描述"), qsTr("对象引用"), "FC", "CDC", qsTr("当前值"), qsTr("访问点"), qsTr("数据类型"), qsTr("读取状态"), qsTr("观测时间"), qsTr("属性")]
                            defaultFractions: [0.13, 0.25, 0.05, 0.07, 0.13, 0.08, 0.08, 0.07, 0.08, 0.06]
                            minimumColumnWidths: [80, 130, 44, 52, 76, 60, 64, 64, 72, 58]
                            headerObjectNamePrefix: "header_61850_points_"
                            filterObjectNamePrefix: "le_61850_pointfilter_"
                            filterPlaceholder: qsTr("过滤")
                            filterAccessibleName: qsTr("按%1过滤")
                            // 控制器过滤列遵循共享模型枚举，与当前显示顺序不同。
                            onFilterTextEdited: (column, text) => {
                                const filterColumns = [0, 1, 3, 4, 6, 2, 5, 7, 8, 9]
                                if (column >= 0 && column < filterColumns.length)
                                    controller.setPointColumnFilter(filterColumns[column], text)
                            }
                        }
                        ListView {
                            id: pointList
                            objectName: "lsv_61850_points"
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: controller.pointModel
                            currentIndex: -1
                            ScrollBar.vertical: AppScrollBar {}
                            delegate: Rectangle {
                                id: pointRow
                                required property int index
                                objectName: "row_61850_server_point_" + index
                                required property string pointName
                                required property string pointReference
                                required property string accessPoint
                                required property string functionalConstraint
                                required property string commonDataClass
                                required property string basicType
                                required property string pointValue
                                required property string presetValue
                                required property bool hasPreset
                                required property string unit
                                required property string qualityText
                                required property int qualityState
                                required property string updatedTime
                                required property bool editable
                                required property string editorKind
                                required property var enumOptions
                                required property bool pending
                                required property string attributeText
                                readonly property string displayedValue: hasPreset ? presetValue : pointValue
                                width: pointList.width
                                height: Theme.tableRowHeight
                                // 未启动服务时也允许编辑：值先记入预设，启动后统一应用。
                                readonly property bool editing: root.editingPointIndex === index
                                    && editable && (controller.running || controller.hasModel)
                                // Dbpos（DPC 状态）取值有固定语义，编辑时给出可选值而不是让用户记数字。
                                readonly property bool dbposValue: basicType.toLowerCase() === "dbpos"
                                    || commonDataClass === "DPC"
                                color: pointList.currentIndex === index || pointHover.hovered ? Theme.accentSoft : index % 2 ? Theme.tableZebra : Theme.surface
                                border.width: activeFocus ? 2 : 0
                                border.color: Theme.accent
                                activeFocusOnTab: true
                                Accessible.role: Accessible.Button
                                Accessible.name: qsTr("%1，%2，当前值 %3")
                                    .arg(pointRow.pointName)
                                    .arg(pointRow.pointReference)
                                    .arg(pointRow.hasPreset ? qsTr("预设值 %1，待应用").arg(pointRow.presetValue) : pointRow.pointValue)
                                Row {
                                    anchors.fill: parent
                                    DataCell { cellWidth: pointHeader.columnWidth(0, pointList.width); text: pointRow.pointName; color: Theme.primaryText; font.weight: Font.Medium }
                                    DataCell { cellWidth: pointHeader.columnWidth(1, pointList.width); text: pointRow.pointReference; font.family: "Cascadia Mono" }
                                    DataCell { cellWidth: pointHeader.columnWidth(2, pointList.width); text: pointRow.functionalConstraint }
                                    DataCell { cellWidth: pointHeader.columnWidth(3, pointList.width); text: pointRow.commonDataClass }
                                    Item {
                                        width: pointHeader.columnWidth(4, pointList.width)
                                        height: Theme.tableRowHeight
                                        Label {
                                            anchors.fill: parent
                                            leftPadding: 10
                                            rightPadding: 6
                                            visible: !pointRow.editing
                                            text: pointRow.displayedValue + (pointRow.unit ? " " + pointRow.unit : "") + (pointRow.pending && !pointRow.hasPreset ? "  ···" : "")
                                            color: pointRow.pending ? Theme.orange : Theme.primaryText
                                            font.pixelSize: Theme.fontSmall
                                            verticalAlignment: Text.AlignVCenter
                                            elide: Text.ElideRight
                                        }
                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.leftMargin: 6
                                            anchors.rightMargin: 4
                                            spacing: 2
                                            visible: pointRow.editing
                                                && pointRow.editorKind !== "boolean"
                                                && pointRow.editorKind !== "enum"
                                            RegularExpressionValidator {
                                                id: integerValidator
                                                regularExpression: /^-?\d+$/
                                            }
                                            RegularExpressionValidator {
                                                id: numberValidator
                                                regularExpression: /^-?(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?$/
                                            }
                                            AppTextField {
                                                id: valueEditor
                                                Layout.fillWidth: true
                                                implicitHeight: 29
                                                text: pointRow.displayedValue === "—" ? "" : pointRow.displayedValue
                                                font.pixelSize: Theme.fontSmall
                                                validator: pointRow.editorKind === "integer" ? integerValidator
                                                    : pointRow.editorKind === "number" ? numberValidator : null
                                                onAccepted: if (controller.updatePoint(pointRow.index, text)) root.editingPointIndex = -1
                                                Keys.onEscapePressed: root.editingPointIndex = -1
                                            }
                                            AppToolButton {
                                                implicitWidth: 28; implicitHeight: 28
                                                contentItem: AppIcon { name: "check"; iconSize: 13; iconColor: Theme.success }
                                                onClicked: if (controller.updatePoint(pointRow.index, valueEditor.text)) root.editingPointIndex = -1
                                            }
                                            AppToolButton {
                                                implicitWidth: 28; implicitHeight: 28
                                                contentItem: AppIcon { name: "close"; iconSize: 12; iconColor: Theme.danger }
                                                onClicked: root.editingPointIndex = -1
                                            }
                                        }
                                        AppComboBox {
                                            objectName: "cmb_61850_server_booleanvalue"
                                            anchors.fill: parent
                                            anchors.margins: 4
                                            visible: pointRow.editing && pointRow.editorKind === "boolean"
                                            model: ["false", "true"]
                                            currentIndex: pointRow.displayedValue === "true" ? 1 : 0
                                            onActivated: if (controller.updatePoint(pointRow.index, currentText)) root.editingPointIndex = -1
                                            Keys.onEscapePressed: root.editingPointIndex = -1
                                        }
                                        // SCL 自带 EnumType 定义时直接给出可选值与名称。
                                        AppComboBox {
                                            anchors.fill: parent
                                            anchors.margins: 4
                                            visible: pointRow.editing && pointRow.editorKind === "enum"
                                                && pointRow.enumOptions.length > 0
                                            model: pointRow.enumOptions
                                            textRole: "label"
                                            currentIndex: {
                                                const current = Number(pointRow.displayedValue)
                                                for (let i = 0; i < pointRow.enumOptions.length; ++i) {
                                                    if (pointRow.enumOptions[i].ord === current)
                                                        return i
                                                }
                                                return 0
                                            }
                                            onActivated: if (controller.updatePoint(
                                                                pointRow.index,
                                                                String(pointRow.enumOptions[index].ord)))
                                                              root.editingPointIndex = -1
                                            Keys.onEscapePressed: root.editingPointIndex = -1
                                        }
                                        AppComboBox {
                                            anchors.fill: parent
                                            anchors.margins: 4
                                            visible: pointRow.editing && pointRow.editorKind === "enum"
                                                && pointRow.enumOptions.length === 0
                                                && pointRow.dbposValue
                                            model: ["0 · 中间态", "1 · 分", "2 · 合", "3 · 无效"]
                                            currentIndex: {
                                                const current = Number(pointRow.displayedValue)
                                                return current >= 0 && current <= 3 ? current : 0
                                            }
                                            onActivated: if (controller.updatePoint(pointRow.index, String(index)))
                                                              root.editingPointIndex = -1
                                            Keys.onEscapePressed: root.editingPointIndex = -1
                                        }
                                        AppComboBox {
                                            anchors.fill: parent
                                            anchors.margins: 4
                                            // 既无 EnumType 定义也不是 Dbpos：只能按序号填写。
                                            visible: pointRow.editing && pointRow.editorKind === "enum"
                                                && pointRow.enumOptions.length === 0
                                                && !pointRow.dbposValue
                                            editable: true
                                            model: [pointRow.displayedValue === "—" ? "0" : pointRow.displayedValue]
                                            currentIndex: 0
                                            ToolTip.visible: hovered
                                            ToolTip.delay: 500
                                            ToolTip.text: qsTr("SCD 未定义 EnumType，按序号填写")
                                            onAccepted: if (controller.updatePoint(pointRow.index, editText)) root.editingPointIndex = -1
                                            Keys.onEscapePressed: root.editingPointIndex = -1
                                        }
                                    }
                                    DataCell { cellWidth: pointHeader.columnWidth(5, pointList.width); text: pointRow.accessPoint }
                                    DataCell { cellWidth: pointHeader.columnWidth(6, pointList.width); text: pointRow.basicType }
                                    // 1 = Iec61850PointRow::QualityState::Good，按状态着色而非译文。
                                    DataCell { cellWidth: pointHeader.columnWidth(7, pointList.width); text: pointRow.hasPreset ? qsTr("预设待应用") : pointRow.qualityText; color: pointRow.hasPreset ? Theme.orange : pointRow.qualityState === 1 ? Theme.success : Theme.mutedText }
                                    DataCell { cellWidth: pointHeader.columnWidth(8, pointList.width); text: pointRow.updatedTime }
                                    DataCell { cellWidth: pointHeader.columnWidth(9, pointList.width); text: pointRow.attributeText; color: pointRow.editable ? Theme.accent : Theme.secondaryText }
                                }
                                Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: Theme.divider }
                                HoverHandler { id: pointHover }
                                TapHandler {
                                    acceptedButtons: Qt.LeftButton
                                    onTapped: {
                                        if (pointList.currentIndex !== pointRow.index)
                                            root.editingPointIndex = -1
                                        pointList.currentIndex = pointRow.index
                                    }
                                    onDoubleTapped: {
                                        pointList.currentIndex = pointRow.index
                                        if (pointRow.editable && (controller.running || controller.hasModel))
                                            root.editingPointIndex = pointRow.index
                                    }
                                }
                                Keys.onReturnPressed: {
                                    pointList.currentIndex = pointRow.index
                                    if (pointRow.editable && (controller.running || controller.hasModel))
                                        root.editingPointIndex = pointRow.index
                                }
                                Keys.onSpacePressed: {
                                    pointList.currentIndex = pointRow.index
                                    root.editingPointIndex = -1
                                }
                            }
                            Label {
                                anchors.centerIn: parent
                                width: parent.width - 32
                                visible: pointList.count === 0
                                text: !controller.hasModel ? qsTr("请先加载 SCD、ICD 或 CID 模型")
                                    : controller.pointCount === 0 ? qsTr("当前 IED 中没有可归类的四遥数据") : qsTr("当前分类或搜索条件下没有数据")
                                color: Theme.mutedText
                                font.pixelSize: Theme.fontBody
                                horizontalAlignment: Text.AlignHCenter
                                wrapMode: Text.WordWrap
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Layout.leftMargin: 12
                            Layout.rightMargin: 12
                            Layout.preferredHeight: 34
                            Label {
                                Layout.fillWidth: true
                                text: qsTr("显示 %1 / %2 项 · %3").arg(controller.visiblePointCount).arg(controller.pointCount)
                                    .arg(controller.category < 2 ? qsTr("双击修改模拟值，未启动时为预设") : qsTr("由 MMS 客户端请求更新"))
                                color: Theme.mutedText
                                font.pixelSize: Theme.fontSmall
                                elide: Text.ElideRight
                            }
                            Label { text: qsTr("Enter 确认 · Esc 取消"); visible: root.editingPointIndex >= 0; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                            AppButton {
                                objectName: "btn_61850_server_reportstates"
                                text: qsTr("报告状态")
                                compact: true
                                subtle: true
                                enabled: controller.hasModel
                                onClicked: reportStateDialog.open()
                            }
                            AppButton {
                                objectName: "btn_61850_server_reportevents"
                                text: qsTr("报告事件")
                                compact: true
                                subtle: true
                                ToolTip.visible: hovered
                                ToolTip.delay: 400
                                ToolTip.text: qsTr("显示所有 IED 的报告事件，并重置事件和来源筛选")
                                onClicked: {
                                    controller.logController.resetEventFilters()
                                    controller.logController.eventAnomaliesOnly = false
                                    controller.logController.eventCategoryFilter = "report"
                                    serverLog.currentTab = 0
                                }
                            }
                        }
                    }
                }
                }
                Panel {
                    id: detailPanel
                    objectName: "panel_61850_server_pointdetails"
                    visible: root.pointDetailsVisible
                    Layout.preferredWidth: 278
                    Layout.minimumWidth: 250
                    Layout.maximumWidth: 330
                    Layout.fillHeight: true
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
                                onClicked: root.pointDetailsVisible = false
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
                                Label {
                                    objectName: "lbl_61850_server_pointreference"
                                    Layout.fillWidth: true
                                    text: pointList.currentItem ? pointList.currentItem.pointReference : qsTr("请选择点位")
                                    color: pointList.currentItem ? Theme.accentDark : Theme.mutedText
                                    font.pixelSize: Theme.fontSmall
                                    font.family: "Consolas"
                                    wrapMode: Text.WrapAnywhere
                                }
                                Iec61850PropertyTable {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 30 + rows.length * 28
                                    rows: pointList.currentItem ? [
                                        [qsTr("描述"), pointList.currentItem.pointName || "—"],
                                        [qsTr("访问点"), pointList.currentItem.accessPoint || "—"],
                                        ["FC", pointList.currentItem.functionalConstraint || "—"],
                                        ["CDC", pointList.currentItem.commonDataClass || "—"],
                                        [qsTr("数据类型"), pointList.currentItem.basicType || "—"],
                                        [qsTr("单位"), pointList.currentItem.unit || "—"],
                                        [qsTr("当前值"), pointList.currentItem.pointValue || "—"],
                                        [qsTr("预设值"), pointList.currentItem.hasPreset ? (pointList.currentItem.presetValue || "—") : "—"],
                                        [qsTr("读取状态"), pointList.currentItem.qualityText || "—"],
                                        [qsTr("本地观测时间"), pointList.currentItem.updatedTime || "—"],
                                        [qsTr("属性"), pointList.currentItem.attributeText || "—"]
                                    ] : []
                                }
                            }
                        }
                    }
                }
            }

            CommunicationLogPanel {
                id: serverLog
                expandedHeight: 260
                expandedMinimumHeight: 210
                logController: controller.logController
                detailsExpanded: false
            }
        }

    }
}
