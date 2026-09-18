import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services
import PowerComm.IEC104

Item {
    id: root
    readonly property alias controller: controller
    readonly property var columnFractions: [0.06, 0.11, 0.10, 0.23, 0.18, 0.12, 0.20]

    Iec104ServerController { id: controller }
    Iec104PointImportDialog {
        id: importDialog
        targetController: controller
        serverSide: true
        onClosed: {
            if (!controller.importing)
                startAfterImport = false
        }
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
            controller.start(addressField.text, portField.text,
                             caField.text, maximumField.text)
        }
    }
    AppDialog {
        id: stopDialog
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

            ColumnLayout {
                SplitView.fillHeight: true
                SplitView.minimumHeight: 320
                spacing: 8
                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 10
                    Panel {
                        Layout.preferredWidth: 260
                        Layout.fillHeight: true
                        contentPadding: 12
                        ScrollView {
                            anchors.fill: parent
                            contentWidth: availableWidth
                            clip: true
                            ColumnLayout {
                                width: parent.width
                                spacing: 7
                                RowLayout {
                                    Layout.fillWidth: true
                                    Label { text: qsTr("监听参数"); color: Theme.primaryText; font.pixelSize: Theme.fontSection; font.weight: Font.Bold }
                                    Item { Layout.fillWidth: true }
                                    AppButton {
                                        text: qsTr("保存配置")
                                        iconName: "save"
                                        compact: true
                                        enabled: !controller.running && !controller.busy
                                        onClicked: controller.saveConfiguration(addressField.text, portField.text, caField.text, maximumField.text)
                                    }
                                }
                                FormField {
                                    id: addressField
                                    objectName: "le_104srv_address"
                                    Layout.fillWidth: true
                                    label: qsTr("监听 IP")
                                    text: controller.listenAddress
                                    enabled: !controller.running && !controller.busy
                                }
                                FormField {
                                    id: portField
                                    objectName: "le_104srv_port"
                                    Layout.fillWidth: true
                                    label: qsTr("端口")
                                    text: String(controller.listenPort)
                                    enabled: addressField.enabled
                                }
                                FormField {
                                    id: caField
                                    objectName: "le_104srv_ca"
                                    Layout.fillWidth: true
                                    label: qsTr("公共地址 CA")
                                    text: String(controller.commonAddress)
                                    enabled: addressField.enabled
                                }
                                FormField {
                                    id: maximumField
                                    objectName: "le_104srv_maximum"
                                    Layout.fillWidth: true
                                    label: qsTr("最大客户端")
                                    text: String(controller.maximumClients)
                                    enabled: addressField.enabled
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    AppButton {
                                        objectName: "btn_104srv_listen"
                                        Layout.fillWidth: true
                                        primary: !controller.running
                                        text: controller.busy ? controller.stateText : controller.running ? qsTr("停止监听") : qsTr("启动监听")
                                        enabled: !controller.busy && !controller.importing
                                        onClicked: {
                                            if (controller.running) stopDialog.open()
                                            else if (controller.pointCount === 0) {
                                                importDialog.startAfterImport = true
                                                importDialog.open()
                                            } else {
                                                controller.start(addressField.text, portField.text,
                                                                 caField.text, maximumField.text)
                                            }
                                        }
                                    }
                                }
                                Label {
                                    Layout.fillWidth: true
                                    visible: controller.errorText.length > 0
                                    text: controller.errorText
                                    wrapMode: Text.Wrap
                                    color: Theme.danger
                                    font.pixelSize: Theme.fontSmall
                                }
                                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.divider }
                                Label { text: qsTr("响应设置"); font.pixelSize: Theme.fontBody; font.bold: true; color: Theme.primaryText }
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
                                Label {
                                    Layout.fillWidth: true
                                    text: qsTr("关闭时返回否定确认；对时应答不修改本机时间。")
                                    wrapMode: Text.Wrap
                                    color: Theme.secondaryText
                                    font.pixelSize: Theme.fontSmall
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
                                    text: qsTr("数据点 %1").arg(controller.pointCount)
                                    color: Theme.primaryText
                                    font.pixelSize: Theme.fontSection
                                    font.weight: Font.DemiBold
                                }
                                Item { Layout.fillWidth: true }
                                Rectangle {
                                    implicitWidth: serverStatusText.implicitWidth + 32
                                    implicitHeight: 28
                                    radius: 14
                                    color: controller.running ? Theme.successSoft
                                        : controller.busy ? Theme.orangeSoft : Theme.surfaceMuted
                                    border.color: controller.running ? Theme.successBorder
                                        : controller.busy ? Theme.warningBorder : Theme.border

                                    RowLayout {
                                        anchors.centerIn: parent
                                        spacing: 6
                                        Rectangle {
                                            Layout.preferredWidth: 8
                                            Layout.preferredHeight: 8
                                            radius: 4
                                            color: controller.running ? Theme.success
                                                : controller.busy ? Theme.orange : Theme.mutedText
                                        }
                                        Label {
                                            id: serverStatusText
                                            text: qsTr("%1 · %2 个连接").arg(controller.stateText).arg(controller.clientCount)
                                            color: controller.running ? Theme.success
                                                : controller.busy ? Theme.orange : Theme.secondaryText
                                            font.pixelSize: Theme.fontSmall
                                            font.weight: Font.DemiBold
                                        }
                                    }
                                }
                                Item { Layout.fillWidth: true }
                                SectionTabs {
                                    objectName: "tab_104srv_data_type"
                                    translationContext: "Iec104ServerPage"
                                    titles: [QT_TR_NOOP("遥信"), QT_TR_NOOP("遥测"),
                                             QT_TR_NOOP("遥控"), QT_TR_NOOP("遥调")]
                                    // 过滤类型 0 = 全部、1..4 = 四遥；
                                    // 页签索引从 0 开始对应遥信。
                                    onCurrentIndexChanged: controller.filterPoints(
                                        "", currentIndex >= 0 ? currentIndex + 1 : 0)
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
                                            labels: [qsTr("选择"), "IOA", qsTr("类型"), qsTr("名称"), qsTr("当前值"), qsTr("质量"), qsTr("提交时间")]
                                            defaultFractions: root.columnFractions
                                            minimumColumnWidths: [48, 60, 60, 90, 72, 64, 90]
                                            filterEnabledColumns: [false, true, true, true, true, true, true]
                                            headerObjectNamePrefix: "header_104srv_points_"
                                            filterObjectNamePrefix: "le_104srv_pointfilter_"
                                            filterPlaceholder: qsTr("过滤")
                                            filterAccessibleName: qsTr("按%1过滤")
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
                                            // 记录用户右键命中的点表行与列，
                                            // "复制内容"只复制该单元格。
                                            property var rightClickedItem: null
                                            property int rightClickedColumn: -1
                                            ScrollBar.vertical: AppScrollBar {}
                                            // 第 0 列是选择框，没有可复制文本，
                                            // 数据列从第 1 列开始。
                                            function rowText(row) {
                                                if (!row)
                                                    return ""
                                                const typeText = row.pointType === 1 ? qsTr("遥信")
                                                    : row.pointType === 2 ? qsTr("遥测")
                                                    : row.pointType === 3 ? qsTr("遥控")
                                                    : qsTr("遥调")
                                                const valueWithUnit = row.unit.length > 0
                                                    ? row.displayValue + " " + row.unit
                                                    : row.displayValue
                                                return [String(row.ioa), typeText,
                                                        row.pointName, valueWithUnit,
                                                        row.qualityText,
                                                        row.submittedTime].join("\t")
                                            }
                                            function cellText(row, col) {
                                                if (!row || col < 1)
                                                    return ""
                                                const cells = rowText(row).split("\t")
                                                return col - 1 < cells.length ? cells[col - 1] : ""
                                            }
                                            TapHandler {
                                                acceptedButtons: Qt.RightButton
                                                onTapped: (eventPoint, button) => {
                                                    const rowIdx = pointView.indexAt(eventPoint.position.x,
                                                                                      eventPoint.position.y)
                                                    pointView.rightClickedItem = rowIdx >= 0
                                                        ? pointView.itemAtIndex(rowIdx) : null
                                                    pointView.rightClickedColumn = pointHeader.columnAt(
                                                        eventPoint.position.x, pointView.width)
                                                    pointContextMenu.parent = pointView
                                                    const y = Math.min(eventPoint.position.y,
                                                                       pointView.height - pointContextMenu.implicitHeight)
                                                    const x = Math.min(eventPoint.position.x,
                                                                       pointView.width - pointContextMenu.implicitWidth)
                                                    pointContextMenu.popup(Math.max(0, x), Math.max(0, y))
                                                }
                                            }
                                            AppMenu {
                                                id: pointContextMenu
                                                AppMenuItem {
                                                    text: qsTr("复制内容")
                                                    iconName: "copy"
                                                    enabled: pointView.rightClickedItem !== null
                                                        && pointView.rightClickedColumn >= 1
                                                    onTriggered: controller.copyToClipboard(
                                                        pointView.cellText(pointView.rightClickedItem,
                                                                           pointView.rightClickedColumn))
                                                }
                                                AppMenuItem {
                                                    text: qsTr("复制整行")
                                                    iconName: "copy"
                                                    enabled: pointView.rightClickedItem !== null
                                                    onTriggered: controller.copyToClipboard(
                                                        pointView.rowText(pointView.rightClickedItem))
                                                }
                                                MenuSeparator {}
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
                                                required property int pointType
                                                required property string pointName
                                                required property string pointValue
                                                required property string unit
                                                required property string qualityText
                                                required property bool qualityGood
                                                required property bool pointSelected
                                                required property bool pending
                                                required property string submittedTime
                                                readonly property string displayValue: pointType === 1
                                                    || pointType === 3
                                                    ? (pointValue === "1" ? qsTr("合") : qsTr("分"))
                                                    : pointValue
                                                width: pointView.width
                                                height: Theme.tableRowHeight
                                                color: pointSelected ? Theme.accentSoft : index % 2 ? Theme.tableZebra : Theme.surface
                                                Row {
                                                    anchors.fill: parent
                                                    AppCheckBox {
                                                        objectName: "chk_104srv_pointselect"
                                                        width: pointHeader.columnWidth(0, pointView.width)
                                                        height: parent.height
                                                        checked: pointSelected
                                                        onToggled: controller.selectPoint(ioa, checked)
                                                        Accessible.name: qsTr("选择 IOA %1").arg(ioa)
                                                    }
                                                    Repeater {
                                                        model: [String(ioa), pointType === 1 ? qsTr("遥信") : pointType === 2 ? qsTr("遥测") : pointType === 3 ? qsTr("遥控") : qsTr("遥调"), pointName,
                                                                displayValue + (unit.length ? " " + unit : "") + (pending ? " *" : ""),
                                                                qualityText, submittedTime]
                                                        Label {
                                                            required property int index
                                                            required property string modelData
                                                            width: pointHeader.columnWidth(index + 1, pointView.width)
                                                            height: Theme.tableRowHeight
                                                            leftPadding: 8
                                                            text: modelData
                                                            elide: Text.ElideRight
                                                            verticalAlignment: Text.AlignVCenter
                                                            color: index === 4 ? (pointRow.qualityGood ? Theme.success : Theme.orange) : Theme.secondaryText
                                                            font.pixelSize: Theme.fontSmall
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                }
                                Label {
                                    anchors.centerIn: parent
                                    visible: controller.visiblePointCount === 0
                                    text: controller.pointCount === 0 ? qsTr("请先导入点表") : qsTr("没有符合筛选条件的数据")
                                    color: Theme.secondaryText
                                    font.pixelSize: Theme.fontBody
                                }
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                Layout.margins: 10
                                AppButton { text: qsTr("全选"); compact: true; onClicked: controller.selectVisible(true) }
                                AppButton { text: qsTr("取消选择"); compact: true; onClicked: controller.selectVisible(false) }
                                Label { text: qsTr("已选 %1").arg(controller.selectedCount); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                                Item { Layout.fillWidth: true }
                                Label { text: qsTr("接收：%1 APDU    发送：%2 APDU").arg(controller.receiveCount).arg(controller.sendCount); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                                Item { Layout.fillWidth: true }
                                AppComboBox {
                                    id: targetField
                                    Layout.preferredWidth: 170
                                    model: controller.sendTargets
                                    translationContext: "Iec104ServerSessionModel"
                                    textRole: "text"
                                    valueRole: "key"
                                    enabled: controller.activeClientCount > 0 && !controller.sending
                                }
                                AppButton {
                                    objectName: "btn_104srv_send"
                                    primary: true
                                    text: controller.sending ? qsTr("提交中…") : qsTr("上送选中")
                                    enabled: controller.running && controller.activeClientCount > 0 && controller.selectedCount > 0 && !controller.sending
                                    onClicked: controller.sendSelected(String(targetField.currentValue))
                                }
                            }

                        }
                        Iec104ServerCommandDrawer {
                            anchors.top: parent.top
                            anchors.bottom: parent.bottom
                            controller: controller
                        }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    visible: controller.statusText.length > 0
                    Label { Layout.fillWidth: true; text: controller.statusText; elide: Text.ElideRight; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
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
