pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PowerCommTools

Item {
    id: root
    readonly property alias controller: controller
    readonly property var columnFractions: [0.15, 0.30, 0.05, 0.09, 0.14, 0.08, 0.11, 0.08]
    readonly property var categoryDataLabels: [qsTr("遥信数据"), qsTr("遥测数据"), qsTr("遥控数据"), qsTr("遥调数据")]
    signal closeReady()

    function requestClose() {
        return controller.requestClose()
    }

    Iec61850ServerController { id: controller }
    FileDialog {
        id: modelDialog
        title: qsTr("加载 IEC 61850 模型")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("SCL 模型 (*.scd *.icd *.cid)"), qsTr("所有文件 (*)")]
        onAccepted: controller.openModel(selectedFile)
    }
    AppDialog {
        id: stopDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: 440
        title: qsTr("停止 IEC 61850 服务？")
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        contentItem: Label {
            text: controller.cleanupNetworkOnStop
                ? qsTr("将断开 %1 个客户端，并移除本次添加的辅助 IP；可能再次请求管理员权限。当前模型和模拟值表将保留。").arg(controller.clientCount)
                : qsTr("将断开 %1 个客户端；本次添加的辅助 IP 将保留。当前模型和模拟值表将保留。").arg(controller.clientCount)
            wrapMode: Text.WordWrap
            color: Theme.primaryText
        }
        onAccepted: controller.stop()
    }
    AppDialog {
        id: startErrorDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        implicitWidth: 460
        title: qsTr("IEC 61850 操作失败")
        modal: true
        standardButtons: Dialog.Ok
        contentItem: Label {
            text: controller.errorText
            wrapMode: Text.WordWrap
            color: Theme.primaryText
        }
    }
    Connections {
        target: controller
        function onCloseReady() { root.closeReady() }
        function onMessageChanged() {
            if (controller.errorText && !networkConfigDialog.visible
                    && !controller.running && !controller.loading)
                startErrorDialog.open()
        }
    }
    Iec61850NetworkConfigDialog {
        id: networkConfigDialog
        controller: root.controller
        listenPortText: portField.text
    }

    component HeaderCell: Rectangle {
        id: headerCell
        required property string label
        required property int filterColumn
        required property string filterObjectName
        property real cellWidth: 100
        width: cellWidth
        height: Theme.tableHeaderHeight + 31
        color: Theme.surface
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: Theme.tableHeaderHeight
            color: "#edf5ff"
            Label {
                anchors.fill: parent
                anchors.leftMargin: 9
                anchors.rightMargin: 5
                text: parent.parent.label
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
                font.weight: Font.DemiBold
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
            }
        }
        AppTextField {
            objectName: headerCell.filterObjectName
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 3
            height: 25
            leftPadding: 6
            rightPadding: 5
            placeholderText: qsTr("过滤")
            font.pixelSize: 10
            Accessible.name: qsTr("按%1过滤").arg(headerCell.label)
            onTextEdited: controller.setPointColumnFilter(headerCell.filterColumn, text)
            background: Rectangle {
                radius: 4
                color: parent.activeFocus ? Theme.accentSoft
                    : parent.hovered ? Theme.surfaceBlue : Theme.surfaceMuted
            }
        }
    }
    component DataCell: Label {
        property real cellWidth: 100
        width: cellWidth
        height: Theme.tableRowHeight
        leftPadding: 10
        rightPadding: 6
        color: Theme.secondaryText
        font.pixelSize: Theme.fontSmall
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 8

        Panel {
            Layout.fillWidth: true
            Layout.preferredHeight: 58
            contentPadding: 10
            RowLayout {
                anchors.fill: parent
                spacing: 9
                AppButton {
                    objectName: "btn_61850_loadmodel"
                    text: controller.loading ? qsTr("正在解析…") : qsTr("加载模型")
                    iconName: "folder"
                    compact: true
                    enabled: !controller.loading && !controller.running && !controller.busy
                    onClicked: modelDialog.open()
                }
                Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: 24; color: Theme.divider }
                Label { text: qsTr("当前 IED"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                Label {
                    Layout.preferredWidth: 118
                    text: controller.currentIedName || qsTr("未选择")
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontBody
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
                Item { Layout.fillWidth: true }
                Rectangle {
                    implicitWidth: statusLabel.implicitWidth + 34
                    implicitHeight: 30
                    radius: 15
                    color: controller.running && controller.networkHealthy ? Theme.successSoft
                        : controller.running ? "#fff0f2"
                        : controller.busy ? Theme.orangeSoft : Theme.surfaceMuted
                    border.color: controller.running && controller.networkHealthy ? "#c9f3e4"
                        : controller.running ? Theme.danger
                        : controller.busy ? "#ffd9b8" : Theme.border
                    RowLayout {
                        anchors.centerIn: parent
                        spacing: 6
                        Rectangle {
                            Layout.preferredWidth: 8
                            Layout.preferredHeight: 8
                            radius: 4
                            color: controller.running && controller.networkHealthy ? Theme.success
                                : controller.running ? Theme.danger
                                : controller.busy ? Theme.orange : Theme.mutedText
                        }
                        Label {
                            id: statusLabel
                            text: qsTr("%1 · %2 个连接").arg(controller.stateText).arg(controller.clientCount)
                            color: controller.running && controller.networkHealthy ? Theme.success
                                : controller.running ? Theme.danger
                                : controller.busy ? Theme.orange : Theme.secondaryText
                            font.pixelSize: Theme.fontSmall
                            font.weight: Font.DemiBold
                        }
                    }
                }
                Label { text: qsTr("服务地址"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                Label {
                    text: qsTr("由 SCD 与网卡映射决定")
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                }
                Label { text: qsTr("端口"); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                AppTextField {
                    id: portField
                    objectName: "le_61850_listenport"
                    Layout.preferredWidth: 72
                    text: String(controller.listenPort)
                    validator: IntValidator { bottom: 1; top: 65535 }
                    enabled: !controller.running && !controller.busy
                }
                AppButton {
                    objectName: "btn_61850_server"
                    text: controller.busy ? controller.stateText
                        : controller.running ? qsTr("停止服务") : qsTr("启动服务")
                    iconName: controller.running ? "stop" : "play"
                    primary: !controller.running
                    compact: true
                    enabled: !controller.loading && !controller.busy && controller.hasModel
                    onClicked: {
                        if (controller.running) {
                            stopDialog.open()
                        } else {
                            if (controller.prepareNetworkConfiguration())
                                networkConfigDialog.open()
                            else
                                startErrorDialog.open()
                        }
                    }
                }
            }
        }

        SplitView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            orientation: Qt.Vertical

            RowLayout {
                SplitView.fillHeight: true
                SplitView.minimumHeight: 310
                spacing: 10

                Panel {
                    Layout.preferredWidth: 265
                    Layout.minimumWidth: 220
                    Layout.maximumWidth: 340
                    Layout.fillHeight: true
                    contentPadding: 0
                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0
                        RowLayout {
                            Layout.fillWidth: true
                            Layout.margins: 12
                            Label {
                                Layout.fillWidth: true
                                text: qsTr("SCD IED 列表")
                                color: Theme.primaryText
                                font.pixelSize: Theme.fontSection
                                font.weight: Font.Bold
                            }
                            Label { text: qsTr("%1 个").arg(controller.iedCount); color: Theme.mutedText; font.pixelSize: Theme.fontSmall }
                        }
                        AppTextField {
                            objectName: "le_61850_iedsearch"
                            Layout.fillWidth: true
                            Layout.leftMargin: 12
                            Layout.rightMargin: 12
                            Layout.bottomMargin: 10
                            placeholderText: qsTr("搜索 IED 名称或描述…")
                            onTextEdited: controller.setIedSearchText(text)
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 42
                            color: Theme.surfaceBlue
                            border.color: Theme.divider
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 10
                                spacing: 8
                                AppIcon { name: "document"; iconSize: Theme.iconControl; iconColor: Theme.accent }
                                Label {
                                    Layout.fillWidth: true
                                    text: controller.fileName || qsTr("尚未加载 SCD / ICD / CID")
                                    color: Theme.primaryText
                                    font.pixelSize: Theme.fontSmall
                                    font.weight: Font.DemiBold
                                    elide: Text.ElideMiddle
                                }
                            }
                        }
                        ListView {
                            id: iedList
                            objectName: "lsv_61850_ieds"
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: controller.iedModel
                            ScrollBar.vertical: AppScrollBar {}
                            delegate: Rectangle {
                                id: iedRow
                                required property int index
                                required property string iedName
                                required property string iedDescription
                                required property string manufacturer
                                width: iedList.width
                                height: 54
                                readonly property bool selected: iedName === controller.currentIedName
                                color: selected ? Theme.accentSoft
                                    : iedMouse.containsMouse ? Theme.surfaceMuted : Theme.surface
                                border.width: activeFocus ? 2 : 0
                                border.color: Theme.accent
                                activeFocusOnTab: true
                                Accessible.role: Accessible.Button
                                Accessible.name: qsTr("IED %1，%2")
                                    .arg(iedRow.iedName)
                                    .arg(iedRow.iedDescription || iedRow.manufacturer || qsTr("未提供描述"))
                                Rectangle { visible: iedRow.selected; anchors.left: parent.left; width: 3; height: parent.height; color: Theme.accent }
                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 13
                                    anchors.rightMargin: 9
                                    spacing: 9
                                    AppIcon { name: "computer"; iconSize: Theme.iconControl; iconColor: iedRow.selected ? Theme.accent : Theme.secondaryText }
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2
                                        Label {
                                            Layout.fillWidth: true
                                            text: iedRow.iedName
                                            color: Theme.primaryText
                                            font.pixelSize: Theme.fontBody
                                            font.weight: iedRow.selected ? Font.DemiBold : Font.Medium
                                            elide: Text.ElideRight
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            text: iedRow.iedDescription || iedRow.manufacturer || qsTr("未提供描述")
                                            color: Theme.mutedText
                                            font.pixelSize: Theme.fontSmall
                                            elide: Text.ElideRight
                                        }
                                    }
                                }
                                Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: Theme.divider }
                                MouseArea {
                                    id: iedMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: controller.busy ? Qt.ForbiddenCursor : Qt.PointingHandCursor
                                    onClicked: controller.selectIed(iedRow.index)
                                }
                                Keys.onSpacePressed: controller.selectIed(iedRow.index)
                                Keys.onReturnPressed: controller.selectIed(iedRow.index)
                            }
                            Label {
                                anchors.centerIn: parent
                                width: parent.width - 30
                                visible: iedList.count === 0
                                text: controller.hasModel ? qsTr("没有匹配的 IED") : qsTr("加载模型后在这里选择要模拟的 IED")
                                horizontalAlignment: Text.AlignHCenter
                                wrapMode: Text.WordWrap
                                color: Theme.mutedText
                                font.pixelSize: Theme.fontBody
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            Layout.margins: 10
                            text: controller.currentIedName ? qsTr("已选择 %1").arg(controller.currentIedName) : qsTr("未选择 IED")
                            color: Theme.mutedText
                            font.pixelSize: Theme.fontSmall
                            elide: Text.ElideRight
                        }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 7
                    SectionTabs {
                        Layout.fillWidth: true
                        titles: [qsTr("遥信  %1").arg(controller.categoryCounts[0]),
                                 qsTr("遥测  %1").arg(controller.categoryCounts[1]),
                                 qsTr("遥控  %1").arg(controller.categoryCounts[2]),
                                 qsTr("遥调  %1").arg(controller.categoryCounts[3])]
                        currentIndex: controller.category
                        onCurrentIndexChanged: controller.category = currentIndex
                    }
                    Panel {
                        id: pointPanel
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        contentPadding: 0
                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 0
                            RowLayout {
                                Layout.fillWidth: true
                                Layout.margins: 11
                                Layout.preferredHeight: Theme.controlHeight
                                Label {
                                    Layout.fillWidth: true
                                    text: qsTr("%1 · %2 · %3 项")
                                        .arg(controller.currentIedName || qsTr("未选择 IED"))
                                        .arg(root.categoryDataLabels[controller.category])
                                        .arg(controller.visiblePointCount)
                                    color: Theme.primaryText
                                    font.pixelSize: Theme.fontSection
                                    font.weight: Font.Bold
                                    elide: Text.ElideRight
                                }
                                Label {
                                    visible: controller.hasModel
                                    text: controller.category < 2
                                        ? qsTr("双击当前值可修改模拟值")
                                        : qsTr("值由 MMS 客户端请求更新")
                                    color: Theme.mutedText
                                    font.pixelSize: Theme.fontSmall
                                }
                            }
                        Row {
                            Layout.fillWidth: true
                            Layout.preferredHeight: Theme.tableHeaderHeight + 31
                            Repeater {
                                model: [qsTr("名称"), qsTr("引用路径"), "FC", qsTr("数据类型"), qsTr("当前值"), qsTr("品质"), qsTr("更新时间"), qsTr("属性")]
                                HeaderCell {
                                    required property int index
                                    required property string modelData
                                    label: modelData
                                    filterColumn: index
                                    filterObjectName: "le_61850_pointfilter_" + index
                                    cellWidth: pointPanel.width * root.columnFractions[index]
                                }
                            }
                        }
                        ListView {
                            id: pointList
                            objectName: "lsv_61850_points"
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: controller.pointModel
                            currentIndex: -1
                            ScrollBar.vertical: AppScrollBar {}
                            delegate: Rectangle {
                                id: pointRow
                                required property int index
                                required property string pointName
                                required property string pointReference
                                required property string functionalConstraint
                                required property string basicType
                                required property string pointValue
                                required property string unit
                                required property string qualityText
                                required property string updatedTime
                                required property bool editable
                                required property string editorKind
                                required property bool pending
                                required property string attributeText
                                width: pointList.width
                                height: Theme.tableRowHeight
                                readonly property bool editing: pointList.currentIndex === index && editable && controller.running
                                color: editing || pointHover.hovered ? Theme.accentSoft : index % 2 ? "#fbfdff" : Theme.surface
                                border.width: activeFocus ? 2 : 0
                                border.color: Theme.accent
                                activeFocusOnTab: pointRow.editable
                                Accessible.role: pointRow.editable ? Accessible.Button : Accessible.StaticText
                                Accessible.name: qsTr("%1，%2，当前值 %3")
                                    .arg(pointRow.pointName)
                                    .arg(pointRow.pointReference)
                                    .arg(pointRow.pointValue)
                                Row {
                                    anchors.fill: parent
                                    DataCell { cellWidth: pointPanel.width * root.columnFractions[0]; text: pointRow.pointName; color: Theme.primaryText; font.weight: Font.Medium }
                                    DataCell { cellWidth: pointPanel.width * root.columnFractions[1]; text: pointRow.pointReference; font.family: "Cascadia Mono" }
                                    DataCell { cellWidth: pointPanel.width * root.columnFractions[2]; text: pointRow.functionalConstraint }
                                    DataCell { cellWidth: pointPanel.width * root.columnFractions[3]; text: pointRow.basicType }
                                    Item {
                                        width: pointPanel.width * root.columnFractions[4]
                                        height: Theme.tableRowHeight
                                        Label {
                                            anchors.fill: parent
                                            leftPadding: 10
                                            rightPadding: 6
                                            visible: !pointRow.editing
                                            text: pointRow.pointValue + (pointRow.unit ? " " + pointRow.unit : "") + (pointRow.pending ? "  ···" : "")
                                            color: pointRow.pending ? Theme.orange : Theme.primaryText
                                            font.pixelSize: Theme.fontSmall
                                            verticalAlignment: Text.AlignVCenter
                                            elide: Text.ElideRight
                                        }
                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.leftMargin: 6
                                            anchors.rightMargin: 4
                                            spacing: 2
                                            visible: pointRow.editing
                                                && pointRow.editorKind !== "boolean"
                                                && pointRow.editorKind !== "enum"
                                            RegularExpressionValidator {
                                                id: integerValidator
                                                regularExpression: /^-?\d+$/
                                            }
                                            RegularExpressionValidator {
                                                id: numberValidator
                                                regularExpression: /^-?(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?$/
                                            }
                                            AppTextField {
                                                id: valueEditor
                                                Layout.fillWidth: true
                                                implicitHeight: 29
                                                text: pointRow.pointValue === "—" ? "" : pointRow.pointValue
                                                font.pixelSize: Theme.fontSmall
                                                validator: pointRow.editorKind === "integer" ? integerValidator
                                                    : pointRow.editorKind === "number" ? numberValidator : null
                                                onAccepted: if (controller.updatePoint(pointRow.index, text)) pointList.currentIndex = -1
                                                Keys.onEscapePressed: pointList.currentIndex = -1
                                            }
                                            AppToolButton {
                                                implicitWidth: 28; implicitHeight: 28
                                                contentItem: AppIcon { name: "check"; iconSize: 13; iconColor: Theme.success }
                                                onClicked: if (controller.updatePoint(pointRow.index, valueEditor.text)) pointList.currentIndex = -1
                                            }
                                            AppToolButton {
                                                implicitWidth: 28; implicitHeight: 28
                                                contentItem: AppIcon { name: "close"; iconSize: 12; iconColor: Theme.danger }
                                                onClicked: pointList.currentIndex = -1
                                            }
                                        }
                                        AppComboBox {
                                            anchors.fill: parent
                                            anchors.margins: 4
                                            visible: pointRow.editing && pointRow.editorKind === "boolean"
                                            model: ["false", "true"]
                                            currentIndex: pointRow.pointValue === "true" ? 1 : 0
                                            onActivated: if (controller.updatePoint(pointRow.index, currentText)) pointList.currentIndex = -1
                                            Keys.onEscapePressed: pointList.currentIndex = -1
                                        }
                                        AppComboBox {
                                            anchors.fill: parent
                                            anchors.margins: 4
                                            visible: pointRow.editing && pointRow.editorKind === "enum"
                                            editable: true
                                            model: [pointRow.pointValue === "—" ? "0" : pointRow.pointValue]
                                            currentIndex: 0
                                            onAccepted: if (controller.updatePoint(pointRow.index, editText)) pointList.currentIndex = -1
                                            Keys.onEscapePressed: pointList.currentIndex = -1
                                        }
                                    }
                                    DataCell { cellWidth: pointPanel.width * root.columnFractions[5]; text: pointRow.qualityText; color: pointRow.qualityText === qsTr("良好") ? Theme.success : Theme.mutedText }
                                    DataCell { cellWidth: pointPanel.width * root.columnFractions[6]; text: pointRow.updatedTime }
                                    DataCell { cellWidth: pointPanel.width * root.columnFractions[7]; text: pointRow.attributeText; color: pointRow.editable ? Theme.accent : Theme.secondaryText }
                                }
                                Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: Theme.divider }
                                HoverHandler { id: pointHover }
                                TapHandler {
                                    acceptedButtons: Qt.LeftButton
                                    onDoubleTapped: if (pointRow.editable && controller.running)
                                        pointList.currentIndex = pointRow.index
                                }
                                Keys.onReturnPressed: if (pointRow.editable && controller.running)
                                    pointList.currentIndex = pointRow.index
                                Keys.onSpacePressed: if (pointRow.editable && controller.running)
                                    pointList.currentIndex = pointRow.index
                            }
                            Label {
                                anchors.centerIn: parent
                                width: parent.width - 32
                                visible: pointList.count === 0
                                text: !controller.hasModel ? qsTr("请先加载 SCD、ICD 或 CID 模型")
                                    : controller.pointCount === 0 ? qsTr("当前 IED 中没有可归类的四遥数据") : qsTr("当前分类或搜索条件下没有数据")
                                color: Theme.mutedText
                                font.pixelSize: Theme.fontBody
                                horizontalAlignment: Text.AlignHCenter
                                wrapMode: Text.WordWrap
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Layout.leftMargin: 12
                            Layout.rightMargin: 12
                            Layout.preferredHeight: 34
                            Label {
                                text: qsTr("显示 %1 / %2 项 · %3").arg(controller.visiblePointCount).arg(controller.pointCount)
                                    .arg(controller.category < 2 ? qsTr("本地修改为模拟值") : qsTr("由 MMS 客户端请求更新"))
                                color: Theme.mutedText
                                font.pixelSize: Theme.fontSmall
                            }
                            Item { Layout.fillWidth: true }
                            Label { text: qsTr("Enter 确认 · Esc 取消"); visible: pointList.currentIndex >= 0; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall }
                        }
                    }
                }
                }
            }

            CommunicationLogPanel {
                SplitView.preferredHeight: 225
                SplitView.minimumHeight: 210
                logController: controller.logController
                detailsExpanded: false
            }
        }

    }
}
