import QtQuick
import QtQuick.Controls
import PowerComm.Controls

// When an engineering workspace cannot shrink any further, preserve access to
// the off-screen tools with scrollbars and bring keyboard focus into view.
Flickable {
    id: workspace
    property real minimumContentWidth: 0
    property real minimumContentHeight: 0
    contentWidth: Math.max(width, minimumContentWidth)
    contentHeight: Math.max(height, minimumContentHeight)
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.horizontal: AppScrollBar { policy: ScrollBar.AsNeeded }
    ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }

    function revealFocus(item) {
        let ancestor = item
        while (ancestor && ancestor !== workspace.contentItem) ancestor = ancestor.parent
        if (!ancestor || (contentWidth <= width && contentHeight <= height))
            return
        const r = item.mapToItem(contentItem, 0, 0, item.width, item.height)
        if (r.width <= width) {
            if (r.x < contentX) contentX = Math.max(0, r.x - 4)
            else if (r.x + r.width > contentX + width)
                contentX = Math.min(contentWidth - width, r.x + r.width - width + 4)
        }
        if (r.height <= height) {
            if (r.y < contentY) contentY = Math.max(0, r.y - 4)
            else if (r.y + r.height > contentY + height)
                contentY = Math.min(contentHeight - height, r.y + r.height - height + 4)
        }
    }
    Connections {
        target: workspace.Window.window
        function onActiveFocusItemChanged() {
            workspace.revealFocus(target.activeFocusItem)
        }
    }
}
