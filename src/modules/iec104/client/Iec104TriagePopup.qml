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
    width: Math.min(700, Math.max(560, ownerWindow ? ownerWindow.width * 0.62 : 660))
    readonly property int minimumHeight: 320
    readonly property real maximumHeight: Math.max(minimumHeight,
                                                  ownerWindow ? ownerWindow.height - 80 : 720)
    // 标题栏由系统绘制，窗口内容高度就是结论的自然高度。
    height: Math.max(minimumHeight, Math.min(maximumHeight, triageView.contentHeight))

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
    }
}
