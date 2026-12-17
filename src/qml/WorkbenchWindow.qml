import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services

ApplicationWindow {
    id: window
    objectName: "powercomm_workbench"
    title: qsTr("PowerCommTools 工作台")
    width: Math.min(620, Screen.desktopAvailableWidth || 620)
    height: Math.min(420, Screen.desktopAvailableHeight || 420)
    minimumWidth: Math.min(360, Screen.desktopAvailableWidth || 360)
    minimumHeight: Math.min(285, Screen.desktopAvailableHeight || 285)
    visible: true
    color: Theme.darkPalette ? Theme.windowBackground : "#f3f6fb"

    // Keep the review palette local to the launcher; other tools use their own theme.
    readonly property color workbenchTitle: Theme.darkPalette ? Theme.titleText : "#142d4e"
    readonly property color workbenchSection: Theme.darkPalette ? Theme.primaryText : "#385374"
    readonly property color workbenchSecondary: Theme.darkPalette ? Theme.secondaryText : "#4e668a"
    readonly property color workbenchBorder: Theme.darkPalette ? Theme.border : "#d2e0f4"
    readonly property color workbenchSelected: Theme.darkPalette ? Theme.surfaceBlue : "#eff5ff"
    readonly property color workbenchSelectedBorder: Theme.darkPalette ? Theme.accent : "#95bdf6"
    readonly property color workbenchIdleBadge: Theme.darkPalette ? Theme.surfaceBlue : "#edf2f8"

    property bool closeApproved: false
    property int selectedTool: -1
    readonly property int columns: width < 550 ? 1 : 2
    readonly property var protocolTools: [
        { id: 0, name: "PowerComm104", detail: qsTr("IEC 104 通信调试"), protocolCode: "104" },
        { id: 1, name: "PowerComm61850", detail: qsTr("IEC 61850 MMS 通信调试"), protocolCode: "61850" }
    ]
    readonly property var utilityTools: [
        { id: 2, name: qsTr("文件浏览"), detail: qsTr("打开并查看本地工程文件"), icon: "file-browser.svg" },
        { id: 3, name: qsTr("网络调试"), detail: qsTr("网络连通性检查"), icon: "network-tools.svg" }
    ]

    Component.onCompleted: Theme.mode = ThemeService.mode

    Connections {
        target: ThemeService
        function onModeChanged() { Theme.mode = ThemeService.mode }
    }
    Connections {
        target: workbench
        function onToolsClosed() {
            window.closeApproved = true
            window.close()
        }
    }

    onClosing: event => {
        if (closeApproved || !workbench.hasActiveTools)
            return
        event.accepted = false
        if (!workbench.closing && !exitDialog.opened) {
            exitDialog.names = workbench.activeToolNames()
            exitDialog.open()
        }
    }

    function statusText(status) {
        switch (status) {
        case "running": return qsTr("运行中")
        case "starting": return qsTr("启动中")
        case "closing": return qsTr("退出中")
        case "unresponsive": return qsTr("未响应")
        case "failed": return qsTr("启动失败")
        case "missing": return qsTr("未安装")
        default: return qsTr("未启动")
        }
    }

    component ToolEntry: ItemDelegate {
        id: entry
        required property var tool
        readonly property string status: {
            // The revision changes whenever a tool transitions, without rebuilding
            // the delegate and losing keyboard focus.
            const revision = workbench.revision
            return workbench.state(tool.id)
        }
        readonly property bool cardHighlighted: window.selectedTool === tool.id || hovered
        readonly property bool running: status === "running"
        readonly property bool warning: status === "failed" || status === "unresponsive"
        objectName: "workbench_tool_" + tool.id
        enabled: !workbench.closing && status !== "missing"
        focusPolicy: Qt.StrongFocus
        hoverEnabled: true
        padding: 9
        implicitHeight: 60
        text: tool.name
        Accessible.name: tool.name + " · " + window.statusText(status)
        Accessible.description: tool.detail + " · " + qsTr("双击或按回车启动或切回")
        onClicked: window.selectedTool = tool.id
        onDoubleClicked: open()
        Keys.onReturnPressed: open()
        Keys.onEnterPressed: open()
        Keys.onSpacePressed: open()

        function open() {
            if (!enabled)
                return
            window.selectedTool = tool.id
            workbench.openTool(tool.id)
        }

        background: Rectangle {
            radius: 7
            color: entry.cardHighlighted ? window.workbenchSelected : Theme.surface
            border.color: entry.visualFocus ? Theme.accent
                         : entry.cardHighlighted ? window.workbenchSelectedBorder : window.workbenchBorder
            border.width: entry.visualFocus ? 2 : 1
        }
        contentItem: RowLayout {
            spacing: 8
            Item {
                Layout.preferredWidth: 36
                Layout.preferredHeight: 36
                Layout.alignment: Qt.AlignVCenter
                Loader {
                    anchors.fill: parent
                    sourceComponent: entry.tool.protocolCode ? protocolBadge : utilityIcon
                }
                Component {
                    id: protocolBadge
                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: 1
                        radius: 7
                        // Rounded app tile and blue base from the review art.
                        // Live text stays sharp at fractional DPI and needs no SVG fonts.
                        gradient: Gradient {
                            GradientStop { position: 0; color: "#f1fbff" }
                            GradientStop { position: 0.81; color: "#dcefff" }
                            GradientStop { position: 0.82; color: "#0794ff" }
                            GradientStop { position: 1; color: "#086bff" }
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 3
                            text: "IEC"
                            font.pixelSize: 7
                            font.weight: Font.DemiBold
                            color: "#174476"
                        }
                        Text {
                            id: protocolCode
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 11
                            text: entry.tool.protocolCode
                            font.pixelSize: 14
                            font.weight: Font.Bold
                            color: "#06275f"
                            transform: Scale {
                                origin.x: protocolCode.width / 2
                                xScale: protocolCode.text.length > 3 ? 0.65 : 0.88
                            }
                        }
                        Rectangle {
                            x: 4
                            y: parent.height - 4.5
                            width: 2
                            height: 2
                            radius: 1
                            color: "#70f5ff"
                        }
                    }
                }
                Component {
                    id: utilityIcon
                    Image {
                        source: "qrc:/qt/qml/PowerCommTools/icons/" + entry.tool.icon
                        sourceSize.width: Math.ceil(width * window.Screen.devicePixelRatio)
                        sourceSize.height: Math.ceil(height * window.Screen.devicePixelRatio)
                        fillMode: Image.PreserveAspectFit
                    }
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1
                Label {
                    Layout.fillWidth: true
                    text: entry.tool.name
                    color: window.workbenchTitle
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
                Label {
                    Layout.fillWidth: true
                    text: entry.tool.detail
                    color: window.workbenchSecondary
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }
            }
            Rectangle {
                Layout.preferredWidth: stateContents.implicitWidth + 10
                Layout.preferredHeight: 21
                radius: 6
                color: entry.running ? Theme.successSoft
                     : entry.warning ? Theme.dangerSoft : window.workbenchIdleBadge
                Row {
                    id: stateContents
                    anchors.centerIn: parent
                    spacing: 4
                    Rectangle {
                        visible: entry.running
                        anchors.verticalCenter: parent.verticalCenter
                        width: 5
                        height: 5
                        radius: width / 2
                        color: Theme.successText
                    }
                    Label {
                        text: window.statusText(entry.status)
                        color: entry.running ? Theme.successText
                             : entry.warning ? Theme.danger : window.workbenchSecondary
                        font.pixelSize: 11
                    }
                }
            }
        }
    }

    ScrollView {
        id: scroll
        anchors.fill: parent
        anchors.margins: 18
        clip: true
        contentWidth: availableWidth
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

        ColumnLayout {
            width: scroll.availableWidth
            spacing: 7

            RowLayout {
                Layout.fillWidth: true
                Layout.bottomMargin: 1
                spacing: 8
                Label {
                    text: qsTr("应用")
                    color: window.workbenchTitle
                    font.pixelSize: 23
                    font.weight: Font.Bold
                }
                Item { Layout.fillWidth: true }
                Label {
                    visible: window.columns === 2
                    text: qsTr("双击启动，已运行则切回原窗口")
                    color: window.workbenchSecondary
                    font.pixelSize: 11
                }
            }
            Label {
                text: qsTr("协议调试")
                color: window.workbenchSection
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
            GridLayout {
                Layout.fillWidth: true
                columns: window.columns
                columnSpacing: 8
                rowSpacing: 8
                uniformCellWidths: true
                Repeater {
                    model: window.protocolTools
                    ToolEntry { required property var modelData; tool: modelData; Layout.fillWidth: true }
                }
            }
            Label {
                Layout.topMargin: 7
                text: qsTr("辅助工具")
                color: window.workbenchSection
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
            GridLayout {
                Layout.fillWidth: true
                columns: window.columns
                columnSpacing: 8
                rowSpacing: 8
                uniformCellWidths: true
                Repeater {
                    model: window.utilityTools
                    ToolEntry { required property var modelData; tool: modelData; Layout.fillWidth: true }
                }
            }
            Label {
                visible: window.columns === 1 && !workbench.notice.length
                text: qsTr("双击启动，已运行则切回原窗口")
                color: Theme.secondaryText
                font.pixelSize: 11
            }
            Label {
                id: notice
                objectName: "workbench_notice"
                visible: text.length > 0
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: workbench.notice
                color: Theme.secondaryText
                font.pixelSize: 12
            }
        }
    }

    AppDialog {
        id: exitDialog
        objectName: "workbench_exit_dialog"
        anchors.centerIn: parent
        width: Math.min(430, window.width - 28)
        modal: true
        title: qsTr("退出 PowerCommTools？")
        property var names: []
        onOpened: cancelButton.forceActiveFocus()

        contentItem: ColumnLayout {
            spacing: 10
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("关闭以下工具会断开其中的连接或订阅。")
                color: Theme.secondaryText
            }
            Repeater {
                model: exitDialog.names
                delegate: Label {
                    required property string modelData
                    text: modelData
                    color: Theme.primaryText
                    font.weight: Font.DemiBold
                }
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("工作台会等待各工具正常退出，不会强制结束。")
                color: Theme.secondaryText
            }
        }
        footer: DialogButtonBox {
            alignment: Qt.AlignRight
            padding: 12
            spacing: 8
            AppButton {
                id: cancelButton
                text: qsTr("取消")
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }
            AppButton {
                text: qsTr("关闭工具并退出")
                primary: true
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
            }
        }
        onAccepted: workbench.closeTools()
    }
}
