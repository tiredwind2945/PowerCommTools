pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import QtQml.Models
import PowerCommTools
import PowerComm.Controls

Item {
    id: root
    property alias diagnostics: controller
    readonly property bool idle: controller.state === "Idle"
    readonly property string targetValidation: target.text.trim().length ? controller.targetError(target.text) : ""
    readonly property var summary: controller.runSummary
    readonly property bool summaryMatchesForm: summary.target === target.text.trim()
        && (summary.source || "") === requestedSource && summary.ping === ping.checked
        && summary.tcp === tcp.checked && (!summary.tcp || (summary.port === port.value
           && summary.tcpRepeat === tcpRepeat.checked))
        && (!summary.ping || (summary.pingContinuous === continuous.checked
           && (continuous.checked || summary.configuredPingCount === count.value)))
        && summary.timeoutMs === timeout.value
        && summary.addressFamily === (ipv6.checked ? "IPv6" : "IPv4")
    property bool advancedOpen: false
    property bool logsOpen: false
    property bool showHistory: false
    property string requestedSource: ""
    property var routePrediction: ({})
    readonly property bool sourceUnavailable:
        requestedSource.length > 0 && source.indexOfValue(requestedSource) < 0
    readonly property bool canStart: idle && target.text.trim().length > 0
                                     && !targetValidation && !sourceUnavailable
                                     && (ping.checked || tcp.checked)
    readonly property var resultColumns: [
        { "title": qsTr("类型"), "cell": 1, "weight": 0.09 },
        { "title": qsTr("目标地址"), "cell": 2, "weight": 0.19 },
        { "title": qsTr("端口"), "cell": 3, "weight": 0.08 },
        { "title": qsTr("状态"), "cell": 4, "weight": 0.105 },
        { "title": qsTr("响应时间"), "cell": 5, "weight": 0.12 },
        { "title": qsTr("失败原因"), "cell": 6, "weight": 0.245 },
        { "title": qsTr("时间"), "cell": 7, "weight": 0.17 }
    ]
    function applySource(sourceIp) {
        requestedSource = sourceIp || "";
        controller.refreshInterfaces();
        const idx = source.indexOfValue(requestedSource);
        source.currentIndex = idx >= 0 ? idx : -1;
    }
    function useRouteTarget(route) {
        routePrediction = route;
        tcpRepeat.checked = false;
        target.text = route.targetIp;
        ipv6.checked = false;
        applySource(route.sourceIp);
        target.forceActiveFocus();
    }
    function tcpSummary() {
        if (!summary.tcp) return qsTr("未检测");
        if (summary.tcpStatus === "Success") return qsTr("连接成功");
        if (summary.tcpStatus === "Cancelled") return qsTr("已取消");
        if (summary.tcpStatus === "Failed") return summary.tcpReason || qsTr("失败");
        return qsTr("检测中");
    }
    function latencyText(value) {
        return Number(value) === 0 ? qsTr("<1 ms")
            : qsTr("%1 ms").arg(Number(value).toFixed(3).replace(/\.?0+$/, ""));
    }
    function rollingText(method, minutes) {
        const entry = (summary.trends || ({}))[method];
        const data = entry ? entry[String(minutes)] : undefined;
        if (!data || data.succeeded + data.failed === 0)
            return qsTr("%1 分钟：暂无样本").arg(minutes);
        const mean = data.latencySamples ? latencyText(data.meanLatencyMs) : "—";
        const peak = data.latencySamples ? latencyText(data.maxLatencyMs) : "—";
        const coverage = data.retentionClipped ? qsTr(" · 仅剩保留样本") : "";
        return qsTr("%1 分钟：成功 %2/%3（%4%） · 平均/最高延时 %5 / %6%7")
            .arg(minutes).arg(data.succeeded).arg(data.succeeded + data.failed)
            .arg(Number(data.successPercent).toFixed(1)).arg(mean).arg(peak).arg(coverage);
    }
    function interruptionText(method) {
        const entry = (summary.trends || ({}))[method];
        const gap = entry ? entry.lastInterruption : undefined;
        if (!gap || !gap.firstFailureUtc)
            return "";
        const started = Qt.formatDateTime(new Date(gap.firstFailureUtc), "yyyy-MM-dd HH:mm:ss");
        const recovered = gap.firstSuccessUtc
            ? Qt.formatDateTime(new Date(gap.firstSuccessUtc), "yyyy-MM-dd HH:mm:ss")
            : qsTr("未观测到恢复");
        return qsTr("%1 最近探测失败：首次失败 %2 → %3（%4 次失败）")
            .arg(method).arg(started).arg(recovered).arg(gap.failedSamples);
    }
    function options() {
        return {
            target: target.text,
            source: requestedSource,
            ping: ping.checked,
            tcp: tcp.checked,
            count: count.value,
            timeout: timeout.value,
            port: port.value,
            continuous: continuous.checked,
            ipv6: ipv6.checked,
            resultAutoScroll: resultAuto.checked,
            logAutoScroll: logAuto.checked
        };
    }
    function start() {
        if (canStart) {
            const runOptions = options();
            runOptions.tcpRepeat = tcp.checked && tcpRepeat.checked;
            runOptions.routePrediction = ipv6.checked ? ({}) : routePrediction;
            controller.start(runOptions);
        }
    }
    function usePort(value) {
        if (idle)
            port.value = value;
    }
    function openProbe(probeType, interfaceId, sourceIp) {
        routePrediction = ({});
        tcpRepeat.checked = false;
        ping.checked = probeType !== "tcp";
        tcp.checked = probeType === "tcp";
        if (sourceIp)
            ipv6.checked = sourceIp.indexOf(":") >= 0;
        applySource(sourceIp);
    }
    onVisibleChanged: {
        if (!visible)
            controller.stop();
    }
    NetworkDiagnosticsController {
        id: controller
    }
    Component.onCompleted: {
        const c = controller.configuration;
        if (c.target !== undefined)
            target.text = c.target;
        if (c.port !== undefined)
            port.value = c.port;
        if (c.count !== undefined)
            count.value = c.count;
        if (c.timeout !== undefined)
            timeout.value = c.timeout;
        if (c.ping !== undefined)
            ping.checked = c.ping;
        if (c.tcp !== undefined)
            tcp.checked = c.tcp;
        if (c.continuous !== undefined)
            continuous.checked = c.continuous;
        if (c.ipv6 !== undefined)
            ipv6.checked = c.ipv6;
        if (c.resultAutoScroll !== undefined)
            resultAuto.checked = c.resultAutoScroll;
        if (c.logAutoScroll !== undefined)
            logAuto.checked = c.logAutoScroll;
        if (c.source)
            applySource(c.source);
    }
    component NetworkAction: AppButton {
        modernIcons: true
    }
    component MetricTile: Rectangle {
        id: metric
        required property string title
        required property string detail
        required property string glyph
        property color accent: Theme.secondaryText
        property color tint: Theme.surfaceMuted
        Layout.fillWidth: true
        Layout.preferredHeight: 56
        color: tint
        border.color: Theme.divider
        radius: Theme.radiusSmall
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            spacing: 9
            Rectangle {
                Layout.preferredWidth: 31
                Layout.preferredHeight: 31
                radius: 8
                color: Theme.surface
                ModernIcon {
                    anchors.centerIn: parent
                    name: metric.glyph
                    iconSize: 17
                    iconColor: metric.accent
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Label {
                    text: metric.title
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                }
                Label {
                    Layout.fillWidth: true
                    text: metric.detail
                    textFormat: Text.PlainText
                    color: metric.accent === Theme.secondaryText ? Theme.primaryText : metric.accent
                    font.weight: Font.DemiBold
                    font.pixelSize: 14
                    elide: Text.ElideRight
                    ToolTip.visible: metricHover.hovered && truncated
                    ToolTip.text: text
                    HoverHandler { id: metricHover }
                }
            }
        }
    }
    component Field: AppTextField {
        implicitHeight: 38
        font.pixelSize: Theme.fontBody
        color: Theme.primaryText
        selectByMouse: true
        background: Rectangle {
            color: Theme.surface
            radius: Theme.radiusSmall
            border.color: parent.activeFocus ? Theme.accent : Theme.border
        }
    }
    component NumberField: SpinBox {
        id: numberField
        editable: true
        implicitWidth: 110
        implicitHeight: 38
        font.pixelSize: Theme.fontBody
        leftPadding: 8
        rightPadding: 25
        palette.text: Theme.primaryText
        textFromValue: function (value) {
            return String(value);
        }
        valueFromText: function (text) {
            return Number(text);
        }
        contentItem: TextInput {
            text: String(numberField.value)
            font: numberField.font
            color: numberField.enabled ? Theme.primaryText : Theme.mutedText
            horizontalAlignment: Text.AlignLeft
            verticalAlignment: Text.AlignVCenter
            readOnly: !numberField.editable
            validator: numberField.validator
            selectByMouse: true
        }
        background: Rectangle {
            color: numberField.enabled ? Theme.surface : Theme.surfaceMuted
            border.color: Theme.border
            radius: Theme.radiusSmall
        }
        up.indicator: Item {
            x: numberField.width - width
            width: 24
            height: numberField.height / 2
            ModernIcon {
                anchors.centerIn: parent
                name: "chevron"
                rotation: -90
                iconSize: 10
                iconColor: Theme.accent
            }
        }
        down.indicator: Item {
            x: numberField.width - width
            y: numberField.height / 2
            width: 24
            height: numberField.height / 2
            ModernIcon {
                anchors.centerIn: parent
                name: "chevron"
                rotation: 90
                iconSize: 10
                iconColor: Theme.accent
            }
        }
    }
    component Caption: Label {
        font.pixelSize: Theme.fontBody
        color: Theme.primaryText
    }
    component Check: CheckBox {
        id: check
        font.pixelSize: Theme.fontBody
        palette.windowText: enabled ? Theme.primaryText : Theme.mutedText
        indicator: Rectangle {
            x: 0
            y: (check.height - height) / 2
            width: 20
            height: 20
            radius: Theme.radiusSmall
            color: check.checked ? Theme.accent : Theme.surface
            border.color: check.checked ? Theme.accent : Theme.border
            ModernIcon {
                anchors.centerIn: parent
                name: "check"
                iconSize: 13
                visible: check.checked
                iconColor: Theme.surface
            }
        }
    }
    component Cell: Label {
        id: cell
        font.pixelSize: Theme.fontSmall
        color: Theme.primaryText
        verticalAlignment: Text.AlignVCenter
        leftPadding: 8
        rightPadding: 8
        elide: Text.ElideRight
        ToolTip.visible: cellHover.hovered && truncated
        ToolTip.text: cell.text
        HoverHandler {
            id: cellHover
        }
    }
    FileDialog {
        id: saveDialog
        title: qsTr("保存详细检测日志")
        fileMode: FileDialog.SaveFile
        nameFilters: [qsTr("日志 (*.log)"), qsTr("文本 (*.txt)")]
        onAccepted: controller.saveLogs(selectedFile)
    }
    FileDialog {
        id: evidenceDialog
        title: qsTr("导出最近一次检测证据")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "json"
        nameFilters: [qsTr("检测证据 (*.json)")]
        onAccepted: controller.saveEvidence(selectedFile)
    }
    AppDialog {
        id: presetDialog
        title: qsTr("自定义协议端口")
        modal: true
        anchors.centerIn: parent
        standardButtons: Dialog.Ok | Dialog.Cancel
        ColumnLayout {
            Caption {
                text: qsTr("协议名称")
            }
            Field {
                id: presetName
                placeholderText: qsTr("例如：工程服务")
            }
            Caption {
                text: qsTr("端口")
            }
            NumberField {
                id: presetPort
                from: 1
                to: 65535
                value: 2404
            }
        }
        onAccepted: controller.addPreset(presetName.text, presetPort.value)
    }
    Flickable {
        id: page
        anchors.fill: parent
        clip: true
        contentWidth: width
        contentHeight: contentColumn.implicitHeight + 20
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: AppScrollBar {}
        onContentHeightChanged: if (revealLog.running) revealLog.restart()
        Timer {
            id: revealLog
            interval: 50
            onTriggered: if (root.logsOpen)
                page.contentY = Math.max(page.contentY, page.contentHeight - page.height)
        }

        ColumnLayout {
            id: contentColumn
            x: 12
            y: 6
            width: Math.max(0, page.width - 24)
            spacing: 10

            Panel {
                Layout.fillWidth: true
                Layout.preferredHeight: parameters.implicitHeight + 22
                contentPadding: 11

                ColumnLayout {
                    id: parameters
                    anchors.fill: parent
                    spacing: 7

                    GridLayout {
                        Layout.fillWidth: true
                        columns: root.width >= 920 ? 5 : 2
                        columnSpacing: 9
                        rowSpacing: 6

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.minimumWidth: 120
                            Layout.preferredWidth: 210
                            spacing: 4
                            Caption { text: qsTr("目标 IP / 域名") }
                            Field {
                                id: target
                                objectName: "le_network_target"
                                Layout.fillWidth: true
                                enabled: root.idle
                                placeholderText: qsTr("输入 IP 或域名")
                                Accessible.name: qsTr("目标 IP / 域名")
                                onTextEdited: root.routePrediction = ({})
                                onAccepted: root.start()
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.minimumWidth: 135
                            Layout.preferredWidth: 200
                            spacing: 4
                            Caption { text: qsTr("本地网卡（指定源 IP）") }
                            AppComboBox {
                                id: source
                                objectName: "cmb_network_source"
                                Layout.fillWidth: true
                                Layout.minimumWidth: 0
                                implicitHeight: 38
                                enabled: root.idle
                                model: controller.interfaces
                                textRole: "label"
                                valueRole: "address"
                                translationContext: "NetworkDiagnosticsController"
                                Accessible.name: qsTr("本地网卡（指定源 IP）")
                                displayText: root.sourceUnavailable ? root.requestedSource
                                             : currentIndex === 0 ? qsTr("由系统路由选择") : currentText
                                ToolTip.visible: hovered
                                ToolTip.text: displayText
                                onActivated: {
                                    root.routePrediction = ({});
                                    root.requestedSource = currentValue || "";
                                    if (root.requestedSource.length)
                                        ipv6.checked = root.requestedSource.indexOf(":") >= 0;
                                }
                                Connections {
                                    target: controller
                                    function onInterfacesChanged() {
                                        source.currentIndex = source.indexOfValue(root.requestedSource)
                                    }
                                }
                            }
                        }

                        ColumnLayout {
                            Layout.preferredWidth: 132
                            spacing: 4
                            Caption { text: qsTr("检测方式") }
                            RowLayout {
                                Layout.preferredHeight: 38
                                spacing: 8
                                Check {
                                    id: ping
                                    objectName: "chk_network_ping"
                                    text: "Ping"
                                    enabled: root.idle
                                    checked: true
                                }
                                Check {
                                    id: tcp
                                    objectName: "chk_network_tcp"
                                    text: "TCP"
                                    enabled: root.idle
                                    checked: true
                                }
                            }
                        }

                        ColumnLayout {
                            Layout.minimumWidth: 154
                            Layout.preferredWidth: 172
                            spacing: 4
                            Caption { text: qsTr("目标端口") }
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                NumberField {
                                    id: port
                                    objectName: "spb_network_port"
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 76
                                    from: 1
                                    to: 65535
                                    value: 2404
                                    enabled: root.idle && tcp.checked
                                    Accessible.name: qsTr("目标端口")
                                }
                                NetworkAction {
                                    id: presets
                                    objectName: "btn_network_port_presets"
                                    text: qsTr("常用端口")
                                    compact: true
                                    implicitHeight: 38
                                    enabled: root.idle && tcp.checked
                                    onClicked: presetMenu.open()
                                    AppMenu {
                                        id: presetMenu
                                        y: presets.height
                                        Instantiator {
                                            model: controller.presets
                                            delegate: AppMenuItem {
                                                required property var modelData
                                                objectName: "btn_network_port_" + modelData.port
                                                text: modelData.name + " · " + modelData.port
                                                onTriggered: root.usePort(modelData.port)
                                            }
                                            onObjectAdded: (index, item) => presetMenu.insertItem(index, item)
                                            onObjectRemoved: (index, item) => presetMenu.removeItem(item)
                                        }
                                        MenuSeparator {}
                                        AppMenuItem {
                                            text: qsTr("+ 自定义协议")
                                            onTriggered: presetDialog.open()
                                        }
                                    }
                                }
                            }
                        }

                        RowLayout {
                            Layout.columnSpan: root.width >= 920 ? 1 : 2
                            Layout.alignment: Qt.AlignBottom | Qt.AlignRight
                            spacing: 5
                            NetworkAction {
                                objectName: "btn_network_advanced"
                                text: root.advancedOpen ? qsTr("收起高级选项") : qsTr("高级选项")
                                compact: true
                                implicitHeight: 38
                                subtle: true
                                onClicked: root.advancedOpen = !root.advancedOpen
                            }
                            NetworkAction {
                                id: startButton
                                objectName: "btn_network_start"
                                text: tcp.checked && tcpRepeat.checked ? qsTr("开始复测") : qsTr("开始检测")
                                primary: true
                                implicitHeight: 38
                                visible: root.idle
                                enabled: root.canStart
                                onClicked: root.start()
                            }
                            NetworkAction {
                                objectName: "btn_network_stop"
                                text: controller.state === "Stopping" ? qsTr("停止中…") : qsTr("停止")
                                implicitHeight: 38
                                visible: !root.idle
                                enabled: controller.state === "Running"
                                onClicked: controller.stop()
                            }
                        }
                    }

                    Label {
                        visible: text.length > 0
                        Layout.fillWidth: true
                        text: root.sourceUnavailable ? qsTr("所选源 IP 已不可用，请重新选择网卡。")
                              : root.targetValidation || controller.error
                        textFormat: Text.PlainText
                        color: root.sourceUnavailable || root.targetValidation ? Theme.danger : Theme.secondaryText
                        wrapMode: Text.Wrap
                        font.pixelSize: Theme.fontSmall
                    }

                    GridLayout {
                        visible: root.advancedOpen
                        Layout.fillWidth: true
                        columns: root.width >= 1160 ? 6 : root.width >= 710 ? 3 : 2
                        enabled: root.idle
                        columnSpacing: 10
                        rowSpacing: 7
                        RowLayout {
                            spacing: 8
                            Caption { text: qsTr("发送次数") }
                            NumberField {
                                id: count
                                objectName: "spb_network_count"
                                from: 1; to: 100; value: 4
                                enabled: ping.checked && !continuous.checked
                                Accessible.name: qsTr("发送次数")
                            }
                        }
                        RowLayout {
                            spacing: 8
                            Caption { text: qsTr("超时（ms）") }
                            NumberField {
                                id: timeout
                                from: 100; to: 30000; value: 1000; stepSize: 100
                                Accessible.name: qsTr("超时（ms）")
                            }
                        }
                        Check {
                            id: continuous
                            text: qsTr("连续 Ping（不停止）")
                            enabled: ping.checked
                        }
                        Check {
                            id: tcpRepeat
                            objectName: "chk_network_tcp_repeat"
                            text: qsTr("TCP 复测（间隔 5 秒）")
                            enabled: tcp.checked
                            ToolTip.visible: hovered
                            ToolTip.text: qsTr("只检测一个固定 IP 和端口；每次完成后等 5 秒，手动停止。此选项不保存。")
                        }
                        Check { id: ipv6; text: qsTr("IPv6 检测") }
                        NetworkAction {
                            text: qsTr("保存配置")
                            compact: true
                            onClicked: controller.saveConfiguration(root.options())
                        }
                    }
                }
            }

            Panel {
                objectName: "pnl_network_run_summary"
                Layout.fillWidth: true
                Layout.preferredHeight: summaryContent.implicitHeight + 22
                contentPadding: 11
                ColumnLayout {
                    id: summaryContent
                    anchors.fill: parent
                    spacing: 6
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 9
                        ModernIcon { name: "pulse"; iconSize: 18; iconColor: Theme.accent }
                        Label {
                            text: !root.summary.number ? qsTr("本次检测")
                                  : root.summaryMatchesForm ? qsTr("本次检测 #%1").arg(root.summary.number)
                                  : qsTr("上次检测 #%1").arg(root.summary.number)
                            font.pixelSize: 16
                            font.weight: Font.DemiBold
                            color: Theme.primaryText
                        }
                        Item { Layout.fillWidth: true }
                        NetworkAction {
                            objectName: "btn_network_export_evidence"
                            visible: !!root.summary.number
                            text: controller.exporting ? qsTr("导出中…") : qsTr("导出证据")
                            compact: true
                            enabled: root.idle && !controller.exporting
                            onClicked: evidenceDialog.open()
                        }
                        Rectangle {
                            visible: !!root.summary.number
                            Layout.preferredWidth: runBadge.implicitWidth + 16
                            Layout.preferredHeight: 24
                            radius: 6
                            color: !root.idle ? Theme.accentSoft : Theme.surfaceMuted
                            border.color: Theme.divider
                            Label {
                                id: runBadge
                                anchors.centerIn: parent
                                text: root.idle && !root.summaryMatchesForm ? qsTr("新条件未检测")
                                      : controller.state === "Stopping" ? qsTr("停止中…")
                                      : !root.idle ? qsTr("检测中")
                                      : root.summary.stopped ? qsTr("已停止") : qsTr("检测结束")
                                color: !root.idle ? Theme.accentDark : Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                            }
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        text: root.summary.number
                              ? qsTr("目标：%1    ·    指定源 IP：%2")
                                .arg(root.summary.target)
                                .arg(root.summary.source || qsTr("由系统路由选择"))
                              : qsTr("输入目标地址后开始检测。")
                        textFormat: Text.PlainText
                        wrapMode: Text.Wrap
                        color: Theme.secondaryText
                    }
                    Label {
                        visible: !!root.summary.predictedSource
                        Layout.fillWidth: true
                        text: qsTr("路由预查：%1 · %2")
                              .arg(root.summary.predictedInterface || "—")
                              .arg(root.summary.predictedSource || "—")
                        textFormat: Text.PlainText
                        wrapMode: Text.Wrap
                        color: Theme.secondaryText
                    }
                    Label {
                        visible: !!root.summary.number
                        Layout.fillWidth: true
                        text: root.summary.tcpObservedSource
                              ? (root.summary.tcpSourceOwner
                                 ? qsTr("最近成功的 TCP 源 IP：%1 · 该地址所属网卡：%2")
                                   .arg(root.summary.tcpObservedSource).arg(root.summary.tcpSourceOwner)
                                 : qsTr("最近成功的 TCP 源 IP：%1 · 未能唯一匹配网卡")
                                   .arg(root.summary.tcpObservedSource))
                              : !root.summary.tcp ? qsTr("本次未测 TCP；Ping 不提供实际源地址。")
                              : !root.idle ? qsTr("等待 TCP 建立连接，尚未观测源地址。")
                              : qsTr("TCP 未建立连接，未观测到实际源地址。")
                        textFormat: Text.PlainText
                        wrapMode: Text.Wrap
                        color: Theme.secondaryText
                    }
                    GridLayout {
                        visible: !!root.summary.number
                        Layout.fillWidth: true
                        columns: root.width >= 780 ? 2 : 1
                        columnSpacing: 9
                        rowSpacing: 6
                        MetricTile {
                            title: "Ping"
                            glyph: "pulse"
                            detail: !root.summary.ping ? qsTr("未检测")
                                  : qsTr("%1 次应答 · %2 次检测失败")
                                    .arg(root.summary.pingReplies || 0).arg(root.summary.pingFailures || 0)
                            accent: (root.summary.pingReplies || 0) > 0
                                    && !(root.summary.pingFailures || 0) ? Theme.successText : Theme.secondaryText
                            tint: accent === Theme.successText ? Theme.successSoft : Theme.surfaceMuted
                        }
                        MetricTile {
                            title: root.summary.tcp ? "TCP · " + root.summary.port : "TCP"
                            glyph: "link"
                            detail: root.summary.tcpRepeat
                                  ? qsTr("%1 · 累计 %2 次成功 / %3 次失败")
                                    .arg(root.tcpSummary()).arg(root.summary.tcpSucceeded).arg(root.summary.tcpFailed)
                                  : root.tcpSummary()
                            accent: root.summary.tcpStatus === "Success" ? Theme.successText
                                  : root.summary.tcpStatus === "Failed" ? Theme.danger : Theme.secondaryText
                            tint: root.summary.tcpStatus === "Success" ? Theme.successSoft
                                : root.summary.tcpStatus === "Failed" ? Theme.dangerSoft : Theme.surfaceMuted
                        }
                    }
                    Repeater {
                        model: ["Ping", "TCP"]
                        delegate: Label {
                            required property string modelData
                            visible: modelData === "TCP" ? !!root.summary.tcpRepeat
                                                         : !!root.summary.pingContinuous
                            Layout.fillWidth: true
                            text: modelData + " · " + root.rollingText(modelData, 5) + "\n"
                                  + root.rollingText(modelData, 15)
                                  + (root.interruptionText(modelData).length
                                     ? "\n" + root.interruptionText(modelData) : "")
                            wrapMode: Text.Wrap
                            textFormat: Text.PlainText
                            color: Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                        }
                    }
                    Label {
                        visible: !!root.summary.pingReason
                        Layout.fillWidth: true
                        text: qsTr("最近一次 Ping 失败：%1").arg(root.summary.pingReason || "")
                        textFormat: Text.PlainText
                        color: Theme.secondaryText
                        wrapMode: Text.Wrap
                    }
                    Label {
                        visible: !!root.summary.number
                        Layout.fillWidth: true
                        text: qsTr("Ping 有应答不代表服务可用；TCP 连接成功不代表协议握手成功。")
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                        wrapMode: Text.Wrap
                    }
                }
            }

            Panel {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.max(root.logsOpen ? 166 : 250,
                                                 root.height - parameters.implicitHeight
                                                 - summaryContent.implicitHeight
                                                 - logPanel.Layout.preferredHeight - 104)
                contentPadding: 11
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 6
                    RowLayout {
                        Layout.fillWidth: true
                        ModernIcon { name: "table"; iconSize: 18; iconColor: Theme.accent }
                        Label {
                            text: qsTr("检测结果（Ping 与 TCP）")
                            font.pixelSize: 16
                            font.weight: Font.DemiBold
                            color: Theme.primaryText
                        }
                        Item { Layout.fillWidth: true }
                        NetworkAction {
                            objectName: "btn_network_show_history"
                            text: root.showHistory ? qsTr("只看本次") : qsTr("查看历史")
                            compact: true
                            subtle: true
                            onClicked: root.showHistory = !root.showHistory
                        }
                        Check {
                            id: resultAuto
                            text: qsTr("自动滚动")
                            checked: true
                            onClicked: if (checked) resultTail.restart()
                        }
                        NetworkAction {
                            objectName: "btn_network_result_clear"
                            text: qsTr("清空结果")
                            iconName: "trash"
                            compact: true
                            enabled: root.idle && resultList.count > 0
                            onClicked: controller.clearResults()
                        }
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 32
                        radius: Theme.radiusSmall
                        color: Theme.surfaceBlue
                        Row {
                            anchors.fill: parent
                            Repeater {
                                model: root.resultColumns
                                Cell {
                                    required property var modelData
                                    width: resultList.width * modelData.weight
                                    height: 32
                                    text: modelData.title
                                    font.bold: true
                                }
                            }
                        }
                    }
                    ListView {
                        id: resultList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: root.showHistory ? controller.results : controller.currentResults
                        ScrollBar.vertical: AppScrollBar {}
                        onCountChanged: if (resultAuto.checked) resultTail.restart()
                        onHeightChanged: if (resultAuto.checked && count > 0) resultTail.restart()
                        Timer {
                            id: resultTail
                            interval: 60
                            onTriggered: {
                                if (!resultAuto.checked || !resultList.count)
                                    return;
                                resultList.forceLayout();
                                resultList.positionViewAtEnd();
                            }
                        }
                        section.property: "runNumber"
                        section.delegate: Rectangle {
                            id: batchHeader
                            required property string section
                            width: resultList.width
                            height: 26
                            color: Theme.surfaceMuted
                            Cell {
                                anchors.fill: parent
                                color: Theme.secondaryText
                                text: qsTr("检测批次 #%1").arg(batchHeader.section)
                                font.weight: Font.DemiBold
                            }
                        }
                        delegate: Rectangle {
                            id: resultRow
                            required property int index
                            required property var cells
                            required property string probeStatus
                            width: resultList.width
                            height: 32
                            color: index % 2 ? Theme.surfaceMuted : Theme.surface
                            Row {
                                Repeater {
                                    model: root.resultColumns
                                    Cell {
                                        required property var modelData
                                        width: resultList.width * modelData.weight
                                        height: 32
                                        text: resultRow.cells[modelData.cell] || ""
                                        textFormat: Text.PlainText
                                        color: modelData.cell !== 4 ? Theme.primaryText
                                             : resultRow.probeStatus === "Success" ? Theme.successText
                                             : resultRow.probeStatus === "Failed" ? Theme.danger : Theme.secondaryText
                                    }
                                }
                            }
                        }
                        Column {
                            anchors.centerIn: parent
                            visible: resultList.count === 0
                            spacing: 8
                            Rectangle {
                                width: 42
                                height: 42
                                radius: 11
                                anchors.horizontalCenter: parent.horizontalCenter
                                color: Theme.surfaceBlue
                                ModernIcon {
                                    anchors.centerIn: parent
                                    name: "table"
                                    iconSize: 22
                                    iconColor: Theme.secondaryText
                                }
                            }
                            Label {
                                text: qsTr("暂无检测结果")
                                color: Theme.secondaryText
                            }
                        }
                    }
                }
            }

            Panel {
                id: logPanel
                Layout.fillWidth: true
                Layout.preferredHeight: root.logsOpen ? 265 : 40
                contentPadding: 0

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0

                    NetworkFoldHeader {
                        objectName: "btn_network_toggle_logs"
                        Layout.fillWidth: true
                        expanded: root.logsOpen
                        text: qsTr("详细检测日志")
                        collapseName: qsTr("收起详细日志")
                        onClicked: {
                            root.logsOpen = !root.logsOpen;
                            if (root.logsOpen)
                                revealLog.restart();
                            else {
                                revealLog.stop();
                                page.returnToBounds();
                            }
                        }
                    }

                    Rectangle {
                        visible: root.logsOpen
                        Layout.fillWidth: true
                        Layout.leftMargin: 12
                        Layout.rightMargin: 12
                        Layout.preferredHeight: 1
                        color: Theme.divider
                    }

                    RowLayout {
                        objectName: "bar_network_log_actions"
                        visible: root.logsOpen
                        Layout.fillWidth: true
                        Layout.leftMargin: 12
                        Layout.rightMargin: 12
                        Layout.topMargin: 5
                        Layout.bottomMargin: 5
                        spacing: 5
                        Check {
                            id: logAuto
                            text: qsTr("自动滚动")
                            checked: true
                        }
                        Item { Layout.fillWidth: true }
                        NetworkAction { text: qsTr("清空"); compact: true; onClicked: controller.clearLogs() }
                        NetworkAction { text: qsTr("保存"); compact: true; onClicked: saveDialog.open() }
                        NetworkAction { text: qsTr("复制"); compact: true; onClicked: controller.copyLogs() }
                    }

                    Rectangle {
                        visible: root.logsOpen
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.leftMargin: 12
                        Layout.rightMargin: 12
                        Layout.bottomMargin: 10
                        color: Theme.logBackground
                        radius: Theme.radiusSmall
                        ScrollView {
                            anchors.fill: parent
                            anchors.margins: 5
                            clip: true
                            TextArea {
                                text: root.logsOpen ? controller.logs : ""
                                readOnly: true
                                selectByMouse: true
                                color: Theme.logText
                                font.family: "monospace"
                                font.pixelSize: Theme.fontSmall
                                textFormat: TextEdit.PlainText
                                wrapMode: TextEdit.WrapAnywhere
                                background: null
                                onTextChanged: if (logAuto.checked)
                                    Qt.callLater(() => cursorPosition = length)
                            }
                        }
                    }
                }
            }
        }
    }
}
