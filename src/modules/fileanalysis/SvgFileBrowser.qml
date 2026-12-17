pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.FileAnalysis
import PowerComm.Controls

Item {
    id: root
    required property url source
    property Component leadingControls: null
    property real zoom: 1
    property bool hasFrame: false
    readonly property bool ready: dimensions.status === Image.Ready
    readonly property bool failed: dimensions.status === Image.Error || visibleImage.status === Image.Error

    // This small hidden image supplies the aspect ratio only, never the displayed pixels.
    Image {
        id: dimensions
        visible: false
        source: root.source
        asynchronous: true
        cache: false
        sourceSize: Qt.size(256, 256)
        fillMode: Image.PreserveAspectFit
    }

    function fitToWindow() {
        zoom = 1
        viewport.contentX = 0
        viewport.contentY = 0
    }

    function zoomBy(factor) {
        const nextZoom = Math.max(0.1, Math.min(16, zoom * factor))
        const centerX = (viewport.contentX + viewport.width / 2) / Math.max(1, viewport.contentWidth)
        const centerY = (viewport.contentY + viewport.height / 2) / Math.max(1, viewport.contentHeight)
        zoom = nextZoom
        viewport.contentX = Math.max(0, Math.min(viewport.contentWidth - viewport.width,
                                              centerX * viewport.contentWidth - viewport.width / 2))
        viewport.contentY = Math.max(0, Math.min(viewport.contentHeight - viewport.height,
                                              centerY * viewport.contentHeight - viewport.height / 2))
    }

    onSourceChanged: {
        hasFrame = false
        fitToWindow()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: root.leadingControls ? 5 : 8
        RowLayout {
            Layout.fillWidth: true
            Loader {
                active: root.visible && !!root.leadingControls
                visible: active
                sourceComponent: root.leadingControls
            }
            Item { visible: !!root.leadingControls; Layout.fillWidth: true }
            Label {
                visible: !root.leadingControls
                Layout.fillWidth: true
                text: qsTr("SVG 原图 · 滚轮缩放，按住拖动")
                color: Theme.secondaryText
            }
            AppButton {
                objectName: "btn_svg_zoom_out"
                text: qsTr("缩小")
                compact: !!root.leadingControls
                enabled: root.ready && root.zoom > 0.1
                onClicked: root.zoomBy(1 / 1.25)
            }
            Label {
                text: Math.round(root.zoom * 100) + "%"
                color: Theme.primaryText
            }
            AppButton {
                objectName: "btn_svg_zoom_in"
                text: qsTr("放大")
                compact: !!root.leadingControls
                enabled: root.ready && root.zoom < 16
                onClicked: root.zoomBy(1.25)
            }
            AppButton {
                objectName: "btn_svg_fit"
                text: qsTr("适应窗口")
                compact: !!root.leadingControls
                enabled: root.ready
                onClicked: root.fitToWindow()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "white"
            border.color: Theme.border
            clip: true

            Flickable {
                id: viewport
                objectName: "sp_svg_viewport"
                anchors.fill: parent
                anchors.margins: 1
                contentWidth: Math.max(width, svgImage.width)
                contentHeight: Math.max(height, svgImage.height)
                boundsBehavior: Flickable.StopAtBounds
                interactive: root.ready
                ScrollBar.horizontal: AppScrollBar {}
                ScrollBar.vertical: AppScrollBar {}

                Item {
                    id: svgImage
                    objectName: "img_svg_preview"
                    readonly property url source: root.source
                    readonly property real aspect: dimensions.implicitHeight > 0 && dimensions.implicitWidth > 0
                                                   ? dimensions.implicitWidth / dimensions.implicitHeight : 1
                    readonly property real fittedWidth: Math.min(viewport.width, viewport.height * aspect)
                    width: fittedWidth * root.zoom
                    height: width / aspect
                    x: (viewport.contentWidth - width) / 2
                    y: (viewport.contentHeight - height) / 2

                    Image {
                        id: visibleImage
                        objectName: "img_svg_visible_region"
                        source: root.ready && width > 0 && height > 0 ? root.source : ""
                        asynchronous: true
                        cache: false
                        // Keep the last frame until its replacement is decoded. Clearing the
                        // texture on every asynchronous zoom/pan request causes white flashes.
                        retainWhileLoading: root.hasFrame
                        onStatusChanged: {
                            if (status === Image.Ready)
                                root.hasFrame = true
                        }
                        // Render SVG geometry at the current screen scale. Qt's SVG decoder
                        // allocates only this scaled clip, not the full zoomed document.
                        readonly property real pixelRatio: Math.max(1, root.Screen.devicePixelRatio)
                        readonly property int pixelX: Math.max(0, Math.floor((viewport.contentX - svgImage.x) * pixelRatio))
                        readonly property int pixelY: Math.max(0, Math.floor((viewport.contentY - svgImage.y) * pixelRatio))
                        x: pixelX / pixelRatio
                        y: pixelY / pixelRatio
                        width: Math.max(0, Math.min(svgImage.width - x, viewport.width + 1))
                        height: Math.max(0, Math.min(svgImage.height - y, viewport.height + 1))
                        sourceSize: Qt.size(Math.max(1, Math.ceil(svgImage.width * pixelRatio)),
                                            Math.max(1, Math.ceil(svgImage.height * pixelRatio)))
                        sourceClipRect: Qt.rect(pixelX, pixelY,
                                                Math.max(1, Math.ceil(width * pixelRatio)),
                                                Math.max(1, Math.ceil(height * pixelRatio)))
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    acceptedButtons: Qt.NoButton
                    onWheel: function(wheel) {
                        if (root.ready) {
                            root.zoomBy(wheel.angleDelta.y > 0 ? 1.15 : 1 / 1.15)
                            wheel.accepted = true
                        }
                    }
                }
            }
            BusyIndicator {
                objectName: "busy_svg_initial_load"
                anchors.centerIn: parent
                running: !root.hasFrame && (dimensions.status === Image.Loading || visibleImage.status === Image.Loading)
                visible: running
            }
            Label {
                objectName: "lbl_svg_error"
                anchors.centerIn: parent
                width: Math.min(440, parent.width - 32)
                visible: root.failed
                text: qsTr("无法显示此 SVG 图像。可切换到结构视图查看节点与属性。")
                color: Theme.danger
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
            }
        }
    }
}
