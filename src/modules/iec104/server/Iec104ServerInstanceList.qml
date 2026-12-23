pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.IEC104

ColumnLayout {
    id: root
    required property Iec104ServerInstanceModel instances
    required property real maximumListHeight
    readonly property Iec104ServerController controller: instances.activeController
    readonly property bool editable: !controller.running && !controller.busy
        && !controller.importing && !controller.sending && !controller.simulationActive
    readonly property bool canAdd: instances.count < instances.maximumCount
    signal pointTableRequested(Item menuAnchor)
    signal advancedRequested()
    signal collapseRequested()
    spacing: 5
    Layout.fillWidth: true
    onControllerChanged: {
        if (cardMenu) cardMenu.close()
        if (editDialog) editDialog.dismiss()
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 2
        Label {
            Layout.fillWidth: true
            text: qsTr("服务端列表（%1）").arg(root.instances.count)
            color: Theme.primaryText
            font.pixelSize: Theme.fontSection
            font.bold: true
            elide: Text.ElideRight
        }
        AppToolButton {
            objectName: "btn_104srv_edit_instance"
            text: qsTr("编辑")
            enabled: root.editable
            Accessible.name: qsTr("编辑当前服务端")
            onClicked: editDialog.openExisting()
        }
        AppToolButton {
            objectName: "btn_104srv_add_instance"
            text: "+"
            enabled: root.canAdd
            Accessible.name: qsTr("新建服务端")
            ToolTip.visible: hovered
            ToolTip.delay: 400
            ToolTip.text: Accessible.name
            onClicked: editDialog.openNew()
        }
        Iec104SidebarToggle {
            objectName: "btn_104srv_connection_collapse"
            collapsed: false
            description: qsTr("收起监听侧栏")
            onClicked: root.collapseRequested()
        }
    }
    ListView {
        id: instanceList
        objectName: "lsv_104srv_instances"
        Layout.fillWidth: true
        Layout.preferredHeight: Math.min(root.maximumListHeight, Math.max(80, contentHeight))
        model: root.instances
        currentIndex: root.instances.activeIndex
        spacing: 5
        clip: true
        interactive: contentHeight > height
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: AppScrollBar {}
        delegate: ItemDelegate {
            id: card
            required property int index
            required property string instanceName
            required property int listenPort
            required property int commonAddress
            required property string stateText
            required property bool running
            required property bool busy
            required property int clientCount
            required property string pointTableName
            required property bool importing
            required property string importMessage
            required property string errorText
            required property bool simulationActive
            objectName: "btn_104srv_instance_" + index
            width: instanceList.width - (instanceList.interactive ? 10 : 0)
            padding: 8
            highlighted: index === root.instances.activeIndex
            Accessible.name: instanceName + " · " + qsTr("端口 %1").arg(listenPort) + " · " + stateText
            onClicked: root.instances.selectInstance(index)
            TapHandler {
                acceptedButtons: Qt.RightButton
                onTapped: eventPoint => {
                    if (!root.instances.selectInstance(card.index))
                        return
                    const position = card.mapToItem(instanceList, eventPoint.position)
                    cardMenu.popup(position.x, position.y)
                }
            }
            background: Rectangle {
                radius: Theme.radiusSmall
                border.color: card.highlighted ? Theme.accent : Theme.border
                color: card.highlighted ? Theme.accentSoft
                    : card.hovered ? Theme.surfaceMuted : Theme.surface
            }
            contentItem: ColumnLayout {
                spacing: 2
                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        Layout.fillWidth: true
                        text: card.instanceName
                        textFormat: Text.PlainText
                        color: Theme.primaryText
                        font.pixelSize: Theme.fontBody
                        font.bold: true
                        elide: Text.ElideRight
                    }
                    Label {
                        text: card.simulationActive && card.running
                            ? qsTr("%1 · 模拟中").arg(card.stateText) : card.stateText
                        color: card.running ? Theme.success : card.busy ? Theme.orange : Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: qsTr("端口 %1").arg(card.listenPort)
                        color: card.highlighted ? Theme.accentDark : Theme.primaryText
                        font.pixelSize: Theme.fontBody
                        font.weight: Font.DemiBold
                    }
                    Label {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignRight
                        text: qsTr("CA %1 · %2 个连接").arg(card.commonAddress).arg(card.clientCount)
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                        elide: Text.ElideRight
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        Layout.fillWidth: true
                        text: card.importing ? qsTr("正在导入…") : card.pointTableName || qsTr("未导入点表")
                        textFormat: Text.PlainText
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                        elide: Text.ElideMiddle
                    }
                    Iec104PointTableButton {
                        buttonName: "btn_104srv_instance_import_" + card.index
                        targetName: card.instanceName
                        hasTable: card.pointTableName.length > 0
                        enabled: !card.running && !card.busy && !card.importing && !card.simulationActive
                        onRequested: anchor => {
                            if (root.instances.selectInstance(card.index))
                                root.pointTableRequested(anchor)
                        }
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: card.errorText || (!card.importing && !card.pointTableName.length
                                             ? card.importMessage : "")
                    visible: text.length > 0
                    textFormat: Text.PlainText
                    color: Theme.danger
                    font.pixelSize: Theme.fontSmall
                    elide: Text.ElideRight
                }
            }
            ToolTip.visible: hovered
            ToolTip.delay: 500
            ToolTip.text: Accessible.name + (pointTableName.length ? "\n" + pointTableName : "")
                + (errorText.length ? "\n" + errorText : "")
                + (importMessage.length && importMessage !== errorText ? "\n" + importMessage : "")
        }
    }
    Iec104ErrorLabel { message: root.instances.errorText }

    AppMenu {
        id: cardMenu
        parent: instanceList
        AppMenuItem {
            text: qsTr("编辑")
            enabled: root.editable
            onTriggered: editDialog.openExisting()
        }
        AppMenuItem {
            objectName: "btn_104srv_copy_instance"
            text: qsTr("复制配置")
            enabled: root.canAdd && !root.controller.importing && !root.controller.busy
            onTriggered: editDialog.openNew(true)
        }
        AppMenuItem {
            text: qsTr("高级配置")
            enabled: root.editable
            onTriggered: root.advancedRequested()
        }
        MenuSeparator {}
        AppMenuItem {
            text: qsTr("移除")
            destructive: true
            enabled: root.editable && root.instances.count > 1
            onTriggered: editDialog.openRemove()
        }
    }
    Iec104ServerInstanceDialog {
        id: editDialog
        instances: root.instances
        onInstanceCreated: root.pointTableRequested(null)
    }
}
