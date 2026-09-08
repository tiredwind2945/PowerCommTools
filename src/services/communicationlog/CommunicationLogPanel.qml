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
    property bool eventFollowSuspended: false
    property bool frameFollowSuspended: false
    readonly property bool compact: height < 520
    readonly property bool sideBySide: width >= 980
    readonly property bool inlineDetails: !compact && detailsExpanded
    readonly property int rowHeight: compact ? 30 : 37
    readonly property int gutter: compact ? 12 : 22
    readonly property int tableGutter: compact ? 12 : 32
    readonly property int bodySize: compact ? Theme.fontSmall : Theme.fontBody
    readonly property int timeWidth: compact ? 100 : 132
    readonly property int directionWidth: compact ? 44 : 103
    readonly property int categoryWidth: compact ? 68 : 113
    readonly property int functionWidth: compact ? 90 : 184
    readonly property color ink: Theme.primaryText
    readonly property color ruleColor: Theme.divider
    property int exportTab: 0
    signal exportRequested(string recordKind)
    contentPadding: 0
    radius: Theme.radius
    clip: true
    function selectEvent(row, modifiers) {
        currentTab = 0;
        logController.selectEventRow(row, selectionMode(modifiers));
        logController.followSelectedEvent = true;
    }
    function selectionMode(modifiers) { return modifiers & Qt.ShiftModifier ? 2 : modifiers & Qt.ControlModifier ? 1 : 0; }
    function showDetails(tab) {
        currentTab = tab;
        if (!compact) detailsExpanded = true;
        else detailDialog.open();
    }
    function beginExport(tab) {
        exportTab = tab;
        exportRequested(tab === 0 ? "events" : "frames");
        exportDialog.open();
    }
    function scrollToLatest() {
        eventList.positionViewAtEnd(); frameList.positionViewAtEnd();
        eventFollowSuspended = false; frameFollowSuspended = false;
        logController.acknowledgePendingCounts();
    }
    function resetFilters() { searchDelay.stop(); logController.resetFilters(); }
    function severityText(value) { return ({"info": qsTr("信息"), "warning": qsTr("警告"), "error": qsTr("错误"), "debug": qsTr("调试")})[value] || value; }
    function directionText(value) { return value === "tx" ? qsTr("发送") : value === "rx" ? qsTr("接收") : value; }
    CommunicationLogController { id: internalController }

    component Cell: Label {
        Layout.minimumWidth: 0
        elide: Text.ElideRight
        color: root.ink
        font.pixelSize: root.bodySize
    }
    component Rule: Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: root.ruleColor }
    component Action: Button {
        id: actionControl
        property bool outlined: false
        property bool accent: false
        implicitHeight: root.compact ? 28 : 34
        leftPadding: 10; rightPadding: 10
        font.pixelSize: root.bodySize
        contentItem: Text {
            text: actionControl.text
            color: actionControl.accent ? Theme.accent : root.ink
            opacity: actionControl.enabled ? 1 : 0.4
            font: actionControl.font
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
        }
        background: Rectangle {
            radius: Theme.radiusSmall
            color: actionControl.down || actionControl.hovered ? Theme.accentSoft : "transparent"
            border.width: actionControl.outlined || actionControl.activeFocus ? 1 : 0
            border.color: actionControl.accent || actionControl.activeFocus ? Theme.accent : root.ruleColor
        }
    }
    component FilterBox: ComboBox {
        id: filterControl
        property string caption
        property var choices: []
        property var labels: ({})
        property string filterValue: ""
        property bool severityLabels: false
        signal chosen(string value)
        implicitHeight: root.compact ? 28 : 34
        implicitWidth: 150
        leftPadding: 0; rightPadding: 28
        model: [caption].concat(choices.map(value => severityLabels ? root.severityText(value) : (labels[value] || value)))
        currentIndex: Math.max(0, choices.indexOf(filterValue) + 1)
        onActivated: chosen(currentIndex === 0 ? "" : choices[currentIndex - 1])
        font.pixelSize: root.bodySize
        Accessible.name: caption
        contentItem: Text {
            leftPadding: 12
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            text: filterControl.displayText
            color: root.ink
            font: filterControl.font
        }
        indicator: ModernIcon {
            name: "chevron"; rotation: 90; iconSize: 14; iconColor: root.ink
            x: filterControl.width - 24; y: (filterControl.height - height) / 2
        }
        background: Rectangle { color: Theme.surface; radius: Theme.radiusSmall; border.color: filterControl.activeFocus ? Theme.accent : Theme.border }
    }
    component Toggle: CheckBox {
        id: toggleControl
        implicitHeight: root.compact ? 28 : 34
        spacing: 8
        font.pixelSize: root.bodySize
        indicator: Rectangle {
            x: toggleControl.leftPadding; y: (toggleControl.height - height) / 2
            width: root.compact ? 18 : 21; height: width; radius: 1
            color: toggleControl.checked ? Theme.accent : Theme.surface
            border.color: toggleControl.activeFocus ? Theme.accent : toggleControl.checked ? Theme.accent : Theme.border
            ModernIcon { anchors.centerIn: parent; name: "check"; iconSize: 17; iconColor: "white"; visible: toggleControl.checked }
        }
        contentItem: Text {
            text: toggleControl.text; font: toggleControl.font; color: root.ink
            leftPadding: toggleControl.indicator.width + toggleControl.spacing
            verticalAlignment: Text.AlignVCenter
        }
    }
    component EmptyHint: Label {
        anchors.centerIn: parent
        width: Math.max(0, parent.width - 32)
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        color: Theme.secondaryText
        font.pixelSize: root.bodySize
    }
    component DetailRows: ScrollView {
        id: detailRows
        property var rows: []
        clip: true
        contentWidth: availableWidth
        ColumnLayout {
            width: detailRows.availableWidth
            spacing: 4
            Repeater {
                model: detailRows.rows
                RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignTop
                    spacing: 12
                    Cell { text: modelData[0]; Layout.preferredWidth: 90; Layout.alignment: Qt.AlignTop }
                    TextEdit {
                        Layout.fillWidth: true
                        text: modelData[1] || "—"
                        readOnly: true; selectByMouse: true
                        wrapMode: TextEdit.Wrap
                        font.pixelSize: root.bodySize
                        color: root.ink
                    }
                }
            }
        }
    }
    component EventDetails: ColumnLayout {
        id: eventDetails
        readonly property var record: root.logController.selectedEventData
        spacing: 0
        DetailRows {
            Layout.fillWidth: true; Layout.fillHeight: true; Layout.minimumHeight: 0
            rows: root.logController.selectedEventSummary ? [
                [qsTr("所属连接："), (eventDetails.record.remoteEndpoint || eventDetails.record.session) + (eventDetails.record.localEndpoint ? qsTr(" （本端 %1）").arg(eventDetails.record.localEndpoint) : "")],
                [qsTr("触发时间："), eventDetails.record.timestamp],
                [qsTr("类别说明："), eventDetails.record.category],
                [qsTr("事件内容："), eventDetails.record.summary],
                [qsTr("说明："), eventDetails.record.detail]
            ] : [[qsTr("事件详情："), qsTr("请选择一条通信事件")]]
        }
        Action {
            Layout.alignment: Qt.AlignRight
            implicitHeight: 24
            accent: true
            text: root.logController.followSelectedEvent ? qsTr("查看全部报文") : qsTr("查看关联报文")
            enabled: root.logController.followSelectedEvent || root.logController.selectedEventHasRelatedFrames
            onClicked: {
                if (root.logController.followSelectedEvent) root.logController.followSelectedEvent = false;
                else root.logController.showRelatedFrames();
            }
        }
    }
    component FrameDetails: ColumnLayout {
        id: frameDetails
        readonly property var record: root.logController.selectedFrameData
        property int selectedTab: 0
        spacing: 0
        TabBar {
            Layout.fillWidth: true
            implicitHeight: 40
            currentIndex: frameDetails.selectedTab
            background: Rectangle { color: "white"; Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: root.ruleColor } }
            Repeater {
                model: [qsTr("摘要"), qsTr("原始报文"), qsTr("上下文")]
                TabButton {
                    required property int index
                    required property string modelData
                    width: index === 0 ? 84 : 112
                    height: 40
                    text: modelData
                    onClicked: frameDetails.selectedTab = index
                    contentItem: Text { text: modelData; color: frameDetails.selectedTab === index ? Theme.accent : "#556277"; font.pixelSize: 15; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignHCenter }
                    background: Rectangle { color: "transparent"; Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 2; color: Theme.accent; visible: frameDetails.selectedTab === index } }
                }
            }
        }
        StackLayout {
            Layout.fillWidth: true; Layout.fillHeight: true; Layout.minimumHeight: 0
            Layout.topMargin: 12; Layout.leftMargin: root.gutter; Layout.rightMargin: root.gutter
            currentIndex: frameDetails.selectedTab
            DetailRows {
                rows: root.logController.selectedFrameSummary ? [
                    [qsTr("方向："), root.directionText(frameDetails.record.direction)],
                    [qsTr("对端地址："), frameDetails.record.remoteEndpoint],
                    [qsTr("本端地址："), frameDetails.record.localEndpoint],
                    [qsTr("功能："), frameDetails.record.function],
                    [qsTr("说明："), frameDetails.record.summary],
                    [qsTr("时间："), frameDetails.record.timestamp],
                    [qsTr("原始长度："), qsTr("%1 字节").arg(frameDetails.record.byteCount)],
                    [qsTr("解析状态："), root.logController.selectedFrameParseState === "parsed" ? qsTr("已解析") : root.logController.selectedFrameParseState === "error" ? qsTr("解析失败") : qsTr("尚无解析结果")]
                ] : [[qsTr("报文详情："), qsTr("请选择一条报文")]]
            }
            ScrollView {
                clip: true
                TextArea { readOnly: true; selectByMouse: true; wrapMode: TextEdit.WrapAnywhere; font.family: "Consolas"; font.pixelSize: root.bodySize; color: root.ink; text: root.logController.selectedFrameHex; placeholderText: qsTr("原始报文不可用"); background: Rectangle { color: "white" } }
            }
            ColumnLayout {
                ScrollView {
                    Layout.fillWidth: true; Layout.fillHeight: true; Layout.minimumHeight: 0
                    TextArea {
                        readOnly: true; selectByMouse: true; wrapMode: TextEdit.Wrap; font.pixelSize: root.bodySize; color: root.ink
                        text: root.logController.selectedFrameContext + (root.logController.selectedFrameParseError ? "\n" + root.logController.selectedFrameParseError : "")
                              + (root.logController.selectedFrameAscii ? "\nASCII  " + root.logController.selectedFrameAscii : "")
                        background: Rectangle { color: "white" }
                    }
                }
                ListView {
                    objectName: "lsv_communicationlog_fields"
                    Layout.fillWidth: true; Layout.fillHeight: true; Layout.minimumHeight: 0
                    clip: true
                    model: root.logController.fieldModel
                    ScrollBar.vertical: AppScrollBar {}
                    delegate: RowLayout {
                        required property string name
                        required property string value
                        required property string description
                        required property int depth
                        required property bool valid
                        width: ListView.view.width; height: 28
                        Cell { text: name; Layout.leftMargin: depth * 12; Layout.preferredWidth: 140; color: valid ? root.ink : Theme.danger }
                        Cell { text: value; Layout.preferredWidth: 100 }
                        Cell { text: description; Layout.fillWidth: true }
                    }
                }
            }
        }
    }

    Timer {
        id: searchDelay
        interval: 200
        onTriggered: { root.logController.eventSearchText = globalSearch.text; root.logController.frameSearchText = globalSearch.text; }
    }
    Connections {
        target: root.logController
        function onCountsChanged() {
            if (!root.autoScroll || root.logController.paused) return;
            if (!root.eventFollowSuspended) Qt.callLater(function() { eventList.positionViewAtEnd(); });
            if (!root.frameFollowSuspended) Qt.callLater(function() { frameList.positionViewAtEnd(); });
        }
        function onViewRequested(tabIndex) { root.currentTab = tabIndex; }
    }
    FileDialog {
        id: exportDialog
        fileMode: FileDialog.SaveFile
        nameFilters: root.exportTab === 0 ? [qsTr("文本文件 (*.txt)"), qsTr("JSON 文件 (*.json)")] : [qsTr("文本文件 (*.txt)"), qsTr("JSON 文件 (*.json)"), qsTr("PCAP 文件 (*.pcap)"), qsTr("PCAPNG 文件 (*.pcapng)")]
        onAccepted: {
            var filter = selectedNameFilter.name.toLowerCase();
            var format = filter.indexOf("pcapng") >= 0 ? "pcapng" : filter.indexOf("pcap") >= 0 ? "pcap" : filter.indexOf("json") >= 0 ? "json" : "txt";
            root.logController.exportCurrent(root.exportTab === 0 ? "events" : "frames", selectedFile, format);
        }
    }
    AppDialog {
        id: detailDialog
        objectName: "dlg_communicationlog_details"
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(900, parent ? parent.width - 32 : 900)
        height: Math.min(540, parent ? parent.height - 32 : 540)
        modal: true
        title: root.currentTab === 0 ? qsTr("事件详情") : qsTr("报文详情")
        standardButtons: Dialog.Close
        contentItem: StackLayout {
            currentIndex: root.currentTab
            EventDetails {}
            FrameDetails {}
        }
    }
    AppMenu {
        id: exportMenu
        AppMenuItem { text: qsTr("导出事件…"); enabled: root.logController.eventCount > 0; onTriggered: root.beginExport(0) }
        AppMenuItem { text: qsTr("导出报文…"); enabled: root.logController.frameCount > 0; onTriggered: root.beginExport(1) }
    }
    AppMenu {
        id: moreMenu
        AppMenuItem { text: qsTr("复制选中事件"); enabled: root.logController.selectedEventCount > 0; onTriggered: root.logController.copySelectedEvents() }
        AppMenuItem { text: qsTr("复制选中报文"); enabled: root.logController.selectedFrameCount > 0; onTriggered: root.logController.copySelectedFrames() }
        MenuSeparator {}
        AppMenuItem { text: qsTr("报文筛选…"); onTriggered: extraFilters.open() }
        AppMenuItem { text: qsTr("重置所有筛选"); onTriggered: root.resetFilters() }
        AppMenuItem { text: qsTr("定位关联事件"); enabled: root.logController.selectedFrameCorrelationId.length > 0; onTriggered: root.logController.showRelatedEvents() }
        MenuSeparator {}
        AppMenuItem { text: qsTr("查看事件详情"); onTriggered: root.showDetails(0) }
        AppMenuItem { text: qsTr("查看报文详情"); onTriggered: root.showDetails(1) }
        AppMenuItem { text: qsTr("收起详情"); visible: root.inlineDetails; onTriggered: root.detailsExpanded = false }
        MenuSeparator {}
        AppMenuItem { text: qsTr("清空全部事件"); onTriggered: root.logController.clearEvents() }
        AppMenuItem { text: qsTr("清空全部报文"); onTriggered: root.logController.clearFrames() }
    }
    Popup {
        id: extraFilters
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 320; padding: 18; modal: true
        contentItem: ColumnLayout {
            Cell { text: qsTr("报文筛选"); font.bold: true }
            FilterBox { Layout.fillWidth: true; caption: qsTr("全部方向"); choices: ["tx", "rx"]; labels: ({"tx": qsTr("发送"), "rx": qsTr("接收")}); filterValue: root.logController.frameDirectionFilter; onChosen: value => root.logController.frameDirectionFilter = value }
            FilterBox { Layout.fillWidth: true; caption: qsTr("全部层级"); choices: root.logController.frameLayerOptions; labels: root.logController.frameLayerLabels; filterValue: root.logController.frameLayerFilter; onChosen: value => root.logController.frameLayerFilter = value }
            FilterBox { Layout.fillWidth: true; caption: qsTr("全部功能"); choices: root.logController.frameFunctionOptions; labels: root.logController.frameFunctionLabels; filterValue: root.logController.frameFunctionFilter; onChosen: value => root.logController.frameFunctionFilter = value }
            Action { text: qsTr("完成"); Layout.alignment: Qt.AlignRight; onClicked: extraFilters.close() }
        }
    }
    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: root.compact ? 38 : 46
            color: Theme.surface
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: root.gutter; anchors.rightMargin: root.gutter
                spacing: root.compact ? 8 : 12
                Cell { text: qsTr("通信日志"); font.pixelSize: root.compact ? Theme.fontSection : 16; font.weight: Font.Bold }
                Cell { text: root.logController.protocolDisplayName; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall; Layout.fillWidth: true }
                Toggle {
                    objectName: "btn_communicationlog_pause"
                    text: qsTr("暂停显示"); checked: root.logController.paused
                    onClicked: root.logController.paused = !root.logController.paused
                    ToolTip.visible: hovered; ToolTip.text: qsTr("暂停显示不会停止协议采集")
                }
                Toggle { objectName: "chk_communicationlog_autoscroll"; text: qsTr("自动跟随"); checked: root.autoScroll; onClicked: { root.autoScroll = !root.autoScroll; if (root.autoScroll) root.scrollToLatest(); } }
                Action {
                    outlined: true
                    text: qsTr("导出…")
                    implicitWidth: root.compact ? 72 : 92
                    rightPadding: 26
                    onClicked: exportMenu.popup()
                    ModernIcon { name: "chevron"; rotation: 90; iconSize: 12; iconColor: root.ink; anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter }
                }
                Rectangle { width: 1; height: 22; color: root.ruleColor }
                Action {
                    implicitWidth: 30
                    Accessible.name: qsTr("更多操作")
                    onClicked: moreMenu.popup()
                    contentItem: AppIcon { name: "more"; iconSize: 20; iconColor: root.ink; rotation: 90 }
                }
            }
            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: root.ruleColor }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: root.compact ? 34 : 42
            color: Theme.surface
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: root.gutter; anchors.rightMargin: root.gutter; spacing: root.compact ? 8 : 12
                Cell { visible: !root.compact; text: qsTr("通信对象"); font.weight: Font.Medium }
                FilterBox {
                    objectName: "cmb_communicationlog_channel"
                    visible: choices.length > 1 || filterValue.length > 0
                    caption: qsTr("全部通道"); choices: root.logController.channelOptions; filterValue: root.logController.channelFilter
                    Layout.preferredWidth: 140
                    onChosen: value => root.logController.channelFilter = value
                }
                FilterBox {
                    objectName: "cmb_communicationlog_session"
                    caption: qsTr("全部会话"); choices: root.logController.sessionOptions; labels: root.logController.sessionLabels
                    filterValue: root.logController.sessionFilter
                    Layout.preferredWidth: root.compact ? 176 : 214
                    onChosen: value => root.logController.sessionFilter = value
                }
                AppTextField {
                    id: globalSearch
                    objectName: "le_communicationlog_search"
                    Layout.preferredWidth: root.compact ? 240 : 388
                    Layout.minimumWidth: 80
                    implicitHeight: root.compact ? 28 : 34
                    leftPadding: 36
                    font.pixelSize: root.bodySize
                    color: root.ink; placeholderTextColor: Theme.mutedText
                    selectByMouse: true
                    text: root.logController.eventSearchText
                    placeholderText: qsTr("搜索事件或报文")
                    onTextEdited: searchDelay.restart()
                    ModernIcon { name: "search"; iconColor: Theme.secondaryText; iconSize: 18; anchors.left: parent.left; anchors.leftMargin: 10; anchors.verticalCenter: parent.verticalCenter }
                    background: Rectangle { color: Theme.surface; radius: Theme.radiusSmall; border.color: globalSearch.activeFocus ? Theme.accent : Theme.border }
                }
                Item { Layout.fillWidth: true }
            }
            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: root.ruleColor }
        }
        RowLayout {
            visible: !root.sideBySide
            Layout.fillWidth: true
            Action { text: qsTr("通信事件"); accent: root.currentTab === 0; onClicked: root.currentTab = 0 }
            Action { text: qsTr("协议报文"); accent: root.currentTab === 1; onClicked: root.currentTab = 1 }
            Item { Layout.fillWidth: true }
        }
        SplitView {
            id: panes
            Layout.fillWidth: true; Layout.fillHeight: true
            orientation: Qt.Horizontal
            clip: true
            handle: Rectangle {
                implicitWidth: root.compact ? 2 : 12
                color: SplitHandle.hovered ? Theme.accentSoft : Theme.surface
                Rectangle { anchors.left: parent.left; width: 1; height: parent.height; color: root.ruleColor }
                Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: root.ruleColor }
            }
            ColumnLayout {
                id: eventPane
                visible: root.sideBySide || root.currentTab === 0
                SplitView.preferredWidth: panes.width * 0.493
                SplitView.minimumWidth: root.sideBySide ? 440 : 0
                SplitView.fillHeight: true
                spacing: 0
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: root.compact ? 28 : 38
                    color: Theme.surface
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: root.gutter; anchors.rightMargin: 12; spacing: 12
                        Cell { text: (root.logController.relatedEventsOnly ? qsTr("关联事件  %1") : qsTr("通信事件  %1")).arg(root.logController.eventCount); font.pixelSize: root.compact ? Theme.fontSmall : Theme.fontSection; font.weight: Font.Bold; color: Theme.primaryText; Layout.fillWidth: true }
                        FilterBox { caption: qsTr("全部级别"); severityLabels: true; choices: root.logController.eventSeverityOptions; filterValue: root.logController.eventSeverityFilter; Layout.preferredWidth: root.compact ? 104 : 150; onChosen: value => root.logController.eventSeverityFilter = value }
                        FilterBox { caption: qsTr("全部分类"); choices: root.logController.eventCategoryOptions; labels: root.logController.eventCategoryLabels; filterValue: root.logController.eventCategoryFilter; Layout.preferredWidth: root.compact ? 122 : eventPane.width * 0.40; onChosen: value => root.logController.eventCategoryFilter = value }
                    }
                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: root.ruleColor }
                }
                Rectangle {
                    visible: !root.compact
                    Layout.fillWidth: true; Layout.preferredHeight: 32
                    color: Theme.surfaceMuted
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: root.tableGutter; anchors.rightMargin: root.tableGutter; spacing: 8
                        Cell { text: qsTr("时间"); Layout.preferredWidth: root.timeWidth; font.weight: Font.DemiBold }
                        Cell { text: qsTr("级别"); Layout.preferredWidth: root.directionWidth; font.weight: Font.DemiBold }
                        Cell { text: qsTr("分类"); Layout.preferredWidth: root.categoryWidth; font.weight: Font.DemiBold }
                        Cell { text: qsTr("事件内容"); Layout.fillWidth: true; font.weight: Font.DemiBold }
                    }
                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: root.ruleColor }
                }
