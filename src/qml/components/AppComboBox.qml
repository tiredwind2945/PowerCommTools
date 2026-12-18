import QtQuick
import QtQuick.Controls
import PowerComm.Controls

ComboBox {
    id: control
    // Keep model values stable when translating labels, preserving selection.
    property string translationContext: ""
    displayText: translationContext.length ? qsTranslate(translationContext, currentText) : currentText
    implicitHeight: Theme.controlHeight
    implicitWidth: 160
    hoverEnabled: true
    leftPadding: mirrored ? 32 : 12
    rightPadding: mirrored ? 12 : 32
    font.pixelSize: Theme.fontBody
    palette.text: enabled ? Theme.primaryText : Theme.mutedText
    palette.buttonText: enabled ? Theme.primaryText : Theme.mutedText
    palette.highlight: Theme.accent
    palette.highlightedText: Theme.surface
    // Keep the standard editable content item and ComboBox selection semantics.
    indicator: ModernIcon {
        x: control.mirrored ? 10 : control.width - width - 10
        y: (control.height - height) / 2
        name: "chevron"
        rotation: control.popup.visible ? -90 : 90
        iconSize: Theme.iconSmall
        iconColor: control.enabled ? Theme.secondaryText : Theme.mutedText
    }
    background: Rectangle {
        implicitHeight: Theme.controlHeight
        radius: Theme.radiusSmall
        color: !control.enabled ? Theme.surfaceMuted : control.down ? Theme.accentSoft : Theme.surface
        border.width: control.visualFocus ? 2 : 1
        border.color: control.activeFocus || control.hovered || control.popup.visible
                      ? Theme.accent : Theme.controlBorder
    }
    delegate: MenuOptionButton {
        required property int index
        width: ListView.view ? ListView.view.width : control.popup.availableWidth
        implicitHeight: control.height < Theme.controlHeight ? 32 : 40
        text: control.translationContext.length
            ? qsTranslate(control.translationContext, control.textAt(index)) : control.textAt(index)
        font: control.font
        selected: control.currentIndex === index
        highlighted: control.highlightedIndex === index
        Accessible.role: Accessible.RadioButton
        Accessible.checked: selected
    }
    popup: Popup {
        y: control.height + 4
        // Even compact table editors need room for the label and selection mark.
        width: Math.max(control.width, 144)
        implicitHeight: Math.min(contentItem.implicitHeight + 2 * padding, 280)
        popupType: Popup.Item
        padding: 8
        leftMargin: 8
        rightMargin: 8
        topMargin: 8
        bottomMargin: 8
        contentItem: ListView {
            clip: true
            spacing: 2
            boundsBehavior: Flickable.StopAtBounds
            implicitHeight: contentHeight
            model: control.popup.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex
            highlightMoveDuration: 0
            ScrollIndicator.vertical: ScrollIndicator {}
        }
        background: Rectangle {
            radius: Theme.radius
            color: Theme.surface
            border.color: Theme.border
        }
    }
}
