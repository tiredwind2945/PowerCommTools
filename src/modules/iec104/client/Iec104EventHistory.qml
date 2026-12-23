import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PowerComm.Controls

ColumnLayout {
    id: root
    required property var controller
    spacing: 6
    readonly property var columnWidths: [60, 70, 55, 105, 160, 70, 70, 115, 115, 85, 220, 220]
    readonly property int tableWidth: 1345

    onControllerChanged: {
        if (exportDialog) exportDialog.close()
        if (clearDialog) clearDialog.close()
        if (searchField && controller)
            searchField.text = controller.eventSearchText
    }

    FileDialog {
        id: exportDialog
        title: qsTr("导出全部已保留事件")
        fileMode: FileDialog.SaveFile
        nameFilters: [qsTr("CSV 文件 (*.csv)")]
        defaultSuffix: "csv"
        onAccepted: root.controller.exportEventHistory(selectedFile)
    }

    AppDialog {
        id: clearDialog
        objectName: "dlg_104_clear_event_history"
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: parent && parent.width > 32 ? Math.min(440, parent.width - 32) : 440
        title: qsTr("清空事件历史？")
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        contentItem: Label {
            text: qsTr("将清空当前连接保留的遥信更新历史，实时点值不受影响。")
            wrapMode: Text.Wrap
        }
        onAccepted: root.controller.clearEventHistory()
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.leftMargin: 10
        Layout.rightMargin: 10
        AppTextField {
            id: searchField
            objectName: "le_104_event_search"
            Layout.fillWidth: true
            Layout.minimumWidth: 100
            placeholderText: qsTr("筛选 IOA、名称或类型")
            text: root.controller.eventSearchText
            onTextEdited: root.controller.eventSearchText = text
        }
        AppCheckBox {
            objectName: "chk_104_event_spontaneous"
            text: qsTr("仅自发 COT=3")
            checked: root.controller.eventSpontaneousOnly
            onToggled: root.controller.eventSpontaneousOnly = checked
        }
        AppCheckBox {
            id: followField
            text: qsTr("跟随最新")
            checked: true
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.leftMargin: 10
        Layout.rightMargin: 10
        Label {
            Layout.fillWidth: true
            text: qsTr("按本机接收处理顺序记录；装置时标单独显示。已淘汰 %1 条。")
                .arg(root.controller.droppedEventHistoryCount)
            color: Theme.secondaryText
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
        }
        AppButton {
            objectName: "btn_104_event_export"
            text: root.controller.eventExporting ? qsTr("正在导出…") : qsTr("导出全部…")
            enabled: root.controller.eventHistoryCount > 0 && !root.controller.eventExporting
            onClicked: exportDialog.open()
        }
        AppButton {
            objectName: "btn_104_event_clear"
            text: qsTr("清空")
            enabled: root.controller.eventHistoryCount > 0
            onClicked: clearDialog.open()
        }
    }

    Label {
        Layout.fillWidth: true
        Layout.leftMargin: 10
        Layout.rightMargin: 10
        visible: root.controller.eventExportMessage.length > 0
        text: root.controller.eventExportMessage
        color: Theme.secondaryText
        font.pixelSize: Theme.fontSmall
        wrapMode: Text.Wrap
    }

    Flickable {
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        contentWidth: Math.max(width, root.tableWidth)
        contentHeight: height
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.horizontal: AppScrollBar { policy: ScrollBar.AsNeeded }

        ColumnLayout {
            width: parent.contentWidth
            height: parent.height
            spacing: 0
            Row {
                Layout.fillWidth: true
                Layout.preferredHeight: Theme.tableHeaderHeight
                Repeater {
                    model: [qsTr("接收序号"), qsTr("会话"), "CA", qsTr("IOA（HEX）"), qsTr("名称"),
                            qsTr("旧值"), qsTr("新值"), qsTr("类型"), qsTr("传送原因"),
                            qsTr("质量"), qsTr("装置时标"), qsTr("本机接收")]
                    Rectangle {
                        required property int index
                        required property string modelData
                        width: root.columnWidths[index]
                        height: Theme.tableHeaderHeight
                        color: Theme.surfaceMuted
                        border.color: Theme.divider
                        Label {
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            text: modelData
                            color: Theme.primaryText
                            font.pixelSize: Theme.fontSmall
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                        }
                    }
                }
            }
            ListView {
                id: eventList
                objectName: "lsv_104_event_history"
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: root.controller.eventHistoryModel
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }
                onCountChanged: if (followField.checked && count > 0) positionViewAtEnd()

                delegate: Rectangle {
                    id: eventRow
                    required property int index
                    required property var eventSequence
                    required property var eventSession
                    required property int eventCommonAddress
                    required property string eventIoaText
                    required property string eventName
                    required property string eventPreviousValue
                    required property string eventValue
                    required property string eventType
                    required property string eventCauseText
                    required property string eventQuality
                    required property string eventDeviceTime
                    required property string eventReceivedTime
                    readonly property var cells: [eventSequence, eventSession, eventCommonAddress,
                        eventIoaText, eventName,
                        eventPreviousValue, eventValue, eventType, eventCauseText,
                        eventQuality, eventDeviceTime, eventReceivedTime]
                    width: eventList.width
                    height: Theme.tableRowHeight
                    color: index % 2 === 0 ? Theme.surface : Theme.tableZebra
                    border.color: Theme.divider
                    Accessible.name: cells.map(cell => String(cell)).join("，")
                    Row {
                        anchors.fill: parent
                        Repeater {
                            model: eventRow.cells
                            Label {
                                required property int index
                                required property var modelData
                                width: root.columnWidths[index]
                                height: Theme.tableRowHeight
                                leftPadding: 8
                                text: String(modelData)
                                color: Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                                verticalAlignment: Text.AlignVCenter
                                elide: Text.ElideRight
                            }
                        }
                    }
                }
                Label {
                    anchors.centerIn: parent
                    visible: eventList.count === 0
                    text: root.controller.eventHistoryCount === 0
                        ? qsTr("收到遥信更新后显示历史") : qsTr("没有符合筛选条件的事件")
                    color: Theme.mutedText
                    font.pixelSize: Theme.fontBody
                }
            }
        }
    }
}
