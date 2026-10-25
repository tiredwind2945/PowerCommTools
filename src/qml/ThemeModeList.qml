import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services

// 标题栏主题菜单与独立程序设置弹窗共用同一份模式列表：
// 切换动作只在 ThemeService 内生效，父级只决定菜单/弹窗是否收起。
ColumnLayout {
    id: list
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
    signal modeSelected(string modeId)
    spacing: 2

    Repeater {
        // 名称传"源文"（QT_TR_NOOP），在委托内按组件上下文翻译。
        model: list.modeItems.filter(function(item) {
            return list.availableModes.indexOf(item.modeId) >= 0
        })

        Button {
            id: modeItem
            required property var modelData
            readonly property bool current:
                ThemeService.mode === modelData.modeId
            objectName: "mni_theme_" + modelData.modeId
            Layout.fillWidth: true
            implicitHeight: 40
            hoverEnabled: true
            leftPadding: 10
            rightPadding: 10
            onClicked: {
                ThemeService.setMode(modelData.modeId)
                list.modeSelected(modelData.modeId)
            }

            background: Rectangle {
                radius: Theme.radiusSmall
                color: modeItem.hovered || modeItem.down
                       ? Theme.surfaceBlue : "transparent"
            }

            contentItem: RowLayout {
                spacing: 12

                // 图标画板为 24×24，按原生尺寸显示时缩放为 1，不做重采样。
                ModernIcon {
                    name: modeItem.modelData.icon
                    iconSize: 24
                    iconColor: modeItem.current || modeItem.hovered
                               ? Theme.accentDark : Theme.secondaryText
                }
                Text {
                    text: qsTranslate("ThemeModeList", modeItem.modelData.name)
                    color: modeItem.current ? Theme.accentDark
                                            : Theme.primaryText
                    font.pixelSize: Theme.fontBody
                    font.weight: modeItem.current ? Font.DemiBold : Font.Normal
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
                ModernIcon {
                    name: "check"
                    iconSize: 16
                    visible: modeItem.current
                    iconColor: Theme.accent
                }
            }
        }
    }
}
