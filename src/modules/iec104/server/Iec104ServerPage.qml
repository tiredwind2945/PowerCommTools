import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools

Item {
    id: root
    readonly property alias controller: controller
    readonly property var columnFractions: [0.06, 0.11, 0.10, 0.23, 0.18, 0.12, 0.20]
    readonly property var controlColumnFractions: [0.14, 0.16, 0.34, 0.18, 0.18]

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
    Iec104ServerPointDialog { id: pointDialog; controller: root.controller }
    Iec104ServerControlDialog { id: controlDialog; controller: root.controller }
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
                                spacing: 10
                                RowLayout {
                                    Layout.fillWidth: true
                                    Label { text: qsTr("监听参数"); color: Theme.primaryText; font.pixelSize: Theme.fontSection; font.bold: true }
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
                                TabBar {
                                    id: dataTabs
                                    objectName: "tab_104srv_data"
                                    Layout.preferredWidth: 300
                                    background: Rectangle { color: Theme.surfaceMuted; radius: Theme.radiusSmall }
                                    TabButton {
                                        text: qsTr("数据点 %1").arg(controller.pointCount)
                                        font.pixelSize: Theme.fontSmall
                                        font.weight: dataTabs.currentIndex === 0 ? Font.DemiBold : Font.Normal
                                        palette.buttonText: dataTabs.currentIndex === 0 ? Theme.accent : Theme.secondaryText
                                    }
                                    TabButton {
                                        text: qsTr("控制映射 %1").arg(controller.controlCount)
                                        font.pixelSize: Theme.fontSmall
                                        font.weight: dataTabs.currentIndex === 1 ? Font.DemiBold : Font.Normal
                                        palette.buttonText: dataTabs.currentIndex === 1 ? Theme.accent : Theme.secondaryText
                                    }
                                }
                                Item { Layout.fillWidth: true }
                                Rectangle {
                                    implicitWidth: serverStatusText.implicitWidth + 32
                                    implicitHeight: 28
                                    radius: 14
                                    color: controller.running ? Theme.successSoft
                                        : controller.busy ? Theme.orangeSoft : Theme.surfaceMuted
                                    border.color: controller.running ? "#c9f3e4"
                                        : controller.busy ? "#ffd9b8" : Theme.border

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
                                AppButton {
                                    objectName: "btn_104srv_import"
                                    text: controller.importing ? qsTr("正在导入…") : qsTr("导入点表")
                                    compact: true
                                    enabled: !controller.running && !controller.busy && !controller.importing
                                    onClicked: {
                                        importDialog.startAfterImport = false
                                        importDialog.open()
                                    }
                                }
                                AppButton { objectName: "btn_104srv_add"; visible: dataTabs.currentIndex === 0; text: qsTr("新增点"); iconName: "plus"; modernIcons: true; compact: true; enabled: !controller.sending && !controller.importing; onClicked: pointDialog.openPoint({}) }
                                AppButton { objectName: "btn_104srv_edit"; visible: dataTabs.currentIndex === 0; text: qsTr("编辑"); compact: true; enabled: controller.selectedCount === 1 && !controller.sending && !controller.importing; onClicked: pointDialog.openPoint(controller.selectedPoint()) }
                                AppButton { objectName: "btn_104srv_control_add"; visible: dataTabs.currentIndex === 1; text: qsTr("新增映射"); iconName: "plus"; modernIcons: true; compact: true; enabled: !controller.running && !controller.busy && !controller.importing; onClicked: controlDialog.openControl({}) }
                                AppButton { objectName: "btn_104srv_control_edit"; visible: dataTabs.currentIndex === 1; text: qsTr("编辑映射"); compact: true; enabled: controlView.currentIndex >= 0 && !controller.running && !controller.busy && !controller.importing; onClicked: controlDialog.openControl(controller.controlAt(controlView.currentIndex)) }
                            }
                            RowLayout {
                                visible: dataTabs.currentIndex === 0
                                Layout.fillWidth: true
                                Layout.leftMargin: 12
                                Layout.rightMargin: 12
                                Layout.bottomMargin: 10
                                AppTextField {
                                    id: searchField
                                    objectName: "le_104srv_search"
                                    Layout.fillWidth: true
                                    placeholderText: qsTr("搜索 IOA、名称或值…")
                                    onTextEdited: controller.filterPoints(text, typeFilter.currentIndex)
                                }
                                AppComboBox {
                                    id: typeFilter
                                    translationContext: "Iec104ServerPage"
                                    model: [QT_TR_NOOP("全部数据"), QT_TR_NOOP("遥信"), QT_TR_NOOP("遥测")]
                                    onActivated: controller.filterPoints(searchField.text, currentIndex)
                                }
                            }
                            StackLayout {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                currentIndex: dataTabs.currentIndex
                                Item {
                                    ColumnLayout {
                                        anchors.fill: parent
                                        spacing: 0
                                        Row {
                                            Layout.fillWidth: true
                                            Layout.preferredHeight: Theme.tableHeaderHeight
                                            Repeater {
                                                model: [qsTr("选择"), "IOA", qsTr("类型"), qsTr("名称"), qsTr("当前值"), qsTr("质量"), qsTr("提交时间")]
                                                Rectangle {
                                                    required property int index
                                                    required property string modelData
                                                    width: dataPanel.width * root.columnFractions[index]
                                                    height: Theme.tableHeaderHeight
                                                    color: "#edf5ff"
                                                    Label { anchors.fill: parent; anchors.leftMargin: 8; text: modelData; verticalAlignment: Text.AlignVCenter; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold }
                                                }
                                            }
                                        }
                                        ListView {
                                            id: pointView
                                            objectName: "lsv_104srv_points"
                                            Layout.fillWidth: true
                                            Layout.fillHeight: true
                                            clip: true
                                            model: controller.pointModel
                                            ScrollBar.vertical: AppScrollBar {}
                                            delegate: Rectangle {
                                                id: pointRow
                                                required property int index
                                                required property int ioa
                                                required property int pointType
                                                required property string pointName
                                                required property string pointValue
                                                required property string unit
                                                required property int quality
                                                required property bool pointSelected
                                                required property bool pending
                                                required property string submittedTime
                                                width: pointView.width
                                                height: Theme.tableRowHeight
                                                color: pointSelected ? Theme.accentSoft : index % 2 ? "#fbfdff" : Theme.surface
                                                Row {
                                                    anchors.fill: parent
                                                    AppCheckBox {
                                                        width: dataPanel.width * root.columnFractions[0]
                                                        height: parent.height
                                                        checked: pointSelected
                                                        onToggled: controller.selectPoint(ioa, checked)
                                                        Accessible.name: qsTr("选择 IOA %1").arg(ioa)
                                                    }
                                                    Repeater {
                                                        model: [String(ioa), pointType === 1 ? qsTr("遥信") : qsTr("遥测"), pointName,
                                                                pointValue + (unit.length ? " " + unit : "") + (pending ? " *" : ""),
                                                                quality === 0 ? qsTr("有效") : quality === 128 ? "IV" : quality === 16 ? "BL" : "0x" + quality.toString(16), submittedTime]
                                                        Label {
                                                            required property int index
                                                            required property string modelData
                                                            width: dataPanel.width * root.columnFractions[index + 1]
                                                            height: Theme.tableRowHeight
                                                            leftPadding: 8
                                                            text: modelData
                                                            elide: Text.ElideRight
                                                            verticalAlignment: Text.AlignVCenter
                                                            color: index === 4 ? (pointRow.quality === 0 ? Theme.success : Theme.orange) : Theme.secondaryText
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
                                        text: controller.pointCount === 0 ? qsTr("导入点表或新增模拟点，总召将使用当前点表。") : qsTr("没有符合筛选条件的数据")
                                        color: Theme.secondaryText
                                        font.pixelSize: Theme.fontBody
                                    }
                                }
                                Item {
                                    ColumnLayout {
                                        anchors.fill: parent
                                        spacing: 0
                                        Row {
                                            Layout.fillWidth: true
                                            Layout.preferredHeight: Theme.tableHeaderHeight
                                            Repeater {
                                                model: [qsTr("控制 IOA"), qsTr("类型"), qsTr("名称"), qsTr("反馈 IOA"), qsTr("状态")]
                                                Rectangle {
                                                    required property int index
                                                    required property string modelData
                                                    width: dataPanel.width * root.controlColumnFractions[index]
                                                    height: Theme.tableHeaderHeight
                                                    color: "#edf5ff"
                                                    Label { anchors.fill: parent; anchors.leftMargin: 8; text: modelData; verticalAlignment: Text.AlignVCenter; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold }
                                                }
                                            }
                                        }
                                        ListView {
                                            id: controlView
                                            objectName: "lsv_104srv_controls"
                                            Layout.fillWidth: true
                                            Layout.fillHeight: true
                                            clip: true
                                            model: controller.controlModel
                                            ScrollBar.vertical: AppScrollBar {}
                                            delegate: Rectangle {
                                                id: controlRow
                                                required property int index
                                                required property int controlIoa
                                                required property int controlType
                                                required property string controlName
                                                required property var feedbackIoa
                                                required property bool controlMapped
                                                width: controlView.width
                                                height: Theme.tableRowHeight
                                                color: controlView.currentIndex === index ? Theme.accentSoft : index % 2 ? "#fbfdff" : Theme.surface
                                                Row {
                                                    anchors.fill: parent
                                                    Repeater {
                                                        model: [String(controlRow.controlIoa), controlRow.controlType === 3 ? qsTr("遥控") : qsTr("遥调"),
                                                                controlRow.controlName, controlRow.controlMapped ? String(controlRow.feedbackIoa) : "—",
                                                                controlRow.controlMapped ? qsTr("已映射") : qsTr("未映射")]
                                                        Label {
                                                            required property int index
                                                            required property string modelData
                                                            width: dataPanel.width * root.controlColumnFractions[index]
                                                            height: Theme.tableRowHeight
                                                            leftPadding: 8
                                                            text: modelData
                                                            elide: Text.ElideRight
                                                            verticalAlignment: Text.AlignVCenter
                                                            color: index === 4 ? (controlRow.controlMapped ? Theme.success : Theme.orange) : Theme.secondaryText
                                                            font.pixelSize: Theme.fontSmall
                                                        }
                                                    }
                                                }
                                                TapHandler {
                                                    onTapped: controlView.currentIndex = controlRow.index
                                                    onDoubleTapped: {
                                                        if (!controller.running && !controller.busy && !controller.importing)
                                                            controlDialog.openControl(controller.controlAt(controlRow.index))
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    Label {
                                        anchors.centerIn: parent
                                        visible: controller.controlCount === 0
                                        text: qsTr("新增遥控或遥调映射后，服务端才会确认对应控制命令。")
                                        color: Theme.secondaryText
                                        font.pixelSize: Theme.fontBody
                                    }
                                }
                            }
                            RowLayout {
                                visible: dataTabs.currentIndex === 0
                                Layout.fillWidth: true
                                Layout.margins: 10
                                AppButton { text: qsTr("全选"); compact: true; onClicked: controller.selectVisible(true) }
                                AppButton { text: qsTr("取消选择"); compact: true; onClicked: controller.selectVisible(false) }
                                Label { text: qsTr("已选 %1").arg(controller.selectedCount); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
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
                            RowLayout {
                                visible: dataTabs.currentIndex === 1
                                Layout.fillWidth: true
                                Layout.margins: 10
                                Label {
                                    Layout.fillWidth: true
                                    text: controller.unmappedControlCount > 0
                                        ? qsTr("%1 个控制点未映射，完成映射后才能启动监听。").arg(controller.unmappedControlCount)
                                        : qsTr("所有控制点均已映射；未知控制地址将返回否定确认。")
                                    color: controller.unmappedControlCount > 0 ? Theme.orange : Theme.secondaryText
                                    font.pixelSize: Theme.fontSmall
                                }
                            }
                        }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Label { Layout.fillWidth: true; text: controller.statusText.length ? controller.statusText : qsTr("* 表示尚未手动上送；提交时间不代表对端确认。"); elide: Text.ElideRight; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                    Label { text: qsTr("接收：%1 APDU    发送：%2 APDU").arg(controller.receiveCount).arg(controller.sendCount); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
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
