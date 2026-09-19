import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services
import PowerComm.Modbus

Item {
    id: root
    objectName: "page_modbus_tcp"
    property string requestSearchText: ""
    property int selectedResponseIndex: 0
    readonly property var functionCodes: ["03", "04", "06", "10"]
    readonly property var selectedResponse: controller.responseRows.length
        ? controller.responseRows[Math.min(selectedResponseIndex, controller.responseRows.length - 1)] : ({})
    readonly property var responseFractions: [0.18, 0.22, 0.2, 0.2, 0.2]
    readonly property bool writeFunction: functionCombo.currentIndex >= 2

    function requestMatches(entry) {
        const query = requestSearchText.trim().toLowerCase()
        return !query.length || String(entry.name).toLowerCase().includes(query)
            || String(entry.subtitle).toLowerCase().includes(query)
    }

    // 把顶栏输入一次性提交给 controller，并把校验后的实际值回显，避免"改了却没生效"。
    function commitConnectionFields() {
        controller.host = hostField.text
        controller.port = Number(portField.text)
        controller.unitId = Number(unitField.text)
        hostField.text = controller.host
        portField.text = String(controller.port)
        unitField.text = String(controller.unitId)
    }

    ModbusTcpController {
        id: controller
        objectName: "controller_modbus_tcp"
        onSelectionChanged: {
            root.selectedResponseIndex = 0
            functionCombo.currentIndex = Math.max(0, root.functionCodes.indexOf(selectedRequest.functionCode))
            startAddressField.text = String(selectedRequest.startAddress ?? "")
            quantityField.text = String(selectedRequest.quantity ?? 1)
            writeValuesField.text = String(selectedRequest.writeValues ?? "")
        }
    }

    Timer {
        interval: 1000
        repeat: true
        running: pollingSwitch.checked && controller.connected
        onTriggered: {
            // 写请求不允许自动轮询；被拒绝时立即停止，避免每秒重复上报。
            if (!controller.sendPollingRequest())
                pollingSwitch.checked = false
        }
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
            objectName: "pnl_modbus_tcp_connection"
            Layout.fillWidth: true
            Layout.preferredHeight: 66
            contentPadding: 10

            RowLayout {
                anchors.fill: parent
                spacing: 10
                FieldLabel { text: qsTr("服务器 IP") }
                AppTextField {
                    id: hostField
                    objectName: "le_modbus_tcp_host"
                    Layout.preferredWidth: 142
                    text: controller.host
                    enabled: !controller.connected && !controller.connecting
                    Accessible.name: qsTr("服务器 IP")
                }
                FieldLabel { text: qsTr("端口") }
                AppTextField {
                    id: portField
                    objectName: "le_modbus_tcp_port"
                    Layout.preferredWidth: 76
                    text: String(controller.port)
                    enabled: !controller.connected && !controller.connecting
                    Accessible.name: qsTr("端口")
                }
                FieldLabel { text: qsTr("单元标识") }
                AppTextField {
                    id: unitField
                    objectName: "le_modbus_tcp_unit"
                    Layout.preferredWidth: 62
                    text: String(controller.unitId)
                    enabled: !controller.connected && !controller.connecting
                    Accessible.name: qsTr("单元标识")
                }
                AppButton {
                    objectName: "btn_modbus_tcp_save"
                    iconName: "save"
                    compact: true
                    text: qsTr("保存配置")
                    enabled: !controller.connected && !controller.connecting
                    onClicked: {
                        root.commitConnectionFields()
                        controller.saveConfiguration()
                    }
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
                            color: controller.connected ? Theme.success
                                : (controller.connecting ? Theme.warning : Theme.mutedText)
                        }
                        Label {
                            id: connectionStatus
                            text: controller.connected
                                ? qsTr("已连接")
                                : (controller.connecting ? qsTr("连接中…") : qsTr("未连接"))
                            color: controller.connected ? Theme.success : Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                            font.weight: Font.DemiBold
                        }
                    }
                }
                AppButton {
                    objectName: "btn_modbus_tcp_connect"
                    Layout.preferredWidth: 104
                    primary: !controller.connected
                    text: controller.connected
                        ? qsTr("断开连接")
                        : (controller.connecting ? qsTr("连接中…") : qsTr("连接"))
                    enabled: controller.connected || !controller.connecting
                    onClicked: {
                        if (!controller.connected && !controller.connecting)
                            root.commitConnectionFields()
                        controller.toggleConnection()
                    }
                }
            }
        }

        SplitView {
            id: verticalSplit
            Layout.fillWidth: true
            Layout.fillHeight: true
            orientation: Qt.Vertical
            handle: Rectangle { implicitHeight: 8; color: SplitHandle.hovered ? Theme.accentSoft : Theme.windowBackground }

            SplitView {
                objectName: "sp_modbus_tcp_workspace"
                SplitView.fillWidth: true
                SplitView.fillHeight: true
                SplitView.minimumHeight: 390
                SplitView.preferredHeight: verticalSplit.height * 0.64
                orientation: Qt.Horizontal
                handle: Rectangle { implicitWidth: 8; color: SplitHandle.hovered ? Theme.accentSoft : Theme.windowBackground }

                Panel {
                    objectName: "pnl_modbus_tcp_requests"
                    SplitView.preferredWidth: 255
                    SplitView.minimumWidth: 220
                    SplitView.maximumWidth: 310
                    SplitView.fillHeight: true
                    contentPadding: 0
                    clip: true
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0
                        RowLayout {
                            Layout.fillWidth: true
                            Layout.leftMargin: 14; Layout.rightMargin: 14; Layout.topMargin: 12; Layout.bottomMargin: 8
                            Label { text: qsTr("请求列表"); color: Theme.primaryText; font.pixelSize: Theme.fontSection; font.weight: Font.Bold }
                            Item { Layout.fillWidth: true }
                            Label { text: qsTr("%1 个").arg(controller.requests.length); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                        }
                        AppTextField {
                            id: requestSearch
                            objectName: "le_modbus_tcp_search"
                            Layout.fillWidth: true; Layout.leftMargin: 12; Layout.rightMargin: 12; Layout.bottomMargin: 10
                            placeholderText: qsTr("搜索请求名称或地址…")
                            Accessible.name: qsTr("搜索请求")
                            onTextChanged: root.requestSearchText = text
                        }
                        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.divider }
                        ListView {
                            id: requestList
                            objectName: "lsv_modbus_tcp_requests"
                            Layout.fillWidth: true; Layout.fillHeight: true
                            clip: true; boundsBehavior: Flickable.StopAtBounds
                            model: controller.requests.filter(entry => root.requestMatches(entry))
                            enabled: !controller.sending
                            ScrollBar.vertical: AppScrollBar {}
                            delegate: Rectangle {
                                required property int index
                                required property var modelData
                                width: requestList.width; height: 72
                                color: modelData.name === controller.selectedRequest.name ? Theme.accentSoft : (index % 2 ? Theme.tableZebra : Theme.surface)
                                activeFocusOnTab: true
                                Accessible.role: Accessible.ListItem
                                Accessible.name: modelData.name + "，" + modelData.subtitle
                                Accessible.onPressAction: controller.selectRequestByName(modelData.name)
                                Keys.onReturnPressed: controller.selectRequestByName(modelData.name)
                                Keys.onSpacePressed: controller.selectRequestByName(modelData.name)
                                border.width: activeFocus ? 2 : 0
                                border.color: Theme.accent
                                Rectangle { visible: modelData.name === controller.selectedRequest.name; width: 3; height: parent.height; color: Theme.accent }
                                Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.divider }
                                RowLayout {
                                    anchors.fill: parent; anchors.leftMargin: 14; anchors.rightMargin: 10; spacing: 10
                                    ModernIcon { name: "network"; iconSize: 18; iconColor: Theme.accent }
                                    ColumnLayout {
                                        Layout.fillWidth: true; spacing: 3
                                        Label { Layout.fillWidth: true; text: modelData.name; color: Theme.primaryText; font.pixelSize: Theme.fontBody; font.weight: Font.DemiBold; elide: Text.ElideRight }
                                        Label { Layout.fillWidth: true; text: modelData.subtitle; color: Theme.mutedText; font.pixelSize: Theme.fontSmall; elide: Text.ElideRight }
                                    }
                                }
                                MouseArea { anchors.fill: parent; onClicked: controller.selectRequestByName(modelData.name) }
                            }
                        }
                        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.divider }
                        RowLayout {
                            Layout.fillWidth: true; Layout.margins: 12; spacing: 8
                            AppButton { objectName: "btn_modbus_tcp_add_request"; Layout.fillWidth: true; iconName: "plus"; modernIcons: true; text: qsTr("新建请求"); enabled: !controller.sending; onClicked: controller.addRequest() }
                            AppButton { objectName: "btn_modbus_tcp_delete_request"; Layout.fillWidth: true; iconName: "trash"; accentColor: Theme.danger; text: qsTr("删除"); enabled: controller.requests.length > 1 && !controller.sending; onClicked: controller.deleteSelectedRequest() }
                        }
                    }
                }

                Panel {
                    objectName: "pnl_modbus_tcp_response"
                    SplitView.fillWidth: true; SplitView.fillHeight: true; SplitView.minimumWidth: 560
                    contentPadding: 0; clip: true
                    ColumnLayout {
                        anchors.fill: parent; spacing: 0
                        RowLayout {
                            Layout.fillWidth: true; Layout.margins: 14
                            Label { Layout.fillWidth: true; text: controller.selectedRequest.name || qsTr("未选择请求"); color: Theme.primaryText; font.pixelSize: Theme.fontSection; font.weight: Font.Bold; elide: Text.ElideRight }
                            Label { text: qsTr("Modbus TCP"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                        }
                        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.divider }
                        RowLayout {
                            Layout.fillWidth: true; Layout.leftMargin: 14; Layout.rightMargin: 14; Layout.topMargin: 10; Layout.bottomMargin: 10; spacing: 10
                            ColumnLayout {
                                spacing: 4
                                FieldLabel { text: qsTr("功能码") }
                                AppComboBox {
                                    id: functionCombo
                                    objectName: "cmb_modbus_tcp_function"
                                    Layout.preferredWidth: 174
                                    enabled: !controller.sending
                                    model: [qsTr("03（读取保持寄存器）"), qsTr("04（读取输入寄存器）"), qsTr("06（写单个寄存器）"), qsTr("16（写多个寄存器）")]
                                    currentIndex: Math.max(0, root.functionCodes.indexOf(controller.selectedRequest.functionCode))
                                    Accessible.name: qsTr("功能码")
                                }
                            }
                            ColumnLayout {
                                spacing: 4
                                FieldLabel { text: qsTr("起始地址") }
                                AppTextField { id: startAddressField; objectName: "le_modbus_tcp_start_address"; Layout.preferredWidth: 106; text: String(controller.selectedRequest.startAddress ?? ""); enabled: !controller.sending; Accessible.name: qsTr("逻辑起始地址") }
                            }
                            ColumnLayout {
                                spacing: 4
                                FieldLabel { text: qsTr("数量") }
                                AppTextField { id: quantityField; objectName: "le_modbus_tcp_quantity"; Layout.preferredWidth: 70; text: String(controller.selectedRequest.quantity ?? 1); enabled: !controller.sending; Accessible.name: qsTr("数量") }
                            }
                            ColumnLayout {
                                id: writeValuesColumn
                                objectName: "col_modbus_tcp_write_values"
                                visible: root.writeFunction
                                spacing: 4
                                FieldLabel { text: qsTr("写入值") }
                                AppTextField {
                                    id: writeValuesField
                                    objectName: "le_modbus_tcp_write_values"
                                    Layout.preferredWidth: functionCombo.currentIndex === 2 ? 86 : 150
                                    enabled: !controller.sending
                                    placeholderText: functionCombo.currentIndex === 2 ? qsTr("例：1") : qsTr("逗号分隔")
                                    Accessible.name: qsTr("写入寄存器值")
                                }
                            }
                            FieldLabel { Layout.alignment: Qt.AlignBottom; text: qsTr("PDU 偏移：%1").arg(controller.selectedRequest.pduOffset ?? "—") }
                            Item { Layout.fillWidth: true }
                            AppButton {
                                objectName: "btn_modbus_tcp_save_request"
                                Layout.alignment: Qt.AlignBottom
                                enabled: !controller.sending
                                text: qsTr("保存")
                                onClicked: controller.saveSelectedRequest(root.functionCodes[functionCombo.currentIndex], startAddressField.text, Number(quantityField.text), writeValuesField.text)
                            }
                            AppButton { objectName: "btn_modbus_tcp_send"; Layout.alignment: Qt.AlignBottom; Layout.preferredWidth: 98; primary: true; text: controller.sending ? qsTr("发送中…") : qsTr("发送请求"); enabled: controller.connected && !controller.sending; onClicked: controller.sendRequest() }
                        }
                        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.divider }
                        RowLayout {
                            Layout.fillWidth: true; Layout.leftMargin: 14; Layout.rightMargin: 14; Layout.topMargin: 10; Layout.bottomMargin: 8
                            Label { text: qsTr("响应数据（%1 个寄存器）").arg(controller.responseRows.length); color: Theme.primaryText; font.pixelSize: Theme.fontSection; font.weight: Font.Bold }
                            Item { Layout.fillWidth: true }
                            Label { text: qsTr("选择行可查看原始字节"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                        }
                        Rectangle {
                            Layout.fillWidth: true; Layout.preferredHeight: Theme.tableHeaderHeight; color: Theme.surfaceBlue
                            Row {
                                anchors.fill: parent
                                Repeater {
                                    model: [qsTr("逻辑地址"), qsTr("十六进制"), qsTr("UInt16"), qsTr("Int16"), qsTr("Float32（双寄存器）")]
                                    Rectangle {
                                        required property int index; required property string modelData
                                        width: responseTable.width * root.responseFractions[index]; height: Theme.tableHeaderHeight; color: "transparent"; border.color: Theme.divider
                                        Label { anchors.fill: parent; anchors.leftMargin: 10; text: modelData; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold; verticalAlignment: Text.AlignVCenter }
                                    }
                                }
                            }
                        }
                        ListView {
                            id: responseTable
                            objectName: "lsv_modbus_tcp_response"
                            Layout.fillWidth: true; Layout.fillHeight: true; clip: true; boundsBehavior: Flickable.StopAtBounds
                            model: controller.responseRows
                            ScrollBar.vertical: AppScrollBar {}
                            Label {
                                anchors.centerIn: parent
                                visible: responseTable.count === 0
                                text: controller.connected
                                    ? qsTr("发送请求后在此显示解析结果")
                                    : qsTr("连接从站并发送请求后显示数据")
                                color: Theme.mutedText
                                font.pixelSize: Theme.fontBody
                            }
                            delegate: Rectangle {
                                required property int index; required property var modelData
                                width: responseTable.width; height: Theme.tableRowHeight
                                color: root.selectedResponseIndex === index ? Theme.accentSoft : (index % 2 ? Theme.tableZebra : Theme.surface)
                                activeFocusOnTab: true
                                Accessible.role: Accessible.ListItem
                                Accessible.name: qsTr("地址 %1，无符号 %2，有符号 %3，浮点 %4")
                                    .arg(modelData.address).arg(modelData.unsignedValue)
                                    .arg(modelData.signedValue).arg(modelData.floatValue)
                                Accessible.onPressAction: root.selectedResponseIndex = index
                                Keys.onReturnPressed: root.selectedResponseIndex = index
                                Keys.onSpacePressed: root.selectedResponseIndex = index
                                Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.divider }
                                Row {
                                    anchors.fill: parent
                                    TableCell { width: responseTable.width * root.responseFractions[0]; height: parent.height; value: modelData.address }
                                    TableCell { width: responseTable.width * root.responseFractions[1]; height: parent.height; value: modelData.hexValue; textColor: Theme.primaryText }
                                    TableCell { width: responseTable.width * root.responseFractions[2]; height: parent.height; value: modelData.unsignedValue }
                                    TableCell { width: responseTable.width * root.responseFractions[3]; height: parent.height; value: modelData.signedValue }
                                    TableCell { width: responseTable.width * root.responseFractions[4]; height: parent.height; value: modelData.floatValue; textColor: Theme.secondaryText }
                                }
                                MouseArea { anchors.fill: parent; onClicked: root.selectedResponseIndex = index }
                            }
                        }
                        Rectangle {
                            Layout.fillWidth: true; Layout.preferredHeight: 36; color: Theme.surface
                            Rectangle { anchors.top: parent.top; width: parent.width; height: 1; color: Theme.divider }
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 14
                                anchors.rightMargin: 14
                                Label { text: controller.statusText; color: controller.connected ? Theme.secondaryText : Theme.warning; font.pixelSize: Theme.fontSmall }
                                Item { Layout.fillWidth: true }
                                Label { text: qsTr("已发送：%1   异常：%2").arg(controller.requestCount).arg(controller.exceptionCount); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                            }
                        }
                    }
                }

                Panel {
                    objectName: "pnl_modbus_tcp_details"
                    SplitView.preferredWidth: 286; SplitView.minimumWidth: 245; SplitView.maximumWidth: 340; SplitView.fillHeight: true; contentPadding: 14
                    ColumnLayout {
                        anchors.fill: parent; spacing: 0
                        Label { text: qsTr("事务详情"); color: Theme.primaryText; font.pixelSize: Theme.fontSection; font.weight: Font.Bold }
                        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; Layout.topMargin: 12; Layout.bottomMargin: 8; color: Theme.divider }
                        Repeater {
                            model: [
                                { label: qsTr("事务 ID"), value: controller.transactionDetail.transactionId ?? "—" },
                                { label: qsTr("协议 ID"), value: controller.transactionDetail.protocolId ?? "—" },
                                { label: qsTr("长度"), value: controller.transactionDetail.length ?? "—" },
                                { label: qsTr("单元标识"), value: controller.transactionDetail.unitId ?? "—" },
                                { label: qsTr("功能码"), value: controller.transactionDetail.function ?? "—" },
                                { label: qsTr("逻辑地址"), value: controller.transactionDetail.logicalAddress ?? "—" },
                                { label: qsTr("PDU 偏移"), value: controller.transactionDetail.pduOffset ?? "—" },
                                { label: qsTr("耗时"), value: controller.transactionDetail.elapsed ?? "—" }
                            ]
                            Rectangle {
                                required property var modelData
                                Layout.fillWidth: true; Layout.preferredHeight: 31; color: "transparent"
                                Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.divider }
                                RowLayout {
                                    anchors.fill: parent
                                    spacing: 8
                                    Label { Layout.preferredWidth: 72; text: modelData.label; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                                    Label { Layout.fillWidth: true; text: modelData.value; color: Theme.primaryText; font.pixelSize: Theme.fontSmall; elide: Text.ElideRight }
                                }
                            }
                        }
                        Label {
                            Layout.topMargin: 12
                            text: controller.transactionDetail.txPreview
                                ? qsTr("TX · %1 字节（未发送预览）").arg(controller.transactionDetail.txBytes ?? 0)
                                : qsTr("TX · %1 字节").arg(controller.transactionDetail.txBytes ?? 0)
                            color: Theme.secondaryText; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold
                        }
                        Label { Layout.fillWidth: true; text: controller.transactionDetail.txHex ?? "—"; color: Theme.primaryText; font.family: "Consolas"; font.pixelSize: 11; wrapMode: Text.WrapAnywhere }
                        Label { Layout.topMargin: 8; text: qsTr("RX · %1 字节").arg(controller.transactionDetail.rxBytes ?? 0); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold }
                        Label { Layout.fillWidth: true; text: controller.transactionDetail.rxHex || qsTr("尚无响应"); color: Theme.primaryText; font.family: "Consolas"; font.pixelSize: 11; wrapMode: Text.WrapAnywhere }
                        Rectangle { visible: Boolean(controller.transactionDetail.exceptionText); Layout.fillWidth: true; Layout.preferredHeight: exceptionLabel.implicitHeight + 18; Layout.topMargin: 10; radius: Theme.radiusSmall; color: Theme.orangeSoft; border.color: Theme.warningBorder; Label { id: exceptionLabel; anchors.fill: parent; anchors.margins: 9; text: controller.transactionDetail.exceptionText; color: Theme.warning; font.pixelSize: Theme.fontSmall; wrapMode: Text.Wrap } }
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: pollHelper.implicitHeight + 20
                            Layout.topMargin: 10
                            radius: Theme.radiusSmall
                            color: Theme.surfaceBlue
                            border.color: Theme.border
                            Label {
                                id: pollHelper
                                anchors.fill: parent
                                anchors.margins: 10
                                text: qsTr("自动轮询只下发 03/04 读取请求，写寄存器不会被重复发送。")
                                color: Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                                wrapMode: Text.Wrap
                            }
                        }
                        Item { Layout.fillHeight: true }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            AppButton { objectName: "btn_modbus_tcp_resend"; Layout.fillWidth: true; text: qsTr("再次发送"); enabled: controller.connected && !controller.sending; onClicked: controller.sendRequest() }
                            AppSwitch { id: pollingSwitch; objectName: "swt_modbus_tcp_polling"; checked: false; enabled: controller.connected; Accessible.name: qsTr("自动轮询") }
                            Label { text: qsTr("自动轮询"); color: Theme.primaryText; font.pixelSize: Theme.fontSmall }
                        }
                    }
                }
            }

            CommunicationLogPanel {
                id: communicationLog
                objectName: "pnl_modbus_tcp_log"
                SplitView.fillWidth: true; SplitView.minimumHeight: 250; SplitView.preferredHeight: verticalSplit.height * 0.36
                logController: controller.logController
            }
        }
    }
}
