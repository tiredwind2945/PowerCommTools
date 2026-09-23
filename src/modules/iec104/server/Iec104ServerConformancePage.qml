import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import PowerComm.Controls
import PowerComm.Services
import PowerComm.IEC104

Item {
    id: root

    readonly property alias controller: controller
    property bool listenExpanded: true
    property bool closePending: false
    property bool submitted: false
    property int selectedTypeId: 1
    property int selectedLinkCaseId: -2
    property string capabilitySearch: ""
    readonly property var selectedType: allTypes.find(item => item.typeId === selectedTypeId)
    readonly property string selectedTypeCode: selectedType ? selectedType.code : ""
    readonly property var selectedCase: {
        controller.conformanceMatrix.cases
        return controller.conformanceMatrix.caseFor(selectedTypeId)
    }
    readonly property bool linkFaultRunning: controller.conformanceMatrix.currentCase.group === "link"
        && controller.conformanceMatrix.currentCase.status === "running"
    readonly property var displayedCase: linkFaultRunning
        ? controller.conformanceMatrix.currentCase : selectedCase
    readonly property bool laboratoryActive: controller.activeClientCount > 0
    signal closeReady()

    property url testFile: ""
    readonly property var monitoringTypes: [
        {typeId: 1, code: "M_SP_NA_1", name: qsTr("单点信息")},
        {typeId: 3, code: "M_DP_NA_1", name: qsTr("双点信息")},
        {typeId: 5, code: "M_ST_NA_1", name: qsTr("步位置信息")},
        {typeId: 7, code: "M_BO_NA_1", name: qsTr("32 位串")},
        {typeId: 9, code: "M_ME_NA_1", name: qsTr("归一化值")},
        {typeId: 11, code: "M_ME_NB_1", name: qsTr("标度化值")},
        {typeId: 13, code: "M_ME_NC_1", name: qsTr("短浮点数")},
        {typeId: 15, code: "M_IT_NA_1", name: qsTr("累计量")},
        {typeId: 20, code: "M_PS_NA_1", name: qsTr("带变位检出的成组单点")},
        {typeId: 21, code: "M_ME_ND_1", name: qsTr("不带品质的归一化值")},
        {typeId: 30, code: "M_SP_TB_1", name: qsTr("带 CP56Time2a 单点")},
        {typeId: 31, code: "M_DP_TB_1", name: qsTr("带 CP56Time2a 双点")}
    ]
    readonly property var allTypes: monitoringTypes.concat([
        {typeId: 45, code: "C_SC_NA_1", name: qsTr("单点遥控")},
        {typeId: 46, code: "C_DC_NA_1", name: qsTr("双点遥控")},
        {typeId: 47, code: "C_RC_NA_1", name: qsTr("步调节命令")},
        {typeId: 48, code: "C_SE_NA_1", name: qsTr("归一化值遥调")},
        {typeId: 49, code: "C_SE_NB_1", name: qsTr("标度化值遥调")},
        {typeId: 50, code: "C_SE_NC_1", name: qsTr("短浮点遥调")},
        {typeId: 51, code: "C_BO_NA_1", name: qsTr("32 位串命令")},
        {typeId: 58, code: "C_SC_TA_1", name: qsTr("带时标单点遥控")},
        {typeId: 59, code: "C_DC_TA_1", name: qsTr("带时标双点遥控")},
        {typeId: 60, code: "C_RC_TA_1", name: qsTr("带时标步调节")},
        {typeId: 61, code: "C_SE_TA_1", name: qsTr("带时标归一化遥调")},
        {typeId: 62, code: "C_SE_TB_1", name: qsTr("带时标标度化遥调")},
        {typeId: 63, code: "C_SE_TC_1", name: qsTr("带时标短浮点遥调")},
        {typeId: 64, code: "C_BO_TA_1", name: qsTr("带时标 32 位串命令")},
        {typeId: 70, code: "M_EI_NA_1", name: qsTr("初始化结束")},
        {typeId: 100, code: "C_IC_NA_1", name: qsTr("总召唤")},
        {typeId: 101, code: "C_CI_NA_1", name: qsTr("电能脉冲召唤")},
        {typeId: 102, code: "C_RD_NA_1", name: qsTr("读命令")},
        {typeId: 103, code: "C_CS_NA_1", name: qsTr("时钟同步")},
        {typeId: 105, code: "C_RP_NA_1", name: qsTr("复位进程")},
        {typeId: 107, code: "C_TS_TA_1", name: qsTr("带时标测试命令")},
        {typeId: 110, code: "P_ME_NA_1", name: qsTr("归一化参数")},
        {typeId: 111, code: "P_ME_NB_1", name: qsTr("标度化参数")},
        {typeId: 112, code: "P_ME_NC_1", name: qsTr("短浮点参数")},
        {typeId: 113, code: "P_AC_NA_1", name: qsTr("参数激活")},
        {typeId: 120, code: "F_FR_NA_1", name: qsTr("文件准备就绪")},
        {typeId: 121, code: "F_SR_NA_1", name: qsTr("节准备就绪")},
        {typeId: 122, code: "F_SC_NA_1", name: qsTr("目录/文件/节召唤")},
        {typeId: 123, code: "F_LS_NA_1", name: qsTr("最后的节/段")},
        {typeId: 124, code: "F_AF_NA_1", name: qsTr("文件/节确认")},
        {typeId: 125, code: "F_SG_NA_1", name: qsTr("文件段")},
        {typeId: 126, code: "F_DR_TA_1", name: qsTr("文件目录")},
        {typeId: 127, code: "F_SC_NB_1", name: qsTr("请求日志文件")}
    ])
    readonly property var capabilityGroups: [
        {key: "signalling", name: qsTr("遥信"), description: qsTr("单点、双点与时标状态"), types: [1, 3, 20, 30, 31]},
        {key: "measurement", name: qsTr("遥测"), description: qsTr("归一化、标度化与短浮点量"), types: [9, 11, 13, 21]},
        {key: "state", name: qsTr("状态量/位串"), description: qsTr("步位置与 32 位串"), types: [5, 7]},
        {key: "counter", name: qsTr("累计量/遥脉"), description: qsTr("累计量和电能脉冲数据"), types: [15]},
        {key: "control", name: qsTr("遥控 / 遥调"), description: qsTr("完整命令族、直控/SBO、时标与反馈"), types: [45, 46, 47, 48, 49, 50, 51, 58, 59, 60, 61, 62, 63, 64]},
        {key: "system", name: qsTr("系统命令"), description: qsTr("初始化、召唤、校时与测试"), types: [70, 100, 101, 102, 103, 105, 107]},
        {key: "parameter", name: qsTr("参数命令"), description: qsTr("参数读写与激活"), types: [110, 111, 112, 113]},
        {key: "file", name: qsTr("文件传输"), description: qsTr("目录、文件与节段传输"), types: [120, 121, 122, 123, 124, 125, 126, 127]}
    ]
    property var expandedCapabilityGroups: ({"signalling": true})
    readonly property bool selectedMonitoring:
        monitoringTypes.some(item => item.typeId === selectedTypeId)
    readonly property bool selectedCommand: (selectedTypeId >= 45 && selectedTypeId <= 51)
        || (selectedTypeId >= 58 && selectedTypeId <= 64)

    function capabilityMatches(item) {
        if (capabilitySearch.length === 0)
            return true
        return (item.typeId + " " + item.code + " " + item.name).toLowerCase().indexOf(capabilitySearch) >= 0
    }

    function capabilityGroupItems(group) {
        return allTypes.filter(item => group.types.indexOf(item.typeId) >= 0)
    }

    function capabilityGroupNameMatches(group) {
        return capabilitySearch.length > 0
            && group.name.toLowerCase().indexOf(capabilitySearch) >= 0
    }

    function filteredCapabilityGroupItems(group) {
        const items = capabilityGroupItems(group)
        if (capabilitySearch.length === 0 || capabilityGroupNameMatches(group))
            return items
        return items.filter(item => capabilityMatches(item))
    }

    function capabilityGroupVisible(group) {
        return capabilitySearch.length === 0
            || capabilityGroupNameMatches(group)
            || filteredCapabilityGroupItems(group).length > 0
    }

    function capabilityGroupExpanded(group) {
        return capabilitySearch.length > 0 && capabilityGroupVisible(group)
            || expandedCapabilityGroups[group.key] === true
    }

    function setCapabilityGroupExpanded(key, expanded) {
        const states = Object.assign({}, expandedCapabilityGroups)
        states[key] = expanded
        expandedCapabilityGroups = states
    }

    function toggleCapabilityGroup(key) {
        if (capabilitySearch.length > 0)
            return
        setCapabilityGroupExpanded(key, expandedCapabilityGroups[key] !== true)
    }

    function capabilityDirection(item) {
        if (item.code.indexOf("M_") === 0)
            return qsTr("上送")
        if (item.code.indexOf("F_") === 0)
            return qsTr("文件")
        return qsTr("下发")
    }

    function expandSelectedCapabilityGroup() {
        const group = capabilityGroups.find(entry => entry.types.indexOf(selectedTypeId) >= 0)
        if (group)
            setCapabilityGroupExpanded(group.key, true)
    }

    onSelectedTypeIdChanged: expandSelectedCapabilityGroup()

    function startListening() {
        // applyAdvancedSettings 会发出 configurationChanged；先快照用户输入，
        // 避免仍保留绑定的字段在同一调用栈内回填旧端口。
        const address = listenAddressField.text
        const port = portField.text
        const commonAddress = Number(commonAddressField.text)
        const settingsError = controller.applyAdvancedSettings(
            address, commonAddress)
        if (settingsError.length > 0)
            return
        if (!controller.configureConformance(root.testFile, fileIoa.text, fileNumber.value))
            return
        if (root.selectedMonitoring && !controller.applyManualTestData(dataEditor.options, false))
            return
        if (root.selectedCommand
                && !controller.configureConformanceCommandOptions(dataEditor.options))
            return
        submitted = false
        root.armCase()
        controller.start(port, "1")
    }

    function caseConfiguration() {
        const options = root.selectedMonitoring || root.selectedCommand
            ? Object.assign({}, dataEditor.options) : {}
        options.commonAddress = Number(commonAddressField.text)
        options.listenAddress = listenAddressField.text
        options.listenPort = Number(portField.text)
        options.file = root.testFile.toString()
        return options
    }

    function armCase() {
        return controller.conformanceMatrix.beginCase(root.selectedTypeId, root.caseConfiguration())
    }

    function verdictText(status) {
        switch (status) {
        case "running": return qsTr("判定中")
        case "local_pass": return qsTr("本地通过")
        case "fail": return qsTr("失败")
        case "needs_review": return qsTr("待外部判定")
        case "incomplete": return qsTr("证据不足")
        default: return qsTr("未运行")
        }
    }

    function submitTestData() {
        submitted = false
        root.armCase()
        controller.applyManualTestData(dataEditor.options, true)
    }

    function requestClose() {
        if (!controller.running && !controller.busy)
            return true
        closePending = true
        controller.stop()
        return false
    }

    Iec104ServerController {
        id: controller
        objectName: "ctl_104test_server"
    }

    Connections {
        target: controller
        function onManualTestSubmissionFinished(success) { root.submitted = success }
        function onActiveClientCountChanged() {
            root.submitted = false
            if (controller.activeClientCount > 0)
                root.listenExpanded = false
        }
        function onStateChanged() {
            if (!controller.running) root.submitted = false
            if (!controller.running && !controller.busy)
                root.listenExpanded = true
            if (root.closePending && !controller.running && !controller.busy)
                root.closeReady()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 10

        Panel {
            id: listeningPanel
            objectName: "pnl_104test_listening"
            Layout.fillWidth: true
            Layout.preferredHeight: root.laboratoryActive && !root.listenExpanded ? 56 : 166
            contentPadding: 12

            Behavior on Layout.preferredHeight { NumberAnimation { duration: 160 } }

            RowLayout {
                anchors.fill: parent
                visible: root.laboratoryActive && !root.listenExpanded
                spacing: 12

                Rectangle {
                    Layout.preferredWidth: 9
                    Layout.preferredHeight: 9
                    radius: 5
                    color: Theme.success
                }
                Label {
                    text: qsTr("监听中")
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontSection
                    font.weight: Font.Bold
                }
                Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: 22; color: Theme.divider }
                Label { text: qsTr("实验室主站已进入传输状态"); color: Theme.successText }
                Label {
                    text: "%1:%2 · CA %3".arg(controller.listenAddress)
                        .arg(controller.listenPort).arg(controller.commonAddress)
                    color: Theme.secondaryText
                    font.family: "Consolas"
                }
                Item { Layout.fillWidth: true }
                AppButton {
                    objectName: "btn_104test_listen_expand"
                    text: qsTr("展开详情")
                    iconName: "chevron"
                    compact: true
                    onClicked: root.listenExpanded = true
                }
            }

            ColumnLayout {
                anchors.fill: parent
                visible: !root.laboratoryActive || root.listenExpanded
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    Label {
                        text: qsTr("受检监听")
                        color: Theme.primaryText
                        font.pixelSize: Theme.fontSection
                        font.weight: Font.Bold
                    }
                    Iec104StatusPill {
                        label: controller.busy ? controller.stateText
                            : root.laboratoryActive ? qsTr("实验室已连接")
                            : controller.running ? qsTr("等待实验室连接") : qsTr("未开始监听")
                        dotColor: root.laboratoryActive ? Theme.success
                            : controller.running ? Theme.warning : Theme.mutedText
                        labelColor: root.laboratoryActive ? Theme.successText : Theme.secondaryText
                        fillColor: root.laboratoryActive ? Theme.successSoft : Theme.surfaceMuted
                        borderColor: root.laboratoryActive ? Theme.successBorder : Theme.border
                    }
                    Label {
                        visible: controller.clientCount > 0
                        text: controller.activeClientCount > 0
                            ? qsTr("传输会话 %1").arg(controller.activeClientCount)
                            : qsTr("已建链，等待 STARTDT")
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                    }
                    Item { Layout.fillWidth: true }
                    AppButton {
                        visible: root.laboratoryActive
                        text: qsTr("收起")
                        compact: true
                        onClicked: root.listenExpanded = false
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    ColumnLayout {
                        spacing: 3
                        Label { text: qsTr("监听地址"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                        AppTextField {
                            id: listenAddressField
                            objectName: "le_104test_address"
                            Layout.preferredWidth: 154
                            text: controller.listenAddress
                            enabled: !controller.running && !controller.busy
                        }
                    }
                    ColumnLayout {
                        spacing: 3
                        Label { text: qsTr("端口"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                        AppTextField {
                            id: portField
                            objectName: "le_104test_port"
                            Layout.preferredWidth: 88
                            text: String(controller.listenPort)
                            enabled: !controller.running && !controller.busy
                            validator: IntValidator { bottom: 1; top: 65535 }
                        }
                    }
                    ColumnLayout {
                        spacing: 3
                        Label { text: qsTr("公共地址 CA"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                        AppTextField {
                            id: commonAddressField
                            objectName: "le_104test_ca"
                            Layout.preferredWidth: 88
                            text: String(controller.commonAddress)
                            enabled: !controller.running && !controller.busy
                            validator: IntValidator { bottom: 0; top: 65535 }
                        }
                    }
                    ColumnLayout {
                        spacing: 3
                        Label { text: qsTr("规约"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                        AppTextField {
                            Layout.preferredWidth: 188
                            text: "DL/T 634.5104"
                            readOnly: true
                        }
                    }
                    Item { Layout.fillWidth: true }
                    AppButton {
                        objectName: "btn_104test_listen"
                        Layout.alignment: Qt.AlignBottom
                        Layout.preferredWidth: 116
                        primary: !controller.running
                        dangerAction: controller.running
                        text: controller.busy ? controller.stateText
                            : controller.running ? qsTr("停止监听") : qsTr("开始监听")
                        enabled: !controller.busy && (controller.running
                            || (!root.selectedMonitoring && !root.selectedCommand)
                            || dataEditor.valid)
                        onClicked: controller.running ? controller.stop() : root.startListening()
                    }
                }
                Label {
                    Layout.fillWidth: true
                    visible: controller.errorText.length > 0
                    text: controller.errorText
                    color: Theme.danger
                    font.pixelSize: Theme.fontSmall
                    elide: Text.ElideRight
                }
            }
        }

        Panel {
            objectName: "pnl_104test_link_fault"
            Layout.fillWidth: true
            Layout.preferredHeight: 78
            contentPadding: 10
            RowLayout {
                anchors.fill: parent
                spacing: 10
                ColumnLayout {
                    Layout.fillWidth: true
                    Label {
                        text: qsTr("可控异常链路")
                        color: Theme.primaryText
                        font.bold: true
                    }
                    Label {
                        Layout.fillWidth: true
                        text: controller.conformanceMatrix.currentCase.group === "link"
                            ? controller.conformanceMatrix.currentCase.caseId + " · "
                                + root.verdictText(controller.conformanceMatrix.currentCase.status)
                                + " · " + controller.conformanceMatrix.currentCase.reason
                            : qsTr("仅断开当前单一会话；服务端继续监听。重连由实验室主站发起。")
                        color: Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                        elide: Text.ElideRight
                    }
                }
                Label { text: qsTr("时限"); color: Theme.secondaryText }
                SpinBox {
                    id: linkTimeoutSeconds
                    objectName: "spb_104test_link_timeout"
                    from: 1; to: 60; value: 10
                    enabled: !root.linkFaultRunning
                    Layout.preferredWidth: 76
                }
                Label { text: qsTr("秒"); color: Theme.secondaryText }
                AppButton {
                    objectName: "btn_104test_link_before_start"
                    text: qsTr("STARTDT 前断链")
                    compact: true
                    primary: root.selectedLinkCaseId === -1
                    enabled: controller.running && controller.clientCount === 1
                        && controller.activeClientCount === 0 && !controller.sending
                        && !root.linkFaultRunning
                    onClicked: {
                        root.selectedLinkCaseId = -1
                        controller.triggerConformanceLinkFault(-1, linkTimeoutSeconds.value)
                    }
                }
                AppButton {
                    objectName: "btn_104test_link_reconnect"
                    text: qsTr("断链并验证重连")
                    compact: true
                    primary: root.selectedLinkCaseId === -2
                    enabled: controller.running && controller.activeClientCount === 1
                        && !controller.sending && !root.linkFaultRunning
                    onClicked: {
                        root.selectedLinkCaseId = -2
                        controller.triggerConformanceLinkFault(-2, linkTimeoutSeconds.value)
                    }
                }
            }
        }

        SplitView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            orientation: Qt.Vertical
            handle: Rectangle { implicitHeight: 8; color: Theme.divider }
            RowLayout {
                SplitView.fillWidth: true
                SplitView.preferredHeight: 450
                SplitView.minimumHeight: 280
                spacing: 10
                Panel {
                    Layout.preferredWidth: 320
                    Layout.minimumWidth: 280
                    Layout.fillHeight: true
                    contentPadding: 12
                    ColumnLayout {
                        anchors.fill: parent
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: qsTr("测试目录")
                                color: Theme.primaryText
                                font.bold: true
                            }
                            AppButton {
                                objectName: "btn_104test_matrix"
                                text: qsTr("用例矩阵")
                                compact: true
                                onClicked: matrixDialog.open()
                            }
                            Rectangle {
                                Layout.preferredWidth: 64
                                Layout.preferredHeight: 22
                                radius: 11
                                color: Theme.successSoft
                                border.width: 1
                                border.color: Theme.successBorder
                                Label {
                                    anchors.centerIn: parent
                                    text: root.allTypes.length + " 项覆盖"
                                    color: Theme.successText
                                    font.pixelSize: Theme.fontSmall
                                    font.weight: Font.DemiBold
                                }
                            }
                        }
                        AppTextField {
                            objectName: "le_104test_capability_search"
                            Layout.fillWidth: true
                            placeholderText: qsTr("搜索 Type ID、名称或分组")
                            onTextChanged: root.capabilitySearch = text.toLowerCase()
                        }
                        ScrollView {
                            Layout.fillWidth: true; Layout.fillHeight: true
                            contentWidth: availableWidth; clip: true
                            ColumnLayout {
                                width: parent.width
                                spacing: 2
                                Repeater {
                                    model: root.capabilityGroups
                                    delegate: ColumnLayout {
                                        id: capabilityGroup
                                        required property int index
                                        required property var modelData
                                        Layout.fillWidth: true
                                        Layout.topMargin: index === 0 ? 0 : 3
                                        spacing: 1
                                        visible: root.capabilityGroupVisible(modelData)

                                        Button {
                                            id: capabilityGroupButton
                                            objectName: "btn_104test_group_" + capabilityGroup.modelData.key
                                            Layout.fillWidth: true
                                            implicitHeight: 48
                                            hoverEnabled: true
                                            leftPadding: 10
                                            rightPadding: 10
                                            readonly property bool groupExpanded:
                                                root.capabilityGroupExpanded(capabilityGroup.modelData)
                                            Accessible.name: capabilityGroup.modelData.name
                                                + " " + capabilityGroup.modelData.description

                                            background: Rectangle {
                                                radius: Theme.radiusSmall
                                                color: capabilityGroupButton.down ? Theme.accentSoft
                                                    : capabilityGroupButton.hovered ? Theme.surfaceBlue
                                                    : capabilityGroupButton.groupExpanded ? Theme.surfaceMuted
                                                    : "transparent"
                                                border.width: capabilityGroupButton.visualFocus ? 1 : 0
                                                border.color: Theme.accent
                                            }

                                            contentItem: RowLayout {
                                                spacing: 8
                                                ModernIcon {
                                                    Layout.preferredWidth: 16
                                                    name: "chevron"
                                                    rotation: capabilityGroupButton.groupExpanded ? 90 : 0
                                                    iconSize: 12
                                                    iconColor: capabilityGroupButton.groupExpanded
                                                        ? Theme.accent : Theme.mutedText
                                                }
                                                ColumnLayout {
                                                    Layout.fillWidth: true
                                                    spacing: 1
                                                    Label {
                                                        Layout.fillWidth: true
                                                        text: capabilityGroup.modelData.name
                                                        color: Theme.primaryText
                                                        font.pixelSize: Theme.fontBody
                                                        font.weight: Font.DemiBold
                                                        elide: Text.ElideRight
                                                    }
                                                    Label {
                                                        Layout.fillWidth: true
                                                        text: capabilityGroup.modelData.description
                                                        color: Theme.secondaryText
                                                        font.pixelSize: Theme.fontSmall
                                                        elide: Text.ElideRight
                                                    }
                                                }
                                                Rectangle {
                                                    Layout.preferredWidth: 28
                                                    Layout.preferredHeight: 20
                                                    radius: 10
                                                    color: capabilityGroupButton.groupExpanded
                                                        ? Theme.accentSoft : Theme.surfaceBlue
                                                    Label {
                                                        anchors.centerIn: parent
                                                        text: root.capabilityGroupItems(
                                                            capabilityGroup.modelData).length
                                                        color: capabilityGroupButton.groupExpanded
                                                            ? Theme.accentDark : Theme.mutedText
                                                        font.pixelSize: Theme.fontSmall
                                                        font.weight: Font.DemiBold
                                                    }
                                                }
                                            }

                                            onClicked: root.toggleCapabilityGroup(capabilityGroup.modelData.key)
                                            Keys.onRightPressed:
                                                root.setCapabilityGroupExpanded(capabilityGroup.modelData.key, true)
                                            Keys.onLeftPressed:
                                                root.setCapabilityGroupExpanded(capabilityGroup.modelData.key, false)
                                        }

                                        Repeater {
                                            model: capabilityGroupButton.groupExpanded
                                                ? root.filteredCapabilityGroupItems(capabilityGroup.modelData) : []
                                            delegate: Button {
                                                id: capabilityTypeButton
                                                required property var modelData
                                                objectName: "btn_104test_type_" + modelData.typeId
                                                Layout.fillWidth: true
                                                Layout.leftMargin: 14
                                                implicitHeight: 42
                                                hoverEnabled: true
                                                leftPadding: 8
                                                rightPadding: 8
                                                readonly property bool selected:
                                                    root.selectedTypeId === modelData.typeId
                                                readonly property string directionKind:
                                                    modelData.code.indexOf("M_") === 0
                                                        ? "upload"
                                                        : modelData.code.indexOf("F_") === 0
                                                            ? "file" : "download"
                                                readonly property string direction:
                                                    root.capabilityDirection(modelData)
                                                Accessible.name: modelData.code + " " + modelData.name
                                                    + " " + direction
                                                ToolTip.visible: hovered
                                                ToolTip.text: modelData.typeId + " · "
                                                    + modelData.code + " · " + modelData.name

                                                background: Rectangle {
                                                    radius: Theme.radiusSmall
                                                    color: capabilityTypeButton.down ? Theme.accentSoft
                                                        : capabilityTypeButton.selected ? Theme.accentSoft
                                                        : capabilityTypeButton.hovered ? Theme.surfaceBlue
                                                        : "transparent"
                                                    border.width: capabilityTypeButton.visualFocus ? 1 : 0
                                                    border.color: Theme.accent
                                                    Rectangle {
                                                        width: 3
                                                        height: 18
                                                        radius: 2
                                                        anchors.left: parent.left
                                                        anchors.leftMargin: 3
                                                        anchors.verticalCenter: parent.verticalCenter
                                                        color: Theme.accent
                                                        visible: capabilityTypeButton.selected
                                                    }
                                                }

                                                contentItem: RowLayout {
                                                    spacing: 7
                                                    Label {
                                                        Layout.preferredWidth: 24
                                                        horizontalAlignment: Text.AlignRight
                                                        text: capabilityTypeButton.modelData.typeId
                                                        color: capabilityTypeButton.selected
                                                            ? Theme.accentDark : Theme.mutedText
                                                        font.pixelSize: Theme.fontSmall
                                                        font.weight: Font.DemiBold
                                                    }
                                                    ColumnLayout {
                                                        Layout.fillWidth: true
                                                        spacing: 0
                                                        Label {
                                                            Layout.fillWidth: true
                                                            text: capabilityTypeButton.modelData.code
                                                            color: capabilityTypeButton.selected
                                                                ? Theme.accentDark : Theme.primaryText
                                                            font.pixelSize: Theme.fontSmall
                                                            font.weight: Font.DemiBold
                                                            elide: Text.ElideRight
                                                        }
                                                        Label {
                                                            Layout.fillWidth: true
                                                            text: capabilityTypeButton.modelData.name
                                                            color: capabilityTypeButton.selected
                                                                ? Theme.accentDark : Theme.secondaryText
                                                            font.pixelSize: Theme.fontSmall
                                                            elide: Text.ElideRight
                                                        }
                                                    }
                                                    Rectangle {
                                                        Layout.preferredWidth: 38
                                                        Layout.preferredHeight: 20
                                                        radius: 10
                                                        color: capabilityTypeButton.directionKind === "upload"
                                                            ? Theme.successSoft
                                                            : capabilityTypeButton.directionKind === "file"
                                                                ? Theme.warningSoft : Theme.accentSoft
                                                        Label {
                                                            anchors.centerIn: parent
                                                            text: capabilityTypeButton.direction
                                                            color: capabilityTypeButton.directionKind === "upload"
                                                                ? Theme.successText
                                                                : capabilityTypeButton.directionKind === "file"
                                                                    ? Theme.warningText : Theme.accentDark
                                                            font.pixelSize: Theme.fontSmall
                                                            font.weight: Font.DemiBold
                                                        }
                                                    }
                                                }

                                                onClicked: root.selectedTypeId = modelData.typeId
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 24
                            spacing: 8
                            Label {
                                text: qsTr("目录覆盖")
                                color: Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 4
                                radius: 2
                                color: Theme.surfaceMuted
                                Rectangle {
                                    anchors.fill: parent
                                    radius: parent.radius
                                    color: Theme.success
                                }
                            }
                            Label {
                                text: root.allTypes.length + " / " + root.allTypes.length
                                color: Theme.successText
                                font.pixelSize: Theme.fontSmall
                                font.weight: Font.DemiBold
                            }
                        }
                    }
                }
                Panel {
                    Layout.fillWidth: true; Layout.fillHeight: true
                    contentPadding: 14
                    ColumnLayout {
                        anchors.fill: parent
                        RowLayout {
                            Layout.fillWidth: true
                            Label { text: root.selectedTypeCode; color: Theme.primaryText; font.bold: true }
                            Label { text: root.selectedType ? root.selectedType.name : ""; color: Theme.secondaryText }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: controller.sending ? qsTr("提交中…") : root.submitted ? qsTr("已提交，待实验室判定")
                                    : root.laboratoryActive ? qsTr("链路已启动") : qsTr("等待实验室连接")
                                color: root.submitted ? Theme.successText : Theme.secondaryText
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                visible: controller.conformanceMatrix.currentCase.caseId !== undefined
                                text: qsTr("当前记录：") + (controller.conformanceMatrix.currentCase.code || "")
                                color: Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                            }
                            Label {
                                objectName: "lbl_104test_verdict"
                                text: qsTr("自动判定：") + root.verdictText(root.displayedCase.status)
                                color: root.displayedCase.status === "fail" ? Theme.danger
                                    : root.displayedCase.status === "local_pass" ? Theme.successText
                                    : Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                            }
                            Label {
                                Layout.fillWidth: true
                                text: root.displayedCase.reason || root.displayedCase.rule || ""
                                color: Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                                elide: Text.ElideRight
                            }
                            AppButton {
                                objectName: "btn_104test_arm_case"
                                text: qsTr("开始判定")
                                compact: true
                                enabled: controller.running && !controller.busy && !root.linkFaultRunning
                                    && (!root.selectedCommand || root.selectedTypeId === controller.conformanceMatrix.currentCase.typeId)
                                onClicked: root.armCase()
                            }
                            AppButton {
                                objectName: "btn_104test_export_evidence"
                                text: qsTr("导出证据包")
                                compact: true
                                enabled: controller.conformanceMatrix.currentCase.caseId !== undefined
                                onClicked: evidenceFolderDialog.open()
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: controller.conformanceMatrix.exportMessage.length > 0
                            text: controller.conformanceMatrix.exportMessage
                            color: Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                            elide: Text.ElideMiddle
                        }
                        ScrollView {
                            Layout.fillWidth: true; Layout.fillHeight: true
                            contentWidth: availableWidth; clip: true
                            ColumnLayout {
                                width: parent.width
                                spacing: 12
                                Iec104ConformanceDataEditor {
                                    id: dataEditor
                                    Layout.fillWidth: true
                                    visible: root.selectedMonitoring || root.selectedCommand
                                    typeId: visible ? root.selectedTypeId : 1
                                }
                                Label {
                                    Layout.fillWidth: true
                                    visible: !root.selectedMonitoring && !root.selectedCommand
                                    wrapMode: Text.Wrap
                                    color: Theme.bodyText
                                    text: root.selectedTypeId === 70 ? qsTr("主站 STARTDT 后自动上送初始化结束；模拟复位后再次上送。")
                                        : root.selectedTypeId === 100 ? qsTr("主站下发总召，服务端返回确认、已配置测试数据和结束。先在监视类型中配置数据源。")
                                        : root.selectedTypeId === 101 ? qsTr("先配置累计量（15）及电能组，主站下发电能召唤。支持分组、冻结、冻结并复位和复位。")
                                        : root.selectedTypeId === 102 ? qsTr("主站读取已配置 IOA，返回当前值；未知地址返回否定响应。")
                                        : root.selectedTypeId === 103 ? qsTr("主站下发时钟同步，服务端检查时标并应答；不修改操作系统时间。")
                                        : root.selectedTypeId === 105 ? qsTr("主站下发复位 QRP=1/2，清理在途过程并返回确认及初始化结束；保留配置和点值。")
                                        : root.selectedTypeId === 107 ? qsTr("主站下发带 CP56Time2a 的测试命令，检查地址、时标和传送原因后回显确认。")
                                        : root.selectedTypeId < 120 ? qsTr("主站下发参数并由服务端保存，支持归一化、标度化、短浮点参数及参数激活/撤销。详细参数和值记录在通信日志；非法参数否定确认。")
                                        : qsTr("选择一个本地文件作为被测端提供的文件。实验室主站可查询目录、选择/召唤文件、召唤节、接收段并确认；日志文件请求按文件修改时间匹配查询时间范围。")
                                }
                                Label {
                                    Layout.fillWidth: true
                                    visible: root.selectedCommand
                                    wrapMode: Text.Wrap
                                    color: Theme.bodyText
                                    text: qsTr("实验室主站向命令 IOA 下发所选命令。服务端校验类型、值、QU/QL、直控或预置流程及 CP56Time2a；执行成功后更新独立反馈 IOA，并以 COT=3 上送对应监视类型。")
                                }
                                Iec104ConformanceFeedbackStrip {
                                    Layout.fillWidth: true
                                    visible: root.selectedCommand
                                    controller: controller
                                    typeId: root.selectedTypeId
                                    commandIoa: dataEditor.options.ioa
                                    initialFeedbackIoa: dataEditor.options.feedbackIoa
                                    initialValue: dataEditor.options.value
                                    requireSelect: dataEditor.options.requireSelect
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    visible: root.selectedTypeId >= 120
                                    Label { text: qsTr("文件服务配置（停止监听后修改）"); color: Theme.primaryText }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        AppTextField {
                                            Layout.fillWidth: true
                                            text: root.testFile.toString(); readOnly: true
                                            placeholderText: qsTr("未选择文件：仅提供空目录")
                                        }
                                        AppButton {
                                            text: qsTr("选择文件")
                                            enabled: !controller.running && !controller.busy
                                            onClicked: testFileDialog.open()
                                        }
                                    }
                                    RowLayout {
                                        Label { text: "IOA"; color: Theme.secondaryText }
                                        AppTextField { id: fileIoa; objectName: "le_104test_file_ioa"; text: "1"; enabled: !controller.running && !controller.busy }
                                        Label { text: qsTr("文件编号"); color: Theme.secondaryText }
                                        SpinBox { id: fileNumber; from: 1; to: 255; value: 1; enabled: !controller.running && !controller.busy }
                                    }
                                    Label {
                                        Layout.fillWidth: true; wrapMode: Text.Wrap
                                        text: qsTr("文件大小 1 字节至 8 MiB，发送时每节最多 64 KiB；后台读取，不修改源文件。主站上传的文件保存在会话内存中，可再次下载；停止监听后清除。文件编号是协议编号。")
                                        color: Theme.secondaryText
                                    }
                                }
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            visible: root.selectedMonitoring
                            AppButton {
                                text: qsTr("配置总召/读取数据源")
                                compact: true
                                font.pixelSize: Theme.fontSmall
                                enabled: !controller.sending && !controller.busy
                                    && dataEditor.valid
                                onClicked: { root.submitted = false; controller.applyManualTestData(dataEditor.options, false) }
                            }
                            Item { Layout.fillWidth: true }
                            AppButton {
                                objectName: "btn_104test_submit"
                                text: controller.sending ? qsTr("上送中…") : qsTr("向实验室上送")
                                primary: true
                                compact: true
                                font.pixelSize: Theme.fontSmall
                                enabled: root.laboratoryActive && !controller.sending && !root.linkFaultRunning
                                    && dataEditor.valid
                                onClicked: root.submitTestData()
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            visible: [1, 3, 30, 31].indexOf(root.selectedTypeId) >= 0 || controller.cachedTestEventCount > 0
                            AppButton {
                                text: qsTr("缓存遥信事件")
                                compact: true
                                font.pixelSize: Theme.fontSmall
                                enabled: !controller.sending && [1, 3, 30, 31].indexOf(root.selectedTypeId) >= 0
                                onClicked: controller.cacheManualTestEvent(dataEditor.options)
                            }
                            AppButton {
                                text: qsTr("补送缓存 (%1)").arg(controller.cachedTestEventCount)
                                compact: true
                                font.pixelSize: Theme.fontSmall
                                enabled: root.laboratoryActive && !controller.sending && controller.cachedTestEventCount > 0
                                onClicked: controller.sendCachedTestEvents()
                            }
                            AppButton {
                                text: qsTr("清空缓存")
                                compact: true
                                font.pixelSize: Theme.fontSmall
                                enabled: !controller.sending && controller.cachedTestEventCount > 0
                                onClicked: controller.clearCachedTestEvents()
                            }
                        }
                        Label {
                            Layout.fillWidth: true; wrapMode: Text.Wrap
                            text: controller.errorText.length ? controller.errorText : controller.statusText
                            color: controller.errorText.length ? Theme.danger : Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                        }
                    }
                    Iec104ServerCommandDrawer {
                        anchors.top: parent.top
                        anchors.bottom: parent.bottom
                        controller: controller
                    }
                }
            }
            CommunicationLogPanel {
                objectName: "pnl_104test_communicationlog"
                SplitView.fillWidth: true
                SplitView.preferredHeight: 260
                SplitView.minimumHeight: 180
                logController: controller.logController
                detailsExpanded: false
                active: root.visible
            }
        }
    }
    FileDialog {
        id: testFileDialog
        title: qsTr("选择测试文件")
        onAccepted: root.testFile = selectedFile
    }
    FolderDialog {
        id: evidenceFolderDialog
        title: qsTr("选择证据包保存位置")
        onAccepted: controller.conformanceMatrix.exportEvidence(selectedFolder)
    }
    Dialog {
        id: matrixDialog
        title: qsTr("IEC 60870-5-104 用例矩阵")
        modal: true
        anchors.centerIn: parent
        width: Math.min(root.width - 32, 720)
        height: Math.min(root.height - 32, 620)
        standardButtons: Dialog.Close
        ScrollView {
            anchors.fill: parent
            contentWidth: availableWidth
            ColumnLayout {
                width: parent.width
                spacing: 4
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    text: qsTr("自动判定仅覆盖本地可观察行为；本地通过不代表实验室或对端验收通过。")
                    color: Theme.secondaryText
                }
                Repeater {
                    model: controller.conformanceMatrix.cases
                    delegate: Button {
                        required property var modelData
                        objectName: "btn_104test_case_" + modelData.typeId
                        Layout.fillWidth: true
                        implicitHeight: 60
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("前提：%1\n操作：%2\n判据：%3")
                            .arg(modelData.precondition).arg(modelData.stimulus).arg(modelData.rule)
                        contentItem: RowLayout {
                            spacing: 8
                            ColumnLayout {
                                Layout.preferredWidth: 150
                                Label { text: modelData.caseId; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                                Label { text: modelData.code; color: Theme.primaryText }
                            }
                            Label { text: modelData.rule; color: Theme.secondaryText; Layout.fillWidth: true; elide: Text.ElideRight }
                            Label { text: root.verdictText(modelData.status); color: modelData.status === "fail" ? Theme.danger : Theme.secondaryText }
                        }
                        onClicked: {
                            if (modelData.typeId > 0)
                                root.selectedTypeId = modelData.typeId
                            else
                                root.selectedLinkCaseId = modelData.typeId
                            matrixDialog.close()
                        }
                    }
                }
            }
        }
    }
}
