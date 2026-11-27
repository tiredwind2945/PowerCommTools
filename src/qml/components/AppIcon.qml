import QtQuick
import PowerComm.Controls

// Windows uses Segoe Fluent Icons when a glyph is available; other icons use paths.
Item {
    id: root
    required property string name
    property color iconColor: Theme.secondaryText
    property int iconSize: 18

    readonly property var glyphs: ({
            "home": "\uE80F",
            "network": "\uE968",
            "terminal": "\uE756",
            "layers": "\uE81E",
            "question": "\uE897",
            "client": "\uE8CE",
            "cube": "\uE7B8",
            "document": "\uE8A5",
            "pulse": "\uE95E",
            "settings": "\uE713",
            "search": "\uE721",
            "bell": "\uEA8F",
            "chevron": "\uE76C",
            "more": "\uE712",
            "save": "\uE74E",
            "upload": "\uE898",
            "download": "\uE896",
            "refresh": "\uE72C",
            "play": "\uE768",
            "stop": "\uE71A",
            "trash": "\uE74D",
            "folder": "\uE8B7",
            "tree": "\uE8B7",
            "table": "\uEA86",
            "report": "\uE9F9",
            "link": "\uE71B",
            "clock": "\uE823",
            "computer": "\uE7F8",
            "arrow": "\uE72A",
            "close": "\uE8BB",
            "minimize": "\uE921",
            "maximize": "\uE922",
            "restore": "\uE923",
            "check": "\uE73E"
        })

    readonly property bool useSystemGlyph: Qt.platform.os === "windows"
                                          && !!glyphs[name]
                                          && Qt.fontFamilies().indexOf("Segoe Fluent Icons") !== -1

    implicitWidth: useSystemGlyph ? glyph.implicitWidth : iconSize
    implicitHeight: useSystemGlyph ? glyph.implicitHeight : iconSize

    Text {
        id: glyph
        anchors.centerIn: parent
        visible: root.useSystemGlyph
        text: root.glyphs[root.name] || ""
        color: root.iconColor
        font.family: "Segoe Fluent Icons"
        font.pixelSize: root.iconSize
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    ModernIcon {
        anchors.centerIn: parent
        visible: !root.useSystemGlyph
        name: root.name
        iconSize: root.iconSize
        iconColor: root.iconColor
    }
}
