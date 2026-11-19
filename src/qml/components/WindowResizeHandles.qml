import QtQuick

Item {
    id: root
    required property var targetWindow
    required property var chrome
    property int handleSize: 7

    property bool manualResize: false
    property int resizeEdges: 0
    property point pressPosition
    property rect initialGeometry

    function beginResize(edges, globalPosition) {
        if (!root.targetWindow)
            return
        root.manualResize = false
        if (root.targetWindow.startSystemResize(edges))
            return
        root.resizeEdges = edges
        root.pressPosition = globalPosition
        root.initialGeometry = root.chrome.pointerWindowGeometry()
        root.manualResize = true
    }

    function updateResize(globalPosition) {
        if (!root.manualResize || !root.targetWindow)
            return

        const dx = globalPosition.x - root.pressPosition.x
        const dy = globalPosition.y - root.pressPosition.y
        const left = (root.resizeEdges & Qt.LeftEdge) !== 0
        const right = (root.resizeEdges & Qt.RightEdge) !== 0
        const top = (root.resizeEdges & Qt.TopEdge) !== 0
        const bottom = (root.resizeEdges & Qt.BottomEdge) !== 0
        const width = Math.max(root.targetWindow.minimumWidth,
                               Math.min(root.targetWindow.maximumWidth,
                                        root.initialGeometry.width + (left ? -dx : right ? dx : 0)))
        const height = Math.max(root.targetWindow.minimumHeight,
                                Math.min(root.targetWindow.maximumHeight,
                                         root.initialGeometry.height + (top ? -dy : bottom ? dy : 0)))
        const x = left ? root.initialGeometry.x + root.initialGeometry.width - width
                       : root.initialGeometry.x
        const y = top ? root.initialGeometry.y + root.initialGeometry.height - height
                      : root.initialGeometry.y
        root.chrome.setWindowGeometry(Qt.rect(x, y, width, height))
    }

    function endResize() {
        root.updateResize(root.chrome.pointerGlobalPosition())
        root.manualResize = false
    }

    MouseArea {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: root.handleSize
        preventStealing: true
        cursorShape: Qt.SizeHorCursor
        onPressed: root.beginResize(Qt.LeftEdge, root.chrome.pointerGlobalPosition())
        onPositionChanged: root.updateResize(root.chrome.pointerGlobalPosition())
        onReleased: root.endResize()
        onCanceled: root.manualResize = false
    }
    MouseArea {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: root.handleSize
        preventStealing: true
        cursorShape: Qt.SizeHorCursor
        onPressed: root.beginResize(Qt.RightEdge, root.chrome.pointerGlobalPosition())
        onPositionChanged: root.updateResize(root.chrome.pointerGlobalPosition())
        onReleased: root.endResize()
        onCanceled: root.manualResize = false
    }
    MouseArea {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: root.handleSize
        preventStealing: true
        cursorShape: Qt.SizeVerCursor
        onPressed: root.beginResize(Qt.TopEdge, root.chrome.pointerGlobalPosition())
        onPositionChanged: root.updateResize(root.chrome.pointerGlobalPosition())
        onReleased: root.endResize()
        onCanceled: root.manualResize = false
    }
    MouseArea {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: root.handleSize
        preventStealing: true
        cursorShape: Qt.SizeVerCursor
        onPressed: root.beginResize(Qt.BottomEdge, root.chrome.pointerGlobalPosition())
        onPositionChanged: root.updateResize(root.chrome.pointerGlobalPosition())
        onReleased: root.endResize()
        onCanceled: root.manualResize = false
    }

    Repeater {
        model: [
            {
                left: true,
                top: true,
                edges: Qt.LeftEdge | Qt.TopEdge,
                cursor: Qt.SizeFDiagCursor
            },
            {
                left: false,
                top: true,
                edges: Qt.RightEdge | Qt.TopEdge,
                cursor: Qt.SizeBDiagCursor
            },
            {
                left: true,
                top: false,
                edges: Qt.LeftEdge | Qt.BottomEdge,
                cursor: Qt.SizeBDiagCursor
            },
            {
                left: false,
                top: false,
                edges: Qt.RightEdge | Qt.BottomEdge,
                cursor: Qt.SizeFDiagCursor
            }
        ]

        MouseArea {
            required property var modelData
            width: root.handleSize * 2
            height: root.handleSize * 2
            x: modelData.left ? 0 : root.width - width
            y: modelData.top ? 0 : root.height - height
            z: 1
            preventStealing: true
            cursorShape: modelData.cursor
            onPressed: root.beginResize(modelData.edges, root.chrome.pointerGlobalPosition())
            onPositionChanged: root.updateResize(root.chrome.pointerGlobalPosition())
            onReleased: root.endResize()
            onCanceled: root.manualResize = false
        }
    }
}
