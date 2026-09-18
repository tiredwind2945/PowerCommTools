import QtQuick
import QtQuick.Shapes
import PowerComm.Controls

// Tabler Icons v3.34.1 (MIT); extracted path data, see 3rdparty/tablericons.
// Window-control paths match the SVG assets used by PointMatchGuide.
// Render the original 24-unit outlines directly, without platform icon fonts.
Item {
    id: root
    required property string name
    property color iconColor: Theme.accent
    property int iconSize: 20
    implicitWidth: iconSize
    implicitHeight: iconSize
    readonly property var paths: ({
            "settings": "M14 6m-2 0a2 2 0 1 0 4 0a2 2 0 1 0 -4 0 M4 6l8 0 M16 6l4 0 M8 12m-2 0a2 2 0 1 0 4 0a2 2 0 1 0 -4 0 M4 12l2 0 M10 12l10 0 M17 18m-2 0a2 2 0 1 0 4 0a2 2 0 1 0 -4 0 M4 18l11 0 M19 18l1 0",
            "report": "M3 13a1 1 0 0 1 1 -1h4a1 1 0 0 1 1 1v6a1 1 0 0 1 -1 1h-4a1 1 0 0 1 -1 -1z M15 9a1 1 0 0 1 1 -1h4a1 1 0 0 1 1 1v10a1 1 0 0 1 -1 1h-4a1 1 0 0 1 -1 -1z M9 5a1 1 0 0 1 1 -1h4a1 1 0 0 1 1 1v14a1 1 0 0 1 -1 1h-4a1 1 0 0 1 -1 -1z M4 20h14",
            "document": "M14 3v4a1 1 0 0 0 1 1h4 M17 21h-10a2 2 0 0 1 -2 -2v-14a2 2 0 0 1 2 -2h7l5 5v11a2 2 0 0 1 -2 2z M9 9l1 0 M9 13l6 0 M9 17l6 0",
            "cube": "M12 4l-8 4l8 4l8 -4l-8 -4 M4 12l8 4l8 -4 M4 16l8 4l8 -4",
            "layers": "M12 4l-8 4l8 4l8 -4l-8 -4 M4 12l8 4l8 -4 M4 16l8 4l8 -4",
            "play": "M7 4v16l13 -8z",
            "stop": "M5 5m0 2a2 2 0 0 1 2 -2h10a2 2 0 0 1 2 2v10a2 2 0 0 1 -2 2h-10a2 2 0 0 1 -2 -2z",
            "trash": "M4 7l16 0 M10 11l0 6 M14 11l0 6 M5 7l1 12a2 2 0 0 0 2 2h8a2 2 0 0 0 2 -2l1 -12 M9 7v-3a1 1 0 0 1 1 -1h4a1 1 0 0 1 1 1v3",
            "check": "M5 12l5 5l10 -10",
            "alert": "M12 9l0 4 M12 17l0 .01 M12 3a9 9 0 1 1 0 18a9 9 0 0 1 0 -18",
            "chevron": "M9 6l6 6l-6 6",
            "computer": "M3 5a1 1 0 0 1 1 -1h16a1 1 0 0 1 1 1v10a1 1 0 0 1 -1 1h-16a1 1 0 0 1 -1 -1v-10z M7 20h10 M9 16v4 M15 16v4",
            "link": "M7 12l5 5l-1.5 1.5a3.536 3.536 0 1 1 -5 -5l1.5 -1.5z M17 12l-5 -5l1.5 -1.5a3.536 3.536 0 1 1 5 5l-1.5 1.5z M3 21l2.5 -2.5 M18.5 5.5l2.5 -2.5 M10 11l-2 2 M13 14l-2 2",
            "network": "M3 12h4l3 8l4 -16l3 8h4",
            "terminal": "M3 12h4l3 8l4 -16l3 8h4",
            "pulse": "M3 12h4l3 8l4 -16l3 8h4",
            "copy": "M7 7m0 2.667a2.667 2.667 0 0 1 2.667 -2.667h8.666a2.667 2.667 0 0 1 2.667 2.667v8.666a2.667 2.667 0 0 1 -2.667 2.667h-8.666a2.667 2.667 0 0 1 -2.667 -2.667z M4.012 16.737a2.005 2.005 0 0 1 -1.012 -1.737v-10c0 -1.1 .9 -2 2 -2h10c.75 0 1.158 .385 1.5 1",
            "save": "M6 4h10l4 4v10a2 2 0 0 1 -2 2h-12a2 2 0 0 1 -2 -2v-12a2 2 0 0 1 2 -2 M12 14m-2 0a2 2 0 1 0 4 0a2 2 0 1 0 -4 0 M14 4l0 4l-6 0l0 -4",
            "download": "M4 17v2a2 2 0 0 0 2 2h12a2 2 0 0 0 2 -2v-2 M7 11l5 5l5 -5 M12 4l0 12",
            "folder": "M5 4h4l2 3h8a2 2 0 0 1 2 2v8a3 3 0 0 1 -3 3h-12a3 3 0 0 1 -3 -3v-10a3 3 0 0 1 2 -3",
            "search": "M10 10m-7 0a7 7 0 1 0 14 0a7 7 0 1 0 -14 0 M21 21l-6 -6",
            "eye": "M10 12a2 2 0 1 0 4 0a2 2 0 0 0 -4 0 M21 12c-2.4 4 -5.4 6 -9 6c-3.6 0 -6.6 -2 -9 -6c2.4 -4 5.4 -6 9 -6c3.6 0 6.6 2 9 6",
            "eye-off": "M10.585 10.587a2 2 0 0 0 2.829 2.828 M16.681 16.673a8.717 8.717 0 0 1 -4.681 1.327c-3.6 0 -6.6 -2 -9 -6c1.272 -2.12 2.712 -3.678 4.32 -4.674m2.86 -1.146a9.055 9.055 0 0 1 1.82 -.18c3.6 0 6.6 2 9 6c-.666 1.11 -1.379 2.067 -2.138 2.87 M3 3l18 18",
            "refresh": "M20 11a8.1 8.1 0 0 0 -15.5 -2m-.5 -4v4h4 M4 13a8.1 8.1 0 0 0 15.5 2m.5 4v-4h-4",
            "database": "M4 6c0 -1.657 3.582 -3 8 -3s8 1.343 8 3s-3.582 3 -8 3s-8 -1.343 -8 -3 M4 6v6c0 1.657 3.582 3 8 3s8 -1.343 8 -3v-6 M4 12v6c0 1.657 3.582 3 8 3s8 -1.343 8 -3v-6",
            "plus": "M12 5l0 14 M5 12l14 0",
            "palette": "M12 21a9 9 0 1 1 0 -18c4.97 0 9 3.58 9 8c0 2.21 -1.79 4 -4 4h-1.5c-1.38 0 -2.5 1.12 -2.5 2.5c0 .55 -.45 1 -1 1z M7.5 10.5m-1 0a1 1 0 1 0 2 0a1 1 0 0 0 -2 0 M12 7.5m-1 0a1 1 0 1 0 2 0a1 1 0 0 0 -2 0 M16.5 10.5m-1 0a1 1 0 1 0 2 0a1 1 0 0 0 -2 0",
            "sun": "M12 12m-4 0a4 4 0 1 0 8 0a4 4 0 1 0 -8 0 M12 3l0 1.5 M12 19.5l0 1.5 M5.6 5.6l1 1 M17.4 17.4l1 1 M3 12l1.5 0 M19.5 12l1.5 0 M5.6 18.4l1 -1 M17.4 6.6l1 -1",
            "moon": "M12 3.172a6 6 0 0 0 9 9a9 9 0 1 1 -9 -9",
            "contrast": "M12 12m-9 0a9 9 0 1 0 18 0a9 9 0 1 0 -18 0 M12 3l0 18",
            "minimize": "M5 12.5h14",
            "maximize": "M6.8 6H17.2A0.8 0.8 0 0 1 18 6.8V17.2A0.8 0.8 0 0 1 17.2 18H6.8A0.8 0.8 0 0 1 6 17.2V6.8A0.8 0.8 0 0 1 6.8 6z",
            "restore": "M8 8V6h10v10h-2 M6 8h10v10H6z",
            "close": "M7 7l10 10 M17 7L7 17"
        })
    readonly property var strokeWidths: ({
            "minimize": 1.6,
            "maximize": 1.5,
            "restore": 1.5,
            "close": 1.6
        })
    AppIcon {
        anchors.centerIn: parent
        visible: !root.paths[root.name]
        name: root.name
        iconSize: root.iconSize
        iconColor: root.iconColor
    }
    Item {
        width: 24
        height: 24
        anchors.centerIn: parent
        scale: Math.min(root.width, root.height) / 24
        visible: !!root.paths[root.name]
        Shape {
            anchors.fill: parent
            ShapePath {
                strokeColor: root.iconColor
                strokeWidth: root.strokeWidths[root.name] || 1.8
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin
                PathSvg {
                    path: root.paths[root.name] || ""
                }
            }
        }
    }
}
