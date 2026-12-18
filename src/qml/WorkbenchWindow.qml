import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Shapes
import PowerComm.AppSupport
import PowerComm.Controls
import PowerComm.Services

ApplicationWindow {
    id: window
    objectName: "powercomm_workbench"
    title: qsTr("PowerCommTools 工作台")
    width: Math.min(768, Screen.desktopAvailableWidth || 768)
    height: Math.min(426, Screen.desktopAvailableHeight || 426)
    minimumWidth: Math.min(360, Screen.desktopAvailableWidth || 360)
    minimumHeight: Math.min(285, Screen.desktopAvailableHeight || 285)
    visible: true
    color: "transparent"
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowSystemMenuHint
           | Qt.WindowMinimizeButtonHint | Qt.WindowMaximizeButtonHint | Qt.WindowCloseButtonHint
    readonly property real frameRadius: visibility === Window.Maximized ? 0 : 10
    readonly property color bodyTint: Theme.darkPalette ? Theme.windowBackground : "#f5f8fd"
    readonly property color frameBorder: Theme.darkPalette ? Theme.windowBorder : "#bccee8"
    readonly property color sectionDivider: Theme.darkPalette ? Theme.border : "#d7e4f5"

    // Keep the launcher's light review styling; other modes use the shared palettes.
    readonly property color workbenchTitle: Theme.darkPalette ? Theme.titleText : "#152f51"
    readonly property color workbenchSection: Theme.darkPalette ? Theme.primaryText : "#385374"
    readonly property color workbenchSecondary: Theme.darkPalette ? Theme.secondaryText : "#536987"
    readonly property color workbenchBorder: Theme.darkPalette ? Theme.border : "#cfe0f5"
    readonly property color workbenchSelected: Theme.darkPalette ? Theme.surfaceBlue : "#f0f6ff"
    readonly property color workbenchSelectedBorder: Theme.darkPalette ? Theme.accent : "#a0c3f2"
    readonly property color workbenchIdleBadge: Theme.darkPalette ? Theme.surfaceBlue : "#f0f4f9"

    property bool closeApproved: false
    property int selectedTool: -1
    readonly property int columns: width < 620 ? 1 : 2
    readonly property var protocolTools: [
        { id: 0, name: "PowerComm104", detail: qsTr("IEC 104 通信调试"), protocolCode: "104" },
        { id: 1, name: "PowerComm61850", detail: qsTr("IEC 61850 MMS 通信调试"), protocolCode: "61850" },
        { id: 4, name: "PowerCommModbus", detail: "Modbus TCP / RTU", protocolCode: "MOD" },
        { id: 5, name: "PowerComm103", detail: "IEC 60870-5-103", protocolCode: "103", planned: !workbench.iec103Enabled }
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
        case "planned": return qsTr("后续接入")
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
        readonly property bool planned: tool.planned === true
        readonly property string status: {
            if (planned)
                return "planned"
            // The revision changes whenever a tool transitions, without rebuilding
            // the delegate and losing keyboard focus.
            const revision = workbench.revision
            return workbench.state(tool.id)
        }
        readonly property bool cardHighlighted: !planned && (window.selectedTool === tool.id || hovered)
        readonly property bool running: status === "running"
        readonly property bool warning: status === "failed" || status === "unresponsive"
        objectName: "workbench_tool_" + tool.id
        enabled: !planned && !workbench.closing && status !== "missing"
        focusPolicy: Qt.StrongFocus
        hoverEnabled: true
        padding: 10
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
            antialiasing: true
            color: entry.planned ? (Theme.darkPalette ? Theme.surfaceMuted : "#f8fafd")
                                : entry.cardHighlighted ? window.workbenchSelected : Theme.surface
            border.color: entry.visualFocus ? Theme.accent
                         : entry.cardHighlighted ? window.workbenchSelectedBorder : window.workbenchBorder
            border.width: entry.planned ? 0 : entry.visualFocus ? 2 : 1
            Shape {
                anchors.fill: parent
                visible: entry.planned
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    fillColor: "transparent"
                    strokeColor: window.workbenchBorder
                    strokeWidth: 1
                    strokeStyle: ShapePath.DashLine
                    dashPattern: [3, 2]
                    PathRectangle { x: 0.5; y: 0.5; width: entry.width - 1; height: entry.height - 1; radius: 7 }
                }
            }
        }
        contentItem: RowLayout {
            spacing: 7
            Item {
                Layout.preferredWidth: 36
                Layout.preferredHeight: 36
                Layout.alignment: Qt.AlignVCenter
                Loader {
                    anchors.fill: parent
                    sourceComponent: entry.planned && entry.tool.protocolCode === "103" ? planned103
                                     : entry.tool.protocolCode ? protocolBadge : utilityIcon
                }
                Component {
                    id: protocolBadge
                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: 3
                        radius: 7
                        antialiasing: true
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
                            text: entry.tool.protocolCode === "MOD" ? "MOD" : "IEC"
                            font.pixelSize: entry.tool.protocolCode === "MOD" ? 9 : 6
                            font.weight: Font.DemiBold
                            color: "#174476"
                        }
                        Text {
                            id: protocolCode
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 10
                            text: entry.tool.protocolCode === "MOD" ? "BUS" : entry.tool.protocolCode
                            font.pixelSize: entry.tool.protocolCode === "MOD" ? 9 : 12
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
                    id: planned103
                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: 2
                        radius: 7
                        color: Theme.darkPalette ? Theme.surfaceBlue : "#ebf0f8"
                        Text {
                            x: 0; width: parent.width; y: 4
                            horizontalAlignment: Text.AlignHCenter
                            text: "IEC"
                            font.pixelSize: 8
                            font.weight: Font.DemiBold
                            color: window.workbenchSecondary
                        }
                        Text {
                            x: 0; width: parent.width; y: 13
                            horizontalAlignment: Text.AlignHCenter
                            text: "103"
                            font.pixelSize: 12
                            font.weight: Font.Bold
                            color: window.workbenchSecondary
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
                color: entry.running ? (Theme.darkPalette ? Theme.successSoft : "#e6f5ec")
                     : entry.warning ? Theme.dangerSoft
                     : entry.planned && !Theme.darkPalette ? "#edf1f7" : window.workbenchIdleBadge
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

    component ChromeButton: AppButton {
        id: button
        required property string glyphPath
        width: 43
        height: 40
        windowControlStyle: true
        subtle: true
        leftPadding: 0
        rightPadding: 0
        Shape {
            anchors.centerIn: parent
            width: 14
            height: 14
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                fillColor: "transparent"
                strokeColor: button.effectiveIconColor
                strokeWidth: 1
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin
                PathSvg { path: button.glyphPath }
            }
        }
    }

    WindowChrome {
        id: chrome
        window: window
        titleBarItem: titleBar
        maximizeButtonItem: maximizeButton
        darkFrame: Theme.darkPalette
        interactiveItems: [languageButton, themeButton, minimizeButton, closeButton]
        onNonClientPressed: {
            languageMenu.close()
            themeButton.dismissMenu()
        }
    }

    Rectangle {
        anchors.fill: parent
        color: window.bodyTint
        radius: window.frameRadius
        antialiasing: true
    }

    Rectangle {
        id: titleBar
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 1
        height: 43
        topLeftRadius: Math.max(0, window.frameRadius - 1)
        topRightRadius: topLeftRadius
        color: Theme.surface
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 1
            color: window.sectionDivider
        }
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 15
            anchors.rightMargin: 0
            spacing: 9
            Image {
                Layout.preferredWidth: 19
                Layout.preferredHeight: 19
                source: "qrc:/qt/qml/PowerComm/AppSupport/icons/app.png"
                fillMode: Image.PreserveAspectFit
                mipmap: true
            }
            Label {
                Layout.fillWidth: true
                text: window.title
                color: window.workbenchTitle
                font.pixelSize: 14
                font.weight: Font.Bold
                elide: Text.ElideRight
            }
            AppButton {
                id: languageButton
                objectName: "btn_workbench_language"
                Layout.alignment: Qt.AlignVCenter
                implicitWidth: 36
                implicitHeight: 32
                leftPadding: 0
                rightPadding: 0
                text: ""
                iconName: "language"
                modernIcons: true
                windowControlStyle: true
                windowControlIconSize: 20
                forcedHover: languageMenu.visible
                subtle: true
                Accessible.name: qsTranslate("SettingsPage", "Interface language")
                ToolTip.visible: hovered && !languageMenu.visible
                ToolTip.delay: 400
                ToolTip.text: Accessible.name
                onClicked: {
                    if (languageMenu.visible) {
                        languageMenu.close()
                    } else {
                        themeButton.dismissMenu()
                        languageMenu.open()
                    }
                }

                Popup {
                    id: languageMenu
                    objectName: "mnu_workbench_language"
                    x: languageButton.width - width
                    y: languageButton.height + 6
                    width: 200
                    padding: 8
                    popupType: Popup.Item
                    modal: true
                    dim: false
                    focus: true
                    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
                    readonly property var choices: [
                        { code: "system", label: qsTranslate("SettingsPage", "Follow system") },
                        { code: "zh-CN", label: "简体中文" },
                        { code: "en", label: "English" },
                        { code: "ja", label: "日本語" },
                        { code: "ko", label: "한국어" },
                        { code: "fr", label: "Français" }
                    ]

                    function selectLanguage(code) {
                        if (LanguageService.setLanguage(code))
                            languageMenu.close()
                        else
                            languageError.visible = true
                    }
                    onOpened: {
                        languageError.visible = false
                        languageList.currentIndex = Math.max(0, choices.findIndex(
                            choice => choice.code === LanguageService.language))
                        languageList.forceActiveFocus(Qt.PopupFocusReason)
                    }
                    Connections {
                        target: window
                        enabled: languageMenu.visible
                        function onActiveChanged() {
                            if (!window.active)
                                languageMenu.close()
                        }
                    }
                    background: Rectangle {
                        radius: Theme.radius
                        color: Theme.surface
                        border.width: 1
                        border.color: Theme.border
                    }
                    contentItem: ColumnLayout {
                        spacing: 2
                        Label {
                            Layout.leftMargin: 10
                            Layout.rightMargin: 10
                            Layout.topMargin: 2
                            Layout.bottomMargin: 8
                            text: languageButton.Accessible.name
                            font.pixelSize: Theme.fontSmall
                            color: Theme.secondaryText
                        }
                        ListView {
                            id: languageList
                            Layout.fillWidth: true
                            Layout.preferredHeight: Math.min(count * 32, Math.max(64, window.height - 110))
                            clip: true
                            model: languageMenu.choices
                            keyNavigationEnabled: true
                            keyNavigationWraps: true
                            boundsBehavior: Flickable.StopAtBounds
                            ScrollBar.vertical: ScrollBar {}
                            Keys.onReturnPressed: languageMenu.selectLanguage(model[currentIndex].code)
                            Keys.onEnterPressed: languageMenu.selectLanguage(model[currentIndex].code)
                            Keys.onSpacePressed: languageMenu.selectLanguage(model[currentIndex].code)
                            delegate: ItemDelegate {
                                id: languageOption
                                required property var modelData
                                required property int index
                                objectName: "mni_workbench_language_" + modelData.code
                                readonly property bool selected: modelData.code === LanguageService.language
                                width: ListView.view.width
                                height: 32
                                hoverEnabled: true
                                highlighted: ListView.isCurrentItem && languageList.activeFocus
                                text: modelData.label
                                Accessible.role: Accessible.RadioButton
                                Accessible.checked: selected
                                onClicked: languageMenu.selectLanguage(modelData.code)
                                background: Rectangle {
                                    radius: Theme.radiusSmall
                                    color: languageOption.hovered || languageOption.highlighted
                                           ? Theme.surfaceBlue : "transparent"
                                }
                                contentItem: RowLayout {
                                    Label {
                                        Layout.fillWidth: true
                                        text: languageOption.text
                                        elide: Text.ElideRight
                                        font.pixelSize: Theme.fontBody
                                        font.weight: languageOption.selected ? Font.DemiBold : Font.Normal
                                        color: languageOption.selected ? Theme.accentDark : Theme.primaryText
                                    }
                                    ModernIcon {
                                        name: "check"
                                        iconColor: Theme.accent
                                        iconSize: 16
                                        visible: languageOption.selected
                                    }
                                }
                            }
                        }
                        Label {
                            id: languageError
                            Layout.fillWidth: true
                            visible: false
                            wrapMode: Text.WordWrap
                            font.pixelSize: Theme.fontSmall
                            color: Theme.danger
                            text: qsTranslate("SettingsPage",
                                              "Could not load the language resources. The previous language is still active.")
                        }
                    }
                }
            }
            ThemeMenuButton {
                id: themeButton
                Layout.alignment: Qt.AlignVCenter
                ToolTip.visible: hovered && !menuOpen
                ToolTip.delay: 400
                ToolTip.text: Accessible.name
            }
            Row {
                Layout.alignment: Qt.AlignVCenter
                ChromeButton {
                    id: minimizeButton
                    objectName: "btn_workbench_minimize"
                    glyphPath: "M2 7 H12"
                    Accessible.name: qsTr("最小化")
                    onClicked: window.showMinimized()
                }
                ChromeButton {
                    id: maximizeButton
                    objectName: "btn_workbench_maximize"
                    glyphPath: window.visibility === Window.Maximized
                               ? "M4 4 V2 H12 V10 H10 M2 4 H10 V12 H2 Z"
                               : "M2.5 2.5 H11.5 V11.5 H2.5 Z"
                    forcedHover: chrome.maximizeButtonHovered
                    Accessible.name: window.visibility === Window.Maximized ? qsTr("还原") : qsTr("最大化")
                    onClicked: chrome.toggleMaximized()
                }
                ChromeButton {
                    id: closeButton
                    objectName: "btn_workbench_close"
                    glyphPath: "M2.5 2.5 L11.5 11.5 M11.5 2.5 L2.5 11.5"
                    dangerAction: true
                    Accessible.name: qsTr("关闭")
                    onClicked: window.close()
                }
            }
        }
        DragHandler {
            enabled: !chrome.nativeChromeAvailable
            target: null
            property bool manualMove: false
            property point pressPosition
            property rect initialGeometry
            onActiveChanged: {
                if (!active) {
                    manualMove = false
                    return
                }
                pressPosition = chrome.pointerGlobalPosition()
                initialGeometry = chrome.pointerWindowGeometry()
                manualMove = !window.startSystemMove()
            }
            onCentroidChanged: {
                if (!manualMove)
                    return
                const position = chrome.pointerGlobalPosition()
                chrome.setWindowGeometry(Qt.rect(
                    initialGeometry.x + position.x - pressPosition.x,
                    initialGeometry.y + position.y - pressPosition.y,
                    initialGeometry.width, initialGeometry.height))
            }
        }
        TapHandler {
            enabled: !chrome.nativeChromeAvailable
            acceptedButtons: Qt.LeftButton
            onDoubleTapped: chrome.toggleMaximized()
        }
    }

    Rectangle {
        id: footer
        objectName: "workbench_footer"
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 1
        height: 32
        bottomLeftRadius: Math.max(0, window.frameRadius - 1)
        bottomRightRadius: bottomLeftRadius
        color: Theme.darkPalette ? Theme.surface : "#fbfdff"
        Rectangle { width: parent.width; height: 1; color: window.sectionDivider }
        Label {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 15
            anchors.verticalCenter: parent.verticalCenter
            color: window.workbenchSecondary
            font.pixelSize: 11
            text: workbench.notice.length ? workbench.notice
                                          : qsTr("PowerCommTools 工作台 · %1").arg(Qt.application.version)
            elide: Text.ElideRight
            ToolTip.visible: footerHover.hovered && truncated
            ToolTip.text: text
            HoverHandler { id: footerHover }
        }
    }

    ScrollView {
        id: scroll
        anchors { top: titleBar.bottom; bottom: footer.top; left: parent.left; right: parent.right }
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        anchors.topMargin: 18
        clip: true
        contentWidth: availableWidth
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

        ColumnLayout {
            width: scroll.availableWidth
            spacing: 0

            RowLayout {
                Layout.fillWidth: true
                Layout.preferredHeight: 43
                Layout.bottomMargin: 9
                spacing: 8
                Label {
                    text: qsTr("应用")
                    color: window.workbenchTitle
                    font.pixelSize: 24
                    font.weight: Font.Bold
                }
                Item { Layout.fillWidth: true }
                Label {
                    visible: window.columns === 2
                    text: qsTr("双击启动，已运行则切回原窗口")
                    color: window.workbenchSecondary
                    font.pixelSize: 12
                }
            }
            Label {
                Layout.preferredHeight: 18
                Layout.bottomMargin: 8
                verticalAlignment: Text.AlignVCenter
                text: qsTr("协议调试")
                color: window.workbenchSection
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
            GridLayout {
                Layout.fillWidth: true
                columns: window.columns
                columnSpacing: 10
                rowSpacing: 8
                uniformCellWidths: true
                Repeater {
                    model: window.protocolTools
                    ToolEntry { required property var modelData; tool: modelData; Layout.fillWidth: true }
                }
            }
            Label {
                Layout.topMargin: 17
                Layout.preferredHeight: 18
                Layout.bottomMargin: 7
                verticalAlignment: Text.AlignVCenter
                text: qsTr("辅助工具")
                color: window.workbenchSection
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
            GridLayout {
                Layout.fillWidth: true
                columns: window.columns
                columnSpacing: 10
                rowSpacing: 8
                uniformCellWidths: true
                Repeater {
                    model: window.utilityTools
                    ToolEntry { required property var modelData; tool: modelData; Layout.fillWidth: true }
                }
            }
            Label {
                Layout.topMargin: 10
                visible: window.columns === 1
                text: qsTr("双击启动，已运行则切回原窗口")
                color: window.workbenchSecondary
                font.pixelSize: 11
            }
            Item { Layout.preferredHeight: 16 }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "transparent"
        radius: window.frameRadius
        border.color: window.frameBorder
        visible: window.visibility !== Window.Maximized
        antialiasing: true
    }

    WindowResizeHandles {
        anchors.fill: parent
        targetWindow: window
        chrome: chrome
        enabled: !chrome.nativeChromeAvailable && window.visibility !== Window.Maximized
        z: 1000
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
