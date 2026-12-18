import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services

// 标题栏主题按钮：调色板图标 + 下拉主题模式列表。
// 色板由 Theme 单例按 mode 切换；ThemeService 负责 mode 的持久化。
AppButton {
    id: themeButton
    readonly property bool menuOpen: themeMenu.visible
    property var availableModes: ["standard", "light", "dark"]
    objectName: "btn_window_theme"
    iconName: "palette"
    modernIcons: true
    windowControlStyle: true
    // 调色板图标画板为 30×20，按原始尺寸渲染才能与 PointMatchGuide 的按钮一致。
    windowControlIconSize: 30
    text: ""
    implicitWidth: 40
    implicitHeight: 32
    subtle: true
    leftPadding: 0
    rightPadding: 0
    Accessible.name: qsTranslate("ThemeMenuButton", "切换主题")
    onClicked: themeMenu.visible ? themeMenu.close() : themeMenu.open()

    function dismissMenu() {
        if (themeMenu.visible)
            themeMenu.close()
    }

    Connections {
        target: themeButton.Window.window
        enabled: themeMenu.visible
        function onActiveChanged() {
            if (!target.active)
                themeButton.dismissMenu()
        }
    }

    Popup {
        id: themeMenu
        objectName: "mnu_window_theme"
        x: themeButton.width - width
        y: themeButton.height + 6
        width: 200
        padding: 8
        // Give the overlay the outside press without dimming the workbench.
        popupType: Popup.Item
        modal: true
        dim: false
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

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
                text: qsTranslate("ThemeMenuButton", "主题模式")
                font.pixelSize: Theme.fontSmall
                color: Theme.secondaryText
            }

            ThemeModeList {
                Layout.fillWidth: true
                availableModes: themeButton.availableModes
                onModeSelected: themeMenu.close()
            }
        }
    }
}
