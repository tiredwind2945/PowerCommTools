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
    property bool discardUnsavedSnapshot: false
    property var modeOptions: []
    property string modeSelectorSubtitle: qsTr("选择本次要使用的工作模式")
    property string selectedModeId: ""
    property string activeModeId: ""
    property bool modeSelectorVisible: false
    property bool showModeInTitleBar: true
    property bool modeSelectionInitialized: false
    property bool documentationButtonVisible: false
    property string secondaryActionText: ""
    property list<QtObject> diagnosticLogControllers: []
    // 退出保护覆盖全部会话，不改变各工具的诊断包收录范围。
    property list<QtObject> snapshotLogControllers: diagnosticLogControllers
    property list<QtObject> archiveLogControllers: []
    property var themeModes: ["standard", "light", "dark"]
    property string fixedModeTitle: ""
    readonly property string activeModeTitle: fixedModeTitle || modeTitle(activeModeId)
    readonly property string titleBarText:
        !showModeInTitleBar ? applicationTitle
        : activeModeTitle.length > 0
        ? applicationTitle + " · " + activeModeTitle
        : modeOptions.length > 0
          ? applicationTitle + " · " + qsTr("选择工作模式")
          : applicationTitle

    signal modeActivated(string modeId)
    signal documentationRequested()
    signal secondaryActionRequested()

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

    // Screen sizes are logical pixels; screen.width/height keep an expanded virtual
    // desktop from being mistaken for the size of this monitor.
    readonly property int usableWidth: screen && screen.width > 0
        ? Math.min(screen.width, screen.desktopAvailableWidth || screen.width) : 1440
    readonly property int usableHeight: screen && screen.height > 0
        ? Math.min(screen.height, screen.desktopAvailableHeight || screen.height) : 900
    width: Math.min(1440, usableWidth)
    height: Math.min(900, usableHeight)
    minimumWidth: Math.min(1120, usableWidth)
    minimumHeight: Math.min(720, usableHeight)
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

    function registerArchiveLog(controller) {
        if (controller && archiveLogControllers.indexOf(controller) < 0)
            archiveLogControllers.push(controller)
    }

    function unregisterArchiveLog(controller) {
        const index = archiveLogControllers.indexOf(controller)
        if (index >= 0)
            archiveLogControllers.splice(index, 1)
    }

    function unsavedSnapshotLogs() {
        const pending = []
        for (const controllers of [snapshotLogControllers, archiveLogControllers]) {
            for (let index = 0; index < controllers.length; ++index) {
                const controller = controllers[index]
                if (controller && controller.snapshotUnsaved)
                    pending.push(controller)
            }
        }
        return pending
    }

    function windowSnapshotsCanClose() {
        return unsavedSnapshotLogs().length === 0
    }

    function workbenchCanClose() {
        return windowSnapshotsCanClose()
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
        if (!ThemeService.workbenchManaged && themeModes.length > 0
                && themeModes.indexOf(ThemeService.mode) < 0)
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
        // 清理可能晚于工作台的等待期限，期间用户可能已重新捕获快照。
        if (!discardUnsavedSnapshot && !windowSnapshotsCanClose()) {
            closeAfterCleanup = false
            close.accepted = false
            unsavedSnapshotDialog.open()
            return
        }
        const page = managedPage()
        if (!closeAfterCleanup && page && page.requestClose && !page.requestClose())
            close.accepted = false
        discardUnsavedSnapshot = false
    }

    AppDialog {
        id: unsavedSnapshotDialog
        anchors.centerIn: parent
        width: Math.min(420, window.width - 32)
        modal: true
        title: qsTr("有未保存的通信快照")
        onOpened: keepWindowOpen.forceActiveFocus()
        contentItem: Label {
            text: qsTr("退出会丢弃尚未保存的快照。可先返回并保存。")
            color: Theme.secondaryText
            wrapMode: Text.Wrap
        }
        footer: DialogButtonBox {
            alignment: Qt.AlignRight
            padding: 12
            AppButton {
                id: keepWindowOpen
                text: qsTr("返回保存")
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }
            AppButton {
                text: qsTr("放弃快照并退出")
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
            }
        }
        onAccepted: {
            for (const controller of window.unsavedSnapshotLogs())
                controller.discardSnapshot()
            window.discardUnsavedSnapshot = true
            window.close()
        }
    }

    WindowChrome {
        id: windowChrome
        window: window
        titleBarItem: titleBar
        maximizeButtonItem: maximizeButton
        darkFrame: Theme.darkPalette
        interactiveItems: [secondaryActionButton, documentationButton, settingsButton, minimizeButton, closeButton]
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
                        id: secondaryActionButton
                        objectName: "btn_window_secondary_action"
                        visible: window.secondaryActionText.length > 0 && !window.modeSelectorVisible
                        text: window.secondaryActionText
                        compact: true
                        subtle: true
                        implicitHeight: 32
                        onClicked: window.secondaryActionRequested()
                    }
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
                            width: Math.min(320, window.width - 16)
                            height: Math.min(settingsContent.implicitHeight + topPadding + bottomPadding,
                                             window.height - settingsButton.mapToItem(window.contentItem, 0, y).y - 8)
                            padding: 12
                            focus: true
                            // 拦截浮层外的点击以收起菜单，但不遮暗工作区。
                            modal: true
                            dim: false
                            closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

                            background: Rectangle {
                                radius: Theme.radius
                                color: Theme.surface
                                border.width: 1
                                border.color: Theme.border
                            }

                            contentItem: Flickable {
                                id: settingsScroll
                                objectName: "flick_window_settings"
                                clip: true
                                contentWidth: width
                                contentHeight: settingsContent.implicitHeight
                                boundsBehavior: Flickable.StopAtBounds
                                flickableDirection: Flickable.VerticalFlick
                                ScrollBar.vertical: ScrollBar { id: settingsBar }

                                Connections {
                                    target: window
                                    function onActiveFocusItemChanged() {
                                        const item = window.activeFocusItem
                                        let ancestor = item
                                        while (ancestor && ancestor !== settingsContent)
                                            ancestor = ancestor.parent
                                        if (!settingsMenu.visible || !ancestor)
                                            return
                                        const top = item.mapToItem(settingsContent, 0, 0).y
                                        const bottom = top + item.height
                                        if (top < settingsScroll.contentY)
                                            settingsScroll.contentY = Math.max(0, top)
                                        else if (bottom > settingsScroll.contentY + settingsScroll.height)
                                            settingsScroll.contentY = Math.min(
                                                settingsScroll.contentHeight - settingsScroll.height,
                                                bottom - settingsScroll.height)
                                    }
                                }

                                ColumnLayout {
                                    id: settingsContent
                                    width: settingsScroll.width
                                           - (settingsScroll.contentHeight > settingsScroll.height
                                              ? settingsBar.width + 4 : 0)
                                    spacing: 8

                                    Label {
                                        Layout.leftMargin: 2
                                        Layout.rightMargin: 2
                                        visible: !ThemeService.workbenchManaged
                                        text: qsTr("主题模式")
                                        font.pixelSize: Theme.fontSmall
                                        color: Theme.secondaryText
                                    }

                                    ThemeModeList {
                                        visible: !ThemeService.workbenchManaged
                                        Layout.fillWidth: true
                                        availableModes: window.themeModes
                                        // 选中即应用：和菜单一样，选完立刻收起设置弹窗。
                                        onModeSelected: settingsMenu.close()
                                    }

                                    Rectangle {
                                        visible: !ThemeService.workbenchManaged
                                        Layout.fillWidth: true
                                        Layout.topMargin: 2
                                        implicitHeight: 1
                                        color: Theme.divider
                                    }

                                    Label {
                                        Layout.leftMargin: 2
                                        Layout.rightMargin: 2
                                        visible: !LanguageService.workbenchManaged
                                        text: qsTr("界面语言")
                                        font.pixelSize: Theme.fontSmall
                                        color: Theme.secondaryText
                                    }

                                    AppComboBox {
                                        id: windowLanguageBox
                                        objectName: "cmb_window_language"
                                        Layout.fillWidth: true
                                        visible: !LanguageService.workbenchManaged
                                        readonly property var languageCodes: ["system", "zh-CN", "en", "ja", "ko", "fr"]
                                        translationContext: "ProtocolApplicationWindow"
                                        model: [QT_TR_NOOP("跟随系统"), "简体中文", "English", "日本語", "한국어", "Français"]
                                        currentIndex: languageCodes.indexOf(LanguageService.language)
                                        Accessible.name: qsTr("界面语言")
                                        onActivated: index => {
                                            if (!LanguageService.setLanguage(languageCodes[index])) {
                                                // 加载失败时保留弹窗和原语言，让用户看到原因。
                                                currentIndex = Qt.binding(
                                                    () => languageCodes.indexOf(LanguageService.language))
                                                windowLanguageError.failed = true
                                            } else {
                                                windowLanguageError.failed = false
                                                settingsMenu.close()
                                            }
                                        }
                                    }

                                    Label {
                                        id: windowLanguageError
                                        property bool failed: false
                                        Layout.fillWidth: true
                                        visible: !LanguageService.workbenchManaged && failed
                                        text: qsTr("无法加载语言资源，当前语言保持不变。")
                                        wrapMode: Text.WordWrap
                                        color: Theme.danger
                                        font.pixelSize: Theme.fontSmall
                                    }

                                    Rectangle {
                                        visible: !LanguageService.workbenchManaged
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

                                    ColumnLayout {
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
                        onClicked: windowChrome.toggleMaximized()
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
                    property bool manualMove: false
                    property point pressPosition
                    property point initialPosition
                    property size initialSize
                    function updateManualMove() {
                        if (!manualMove)
                            return
                        const position = windowChrome.pointerGlobalPosition()
                        windowChrome.setWindowGeometry(Qt.rect(
                            initialPosition.x + position.x - pressPosition.x,
                            initialPosition.y + position.y - pressPosition.y,
                            initialSize.width, initialSize.height))
                    }
                    onActiveChanged: {
                        if (!active)
                            updateManualMove()
                        manualMove = false
                        if (active) {
                            pressPosition = windowChrome.pointerGlobalPosition()
                            const geometry = windowChrome.pointerWindowGeometry()
                            initialPosition = Qt.point(geometry.x, geometry.y)
                            initialSize = Qt.size(geometry.width, geometry.height)
                            manualMove = !window.startSystemMove()
                        }
                    }
                    onCentroidChanged: updateManualMove()
                }
                TapHandler {
                    enabled: !windowChrome.nativeChromeAvailable
                    acceptedButtons: Qt.LeftButton
                    onDoubleTapped: windowChrome.toggleMaximized()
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
        chrome: windowChrome
        enabled: !windowChrome.nativeChromeAvailable
                 && window.visibility !== Window.Maximized
        z: 1000
    }

    // 关于信息单独成小弹窗：设置弹窗只保留常用入口，版本与路径按需查看。
    AppDialog {
        id: aboutDialog
        objectName: "dlg_window_about"
        readonly property string contactAddress: "wangjun7665@gmail.com"
        readonly property string iconName: window.applicationTitle === "PowerComm104" ? "powercomm104"
                                           : window.applicationTitle === "PowerComm61850" ? "powercomm61850"
                                           : window.applicationTitle === "PowerCommModbus" ? "powercommmodbus"
                                           : window.applicationTitle === "PowerComm103" ? "powercomm103"
                                           : "app"
        property string feedbackText: ""
        property bool feedbackIsError: false
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(480, parent ? parent.width - 32 : 480)
        title: qsTr("关于")
        modal: true
        standardButtons: Dialog.Close
        onOpened: {
            feedbackText = ""
            feedbackTimer.stop()
        }

        function showFeedback(message, isError) {
            feedbackText = message
            feedbackIsError = isError
            if (isError)
                feedbackTimer.stop()
            else
                feedbackTimer.restart()
        }

        function openLogDirectory() {
            if (ApplicationLogService.openLogDirectory())
                feedbackText = ""
            else
                showFeedback(ApplicationLogService.errorString, true)
        }

        Timer {
            id: feedbackTimer
            interval: 2500
            onTriggered: aboutDialog.feedbackText = ""
        }
        TextEdit {
            id: contactClipboard
            visible: false
            readOnly: true
            text: aboutDialog.contactAddress
        }
        contentItem: ColumnLayout {
            spacing: 14

            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Image {
                    Layout.preferredWidth: 48
                    Layout.preferredHeight: 48
                    source: "qrc:/qt/qml/PowerComm/AppSupport/icons/" + aboutDialog.iconName + ".png"
                    fillMode: Image.PreserveAspectFit
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 3
                    Label {
                        objectName: "lbl_window_appname"
                        Layout.fillWidth: true
                        text: window.applicationTitle
                        color: Theme.primaryText
                        font.pixelSize: Theme.fontSection
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }
                    Label {
                        objectName: "lbl_window_appversion"
                        Layout.fillWidth: true
                        text: qsTr("版本 %1").arg(Qt.application.version)
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                        elide: Text.ElideRight
                    }
                }
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 3
                columnSpacing: 12
                rowSpacing: 8

                Label {
                    Layout.preferredWidth: 64
                    text: qsTr("联系方式")
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                }
                Label {
                    id: contactLabel
                    objectName: "lbl_window_contact"
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: aboutDialog.contactAddress
                    color: contactHover.hovered || activeFocus ? Theme.accent : Theme.accentDark
                    font.pixelSize: Theme.fontSmall
                    font.underline: true
                    elide: Text.ElideMiddle
                    activeFocusOnTab: true
                    Accessible.role: Accessible.Link
                    Accessible.name: text
                    Accessible.onPressAction: openEmail()
                    Keys.onReturnPressed: openEmail()
                    Keys.onEnterPressed: openEmail()
                    Keys.onSpacePressed: openEmail()
                    ToolTip.visible: contactHover.hovered
                    ToolTip.delay: 400
                    ToolTip.text: aboutDialog.contactAddress
                    HoverHandler { id: contactHover }
                    function openEmail() {
                        if (!Qt.openUrlExternally("mailto:" + aboutDialog.contactAddress))
                            aboutDialog.showFeedback(qsTr("无法打开邮件应用。"), true)
                        else
                            aboutDialog.feedbackText = ""
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            contactLabel.forceActiveFocus()
                            contactLabel.openEmail()
                        }
                    }
                }
                AppToolButton {
                    text: qsTr("复制")
                    Accessible.name: qsTr("复制联系方式")
                    onClicked: {
                        contactClipboard.selectAll()
                        contactClipboard.copy()
                        contactClipboard.deselect()
                        aboutDialog.showFeedback(qsTr("邮箱已复制"), false)
                    }
                }
                Label {
                    Layout.preferredWidth: 64
                    text: qsTr("日志目录")
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                }
                Label {
                    id: logPathLabel
                    objectName: "lbl_window_logpath"
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: ApplicationLogService.logDirectory
                    color: logPathHover.hovered || activeFocus ? Theme.accent : Theme.accentDark
                    font.pixelSize: Theme.fontSmall
                    font.underline: true
                    elide: Text.ElideMiddle
                    activeFocusOnTab: true
                    Accessible.role: Accessible.Link
                    Accessible.name: text
                    Accessible.onPressAction: aboutDialog.openLogDirectory()
                    Keys.onReturnPressed: aboutDialog.openLogDirectory()
                    Keys.onEnterPressed: aboutDialog.openLogDirectory()
                    Keys.onSpacePressed: aboutDialog.openLogDirectory()
                    ToolTip.visible: logPathHover.hovered
                    ToolTip.delay: 400
                    ToolTip.text: ApplicationLogService.logDirectory
                    HoverHandler { id: logPathHover }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            logPathLabel.forceActiveFocus()
                            aboutDialog.openLogDirectory()
                        }
                    }
                }
                AppToolButton {
                    text: qsTr("打开")
                    Accessible.name: qsTr("打开日志目录")
                    onClicked: aboutDialog.openLogDirectory()
                }
            }
            Label {
                Layout.fillWidth: true
                visible: aboutDialog.feedbackText.length > 0
                text: aboutDialog.feedbackText
                color: aboutDialog.feedbackIsError ? Theme.danger : Theme.secondaryText
                font.pixelSize: Theme.fontSmall
                wrapMode: Text.WordWrap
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
