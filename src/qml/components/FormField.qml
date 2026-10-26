import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

// 表单字段：标签 + 值区（可选尾部操作）。
// 标签列宽由 labelWidth 统一控制：同一栏内所有字段的标签右缘与值区左缘必须对齐。
RowLayout {
    id: root
    required property string label
    property alias text: editor.text
    property alias placeholderText: editor.placeholderText
    property alias validator: editor.validator
    property bool readOnly: false
    /// 只读展示字段：白底 + 常规边框，用于“当前值 + 尾部操作”（如点表文件）。
    /// 与 readOnly 的灰底区分：灰底表示此处不可用，白底表示此处可操作。
    /// 值区用 Label 呈现而不是禁用输入框：既没有 I 型光标，也能稳定收到双击。
    property bool display: false
    property string suffix: ""
    property int labelWidth: 76
    /// 悬浮说明：为空表示不显示。只读展示字段用它给出完整值或来源摘要，
    /// 因为值区已省略显示，不能让用户看不到全文。
    property string toolTipText: ""
    /// 双击值区触发（仅 display 字段），用于直接执行尾部操作。
    signal doubleClicked()
    /// 尾部操作区：声明在本字段内的子项会放到分隔线右侧，与值区共用同一外框。
    default property alias trailing: trailingRow.data
    readonly property bool hasTrailing: trailingRow.children.length > 0

    spacing: 8
    // 说明挂在整行上：指向标签、值区或尾部按钮都能看到同一份内容。
    HoverHandler { id: rowHover }
    ToolTip.visible: rowHover.hovered && root.toolTipText.length > 0
    ToolTip.delay: 400
    ToolTip.text: root.toolTipText

    Label {
        Layout.preferredWidth: root.labelWidth
        text: root.label
        color: Theme.secondaryText
        font.pixelSize: Theme.fontSmall
    }

    // 外框统一承载边框与底色，值区和尾部操作都在框内，
    // 这样“文件名 + 更换按钮”读起来是一个字段，而不是三段并排元素。
    Rectangle {
        id: frame
        Layout.fillWidth: true
        implicitHeight: Theme.controlHeight
        radius: Theme.radiusSmall
        color: root.display ? Theme.surface
             : (!editor.enabled || root.readOnly) ? Theme.surfaceMuted : Theme.surface
        border.width: editor.activeFocus ? 2 : 1
        border.color: editor.activeFocus ? Theme.accent
                     : frameHover.hovered ? Theme.controlBorderHover : Theme.controlBorder

        HoverHandler { id: frameHover }

        RowLayout {
            anchors.fill: parent
            spacing: 0

            Label {
                id: displayValue
                visible: root.display
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.leftMargin: 9
                Layout.rightMargin: root.hasTrailing ? 2 : 9
                // 只读展示直接读字段值：空值回落到占位符，形状与有值时一致。
                text: root.text.length > 0 ? root.text : root.placeholderText
                color: root.text.length > 0 ? Theme.primaryText : Theme.mutedText
                font.pixelSize: Theme.fontSmall
                elide: Text.ElideMiddle
                verticalAlignment: Text.AlignVCenter

                TapHandler {
                    enabled: root.display
                    acceptedButtons: Qt.LeftButton
                    onDoubleTapped: root.doubleClicked()
                }
            }

            AppTextField {
                id: editor
                visible: !root.display
                Layout.fillWidth: true
                Layout.fillHeight: true
                // 边框与底色由外框负责，输入框自身不再重复画一层。
                background: Rectangle { color: "transparent" }
                readOnly: root.readOnly
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
                leftPadding: 9
                rightPadding: root.hasTrailing ? 2 : 9
            }

            Rectangle {
                visible: root.hasTrailing
                Layout.preferredWidth: 1
                Layout.preferredHeight: 16
                color: Theme.divider
            }

            RowLayout {
                id: trailingRow
                spacing: 0
                Layout.leftMargin: 2
                Layout.rightMargin: 2
            }
        }
    }

    Label {
        visible: root.suffix.length > 0
        text: root.suffix
        color: Theme.secondaryText
        font.pixelSize: Theme.fontSmall
    }
}
