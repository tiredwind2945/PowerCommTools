import QtQuick
import QtQuick.Controls
import PowerComm.Controls
import PowerComm.IEC61850

SectionTabs {
    id: root

    required property var labels
    required property var counts
    property int category: 0
    property bool categoryActive: true

    signal categorySelected(int category)

    titles: labels
    tabCounts: counts
    currentIndex: root.categoryActive ? Math.max(0, Math.min(3, root.category)) : -1
    onTabActivated: index => categorySelected(index)
}
