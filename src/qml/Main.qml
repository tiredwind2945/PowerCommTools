import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools
import PowerComm.Controls
import PowerComm.AppSupport
import PowerComm.Services

ApplicationWindow {
    id: window
    width: 1440
    height: 900
    minimumWidth: 1120
    minimumHeight: 720
    visible: true
    title: qsTr("PowerCommTools")
    color: windowChrome.nativeChromeAvailable ? "transparent" : Theme.windowBackground
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowSystemMenuHint
           | Qt.WindowMinimizeButtonHint | Qt.WindowMaximizeButtonHint
           | Qt.WindowCloseButtonHint

    WindowChrome {
        id: windowChrome
        window: window
        titleBarItem: titleBar
        maximizeButtonItem: btn_maximize
        darkFrame: Theme.darkPalette
        interactiveItems: [btn_documentation, btn_theme, btn_notification, btn_minimize, btn_close]
        onNonClientPressed: btn_theme.dismissMenu()
    }

    property int currentPage: 0
    readonly property var navigationItems: appPages.navigationItems
    property bool closeAfterCleanup: false

    // 主题模式由窗口外壳统一同步：启动读取持久化值，之后跟随 ThemeService 变化，
    // 避免任何通过服务切换模式的路径与 Theme 单例出现状态漂移。
    Component.onCompleted: Theme.mode = ThemeService.mode

    Connections {
        target: ThemeService
        function onModeChanged() { Theme.mode = ThemeService.mode }
    }

    onClosing: close => {
        if (!closeAfterCleanup && !appPages.requestClose())
            close.accepted = false
    }

    Connections {
        target: appPages
        function onCloseReady() {
            if (appPages.requestClose()) {
                window.closeAfterCleanup = true
                window.close()
            }
        }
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

                    Image {
                        Layout.preferredWidth: 25
                        Layout.preferredHeight: 25
                        source: "qrc:/qt/qml/PowerComm/AppSupport/icons/app.png"
                        fillMode: Image.PreserveAspectFit
                    }
                    Label {
                        text: "PowerCommTools"
                        color: Theme.titleText
                        font.pixelSize: 15
                        font.weight: Font.Bold
                    }
                    Item {
                        Layout.fillWidth: true
                    }
                    AppButton {
                        id: btn_documentation
                        objectName: "btn_window_documentation"
                        visible: window.currentPage === appPages.indexOfPage("iec104")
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
                        Accessible.name: qsTr("查看 IEC104 文档")
                        ToolTip.visible: hovered
                        ToolTip.delay: 400
                        ToolTip.text: qsTr("查看 IEC104 文档")
                        onClicked: appPages.openCurrentDocumentation()
                    }
                    ThemeMenuButton {
                        id: btn_theme
                    }
                    AppButton {
                        id: btn_notification
                        iconName: "bell"
                        text: ""
                        implicitWidth: 40
                        implicitHeight: 32
                        subtle: true
                        leftPadding: 0
                        rightPadding: 0
                    }
                    Rectangle {
                        Layout.preferredWidth: 1
                        Layout.preferredHeight: 18
                        color: Theme.divider
                    }
                    AppButton {
                        id: btn_minimize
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
                        id: btn_maximize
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
                        id: btn_close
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

            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                NavigationRail {
                    Layout.fillHeight: true
                    Layout.preferredWidth: window.width < 1240 ? 158 : 178
                    navigationModel: window.navigationItems
                    currentIndex: window.currentPage
                    currentSubPage: appPages.currentSubPage
                    subPageSelections: appPages.subPageSelections
                    onNavigate: index => window.currentPage = index
                    onNavigateSubPage: (index, childKey) => {
                        const parent = window.navigationItems[index]
                        if (parent)
                            appPages.openSubPage(parent.key, childKey)
                    }
                }

                AppPages {
                    id: appPages
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: window.currentPage
                    onNavigate: index => window.currentPage = index
                }
            }
        }
    }

    WindowResizeHandles {
        anchors.fill: parent
        targetWindow: window
        chrome: windowChrome
        enabled: !windowChrome.nativeChromeAvailable && window.visibility !== Window.Maximized
        z: 1000
    }
}
