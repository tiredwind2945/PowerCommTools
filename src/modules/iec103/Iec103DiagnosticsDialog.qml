import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

AppDialog {
    id: root
    objectName: "dlg_103_link_diagnostics"
    title: qsTr("通信诊断")
    modal: true
    width: parent ? Math.min(620, parent.width - 32) : 620
    standardButtons: Dialog.Close

    required property var snapshot
    required property bool serialOpen

    function stateText(state, key) {
        if (state === "succeeded") {
            if (key === "serial") return serialOpen ? qsTr("已打开") : qsTr("曾打开")
            if (key === "polling") return qsTr("已收到应答")
            if (key === "interrogation") return qsTr("已收到结束报文")
            return qsTr("已完成")
        }
        if (state === "pending")
            return key === "serial" ? qsTr("正在打开") : qsTr("等待应答")
        if (state === "failed") return qsTr("未完成")
        if (state === "canceled") return qsTr("已取消")
        return qsTr("未开始")
    }

    contentItem: ColumnLayout {
        spacing: 12

        Label {
            Layout.fillWidth: true
            text: root.serialOpen ? qsTr("当前连接")
                : root.snapshot.serial === "idle" ? qsTr("尚未启动连接")
                : qsTr("串口未打开 · 显示最近一次连接记录")
            color: Theme.secondaryText
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.Wrap
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 10
            rowSpacing: 8
            Repeater {
                model: [
                    { key: "serial", title: qsTr("串口打开") },
                    { key: "handshake", title: qsTr("链路握手") },
                    { key: "polling", title: qsTr("数据轮询") },
                    { key: "interrogation", title: qsTr("总召") }
                ]
                Rectangle {
                    id: stageCard
                    required property var modelData
                    readonly property string stageState: root.snapshot[modelData.key] ?? "idle"
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Layout.preferredHeight: 56
                    radius: Theme.radiusSmall
                    color: Theme.surfaceMuted
                    border.color: Theme.border

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 8
                        spacing: 3
                        Label {
                            Layout.fillWidth: true
                            text: stageCard.modelData.title
                            color: Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: root.stateText(stageCard.stageState, stageCard.modelData.key)
                            color: stageCard.stageState === "failed" || stageCard.stageState === "pending" ? Theme.warning
                                : stageCard.stageState === "succeeded" && root.serialOpen ? Theme.success
                                : Theme.primaryText
                            font.pixelSize: Theme.fontBody
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }

        Label {
            objectName: "lbl_103_last_response"
            Layout.fillWidth: true
            text: qsTr("最近有效应答（本机时间）：%1").arg(root.snapshot.lastAcceptedResponse || "—")
            color: Theme.primaryText
            wrapMode: Text.Wrap
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 10
            rowSpacing: 6
            Repeater {
                model: [
                    { label: qsTr("超时"), value: root.snapshot.timeouts ?? 0 },
                    { label: qsTr("重试"), value: root.snapshot.retries ?? 0 },
                    { label: qsTr("校验失败"), value: root.snapshot.checksumFailures ?? 0 },
                    { label: qsTr("地址不匹配"), value: root.snapshot.addressMismatches ?? 0 }
                ]
                Label {
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: qsTr("%1：%2").arg(modelData.label).arg(modelData.value)
                    color: Theme.secondaryText
                    wrapMode: Text.Wrap
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: Theme.border
        }
        Label {
            objectName: "lbl_103_latest_issue"
            Layout.fillWidth: true
            readonly property string issue: root.snapshot.lastIssue ?? ""
            text: issue.length > 0 ? qsTr("最近异常记录：%1").arg(issue) : qsTr("暂无异常记录")
            color: issue.length > 0 ? Theme.warning : Theme.secondaryText
            wrapMode: Text.Wrap
        }
        Label {
            objectName: "lbl_103_address_mismatch"
            Layout.fillWidth: true
            readonly property string mismatch: root.snapshot.lastAddressMismatch ?? ""
            visible: mismatch.length > 0
            text: qsTr("最近收到的不匹配地址：%1").arg(mismatch)
            color: Theme.secondaryText
            wrapMode: Text.Wrap
        }
    }
}
