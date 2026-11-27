import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services
import PowerComm.IEC61850

AppDialog {
    id: dialog
    objectName: "dlg_61850_networkconfig"
    required property Iec61850ServerController controller
    required property string listenPortText

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(1080, parent ? parent.width - 56 : 1080)
    height: Math.min(680, parent ? parent.height - 40 : 680)
    modal: true
    closePolicy: controller.networkBusy ? Popup.NoAutoClose
                                        : Popup.CloseOnEscape
    title: qsTr("启动前网络配置")
    standardButtons: Dialog.NoButton

    Connections {
        target: controller
        function onNetworkConfigurationFinished(started) {
            if (started)
                dialog.close()
        }
    }

    header: Rectangle {
        implicitHeight: 76
        color: "transparent"
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 22
            anchors.rightMargin: 22
            spacing: 12
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 3
                Label {
                    text: qsTr("启动前网络配置")
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontHeading
                    font.weight: Font.Bold
                }
                Label {
                    text: qsTr("选择本机承载网卡，并确认要在本机模拟的 IED 服务地址")
                    color: Theme.mutedText
                    font.pixelSize: Theme.fontSmall
                }
            }
            Label { text: qsTr("每个 IED 最大连接数"); color: Theme.secondaryText }
            SpinBox {
                objectName: "spb_61850_server_maxconnections"
                from: 1; to: 64; value: controller.maxMmsConnections
                enabled: !controller.networkBusy
                onValueModified: controller.maxMmsConnections = value
            }
            Rectangle {
                visible: controller.dualNetworkAvailable
                Layout.preferredWidth: 156
                Layout.preferredHeight: 36
                radius: Theme.radiusSmall
                color: Theme.surfaceMuted
                border.color: Theme.border
                Row {
                    anchors.fill: parent
                    Repeater {
                        model: [qsTr("A 网"), qsTr("B 网")]
                        delegate: Rectangle {
                            required property int index
                            required property string modelData
                            width: 77
                            height: 34
                            anchors.verticalCenter: parent.verticalCenter
                            radius: Theme.radiusSmall
                            color: controller.useBNetwork === (index === 1)
                                   ? Theme.accent : "transparent"
                            activeFocusOnTab: true
                            Accessible.role: Accessible.RadioButton
                            Accessible.name: modelData
                            Accessible.checked: controller.useBNetwork === (index === 1)
                            border.width: activeFocus ? 2 : 0
                            border.color: Theme.accent
                            Label {
                                anchors.centerIn: parent
                                text: modelData
                                color: controller.useBNetwork === (index === 1)
                                       ? "white" : Theme.secondaryText
                                font.pixelSize: Theme.fontBody
                                font.weight: Font.DemiBold
                            }
                            TapHandler {
                                enabled: !controller.networkBusy
                                onTapped: controller.useBNetwork = index === 1
                            }
                            Keys.onSpacePressed: if (!controller.networkBusy)
                                controller.useBNetwork = index === 1
                            Keys.onReturnPressed: if (!controller.networkBusy)
                                controller.useBNetwork = index === 1
                        }
                    }
                }
            }
        }
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: Theme.divider
        }
    }

    contentItem: RowLayout {
        spacing: 14

        Panel {
            Layout.preferredWidth: 390
            Layout.fillHeight: true
            contentPadding: 0
            ColumnLayout {
                anchors.fill: parent
                spacing: 0
                RowLayout {
                    Layout.fillWidth: true
                    Layout.margins: 14
                    Label {
                        Layout.fillWidth: true
                        text: controller.useBNetwork ? qsTr("B 网承载网卡") : qsTr("A 网承载网卡")
                        color: Theme.primaryText
                        font.pixelSize: Theme.fontSection
                        font.weight: Font.Bold
                    }
                    AppButton {
                        text: qsTr("重新扫描")
                        iconName: "refresh"
                        compact: true
                        subtle: true
                        enabled: !controller.networkBusy
                        onClicked: controller.refreshNetworkAdapters()
                    }
                }
                Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.divider }
                ListView {
                    id: adapterList
                    objectName: "lsv_61850_networkadapters"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.margins: 10
                    clip: true
                    spacing: 7
                    model: controller.networkAdapterModel
                    ScrollBar.vertical: AppScrollBar {}
                    delegate: Rectangle {
                        id: adapterRow
                        required property int index
                        required property string displayName
                        required property string primaryAddress
                        required property string netmask
                        required property string stateText
                        required property bool up
                        width: adapterList.width
                        height: 68
                        radius: Theme.radiusSmall
                        color: controller.selectedNetworkAdapter === index
                               ? Theme.accentSoft : Theme.surfaceMuted
                        border.width: controller.selectedNetworkAdapter === index || activeFocus ? 2 : 1
                        border.color: activeFocus ? Theme.accentDark
                            : controller.selectedNetworkAdapter === index
                                      ? Theme.accent : Theme.border
                        activeFocusOnTab: true
                        Accessible.role: Accessible.RadioButton
                        Accessible.name: qsTr("%1，IPv4 %2，%3")
                            .arg(adapterRow.displayName)
                            .arg(adapterRow.primaryAddress || qsTr("未配置"))
                            .arg(adapterRow.stateText)
                        Accessible.checked: controller.selectedNetworkAdapter === index
                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 10
                            Rectangle {
                                Layout.preferredWidth: 34
                                Layout.preferredHeight: 34
                                radius: 17
                                color: adapterRow.up ? Theme.successSoft : Theme.surface
                                AppIcon {
                                    anchors.centerIn: parent
                                    name: "computer"
                                    iconSize: 18
                                    iconColor: adapterRow.up ? Theme.success : Theme.mutedText
                                }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 3
                                Label {
                                    Layout.fillWidth: true
                                    text: adapterRow.displayName
                                    color: Theme.primaryText
                                    font.pixelSize: Theme.fontBody
                                    font.weight: Font.DemiBold
                                    elide: Text.ElideRight
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: adapterRow.primaryAddress || qsTr("未配置 IPv4")
                                    color: Theme.secondaryText
                                    font.pixelSize: Theme.fontSmall
                                    elide: Text.ElideRight
                                }
                            }
                            Label {
                                text: adapterRow.stateText
                                color: adapterRow.up ? Theme.success : Theme.mutedText
                                font.pixelSize: Theme.fontSmall
                            }
                        }
                        TapHandler {
                            enabled: !controller.networkBusy
                            onTapped: controller.selectNetworkAdapter(adapterRow.index)
                        }
                        Keys.onSpacePressed: if (!controller.networkBusy)
                            controller.selectNetworkAdapter(adapterRow.index)
                        Keys.onReturnPressed: if (!controller.networkBusy)
                            controller.selectNetworkAdapter(adapterRow.index)
                    }
                    Label {
                        anchors.centerIn: parent
                        visible: adapterList.count === 0
                        text: qsTr("未发现物理网卡")
                        color: Theme.mutedText
                    }
                }
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 78
                    Layout.leftMargin: 10
                    Layout.rightMargin: 10
                    Layout.bottomMargin: 10
                    radius: Theme.radiusSmall
                    color: Theme.surfaceBlue
                    border.color: Theme.border
                    GridLayout {
                        anchors.fill: parent
                        anchors.margins: 10
                        columns: 2
                        columnSpacing: 10
                        rowSpacing: 5
                        Label { text: qsTr("本机主 IPv4"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                        Label { text: controller.selectedAdapterAddress || "—"; color: Theme.primaryText; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold }
                        Label { text: qsTr("子网掩码"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                        Label { text: controller.selectedAdapterNetmask || "—"; color: Theme.primaryText; font.pixelSize: Theme.fontSmall }
                    }
                }
            }
        }

        Panel {
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentPadding: 0
            ColumnLayout {
                anchors.fill: parent
                spacing: 0
                RowLayout {
                    Layout.fillWidth: true
                    Layout.margins: 14
                    Label {
                        Layout.fillWidth: true
                        text: controller.useBNetwork ? qsTr("B 网 IED 服务地址") : qsTr("A 网 IED 服务地址")
                        color: Theme.primaryText
                        font.pixelSize: Theme.fontSection
                        font.weight: Font.Bold
                    }
                    AppButton {
                        text: qsTr("全选")
                        compact: true
                        subtle: true
                        enabled: !controller.networkBusy
                        onClicked: controller.selectAllNetworkIeds(true)
                    }
                    AppButton {
                        text: qsTr("全不选")
                        compact: true
                        subtle: true
                        enabled: !controller.networkBusy
                        onClicked: controller.selectAllNetworkIeds(false)
                    }
                }
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: Theme.tableHeaderHeight
                    color: Theme.surfaceBlue
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        spacing: 8
                        Item { Layout.preferredWidth: 28 }
                        Label { Layout.preferredWidth: 126; text: qsTr("IED"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold }
                        Label { Layout.preferredWidth: 76; text: qsTr("访问点"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold }
                        Label { Layout.fillWidth: true; text: qsTr("SCD 服务地址"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold }
                        Label { Layout.preferredWidth: 64; text: qsTr("状态"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold }
                    }
                }
                ListView {
                    id: addressList
                    objectName: "lsv_61850_serviceaddresses"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: controller.networkIedModel
                    ScrollBar.vertical: AppScrollBar {}
                    delegate: Rectangle {
                        id: addressRow
                        required property int index
                        required property string iedName
                        required property string accessPoint
                        required property string serviceAddress
                        required property bool selected
                        required property bool available
                        required property string statusText
                        width: addressList.width
                        height: 43
                        color: index % 2 ? Theme.surfaceMuted : Theme.surface
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 8
                            AppCheckBox {
                                Layout.preferredWidth: 28
                                checked: addressRow.selected
                                enabled: addressRow.available && !controller.networkBusy
                                onToggled: controller.setNetworkIedSelected(addressRow.index, checked)
                            }
                            Label { Layout.preferredWidth: 126; text: addressRow.iedName; color: Theme.primaryText; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold; elide: Text.ElideRight }
                            Label { Layout.preferredWidth: 76; text: addressRow.accessPoint; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall; elide: Text.ElideRight }
                            Label { Layout.fillWidth: true; text: addressRow.serviceAddress; color: addressRow.available ? Theme.primaryText : Theme.danger; font.pixelSize: Theme.fontSmall; font.family: "Cascadia Mono"; elide: Text.ElideRight }
                            Label { Layout.preferredWidth: 64; text: addressRow.statusText; color: addressRow.available ? Theme.success : Theme.danger; font.pixelSize: Theme.fontSmall }
                        }
                        Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: Theme.divider }
                    }
                }
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 42
                    color: Theme.surfaceBlue
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        Label {
                            Layout.fillWidth: true
                            text: qsTr("已选择 %1 / %2 个服务地址").arg(controller.selectedNetworkIedCount).arg(controller.networkIedCount)
                            color: Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                        }
                        Label {
                            text: qsTr("将作为 /32 辅助 IP 添加")
                            color: Theme.accent
                            font.pixelSize: Theme.fontSmall
                        }
                    }
                }
            }
        }
    }

    footer: Rectangle {
        implicitHeight: 92
        color: "transparent"
        Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top; height: 1; color: Theme.divider }
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 20
            anchors.rightMargin: 20
            spacing: 10
            ColumnLayout {
                Layout.fillWidth: true
                // 底部只有一行提示的高度：错误文本必须能被压缩，否则会把右侧按钮挤出可视区。
                Layout.minimumWidth: 0
                spacing: 1
                Label {
                    id: footerHint
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    Layout.maximumHeight: 34
                    clip: true
                    text: controller.errorText ? controller.errorText
                        : controller.networkBusy ? controller.statusText
                        : qsTr("需要管理员权限；仅添加辅助 IP，不修改现有地址、DHCP、网关或 DNS")
                    color: controller.errorText ? Theme.danger
                        : controller.networkBusy ? Theme.orange : Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                    font.weight: Font.DemiBold
                    wrapMode: Text.WordWrap
                    ToolTip.visible: footerHintHover.hovered && controller.errorText.length > 0
                    ToolTip.delay: 400
                    ToolTip.text: controller.errorText
                    HoverHandler { id: footerHintHover }
                }
                AppCheckBox {
                    text: qsTr("停止服务时移除本次添加的辅助 IP")
                    checked: controller.cleanupNetworkOnStop
                    enabled: !controller.networkBusy
                    onToggled: controller.cleanupNetworkOnStop = checked
                }
            }
            AppButton {
                text: qsTr("取消")
                enabled: !controller.networkBusy
                onClicked: dialog.close()
            }
            AppButton {
                objectName: "btn_61850_applynetwork"
                text: controller.networkBusy ? controller.stateText : qsTr("设置网络并启动服务")
                iconName: "play"
                primary: true
                enabled: !controller.networkBusy && controller.selectedNetworkAdapter >= 0
                         && controller.selectedNetworkIedCount > 0
                onClicked: {
                    // 启动前检查不通过时用弹窗说明原因，底部提示区只留一行，不挤压按钮。
                    if (!controller.applyNetworkAndStart(dialog.listenPortText)) {
                        precheckFailedDialog.message = controller.errorText
                        precheckFailedDialog.open()
                    }
                }
            }
        }
    }

    AppDialog {
        id: precheckFailedDialog
        objectName: "dlg_61850_precheck_failed"
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: 480
        property string message
        title: qsTr("无法启动服务")
        modal: true
        standardButtons: Dialog.Ok
        contentItem: Label {
            text: precheckFailedDialog.message
            wrapMode: Text.WordWrap
            color: Theme.primaryText
        }
    }
}
