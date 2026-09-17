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
        return controller.requestClose()
    }

    readonly property bool connected: controller.connected
    property alias autoRefresh: controller.autoRefresh
    property int selectedDataIndex: 0
    property int selectedReportIndex: 0
    readonly property string currentIedName: controller.currentIedName.length > 0
        ? controller.currentIedName : qsTr("未选择 IED")
    readonly property string currentIedAddress: controller.currentIedAddress
    readonly property var selectedPointDetails: {
        const visibleCount = controller.visiblePointCount
        return visibleCount > 0 ? controller.pointDetails(selectedDataIndex) : ({})
    }
    readonly property var categoryLabels: [qsTr("遥信"), qsTr("遥测"), qsTr("遥控"), qsTr("遥调")]
    readonly property var fullModelRows: controller.modelTreeRows
    property bool reportsVisible: false

    function selectIed(index) {
        if (!controller.selectIed(index))
            return
        selectedDataIndex = 0
        addressField.text = controller.currentIedAddress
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

    Iec61850ClientController {
        id: controller
    }

    FileDialog {
        id: modelFileDialog
        title: qsTr("选择 IEC 61850 工程模型")
        nameFilters: [qsTr("SCL 模型 (*.scd *.icd *.cid)"), qsTr("所有文件 (*)")]
        onAccepted: controller.openModel(selectedFile)
    }


    component SummaryChip: Rectangle {
        required property string label
        required property string value
        property color tone: Theme.accent
        implicitWidth: chipRow.implicitWidth + 20
        implicitHeight: 30
        radius: 15
        color: Qt.alpha(tone, 0.09)
        border.color: Qt.alpha(tone, 0.2)
        RowLayout {
            id: chipRow
            anchors.centerIn: parent
            spacing: 5
            Label { text: parent.parent.label; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
            Label { text: parent.parent.value; color: parent.parent.tone; font.pixelSize: Theme.fontBody; font.weight: Font.Bold }
        }
    }

    component WorkspaceNavigation: RowLayout {
        property string selectorObjectName
        property string reportButtonObjectName
        spacing: 6

        AppButton {
            objectName: parent.reportButtonObjectName
            text: qsTr("报告订阅  %1").arg(controller.reportCount)
            iconName: "document"
            compact: true
            primary: root.reportsVisible
            subtle: !root.reportsVisible
            onClicked: root.toggleReports()
        }
        Iec61850CategorySelector {
            objectName: parent.selectorObjectName
            labels: root.categoryLabels
            counts: controller.categoryCounts
            category: controller.category
            onCategorySelected: category => root.selectCategory(category)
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
        id: operateDialog
        objectName: "dlg_61850_client_operate"
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: 460
        title: qsTr("确认执行遥控")
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        contentItem: ColumnLayout {
            spacing: 10
            Label {
                Layout.fillWidth: true
                text: qsTr("将通过 IEC 61850 Control 服务执行所选遥控。")
                color: Theme.primaryText
                font.weight: Font.DemiBold
            }
            Iec61850PropertyTable {
                Layout.fillWidth: true
                Layout.preferredHeight: 150
                firstHeader: qsTr("参数")
                secondHeader: qsTr("值")
                rows: [
                    [qsTr("控制对象"), root.selectedPointDetails.reference || "—"],
                    [qsTr("描述"), root.selectedPointDetails.description || "—"],
                    [qsTr("控制值"), qsTr("分闸 off")],
                    [qsTr("控制模式"), qsTr("按在线模型自动选择 Direct / SBO / SBOw")],
                    [qsTr("操作员"), "Engineer / Local"]
                ]
            }
        }
        onAccepted: controller.operatePoint(root.selectedDataIndex,
                                            controlValueBox.currentIndex === 1, false,
                                            controlEncodingBox.currentIndex - 1)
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

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 8

        Panel {
            Layout.fillWidth: true
            Layout.preferredHeight: 58
            contentPadding: 10
            RowLayout {
                anchors.fill: parent
                spacing: 9

                Label { text: qsTr("远端 IED"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                AppTextField {
                    id: addressField
                    objectName: "le_61850_client_address"
                    Layout.preferredWidth: 154
                    text: root.currentIedAddress
                    enabled: !root.connected && !controller.connecting && !controller.loading
                }
                Label { text: qsTr("端口"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                AppTextField {
                    id: portField
                    Layout.preferredWidth: 72
                    text: "102"
                    enabled: !root.connected && !controller.connecting && !controller.loading
                    validator: IntValidator { bottom: 1; top: 65535 }
                }
                Label { text: qsTr("本地网卡"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                AppComboBox {
                    id: localAddressBox
                    objectName: "cmb_61850_client_localaddress"
                    Layout.preferredWidth: 202
                    model: controller.localAddressOptions
                    translationContext: "Iec61850ClientController"
                    enabled: !root.connected && !controller.connecting && !controller.loading
                }
                AppButton {
                    text: controller.hasModel ? controller.fileName : qsTr("加载工程模型…")
                    iconName: "folder"
                    compact: true
                    subtle: true
                    enabled: !root.connected && !controller.connecting && !controller.loading
                    onClicked: modelFileDialog.open()
                }
                Item { Layout.fillWidth: true }
                Rectangle {
                    implicitWidth: connectionStatus.implicitWidth + 36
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
                            text: root.connected ? qsTr("%1 · 已关联").arg(root.currentIedName)
                                                 : controller.stateText
                            color: root.connected ? Theme.success : Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                            font.weight: Font.DemiBold
                        }
                    }
                }
                SummaryChip { label: qsTr("模型对象"); value: String(controller.pointCount); tone: Theme.accent }
                SummaryChip { label: qsTr("IED"); value: String(controller.iedCount); tone: Theme.purple }
                AppButton {
                    objectName: "btn_61850_client_connect"
                    text: root.connected ? qsTr("断开连接")
                        : controller.connecting ? qsTr("取消连接") : qsTr("连接 IED")
                    iconName: root.connected || controller.connecting ? "stop" : "play"
                    primary: !root.connected && !controller.connecting
                    compact: true
                    accentColor: root.connected || controller.connecting
                        ? Theme.danger : Theme.accent
                    onClicked: {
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
            visible: controller.errorText.length > 0 || controller.statusText.length > 0
            Layout.fillWidth: true
            Layout.preferredHeight: visible ? 36 : 0
            radius: Theme.radiusSmall
            color: controller.errorText.length > 0 ? Theme.dangerSoft : Theme.surfaceBlue
            border.color: controller.errorText.length > 0 ? Theme.danger : Theme.border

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
                SplitView.minimumHeight: 360
                spacing: 10

                Panel {
                    Layout.preferredWidth: 265
                    Layout.minimumWidth: 220
                    Layout.maximumWidth: 340
                    Layout.fillHeight: true
                    contentPadding: 0

                    Iec61850IedTree {
                        objectName: "tree_61850_client_ieds"
                        anchors.fill: parent
                        iedModel: controller.iedModel
                        title: qsTr("IED 列表")
                        statusText: qsTr("%1 个").arg(controller.iedCount)
                        fileName: controller.fileName || qsTr("尚未加载 SCD / ICD / CID")
                        currentIedName: root.currentIedName
                        iedCount: controller.iedCount
                        hasModel: controller.hasModel
                        interactionEnabled: !controller.busy
                            && !controller.connected && !controller.connecting
                        viewMode: "client"
                        clientConnected: controller.connected
                        clientConnecting: controller.connecting
                        showFullModelAction: true
                        searchObjectName: "le_61850_client_iedsearch"
                        listObjectName: "lsv_61850_client_ieds"
                        searchPlaceholder: qsTr("搜索 IED 名称或描述…")
                        emptyText: qsTr("加载模型后在这里选择要连接的 IED")
                        noMatchText: qsTr("没有匹配的 IED")
                        footerText: qsTr("已选择 %1").arg(root.currentIedName)
                        fullModelActionText: qsTr("查看完整模型")
                        fullModelActionObjectName: "btn_61850_client_fullmodel"
                        onSearchTextEdited: text => controller.setIedSearchText(text)
                        onIedActivated: row => root.selectIed(row)
                        onFullModelRequested: fullModelDialog.open()
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 0

                    StackLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        currentIndex: root.reportsVisible ? 1
                            : [0, 0, 2, 3][controller.category]

                        RowLayout {
                            spacing: 10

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
                                            text: controller.category === 0
                                                ? qsTr("%1 · 遥信数据  ·  %2 项").arg(root.currentIedName).arg(controller.visiblePointCount)
                                                : qsTr("%1 · 遥测数据  ·  %2 项").arg(root.currentIedName).arg(controller.visiblePointCount)
                                            color: Theme.primaryText
                                            font.pixelSize: Theme.fontSection
                                            font.weight: Font.Bold
                                        }
                                        WorkspaceNavigation {
                                            selectorObjectName: "cmb_61850_client_category"
                                            reportButtonObjectName: "btn_61850_client_reports"
                                        }
                                    }
                                    Iec61850ResizableHeader {
                                        id: dataHeader
                                        objectName: "header_61850_client_points"
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: Theme.tableHeaderHeight + 31
                                        labels: [qsTr("描述"), qsTr("对象引用"), "FC", "CDC", qsTr("当前值"), qsTr("质量"), qsTr("更新时间")]
                                        defaultFractions: [0.20, 0.30, 0.07, 0.08, 0.13, 0.10, 0.12]
                                        minimumColumnWidths: [80, 130, 44, 48, 76, 58, 72]
                                        headerObjectNamePrefix: "header_61850_client_points_"
                                        filterObjectNamePrefix: "le_61850_client_pointfilter_"
                                        filterPlaceholder: qsTr("过滤")
                                        filterAccessibleName: qsTr("按%1过滤")
                                        onFilterTextEdited: (column, text) =>
                                            controller.setPointColumnFilter(column, text)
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
                                        delegate: Rectangle {
                                            required property int index
                                            required property string pointName
                                            required property string pointReference
                                            required property string functionalConstraint
                                            required property string commonDataClass
                                            required property string basicType
                                            required property string pointValue
                                            required property string qualityText
                                            required property string updatedTime
                                            readonly property var cells: [pointName, pointReference,
                                                functionalConstraint, commonDataClass, pointValue,
                                                qualityText, updatedTime]
                                            width: dataList.width
                                            height: Theme.tableRowHeight
                                            color: index === root.selectedDataIndex ? Theme.accentSoft
                                                : index % 2 ? Theme.tableZebra : Theme.surface
                                            border.color: Theme.divider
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
                                                        text: index === 5 ? "●  " + modelData : modelData
                                                        color: index === 5
                                                            ? (modelData === qsTr("良好") ? Theme.success : Theme.mutedText)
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
                                                onClicked: root.selectedDataIndex = index
                                            }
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
                                            enabled: root.connected && controller.visiblePointCount > 0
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
                                            onToggled: root.autoRefresh = checked
                                        }
                                        Label { text: qsTr("自动刷新 · 1 s"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                                        Item { Layout.fillWidth: true }
                                        Label { text: qsTr("共 %1 项").arg(controller.visiblePointCount); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                                    }
                                }
                            }

                            Panel {
                                Layout.preferredWidth: 278
                                Layout.minimumWidth: 250
                                Layout.maximumWidth: 330
                                Layout.fillHeight: true
                                contentPadding: 12

                                ColumnLayout {
                                    anchors.fill: parent
                                    spacing: 10
                                    Label {
                                        text: qsTr("对象详情")
                                        color: Theme.primaryText
                                        font.pixelSize: Theme.fontSection
                                        font.weight: Font.Bold
                                    }
                                    Label {
                                        Layout.fillWidth: true
                                        text: dataList.currentItem ? dataList.currentItem.pointReference : "—"
                                        color: Theme.accentDark
                                        font.pixelSize: Theme.fontSmall
                                        font.family: "Consolas"
                                        wrapMode: Text.WrapAnywhere
                                    }
                                    Iec61850PropertyTable {
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 202
                                        rows: dataList.currentItem ? [
                                            ["Functional constraint", dataList.currentItem.functionalConstraint],
                                            ["Common data class", dataList.currentItem.commonDataClass],
                                            ["Basic type", dataList.currentItem.basicType],
                                            ["Description", dataList.currentItem.pointName],
                                            ["Quality", dataList.currentItem.qualityText],
                                            ["Timestamp", dataList.currentItem.updatedTime]
                                        ] : []
                                    }
                                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.divider }
                                    Label {
                                        text: qsTr("读取策略")
                                        color: Theme.primaryText
                                        font.pixelSize: Theme.fontBody
                                        font.weight: Font.DemiBold
                                    }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        AppComboBox { Layout.fillWidth: true; model: [qsTr("每 1 秒"), qsTr("每 5 秒"), qsTr("仅手动读取")] }
                                        AppButton {
                                            text: qsTr("立即读取")
                                            primary: true
                                            compact: true
                                            enabled: root.connected && controller.visiblePointCount > 0
                                                && !controller.busy
                                            onClicked: controller.readPoint(root.selectedDataIndex)
                                        }
                                    }
                                    Rectangle {
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 58
                                        radius: Theme.radiusSmall
                                        color: Theme.surfaceBlue
                                        border.color: Theme.border
                                        Label {
                                            anchors.fill: parent
                                            anchors.margins: 9
                                            text: qsTr("遥信与遥测保持只读；遥控、遥调操作在对应分类内完成并二次确认。")
                                            color: Theme.secondaryText
                                            font.pixelSize: 10
                                            wrapMode: Text.WordWrap
                                        }
                                    }
                                    Item { Layout.fillHeight: true }
                                }
                            }
                        }

                        Panel {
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
                                        text: qsTr("%1 · 报告控制块  ·  %2 项").arg(root.currentIedName).arg(controller.reportCount)
                                        color: Theme.primaryText
                                        font.pixelSize: Theme.fontSection
                                        font.weight: Font.Bold
                                    }
                                    WorkspaceNavigation {}
                                    AppButton {
                                        text: qsTr("启用所选")
                                        iconName: "play"
                                        primary: true
                                        compact: true
                                        enabled: root.connected && reportList.currentItem
                                            && !reportList.currentItem.subscribed && !controller.busy
                                        onClicked: controller.setReportEnabled(root.selectedReportIndex, true)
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
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    model: controller.reportModel
                                    currentIndex: root.selectedReportIndex
                                    clip: true
                                    delegate: Rectangle {
                                        required property int index
                                        required property string rcb
                                        required property string kind
                                        required property string dataset
                                        required property string trigger
                                        required property string state
                                        required property bool subscribed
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
                                                    leftPadding: 9
                                                    rightPadding: 5
                                                    text: index === 4 ? "●  " + modelData : modelData
                                                    color: index === 4
                                                        ? (modelData === qsTr("已订阅") ? Theme.success : Theme.mutedText)
                                                        : Theme.secondaryText
                                                    font.pixelSize: Theme.fontSmall
                                                    verticalAlignment: Text.AlignVCenter
                                                    elide: Text.ElideRight
                                                }
                                            }
                                        }
                                        MouseArea {
                                            anchors.fill: parent
                                            onClicked: root.selectedReportIndex = index
                                        }
                                    }
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    Layout.margins: 12
                                    Label {
                                        Layout.fillWidth: true
                                        text: reportList.currentItem
                                            ? qsTr("选中 %1 · %2").arg(reportList.currentItem.rcb).arg(reportList.currentItem.state)
                                            : qsTr("当前 IED 没有报告控制块")
                                        color: Theme.secondaryText
                                        font.pixelSize: Theme.fontSmall
                                    }
                                    AppButton {
                                        objectName: "btn_61850_client_subscribe"
                                        text: reportList.currentItem && reportList.currentItem.subscribed
                                            ? qsTr("取消订阅") : qsTr("启用订阅")
                                        compact: true
                                        primary: !(reportList.currentItem && reportList.currentItem.subscribed)
                                        enabled: root.connected && reportList.currentItem && !controller.busy
                                        onClicked: controller.setReportEnabled(root.selectedReportIndex,
                                            !(reportList.currentItem && reportList.currentItem.subscribed))
                                    }
                                    AppButton {
                                        text: qsTr("完整性扫描 GI")
                                        iconName: "refresh"
                                        compact: true
                                        enabled: root.connected && reportList.currentItem
                                            && reportList.currentItem.subscribed && !controller.busy
                                        onClicked: controller.triggerGeneralInterrogation(root.selectedReportIndex)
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
                                    RowLayout {
                                        Layout.fillWidth: true
                                        Label {
                                            Layout.fillWidth: true
                                            text: qsTr("控制对象")
                                            color: Theme.primaryText
                                            font.pixelSize: Theme.fontSection
                                            font.weight: Font.Bold
                                        }
                                        WorkspaceNavigation {}
                                    }
                                    AppComboBox {
                                        Layout.fillWidth: true
                                        model: controller.visiblePointOptions
                                        onCurrentIndexChanged: root.selectedDataIndex = Math.max(0, currentIndex)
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
                                    Item { Layout.fillHeight: true }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        Item { Layout.fillWidth: true }
                                        AppButton {
                                            text: qsTr("仅选择 Select")
                                            compact: true
                                            subtle: true
                                            enabled: root.connected && controller.visiblePointCount > 0 && !controller.busy
                                            onClicked: controller.operatePoint(root.selectedDataIndex,
                                                controlValueBox.currentIndex === 1, true,
                                                controlEncodingBox.currentIndex - 1)
                                        }
                                        AppButton {
                                            objectName: "btn_61850_client_operate"
                                            text: qsTr("选择并执行")
                                            iconName: "play"
                                            primary: true
                                            compact: true
                                            enabled: root.connected && controller.visiblePointCount > 0 && !controller.busy
                                            onClicked: operateDialog.open()
                                        }
                                    }
                                }
                            }
                            Panel {
                                Layout.preferredWidth: 320
                                Layout.fillHeight: true
                                contentPadding: 14
                                ColumnLayout {
                                    anchors.fill: parent
                                    spacing: 10
                                    Label { text: qsTr("执行时序"); color: Theme.primaryText; font.pixelSize: Theme.fontSection; font.weight: Font.Bold }
                                    Repeater {
                                        model: [
                                            ["1", qsTr("Select 选择"), qsTr("设备返回 success")],
                                            ["2", qsTr("Operate 执行"), qsTr("等待用户确认")],
                                            ["3", qsTr("终态验证"), qsTr("监听 Pos.stVal 报告")]
                                        ]
                                        RowLayout {
                                            required property int index
                                            required property var modelData
                                            Layout.fillWidth: true
                                            spacing: 9
                                            Rectangle {
                                                Layout.preferredWidth: 25
                                                Layout.preferredHeight: 25
                                                radius: 13
                                                color: index === 0 ? Theme.successSoft : Theme.accentSoft
                                                Label { anchors.centerIn: parent; text: modelData[0]; color: index === 0 ? Theme.success : Theme.accent; font.weight: Font.Bold; font.pixelSize: 11 }
                                            }
                                            ColumnLayout {
                                                Layout.fillWidth: true
                                                spacing: 1
                                                Label { text: modelData[1]; color: Theme.primaryText; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold }
                                                Label { text: modelData[2]; color: Theme.mutedText; font.pixelSize: 10 }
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
                                    RowLayout {
                                        Layout.fillWidth: true
                                        Label {
                                            Layout.fillWidth: true
                                            text: qsTr("遥调对象")
                                            color: Theme.primaryText
                                            font.pixelSize: Theme.fontSection
                                            font.weight: Font.Bold
                                        }
                                        WorkspaceNavigation {}
                                    }
                                    AppComboBox {
                                        Layout.fillWidth: true
                                        model: controller.visiblePointOptions
                                        onCurrentIndexChanged: root.selectedDataIndex = Math.max(0, currentIndex)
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
                                                Layout.fillWidth: true
                                                text: "0"
                                                validator: DoubleValidator { decimals: 6 }
                                            }
                                        }
                                        ColumnLayout {
                                            Layout.preferredWidth: 128
                                            Label { text: qsTr("步长"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                                            AppComboBox { Layout.fillWidth: true; model: ["0.1 MW", "0.5 MW", "1.0 MW"] }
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
                                            enabled: root.connected && controller.visiblePointCount > 0 && !controller.busy
                                            onClicked: adjustDialog.open()
                                        }
                                    }
                                }
                            }

                            Panel {
                                Layout.preferredWidth: 320
                                Layout.fillHeight: true
                                contentPadding: 14

                                ColumnLayout {
                                    anchors.fill: parent
                                    spacing: 10
                                    Label { text: qsTr("遥调执行时序"); color: Theme.primaryText; font.pixelSize: Theme.fontSection; font.weight: Font.Bold }
                                    Repeater {
                                        model: [
                                            ["1", qsTr("约束检查"), qsTr("范围与权限均通过")],
                                            ["2", qsTr("SetPoint 写入"), qsTr("等待用户确认")],
                                            ["3", qsTr("回读验证"), qsTr("确认最终设点值")]
                                        ]
                                        RowLayout {
                                            required property int index
                                            required property var modelData
                                            Layout.fillWidth: true
                                            spacing: 9
                                            Rectangle {
                                                Layout.preferredWidth: 25
                                                Layout.preferredHeight: 25
                                                radius: 13
                                                color: index === 0 ? Theme.successSoft : Theme.purpleSoft
                                                Label { anchors.centerIn: parent; text: modelData[0]; color: index === 0 ? Theme.success : Theme.purple; font.weight: Font.Bold; font.pixelSize: 11 }
                                            }
                                            ColumnLayout {
                                                Layout.fillWidth: true
                                                spacing: 1
                                                Label { text: modelData[1]; color: Theme.primaryText; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold }
                                                Label { text: modelData[2]; color: Theme.mutedText; font.pixelSize: 10 }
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
                SplitView.preferredHeight: 260
                SplitView.minimumHeight: 210
                logController: controller.logController
                detailsExpanded: false
            }
        }
    }
}
