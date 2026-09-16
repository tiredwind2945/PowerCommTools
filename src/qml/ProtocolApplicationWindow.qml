import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.AppSupport

ApplicationWindow {
    id: window

    default property alias pageData: pageHost.data
    property string applicationTitle: "PowerComm"
    property bool closeAfterCleanup: false

    width: 1440
    height: 900
    minimumWidth: 1120
    minimumHeight: 720
    visible: true
    title: applicationTitle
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
        interactiveItems: [minimizeButton, closeButton]
    }

    Rectangle {
        anchors.fill: parent
        color: windowChrome.nativeChromeAvailable
               ? Qt.rgba(243 / 255, 248 / 255, 1, 0.95)
               : Theme.windowBackground
        border.color: "#c9dcf3"

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            Rectangle {
                id: titleBar
                Layout.fillWidth: true
                Layout.preferredHeight: 46
                color: windowChrome.nativeChromeAvailable
                       ? Qt.rgba(1, 1, 1, 0.84) : Theme.surface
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
                        text: window.applicationTitle
                        color: "#0845a2"
                        font.pixelSize: 15
                        font.weight: Font.Bold
                    }
                    Item { Layout.fillWidth: true }
                    AppButton {
                        id: minimizeButton
                        iconName: "minimize"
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
                        iconName: window.visibility === Window.Maximized ? "restore" : "maximize"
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
                        iconName: "close"
                        text: ""
                        implicitWidth: 40
                        implicitHeight: 32
                        subtle: true
                        accentColor: Theme.danger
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
            }
        }
    }

    WindowResizeHandles {
        anchors.fill: parent
        targetWindow: window
        enabled: !windowChrome.nativeChromeAvailable
                 && window.visibility !== Window.Maximized
        z: 1000
    }
}
