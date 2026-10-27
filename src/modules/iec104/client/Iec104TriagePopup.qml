import QtQuick
import PowerComm.Controls

// 问题排查窗口：带系统标题栏的独立工具窗口，可拖到主窗口之外。
// 只负责外壳（定位、尺寸、标题）；结论内容全部来自 Iec104TriageView。
Window {
    id: root
    objectName: "dlg_104_triage"

    property var controller: null
    /// 场景分组：留空用客户端五步，服务端页面传入子站五步。
    property var groups: []
    /// 所属主窗口：决定初始位置、随主窗口关闭，并在页面切走时收起。
    property var ownerWindow: null

    // 五步一行要放得下：560 是步骤卡片不折行的下限，700 是宽屏下的阅读上限。
    // 这些只用于计算自动尺寸，不能与 Window 内置的 minimum*/maximum* 同名：
    // 声明同名属性会遮蔽窗口真实的尺寸限制，用户拖动时布局仍会被压到裁切。
    readonly property int autoMinimumWidth: 560
    readonly property int autoMaximumWidth: 700
    readonly property int autoMinimumHeight: 320
    readonly property real autoMaximumHeight: Math.max(autoMinimumHeight,
                                                      ownerWindow ? ownerWindow.height - 80 : 720)
    /// 正常宽度按主窗口比例取，夹在阅读下限与上限之间。
    readonly property int autoWidth: Math.min(autoMaximumWidth,
                                              Math.max(autoMinimumWidth,
                                                       ownerWindow ? ownerWindow.width * 0.62 : 660))
    /// 窗口内容高度就是结论的自然高度；超过上限时交给内部滚动区。
    readonly property real autoHeight: Math.max(autoMinimumHeight,
                                                Math.min(autoMaximumHeight, triageView.contentHeight))

    // 打开时按内容定高定宽并跟随变化；用户手动调整过后不再改写，避免覆盖用户意图。
    property bool userResizedWidth: false
    property bool userResizedHeight: false

    function syncWidth() {
        if (!userResizedWidth)
            width = autoWidth
    }

    function syncHeight() {
        if (!userResizedHeight)
            height = autoHeight
    }

    Component.onCompleted: {
        // 最小尺寸交给窗口本身：用户拖动时顶部选择器与五步不会被压坏。
        minimumWidth = autoMinimumWidth
        minimumHeight = autoMinimumHeight
        syncWidth()
        syncHeight()
    }
    onVisibleChanged: if (visible) {
        syncWidth()
        syncHeight()
    }
    onAutoWidthChanged: syncWidth()
    onAutoHeightChanged: if (visible) syncHeight()
    // 与自动尺寸不一致才算用户调整过：窗口管理器在显示时的尺寸修正也要能识别，
    // 只看"height 变了"会把一次系统修正当成用户拖动，此后永久关闭自适应。
    onWidthChanged: if (visible && !userResizedWidth
                         && Math.abs(width - autoWidth) > 1)
                        userResizedWidth = true
    onHeightChanged: if (visible && !userResizedHeight
                          && Math.abs(height - autoHeight) > 1)
                         userResizedHeight = true

    title: qsTr("问题排查")
    flags: Qt.Tool | Qt.WindowTitleHint | Qt.WindowSystemMenuHint | Qt.WindowCloseButtonHint
    color: Theme.surface
    transientParent: ownerWindow
    visible: false

    // 只定位一次：之后窗口位置由用户拖动决定，不再被布局改写。
    property bool placed: false

    function showWindow() {
        if (!placed) {
            placed = true
            syncWidth()
            if (ownerWindow) {
                x = ownerWindow.x + ownerWindow.width - width - 24
                y = ownerWindow.y + 80
            }
        }
        visible = true
    }

    Iec104TriageView {
        id: triageView
        anchors.fill: parent
        controller: root.controller
        groups: root.groups

        // 与系统关闭按钮同义：只收起窗口，不改变页面、连接与日志状态。
        // 用 sequences 绑定 Cancel 的全部映射：单个 sequence 只会取其中一种，
        // Qt 会因此打印"Only binding to one of multiple key bindings"告警。
        Shortcut {
            sequences: [StandardKey.Cancel]
            onActivated: root.visible = false
        }
    }
}
