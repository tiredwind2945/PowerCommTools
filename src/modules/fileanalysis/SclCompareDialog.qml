pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

AppDialog {
    id: root
    objectName: "dlg_scl_compare"
    title: qsTr("SCL 版本对比")
    modal: true
    footer: DialogButtonBox {
        padding: 12
        spacing: 8
        alignment: Qt.AlignRight
        background: Rectangle { color: "transparent" }
        AppButton {
            text: qsTr("关闭")
            DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
            onClicked: root.close()
        }
    }
    width: Math.min(1180, parent.width - 32)
    height: Math.min(720, parent.height - 32)
    anchors.centerIn: parent

    property var sources: []
    property var baseline: null
    property bool compared: false
    property string message: ""
    signal requestLocate(string url, string category, string path)

    function showSources(openedFiles, baselineIndex) {
        sources = openedFiles
        oldFile.currentIndex = baselineIndex
        newFile.currentIndex = openedFiles.length < 2 ? -1 : baselineIndex === 0 ? 1 : 0
        compared = false
        baseline = null
        message = ""
        open()
    }

    function beginComparison() {
        const left = sources[oldFile.currentIndex]
        const right = sources[newFile.currentIndex]
        if (!left || !right || left.url === right.url)
            return
        baseline = left.controller
        compared = baseline && baseline.compareWith(right.controller)
        message = compared ? "" : qsTr("无法开始比较，请确认两个 SCL 文件已载入且未在比较中。")
    }

    function follow(isOld, category, path) {
        const entry = sources[isOld ? oldFile.currentIndex : newFile.currentIndex]
        if (entry && path.length > 0)
            root.requestLocate(entry.url, category, path)
    }

    function reportLocationResult(found) {
        if (found)
            close()
        else
            message = qsTr("未能唯一定位该对象；请检查源模型。")
    }

    function statusTitle(status) {
        if (status === "added") return qsTr("新增")
        if (status === "removed") return qsTr("删除")
        if (status === "ambiguous") return qsTr("标识重复，未配对")
        return qsTr("变更")
    }

    function categoryTitle(category) {
        switch (category) {
        case "ied": return "IED"
        case "access": return qsTr("访问点")
        case "endpoint": return qsTr("通信地址")
        case "point": return qsTr("点位")
        case "dataset": return qsTr("数据集")
        case "report": return qsTr("报告控制块")
        default: return category
        }
    }

    contentItem: ColumnLayout {
        spacing: 12
        RowLayout {
            Layout.fillWidth: true
            Label { text: qsTr("旧版本") }
            AppComboBox {
                id: oldFile
                objectName: "cmb_scl_compare_old"
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                model: root.sources
                textRole: "label"
                onActivated: { root.compared = false; root.message = "" }
            }
            Label { text: qsTr("新版本") }
            AppComboBox {
                id: newFile
                objectName: "cmb_scl_compare_new"
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                model: root.sources
                textRole: "label"
                onActivated: { root.compared = false; root.message = "" }
            }
            AppButton {
                objectName: "btn_scl_compare_run"
                text: qsTr("比较")
                enabled: oldFile.currentIndex >= 0 && newFile.currentIndex >= 0
                         && oldFile.currentIndex !== newFile.currentIndex
                         && !(root.baseline && root.baseline.comparisonBusy)
                onClicked: root.beginComparison()
            }
        }
        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            color: Theme.secondaryText
            text: root.message.length ? root.message
                : root.sources.length < 2 ? qsTr("请先在文件浏览中打开两个 SCL 文件。比较不会修改原文件。")
                : !root.compared ? qsTr("选择旧版本和新版本后比较。文件以当前载入的内容为准。")
                : root.baseline.comparisonBusy ? qsTr("正在比较…")
                : list.count === 0 ? qsTr("在本工具的比较范围内未找到差异。")
                : qsTr("共 %1 项差异 · 左侧为旧版本，右侧为新版本").arg(list.count)
        }

        ListView {
            id: list
            objectName: "lsv_scl_compare_results"
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 6
            clip: true
            model: root.compared && root.baseline ? root.baseline.comparisonModel : null
            ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }

            delegate: Rectangle {
                id: row
                required property string category
                required property string difference
                required property string identity
                required property string oldValue
                required property string newValue
                required property string oldPath
                required property string newPath
                width: ListView.view.width - 12
                height: contents.implicitHeight + 20
                radius: Theme.radiusSmall
                color: Theme.surface
                border.color: Theme.border

                ColumnLayout {
                    id: contents
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 8
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WrapAnywhere
                        color: Theme.primaryText
                        font.bold: true
                        textFormat: Text.PlainText
                        text: root.statusTitle(row.difference) + " · " + root.categoryTitle(row.category)
                              + " · " + row.identity
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 14
                        Repeater {
                            model: [
                                { "old": true, "value": row.oldValue, "path": row.oldPath },
                                { "old": false, "value": row.newValue, "path": row.newPath }
                            ]
                            ColumnLayout {
                                id: versionCell
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                Layout.minimumWidth: 0
                                Layout.alignment: Qt.AlignTop
                                Label {
                                    Layout.fillWidth: true
                                    wrapMode: Text.WrapAnywhere
                                    color: Theme.secondaryText
                                    textFormat: Text.PlainText
                                    text: versionCell.modelData.value || "—"
                                }
                                AppButton {
                                    objectName: versionCell.modelData.old ? "btn_scl_compare_locate_old"
                                                                            : "btn_scl_compare_locate_new"
                                    text: versionCell.modelData.old ? qsTr("定位旧版本") : qsTr("定位新版本")
                                    compact: true
                                    enabled: versionCell.modelData.path.length > 0
                                    onClicked: root.follow(versionCell.modelData.old, row.category, versionCell.modelData.path)
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
