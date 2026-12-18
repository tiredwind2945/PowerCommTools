import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services
import PowerComm.Modbus

Item {
    id: root
    objectName: "page_modbus_rtu"
    property string requestSearchText: ""
    property alias logController: controller.logController
    readonly property bool connected: controller.connected
    property bool pollingStoppedOnLeave: false
    onVisibleChanged: {
        if (!visible) {
            if (pollingSwitch) {
                if (pollingSwitch.checked && controller.connected && controller.pollingReady)
                    pollingStoppedOnLeave = true
                pollingSwitch.checked = false
            }
            if (writeConfirm && writeConfirm.visible)
                writeConfirm.reject()
        }
    }
    property int selectedResponseIndex: 0
    readonly property bool compactLayout: width < 1260
    readonly property bool writeFunction: functionCombo.currentIndex >= 2
    readonly property var decodeTypes: ["UInt16", "Int16", "UInt32", "Int32", "Float32"]
    readonly property var decodeOrders: ["ABCD", "CDAB", "BADC", "DCBA"]
    onCompactLayoutChanged: if (!compactLayout && compactDetails.visible) compactDetails.close()
    readonly property var functionCodes: ["03", "04", "06", "10"]
    readonly property var selectedResponse: {
        const rows = controller.responseRows
        if (!rows.length)
            return ({})
        return rows[Math.min(selectedResponseIndex, rows.length - 1)]
    }
    readonly property var responseFractions: [0.14, 0.24, 0.16, 0.18, 0.12, 0.16]

    Timer {
        id: pollingTimer
        interval: [1000, 2000, 5000][pollInterval.currentIndex] ?? 1000
        repeat: true
        running: root.visible && pollingSwitch.checked && controller.connected && controller.pollingReady
        onTriggered: controller.sendPollingRequest()
    }

    function requestMatches(entry) {
        const query = requestSearchText.trim().toLowerCase()
        return !query.length
            || String(entry.name).toLowerCase().includes(query)
            || String(entry.subtitle).toLowerCase().includes(query)
    }

    function loadSelectedRequest() {
        const request = controller.selectedRequest
        requestName.text = String(request.name ?? "")
        slaveField.text = String(request.slave ?? 1)
        functionCombo.currentIndex = Math.max(0, root.functionCodes.indexOf(
                                                  String(request.functionCode ?? "03")))
        addressField.text = String(request.startAddress ?? "")
        quantityField.text = String(request.quantity ?? 1)
        writeValuesField.text = String(request.writeValues ?? "")
        addressMode.currentIndex = request.reference === false ? 0 : 1
        dataTypeField.currentIndex = Math.max(0, decodeTypes.indexOf(request.dataType ?? "UInt16"))
        const storedOrder = Math.max(0, decodeOrders.indexOf(request.order ?? "ABCD"))
        byteOrderField.currentIndex = dataTypeField.currentIndex < 2
            ? (storedOrder >= 2 ? 1 : 0) : storedOrder
        scaleField.text = String(request.scale ?? 1)
    }

    function applyRequestEditor() {
        const slave = Number(slaveField.text)
        const quantity = Number(quantityField.text)
        return controller.configureRequest(
                    Number.isInteger(slave) ? slave : -1, root.functionCodes[functionCombo.currentIndex],
                    addressField.text, Number.isInteger(quantity) ? quantity : 0, writeValuesField.text,
                    addressMode.currentIndex === 1, root.decodeTypes[dataTypeField.currentIndex],
                    root.decodeOrders[dataTypeField.currentIndex < 2
                        ? (byteOrderField.currentIndex === 1 ? 2 : 0) : byteOrderField.currentIndex],
                    scaleField.text.trim().length ? Number(scaleField.text) : NaN)
    }

    function sendCurrentRequest() {
        if (!applyRequestEditor())
            return
        if (!writeFunction) {
            controller.sendRequest()
            return
        }
        const summary = controller.prepareWrite()
        if (summary.length) {
            writeConfirm.summary = summary
            writeConfirm.open()
        }
    }

    AppDialog {
        id: writeConfirm
        objectName: "dlg_modbus_rtu_confirm_write"
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: parent ? Math.min(520, parent.width - 32) : 520
        modal: true
        title: qsTr("确认发送写入请求")
        property string summary: ""
        contentItem: Label {
            text: writeConfirm.summary
            color: Theme.primaryText
            wrapMode: Text.Wrap
        }
        footer: DialogButtonBox {
            padding: 12; spacing: 8; alignment: Qt.AlignRight
            AppButton { text: qsTr("取消"); onClicked: writeConfirm.reject() }
            AppButton {
                text: qsTr("确认写入")
                primary: true
                onClicked: writeConfirm.accept()
            }
        }
        onAccepted: controller.sendPreparedWrite()
        onClosed: controller.cancelWrite()
    }

    AppDialog {
        id: compactDetails
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: parent ? Math.min(580, parent.width - 32) : 580
        height: parent ? Math.min(632, parent.height - 32) : 632
        title: qsTr("响应详情与轮询")
        modal: true
        standardButtons: Dialog.Close
    }

    Component.onCompleted: loadSelectedRequest()

    ModbusRtuController {
        id: controller
        objectName: "controller_modbus_rtu"
        onSelectionChanged: {
            root.selectedResponseIndex = 0
            Qt.callLater(root.loadSelectedRequest)
        }
        onPollingChanged: if (!pollingReady) pollingSwitch.checked = false
        onStateChanged: if (!connected) pollingSwitch.checked = false
        onResponseChanged: root.selectedResponseIndex = 0
    }

    component FieldLabel: Label {
        color: Theme.secondaryText
        font.pixelSize: Theme.fontSmall
        elide: Text.ElideRight
    }

    component TableCell: Label {
        required property var value
        property color textColor: Theme.secondaryText
        text: String(value ?? "")
        color: textColor
        font.pixelSize: Theme.fontSmall
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        leftPadding: 10
        rightPadding: 6
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 10

        Panel {
            objectName: "pnl_modbus_rtu_connection"
            Layout.fillWidth: true
            Layout.preferredHeight: root.compactLayout ? 100 : 66
            contentPadding: 10

            GridLayout {
                anchors.fill: parent
                columns: root.compactLayout ? 6 : 12
                columnSpacing: 10
                rowSpacing: 6

                FieldLabel { text: qsTr("串口") }
                AppComboBox {
                    id: portCombo
                    objectName: "cmb_modbus_rtu_port"
                    Layout.preferredWidth: root.compactLayout ? 128 : 142
                    model: controller.availablePorts
                    enabled: !controller.connected
                    currentIndex: model.length ? Math.max(0, model.indexOf(controller.portName)) : -1
                    displayText: model.length ? currentText : qsTr("未发现串口")
                    Accessible.name: qsTr("串口")
                    onActivated: controller.setPortName(currentText)
                }
                FieldLabel { text: qsTr("波特率") }
                AppComboBox {
                    objectName: "cmb_modbus_rtu_baudrate"
                    Layout.preferredWidth: root.compactLayout ? 100 : 126
                    model: ["9600", "19200", "38400", "115200"]
                    enabled: !controller.connected
                    currentIndex: Math.max(0, model.indexOf(String(controller.baudRate)))
                    onActivated: controller.setBaudRate(Number(currentText))
                    Accessible.name: qsTr("波特率")
                }
                FieldLabel { text: qsTr("帧格式") }
                AppComboBox {
                    objectName: "cmb_modbus_rtu_frame_format"
                    Layout.preferredWidth: 112
                    model: ["8-N-1", "8-E-1", "8-O-1", "8-N-2"]
                    enabled: !controller.connected
                    currentIndex: Math.max(0, model.indexOf(controller.frameFormat))
                    onActivated: controller.setFrameFormat(currentText)
                    Accessible.name: qsTr("帧格式")
                }
                AppCheckBox {
                    objectName: "chk_modbus_rtu_rs485"
                    text: qsTr("RS-485 方向控制")
                    checked: controller.rs485Mode
                    enabled: !controller.connected
                    Accessible.name: qsTr("RS-485 半双工收发方向控制")
                    onToggled: controller.setRs485Mode(checked)
                }
                AppButton {
                    objectName: "btn_modbus_rtu_refresh_ports"
                    iconName: "refresh"
                    compact: true
                    text: qsTr("刷新")
                    enabled: !controller.connected
                    onClicked: controller.refreshPorts()
                }
                AppButton {
                    objectName: "btn_modbus_rtu_load_template"
                    iconName: "folder"
                    compact: true
                    text: qsTr("载入模板")
                    enabled: !controller.sending
                    onClicked: controller.loadBuiltInTemplates()
                }
                Item { Layout.fillWidth: true }
                Rectangle {
                    Layout.preferredWidth: connectionStatus.implicitWidth + 34
                    Layout.preferredHeight: 30
                    radius: 15
                    color: controller.connected ? Theme.successSoft : Theme.surfaceMuted
                    border.color: controller.connected ? Theme.successBorder : Theme.border
                    RowLayout {
                        anchors.centerIn: parent
                        spacing: 7
                        Rectangle {
                            Layout.preferredWidth: 8
                            Layout.preferredHeight: 8
                            radius: 4
                            color: controller.connected ? Theme.success : Theme.mutedText
                        }
                        Label {
                            id: connectionStatus
                            text: controller.connected ? qsTr("串口 · 已连接") : qsTr("串口未连接")
                            color: controller.connected ? Theme.success : Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                            font.weight: Font.DemiBold
                        }
                    }
                }
                AppButton {
                    objectName: "btn_modbus_rtu_connect"
                    Layout.preferredWidth: 112
                    primary: !controller.connected
                    text: controller.connected ? qsTr("断开串口") : qsTr("连接串口")
                    enabled: controller.connected || controller.availablePorts.length > 0
                    onClicked: controller.toggleConnection()
                }
            }
        }

        SplitView {
            id: verticalSplit
            Layout.fillWidth: true
            Layout.fillHeight: true
            orientation: Qt.Vertical
            handle: Rectangle {
                implicitHeight: 8
                color: SplitHandle.hovered ? Theme.accentSoft : Theme.windowBackground
            }

            SplitView {
                objectName: "sp_modbus_rtu_workspace"
                SplitView.fillWidth: true
                SplitView.fillHeight: true
                SplitView.minimumHeight: root.height < 780 ? 315 : 370
                SplitView.preferredHeight: verticalSplit.height * 0.64
                orientation: Qt.Horizontal
                handle: Rectangle {
                    implicitWidth: 8
                    color: SplitHandle.hovered ? Theme.accentSoft : Theme.windowBackground
                }

                Panel {
                    objectName: "pnl_modbus_rtu_requests"
                    SplitView.preferredWidth: root.compactLayout ? 190 : 235
                    SplitView.minimumWidth: root.compactLayout ? 174 : 210
                    SplitView.maximumWidth: 310
                    SplitView.fillHeight: true
                    contentPadding: 0
                    clip: true

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.leftMargin: 14
                            Layout.rightMargin: 14
                            Layout.topMargin: 12
                            Layout.bottomMargin: 8
                            Label {
                                text: qsTr("请求列表")
                                color: Theme.primaryText
                                font.pixelSize: Theme.fontSection
                                font.weight: Font.Bold
                            }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: qsTr("%1 个").arg(controller.requests.length)
                                color: Theme.mutedText
                                font.pixelSize: Theme.fontSmall
                            }
                        }

                        AppTextField {
                            id: requestSearch
                            objectName: "le_modbus_rtu_search"
                            Layout.fillWidth: true
                            Layout.leftMargin: 12
                            Layout.rightMargin: 12
                            Layout.bottomMargin: 10
                            placeholderText: qsTr("搜索请求名称或地址…")
                            Accessible.name: qsTr("搜索请求")
                            onTextChanged: root.requestSearchText = text
                        }

                        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.divider }

                        ListView {
                            id: requestList
                            objectName: "lsv_modbus_rtu_requests"
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            boundsBehavior: Flickable.StopAtBounds
                            model: controller.requests.filter(entry => root.requestMatches(entry))
                            enabled: !controller.sending
                            ScrollBar.vertical: AppScrollBar {}
                            delegate: Rectangle {
                                id: requestDelegate
                                required property int index
                                required property var modelData
                                width: requestList.width
                                height: 72
                                color: modelData.name === controller.selectedRequest.name
                                    ? Theme.accentSoft : (index % 2 ? Theme.tableZebra : Theme.surface)
                                activeFocusOnTab: true
                                Accessible.role: Accessible.ListItem
                                Accessible.name: modelData.name + "，" + modelData.subtitle
                                Accessible.onPressAction: controller.selectRequestByName(modelData.name)
                                Keys.onPressed: event => {
                                    if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                                            || event.key === Qt.Key_Space) {
                                        controller.selectRequestByName(modelData.name)
                                        event.accepted = true
                                    }
                                }
                                Rectangle {
                                    anchors.fill: parent
                                    color: "transparent"
                                    border.width: requestDelegate.activeFocus ? 2 : 0
                                    border.color: Theme.accent
                                }
                                Rectangle {
                                    visible: modelData.name === controller.selectedRequest.name
                                    width: 3
                                    height: parent.height
                                    color: Theme.accent
                                }
                                Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.divider }
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 14
                                    anchors.rightMargin: 10
                                    spacing: 10
                                    ModernIcon {
                                        name: "folder"
                                        iconSize: 18
                                        iconColor: Theme.accent
                                    }
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 3
                                        Label {
                                            Layout.fillWidth: true
                                            text: modelData.name
                                            color: Theme.primaryText
                                            font.pixelSize: Theme.fontBody
                                            font.weight: Font.DemiBold
                                            elide: Text.ElideRight
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            text: modelData.subtitle
                                            color: Theme.mutedText
                                            font.pixelSize: Theme.fontSmall
                                            elide: Text.ElideRight
                                        }
                                    }
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        requestDelegate.forceActiveFocus()
                                        controller.selectRequestByName(modelData.name)
                                    }
                                }
                            }
                        }

                        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.divider }
                        RowLayout {
                            Layout.fillWidth: true
                            Layout.margins: 12
                            spacing: 8
                            AppButton {
                                objectName: "btn_modbus_rtu_add_request"
                                Layout.fillWidth: true
                                iconName: "plus"
                                modernIcons: true
                                text: qsTr("新建请求")
                                enabled: !controller.sending
                                onClicked: controller.addRequest()
                            }
                            AppButton {
                                objectName: "btn_modbus_rtu_delete_request"
                                Layout.fillWidth: true
                                iconName: "trash"
                                accentColor: Theme.danger
                                text: qsTr("删除")
                                enabled: controller.requests.length > 1 && !controller.sending
                                onClicked: controller.deleteSelectedRequest()
                            }
                        }
                    }
                }

                Panel {
                    objectName: "pnl_modbus_rtu_response"
                    SplitView.fillWidth: true
                    SplitView.fillHeight: true
                    SplitView.minimumWidth: 480
                    contentPadding: 0
                    clip: true

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.margins: 14
                            Label {
                                id: requestTitle
                                objectName: "lbl_modbus_rtu_request_title"
                                Layout.fillWidth: true
                                text: controller.selectedRequest.name || qsTr("未选择请求")
                                color: Theme.primaryText
                                font.pixelSize: Theme.fontSection
                                font.weight: Font.Bold
                                elide: Text.ElideRight
                            }
                        }

                        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.divider }

                        GridLayout {
                            Layout.fillWidth: true
                            Layout.leftMargin: 14; Layout.rightMargin: 14
                            Layout.topMargin: 10; Layout.bottomMargin: 9
                            columns: 5
                            columnSpacing: 8; rowSpacing: 6

                            ColumnLayout {
                                spacing: 4
                                enabled: !controller.sending
                                FieldLabel { text: qsTr("从站") }
                                AppTextField {
                                    id: slaveField
                                    objectName: "le_modbus_rtu_slave"
                                    Layout.preferredWidth: 55
                                    Accessible.name: qsTr("从站地址")
                                }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                Layout.minimumWidth: 120
                                spacing: 4
                                enabled: !controller.sending
                                FieldLabel { text: qsTr("功能码") }
                                AppComboBox {
                                    id: functionCombo
                                    objectName: "cmb_modbus_rtu_function"
                                    Layout.fillWidth: true
                                    model: [qsTr("03 读保持寄存器"), qsTr("04 读输入寄存器"), qsTr("06 写单个寄存器"), qsTr("10 写多个寄存器")]
                                    Accessible.name: qsTr("功能码")
                                }
                            }
                            ColumnLayout {
                                Layout.preferredWidth: 118
                                spacing: 4
                                FieldLabel { text: qsTr("地址口径") }
                                AppComboBox {
                                    id: addressMode
                                    objectName: "cmb_modbus_rtu_address_mode"
                                    Layout.fillWidth: true
                                    enabled: !controller.sending
                                    model: [qsTr("报文偏移"), qsTr("设备手册编号")]
                                    Accessible.name: qsTr("地址口径")
                                }
                            }
                            ColumnLayout {
                                spacing: 4
                                enabled: !controller.sending
                                FieldLabel { text: qsTr("起始地址") }
                                AppTextField {
                                    id: addressField
                                    objectName: "le_modbus_rtu_start_address"
                                    Layout.preferredWidth: 82
                                    Accessible.name: qsTr("起始地址")
                                }
                            }
                            ColumnLayout {
                                spacing: 4
                                enabled: !controller.sending
                                FieldLabel { text: qsTr("数量") }
                                AppTextField {
                                    id: quantityField
                                    objectName: "le_modbus_rtu_quantity"
                                    Layout.preferredWidth: 58
                                    Accessible.name: qsTr("寄存器数量")
                                }
                            }
                            RowLayout {
                                Layout.columnSpan: 5
                                Layout.fillWidth: true
                                spacing: 8
                                enabled: !controller.sending
                                FieldLabel { visible: !root.writeFunction; text: qsTr("解析") }
                                AppComboBox {
                                    id: dataTypeField
                                    visible: !root.writeFunction
                                    Layout.preferredWidth: 106
                                    model: root.decodeTypes
                                    Accessible.name: qsTr("数据类型")
                                }
                                AppComboBox {
                                    id: byteOrderField
                                    visible: !root.writeFunction
                                    Layout.preferredWidth: 105
                                    model: dataTypeField.currentIndex < 2
                                        ? ["AB", "BA"] : root.decodeOrders
                                    onModelChanged: currentIndex = 0
                                    Accessible.name: qsTr("字节序")
                                }
                                FieldLabel { visible: !root.writeFunction; text: qsTr("倍率") }
                                AppTextField {
                                    id: scaleField
                                    visible: !root.writeFunction
                                    Layout.preferredWidth: 76
                                    Accessible.name: qsTr("缩放系数")
                                }
                                FieldLabel { visible: root.writeFunction; text: qsTr("写入值") }
                                AppTextField {
                                    id: writeValuesField
                                    objectName: "le_modbus_rtu_write_values"
                                    visible: root.writeFunction
                                    Layout.fillWidth: root.writeFunction
                                    placeholderText: qsTr("逗号分隔")
                                    Accessible.name: qsTr("写入寄存器值")
                                }
                                Item { Layout.fillWidth: true; visible: !root.writeFunction }
                                AppButton {
                                    id: sendButton
                                    objectName: "btn_modbus_rtu_send"
                                    primary: true
                                    text: controller.sending ? qsTr("发送中…") : qsTr("发送")
                                    enabled: controller.connected && !controller.sending
                                    onClicked: root.sendCurrentRequest()
                                }
                            }
                            RowLayout {
                                Layout.columnSpan: 5
                                Layout.fillWidth: true
                                spacing: 8
                                AppTextField {
                                    id: requestName
                                    objectName: "le_modbus_rtu_request_name"
                                    Layout.fillWidth: true
                                    placeholderText: qsTr("模板名称")
                                    Accessible.name: qsTr("模板名称")
                                    enabled: !controller.sending
                                }
                                AppButton {
                                    objectName: "btn_modbus_rtu_save_requests"
                                    text: qsTr("保存模板")
                                    enabled: !controller.sending
                                    onClicked: {
                                        const name = requestName.text
                                        if (root.applyRequestEditor())
                                            controller.saveRequests(name)
                                    }
                                }
                                AppButton {
                                    objectName: "btn_modbus_rtu_add_poll"
                                    iconName: "clock"
                                    text: qsTr("添加到轮询")
                                    enabled: !root.writeFunction && !controller.sending
                                    onClicked: if (root.applyRequestEditor()) controller.addSelectedRequestToPolling()
                                }
                                Item { Layout.fillWidth: true }
                                AppButton {
                                    text: qsTr("详情与轮询")
                                    visible: root.compactLayout
                                    onClicked: compactDetails.open()
                                }
                            }
                        }

                        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.divider }

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.leftMargin: 14
                            Layout.rightMargin: 14
                            Layout.topMargin: 10
                            Layout.bottomMargin: 8
                            Label {
                                text: qsTr("响应数据（%1 项）").arg(controller.responseRows.length)
                                color: Theme.primaryText
                                font.pixelSize: Theme.fontSection
                                font.weight: Font.Bold
                            }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: qsTr("选择行可查看原始字节")
                                color: Theme.mutedText
                                font.pixelSize: Theme.fontSmall
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: Theme.tableHeaderHeight
                            color: Theme.surfaceBlue
                            Row {
                                anchors.fill: parent
                                Repeater {
                                    model: [qsTr("地址"), qsTr("名称"), qsTr("原始值"), qsTr("解析值"), qsTr("单位"), qsTr("状态")]
                                    Rectangle {
                                        required property int index
                                        required property string modelData
                                        width: responseTable.width * root.responseFractions[index]
                                        height: Theme.tableHeaderHeight
                                        color: "transparent"
                                        border.color: Theme.divider
                                        Label {
                                            anchors.fill: parent
                                            anchors.leftMargin: 10
                                            text: modelData
                                            color: Theme.secondaryText
                                            font.pixelSize: Theme.fontSmall
                                            font.weight: Font.DemiBold
                                            verticalAlignment: Text.AlignVCenter
                                        }
                                    }
                                }
                            }
                        }

                        ListView {
                            id: responseTable
                            objectName: "lsv_modbus_rtu_response"
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            boundsBehavior: Flickable.StopAtBounds
                            model: controller.responseRows
                            ScrollBar.vertical: AppScrollBar {}
                            Label {
                                anchors.centerIn: parent
                                visible: responseTable.count === 0
                                text: controller.connected
                                    ? qsTr("发送请求后在此显示解析结果")
                                    : qsTr("连接串口并发送请求后显示数据")
                                color: Theme.mutedText
                                font.pixelSize: Theme.fontBody
                            }
                            delegate: Rectangle {
                                id: responseDelegate
                                required property int index
                                required property var modelData
                                width: responseTable.width
                                height: Theme.tableRowHeight
                                color: root.selectedResponseIndex === index ? Theme.accentSoft
                                    : (index % 2 ? Theme.tableZebra : Theme.surface)
                                activeFocusOnTab: true
                                Accessible.role: Accessible.ListItem
                                Accessible.name: modelData.address + "，" + modelData.name
                                    + "，" + modelData.parsedValue + " " + modelData.unit
                                Accessible.onPressAction: root.selectedResponseIndex = index
                                Keys.onPressed: event => {
                                    if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                                            || event.key === Qt.Key_Space) {
                                        root.selectedResponseIndex = index
                                        event.accepted = true
                                    }
                                }
                                Rectangle {
                                    anchors.fill: parent
                                    color: "transparent"
                                    border.width: responseDelegate.activeFocus ? 2 : 0
                                    border.color: Theme.accent
                                }
                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    width: parent.width
                                    height: 1
                                    color: Theme.divider
                                }
                                Row {
                                    anchors.fill: parent
                                    TableCell { width: responseTable.width * root.responseFractions[0]; height: parent.height; value: modelData.address }
                                    TableCell { width: responseTable.width * root.responseFractions[1]; height: parent.height; value: modelData.name; textColor: root.selectedResponseIndex === index ? Theme.accentDark : Theme.secondaryText }
                                    TableCell { width: responseTable.width * root.responseFractions[2]; height: parent.height; value: modelData.rawValue }
                                    TableCell { width: responseTable.width * root.responseFractions[3]; height: parent.height; value: modelData.parsedValue }
                                    TableCell { width: responseTable.width * root.responseFractions[4]; height: parent.height; value: modelData.unit }
                                    TableCell { width: responseTable.width * root.responseFractions[5]; height: parent.height; value: "●  " + modelData.status; textColor: Theme.success }
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        responseDelegate.forceActiveFocus()
                                        root.selectedResponseIndex = index
                                    }
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 36
                            color: Theme.surface
                            Rectangle { anchors.top: parent.top; width: parent.width; height: 1; color: Theme.divider }
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 14
                                anchors.rightMargin: 14
                                Label {
                                    objectName: "lbl_modbus_rtu_status"
                                    text: controller.statusText
                                    color: controller.connected ? Theme.secondaryText : Theme.warning
                                    font.pixelSize: Theme.fontSmall
                                    Accessible.role: Accessible.StaticText
                                    Accessible.name: text
                                }
                                Item { Layout.fillWidth: true }
                                Label {
                                    text: qsTr("接收：%1   发送：%2")
                                        .arg(controller.receivedFrameCount).arg(controller.sentFrameCount)
                                    color: Theme.mutedText
                                    font.pixelSize: Theme.fontSmall
                                }
                            }
                        }
                    }
                }

                Panel {
                    objectName: "pnl_modbus_rtu_details"
                    visible: !root.compactLayout
                    SplitView.preferredWidth: 278
                    SplitView.minimumWidth: 245
                    SplitView.maximumWidth: 330
                    SplitView.fillHeight: true
                    contentPadding: 14

                    Item { id: desktopDetailsHost; anchors.fill: parent }

                    ScrollView {
                        id: detailsScroll
                        parent: root.compactLayout ? compactDetails.contentItem : desktopDetailsHost
                        anchors.fill: parent
                        clip: true
                        contentWidth: availableWidth
                        contentHeight: detailsBody.implicitHeight
                        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                        ScrollBar.vertical: AppScrollBar { x: detailsScroll.width - width }

                        ColumnLayout {
                            id: detailsBody
                            width: detailsScroll.availableWidth
                            spacing: 0
                            Label {
                                text: qsTr("轮询策略")
                                color: Theme.primaryText
                                font.pixelSize: Theme.fontSection
                                font.weight: Font.Bold
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                Layout.topMargin: 6
                                AppSwitch {
                                    id: pollingSwitch
                                    objectName: "swt_modbus_rtu_polling"
                                    checked: false
                                    enabled: controller.pollingReady
                                    Accessible.name: qsTr("自动轮询")
                                    onCheckedChanged: if (checked) root.pollingStoppedOnLeave = false
                                }
                                Label {
                                    text: controller.pollingReady
                                        ? qsTr("自动轮询：%1").arg(controller.pollingRequestName)
                                        : qsTr("自动轮询（先添加读取请求）")
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                    color: Theme.primaryText
                                    font.pixelSize: Theme.fontBody
                                }
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                Layout.topMargin: 4
                                spacing: 8
                                AppComboBox {
                                    id: pollInterval
                                    objectName: "cmb_modbus_rtu_poll_interval"
                                    Layout.fillWidth: true
                                    model: [qsTr("每 1 秒"), qsTr("每 2 秒"), qsTr("每 5 秒")]
                                    enabled: pollingSwitch.checked
                                }
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: helperText.implicitHeight + 20
                                Layout.topMargin: 8
                                radius: Theme.radiusSmall
                                color: Theme.surfaceBlue
                                border.color: Theme.border
                                Label {
                                    id: helperText
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    text: qsTr("仅功能码 03/04 可加入轮询。轮询默认关闭，写寄存器请求不会被重复发送。")
                                    color: Theme.secondaryText
                                    font.pixelSize: Theme.fontSmall
                                    wrapMode: Text.Wrap
                                }
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 1
                                Layout.topMargin: 8
                                color: Theme.divider
                            }
                            Label {
                                Layout.topMargin: 10
                                text: qsTr("响应详情")
                                color: Theme.primaryText
                                font.pixelSize: Theme.fontSection
                                font.weight: Font.Bold
                            }
                            Repeater {
                                model: [
                                    { label: qsTr("地址"), value: root.selectedResponse.address ?? "—" },
                                    { label: qsTr("寄存器偏移"), value: root.selectedResponse.protocolAddressText ?? "—" },
                                    { label: qsTr("数据类型"), value: root.selectedResponse.dataType ?? "—" },
                                    { label: qsTr("字节序"), value: root.selectedResponse.byteOrder ?? "—" },
                                    { label: qsTr("原始字节"), value: root.selectedResponse.rawBytes ?? "—" },
                                    { label: qsTr("原始值"), value: root.selectedResponse.rawValue ?? "—" },
                                    { label: qsTr("缩放系数"), value: root.selectedResponse.scale ?? "—" },
                                    { label: qsTr("工程值"), value: root.selectedResponse.parsedValue ? root.selectedResponse.parsedValue + " " + root.selectedResponse.unit : "—" },
                                    { label: qsTr("状态"), value: "●  " + (root.selectedResponse.status ?? qsTr("未读取")), success: !!root.selectedResponse.status },
                                    { label: qsTr("完整报文"), value: controller.lastReceivedHex.length ? controller.lastReceivedHex : "—" }
                                ]
                                Rectangle {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 33
                                    color: "transparent"
                                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.divider }
                                    RowLayout {
                                        anchors.fill: parent
                                        spacing: 8
                                        Label {
                                            Layout.preferredWidth: 90
                                            text: modelData.label
                                            color: Theme.secondaryText
                                            font.pixelSize: Theme.fontSmall
                                            elide: Text.ElideRight
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            text: modelData.value
                                            color: modelData.success ? Theme.success : Theme.primaryText
                                            font.pixelSize: Theme.fontSmall
                                            elide: Text.ElideRight
                                        }
                                    }
                                }
                            }

                        }
                    }
                }
            }

            CommunicationLogPanel {
                id: communicationLog
                objectName: "pnl_modbus_rtu_log"
                SplitView.fillWidth: true
                collapsed: root.height < 740
                expandedMinimumHeight: root.height < 780 ? 115 : 190
                expandedHeight: verticalSplit.height * 0.36
                logController: controller.logController
            }
        }
    }
}
