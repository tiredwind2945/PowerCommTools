pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.FileAnalysis
import PowerComm.Controls

Item {
    id: root
    required property FileBrowserController controller
    property real startFraction: 0
    property real endFraction: 1
    property var seriesData: ({})
    readonly property real visibleFraction: endFraction - startFraction

    function resetView() {
        startFraction = 0
        endFraction = 1
        updateSeries()
    }

    function updateSeries() {
        if (channelSelector.currentIndex < 0 || plot.width <= 0) {
            seriesData = ({})
        } else {
            seriesData = controller.waveformSeries(channelSelector.currentIndex,
                                                   Math.max(1, Math.floor(plot.width)),
                                                   startFraction, endFraction)
        }
        plot.requestPaint()
    }

    function zoomAt(position, factor) {
        const oldSpan = visibleFraction
        const newSpan = Math.max(0.001, Math.min(1, oldSpan * factor))
        const anchor = startFraction + Math.max(0, Math.min(1, position)) * oldSpan
        let nextStart = anchor - (anchor - startFraction) * newSpan / oldSpan
        nextStart = Math.max(0, Math.min(1 - newSpan, nextStart))
        startFraction = nextStart
        endFraction = nextStart + newSpan
        updateSeries()
    }

    Connections {
        target: root.controller
        function onDocumentChanged() {
            channelSelector.currentIndex = root.controller.waveformChannels.length > 0 ? 0 : -1
            root.resetView()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Label {
                text: qsTr("通道")
                color: Theme.secondaryText
            }
            AppComboBox {
                id: channelSelector
                objectName: "cmb_comtrade_waveform_channel"
                Layout.preferredWidth: 280
                model: root.controller.waveformChannels
                textRole: "name"
                valueRole: "index"
                onActivated: root.updateSeries()
            }
            Label {
                Layout.fillWidth: true
                text: root.seriesData.unit ? qsTr("单位：%1").arg(root.seriesData.unit)
                                           : root.seriesData.digital ? qsTr("数字量 0 / 1") : ""
                color: Theme.secondaryText
                elide: Text.ElideRight
            }
            Label {
                text: qsTr("时间窗：%1%")
                    .arg(Math.max(0.1, root.visibleFraction * 100).toFixed(root.visibleFraction < 0.1 ? 1 : 0))
                color: Theme.secondaryText
            }
            AppButton {
                objectName: "btn_comtrade_waveform_reset"
                text: qsTr("显示全部")
                enabled: root.visibleFraction < 0.999
                onClicked: root.resetView()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.surface
            border.color: Theme.border
            radius: Theme.radius
            clip: true

            Canvas {
                id: plot
                objectName: "plot_comtrade_waveform"
                anchors.fill: parent
                anchors.margins: 1
                antialiasing: true
                renderStrategy: Canvas.Cooperative
                onWidthChanged: root.updateSeries()
                onHeightChanged: requestPaint()
                onPaint: {
                    const ctx = getContext("2d")
                    ctx.reset()
                    ctx.clearRect(0, 0, width, height)
                    const left = 64
                    const right = 18
                    const top = 20
                    const bottom = 38
                    const chartWidth = Math.max(1, width - left - right)
                    const chartHeight = Math.max(1, height - top - bottom)
                    ctx.font = "12px sans-serif"
                    ctx.lineWidth = 1
                    ctx.strokeStyle = Theme.divider
                    ctx.fillStyle = Theme.secondaryText
                    for (let i = 0; i <= 5; ++i) {
                        const x = left + chartWidth * i / 5
                        const y = top + chartHeight * i / 5
                        ctx.beginPath(); ctx.moveTo(x, top); ctx.lineTo(x, top + chartHeight); ctx.stroke()
                        ctx.beginPath(); ctx.moveTo(left, y); ctx.lineTo(left + chartWidth, y); ctx.stroke()
                    }
                    const points = root.seriesData.points || []
                    if (points.length === 0) {
                        ctx.textAlign = "center"
                        ctx.fillText(qsTr("没有可显示的采样数据"), width / 2, height / 2)
                        return
                    }
                    let minimum = Number(root.seriesData.minimum)
                    let maximum = Number(root.seriesData.maximum)
                    if (root.seriesData.digital) {
                        minimum = 0
                        maximum = 1
                    } else if (maximum === minimum) {
                        const padding = Math.max(1, Math.abs(maximum) * 0.05)
                        minimum -= padding
                        maximum += padding
                    } else {
                        const padding = (maximum - minimum) * 0.05
                        minimum -= padding
                        maximum += padding
                    }
                    const startTime = Number(root.seriesData.startTime)
                    const endTime = Number(root.seriesData.endTime)
                    const timeSpan = Math.max(Number.EPSILON, endTime - startTime)
                    function mapX(value) { return left + (value - startTime) / timeSpan * chartWidth }
                    function mapY(value) { return top + (maximum - value) / (maximum - minimum) * chartHeight }
                    ctx.fillStyle = Theme.secondaryText
                    ctx.textAlign = "right"
                    ctx.fillText(maximum.toPrecision(5), left - 8, top + 4)
                    ctx.fillText(minimum.toPrecision(5), left - 8, top + chartHeight)
                    ctx.textAlign = "left"
                    ctx.fillText(startTime.toFixed(6) + " s", left, height - 12)
                    ctx.textAlign = "right"
                    ctx.fillText(endTime.toFixed(6) + " s", left + chartWidth, height - 12)
                    ctx.strokeStyle = Theme.accent
                    ctx.lineWidth = 1.5
                    ctx.beginPath()
                    ctx.moveTo(mapX(points[0].x), mapY(points[0].y))
                    for (let index = 1; index < points.length; ++index) {
                        const point = points[index]
                        if (root.seriesData.digital) {
                            ctx.lineTo(mapX(point.x), mapY(points[index - 1].y))
                        }
                        ctx.lineTo(mapX(point.x), mapY(point.y))
                    }
                    ctx.stroke()
                }

                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                    property real pressX: 0
                    property real pressStart: 0
                    property real pressEnd: 1
                    onPressed: function(mouse) {
                        pressX = mouse.x
                        pressStart = root.startFraction
                        pressEnd = root.endFraction
                    }
                    onPositionChanged: function(mouse) {
                        if (!pressed || root.visibleFraction >= 0.999)
                            return
                        const span = pressEnd - pressStart
                        let nextStart = pressStart - (mouse.x - pressX) / Math.max(1, width) * span
                        nextStart = Math.max(0, Math.min(1 - span, nextStart))
                        root.startFraction = nextStart
                        root.endFraction = nextStart + span
                        root.updateSeries()
                    }
                    onWheel: function(wheel) {
                        root.zoomAt(wheel.x / Math.max(1, width), wheel.angleDelta.y > 0 ? 0.8 : 1.25)
                        wheel.accepted = true
                    }
                }
            }
        }
    }

    Component.onCompleted: {
        channelSelector.currentIndex = controller.waveformChannels.length > 0 ? 0 : -1
        updateSeries()
    }
}
