import QtQuick

Item {
    id: root
    required property var targetWindow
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
        root.initialGeometry = Qt.rect(root.targetWindow.x, root.targetWindow.y,
                                       root.targetWindow.width, root.targetWindow.height)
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
        if (left)
            root.targetWindow.x = root.initialGeometry.x + root.initialGeometry.width - width
        if (top)
            root.targetWindow.y = root.initialGeometry.y + root.initialGeometry.height - height
        root.targetWindow.width = width
        root.targetWindow.height = height
    }

    MouseArea {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: root.handleSize
        cursorShape: Qt.SizeHorCursor
        onPressed: mouse => root.beginResize(Qt.LeftEdge, mapToGlobal(mouse.x, mouse.y))
        onPositionChanged: mouse => root.updateResize(mapToGlobal(mouse.x, mouse.y))
        onReleased: root.manualResize = false
        onCanceled: root.manualResize = false
    }
    MouseArea {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: root.handleSize
        cursorShape: Qt.SizeHorCursor
        onPressed: mouse => root.beginResize(Qt.RightEdge, mapToGlobal(mouse.x, mouse.y))
        onPositionChanged: mouse => root.updateResize(mapToGlobal(mouse.x, mouse.y))
        onReleased: root.manualResize = false
        onCanceled: root.manualResize = false
    }
    MouseArea {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: root.handleSize
        cursorShape: Qt.SizeVerCursor
        onPressed: mouse => root.beginResize(Qt.TopEdge, mapToGlobal(mouse.x, mouse.y))
        onPositionChanged: mouse => root.updateResize(mapToGlobal(mouse.x, mouse.y))
        onReleased: root.manualResize = false
        onCanceled: root.manualResize = false
    }
    MouseArea {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: root.handleSize
        cursorShape: Qt.SizeVerCursor
        onPressed: mouse => root.beginResize(Qt.BottomEdge, mapToGlobal(mouse.x, mouse.y))
        onPositionChanged: mouse => root.updateResize(mapToGlobal(mouse.x, mouse.y))
        onReleased: root.manualResize = false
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
            cursorShape: modelData.cursor
            onPressed: mouse => root.beginResize(modelData.edges, mapToGlobal(mouse.x, mouse.y))
            onPositionChanged: mouse => root.updateResize(mapToGlobal(mouse.x, mouse.y))
            onReleased: root.manualResize = false
            onCanceled: root.manualResize = false
        }
    }
}
