import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.AppSupport
import PowerComm.Services

ApplicationWindow {
    id: window

    default property alias pageData: pageHost.data
    property string applicationTitle: "PowerComm"
    property bool closeAfterCleanup: false
    property var modeOptions: []
    property string modeSelectorSubtitle: qsTr("选择本次要使用的工作模式")
    property string selectedModeId: ""
    property string activeModeId: ""
    property bool modeSelectorVisible: false
    property bool modeSelectionInitialized: false
    property bool documentationButtonVisible: false
    property var themeModes: ["standard", "light", "dark"]
    readonly property string activeModeTitle: modeTitle(activeModeId)
    readonly property string titleBarText:
        activeModeTitle.length > 0
        ? applicationTitle + " · " + activeModeTitle
        : modeOptions.length > 0
          ? applicationTitle + " · " + qsTr("选择工作模式")
          : applicationTitle

    signal modeActivated(string modeId)
    signal documentationRequested()

    width: 1440
    height: 900
    minimumWidth: 1120
    minimumHeight: 720
    visible: true
    title: titleBarText
    color: windowChrome.nativeChromeAvailable ? "transparent" : Theme.windowBackground
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowSystemMenuHint
           | Qt.WindowMinimizeButtonHint | Qt.WindowMaximizeButtonHint
           | Qt.WindowCloseButtonHint

    function managedPage() {
        return pageHost.children.length > 0 ? pageHost.children[0] : null
    }

    function completeClose() {
        closeAfterCleanup = true
        close()
    }

    function hasMode(modeId) {
        for (let index = 0; index < modeOptions.length; ++index) {
            if (modeOptions[index].modeId === modeId)
                return true
        }
        return false
    }

    function modeTitle(modeId) {
        for (let index = 0; index < modeOptions.length; ++index) {
            if (modeOptions[index].modeId === modeId)
                return modeOptions[index].title || ""
        }
        return ""
    }

    function initializeModeSelection() {
        if (modeSelectionInitialized || modeOptions.length === 0)
            return
        let initialMode = selectedModeId
        if (!hasMode(initialMode))
            initialMode = modeOptions[0].modeId
        selectedModeId = initialMode
        modeSelectorVisible = true
        modeSelectionInitialized = true
    }

    function ensureAllowedTheme() {
        if (themeModes.length > 0 && themeModes.indexOf(ThemeService.mode) < 0)
            ThemeService.setMode(themeModes[0])
    }

    function activateMode(modeId) {
        if (!hasMode(modeId))
            return
        selectedModeId = modeId
        activeModeId = modeId
        modeSelectorVisible = false
        modeActivated(modeId)
    }

    // 主题模式由窗口外壳统一同步：启动读取持久化值，之后跟随 ThemeService 变化，
    // 避免任何通过服务切换模式的路径与 Theme 单例出现状态漂移。
    Component.onCompleted: {
        ensureAllowedTheme()
        Theme.mode = ThemeService.mode
        Qt.callLater(initializeModeSelection)
    }
    Connections {
        target: ThemeService
        function onModeChanged() { Theme.mode = ThemeService.mode }
    }
    onModeOptionsChanged: Qt.callLater(initializeModeSelection)
    onThemeModesChanged: ensureAllowedTheme()
    onClosing: close => {
        const page = managedPage()
        if (!closeAfterCleanup && page && page.requestClose && !page.requestClose())
            close.accepted = false
    }

    WindowChrome {
        id: windowChrome
        window: window
        titleBarItem: titleBar
        maximizeButtonItem: maximizeButton
        darkFrame: Theme.darkPalette
        interactiveItems: [documentationButton, themeButton, minimizeButton, closeButton]
    }

    Rectangle {
        anchors.fill: parent
        color: windowChrome.nativeChromeAvailable
               ? Qt.rgba(Theme.windowBackground.r, Theme.windowBackground.g,
                         Theme.windowBackground.b, 0.95)
               : Theme.windowBackground
        border.color: Theme.windowBorder

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            Rectangle {
                id: titleBar
                Layout.fillWidth: true
                Layout.preferredHeight: 46
                color: windowChrome.nativeChromeAvailable
                       ? Qt.rgba(Theme.surface.r, Theme.surface.g,
                                 Theme.surface.b, 0.84) : Theme.surface
                border.color: Theme.divider

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 14
                    anchors.rightMargin: 14
                    spacing: 9

                    Label {
                        objectName: "lbl_application_title"
                        text: window.titleBarText
                        color: Theme.titleText
                        font.pixelSize: 15
                        font.weight: Font.Bold
                    }
                    Item { Layout.fillWidth: true }
                    AppButton {
                        id: documentationButton
                        objectName: "btn_window_documentation"
                        visible: window.documentationButtonVisible
                        iconName: "document"
                        modernIcons: true
                        windowControlStyle: true
                        windowControlIconSize: 22
                        text: ""
                        implicitWidth: 40
                        implicitHeight: 32
                        subtle: true
                        leftPadding: 0
                        rightPadding: 0
                        Accessible.name: qsTr("查看文档")
                        ToolTip.visible: hovered
                        ToolTip.delay: 400
                        ToolTip.text: qsTr("查看文档")
                        onClicked: window.documentationRequested()
                    }
                    ThemeMenuButton {
                        id: themeButton
                        availableModes: window.themeModes
                    }
                    AppButton {
                        id: minimizeButton
                        objectName: "btn_window_minimize"
                        iconName: "minimize"
                        modernIcons: true
                        windowControlStyle: true
                        text: ""
                        implicitWidth: 40
                        implicitHeight: 32
                        subtle: true
                        leftPadding: 0
                        rightPadding: 0
                        onClicked: window.showMinimized()
                    }
                    AppButton {
                        id: maximizeButton
                        objectName: "btn_window_maximize"
                        iconName: window.visibility === Window.Maximized ? "restore" : "maximize"
                        modernIcons: true
                        windowControlStyle: true
                        text: ""
                        implicitWidth: 40
                        implicitHeight: 32
                        subtle: true
                        forcedHover: windowChrome.maximizeButtonHovered
                        leftPadding: 0
                        rightPadding: 0
                        onClicked: window.visibility === Window.Maximized
                                   ? window.showNormal() : window.showMaximized()
                    }
                    AppButton {
                        id: closeButton
                        objectName: "btn_window_close"
                        iconName: "close"
                        modernIcons: true
                        windowControlStyle: true
                        dangerAction: true
                        text: ""
                        implicitWidth: 40
                        implicitHeight: 32
                        subtle: true
                        leftPadding: 0
                        rightPadding: 0
                        onClicked: window.close()
                    }
                }

                DragHandler {
                    enabled: !windowChrome.nativeChromeAvailable
                    target: null
                    onActiveChanged: if (active)
                        window.startSystemMove()
                }
                TapHandler {
                    enabled: !windowChrome.nativeChromeAvailable
                    acceptedButtons: Qt.LeftButton
                    onDoubleTapped: window.visibility === Window.Maximized
                                     ? window.showNormal() : window.showMaximized()
                }
            }

            Item {
                id: pageHost
                Layout.fillWidth: true
                Layout.fillHeight: true
                enabled: !window.modeSelectorVisible
            }
        }
    }

    StartupModeSelector {
        id: modeSelector
        anchors.fill: parent
        anchors.topMargin: 46
        z: 500
        visible: window.modeSelectorVisible
        options: window.modeOptions
        subtitle: window.modeSelectorSubtitle
        selectedModeId: window.selectedModeId
        onSelectionRequested: modeId => window.selectedModeId = modeId
        onEnterRequested: modeId => window.activateMode(modeId)
    }

    WindowResizeHandles {
        anchors.fill: parent
        targetWindow: window
        enabled: !windowChrome.nativeChromeAvailable
                 && window.visibility !== Window.Maximized
        z: 1000
    }
}
