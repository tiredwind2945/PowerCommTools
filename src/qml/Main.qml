import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools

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
        interactiveItems: [btn_notification, btn_minimize, btn_close]
    }

    property int currentPage: 0
    readonly property var navigationItems: [
        {
            label: qsTr("首页"),
            icon: "home"
        },
        {
            label: qsTr("网络工具"),
            icon: "network"
        },
        {
            label: "IEC104",
            icon: "client"
        },
        {
            label: "IEC61850",
            icon: "cube"
        },
        {
            label: "IEC103",
            icon: "table"
        },
        {
            label: qsTr("文件解析"),
            icon: "folder"
        },
        {
            label: qsTr("报文监视"),
            icon: "pulse"
        },
        {
            label: qsTr("设置"),
            icon: "settings"
        }
    ]

    Rectangle {
        anchors.fill: parent
        color: windowChrome.nativeChromeAvailable ? Qt.rgba(243 / 255, 248 / 255, 1, 0.95) : Theme.windowBackground
        border.color: "#c9dcf3"

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            Rectangle {
                id: titleBar
                Layout.fillWidth: true
                Layout.preferredHeight: 46
                color: windowChrome.nativeChromeAvailable ? Qt.rgba(1, 1, 1, 0.84) : Theme.surface
                border.color: Theme.divider

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 14
                    spacing: 9

                    Image {
                        Layout.preferredWidth: 25
                        Layout.preferredHeight: 25
                        source: "qrc:/qt/qml/PowerCommTools/images/brandmark.png"
                        fillMode: Image.PreserveAspectFit
                    }
                    Label {
                        text: "PowerCommTools"
                        color: "#0845a2"
                        font.pixelSize: 15
                        font.weight: Font.Bold
                    }
                    Item {
                        Layout.fillWidth: true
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
                        id: btn_maximize
                        iconName: window.visibility === Window.Maximized ? "restore" : "maximize"
                        text: ""
                        implicitWidth: 40
                        implicitHeight: 32
                        subtle: true
                        forcedHover: windowChrome.maximizeButtonHovered
                        leftPadding: 0
                        rightPadding: 0
                        onClicked: window.visibility === Window.Maximized ? window.showNormal() : window.showMaximized()
                    }
                    AppButton {
                        id: btn_close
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
                    onDoubleTapped: window.visibility === Window.Maximized ? window.showNormal() : window.showMaximized()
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
                    onNavigate: index => window.currentPage = index
                }

                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: window.currentPage

                    HomePage {
                        onOpenPage: index => window.currentPage = index
                    }
                    PlaceholderPage {
                        title: qsTr("网络工具")
                        subtitle: qsTr("网络连通、端口扫描与抓包工具入口")
                        iconName: "network"
                    }
                    Iec104Page {}
                    Iec61850Page {}
                    PlaceholderPage {
                        title: "IEC103"
                        subtitle: qsTr("IEC 60870-5-103 规约工具工作区")
                        iconName: "table"
                    }
                    FileAnalysisPage {}
                    FileAnalysisPage {}
                    PlaceholderPage {
                        title: qsTr("设置")
                        subtitle: qsTr("主题、日志、工作区与通用参数配置")
                        iconName: "settings"
                    }
                }
            }
        }
    }

    WindowResizeHandles {
        anchors.fill: parent
        targetWindow: window
        enabled: !windowChrome.nativeChromeAvailable && window.visibility !== Window.Maximized
        z: 1000
    }
}
