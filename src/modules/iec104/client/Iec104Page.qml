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

    readonly property var columnFractions: [0.05, 0.09, 0.15, 0.25, 0.10, 0.12, 0.24]

    Iec104PointImportDialog { id: importDialog; targetController: controller }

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
                SplitView.fillHeight: true
                SplitView.minimumHeight: 320
                spacing: 10

                Panel {
                    Layout.preferredWidth: 260
                    Layout.fillHeight: true
                    contentPadding: 12

                    ScrollView {
                        anchors.fill: parent
                        clip: true
                        contentWidth: availableWidth
                        ColumnLayout {
                            width: parent.width
                            spacing: 7

                            RowLayout {
                                Layout.fillWidth: true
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
                                    text: qsTr("保存配置")
                                    iconName: "save"
                                    compact: true
                                    enabled: !controller.connecting && !controller.connected
                                    onClicked: controller.saveConfiguration(
                                        serverAddress.text, Number(serverPort.text),
                                        localAddress.text, Number(commonAddress.text))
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
                            FormField {
                                id: commonAddress
                                objectName: "le_104_common_address"
                                Layout.fillWidth: true
                                label: qsTr("公共地址 (CA)")
                                text: String(controller.commonAddress)
                                enabled: !controller.connecting && !controller.connected
                            }
                            FormField {
                                id: localAddress
                                objectName: "le_104_local_address"
                                Layout.fillWidth: true
                                label: qsTr("本地 IP")
                                text: controller.localAddress
                                enabled: !controller.connecting && !controller.connected
                            }

                            Label {
                                Layout.fillWidth: true
                                visible: controller.errorText.length > 0
                                text: controller.errorText
                                color: Theme.danger
                                font.pixelSize: Theme.fontSmall
                                wrapMode: Text.Wrap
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
                                    onClicked: {
                                        if (root.connected || controller.connecting || controller.retryPending)
                                            controller.disconnectFromServer()
                                        else
                                            controller.connectToServer(
                                                serverAddress.text, Number(serverPort.text),
                                                localAddress.text, Number(commonAddress.text))
                                    }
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
                            RowLayout {
                                Layout.fillWidth: true
                                AppButton {
                                    Layout.fillWidth: true
                                    text: qsTr("清空数据")
                                    iconName: "trash"
                                    subtle: true
                                    onClicked: controller.clearData()
                                }
                            }
                            Item {
                                Layout.fillHeight: true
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
                            Label {
                                text: controller.visibleDataCount === controller.totalDataCount
                                    ? qsTr("实时数据（共 %1 点）").arg(controller.totalDataCount)
                                    : qsTr("实时数据（显示 %1 / %2 点）").arg(controller.visibleDataCount).arg(controller.totalDataCount)
                                color: Theme.primaryText
                                font.pixelSize: Theme.fontSection
                                font.weight: Font.Bold
                            }
                            Label {
                                visible: controller.pointDefinitionCount > 0
                                text: qsTr("双击遥控/遥调点进行操作")
                                color: Theme.mutedText
                                font.pixelSize: Theme.fontSmall
                            }
                            Item {
                                Layout.fillWidth: true
                            }
                            Rectangle {
                                implicitWidth: clientStatusText.implicitWidth + 32
                                implicitHeight: 28
                                radius: 14
                                color: root.connected ? Theme.successSoft
                                    : controller.connecting ? Theme.orangeSoft : Theme.surfaceMuted
                                border.color: root.connected ? "#c9f3e4"
                                    : controller.connecting ? "#ffd9b8" : Theme.border

                                RowLayout {
                                    anchors.centerIn: parent
                                    spacing: 6
                                    Rectangle {
                                        Layout.preferredWidth: 8
                                        Layout.preferredHeight: 8
                                        radius: 4
                                        color: root.connected ? Theme.success
                                            : controller.connecting ? Theme.orange : Theme.mutedText
                                    }
                                    Label {
                                        id: clientStatusText
                                        text: qsTr("%1 · %2").arg(controller.stateText).arg(controller.onlineTimeText)
                                        color: root.connected ? Theme.success
                                            : controller.connecting ? Theme.orange : Theme.secondaryText
                                        font.pixelSize: Theme.fontSmall
                                        font.weight: Font.DemiBold
                                    }
                                }
                            }
                            Item {
                                Layout.fillWidth: true
                            }
                            AppButton {
                                objectName: "btn_104_import"
                                text: controller.importing ? qsTr("正在导入…") : qsTr("导入点表")
                                compact: true
                                enabled: !controller.importing
                                onClicked: importDialog.open()
                            }
                            AppComboBox {
                                objectName: "cmb_104_data_type"
                                Layout.preferredWidth: 126
                                model: [
                                     { text: QT_TR_NOOP("全部数据"), value: "" },
                                     { text: QT_TR_NOOP("遥信"), value: "yx" },
                                     { text: QT_TR_NOOP("遥测"), value: "yc" },
                                     { text: QT_TR_NOOP("遥控"), value: "yk" },
                                     { text: QT_TR_NOOP("遥调"), value: "yt" }
                                ]
                                translationContext: "Iec104Page"
                                textRole: "text"
                                valueRole: "value"
                                onCurrentValueChanged: controller.typeFilter = currentValue
                            }
                        }

                        TableFilterHeader {
                            id: dataHeader
                            objectName: "header_104_client_data"
                            Layout.fillWidth: true
                            Layout.preferredHeight: Theme.tableHeaderHeight + 31
                            labels: ["#", "IOA", qsTr("类型"), qsTr("名称"), qsTr("值"), qsTr("质量"), qsTr("时间")]
                            defaultFractions: root.columnFractions
                            minimumColumnWidths: [44, 60, 60, 100, 60, 72, 120]
                            headerObjectNamePrefix: "header_104_client_data_"
                            filterObjectNamePrefix: "le_104_data_column_filter_"
                            filterPlaceholder: qsTr("过滤")
                            filterAccessibleName: qsTr("按%1过滤")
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

                            delegate: Rectangle {
                                required property int index
                                required property int sequence
                                required property int ioa
                                required property string typeName
                                required property string pointKind
                                required property string pointName
                                required property string pointUnit
                                required property string pointValue
                                required property string qualityText
                                required property bool qualityGood
                                required property string timestampText
                                readonly property var cells: [sequence, ioa, typeName,
                                    pointName, pointValue + (pointUnit.length ? " " + pointUnit : ""), qualityText, timestampText]

                                width: tableView.width
                                height: Theme.tableRowHeight
                                color: commandDrawer.shown && commandDrawer.pointIoa === ioa
                                    && (pointKind === "yk" || pointKind === "yt")
                                    ? Theme.accentSoft : index % 2 === 0 ? Theme.surface : "#fbfdff"
                                border.color: Theme.divider
                                Row {
                                    anchors.fill: parent
                                    Repeater {
                                        model: parent.parent.cells
                                        Rectangle {
                                            required property int index
                                            required property var modelData
                                            width: dataHeader.columnWidth(index, tableView.width)
                                            height: Theme.tableRowHeight
                                            color: "transparent"
                                            Label {
                                                anchors.fill: parent
                                                anchors.leftMargin: 8
                                                text: index === 5 ? "●  " + modelData : modelData
                                                color: index === 5
                                                    ? (parent.parent.parent.qualityGood ? Theme.success : Theme.danger)
                                                    : Theme.secondaryText
                                                verticalAlignment: Text.AlignVCenter
                                                elide: Text.ElideRight
                                                font.pixelSize: Theme.fontSmall
                                            }
                                        }
                                    }
                                }
                                HoverHandler { id: pointHover }
                                TapHandler {
                                    acceptedButtons: Qt.LeftButton
                                    onDoubleTapped: {
                                        const commandType = pointKind === "yk" ? 3 : pointKind === "yt" ? 4 : 0
                                        if (commandType !== 0)
                                            commandDrawer.openForPoint(ioa, commandType, pointName,
                                                                       pointUnit, pointValue, qualityText)
                                    }
                                }
                            }

                            Label {
                                anchors.centerIn: parent
                                visible: controller.visibleDataCount === 0
                                text: controller.totalDataCount === 0
                                    ? qsTr("导入点表查看待接收点，或连接后自动总召接收数据")
                                    : qsTr("没有符合筛选条件的数据")
                                color: Theme.mutedText
                                font.pixelSize: Theme.fontBody
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.margins: 10
                            AppButton {
                                text: qsTr("总召刷新")
                                iconName: "refresh"
                                subtle: true
                                compact: true
                                enabled: root.connected
                                onClicked: controller.requestGeneralInterrogation()
                            }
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
                            commandToastCorrelation = correlationId
                            commandToast.visible = true
                            commandToastTimer.restart()
                        }
                    }

                    property string commandToastCorrelation: ""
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
                        color: Theme.successSoft
                        border.color: "#bdeedc"
                        RowLayout {
                            id: commandToastRow
                            anchors.centerIn: parent
                            spacing: 7
                            ModernIcon { name: "check"; iconSize: Theme.iconControl; iconColor: Theme.success }
                            Label {
                                text: qsTr("命令已被设备接收 · 查看通信日志")
                                color: Theme.success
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
                objectName: "pnl_104_client_log"
                SplitView.preferredHeight: 260
                SplitView.minimumHeight: 210
                logController: controller.logController
                detailsExpanded: false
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
