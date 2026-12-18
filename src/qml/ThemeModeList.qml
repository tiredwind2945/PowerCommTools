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

        MenuOptionButton {
            required property var modelData
            objectName: "mni_theme_" + modelData.modeId
            Layout.fillWidth: true
            text: qsTranslate("ThemeModeList", modelData.name)
            leadingIcon: modelData.icon
            selected: ThemeService.mode === modelData.modeId
            onClicked: {
                ThemeService.setMode(modelData.modeId)
                list.modeSelected(modelData.modeId)
            }
        }
    }
}
