pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import PowerCommTools

Item {
    id: root
    property alias diagnostics: controller
    property int currentTool: 0
    readonly property bool idle: controller.state === "Idle"
    readonly property string targetValidation: controller.targetError(target.text)
    function options() {
        return {
            target: target.text,
            source: source.currentValue || "",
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
        if (idle)
            controller.start(options());
    }
    function usePort(value) {
        if (idle)
            port.value = value;
    }
    function selectTool(index) {
        if (currentTool === 0 && index !== 0)
            controller.stop();
        currentTool = index;
    }
    function openProbe(probeType, interfaceId, sourceIp) {
        selectTool(0);
        ping.checked = probeType !== "tcp";
        tcp.checked = probeType === "tcp";
        controller.refreshInterfaces();
        Qt.callLater(function () {
            source.currentIndex = Math.max(0, source.indexOfValue(sourceIp));
        });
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
            source.currentIndex = Math.max(0, source.indexOfValue(c.source));
        selectTool(currentTool);
    }
    component NetworkAction: AppButton {
        modernIcons: true
    }
    component Heading: RowLayout {
        id: heading
        required property string title
        required property string subtitle
        property string iconName: "network"
        spacing: 12
        Rectangle {
            Layout.preferredWidth: 44
            Layout.preferredHeight: 44
            radius: Theme.radiusLarge
            color: Theme.accentSoft
            ModernIcon {
                anchors.centerIn: parent
                name: heading.iconName
                iconSize: 25
                iconColor: Theme.accent
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Label {
                text: heading.title
                font.pixelSize: Theme.fontHeading
                font.bold: true
                color: Theme.primaryText
            }
            Label {
                text: heading.subtitle
                font.pixelSize: Theme.fontSmall
                color: Theme.secondaryText
                Layout.fillWidth: true
                elide: Text.ElideRight
            }
        }
    }
    component Field: TextField {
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
        Keys.onReturnPressed: root.start()
        Keys.onEnterPressed: root.start()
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
    Dialog {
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
    Rectangle {
        id: toolTabs
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 12
        height: 48
        color: "transparent"
        RowLayout {
            anchors.fill: parent
            spacing: 6
            Repeater {
                model: [
                    {
                        label: qsTr("网络检测"),
                        icon: "network"
                    },
                    {
                        label: qsTr("网卡 / IP / 路由"),
                        icon: "computer"
                    },
                    {
                        label: qsTr("ARP"),
                        icon: "layers"
                    }
                ]
                delegate: Button {
                    id: toolTab
                    required property int index
                    required property var modelData
                    objectName: "btn_network_tool_" + index
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    text: modelData.label
                    leftPadding: 42
                    font.pixelSize: Theme.fontBody
                    font.weight: root.currentTool === index ? Font.DemiBold : Font.Medium
                    palette.buttonText: root.currentTool === index ? "white" : Theme.primaryText
                    background: Rectangle {
                        radius: Theme.radiusSmall
                        color: root.currentTool === toolTab.index ? Theme.accent : Theme.surfaceBlue
                        border.color: root.currentTool === toolTab.index ? Theme.accent : Theme.border
                    }
                    ModernIcon {
                        name: toolTab.modelData.icon
                        iconSize: 19
                        iconColor: root.currentTool === toolTab.index ? "white" : Theme.accent
                        anchors.left: parent.left
                        anchors.leftMargin: Math.max(14, (parent.width - toolTab.contentItem.implicitWidth) / 2 - 16)
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    onClicked: root.selectTool(index)
                }
            }
        }
    }
    Flickable {
        id: page
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: toolTabs.bottom
        anchors.bottom: parent.bottom
        anchors.topMargin: 6
        visible: root.currentTool === 0
        clip: true
        contentWidth: width
        contentHeight: Math.max(height, 760)
        ScrollBar.vertical: ScrollBar {}
        ColumnLayout {
            x: 12
            y: 12
            width: page.width - 24
            height: page.contentHeight - 24
            spacing: 12
            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredHeight: 440
                spacing: 12
                Panel {
                    Layout.preferredWidth: (root.width - 36) * 0.46
                    Layout.minimumWidth: 0
                    implicitWidth: 0
                    Layout.fillHeight: true
                    contentPadding: 16
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 10
                        Heading {
                            Layout.fillWidth: true
                            title: qsTr("网络检测设置")
                            subtitle: qsTr("配置目标地址、源网卡和超时参数")
                            iconName: "settings"
                        }
                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            enabled: root.idle
                            columnSpacing: 12
                            Caption {
                                text: qsTr("目标 IP / 域名")
                            }
                            Caption {
                                text: qsTr("本地网卡（指定源 IP）")
                            }
                            Field {
                                id: target
                                objectName: "le_network_target"
                                Layout.fillWidth: true
                                text: "192.168.1.102"
                                placeholderText: qsTr("输入 IP 或域名")
                                onAccepted: root.start()
                            }
                            ComboBox {
                                id: source
                                Layout.fillWidth: true
                                Layout.minimumWidth: 0
                                model: controller.interfaces
                                textRole: "label"
                                valueRole: "address"
                                font.pixelSize: Theme.fontSmall
                                ToolTip.visible: hovered
                                ToolTip.text: currentText
                                implicitWidth: 180
                                implicitHeight: 38
                                contentItem: Cell {
                                    text: source.displayText
                                    rightPadding: 24
                                }
                                indicator: ModernIcon {
                                    x: source.width - 22
                                    anchors.verticalCenter: parent.verticalCenter
                                    name: "chevron"
                                    rotation: 90
                                    iconSize: 12
                                    iconColor: Theme.accent
                                }
                                background: Rectangle {
                                    color: Theme.surface
                                    border.color: Theme.border
                                    radius: Theme.radiusSmall
                                }
                            }
                            Check {
                                id: ping
                                objectName: "chk_network_ping"
                                text: qsTr("Ping 检测")
                                checked: true
                            }
                            Check {
                                id: tcp
                                objectName: "chk_network_tcp"
                                text: qsTr("TCP 端口检测")
                                checked: true
                            }
                            RowLayout {
                                Layout.fillWidth: true
                                ColumnLayout {
                                    Caption {
                                        text: qsTr("发送次数")
                                    }
                                    NumberField {
                                        id: count
                                        objectName: "spb_network_count"
                                        from: 1
                                        to: 100
                                        value: 4
                                        enabled: ping.checked && !continuous.checked
                                        Layout.fillWidth: true
                                    }
                                }
                                ColumnLayout {
                                    Caption {
                                        text: qsTr("超时（ms）")
                                    }
                                    NumberField {
                                        id: timeout
                                        from: 100
                                        to: 30000
                                        value: 1000
                                        Layout.fillWidth: true
                                    }
                                }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                enabled: tcp.checked
                                Caption {
                                    text: qsTr("目标端口")
                                }
                                NumberField {
                                    id: port
                                    objectName: "spb_network_port"
                                    from: 1
                                    to: 65535
                                    value: 2404
                                    Layout.fillWidth: true
                                }
                            }
                            Check {
                                id: continuous
                                text: qsTr("连续 Ping（不停止）")
                                enabled: ping.checked
                            }
                            RowLayout {
                                NetworkAction {
                                    objectName: "btn_network_port_2404"
                                    text: "2404"
                                    subtle: true
                                    enabled: tcp.checked
                                    onClicked: root.usePort(2404)
                                }
                                NetworkAction {
                                    objectName: "btn_network_port_102"
                                    text: "102"
                                    subtle: true
                                    enabled: tcp.checked
                                    onClicked: root.usePort(102)
                                }
                            }
                        }
                        Check {
                            id: ipv6
                            text: qsTr("IPv6 检测")
                            enabled: root.idle
                        }
                        Label {
                            Layout.fillWidth: true
                            text: root.targetValidation || controller.error
                            visible: text.length > 0
                            color: Theme.danger
                            font.pixelSize: Theme.fontSmall
                            wrapMode: Text.Wrap
                        }
                        Item {
                            Layout.fillHeight: true
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 6
                            NetworkAction {
                                objectName: "btn_network_start"
                                text: qsTr("开始检测")
                                primary: true
                                iconName: "play"
                                Layout.fillWidth: true
                                enabled: root.idle && root.targetValidation.length === 0 && (ping.checked || tcp.checked)
                                onClicked: root.start()
                            }
                            NetworkAction {
                                objectName: "btn_network_stop"
                                text: controller.state === "Stopping" ? qsTr("停止中…") : qsTr("停止")
                                enabled: controller.state === "Running"
                                onClicked: controller.stop()
                            }
                            NetworkAction {
                                text: qsTr("清空结果")
                                onClicked: controller.results.clear()
                            }
                            NetworkAction {
                                text: qsTr("保存配置")
                                enabled: root.idle
                                onClicked: controller.saveConfiguration(root.options())
                            }
                        }
                    }
                }
                Panel {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    implicitWidth: 0
                    Layout.fillHeight: true
                    contentPadding: 14
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 10
                        Heading {
                            Layout.fillWidth: true
                            title: qsTr("检测结果（Ping 与 TCP）")
                            subtitle: qsTr("实时显示每次检测结果")
                            iconName: "report"
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Check {
                                id: resultAuto
                                text: qsTr("自动滚动")
                                checked: true
                            }
                            Item {
                                Layout.fillWidth: true
                            }
                            NetworkAction {
                                objectName: "btn_network_result_clear"
                                text: qsTr("清空结果")
                                iconName: "trash"
                                onClicked: controller.results.clear()
                            }
                        }
                        Flickable {
                            id: resultHorizontal
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            contentWidth: Math.max(width, 740)
                            contentHeight: height
                            ScrollBar.horizontal: ScrollBar {}
                            Column {
                                width: resultHorizontal.contentWidth
                                height: resultHorizontal.height
                                Rectangle {
                                    width: parent.width
                                    height: 34
                                    color: Theme.surfaceBlue
                                    Row {
                                        anchors.fill: parent
                                        Repeater {
                                            model: ["#", qsTr("类型"), qsTr("目标地址"), qsTr("端口"), qsTr("状态"), qsTr("响应时间"), qsTr("失败原因"), qsTr("时间")]
                                            Cell {
                                                required property int index
                                                required property string modelData
                                                width: resultHorizontal.contentWidth * [0.05, 0.07, 0.18, 0.07, 0.10, 0.11, 0.19, 0.23][index]
                                                height: 34
                                                text: modelData
                                                font.bold: true
                                            }
                                        }
                                    }
                                }
                                ListView {
                                    id: resultList
                                    width: parent.width
                                    height: parent.height - 34
                                    clip: true
                                    model: controller.results
                                    ScrollBar.vertical: ScrollBar {}
                                    onCountChanged: if (resultAuto.checked)
                                        Qt.callLater(positionViewAtEnd)
                                    delegate: Rectangle {
                                        id: resultRow
                                        required property int index
                                        required property var cells
                                        required property string probeStatus
                                        width: resultList.width
                                        height: 34
                                        color: index % 2 ? Theme.surfaceMuted : Theme.surface
                                        Row {
                                            Repeater {
                                                model: resultRow.cells
                                                Cell {
                                                    required property int index
                                                    required property var modelData
                                                    width: resultList.width * [0.05, 0.07, 0.18, 0.07, 0.10, 0.11, 0.19, 0.23][index]
                                                    height: 34
                                                    text: (index === 4 ? "● " : "") + modelData
                                                    color: index !== 4 ? Theme.primaryText : resultRow.probeStatus === "Success" ? Theme.success : resultRow.probeStatus === "Failed" ? Theme.danger : Theme.mutedText
                                                }
                                            }
                                        }
                                    }
                                    Label {
                                        anchors.centerIn: parent
                                        visible: resultList.count === 0
                                        text: qsTr("暂无检测结果")
                                        color: Theme.mutedText
                                    }
                                }
                            }
                        }
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredHeight: 300
                spacing: 12
                Panel {
                    Layout.preferredWidth: (root.width - 36) * 0.63
                    Layout.minimumWidth: 0
                    implicitWidth: 0
                    Layout.fillHeight: true
                    contentPadding: 14
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 8
                        Heading {
                            Layout.fillWidth: true
                            title: qsTr("详细检测日志")
                            subtitle: qsTr("显示检测过程、源地址与错误详情")
                            iconName: "document"
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Check {
                                id: logAuto
                                text: qsTr("自动滚动")
                                checked: true
                            }
                            Item {
                                Layout.fillWidth: true
                            }
                            NetworkAction {
                                text: qsTr("清空")
                                onClicked: controller.clearLogs()
                            }
                            NetworkAction {
                                text: qsTr("保存")
                                onClicked: saveDialog.open()
                            }
                            NetworkAction {
                                text: qsTr("复制")
                                onClicked: controller.copyLogs()
                            }
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            color: Theme.logBackground
                            radius: Theme.radiusSmall
                            ScrollView {
                                id: logScroll
                                anchors.fill: parent
                                anchors.margins: 8
                                clip: true
                                TextArea {
                                    id: logText
                                    text: controller.logs
                                    readOnly: true
                                    selectByMouse: true
                                    color: Theme.logText
                                    font.family: "Consolas"
                                    font.pixelSize: Theme.fontSmall
                                    textFormat: TextEdit.PlainText
                                    wrapMode: TextEdit.WrapAnywhere
                                    background: null
                                    onTextChanged: if (logAuto.checked)
                                        Qt.callLater(function () {
                                            logScroll.contentItem.contentY = Math.max(0, logText.implicitHeight - logScroll.availableHeight);
                                        })
                                }
                            }
                        }
                    }
                }
                Panel {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    implicitWidth: 0
                    Layout.fillHeight: true
                    contentPadding: 14
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 8
                        Heading {
                            Layout.fillWidth: true
                            title: qsTr("常用协议端口")
                            subtitle: qsTr("使用仅填写端口，不启动检测")
                            iconName: "cube"
                        }
                        NetworkAction {
                            text: qsTr("+ 自定义协议")
                            enabled: root.idle
                            onClicked: presetDialog.open()
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Cell {
                                text: qsTr("协议名称")
                                Layout.fillWidth: true
                                font.bold: true
                            }
                            Cell {
                                text: qsTr("端口")
                                Layout.preferredWidth: 46
                                font.bold: true
                            }
                            Cell {
                                text: qsTr("说明")
                                visible: root.width >= 1250
                                Layout.preferredWidth: 95
                                font.bold: true
                            }
                            Cell {
                                text: qsTr("操作")
                                Layout.preferredWidth: 56
                                font.bold: true
                            }
                        }
                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: controller.presets
                            ScrollBar.vertical: ScrollBar {}
                            delegate: Rectangle {
                                id: presetRow
                                required property var modelData
                                required property int index
                                width: ListView.view.width
                                height: 36
                                color: index % 2 ? Theme.surfaceMuted : Theme.surfaceBlue
                                RowLayout {
                                    anchors.fill: parent
                                    spacing: 4
                                    Cell {
                                        text: presetRow.modelData.name
                                        Layout.fillWidth: true
                                        Layout.preferredWidth: 130
                                    }
                                    Cell {
                                        text: presetRow.modelData.port
                                        Layout.preferredWidth: 46
                                    }
                                    Cell {
                                        text: presetRow.modelData.description
                                        visible: root.width >= 1250
                                        Layout.preferredWidth: 95
                                    }
                                    NetworkAction {
                                        text: qsTr("使用")
                                        subtle: true
                                        implicitHeight: 30
                                        enabled: root.idle
                                        onClicked: root.usePort(presetRow.modelData.port)
                                        ToolTip.visible: hovered
                                        ToolTip.text: presetRow.modelData.description
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    NetworkInfoPage {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: toolTabs.bottom
        anchors.bottom: parent.bottom
        anchors.topMargin: 6
        visible: root.currentTool === 1
        onProbeRequested: (probeType, interfaceId, sourceIp) => root.openProbe(probeType, interfaceId, sourceIp)
    }
    Panel {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: toolTabs.bottom
        anchors.bottom: parent.bottom
        anchors.margins: 12
        visible: root.currentTool === 2
        ColumnLayout {
            anchors.centerIn: parent
            spacing: 10
            ModernIcon {
                Layout.alignment: Qt.AlignHCenter
                name: "layers"
                iconColor: Theme.accent
                iconSize: 42
            }
            Label {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("ARP 工具")
                color: Theme.primaryText
                font.pixelSize: Theme.fontHeading
                font.bold: true
            }
            Label {
                Layout.alignment: Qt.AlignHCenter
                text: qsTr("ARP 查询与诊断将在后续版本提供")
                color: Theme.secondaryText
                font.pixelSize: Theme.fontBody
            }
        }
    }
}
