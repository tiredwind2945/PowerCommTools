import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services

Item {
    id: root
    objectName: "page_communicationlog_archive"
    readonly property bool snapshotUnsaved: archive.logController.snapshotUnsaved
    property QtObject registeredWindow: null
    signal initialFileSelectionCanceled()

    // 离线日志有独立的快照，只有提供退出检查的宿主需要登记。
    function registerWithWindow(host) {
        if (registeredWindow === host)
            return;
        if (registeredWindow)
            registeredWindow.unregisterArchiveLog(archive.logController);
        registeredWindow = host && typeof host.registerArchiveLog === "function"
            && typeof host.unregisterArchiveLog === "function" ? host : null;
        if (registeredWindow)
            registeredWindow.registerArchiveLog(archive.logController);
    }
    Window.onWindowChanged: registerWithWindow(Window.window)
    Component.onCompleted: registerWithWindow(Window.window)
    Component.onDestruction: registerWithWindow(null)

    function resumeSnapshot() {
        if (snapshotUnsaved && !archive.logController.exporting)
            archivePanel.beginSnapshot();
    }
    function openFileDialog(initialSelection) {
        fileDialog.initialSelection = initialSelection === true;
        fileDialog.open();
    }
    function openFile(url) { archive.openFile(url) }

    CommunicationLogArchiveController { id: archive; objectName: "archive_communicationlog" }
    FileDialog {
        id: fileDialog
        objectName: "dlg_communicationlog_archive_file"
        property bool initialSelection: false
        title: qsTr("打开离线通信日志")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("通信日志 (*.json *.jsonl)")]
        onAccepted: {
            initialSelection = false;
            archive.openFile(selectedFile);
        }
        onRejected: {
            const wasInitial = initialSelection;
            initialSelection = false;
            if (wasInitial)
                root.initialFileSelectionCanceled();
        }
    }
    FileDialog {
        id: partDialog
        title: qsTr("分段打开录制分卷")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("录制分卷 (*.jsonl)")]
        onAccepted: archive.openPartFile(selectedFile)
    }

    ScrollView {
        id: archiveScroll
        objectName: "scv_communicationlog_archive"
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth
        contentHeight: archiveBody.height
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }

        ColumnLayout {
            id: archiveBody
            width: archiveScroll.availableWidth
            height: Math.max(archiveScroll.availableHeight, implicitHeight)
            spacing: 8
            RowLayout {
                Layout.fillWidth: true
                AppButton {
                    objectName: "btn_communicationlog_archive_open"
                    text: qsTr("打开日志…")
                    iconName: "folder"
                    enabled: !archive.loading && !archive.logController.exporting
                    onClicked: root.openFileDialog()
                }
                AppButton {
                    objectName: "btn_communicationlog_archive_openpart"
                    text: qsTr("分段打开分卷…")
                    enabled: !archive.loading && !archive.logController.exporting
                    onClicked: partDialog.open()
                }
                BusyIndicator { running: archive.loading; visible: running; Layout.preferredWidth: 28; Layout.preferredHeight: 28 }
                Label {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: archive.loading ? qsTr("正在后台读取日志…") : archive.summary || qsTr("打开导出的 JSON、JSONL 分卷或录制目录中的 session.json")
                    elide: Text.ElideRight
                    color: Theme.primaryText
                    ToolTip.visible: sourceHover.hovered && archive.sourcePath.length > 0
                    ToolTip.text: archive.sourcePath
                    HoverHandler { id: sourceHover }
                }
                AppButton {
                    text: qsTr("来源与范围")
                    enabled: archive.sourcePath.length > 0
                    onClicked: contextDialog.open()
                }
            }
            Label {
                objectName: "lbl_communicationlog_archive_error"
                Layout.fillWidth: true
                visible: archive.errorMessage.length > 0
                text: archive.errorMessage
                color: Theme.danger
                wrapMode: Text.Wrap
            }
            Label {
                objectName: "lbl_communicationlog_archive_evidence"
                Layout.fillWidth: true
                text: archive.sourcePath.length > 0 ? archive.evidenceSummary
                    : qsTr("离线查看独立于在线通信。")
                color: Theme.secondaryText
                wrapMode: Text.Wrap
            }
            RowLayout {
                visible: archive.partPage
                AppButton {
                    objectName: "btn_communicationlog_archive_previouspage"
                    text: qsTr("上一段")
                    enabled: !archive.loading && archive.hasPreviousPage
                    onClicked: archive.previousPage()
                }
                Label { text: qsTr("第 %1 段").arg(archive.pageNumber); color: Theme.primaryText }
                AppButton {
                    objectName: "btn_communicationlog_archive_nextpage"
                    text: qsTr("下一段")
                    enabled: !archive.loading && archive.hasNextPage
                    onClicked: archive.nextPage()
                }
            }
            CommunicationLogPanel {
                id: archivePanel
                objectName: "pnl_communicationlog_archive"
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 250
                // 离线查看整页铺满，没有可压缩的宿主高度，不提供整卡折叠。
                collapsible: false
                logController: archive.logController
                allowOfflineOpen: false
                enabled: !archive.loading
                detailsExpanded: true
                active: root.visible
                emptyFrameHint: archive.sourcePath.length > 0 ? qsTr("此文件未包含报文，或当前筛选没有匹配项。") : qsTr("尚未打开离线日志。")
            }
        }
    }
    AppDialog {
        id: contextDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(800, parent ? parent.width - 32 : 800)
        height: Math.min(600, parent ? parent.height - 32 : 600)
        title: qsTr("日志来源与保存范围")
        modal: true
        standardButtons: Dialog.Close
        contentItem: ScrollView {
            TextArea {
                readOnly: true
                selectByMouse: true
                wrapMode: TextEdit.WrapAnywhere
                text: archive.sourcePath + "\n\n" + archive.sourceContext
                color: Theme.primaryText
            }
        }
    }
}
