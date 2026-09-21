import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services

// 标题栏主题按钮：调色板图标 + 下拉主题模式列表。
// 色板由 Theme 单例按 mode 切换；ThemeService 负责 mode 的持久化。
AppButton {
    id: themeButton
    property var availableModes: ["standard", "light", "dark"]
    readonly property var modeItems: [
        {
            "modeId": "standard",
            "name": QT_TR_NOOP("标准模式"),
            "icon": "palettemenu"
        },
        {
            "modeId": "light",
            "name": QT_TR_NOOP("浅色模式"),
            "icon": "sun"
        },
        {
            "modeId": "dark",
            "name": QT_TR_NOOP("深色模式"),
            "icon": "moon"
        }
    ]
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

    Popup {
        id: themeMenu
        objectName: "mnu_window_theme"
        x: themeButton.width - width
        y: themeButton.height + 6
        width: 200
        padding: 8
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

            Repeater {
                // 名称传"源文"（QT_TR_NOOP），在委托内按组件上下文翻译。
                model: themeButton.modeItems.filter(function(item) {
                    return themeButton.availableModes.indexOf(item.modeId) >= 0
                })

                Button {
                    id: themeItem
                    required property var modelData
                    readonly property bool current:
                        ThemeService.mode === modelData.modeId
                    objectName: "mni_theme_" + modelData.modeId
                    Layout.fillWidth: true
                    implicitHeight: 40
                    hoverEnabled: true
                    leftPadding: 10
                    rightPadding: 10

                    // 只请求服务切换；色板由窗口外壳监听 ThemeService.modeChanged 统一同步。
                    function applyMode() {
                        ThemeService.setMode(modelData.modeId)
                    }
                    onClicked: {
                        applyMode()
                        themeMenu.close()
                    }

                    background: Rectangle {
                        radius: Theme.radiusSmall
                        color: themeItem.hovered || themeItem.down
                               ? Theme.surfaceBlue : "transparent"
                    }

                    contentItem: RowLayout {
                        spacing: 12

                        // 图标画板为 24×24，按原生尺寸显示时缩放为 1，
                        // 不做任何重采样，细描边和短光线不会被抗锯齿摊薄。
                        ModernIcon {
                            name: themeItem.modelData.icon
                            iconSize: 24
                            iconColor: themeItem.current || themeItem.hovered
                                       ? Theme.accentDark : Theme.secondaryText
                        }
                        Text {
                            text: qsTranslate("ThemeMenuButton",
                                              themeItem.modelData.name)
                            color: themeItem.current ? Theme.accentDark
                                                      : Theme.primaryText
                            font.pixelSize: Theme.fontBody
                            font.weight: themeItem.current ? Font.DemiBold : Font.Normal
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                        ModernIcon {
                            name: "check"
                            iconSize: 16
                            visible: themeItem.current
                            iconColor: Theme.accent
                        }
                    }
                }
            }
        }
    }
}