ListView {
                    id: eventList
                    objectName: "lsv_communicationlog_events"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 0
                    clip: true
                    model: root.logController.eventModel
                    keyNavigationEnabled: true
                    activeFocusOnTab: true
                    Keys.onUpPressed: { currentIndex = Math.max(0, currentIndex - 1); root.selectEvent(currentIndex, 0); }
                    Keys.onDownPressed: { currentIndex = Math.min(count - 1, currentIndex + 1); root.selectEvent(currentIndex, 0); }
                    Keys.onReturnPressed: root.showDetails(0)
                    ScrollBar.vertical: AppScrollBar {}
                    onMovementStarted: root.eventFollowSuspended = true
                    EmptyHint { visible: eventList.count === 0; text: root.logController.eventTotalCount ? qsTr("无匹配事件，请调整筛选") : qsTr("暂无通信事件") }
                    delegate: Rectangle {
                        required property int index
                        required property string timestampText
                        required property string severity
                        required property string categoryLabel
                        required property string summary
                        required property bool selected
                        width: eventList.width
                        height: root.rowHeight
                        color: selected ? Theme.accentSoft : (index % 2 ? "#fbfdff" : Theme.surface)
 Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: root.ruleColor }
 Rectangle { visible: selected; width: 3; height: parent.height; color: Theme.accent }
                        RowLayout {
                            anchors.fill: parent; anchors.leftMargin: root.tableGutter; anchors.rightMargin: root.tableGutter; spacing: 8
                            Cell { text: timestampText; Layout.preferredWidth: root.timeWidth; color: Theme.secondaryText; font.pixelSize: root.compact ? 10 : root.bodySize }
                            Cell { text: root.severityText(severity); Layout.preferredWidth: root.directionWidth; color: severity === "error" ? Theme.danger : severity === "warning" ? "#976000" : (severity === "info" ? Theme.accent : root.ink) }
                            Cell { text: categoryLabel; Layout.preferredWidth: root.categoryWidth; color: Theme.secondaryText }
                            Cell { text: summary; Layout.fillWidth: true; color: Theme.secondaryText }
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: mouse => { eventList.forceActiveFocus(); eventList.currentIndex = index; root.selectEvent(index, mouse.modifiers); }
                            onDoubleClicked: root.showDetails(0)
                        }
                    }
                }
                Rule { visible: root.inlineDetails }
                EventDetails {
                    visible: root.inlineDetails
                    Layout.fillWidth: true
                    Layout.minimumHeight: 0
                    Layout.preferredHeight: Math.min(154, root.height * 0.214)
                    Layout.maximumHeight: Math.min(154, root.height * 0.214)
                    Layout.leftMargin: root.gutter; Layout.rightMargin: root.gutter; Layout.topMargin: 8; Layout.bottomMargin: 2
                }
            }
            ColumnLayout {
                visible: root.sideBySide || root.currentTab === 1
                SplitView.fillWidth: true; SplitView.fillHeight: true
                SplitView.minimumWidth: root.sideBySide ? 440 : 0
                spacing: 0
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: root.compact ? 28 : 38
                    color: Theme.surface
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: root.gutter; anchors.rightMargin: root.gutter; spacing: 24
                        Cell { text: (root.logController.followSelectedEvent ? qsTr("关联报文  %1") : qsTr("协议报文  %1")).arg(root.logController.frameCount); font.pixelSize: root.compact ? Theme.fontSmall : Theme.fontSection; font.weight: Font.Bold; color: Theme.primaryText; Layout.preferredWidth: root.compact ? 104 : 164 }
                        Action {
                            objectName: "btn_communicationlog_related"
                            outlined: true; accent: true
                            text: root.logController.followSelectedEvent ? qsTr("仅显示所选事件的关联报文") : qsTr("联动所选事件")
                            font.pixelSize: root.compact ? 12 : 13
                            implicitHeight: 26
                            rightPadding: root.logController.followSelectedEvent ? 28 : 10
                            onClicked: root.logController.followSelectedEvent = !root.logController.followSelectedEvent
                            AppIcon { visible: root.logController.followSelectedEvent; name: "close"; iconSize: 10; iconColor: Theme.accent; anchors.right: parent.right; anchors.rightMargin: 9; anchors.verticalCenter: parent.verticalCenter }
                        }
                        Item { Layout.fillWidth: true }
                    }
                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: root.ruleColor }
                }
                Rectangle {
                    visible: !root.compact
                    Layout.fillWidth: true; Layout.preferredHeight: 32
                    color: Theme.surfaceMuted
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: root.tableGutter; anchors.rightMargin: root.tableGutter; spacing: 8
                        Cell { text: qsTr("时间"); Layout.preferredWidth: root.timeWidth; font.weight: Font.DemiBold }
                        Cell { text: qsTr("方向"); Layout.preferredWidth: root.directionWidth; font.weight: Font.DemiBold }
                        Cell { text: qsTr("功能"); Layout.preferredWidth: root.functionWidth; font.weight: Font.DemiBold }
                        Cell { text: qsTr("说明"); Layout.fillWidth: true; font.weight: Font.DemiBold }
                    }
                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: root.ruleColor }
                }
