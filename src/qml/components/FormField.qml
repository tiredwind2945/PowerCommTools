import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

RowLayout {
    id: root
    required property string label
    property alias text: editor.text
    property alias validator: editor.validator
    property bool readOnly: false
    property string suffix: ""

    spacing: 8
    Label {
        Layout.preferredWidth: 76
        text: root.label
        color: Theme.secondaryText
        font.pixelSize: Theme.fontSmall
    }
    AppTextField {
        id: editor
        Layout.fillWidth: true
        implicitHeight: Theme.controlHeight
        readOnly: root.readOnly
        color: Theme.secondaryText
        selectionColor: Theme.accent
        selectedTextColor: "white"
        font.pixelSize: Theme.fontSmall
        leftPadding: 9
        rightPadding: 9
        background: Rectangle {
            radius: 5
            color: root.readOnly ? Theme.surfaceMuted : Theme.surface
            border.color: editor.activeFocus ? Theme.accent : Theme.border
        }
    }
    Label {
        visible: root.suffix.length > 0
        text: root.suffix
        color: Theme.secondaryText
        font.pixelSize: Theme.fontSmall
    }
}
