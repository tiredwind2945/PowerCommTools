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
    // 追加到 footer 按钮盒的自定义按钮：声明处需带
    // DialogButtonBox.buttonRole，位置由按钮盒按平台规范排序。
    //    footerActions: [ AppButton { ... } ]
    // 只写 DialogButtonBox.buttonRole 却不放进这里，按钮会落进内容层并压住正文。
    property alias footerActions: buttonBox.data
    footer: DialogButtonBox {
        id: buttonBox
        visible: count > 0
        padding: 12
        spacing: 8
        // 按钮统一靠右下角排列，不再按平台布局拆分左右两组。
        alignment: Qt.AlignRight
        standardButtons: control.standardButtons
        delegate: AppButton {
            primary: DialogButtonBox.buttonRole === DialogButtonBox.AcceptRole
                     || DialogButtonBox.buttonRole === DialogButtonBox.YesRole
        }
        background: Rectangle { color: "transparent" }
    }
}