ListView {
                    id: frameList
                    objectName: "lsv_communicationlog_frames"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 0
                    model: root.logController.frameModel
                    keyNavigationEnabled: true
                    activeFocusOnTab: true
                    Keys.onUpPressed: { currentIndex = Math.max(0, currentIndex - 1); root.logController.selectFrameRow(currentIndex); }
                    Keys.onDownPressed: { currentIndex = Math.min(count - 1, currentIndex + 1); root.logController.selectFrameRow(currentIndex); }
                    Keys.onReturnPressed: root.showDetails(1)
                    clip: true
                    ScrollBar.vertical: AppScrollBar {}
                    onMovementStarted: root.frameFollowSuspended = true
                    EmptyHint {
                        visible: frameList.count === 0
                        text: root.logController.followSelectedEvent
                            ? (root.logController.selectedEventSummary ? root.logController.selectedEventHasRelatedFrames ? qsTr("当前筛选下暂无关联报文") : qsTr("此事件未提供关联信息，可切换全部报文") : qsTr("选择左侧事件，或切换全部报文"))
                            : root.logController.frameTotalCount ? qsTr("无匹配报文，请调整筛选") : qsTr("暂无协议报文")
                    }
                    delegate: Rectangle {
                        required property int index
                        required property string timestampText
                        required property string direction
                        required property string functionLabel
                        required property string summary
                        required property int originalByteCount
                        required property bool selected
                        width: frameList.width
                        height: root.rowHeight
                        color: selected ? Theme.accentSoft : (index % 2 ? "#fbfdff" : Theme.surface)
 Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: root.ruleColor }
 Rectangle { visible: selected; width: 3; height: parent.height; color: Theme.accent }
                        RowLayout {
                            anchors.fill: parent; anchors.leftMargin: root.tableGutter; anchors.rightMargin: root.tableGutter; spacing: 8
                            Cell { text: timestampText; Layout.preferredWidth: root.timeWidth; color: Theme.secondaryText; font.pixelSize: root.compact ? 10 : root.bodySize }
                            Cell { text: direction.toLowerCase() === "tx" ? qsTr("发送") : direction.toLowerCase() === "rx" ? qsTr("接收") : direction; Layout.preferredWidth: root.directionWidth; color: direction.toLowerCase() === "tx" ? Theme.accent : "#087c62" }
                            Cell { text: functionLabel; Layout.preferredWidth: root.functionWidth; font.family: "Consolas" }
                            Cell { text: summary; Layout.fillWidth: true; color: Theme.secondaryText }

                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: mouse => { frameList.forceActiveFocus(); frameList.currentIndex = index; root.currentTab = 1; root.logController.selectFrameRow(index, root.selectionMode(mouse.modifiers)); }
                            onDoubleClicked: root.showDetails(1)
                        }
                    }
                }
                Rule { visible: root.inlineDetails }
                FrameDetails {
                    visible: root.inlineDetails
                    Layout.fillWidth: true
                    Layout.minimumHeight: 0
                    Layout.preferredHeight: Math.min(278, root.height * 0.386)
                    Layout.maximumHeight: Math.min(278, root.height * 0.386)
                    Layout.bottomMargin: 10
                }
            }
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: root.compact ? 24 : 38
            color: Theme.surface
            Rectangle { anchors.top: parent.top; width: parent.width; height: 1; color: root.ruleColor }
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: root.gutter; anchors.rightMargin: root.gutter; spacing: 12
                Cell {
                    text: root.logController.followSelectedEvent ? qsTr("当前关联条件：所选事件") : root.logController.relatedEventsOnly ? qsTr("当前关联条件：所选报文") : qsTr("事件 %1 · 报文 %2").arg(root.logController.eventCount).arg(root.logController.frameCount)
                    color: Theme.secondaryText
                }
                Cell { text: root.logController.errorMessage; color: Theme.danger; Layout.fillWidth: true }
                Action { visible: root.eventFollowSuspended || root.frameFollowSuspended; text: qsTr("跳到最新"); accent: true; onClicked: root.scrollToLatest() }
                Cell { visible: root.logController.pendingEventCount + root.logController.pendingFrameCount + root.logController.omittedEventCount + root.logController.omittedFrameCount > 0; text: qsTr("待刷新 %1 · 已省略 %2").arg(root.logController.pendingEventCount + root.logController.pendingFrameCount).arg(root.logController.omittedEventCount + root.logController.omittedFrameCount); color: Theme.secondaryText }
                Cell { text: root.logController.paused ? qsTr("显示已暂停") : qsTr("实时显示"); color: Theme.secondaryText }
            }
        }
    }
}
