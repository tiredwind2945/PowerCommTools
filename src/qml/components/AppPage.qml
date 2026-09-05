import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools

Pane {
    id: root
    required property string title
    property string description
    padding: 40
    background: Rectangle {
        color: Theme.windowBackground
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 12
        Label {
            text: root.title
            color: Theme.primaryText
            font.pixelSize: 28
            font.bold: true
        }
        Label {
            Layout.maximumWidth: 720
            text: root.description
            color: Theme.secondaryText
            wrapMode: Text.WordWrap
            font.pixelSize: 15
        }
        Item {
            Layout.fillHeight: true
        }
    }
}
