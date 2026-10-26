import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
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
    property list<QtObject> diagnosticLogControllers: []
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

    // 设置弹窗内的日志诊断结果提示；不改写工作区状态。
    property string logOperationState: ""
    property string logOperationDetail: ""
    readonly property string logOperationText:
        logOperationState === "opened" ? qsTr("日志目录已打开。")
        : logOperationState === "exporting" ? qsTr("正在导出诊断包…")
        : logOperationState === "exported"
          ? qsTr("诊断包已导出：%1").arg(logOperationDetail)
        : logOperationState === "failed" ? qsTr("操作失败：%1").arg(logOperationDetail)
        : ""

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

    function setLogOperationResult(state, detail) {
        logOperationState = state
        logOperationDetail = detail || ""
    }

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
        interactiveItems: [documentationButton, settingsButton, minimizeButton, closeButton]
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
                    // 独立程序不加载完整工具集的设置页：外观、语言、日志诊断与版本信息
                    // 统一收在标题栏设置弹窗中。
                    AppButton {
                        id: settingsButton
                        objectName: "btn_window_settings"
                        iconName: "settings"
                        modernIcons: true
                        windowControlStyle: true
                        windowControlIconSize: 22
                        text: ""
                        implicitWidth: 40
                        implicitHeight: 32
                        subtle: true
                        leftPadding: 0
                        rightPadding: 0
                        Accessible.name: qsTr("设置")
                        ToolTip.visible: hovered
                        ToolTip.delay: 400
                        ToolTip.text: qsTr("设置")
                        onClicked: settingsMenu.visible ? settingsMenu.close()
                                                        : settingsMenu.open()

                        Popup {
                            id: settingsMenu
                            objectName: "mnu_window_settings"
                            x: settingsButton.width - width
                            y: settingsButton.height + 6
                            width: 320
                            padding: 12
                            closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

                            background: Rectangle {
                                radius: Theme.radius
                                color: Theme.surface
                                border.width: 1
                                border.color: Theme.border
                            }

                            contentItem: ColumnLayout {
                                spacing: 8

                                Label {
                                    Layout.leftMargin: 2
                                    Layout.rightMargin: 2
                                    text: qsTr("主题模式")
                                    font.pixelSize: Theme.fontSmall
                                    color: Theme.secondaryText
                                }

                                ThemeModeList {
                                    Layout.fillWidth: true
                                    availableModes: window.themeModes
                                    // 选中即应用：和菜单一样，选完立刻收起设置弹窗。
                                    onModeSelected: settingsMenu.close()
                                }

                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.topMargin: 2
                                    implicitHeight: 1
                                    color: Theme.divider
                                }

                                Label {
                                    Layout.leftMargin: 2
                                    Layout.rightMargin: 2
                                    text: qsTr("界面语言")
                                    font.pixelSize: Theme.fontSmall
                                    color: Theme.secondaryText
                                }

                                AppComboBox {
                                    id: windowLanguageBox
                                    objectName: "cmb_window_language"
                                    Layout.fillWidth: true
                                    readonly property var languageCodes: ["system", "zh-CN", "en"]
                                    translationContext: "ProtocolApplicationWindow"
                                    model: [QT_TR_NOOP("跟随系统"), "简体中文", "English"]
                                    currentIndex: languageCodes.indexOf(LanguageService.language)
                                    Accessible.name: qsTr("界面语言")
                                    onActivated: index => {
                                        if (!LanguageService.setLanguage(languageCodes[index])) {
                                            // 加载失败时保留弹窗和原语言，让用户看到原因。
                                            currentIndex = Qt.binding(
                                                () => languageCodes.indexOf(LanguageService.language))
                                            windowLanguageError.visible = true
                                        } else {
                                            windowLanguageError.visible = false
                                            settingsMenu.close()
                                        }
                                    }
                                }

                                Label {
                                    id: windowLanguageError
                                    Layout.fillWidth: true
                                    visible: false
                                    text: qsTr("无法加载语言资源，当前语言保持不变。")
                                    wrapMode: Text.WordWrap
                                    color: Theme.danger
                                    font.pixelSize: Theme.fontSmall
                                }

                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.topMargin: 2
                                    implicitHeight: 1
                                    color: Theme.divider
                                }

                                Label {
                                    Layout.leftMargin: 2
                                    Layout.rightMargin: 2
                                    text: qsTr("日志与诊断")
                                    font.pixelSize: Theme.fontSmall
                                    color: Theme.secondaryText
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8

                                    AppButton {
                                        objectName: "btn_window_openlogs"
                                        Layout.fillWidth: true
                                        text: qsTr("打开日志目录")
                                        iconName: "folder"
                                        onClicked: {
                                            const opened = ApplicationLogService.openLogDirectory()
                                            window.setLogOperationResult(
                                                opened ? "opened" : "failed",
                                                ApplicationLogService.errorString)
                                        }
                                    }
                                    AppButton {
                                        objectName: "btn_window_exportdiagnostics"
                                        Layout.fillWidth: true
                                        text: qsTr("导出诊断包…")
                                        iconName: "upload"
                                        enabled: !ApplicationLogService.busy
                                        onClicked: diagnosticBundleDialog.open()
                                    }
                                }

                                Label {
                                    objectName: "lbl_window_logstatus"
                                    Layout.fillWidth: true
                                    visible: window.logOperationState.length > 0
                                    text: window.logOperationText
                                    wrapMode: Text.WordWrap
                                    color: window.logOperationState === "failed"
                                           ? Theme.danger : Theme.secondaryText
                                    font.pixelSize: Theme.fontSmall
                                }

                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.topMargin: 2
                                    implicitHeight: 1
                                    color: Theme.divider
                                }

                                AppButton {
                                    objectName: "btn_window_about"
                                    Layout.fillWidth: true
                                    text: qsTr("关于…")
                                    iconName: "report"
                                    subtle: true
                                    onClicked: {
                                        settingsMenu.close()
                                        aboutDialog.open()
                                    }
                                }
                            }
                        }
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

    // 关于信息单独成小弹窗：设置弹窗只保留常用入口，版本与路径按需查看。
    AppDialog {
        id: aboutDialog
        objectName: "dlg_window_about"
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(420, parent ? parent.width - 32 : 420)
        title: qsTr("关于")
        modal: true
        standardButtons: Dialog.Close
        contentItem: ColumnLayout {
            spacing: 10

            Label {
                Layout.fillWidth: true
                text: Qt.application.name
                color: Theme.primaryText
                font.pixelSize: Theme.fontSection
                font.weight: Font.DemiBold
            }
            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 12
                rowSpacing: 6

                Label {
                    text: qsTr("版本")
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                }
                Label {
                    objectName: "lbl_window_appversion"
                    Layout.fillWidth: true
                    text: Qt.application.name + " " + Qt.application.version
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontSmall
                    elide: Text.ElideMiddle
                }
                Label {
                    text: "Qt"
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                }
                Label {
                    objectName: "lbl_window_qtversion"
                    Layout.fillWidth: true
                    text: ApplicationLogService.qtVersion
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontSmall
                }
                Label {
                    text: qsTr("日志目录")
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                }
                Label {
                    objectName: "lbl_window_logpath"
                    Layout.fillWidth: true
                    text: ApplicationLogService.logDirectory
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontSmall
                    elide: Text.ElideMiddle
                    ToolTip.visible: logPathHover.hovered
                    ToolTip.delay: 400
                    ToolTip.text: ApplicationLogService.logDirectory
                    HoverHandler { id: logPathHover }
                }
            }
        }
    }

    FileDialog {
        id: diagnosticBundleDialog
        objectName: "dlg_window_diagnosticbundle"
        title: qsTr("导出诊断包")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "zip"
        nameFilters: [qsTr("ZIP 压缩包 (*.zip)")]
        onAccepted: {
            if (ApplicationLogService.exportDiagnosticBundle(selectedFile, window.diagnosticLogControllers))
                window.setLogOperationResult("exporting", "")
            else
                window.setLogOperationResult("failed", ApplicationLogService.errorString)
        }
    }

    Connections {
        target: ApplicationLogService
        function onDiagnosticBundleFinished(ok, message) {
            window.setLogOperationResult(ok ? "exported" : "failed", message)
        }
    }
}
