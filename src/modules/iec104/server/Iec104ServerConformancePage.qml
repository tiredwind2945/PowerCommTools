import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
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
    property string capabilitySearch: ""
    property bool monitoringCatalogExpanded: true
    property bool controlCatalogExpanded: false
    property bool fileCatalogExpanded: false
    readonly property var selectedType: monitoringTypes.find(item => item.typeId === selectedTypeId)
    readonly property string selectedTypeCode: selectedType ? selectedType.code : ""
    readonly property bool selectedStatusType: selectedTypeId === 1 || selectedTypeId === 30
    readonly property bool selectedDoublePoint: selectedTypeId === 3
    readonly property bool selectedMeasurementType:
        selectedTypeId === 9 || selectedTypeId === 11 || selectedTypeId === 13
    readonly property bool laboratoryActive: controller.activeClientCount > 0
    signal closeReady()

    readonly property var monitoringTypes: [
        { "typeId": 1, "code": "M_SP_NA_1", "name": qsTr("单点信息"), "supported": true },
        { "typeId": 3, "code": "M_DP_NA_1", "name": qsTr("双点信息"), "supported": true },
        { "typeId": 9, "code": "M_ME_NA_1", "name": qsTr("归一化值"), "supported": true },
        { "typeId": 11, "code": "M_ME_NB_1", "name": qsTr("标度化值"), "supported": true },
        { "typeId": 13, "code": "M_ME_NC_1", "name": qsTr("短浮点数"), "supported": true },
        { "typeId": 30, "code": "M_SP_TB_1", "name": qsTr("带 CP56Time2a 单点"), "supported": true }
    ]
    readonly property var statusMonitoringTypes: [
        monitoringTypes[0], monitoringTypes[1], monitoringTypes[5]
    ]
    readonly property var measurementMonitoringTypes: [
        monitoringTypes[2], monitoringTypes[3], monitoringTypes[4]
    ]

    function capabilityMatches(item) {
        if (capabilitySearch.length === 0)
            return true
        return (item.code + " " + item.name).toLowerCase().indexOf(capabilitySearch) >= 0
    }

    function matchingCapabilityCount(items) {
        return items.filter(item => capabilityMatches(item)).length
    }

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
        if (!controller.prepareManualTestPoint(
                selectedTypeId, Number(ioaField.text), qsTr("规约测试点")))
            return
        submitted = false
        controller.start(port, "1")
    }

    function submitTestData() {
        const value = root.selectedStatusType
            ? (statusValueField.currentIndex === 1 ? 1 : 0)
            : root.selectedDoublePoint ? doublePointValueField.currentIndex
            : Number(measurementValueField.text)
        if (controller.submitManualTestPoint(
                selectedTypeId, Number(ioaField.text), value,
                invalidField.checked, notTopicalField.checked,
                substitutedField.checked, blockedField.checked,
                testField.checked))
            submitted = true
    }

    function requestClose() {
        if (!controller.running && !controller.busy)
            return true
        closePending = true
        controller.stop()
        return false
    }

    component CatalogSectionHeader: Rectangle {
        id: sectionHeader
        required property string titleText
        required property string descriptionText
        required property string stateText
        required property int itemCount
        required property bool expanded
        property bool ready: false
        signal toggled()

        Layout.fillWidth: true
        Layout.preferredHeight: 48
        color: sectionMouse.containsMouse ? Theme.surfaceMuted : "transparent"

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 6
            anchors.rightMargin: 6
            spacing: 7

            AppIcon {
                name: "chevron"
                iconSize: 12
                iconColor: Theme.mutedText
                rotation: sectionHeader.expanded ? 90 : 0
                Behavior on rotation { NumberAnimation { duration: 120 } }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1
                Label {
                    Layout.fillWidth: true
                    text: sectionHeader.titleText
                    color: Theme.titleText
                    font.pixelSize: Theme.fontSmall
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
                Label {
                    Layout.fillWidth: true
                    text: sectionHeader.descriptionText
                    color: Theme.secondaryText
                    font.pixelSize: 9
                    elide: Text.ElideRight
                }
            }
            Rectangle {
                Layout.preferredWidth: stateLabel.implicitWidth + 12
                Layout.preferredHeight: 18
                radius: 9
                color: sectionHeader.ready ? Theme.successSoft : Theme.surfaceMuted
                Label {
                    id: stateLabel
                    anchors.centerIn: parent
                    text: sectionHeader.stateText
                    color: sectionHeader.ready ? Theme.successText : Theme.mutedText
                    font.pixelSize: 9
                    font.weight: Font.DemiBold
                }
            }
            Label {
                Layout.preferredWidth: 22
                text: String(sectionHeader.itemCount)
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
                font.weight: Font.DemiBold
                horizontalAlignment: Text.AlignRight
            }
        }

        MouseArea {
            id: sectionMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: sectionHeader.toggled()
        }
    }

    component CatalogBranchRow: Rectangle {
        id: branchRow
        required property string titleText
        required property string stateText
        property bool active: false

        Layout.fillWidth: true
        Layout.preferredHeight: 29
        radius: Theme.radiusSmall
        color: active ? Theme.surfaceMuted : "transparent"

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            spacing: 6
            Label {
                Layout.fillWidth: true
                text: branchRow.titleText
                color: branchRow.active ? Theme.primaryText : Theme.secondaryText
                font.pixelSize: 10
                font.weight: branchRow.active ? Font.DemiBold : Font.Normal
            }
            Label {
                text: branchRow.stateText
                color: branchRow.active ? Theme.successText : Theme.mutedText
                font.pixelSize: 9
            }
        }
    }

    component CatalogTypeGroup: ColumnLayout {
        id: typeGroup
        required property string titleText
        required property var types
        readonly property int filteredCount: root.matchingCapabilityCount(types)

        Layout.fillWidth: true
        visible: filteredCount > 0
        spacing: 1

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 24
            Layout.leftMargin: 8
            Layout.rightMargin: 8
            spacing: 7
            Rectangle {
                Layout.preferredWidth: 5
                Layout.preferredHeight: 5
                radius: 3
                color: Theme.mutedText
            }
            Label {
                Layout.fillWidth: true
                text: typeGroup.titleText
                color: Theme.secondaryText
                font.pixelSize: 9
                font.weight: Font.DemiBold
            }
            Label {
                text: String(typeGroup.filteredCount)
                color: Theme.mutedText
                font.pixelSize: 9
            }
        }

        Repeater {
            model: typeGroup.types
            delegate: Rectangle {
                id: capabilityItem
                required property var modelData
                readonly property bool matches: root.capabilityMatches(modelData)
                readonly property bool selected: root.selectedTypeId === modelData.typeId

                Layout.fillWidth: true
                Layout.leftMargin: 4
                Layout.rightMargin: 4
                Layout.preferredHeight: matches ? 42 : 0
                visible: matches
                radius: 7
                color: selected ? Theme.accentSoft
                    : itemMouse.containsMouse ? Theme.surfaceMuted : "transparent"
                border.width: 1
                border.color: selected ? Theme.accent
                    : itemMouse.containsMouse ? Theme.divider : "transparent"

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    spacing: 8
                    Rectangle {
                        Layout.preferredWidth: 9
                        Layout.preferredHeight: 9
                        radius: 5
                        color: capabilityItem.selected ? Theme.accent : "transparent"
                        border.width: capabilityItem.selected ? 0 : 1
                        border.color: Theme.controlBorder
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 1
                        Label {
                            Layout.fillWidth: true
                            text: capabilityItem.modelData.code
                            color: capabilityItem.selected ? Theme.titleText : Theme.accentDark
                            font.family: "Consolas"
                            font.pixelSize: 10
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: capabilityItem.modelData.name
                            color: capabilityItem.selected ? Theme.primaryText : Theme.bodyText
                            font.pixelSize: 9
                            font.weight: capabilityItem.selected ? Font.DemiBold : Font.Normal
                            elide: Text.ElideRight
                        }
                    }
                    Label {
                        visible: !capabilityItem.selected
                        text: qsTr("可测")
                        color: Theme.successText
                        font.pixelSize: 9
                    }
                }
                MouseArea {
                    id: itemMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.selectedTypeId = capabilityItem.modelData.typeId
                }
            }
        }
    }

    Iec104ServerController {
        id: controller
        objectName: "ctl_104test_server"
    }

    Connections {
        target: controller
        function onActiveClientCountChanged() {
            if (controller.activeClientCount > 0)
                root.listenExpanded = false
        }
        function onStateChanged() {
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
                        enabled: !controller.busy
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

        SplitView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            orientation: Qt.Vertical
            handle: Rectangle {
                implicitHeight: 8
                color: SplitHandle.hovered ? Theme.accentSoft : Theme.windowBackground
            }

            RowLayout {
                SplitView.fillWidth: true
                SplitView.preferredHeight: 386
                SplitView.minimumHeight: 340
                spacing: 10

                Panel {
                    objectName: "pnl_104test_capabilities"
                    Layout.preferredWidth: 318
                    Layout.fillHeight: true
                    contentPadding: 0
                    clip: true

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0
                        RowLayout {
                            Layout.fillWidth: true
                            Layout.margins: 14
                            Label {
                                text: qsTr("测试目录")
                                color: Theme.primaryText
                                font.pixelSize: Theme.fontSection
                                font.weight: Font.Bold
                            }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: qsTr("6 项可测")
                                color: Theme.successText
                                font.pixelSize: 9
                                font.weight: Font.DemiBold
                            }
                        }
                        AppTextField {
                            objectName: "le_104test_capability_search"
                            Layout.fillWidth: true
                            Layout.leftMargin: 12
                            Layout.rightMargin: 12
                            Layout.bottomMargin: 10
                            placeholderText: qsTr("搜索 Type ID 或测试项")
                            onTextChanged: root.capabilitySearch = text.toLowerCase()
                        }
                        ScrollView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            contentWidth: availableWidth
                            clip: true
                            ColumnLayout {
                                width: parent.width
                                spacing: 0

                                CatalogSectionHeader {
                                    titleText: qsTr("监视方向")
                                    descriptionText: qsTr("被测端向实验室主站上送")
                                    stateText: qsTr("6 可测")
                                    itemCount: 13
                                    ready: true
                                    expanded: root.monitoringCatalogExpanded
                                        || root.capabilitySearch.length > 0
                                    onToggled: root.monitoringCatalogExpanded =
                                        !root.monitoringCatalogExpanded
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.leftMargin: 18
                                    Layout.rightMargin: 3
                                    Layout.bottomMargin: 5
                                    visible: root.monitoringCatalogExpanded
                                        || root.capabilitySearch.length > 0
                                    spacing: 2

                                    CatalogBranchRow {
                                        Layout.leftMargin: 8
                                        titleText: qsTr("过程信息")
                                        stateText: qsTr("6/12 可测")
                                        active: true
                                    }
                                    CatalogTypeGroup {
                                        Layout.leftMargin: 8
                                        titleText: qsTr("遥信类")
                                        types: root.statusMonitoringTypes
                                    }
                                    CatalogTypeGroup {
                                        Layout.leftMargin: 8
                                        titleText: qsTr("遥测类")
                                        types: root.measurementMonitoringTypes
                                    }
                                    Label {
                                        Layout.fillWidth: true
                                        Layout.leftMargin: 16
                                        Layout.rightMargin: 8
                                        Layout.topMargin: 8
                                        Layout.bottomMargin: 8
                                        visible: root.matchingCapabilityCount(root.monitoringTypes) === 0
                                        text: qsTr("没有匹配的已实现测试项")
                                        color: Theme.mutedText
                                        font.pixelSize: 9
                                        horizontalAlignment: Text.AlignHCenter
                                    }
                                    CatalogBranchRow {
                                        Layout.leftMargin: 8
                                        visible: root.capabilitySearch.length === 0
                                        titleText: qsTr("系统命令")
                                        stateText: qsTr("1 项 · 待支持")
                                    }
                                }

                                Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.divider }

                                CatalogSectionHeader {
                                    titleText: qsTr("控制方向")
                                    descriptionText: qsTr("实验室主站向被测端下发")
                                    stateText: qsTr("待支持")
                                    itemCount: 10
                                    expanded: root.controlCatalogExpanded
                                    onToggled: root.controlCatalogExpanded = !root.controlCatalogExpanded
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.leftMargin: 18
                                    Layout.rightMargin: 3
                                    Layout.bottomMargin: 5
                                    visible: root.controlCatalogExpanded
                                    spacing: 2
                                    CatalogBranchRow {
                                        Layout.leftMargin: 8
                                        titleText: qsTr("系统命令")
                                        stateText: qsTr("6 项 · 待支持")
                                    }
                                    CatalogBranchRow {
                                        Layout.leftMargin: 8
                                        titleText: qsTr("参数命令")
                                        stateText: qsTr("4 项 · 待支持")
                                    }
                                }

                                Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.divider }

                                CatalogSectionHeader {
                                    titleText: qsTr("文件传输")
                                    descriptionText: qsTr("目录、文件与节段传输")
                                    stateText: qsTr("待支持")
                                    itemCount: 8
                                    expanded: root.fileCatalogExpanded
                                    onToggled: root.fileCatalogExpanded = !root.fileCatalogExpanded
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.leftMargin: 18
                                    Layout.rightMargin: 3
                                    Layout.bottomMargin: 5
                                    visible: root.fileCatalogExpanded
                                    spacing: 2
                                    CatalogBranchRow {
                                        Layout.leftMargin: 8
                                        titleText: qsTr("文件服务")
                                        stateText: qsTr("8 项 · 待支持")
                                    }
                                }
                            }
                        }
                        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.divider }
                        RowLayout {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 36
                            Layout.leftMargin: 12
                            Layout.rightMargin: 12
                            spacing: 8
                            Label {
                                text: qsTr("实现进度")
                                color: Theme.secondaryText
                                font.pixelSize: 9
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 4
                                radius: 2
                                color: Theme.surfaceMuted
                                Rectangle {
                                    width: parent.width * 6 / 31
                                    height: parent.height
                                    radius: 2
                                    color: Theme.success
                                }
                            }
                            Label {
                                text: "6 / 31"
                                color: Theme.successText
                                font.pixelSize: 9
                                font.weight: Font.DemiBold
                            }
                        }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 10

                    Panel {
                        objectName: "pnl_104test_submission"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        contentPadding: 14

                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 9
                            RowLayout {
                                Layout.fillWidth: true
                                Label {
                                    text: qsTr("数据上送")
                                    color: Theme.primaryText
                                    font.pixelSize: Theme.fontSection
                                    font.weight: Font.Bold
                                }
                                Label {
                                    text: root.selectedTypeCode
                                    color: Theme.accentDark
                                    font.family: "Consolas"
                                    font.weight: Font.DemiBold
                                }
                                Item { Layout.fillWidth: true }
                                Label {
                                    text: root.submitted ? qsTr("已上送，等待实验室判定")
                                        : root.laboratoryActive ? qsTr("等待本机上送") : qsTr("实验室连接后可上送")
                                    color: root.submitted ? Theme.successText : Theme.secondaryText
                                    font.pixelSize: Theme.fontSmall
                                }
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 34
                                radius: Theme.radiusSmall
                                color: Theme.surfaceBlue
                                border.color: Theme.border
                                Label {
                                    anchors.fill: parent
                                    anchors.leftMargin: 10
                                    anchors.rightMargin: 10
                                    verticalAlignment: Text.AlignVCenter
                                    text: qsTr("当前按 SQ=0、对象数=1、COT=3（自发）向当前实验室会话上送。")
                                    color: Theme.secondaryText
                                    font.pixelSize: Theme.fontSmall
                                    elide: Text.ElideRight
                                }
                            }

                            GridLayout {
                                Layout.fillWidth: true
                                columns: 4
                                columnSpacing: 10
                                rowSpacing: 7

                                ColumnLayout {
                                    Layout.fillWidth: true; spacing: 3
                                    Label { text: "Type ID"; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                                    AppComboBox {
                                        objectName: "cmb_104test_type"
                                        Layout.fillWidth: true
                                        model: root.monitoringTypes.map(item => item.code)
                                        currentIndex: root.monitoringTypes.findIndex(
                                            item => item.typeId === root.selectedTypeId)
                                        onActivated: index => root.selectedTypeId =
                                            root.monitoringTypes[index].typeId
                                    }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true; spacing: 3
                                    Label { text: "SQ"; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                                    AppTextField { Layout.fillWidth: true; text: "0"; readOnly: true }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true; spacing: 3
                                    Label { text: qsTr("对象数"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                                    AppTextField { Layout.fillWidth: true; text: "1"; readOnly: true }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true; spacing: 3
                                    Label { text: qsTr("传送原因 COT"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                                    AppTextField { Layout.fillWidth: true; text: qsTr("3 · 自发"); readOnly: true }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true; spacing: 3
                                    Label { text: qsTr("公共地址 CA"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                                    AppTextField { Layout.fillWidth: true; text: commonAddressField.text; readOnly: true }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true; spacing: 3
                                    Label { text: qsTr("信息地址 IOA"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                                    AppTextField {
                                        id: ioaField
                                        objectName: "le_104test_ioa"
                                        Layout.fillWidth: true
                                        text: root.selectedMeasurementType ? "0x004001" : "0x000001"
                                        placeholderText: qsTr("十进制或 0x 十六进制")
                                        validator: RegularExpressionValidator {
                                            regularExpression: /(?:0[xX][0-9A-Fa-f]{1,6}|[1-9][0-9]{0,7})/
                                        }
                                    }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true; spacing: 3
                                    Label {
                                        text: root.selectedDoublePoint ? qsTr("双点状态")
                                            : root.selectedMeasurementType ? qsTr("测量值")
                                            : qsTr("单点状态")
                                        color: Theme.secondaryText
                                        font.pixelSize: Theme.fontSmall
                                    }
                                    AppComboBox {
                                        id: statusValueField
                                        objectName: "cmb_104test_status_value"
                                        Layout.fillWidth: true
                                        visible: root.selectedStatusType
                                        model: [qsTr("0 · 分"), qsTr("1 · 合")]
                                        currentIndex: 1
                                    }
                                    AppComboBox {
                                        id: doublePointValueField
                                        objectName: "cmb_104test_double_value"
                                        Layout.fillWidth: true
                                        visible: root.selectedDoublePoint
                                        model: [qsTr("0 · 中间态"), qsTr("1 · 分"),
                                            qsTr("2 · 合"), qsTr("3 · 不确定态")]
                                        currentIndex: 2
                                    }
                                    AppTextField {
                                        id: measurementValueField
                                        objectName: "le_104test_measurement_value"
                                        Layout.fillWidth: true
                                        visible: root.selectedMeasurementType
                                        text: root.selectedTypeId === 9 ? "0.5"
                                            : root.selectedTypeId === 11 ? "100" : "112.5"
                                        validator: DoubleValidator {
                                            bottom: root.selectedTypeId === 9 ? -1 :
                                                root.selectedTypeId === 11 ? -32768 : -3.4e38
                                            top: root.selectedTypeId === 9 ? 0.999969482421875 :
                                                root.selectedTypeId === 11 ? 32767 : 3.4e38
                                            decimals: root.selectedTypeId === 11 ? 0 : 8
                                        }
                                    }
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true; spacing: 3
                                    Label { text: "TEST"; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                                    AppCheckBox { id: testField; objectName: "chk_104test_test"; text: qsTr("测试位 T=1") }
                                }
                            }

                            Label {
                                Layout.fillWidth: true
                                visible: root.selectedTypeId === 30
                                text: qsTr("CP56Time2a 使用点击“向实验室上送”时的本机日期和时间。")
                                color: Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 12
                                Label { text: qsTr("品质描述词"); color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                                AppCheckBox { id: invalidField; text: "IV"; ToolTip.visible: hovered; ToolTip.text: qsTr("无效") }
                                AppCheckBox { id: notTopicalField; text: "NT"; ToolTip.visible: hovered; ToolTip.text: qsTr("非当前值") }
                                AppCheckBox { id: substitutedField; text: "SB"; ToolTip.visible: hovered; ToolTip.text: qsTr("被替代") }
                                AppCheckBox { id: blockedField; text: "BL"; ToolTip.visible: hovered; ToolTip.text: qsTr("被封锁") }
                                Item { Layout.fillWidth: true }
                                AppButton {
                                    objectName: "btn_104test_submit"
                                    primary: true
                                    iconName: "send"
                                    text: controller.sending ? qsTr("上送中…")
                                        : root.submitted ? qsTr("再次上送") : qsTr("向实验室上送")
                                    enabled: root.laboratoryActive && !controller.sending
                                    onClicked: root.submitTestData()
                                }
                            }

                            Label {
                                Layout.fillWidth: true
                                visible: controller.errorText.length > 0 || controller.statusText.length > 0
                                text: controller.errorText.length > 0 ? controller.errorText : controller.statusText
                                color: controller.errorText.length > 0 ? Theme.danger : Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                                elide: Text.ElideRight
                            }
                        }
                    }

                    Panel {
                        objectName: "pnl_104test_progress"
                        Layout.fillWidth: true
                        Layout.preferredHeight: 62
                        contentPadding: 12
                        RowLayout {
                            anchors.fill: parent
                            spacing: 10
                            Label { text: qsTr("受检进度"); color: Theme.primaryText; font.weight: Font.Bold }
                            Repeater {
                                model: [qsTr("启动监听"), qsTr("链路已启动"), qsTr("配置测试项"), qsTr("上送数据"), qsTr("等待判定")]
                                delegate: RowLayout {
                                    required property int index
                                    required property string modelData
                                    readonly property int currentStep: root.submitted ? 4
                                        : root.laboratoryActive ? 3 : controller.running ? 2 : 1
                                    spacing: 5
                                    Rectangle {
                                        Layout.preferredWidth: 22; Layout.preferredHeight: 22; radius: 11
                                        color: index + 1 <= currentStep ? Theme.accent : Theme.surfaceMuted
                                        border.color: index + 1 <= currentStep ? Theme.accent : Theme.border
                                        Label {
                                            anchors.centerIn: parent
                                            text: String(index + 1)
                                            color: index + 1 <= parent.parent.currentStep ? "white" : Theme.secondaryText
                                            font.pixelSize: Theme.fontSmall
                                        }
                                    }
                                    Label {
                                        text: modelData
                                        color: index + 1 === currentStep ? Theme.primaryText : Theme.secondaryText
                                        font.pixelSize: Theme.fontSmall
                                        font.weight: index + 1 === currentStep ? Font.DemiBold : Font.Normal
                                    }
                                    Rectangle {
                                        visible: index < 4
                                        Layout.preferredWidth: 14; Layout.preferredHeight: 1
                                        color: index + 1 < currentStep ? Theme.accent : Theme.divider
                                    }
                                }
                            }
                            Item { Layout.fillWidth: true }
                        }
                    }
                }
            }

            CommunicationLogPanel {
                objectName: "pnl_104test_communicationlog"
                SplitView.fillWidth: true
                SplitView.preferredHeight: 286
                SplitView.minimumHeight: 220
                logController: controller.logController
                detailsExpanded: false
                active: root.visible
            }
        }
    }
}
