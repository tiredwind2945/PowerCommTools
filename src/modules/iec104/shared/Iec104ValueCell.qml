import QtQuick
import QtQuick.Controls
import PowerComm.Controls

Item {
    id: root

    required property string valueText
    property string unitText: ""
    property bool isStatus: false
    property bool closed: false
    property bool qualityGood: false
    property bool hasValue: true
    property bool pending: false
    /// 双点遥信的中间态/不确定态：既不是合也不是分，不能用分/合颜色表达。
    property bool uncertain: false

    readonly property string displayText: valueText
        + (unitText.length > 0 ? " " + unitText : "")
        + (pending ? " *" : "")

    Rectangle {
        id: statusBadge
        visible: root.isStatus && root.hasValue
        anchors.left: parent.left
        anchors.leftMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(Math.max(0, parent.width - 16), statusLabel.implicitWidth + 20)
        height: 24
        radius: Theme.radiusSmall
        color: !root.qualityGood || root.uncertain ? Theme.surfaceMuted
            : root.closed ? Theme.successSoft : Theme.dangerSoft
        border.color: !root.qualityGood || root.uncertain ? Theme.border
            : root.closed ? Theme.success : Theme.danger

        Label {
            id: statusLabel
            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            text: root.displayText
            color: root.qualityGood && !root.uncertain ? Theme.primaryText
                                                       : Theme.secondaryText
            font.pixelSize: Theme.fontBody
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
    }

    Label {
        visible: !statusBadge.visible
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 10
        text: root.displayText
        color: root.hasValue && root.qualityGood ? Theme.primaryText : Theme.mutedText
        font.pixelSize: Theme.fontBody
        font.weight: Font.DemiBold
        horizontalAlignment: root.isStatus ? Text.AlignLeft : Text.AlignRight
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}
