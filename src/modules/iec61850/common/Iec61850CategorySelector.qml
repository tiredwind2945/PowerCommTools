import QtQuick
import QtQuick.Controls
import PowerComm.Controls
import PowerComm.IEC61850

AppComboBox {
    id: root

    required property var labels
    required property var counts
    property int category: 0

    signal categorySelected(int category)

    implicitWidth: 140
    model: [
        "%1（%2）".arg(labels[0] || "").arg(counts[0] || 0),
        "%1（%2）".arg(labels[1] || "").arg(counts[1] || 0),
        "%1（%2）".arg(labels[2] || "").arg(counts[2] || 0),
        "%1（%2）".arg(labels[3] || "").arg(counts[3] || 0)
    ]
    currentIndex: Math.max(0, Math.min(3, root.category))
    onActivated: index => root.categorySelected(index)
}
