import QtQuick

Item {
    id: root
    required property var targetWindow
    property int handleSize: 7

    function beginResize(edges) {
        if (root.targetWindow)
            root.targetWindow.startSystemResize(edges);
    }

    MouseArea {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: root.handleSize
        cursorShape: Qt.SizeHorCursor
        onPressed: root.beginResize(Qt.LeftEdge)
    }
    MouseArea {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: root.handleSize
        cursorShape: Qt.SizeHorCursor
        onPressed: root.beginResize(Qt.RightEdge)
    }
    MouseArea {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: root.handleSize
        cursorShape: Qt.SizeVerCursor
        onPressed: root.beginResize(Qt.TopEdge)
    }
    MouseArea {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: root.handleSize
        cursorShape: Qt.SizeVerCursor
        onPressed: root.beginResize(Qt.BottomEdge)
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
            onPressed: root.beginResize(modelData.edges)
        }
    }
}
