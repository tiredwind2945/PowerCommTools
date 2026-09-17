pragma Singleton
import QtQuick

// 全局主题单例：standard（科技蓝）/ light（浅色，默认）/ dark（深色）三套色板。
// mode 由窗口层与 ThemeService 同步：Controls 模块不直接依赖 Services，
// ProtocolApplicationWindow 负责读取持久化值并随切换更新。
QtObject {
    property string mode: "light"

    readonly property var palettes: ({
        "standard": {
            // 科技风蓝色：整体比浅色更深、蓝调更重。
            "windowBackground": "#dfeaf9",
            "navigationBackground": "#eaf2fc",
            "surface": "#f6faff",
            "surfaceMuted": "#e8f0fb",
            "surfaceBlue": "#dae9fa",
            "border": "#c2d6ef",
            "divider": "#d2e1f4",
            "primaryText": "#07265c",
            "secondaryText": "#48618d",
            "mutedText": "#7389b3",
            "titleText": "#063a8f",
            "headingText": "#16294a",
            "bodyText": "#33466a",
            "neutralText": "#4d6389",
            "neutralMuted": "#5a6f95",
            "accent": "#0f62d6",
            "accentDark": "#0a4bb3",
            "accentSoft": "#e3edfc",
            "accentHover": "#2a78ec",
            "success": "#0da974",
            "successSoft": "#ddf6ec",
            "successBorder": "#a9e5cb",
            "successText": "#06634b",
            "warning": "#e8890b",
            "warningSoft": "#fdf0d8",
            "warningBorder": "#f2c79a",
            "warningText": "#7d4a00",
            "danger": "#e13a52",
            "dangerSoft": "#ffe9ec",
            "dangerBorder": "#f4b3c0",
            "purple": "#6a4cf0",
            "purpleSoft": "#e9e3ff",
            "orange": "#ef6c12",
            "orangeSoft": "#ffe9da",
            "pink": "#dc3a68",
            "pinkSoft": "#ffe3ea",
            "controlBorder": "#a8bcdd",
            "controlBorderHover": "#7296c8",
            "scrollbarIdle": "#95a9cf",
            "scrollbarHover": "#6186bb",
            "chipBorder": "#a8cdf0",
            "interactivePressed": "#c9def7",
            "tableZebra": "#eff5fd",
            "windowBorder": "#b7ccec",
            "logBackground": "#16202d",
            "logText": "#dfeaf8"
        },
        "light": {
            "windowBackground": "#f3f8ff",
            "navigationBackground": "#fbfdff",
            "surface": "#ffffff",
            "surfaceMuted": "#f7faff",
            "surfaceBlue": "#edf6ff",
            "border": "#dce8f7",
            "divider": "#e8f0fa",
            "primaryText": "#0b2d67",
            "secondaryText": "#5a739d",
            "mutedText": "#8ea3c4",
            "titleText": "#0845a2",
            "headingText": "#243247",
            "bodyText": "#3e4b5e",
            "neutralText": "#596579",
            "neutralMuted": "#697589",
            "accent": "#1677ff",
            "accentDark": "#0e56c8",
            "accentSoft": "#e8f3ff",
            "accentHover": "#2c86ff",
            "success": "#12b981",
            "successSoft": "#e8fbf4",
            "successBorder": "#c9f3e4",
            "successText": "#08785a",
            "warning": "#f59e0b",
            "warningSoft": "#fff7e8",
            "warningBorder": "#ffd9b8",
            "warningText": "#9a5a00",
            "danger": "#f43f5e",
            "dangerSoft": "#fff0f3",
            "dangerBorder": "#ffc7d1",
            "purple": "#7657f6",
            "purpleSoft": "#f0ebff",
            "orange": "#ff7a1a",
            "orangeSoft": "#fff1e7",
            "pink": "#ec3e73",
            "pinkSoft": "#ffe9f0",
            "controlBorder": "#bdcbdc",
            "controlBorderHover": "#8faed4",
            "scrollbarIdle": "#b4c4d9",
            "scrollbarHover": "#7f9cc2",
            "chipBorder": "#c9e2ff",
            "interactivePressed": "#dcecff",
            "tableZebra": "#fbfdff",
            "windowBorder": "#c9dcf3",
            "logBackground": "#19232e",
            "logText": "#e4edf7"
        },
        "dark": {
            "windowBackground": "#10161f",
            "navigationBackground": "#151d29",
            "surface": "#1b2433",
            "surfaceMuted": "#212c3d",
            "surfaceBlue": "#243449",
            "border": "#2c3a4f",
            "divider": "#27354a",
            "primaryText": "#dbe7f8",
            "secondaryText": "#8ea3c4",
            "mutedText": "#64758f",
            "titleText": "#a8c6f0",
            "headingText": "#e6eefb",
            "bodyText": "#c3cfe6",
            "neutralText": "#8ea3c4",
            "neutralMuted": "#74849e",
            "accent": "#1677ff",
            "accentDark": "#4d94ff",
            "accentSoft": "#1c2f4d",
            "accentHover": "#3d8bff",
            "success": "#12b981",
            "successSoft": "#12332a",
            "successBorder": "#1c4a3b",
            "successText": "#2fc9a5",
            "warning": "#f5a623",
            "warningSoft": "#3a2d12",
            "warningBorder": "#665420",
            "warningText": "#f5b54a",
            "danger": "#f4516a",
            "dangerSoft": "#3d1b23",
            "dangerBorder": "#5c2a35",
            "purple": "#8b74ff",
            "purpleSoft": "#2a2350",
            "orange": "#ff8a3d",
            "orangeSoft": "#3d2413",
            "pink": "#f0618c",
            "pinkSoft": "#3b1b26",
            "controlBorder": "#3d4e66",
            "controlBorderHover": "#56719c",
            "scrollbarIdle": "#3a4a63",
            "scrollbarHover": "#56719c",
            "chipBorder": "#2c4a73",
            "interactivePressed": "#2b3d55",
            "tableZebra": "#20293a",
            "windowBorder": "#2b3a4f",
            "logBackground": "#10161f",
            "logText": "#d8e2f2"
        }
    })

    readonly property var palette: palettes[mode] || palettes.light

    readonly property color windowBackground: palette.windowBackground
    readonly property color navigationBackground: palette.navigationBackground
    readonly property color surface: palette.surface
    readonly property color surfaceMuted: palette.surfaceMuted
    readonly property color surfaceBlue: palette.surfaceBlue
    readonly property color border: palette.border
    readonly property color divider: palette.divider
    readonly property color primaryText: palette.primaryText
    readonly property color secondaryText: palette.secondaryText
    readonly property color mutedText: palette.mutedText
    readonly property color titleText: palette.titleText
    readonly property color headingText: palette.headingText
    readonly property color bodyText: palette.bodyText
    readonly property color neutralText: palette.neutralText
    readonly property color neutralMuted: palette.neutralMuted
    readonly property color accent: palette.accent
    readonly property color accentDark: palette.accentDark
    readonly property color accentSoft: palette.accentSoft
    readonly property color accentHover: palette.accentHover
    readonly property color success: palette.success
    readonly property color successSoft: palette.successSoft
    readonly property color successBorder: palette.successBorder
    readonly property color successText: palette.successText
    readonly property color warning: palette.warning
    readonly property color warningSoft: palette.warningSoft
    readonly property color warningBorder: palette.warningBorder
    readonly property color warningText: palette.warningText
    readonly property color danger: palette.danger
    readonly property color dangerSoft: palette.dangerSoft
    readonly property color dangerBorder: palette.dangerBorder
    readonly property color purple: palette.purple
    readonly property color purpleSoft: palette.purpleSoft
    readonly property color orange: palette.orange
    readonly property color orangeSoft: palette.orangeSoft
    readonly property color pink: palette.pink
    readonly property color pinkSoft: palette.pinkSoft
    readonly property color controlBorder: palette.controlBorder
    readonly property color controlBorderHover: palette.controlBorderHover
    readonly property color scrollbarIdle: palette.scrollbarIdle
    readonly property color scrollbarHover: palette.scrollbarHover
    readonly property color chipBorder: palette.chipBorder
    readonly property color interactivePressed: palette.interactivePressed
    readonly property color tableZebra: palette.tableZebra
    readonly property color windowBorder: palette.windowBorder
    readonly property color logBackground: palette.logBackground
    readonly property color logText: palette.logText

    readonly property int radiusSmall: 6
    readonly property int radius: 10
    readonly property int radiusLarge: 14
    readonly property int fontSmall: 11
    readonly property int fontBody: 13
    readonly property int fontSection: 14
    readonly property int fontHeading: 19
    readonly property int iconSmall: 14
    readonly property int iconControl: 16
    readonly property int iconPage: 24
    readonly property int controlHeight: 34
    readonly property int buttonHeight: 36
    readonly property int tableHeaderHeight: 34
    readonly property int tableRowHeight: 36
}
