import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PowerCommTools

Panel {
    id: root

    property CommunicationLogController logController: internalController
    property int currentTab: 0
    property bool autoScroll: true
    property bool detailsExpanded: true
    property int detailTab: 0
    property bool wrapHex: true
    property bool eventFollowSuspended: false
    property bool frameFollowSuspended: false

    signal exportRequested(string recordKind)

    contentPadding: 0

    function optionModel(values) {
        return [qsTr("全部")].concat(values || []);
    }

    function selectionMode(mouse) {
        if (mouse.modifiers & Qt.ShiftModifier)
            return 2;
        if (mouse.modifiers & Qt.ControlModifier)
            return 1;
        return 0;
    }

    function scrollToLatest() {
        if (currentTab === 0) {
            eventList.positionViewAtEnd();
            eventFollowSuspended = false;
        } else {
            frameList.positionViewAtEnd();
            frameFollowSuspended = false;
        }
        logController.acknowledgePendingCounts();
    }

    CommunicationLogController {
        id: internalController
    }

    Timer {
        id: eventSearchDelay
        interval: 200
        onTriggered: root.logController.eventSearchText = eventSearch.text
    }

    Timer {
        id: frameSearchDelay
        interval: 200
        onTriggered: root.logController.frameSearchText = frameSearch.text
    }

    FileDialog {
        id: exportDialog
        fileMode: FileDialog.SaveFile
        nameFilters: root.currentTab === 0 ? [qsTr("文本文件 (*.txt)"), qsTr("JSON 文件 (*.json)")] : [qsTr("文本文件 (*.txt)"), qsTr("JSON 文件 (*.json)"), qsTr("PCAP 文件 (*.pcap)"), qsTr("PCAPNG 文件 (*.pcapng)")]
        onAccepted: {
            var filter = selectedNameFilter.toLowerCase();
            var format = filter.indexOf("pcapng") >= 0 ? "pcapng" : filter.indexOf("pcap") >= 0 ? "pcap" : filter.indexOf("json") >= 0 ? "json" : "txt";
            root.logController.exportCurrent(root.currentTab === 0 ? "events" : "frames", selectedFile, format);
        }
    }

    Connections {
        target: root.logController
        function onCountsChanged() {
            if (!root.autoScroll || root.logController.paused)
                return;
            if (root.currentTab === 0 && !root.eventFollowSuspended)
                Qt.callLater(eventList.positionViewAtEnd);
            if (root.currentTab === 1 && !root.frameFollowSuspended)
                Qt.callLater(frameList.positionViewAtEnd);
        }
        function onViewRequested(tabIndex) {
            root.currentTab = tabIndex;
            root.detailsExpanded = true;
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 54
            color: Theme.surface
            radius: Theme.radius

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 12
                spacing: 8

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1
                    Label {
                        text: root.logController.protocolDisplayName
                        color: Theme.primaryText
                        font.pixelSize: 16
                        font.weight: Font.DemiBold
                    }
                    Label {
                        text: qsTr("通信事件与协议报文")
                        color: Theme.mutedText
                        font.pixelSize: Theme.fontSmall
                    }
                }

                Button {
                    objectName: "btn_communicationlog_events"
                    text: qsTr("通信事件  %1").arg(root.logController.eventTotalCount)
                    checkable: true
                    checked: root.currentTab === 0
                    onClicked: root.currentTab = 0
                }
                Button {
                    objectName: "btn_communicationlog_frames"
                    text: qsTr("报文日志  %1").arg(root.logController.frameTotalCount)
                    checkable: true
                    checked: root.currentTab === 1
                    onClicked: root.currentTab = 1
                }
                ToolButton {
                    objectName: "btn_communicationlog_pause"
                    text: root.logController.paused ? qsTr("继续") : qsTr("暂停显示")
                    onClicked: root.logController.paused = !root.logController.paused
                    ToolTip.visible: hovered
                    ToolTip.text: root.logController.paused ? qsTr("恢复批量刷新；暂停期间仍继续采集") : qsTr("暂停界面刷新，不停止后台采集")
                }
                CheckBox {
                    objectName: "chk_communicationlog_autoscroll"
                    text: qsTr("自动跟随")
                    checked: root.autoScroll
                    onToggled: {
                        root.autoScroll = checked;
                        if (checked)
                            root.scrollToLatest();
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 48
            color: Theme.surfaceMuted
            border.color: Theme.divider

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 8

                ComboBox {
                    id: channelSelector
                    objectName: "cmb_communicationlog_channel"
                    Layout.preferredWidth: 150
                    model: root.optionModel(root.logController.channelOptions)
                    onActivated: root.logController.channelFilter = currentIndex === 0 ? "" : currentText
                    Component.onCompleted: currentIndex = 0
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("通道")
                }
                ComboBox {
                    id: sessionSelector
                    objectName: "cmb_communicationlog_session"
                    Layout.preferredWidth: 150
                    model: root.optionModel(root.logController.sessionOptions)
                    onActivated: root.logController.sessionFilter = currentIndex === 0 ? "" : currentText
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("会话")
                }

                TextField {
                    id: eventSearch
                    objectName: "le_communicationlog_event_search"
                    visible: root.currentTab === 0
                    Layout.fillWidth: true
                    placeholderText: qsTr("搜索事件摘要、详情、来源或关联号")
                    onTextEdited: eventSearchDelay.restart()
                }
                ComboBox {
                    visible: root.currentTab === 0
                    Layout.preferredWidth: 116
                    model: root.optionModel(root.logController.eventSeverityOptions)
                    onActivated: root.logController.eventSeverityFilter = currentIndex === 0 ? "" : currentText
                }
                ComboBox {
                    visible: root.currentTab === 0
                    Layout.preferredWidth: 132
                    model: root.optionModel(root.logController.eventCategoryOptions)
                    onActivated: root.logController.eventCategoryFilter = currentIndex === 0 ? "" : currentText
                }

                TextField {
                    id: frameSearch
                    objectName: "le_communicationlog_frame_search"
                    visible: root.currentTab === 1
                    Layout.fillWidth: true
                    placeholderText: qsTr("搜索功能、摘要或十六进制报文")
                    onTextEdited: frameSearchDelay.restart()
                }
                ComboBox {
                    visible: root.currentTab === 1
                    Layout.preferredWidth: 96
                    model: [qsTr("全部方向"), qsTr("发送"), qsTr("接收")]
                    onActivated: root.logController.frameDirectionFilter = currentIndex === 1 ? "tx" : currentIndex === 2 ? "rx" : ""
                }
                ComboBox {
                    visible: root.currentTab === 1
                    Layout.preferredWidth: 110
                    model: root.optionModel(root.logController.frameLayerOptions)
                    onActivated: root.logController.frameLayerFilter = currentIndex === 0 ? "" : currentText
                }
                ComboBox {
                    visible: root.currentTab === 1
                    Layout.preferredWidth: 132
                    model: root.optionModel(root.logController.frameFunctionOptions)
                    onActivated: root.logController.frameFunctionFilter = currentIndex === 0 ? "" : currentText
                }

                ToolButton {
                    text: qsTr("复制")
                    enabled: root.currentTab === 0 ? root.logController.selectedEventCount > 0 : root.logController.selectedFrameCount > 0
                    onClicked: root.currentTab === 0 ? root.logController.copySelectedEvents() : root.logController.copySelectedFrames()
                }
                ToolButton {
                    text: qsTr("导出")
                    enabled: root.currentTab === 0 ? root.logController.eventCount > 0 : root.logController.frameCount > 0
                    onClicked: {
                        root.exportRequested(root.currentTab === 0 ? "events" : "frames");
                        exportDialog.open();
                    }
                }
                ToolButton {
                    text: root.detailsExpanded ? qsTr("收起详情") : qsTr("展开详情")
                    onClicked: root.detailsExpanded = !root.detailsExpanded
                }
                ToolButton {
                    text: qsTr("清空")
                    onClicked: root.currentTab === 0 ? root.logController.clearEvents() : root.logController.clearFrames()
                }
            }
        }

        SplitView {
            id: mainSplit
            Layout.fillWidth: true
            Layout.fillHeight: true
            orientation: width >= 1180 ? Qt.Horizontal : Qt.Vertical

            StackLayout {
                currentIndex: root.currentTab
                SplitView.fillWidth: true
                SplitView.fillHeight: true
                SplitView.minimumWidth: 520
                SplitView.minimumHeight: 260

                Item {
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 30
                            color: "#edf4fd"
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                spacing: 8
                                Label {
                                    text: qsTr("时间")
                                    Layout.preferredWidth: 100
                                    font.weight: Font.DemiBold
                                }
                                Label {
                                    text: qsTr("级别")
                                    Layout.preferredWidth: 60
                                    font.weight: Font.DemiBold
                                }
                                Label {
                                    text: qsTr("分类")
                                    Layout.preferredWidth: 96
                                    font.weight: Font.DemiBold
                                }
                                Label {
                                    text: qsTr("通道 / 会话")
                                    Layout.preferredWidth: 160
                                    font.weight: Font.DemiBold
                                }
                                Label {
                                    text: qsTr("事件内容")
                                    Layout.fillWidth: true
                                    font.weight: Font.DemiBold
                                }
                                Label {
                                    text: qsTr("关联号")
                                    Layout.preferredWidth: 108
                                    font.weight: Font.DemiBold
                                }
                            }
                        }

                        ListView {
                            id: eventList
                            objectName: "lsv_communicationlog_events"
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: root.logController.eventModel
                            boundsBehavior: Flickable.StopAtBounds
                            ScrollBar.vertical: ScrollBar {}
                            onMovementStarted: {
                                if (atYEnd)
                                    return;
                                root.eventFollowSuspended = true;
                            }
                            delegate: Rectangle {
                                required property int index
                                required property string timestampText
                                required property string severity
                                required property string categoryLabel
                                required property string channelId
                                required property string sessionId
                                required property string summary
                                required property string correlationId
                                required property bool selected

                                width: eventList.width
                                height: 38
                                color: selected ? Theme.accentSoft : index % 2 ? Theme.surfaceMuted : Theme.surface
                                border.color: selected ? Theme.accent : "transparent"

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 10
                                    anchors.rightMargin: 10
                                    spacing: 8
                                    Label {
                                        text: timestampText
                                        Layout.preferredWidth: 100
                                        font.family: "Consolas"
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        text: severity
                                        Layout.preferredWidth: 60
                                        color: severity === "error" ? Theme.danger : severity === "warning" ? Theme.warning : Theme.secondaryText
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        text: categoryLabel
                                        Layout.preferredWidth: 96
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        text: channelId + (sessionId ? " / " + sessionId : "")
                                        Layout.preferredWidth: 160
                                        elide: Text.ElideMiddle
                                    }
                                    Label {
                                        text: summary
                                        Layout.fillWidth: true
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        text: correlationId || "-"
                                        Layout.preferredWidth: 108
                                        elide: Text.ElideMiddle
                                        color: Theme.secondaryText
                                    }
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    acceptedButtons: Qt.LeftButton
                                    onClicked: root.logController.selectEventRow(index, root.selectionMode(mouse))
                                    onDoubleClicked: root.detailsExpanded = true
                                }
                            }
                        }
                    }
                }

                Item {
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 30
                            color: "#edf4fd"
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                spacing: 8
                                Label {
                                    text: qsTr("时间")
                                    Layout.preferredWidth: 100
                                    font.weight: Font.DemiBold
                                }
                                Label {
                                    text: qsTr("方向")
                                    Layout.preferredWidth: 48
                                    font.weight: Font.DemiBold
                                }
                                Label {
                                    text: qsTr("层级")
                                    Layout.preferredWidth: 76
                                    font.weight: Font.DemiBold
                                }
                                Label {
                                    text: qsTr("功能")
                                    Layout.preferredWidth: 140
                                    font.weight: Font.DemiBold
                                }
                                Label {
                                    text: qsTr("长度")
                                    Layout.preferredWidth: 58
                                    font.weight: Font.DemiBold
                                }
                                Label {
                                    text: qsTr("报文预览")
                                    Layout.fillWidth: true
                                    font.weight: Font.DemiBold
                                }
                                Label {
                                    text: qsTr("解析")
                                    Layout.preferredWidth: 70
                                    font.weight: Font.DemiBold
                                }
                            }
                        }

                        ListView {
                            id: frameList
                            objectName: "lsv_communicationlog_frames"
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: root.logController.frameModel
                            boundsBehavior: Flickable.StopAtBounds
                            ScrollBar.vertical: ScrollBar {}
                            onMovementStarted: {
                                if (atYEnd)
                                    return;
                                root.frameFollowSuspended = true;
                            }
                            delegate: Rectangle {
                                required property int index
                                required property string timestampText
                                required property string direction
                                required property string layerLabel
                                required property string functionLabel
                                required property int originalByteCount
                                required property string previewHex
                                required property bool previewTruncated
                                required property string parseState
                                required property bool selected

                                width: frameList.width
                                height: 38
                                color: selected ? Theme.accentSoft : index % 2 ? Theme.surfaceMuted : Theme.surface
                                border.color: selected ? Theme.accent : "transparent"

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 10
                                    anchors.rightMargin: 10
                                    spacing: 8
                                    Label {
                                        text: timestampText
                                        Layout.preferredWidth: 100
                                        font.family: "Consolas"
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        text: direction === "tx" ? qsTr("发送") : direction === "rx" ? qsTr("接收") : direction
                                        Layout.preferredWidth: 48
                                        color: direction === "tx" ? Theme.accent : Theme.success
                                    }
                                    Label {
                                        text: layerLabel
                                        Layout.preferredWidth: 76
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        text: functionLabel
                                        Layout.preferredWidth: 140
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        text: originalByteCount
                                        Layout.preferredWidth: 58
                                        horizontalAlignment: Text.AlignRight
                                    }
                                    Label {
                                        text: previewHex + (previewTruncated ? " …" : "")
                                        Layout.fillWidth: true
                                        font.family: "Consolas"
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        text: parseState === "parsed" ? qsTr("已解析") : parseState === "error" ? qsTr("失败") : qsTr("未解析")
                                        Layout.preferredWidth: 70
                                        color: parseState === "error" ? Theme.danger : Theme.secondaryText
                                    }
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    acceptedButtons: Qt.LeftButton
                                    onClicked: root.logController.selectFrameRow(index, root.selectionMode(mouse))
                                    onDoubleClicked: root.detailsExpanded = true
                                }
                            }
                        }
                    }
                }
            }

            Rectangle {
                visible: root.detailsExpanded
                SplitView.preferredWidth: Math.max(360, mainSplit.width * 0.34)
                SplitView.preferredHeight: Math.max(230, mainSplit.height * 0.4)
                SplitView.minimumWidth: 320
                SplitView.minimumHeight: 200
                color: Theme.surface
                border.color: Theme.divider

                StackLayout {
                    anchors.fill: parent
                    currentIndex: root.currentTab

                    ColumnLayout {
                        spacing: 8
                        Label {
                            Layout.margins: 12
                            Layout.bottomMargin: 0
                            text: root.logController.selectedEventSummary || qsTr("请选择一条通信事件")
                            color: Theme.primaryText
                            font.weight: Font.DemiBold
                            wrapMode: Text.Wrap
                            Layout.fillWidth: true
                        }
                        TextArea {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.leftMargin: 8
                            Layout.rightMargin: 8
                            readOnly: true
                            wrapMode: TextEdit.Wrap
                            text: root.logController.selectedEventDetail + (root.logController.selectedEventCorrelationId ? "\n\n" + qsTr("关联号：") + root.logController.selectedEventCorrelationId : "")
                            placeholderText: qsTr("事件详情、原因与上下文将在这里显示")
                        }
                        AppButton {
                            Layout.alignment: Qt.AlignRight
                            Layout.margins: 10
                            text: qsTr("查看关联报文")
                            enabled: root.logController.selectedEventHasRelatedFrames
                            onClicked: root.logController.showRelatedFrames()
                        }
                    }

                    ColumnLayout {
                        spacing: 0
                        RowLayout {
                            Layout.fillWidth: true
                            Layout.margins: 8
                            Label {
                                text: root.logController.selectedFrameSummary || qsTr("请选择一条报文")
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                                color: Theme.primaryText
                                font.weight: Font.DemiBold
                            }
                            ToolButton {
                                text: qsTr("字段")
                                checkable: true
                                checked: root.detailTab === 0
                                onClicked: root.detailTab = 0
                            }
                            ToolButton {
                                text: qsTr("原始")
                                checkable: true
                                checked: root.detailTab === 1
                                onClicked: root.detailTab = 1
                            }
                            ToolButton {
                                text: qsTr("上下文")
                                checkable: true
                                checked: root.detailTab === 2
                                onClicked: root.detailTab = 2
                            }
                        }
                        StackLayout {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            currentIndex: root.detailTab

                            ListView {
                                id: fieldList
                                objectName: "lsv_communicationlog_fields"
                                clip: true
                                model: root.logController.fieldModel
                                ScrollBar.vertical: ScrollBar {}
                                delegate: Rectangle {
                                    required property int index
                                    required property string name
                                    required property string value
                                    required property string description
                                    required property int depth
                                    required property bool valid
                                    width: fieldList.width
                                    height: 34
                                    color: index % 2 ? Theme.surfaceMuted : Theme.surface
                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 10 + depth * 14
                                        anchors.rightMargin: 10
                                        Label {
                                            text: name
                                            Layout.preferredWidth: 140
                                            elide: Text.ElideRight
                                            color: valid ? Theme.primaryText : Theme.danger
                                        }
                                        Label {
                                            text: value
                                            Layout.preferredWidth: 130
                                            elide: Text.ElideRight
                                            font.family: "Consolas"
                                        }
                                        Label {
                                            text: description
                                            Layout.fillWidth: true
                                            elide: Text.ElideRight
                                            color: Theme.secondaryText
                                        }
                                    }
                                }
                            }

                            ColumnLayout {
                                spacing: 0
                                RowLayout {
                                    Layout.fillWidth: true
                                    Layout.leftMargin: 8
                                    Layout.rightMargin: 8
                                    Label {
                                        text: qsTr("完整原始报文 · %1 字节").arg(root.logController.selectedFrameByteCount)
                                        Layout.fillWidth: true
                                        color: Theme.secondaryText
                                    }
                                    CheckBox {
                                        text: qsTr("自动换行")
                                        checked: root.wrapHex
                                        onToggled: root.wrapHex = checked
                                    }
                                }
                                TextArea {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    readOnly: true
                                    text: root.logController.selectedFrameHex
                                    font.family: "Consolas"
                                    wrapMode: root.wrapHex ? TextEdit.WrapAnywhere : TextEdit.NoWrap
                                    placeholderText: qsTr("原始报文不可用")
                                }
                            }

                            TextArea {
                                readOnly: true
                                wrapMode: TextEdit.Wrap
                                text: root.logController.selectedFrameContext + "\n\nASCII\n" + root.logController.selectedFrameAscii + (root.logController.selectedFrameParseError ? "\n\n" + qsTr("解析错误：") + root.logController.selectedFrameParseError : "")
                                placeholderText: qsTr("通道、会话、端点及解析状态将在这里显示")
                            }
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 32
            color: Theme.surfaceMuted
            border.color: Theme.divider

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 12

                Label {
                    text: root.currentTab === 0 ? qsTr("显示 %1 / 保留 %2 条事件").arg(root.logController.eventCount).arg(root.logController.eventTotalCount) : qsTr("显示 %1 / 保留 %2 条报文").arg(root.logController.frameCount).arg(root.logController.frameTotalCount)
                    color: Theme.secondaryText
                }
                Label {
                    visible: root.logController.paused || root.logController.newEventCount + root.logController.newFrameCount > 0 || root.logController.omittedEventCount + root.logController.omittedFrameCount > 0
                    text: qsTr("待刷新 事件 %1 / 报文 %2；已省略 事件 %3 / 报文 %4").arg(root.logController.pendingEventCount).arg(root.logController.pendingFrameCount).arg(root.logController.omittedEventCount).arg(root.logController.omittedFrameCount)
                    color: root.logController.omittedEventCount + root.logController.omittedFrameCount > 0 ? Theme.warning : Theme.secondaryText
                }
                Item {
                    Layout.fillWidth: true
                }
                Label {
                    visible: root.currentTab === 1
                    text: root.logController.previewByteLimit > 0 ? qsTr("预览上限 %1 B").arg(root.logController.previewByteLimit) : qsTr("预览上限待调用方配置")
                    color: Theme.mutedText
                }
                ToolButton {
                    text: qsTr("跳到最新")
                    visible: (root.currentTab === 0 && root.eventFollowSuspended) || (root.currentTab === 1 && root.frameFollowSuspended) || root.logController.newEventCount + root.logController.newFrameCount > 0
                    onClicked: root.scrollToLatest()
                }
                Label {
                    visible: root.logController.errorMessage.length > 0
                    text: root.logController.errorMessage
                    color: Theme.danger
                    elide: Text.ElideRight
                    Layout.maximumWidth: 260
                }
                Label {
                    visible: root.logController.errorMessage.length === 0 && root.logController.statusMessage.length > 0
                    text: root.logController.statusMessage
                    color: Theme.success
                    elide: Text.ElideRight
                    Layout.maximumWidth: 260
                }
            }
        }
    }
}
