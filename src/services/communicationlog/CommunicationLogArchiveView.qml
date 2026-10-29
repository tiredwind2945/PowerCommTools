import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services

Item {
    id: root
    objectName: "page_communicationlog_archive"
    function openFileDialog() { fileDialog.open() }
    function openFile(url) { archive.openFile(url) }

    CommunicationLogArchiveController { id: archive; objectName: "archive_communicationlog" }
    FileDialog {
        id: fileDialog
        title: qsTr("打开离线通信日志")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("通信日志 (*.json *.jsonl)")]
        onAccepted: archive.openFile(selectedFile)
    }

    ColumnLayout {
        anchors.fill: parent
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
            BusyIndicator { running: archive.loading; visible: running; Layout.preferredWidth: 28; Layout.preferredHeight: 28 }
            Label {
                Layout.fillWidth: true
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
            Layout.fillWidth: true
            text: qsTr("离线查看独立于在线通信；文件中的省略、清空和录制错误请在“来源与范围”中核对。")
            color: Theme.secondaryText
            wrapMode: Text.Wrap
        }
        CommunicationLogPanel {
            objectName: "pnl_communicationlog_archive"
            Layout.fillWidth: true
            Layout.fillHeight: true
            logController: archive.logController
            allowOfflineOpen: false
            enabled: !archive.loading
            detailsExpanded: true
            active: root.visible
            emptyFrameHint: archive.sourcePath.length > 0 ? qsTr("此文件未包含报文，或当前筛选没有匹配项。") : qsTr("尚未打开离线日志。")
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
