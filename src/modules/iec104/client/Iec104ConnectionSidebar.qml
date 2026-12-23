import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.IEC104

Panel {
    id: root
    required property Iec104ConnectionModel connections
    readonly property Iec104ClientController controller: connections.activeController
    // 列表操作错误（切换被拒、配置保存失败）与当前连接错误（连接/导入失败）来源不同，
    // 同时存在时都要给出，不能用其中一个遮住另一个；相同文案只显示一次。
    readonly property string actionError: {
        const controllerError = controller ? controller.errorText : ""
        const listError = connections.errorText
        if (listError.length === 0 || listError === controllerError)
            return controllerError
        if (controllerError.length === 0)
            return listError
        return controllerError + "\n" + listError
    }
    signal connectionActionRequested()
    signal pointTableRequested(int row, Item menuAnchor)
    signal advancedRequested()
    signal selectionRequested(int row)
    contentPadding: 12
    objectName: "pnl_104_connection"
    onControllerChanged: if (editDialog) editDialog.close()

    Connections {
        target: root.connections
        function onActiveChanged() { cardMenu.close() }
    }

    ScrollView {
        id: sidebarScroll
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

        ColumnLayout {
            width: sidebarScroll.availableWidth
            height: Math.max(sidebarScroll.availableHeight, implicitHeight)
            spacing: 8
            RowLayout {
                Layout.fillWidth: true
                Label {
                    text: qsTr("连接列表") + "（" + root.connections.count + "）"
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontSection
                    font.bold: true
                    Layout.fillWidth: true
                }
                AppToolButton {
                    text: "+"
                    Accessible.name: qsTr("导入点表并新建连接")
                    objectName: "btn_104_add_connection"
                    // 达到上限后不再允许打开新建窗口，避免填完参数才被拒绝。
                    enabled: root.connections.count < root.connections.maximumCount
                    ToolTip.visible: hovered
                    ToolTip.delay: 400
                    ToolTip.text: qsTr("导入点表并新建连接")
                    onClicked: editDialog.openNew()
                }
            }
            ListView {
                id: connectionList
                objectName: "lsv_104_connections"
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 100
                model: root.connections
                currentIndex: root.connections.activeIndex
                spacing: 5
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: AppScrollBar {}
                delegate: ItemDelegate {
                    id: connectionDelegate
                    required property int index
                    required property string connectionName
                    required property string serverAddress
                    required property int serverPort
                    required property int commonAddress
                    required property string stateText
                    required property bool connected
                    required property string pointTableName
                    required property bool importing
                    required property string errorText
                    required property string importMessage
                    width: connectionList.width
                    padding: 9
                    highlighted: index === root.connections.activeIndex
                    Accessible.name: connectionName + " " + serverAddress + ":" + serverPort + " " + stateText
                    onClicked: root.selectionRequested(index)
                    TapHandler {
                        acceptedButtons: Qt.RightButton
                        onTapped: eventPoint => {
                            root.selectionRequested(connectionDelegate.index)
                            if (root.connections.activeIndex !== connectionDelegate.index)
                                return
                            const position = connectionDelegate.mapToItem(connectionList,
                                eventPoint.position.x, eventPoint.position.y)
                            cardMenu.popup(Math.max(0, Math.min(position.x,
                                               connectionList.width - cardMenu.implicitWidth)),
                                           Math.max(0, Math.min(position.y,
                                               connectionList.height - cardMenu.implicitHeight)))
                        }
                    }
                    background: Rectangle {
                        radius: Theme.radiusSmall
                        color: connectionDelegate.highlighted ? Theme.accentSoft
                             : connectionDelegate.hovered ? Theme.surfaceMuted : Theme.surface
                        border.color: connectionDelegate.highlighted ? Theme.accent : Theme.border
                    }
                    contentItem: ColumnLayout {
                        spacing: 3
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: connectionDelegate.connectionName
                                color: Theme.primaryText
                                font.pixelSize: Theme.fontBody
                                font.bold: true
                                elide: Text.ElideRight
                            }
                            Label {
                                text: connectionDelegate.stateText
                                color: connectionDelegate.connected ? Theme.success : Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: connectionDelegate.serverAddress + ":" + connectionDelegate.serverPort
                            color: Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                            elide: Text.ElideMiddle
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: "CA " + connectionDelegate.commonAddress + " · "
                                    + (connectionDelegate.importing ? qsTr("正在导入…")
                                       : connectionDelegate.pointTableName || qsTr("未导入点表"))
                                color: Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                                elide: Text.ElideMiddle
                            }
                            Iec104PointTableButton {
                                buttonName: "btn_104_import_point_table_" + connectionDelegate.index
                                targetName: connectionDelegate.connectionName
                                hasTable: connectionDelegate.pointTableName.length > 0
                                enabled: !connectionDelegate.importing
                                onRequested: anchor => root.pointTableRequested(connectionDelegate.index, anchor)
                            }
                        }
                        // 自动恢复/导入失败的原因：非激活连接也要就地可见，
                        // 不再只在激活卡片的悬浮说明里出现。
                        Label {
                            objectName: "lbl_104_point_table_state_" + connectionDelegate.index
                            // 用户导入失败时错误区已经有同一句文案，这里只补充
                            // 自动恢复（不写错误事件）留下的原因，避免重复红字。
                            visible: !connectionDelegate.importing
                                && connectionDelegate.pointTableName.length === 0
                                && connectionDelegate.importMessage.length > 0
                                && connectionDelegate.importMessage !== connectionDelegate.errorText
                            Layout.fillWidth: true
                            text: connectionDelegate.importMessage
                            color: Theme.danger
                            font.pixelSize: Theme.fontSmall
                            elide: Text.ElideRight
                        }
                        Label {
                            visible: connectionDelegate.errorText.length > 0
                            Layout.fillWidth: true
                            text: connectionDelegate.errorText
                            color: Theme.danger
                            font.pixelSize: Theme.fontSmall
                            elide: Text.ElideRight
                        }
                    }
                    ToolTip.visible: hovered
                    ToolTip.delay: 500
                    ToolTip.text: connectionName + "\n" + serverAddress + ":" + serverPort
                        + "\n" + pointTableName + (errorText.length ? "\n" + errorText : "")
                        + (importMessage.length ? "\n" + importMessage : "")
                }
            }
            Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.divider }
            RowLayout {
                Layout.fillWidth: true
                Label {
                    Layout.fillWidth: true
                    text: root.connections.activeName
                    color: Theme.primaryText
                    font.bold: true
                    elide: Text.ElideRight
                }
                AppToolButton {
                    text: qsTr("编辑")
                    Accessible.name: qsTr("编辑连接参数")
                    objectName: "btn_104_connection_settings"
                    onClicked: editDialog.openExisting()
                }
                AppButton {
                    iconName: "settings"
                    modernIcons: true
                    windowControlStyle: true
                    windowControlIconSize: 18
                    implicitWidth: 32
                    implicitHeight: 28
                    Accessible.name: qsTr("高级设置")
                    objectName: "btn_104_advanced"
                    enabled: !root.controller.connected && !root.controller.connecting && !root.controller.retryPending
                    ToolTip.visible: hovered
                    ToolTip.delay: 400
                    ToolTip.text: qsTr("高级设置")
                    onClicked: root.advancedRequested()
                }
            }
            Iec104ErrorLabel {
                objectName: "lbl_104_connection_error"
                message: root.actionError
            }
            AppButton {
                Layout.fillWidth: true
                objectName: "btn_104_connect"
                primary: true
                text: root.controller.connected ? qsTr("断开连接")
                    : root.controller.connecting ? qsTr("取消连接")
                    : root.controller.retryPending ? qsTr("取消重连") : qsTr("连接")
                onClicked: root.connectionActionRequested()
            }
        }
    }
    AppMenu {
        id: cardMenu
        parent: connectionList

        AppMenuItem {
            text: qsTr("发送总召")
            enabled: root.controller.connected
            onTriggered: root.controller.requestGeneralInterrogation()
        }
        AppMenuItem {
            text: qsTr("测试链路")
            enabled: root.controller.connected
            onTriggered: root.controller.sendTestFrame()
        }
        MenuSeparator {}
        AppMenuItem {
            text: qsTr("编辑")
            onTriggered: editDialog.openExisting()
        }
        AppMenuItem {
            text: qsTr("高级设置")
            enabled: !root.controller.connected && !root.controller.connecting
                && !root.controller.retryPending
            onTriggered: root.advancedRequested()
        }
        MenuSeparator {}
        AppMenuItem {
            text: qsTr("删除")
            destructive: true
            enabled: root.connections.count > 1 && !root.controller.connected
                && !root.controller.connecting && !root.controller.retryPending
                && !root.controller.importing && !root.controller.eventExporting && !root.controller.commandBusy
                && !root.controller.commandSelected
            onTriggered: editDialog.openRemove()
        }
    }
    Iec104ConnectionDialog {
        id: editDialog
        connections: root.connections
        onConnectionCreated: row => root.pointTableRequested(row, null)
    }
}
