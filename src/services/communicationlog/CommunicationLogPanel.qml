import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services

Panel {
    id: root
    property CommunicationLogController logController: internalController
    // 同一日志控制器可能被多个页面展示。只有当前可交互的面板可以
    // 自动滚动、确认新增计数或响应控制器发出的定位请求。
    property bool active: true
    property int currentTab: 0
    property bool autoScroll: true
    property bool detailsExpanded: false
    property Item eventDetailHost: null
    property bool searchExpanded: false
    property bool eventFollowSuspended: false
    property bool frameFollowSuspended: false
    property bool hexWrapEnabled: true
    readonly property bool compact: height < 520
    readonly property bool sideBySide: width >= 980
    readonly property bool inlineDetails: !compact && detailsExpanded
    readonly property bool showSourcePerRow:
        (logController.channelOptions.length > 1 && logController.channelFilter === "")
        || (logController.sessionOptions.length > 1 && logController.sessionFilter === "")
    readonly property int baseRowHeight: compact ? 30 : 37
    readonly property int rowHeight: baseRowHeight + (showSourcePerRow ? 16 : 0)
    readonly property int gutter: compact ? 12 : 22
    readonly property int tableGutter: compact ? 12 : 32
    readonly property int bodySize: compact ? Theme.fontSmall : Theme.fontBody
    readonly property int toolbarControlHeight: compact ? 28 : 34
    readonly property int timeWidth: compact ? 100 : 132
    readonly property int directionWidth: compact ? 44 : 103
    readonly property int categoryWidth: compact ? 68 : 113
    readonly property int functionWidth: compact ? 90 : 184
    readonly property color ink: Theme.primaryText
    readonly property color ruleColor: Theme.divider
    property int exportTab: 0
    signal exportRequested(string recordKind)
    // Keep controls and separators visually distinct from the rounded panel outline.
    contentPadding: 8
    radius: Theme.radius
    clip: true
    function selectEvent(row, modifiers) {
        currentTab = 0;
        logController.selectEventRow(row, selectionMode(modifiers));
        // Only enter linked-frame mode when the adapter supplied an explicit association.
        // Otherwise selecting an event must not hide otherwise useful protocol frames.
        if (logController.frameViewScope === "all" || logController.frameViewScope === "related")
            logController.followSelectedEvent = logController.selectedEventHasRelatedFrames;
        detailsExpanded = true;
        eventFollowSuspended = true;
        revealEventDetails();
    }
    function revealEventDetails() {
        Qt.callLater(function() {
            if (root.active && root.eventDetailHost && root.detailsExpanded) {
                eventList.forceLayout();
                eventList.positionViewAtIndex(root.eventDetailHost.index, ListView.Beginning);
            }
        });
    }
    function selectionMode(modifiers) { return modifiers & Qt.ShiftModifier ? 2 : modifiers & Qt.ControlModifier ? 1 : 0; }
    function showDetails(tab) {
        currentTab = tab;
        if (tab === 0 || !compact) detailsExpanded = true;
        else detailDialog.open();
        if (tab === 0) { eventFollowSuspended = true; revealEventDetails(); }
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
    function followLatestIfActive() {
        if (!active || !autoScroll || logController.paused) return;
        if (!eventFollowSuspended) Qt.callLater(function() {
            if (root.active && !root.eventFollowSuspended) eventList.positionViewAtEnd();
        });
        if (!frameFollowSuspended) Qt.callLater(function() {
            if (root.active && !root.frameFollowSuspended) frameList.positionViewAtEnd();
        });
        logController.acknowledgePendingCounts();
    }
    function resetFilters() { searchDelay.stop(); logController.resetFilters(); }
    function severityText(value) { return ({"info": qsTr("信息"), "warning": qsTr("警告"), "error": qsTr("错误"), "debug": qsTr("调试")})[value] || value; }
    function directionText(value) { return value === "tx" ? qsTr("发送") : value === "rx" ? qsTr("接收") : value; }
    function scopeDescription() {
        const channels = logController.channelOptions;
        const sessions = logController.sessionOptions;
        const labels = logController.sessionLabels;
        const channel = logController.channelFilter || (channels.length === 1 ? channels[0] : qsTr("全部"));
        const sessionId = logController.sessionFilter || (sessions.length === 1 ? sessions[0] : "");
        const session = sessionId ? (labels[sessionId] || sessionId)
            : sessions.length ? qsTr("全部") : qsTr("未记录");
        return qsTr("%1 · 通道 %2 · 会话 %3").arg(logController.protocolDisplayName).arg(channel).arg(session);
    }
    function sourceDescription(channelId, sessionId, remoteEndpoint) {
        const channel = logController.channelOptions.length > 1
            ? qsTr("通道 %1 · ").arg(channelId || qsTr("未记录")) : "";
        return channel + qsTr("对端 %1 · 会话 %2")
            .arg(remoteEndpoint || qsTr("未记录")).arg(sessionId || qsTr("未记录"));
    }
    function intervalText() {
        var micros = root.logController.selectedFrameIntervalUs;
        return micros < 0 ? "—" : qsTr("%1 ms").arg((micros / 1000).toFixed(2));
    }
    CommunicationLogController { id: internalController }
    EventDetails {
        id: eventDetailsPanel
        objectName: "grp_communicationlog_eventevidence"
        parent: root.eventDetailHost || root
        visible: root.eventDetailHost !== null && root.detailsExpanded
        x: root.tableGutter
        y: root.rowHeight + 10
        width: Math.max(0, parent.width - root.tableGutter * 2)
        height: Math.min(preferredContentHeight, Math.max(80, eventList.height - root.rowHeight - 20))
    }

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
        implicitHeight: root.toolbarControlHeight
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
    component FilterBox: AppComboBox {
        id: filterControl
        property string caption
        property var choices: []
        property var labels: ({})
        property string filterValue: ""
        property bool severityLabels: false
        signal chosen(string value)
        implicitHeight: root.toolbarControlHeight
        implicitWidth: 150
        model: [caption].concat(choices.map(value => severityLabels ? root.severityText(value) : (labels[value] || value)))
        currentIndex: Math.max(0, choices.indexOf(filterValue) + 1)
        onActivated: chosen(currentIndex === 0 ? "" : choices[currentIndex - 1])
        font.pixelSize: root.bodySize
        Accessible.name: caption
        background: Rectangle {
            implicitHeight: Theme.controlHeight
            radius: Theme.radiusSmall
            color: filterControl.enabled ? Theme.surfaceMuted : Theme.surface
            border.width: filterControl.activeFocus || filterControl.hovered || filterControl.popup.visible ? 1 : 0
            border.color: Theme.accent
        }
    }
    component MenuRule: MenuSeparator {
        implicitHeight: 7
        leftPadding: 5
        rightPadding: 5
        topPadding: 3
        bottomPadding: 3
        contentItem: Rectangle { implicitHeight: 1; color: Theme.divider }
        background: Item {}
    }
    component Toggle: AppCheckBox {
        implicitHeight: root.toolbarControlHeight
        font.pixelSize: root.bodySize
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
        readonly property var evidence: root.logController.selectedEventEvidence
        readonly property var contextFields: evidence.contextFields || []
        readonly property real preferredContentHeight: evidenceContent.implicitHeight + (actionRow.visible ? actionRow.implicitHeight + spacing : 0)
        spacing: 6
        ScrollView {
            id: evidenceScroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0
            clip: true
            contentWidth: availableWidth
            ColumnLayout {
                id: evidenceContent
                width: evidenceScroll.availableWidth
                spacing: 7
                Label {
                    Layout.fillWidth: true
                    text: eventDetails.record.summary || qsTr("事件详情")
                    wrapMode: Text.Wrap
                    color: root.ink
                    font.pixelSize: root.bodySize
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("请求 / 关联号：%1    会话：%2").arg(eventDetails.record.correlationId || qsTr("未记录")).arg(eventDetails.record.session || qsTr("未记录"))
                    wrapMode: Text.WrapAnywhere
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                }
                GridLayout {
                    Layout.fillWidth: true
                    columns: eventDetails.width >= 560 ? 2 : 1
                    columnSpacing: 20
                    rowSpacing: 10
                    Repeater {
                        model: [eventDetails.contextFields, eventDetails.evidence.diagnosticFields || []]
                        ColumnLayout {
                            required property var modelData
                            required property int index
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            Layout.minimumWidth: 0
                            Layout.alignment: Qt.AlignTop
                            spacing: 6
                            Label {
                                text: index === 0 ? qsTr("事件上下文") : qsTr("通信证据")
                                color: Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                            }
                            Rectangle { Layout.fillWidth: true; height: 1; color: root.ruleColor }
                            Repeater {
                                model: modelData
                                RowLayout {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    spacing: 10
                                    Label {
                                        text: modelData.label
                                        Layout.preferredWidth: 62
                                        Layout.alignment: Qt.AlignTop
                                        color: Theme.secondaryText
                                        font.pixelSize: Theme.fontSmall
                                    }
                                    TextEdit {
                                        Layout.fillWidth: true
                                        Layout.minimumWidth: 0
                                        text: modelData.value
                                        readOnly: true
                                        selectByMouse: true
                                        wrapMode: TextEdit.WrapAnywhere
                                        color: root.ink
                                        font.pixelSize: Theme.fontSmall
                                    }
                                }
                            }
                        }
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("协议 TX 记录不等于链路已发送；关联 RX 不等于业务应答成功。")
                    wrapMode: Text.Wrap
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                }
                TextEdit {
                    Layout.fillWidth: true
                    visible: text.length > 0
                    text: eventDetails.record.detail && eventDetails.record.detail !== eventDetails.record.summary
                        ? eventDetails.record.detail : ""
                    readOnly: true
                    selectByMouse: true
                    wrapMode: TextEdit.Wrap
                    color: root.ink
                    font.pixelSize: root.bodySize
                }
                Label {
                    Layout.fillWidth: true
                    visible: eventDetails.evidence.retentionLimited === true || eventDetails.evidence.pending > 0
                    text: (eventDetails.evidence.retentionLimited ? qsTr("部分日志已省略或裁剪") : "")
                        + (eventDetails.evidence.pending > 0 ? qsTr("  待刷新 %1 条").arg(eventDetails.evidence.pending) : "")
                    wrapMode: Text.Wrap
                    color: Theme.warningText
                    font.pixelSize: Theme.fontSmall
                }
            }
        }
        RowLayout {
            id: actionRow
            Layout.fillWidth: true
            visible: eventDetails.evidence.sessionAvailable === true
            spacing: 8
            Action { objectName: "btn_communicationlog_showrelated"; text: qsTr("查看关联报文"); visible: root.logController.selectedEventHasRelatedFrames; accent: true; outlined: root.logController.frameViewScope === "related"; implicitHeight: 24; enabled: root.logController.selectedEventHasRelatedFrames && eventDetails.evidence.sessionAvailable === true; onClicked: { searchDelay.stop(); root.logController.showRelatedFrames(); } }
            Action { objectName: "btn_communicationlog_showsession"; text: qsTr("同会话上下文"); accent: true; outlined: root.logController.frameViewScope === "session"; implicitHeight: 24; enabled: eventDetails.evidence.sessionAvailable === true; onClicked: { searchDelay.stop(); root.logController.showSessionFrames(); } }
            Item { Layout.fillWidth: true }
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
            background: Rectangle { color: Theme.surface; Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: root.ruleColor } }
            Repeater {
                model: [qsTr("摘要"), qsTr("原始报文"), qsTr("上下文")]
                TabButton {
                    required property int index
                    required property string modelData
                    width: index === 0 ? 84 : 112
                    height: 40
                    text: modelData
                    onClicked: frameDetails.selectedTab = index
                    contentItem: Text { text: modelData; color: frameDetails.selectedTab === index ? Theme.accent : Theme.secondaryText; font.pixelSize: 15; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignHCenter }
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
                    [qsTr("与上一帧间隔："), root.intervalText()],
                    [qsTr("原始长度："), qsTr("%1 字节").arg(frameDetails.record.byteCount)],
                    [qsTr("解析状态："), root.logController.selectedFrameParseState === "parsed" ? qsTr("已解析") : root.logController.selectedFrameParseState === "error" ? qsTr("解析失败") : qsTr("尚无解析结果")]
                ] : [[qsTr("报文详情："), qsTr("请选择一条报文")]]
            }
            ColumnLayout {
                spacing: 4
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Cell {
                        visible: !root.logController.selectedFrameFullDataAvailable
                        text: qsTr("仅显示已捕获的 %1 字节，原始报文 %2 字节")
                                  .arg(root.logController.selectedFrameCapturedBytes)
                                  .arg(root.logController.selectedFrameByteCount)
                        color: Theme.warningText
                        Layout.fillWidth: true
                    }
                    Item { Layout.fillWidth: true; visible: root.logController.selectedFrameFullDataAvailable }
                    Toggle {
                        objectName: "chk_communicationlog_hexwrap"
                        text: qsTr("自动换行")
                        checked: true
                        onToggled: root.hexWrapEnabled = checked
                        implicitHeight: root.compact ? 24 : 28
                    }
                }
                ScrollView {
                    Layout.fillWidth: true; Layout.fillHeight: true; Layout.minimumHeight: 0
                    clip: true
                    TextArea { readOnly: true; selectByMouse: true; wrapMode: root.hexWrapEnabled ? TextEdit.WrapAnywhere : TextEdit.NoWrap; font.family: "Consolas"; font.pixelSize: root.bodySize; color: root.ink; text: root.logController.selectedFrameHex; placeholderText: qsTr("原始报文不可用"); background: Rectangle { color: Theme.surface } }
                }
            }
            ColumnLayout {
                ScrollView {
                    Layout.fillWidth: true; Layout.fillHeight: true; Layout.minimumHeight: 0
                    TextArea {
                        readOnly: true; selectByMouse: true; wrapMode: TextEdit.Wrap; font.pixelSize: root.bodySize; color: root.ink
                        text: root.logController.selectedFrameContext + (root.logController.selectedFrameParseError ? "\n" + root.logController.selectedFrameParseError : "")
                              + (root.logController.selectedFrameAscii ? "\nASCII  " + root.logController.selectedFrameAscii : "")
                        background: Rectangle { color: Theme.surface }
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
        enabled: root.active
        function onCountsChanged() {
            // 已经跟随到最新记录：确认新增计数。向上滚动或暂停显示时保留计数用于提示“有 N 条新消息”。
            root.followLatestIfActive();
        }
        function onViewRequested(tabIndex) { if (!root.sideBySide) root.currentTab = tabIndex; }
        function onFrameRowRequested(visibleRow) {
            root.frameFollowSuspended = true;
            frameList.currentIndex = visibleRow;
            Qt.callLater(function() {
                if (root.active && visibleRow >= 0 && visibleRow < frameList.count)
                    frameList.positionViewAtIndex(visibleRow, ListView.Center);
            });
        }
        function onEventRowRequested(visibleRow) {
            root.eventFollowSuspended = true;
            eventList.currentIndex = visibleRow;
            Qt.callLater(function() {
                if (root.active && visibleRow >= 0 && visibleRow < eventList.count)
                    eventList.positionViewAtIndex(visibleRow, ListView.Center);
            });
        }
    }
    onActiveChanged: {
        if (active)
            followLatestIfActive();
    }
    FileDialog {
        id: exportDialog
        objectName: "dlg_communicationlog_export"
        fileMode: FileDialog.SaveFile
        // 明确导出范围：当前筛选结果，而不是整个缓冲区或持久化日志。
        title: root.exportTab === 0 ? qsTr("导出当前筛选结果：通信事件") : qsTr("导出当前筛选结果：协议报文")
        readonly property var textFilters: [qsTr("文本文件 (*.txt)"), qsTr("JSON 文件 (*.json)")]
        // 抓包格式只在当前可见报文都带完整原始帧和有效链路类型时提供，避免给出必然失败的入口。
        readonly property var captureFilters: {
            var filters = [];
            if (root.logController.framePcapExportAvailable)
                filters.push(qsTr("PCAP 文件 (*.pcap)"));
            if (root.logController.frameCaptureExportAvailable)
                filters.push(qsTr("PCAPNG 文件 (*.pcapng)"));
            return filters;
        }
        nameFilters: root.exportTab === 0 ? textFilters : textFilters.concat(captureFilters)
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
        AppMenuItem { text: qsTr("导出事件…"); iconName: "download"; enabled: root.logController.eventCount > 0 && !root.logController.exporting; onTriggered: root.beginExport(0) }
        AppMenuItem { text: qsTr("导出报文…"); iconName: "download"; enabled: root.logController.frameCount > 0 && !root.logController.exporting; onTriggered: root.beginExport(1) }
    }
    AppMenu {
        id: moreMenu
        AppMenuItem { text: qsTr("复制选中事件"); iconName: "copy"; enabled: root.logController.selectedEventCount > 0; onTriggered: root.logController.copySelectedEvents() }
        AppMenuItem { text: qsTr("复制选中报文"); iconName: "copy"; enabled: root.logController.selectedFrameCount > 0; onTriggered: root.logController.copySelectedFrames() }
        MenuRule {}
        AppMenuItem { text: qsTr("报文筛选…"); iconName: "settings"; onTriggered: extraFilters.open() }
        AppMenuItem { text: qsTr("重置所有筛选"); iconName: "refresh"; onTriggered: root.resetFilters() }
        AppMenuItem { text: qsTr("定位关联事件"); iconName: "link"; enabled: root.logController.selectedFrameCorrelationId.length > 0; onTriggered: root.logController.showRelatedEvents() }
        MenuRule {}
        AppMenuItem { text: qsTr("上一个异常"); iconName: "chevron"; onTriggered: root.logController.selectAdjacentAnomaly(false) }
        AppMenuItem { text: qsTr("下一个异常"); iconName: "chevron"; onTriggered: root.logController.selectAdjacentAnomaly(true) }
        MenuRule {}
        AppMenuItem { text: qsTr("查看事件详情"); iconName: "report"; onTriggered: root.showDetails(0) }
        AppMenuItem { text: qsTr("查看报文详情"); iconName: "document"; onTriggered: root.showDetails(1) }
        AppMenuItem { text: qsTr("收起详情"); iconName: "chevron"; visible: root.inlineDetails; onTriggered: root.detailsExpanded = false }
        MenuRule {}
        AppMenuItem { text: qsTr("清空全部事件"); iconName: "trash"; destructive: true; onTriggered: root.logController.clearEvents() }
        AppMenuItem { text: qsTr("清空全部报文"); iconName: "trash"; destructive: true; onTriggered: root.logController.clearFrames() }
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
            Layout.preferredHeight: root.compact ? 32 : 46
            color: Theme.surface
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: root.gutter; anchors.rightMargin: root.gutter
                spacing: root.compact ? 8 : 12
                Cell { text: qsTr("通信日志"); font.pixelSize: root.compact ? Theme.fontSection : 16; font.weight: Font.Bold }
                Cell {
                    objectName: "lbl_communicationlog_scope"
                    text: root.scopeDescription()
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                    Layout.fillWidth: true
                    Accessible.name: text
                }
                Action {
                    id: searchToggle
                    objectName: "btn_communicationlog_search"
                    implicitWidth: 30
                    visible: !root.searchExpanded
                    outlined: hovered || activeFocus
                    Accessible.name: qsTr("搜索")
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("显示搜索框")
                    onClicked: {
                        root.searchExpanded = !root.searchExpanded;
                        if (root.searchExpanded) Qt.callLater(() => globalSearch.forceActiveFocus());
                    }
                    contentItem: AppIcon { name: "search"; iconSize: 18; iconColor: root.searchExpanded ? Theme.accent : root.ink }
                }
                AppTextField {
                    id: globalSearch
                    objectName: "le_communicationlog_search"
                    visible: root.searchExpanded
                    Layout.preferredWidth: 320
                    Layout.minimumWidth: 320
                    Layout.maximumWidth: 320
                    implicitHeight: root.toolbarControlHeight
                    leftPadding: 36
                    font.pixelSize: root.bodySize
                    color: root.ink; placeholderTextColor: Theme.mutedText
                    selectByMouse: true
                    text: root.logController.eventSearchText
                    placeholderText: qsTr("搜索事件或报文")
                    onTextEdited: searchDelay.restart()
                    ModernIcon { name: "search"; iconColor: Theme.secondaryText; iconSize: 18; anchors.left: parent.left; anchors.leftMargin: 10; anchors.verticalCenter: parent.verticalCenter }
                    background: Rectangle {
                        color: globalSearch.activeFocus || globalSearch.hovered ? Theme.surface : Theme.surfaceMuted
                        radius: Theme.radiusSmall
                        border.width: globalSearch.activeFocus || globalSearch.hovered ? 1 : 0
                        border.color: Theme.accent
                    }
                }
                AppToolButton {
                    id: searchCollapse
                    objectName: "btn_communicationlog_search_close"
                    visible: root.searchExpanded
                    implicitWidth: 28
                    implicitHeight: 28
                    Accessible.name: qsTr("隐藏搜索框")
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("隐藏搜索框")
                    onClicked: root.searchExpanded = false
                    contentItem: ModernIcon { name: "close"; iconSize: 13; iconColor: searchCollapse.hovered ? Theme.accentDark : Theme.mutedText }
                    background: Rectangle {
                        radius: width / 2
                        color: searchCollapse.hovered ? Theme.accentSoft : "transparent"
                        border.width: searchCollapse.visualFocus ? 2 : 0
                        border.color: Theme.accent
                    }
                }
                Rectangle { width: 1; height: root.compact ? 18 : 22; color: root.ruleColor }
                Toggle {
                    objectName: "btn_communicationlog_pause"
                    text: qsTr("暂停显示"); checked: root.logController.paused
                    onClicked: root.logController.paused = !root.logController.paused
                    ToolTip.visible: hovered; ToolTip.text: qsTr("暂停显示不会停止协议采集")
                }
                Toggle { objectName: "chk_communicationlog_autoscroll"; text: qsTr("自动跟随"); checked: root.autoScroll; onClicked: { root.autoScroll = !root.autoScroll; if (root.autoScroll) root.scrollToLatest(); } }
                Action {
                    outlined: false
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
        }
        Rectangle {
            id: scopeFilterRow
            objectName: "pnl_communicationlog_scopefilters"
            Layout.fillWidth: true
            Layout.minimumHeight: 0
            Layout.preferredHeight: channelFilterBox.visible || sessionFilterBox.visible ? (root.compact ? 32 : 42) : 0
            color: Theme.surface
            visible: channelFilterBox.visible || sessionFilterBox.visible
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: root.gutter; anchors.rightMargin: root.gutter; spacing: root.compact ? 8 : 12
                Cell { visible: !root.compact; text: qsTr("通信对象"); font.weight: Font.Medium }
                FilterBox {
                    id: channelFilterBox
                    objectName: "cmb_communicationlog_channel"
                    visible: choices.length > 1 || filterValue.length > 0
                    caption: qsTr("全部通道"); choices: root.logController.channelOptions; filterValue: root.logController.channelFilter
                    Layout.preferredWidth: 140
                    onChosen: value => root.logController.channelFilter = value
                }
                FilterBox {
                    id: sessionFilterBox
                    objectName: "cmb_communicationlog_session"
                    caption: qsTr("全部会话"); choices: root.logController.sessionOptions; labels: root.logController.sessionLabels
                    filterValue: root.logController.sessionFilter
                    visible: choices.length > 1 || filterValue.length > 0
                    Layout.preferredWidth: root.compact ? 176 : 214
                    onChosen: value => root.logController.sessionFilter = value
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
            Layout.minimumHeight: 70
            orientation: Qt.Horizontal
            clip: true
            handle: Rectangle {
                implicitWidth: root.compact ? 6 : 12
                color: SplitHandle.hovered ? Theme.accentSoft : Theme.surface
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 2
                    height: parent.height
                    color: SplitHandle.hovered ? Theme.accent : Theme.border
                }
            }
            ColumnLayout {
                id: eventPane
                visible: root.sideBySide || root.currentTab === 0
                SplitView.preferredWidth: panes.width * 0.493
                SplitView.minimumWidth: root.sideBySide ? 440 : 0
                SplitView.fillHeight: true
                spacing: 0
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: root.compact ? 32 : 38
                    color: Theme.surface
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: root.gutter; anchors.rightMargin: 12; spacing: 12
                        Cell { text: (root.logController.relatedEventsOnly ? qsTr("关联事件  %1") : qsTr("通信事件  %1")).arg(root.logController.eventCount); font.pixelSize: root.compact ? Theme.fontSmall : Theme.fontSection; font.weight: Font.Bold; color: Theme.primaryText; Layout.fillWidth: true }
                        FilterBox { caption: qsTr("全部级别"); severityLabels: true; choices: root.logController.eventSeverityOptions; filterValue: root.logController.eventSeverityFilter; Layout.preferredWidth: root.compact ? 104 : 150; onChosen: value => root.logController.eventSeverityFilter = value }
                        FilterBox { caption: qsTr("全部分类"); choices: root.logController.eventCategoryOptions; labels: root.logController.eventCategoryLabels; filterValue: root.logController.eventCategoryFilter; Layout.preferredWidth: root.compact ? 122 : eventPane.width * 0.40; onChosen: value => root.logController.eventCategoryFilter = value }
                    }
                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: root.ruleColor }
                }
                RowLayout {
                    objectName: "grp_communicationlog_eventfilter"
                    Layout.fillWidth: true
                    Layout.leftMargin: root.gutter
                    Layout.rightMargin: root.gutter
                    visible: root.logController.eventSearchText !== ""
                        || root.logController.eventSeverityFilter !== ""
                        || root.logController.eventCategoryFilter !== ""
                        || root.logController.channelFilter !== ""
                        || root.logController.sessionFilter !== ""
                        || root.logController.relatedEventsOnly
                    Cell { text: qsTr("已筛选 %1 / %2 条").arg(root.logController.eventCount).arg(root.logController.eventTotalCount); Layout.fillWidth: true; color: Theme.secondaryText }
                    Action { objectName: "btn_communicationlog_cleareventfilters"; text: qsTr("清除事件筛选"); implicitHeight: 26; onClicked: { searchDelay.stop(); root.logController.resetEventFilters(); } }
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
                    onHeightChanged: root.revealEventDetails()
                    EmptyHint { visible: eventList.count === 0; text: root.logController.eventTotalCount ? qsTr("无匹配事件，请调整筛选") : qsTr("暂无通信事件") }
                    delegate: Rectangle {
                        id: eventDelegate
                        required property int index
                        required property var sequence
                        required property string timestampText
                        required property string severity
                        required property string categoryLabel
                        required property string summary
                        required property string channelId
                        required property string sessionId
                        required property string remoteEndpoint
                        required property bool selected
                        readonly property bool focusedEvent: String(sequence) === String(root.logController.selectedEventData.sequence || "")
                        readonly property bool expanded: focusedEvent && root.detailsExpanded
                        onFocusedEventChanged: {
                            if (focusedEvent) root.eventDetailHost = eventDelegate;
                            else if (root.eventDetailHost === eventDelegate) root.eventDetailHost = null;
                        }
                        Component.onCompleted: { if (focusedEvent) root.eventDetailHost = eventDelegate; }
                        Component.onDestruction: { if (root.eventDetailHost === eventDelegate) root.eventDetailHost = null; }
                        width: eventList.width
                        height: root.rowHeight + (expanded ? eventDetailsPanel.height + 20 : 0)
                        color: expanded ? Theme.surfaceMuted : (index % 2 ? Theme.tableZebra : Theme.surface)
                        Rectangle { width: parent.width; height: root.rowHeight; color: selected ? Theme.accentSoft : "transparent" }
 Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: root.ruleColor }
 Rectangle { visible: selected; width: 3; height: parent.height; color: Theme.accent }
                        RowLayout {
                            width: parent.width - root.tableGutter * 2; x: root.tableGutter; height: root.baseRowHeight; spacing: 8
                            Cell { text: timestampText; Layout.preferredWidth: root.timeWidth; color: Theme.secondaryText; font.pixelSize: root.compact ? 10 : root.bodySize }
                            Cell { text: root.severityText(severity); Layout.preferredWidth: root.directionWidth; color: severity === "error" ? Theme.danger : severity === "warning" ? Theme.warningText : (severity === "info" ? Theme.accent : root.ink) }
                            Cell { text: categoryLabel; Layout.preferredWidth: root.categoryWidth; color: Theme.secondaryText }
                            Cell { text: summary; Layout.fillWidth: true; color: Theme.secondaryText }
                            Action {
                                id: expandEventButton
                                objectName: eventDelegate.focusedEvent ? "btn_communicationlog_eventdetails" : ""
                                text: eventDelegate.expanded ? qsTr("收起 −") : qsTr("详情 +")
                                implicitHeight: 24
                                onClicked: {
                                    if (!eventDelegate.focusedEvent) root.selectEvent(index, 0);
                                    else { root.detailsExpanded = !root.detailsExpanded; root.revealEventDetails(); }
                                }
                            }
                        }
                        Cell {
                            objectName: "lbl_communicationlog_eventsource"
                            visible: root.showSourcePerRow
                            x: root.tableGutter; y: root.baseRowHeight - 3
                            width: parent.width - root.tableGutter * 2; height: 16
                            text: root.sourceDescription(channelId, sessionId, remoteEndpoint)
                            color: Theme.secondaryText; font.pixelSize: Theme.fontSmall
                        }
                        MouseArea {
                            width: parent.width - root.tableGutter - expandEventButton.width
                            height: root.rowHeight
                            onClicked: mouse => { eventList.forceActiveFocus(); eventList.currentIndex = index; root.selectEvent(index, mouse.modifiers); }
                            onDoubleClicked: root.showDetails(0)
                        }
                    }
                }
            }
            ColumnLayout {
                visible: root.sideBySide || root.currentTab === 1
                SplitView.fillWidth: true; SplitView.fillHeight: true
                SplitView.minimumWidth: root.sideBySide ? 440 : 0
                spacing: 0
                Rectangle {
                    Layout.fillWidth: true; Layout.preferredHeight: root.compact ? 32 : 38
                    color: Theme.surface
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: root.gutter; anchors.rightMargin: root.gutter; spacing: 24
                        Cell { text: (root.logController.followSelectedEvent ? qsTr("关联报文  %1") : qsTr("协议报文  %1")).arg(root.logController.frameCount); font.pixelSize: root.compact ? Theme.fontSmall : Theme.fontSection; font.weight: Font.Bold; color: Theme.primaryText; Layout.preferredWidth: root.compact ? 104 : 164 }
                        FilterBox {
                            objectName: "cmb_communicationlog_framescope"
                            caption: qsTr("全部报文")
                            choices: ["related", "session"]
                            labels: ({"related": qsTr("关联请求 / 事件"), "session": qsTr("同会话上下文")})
                            filterValue: root.logController.frameViewScope === "all" ? "" : root.logController.frameViewScope
                            Layout.preferredWidth: 160
                            onChosen: value => {
                                searchDelay.stop();
                                if (value === "related") root.logController.showRelatedFrames();
                                else if (value === "session") root.logController.showSessionFrames();
                                else root.logController.frameViewScope = "all";
                            }
                        }
                        Item { Layout.fillWidth: true }
                    }
                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: root.ruleColor }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: root.gutter
                    Layout.rightMargin: root.gutter
                    visible: root.logController.frameViewScope !== "all"
                    Cell {
                    objectName: "lbl_communicationlog_framescope"
                    Layout.fillWidth: true
                    Layout.preferredHeight: visible ? 22 : 0
                    font.pixelSize: Theme.fontSmall
                    color: Theme.secondaryText
                    text: root.logController.frameViewScope === "session"
                            ? qsTr("同会话上下文 · %1").arg(root.logController.selectedEventData.sessionId || qsTr("未记录"))
                            : qsTr("关联报文 · %1").arg(root.logController.selectedEventData.correlationId || qsTr("所选事件"))
                    }
                    Action { objectName: "btn_communicationlog_allframes"; text: qsTr("× 返回全部"); implicitHeight: 26; onClicked: { searchDelay.stop(); root.logController.frameViewScope = "all"; } }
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
                        text: root.logController.frameViewScope === "session" && !root.logController.selectedEventEvidence.sessionAvailable
                            ? qsTr("会话身份未记录，无法查看上下文")
                            : root.logController.followSelectedEvent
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
                        required property string channelId
                        required property string sessionId
                        required property string remoteEndpoint
                        required property bool selected
                        width: frameList.width
                        height: root.rowHeight
                        color: selected ? Theme.accentSoft : (index % 2 ? Theme.tableZebra : Theme.surface)
 Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: root.ruleColor }
 Rectangle { visible: selected; width: 3; height: parent.height; color: Theme.accent }
                        RowLayout {
                            anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
                            anchors.leftMargin: root.tableGutter; anchors.rightMargin: root.tableGutter
                            height: root.baseRowHeight; spacing: 8
                            Cell { text: timestampText; Layout.preferredWidth: root.timeWidth; color: Theme.secondaryText; font.pixelSize: root.compact ? 10 : root.bodySize }
                            Cell { text: direction.toLowerCase() === "tx" ? qsTr("发送") : direction.toLowerCase() === "rx" ? qsTr("接收") : direction; Layout.preferredWidth: root.directionWidth; color: direction.toLowerCase() === "tx" ? Theme.accent : Theme.successText }
                            Cell { text: functionLabel; Layout.preferredWidth: root.functionWidth; font.family: "Consolas" }
                            Cell { text: summary; Layout.fillWidth: true; color: Theme.secondaryText }

                        }
                        Cell {
                            objectName: "lbl_communicationlog_framesource"
                            visible: root.showSourcePerRow
                            x: root.tableGutter; y: root.baseRowHeight - 3
                            width: parent.width - root.tableGutter * 2; height: 16
                            text: root.sourceDescription(channelId, sessionId, remoteEndpoint)
                            color: Theme.secondaryText; font.pixelSize: Theme.fontSmall
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: mouse => { frameList.forceActiveFocus(); frameList.currentIndex = index; root.currentTab = 1; root.logController.selectFrameRow(index, root.selectionMode(mouse.modifiers)); }
                            onDoubleClicked: root.showDetails(1)
                        }
                    }
                }
                Rule { visible: root.inlineDetails && root.currentTab === 1 }
                FrameDetails {
                    visible: root.inlineDetails && root.currentTab === 1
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
            Layout.preferredHeight: root.compact ? 22 : 38
            color: Theme.surface
            Rectangle { anchors.top: parent.top; width: parent.width; height: 1; color: root.ruleColor }
            RowLayout {
                anchors.fill: parent; anchors.leftMargin: root.gutter; anchors.rightMargin: root.gutter; spacing: 12
                Cell {
                    text: root.logController.followSelectedEvent ? qsTr("当前关联条件：所选事件") : root.logController.relatedEventsOnly ? qsTr("当前关联条件：所选报文") : qsTr("事件 %1/%2 · 报文 %3/%4").arg(root.logController.eventCount).arg(root.logController.eventTotalCount).arg(root.logController.frameCount).arg(root.logController.frameTotalCount)
                    color: Theme.secondaryText
                }
                Cell { text: qsTr("协议日志 · 不代表网络交付"); color: Theme.secondaryText }
                Cell {
                    visible: root.logController.errorMessage.length > 0
                    text: root.logController.errorMessage
                    color: Theme.danger
                    Layout.fillWidth: true
                }
                Cell {
                    visible: root.logController.errorMessage.length === 0 && root.logController.statusMessage.length > 0
                    text: root.logController.statusMessage
                    color: Theme.secondaryText
                    Layout.fillWidth: true
                }
                Action { visible: root.eventFollowSuspended || root.frameFollowSuspended; text: qsTr("跳到最新"); accent: true; onClicked: root.scrollToLatest() }
                Cell {
                    readonly property int pendingCount: root.logController.pendingEventCount + root.logController.pendingFrameCount
                    readonly property int newCount: root.logController.newEventCount + root.logController.newFrameCount
                    readonly property int omittedCount: root.logController.omittedEventCount + root.logController.omittedFrameCount
                    visible: pendingCount > 0 || newCount > 0 || omittedCount > 0
                    text: {
                        var parts = [];
                        if (newCount > 0) parts.push(qsTr("新增 %1").arg(newCount));
                        if (pendingCount > 0) parts.push(qsTr("待刷新 %1").arg(pendingCount));
                        if (omittedCount > 0) parts.push(qsTr("已省略 %1").arg(omittedCount));
                        return parts.join(" · ");
                    }
                    color: Theme.secondaryText
                }
                Cell { text: root.logController.paused ? qsTr("显示已暂停") : qsTr("实时显示"); color: Theme.secondaryText }
            }
        }
    }
}
