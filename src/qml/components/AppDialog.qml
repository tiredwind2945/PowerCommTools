import QtQuick
import QtQuick.Controls
import PowerComm.Controls

Dialog {
    id: control
    padding: 20
    font.pixelSize: Theme.fontBody
    palette.windowText: Theme.primaryText
    background: Rectangle {
        radius: Theme.radiusLarge
        color: Theme.surface
        border.color: Theme.border
    }
    header: Label {
        text: control.title
        visible: text.length > 0
        padding: 20
        bottomPadding: 12
        font.pixelSize: Theme.fontHeading
        font.weight: Font.DemiBold
        color: Theme.primaryText
        elide: Text.ElideRight
    }
    footer: DialogButtonBox {
        visible: count > 0
        padding: 12
        spacing: 8
        standardButtons: control.standardButtons
        delegate: AppButton {
            primary: DialogButtonBox.buttonRole === DialogButtonBox.AcceptRole
                     || DialogButtonBox.buttonRole === DialogButtonBox.YesRole
        }
        background: Rectangle { color: "transparent" }
    }
}
