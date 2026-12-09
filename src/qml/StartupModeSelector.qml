import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

FocusScope {
    id: root

    required property var options
    property string selectedModeId: ""
    property string subtitle: qsTr("选择本次要使用的工作模式")

    readonly property var selectedOption: {
        for (let index = 0; index < options.length; ++index) {
            if (options[index].modeId === selectedModeId)
                return options[index]
        }
        return options.length > 0 ? options[0] : ({})
    }

    signal selectionRequested(string modeId)
    signal enterRequested(string modeId)

    objectName: "mode_startup_selector"

    function focusCard(index) {
        const card = modeCards.itemAt(index)
        if (!card)
            return
        card.forceActiveFocus(Qt.TabFocusReason)
        revealCard(card)
    }

    function revealCard(card) {
        if (!panel.compact || !chooser.contentItem)
            return
        const view = chooser.contentItem
        if (card.y < view.contentY)
            view.contentY = card.y
        else if (card.y + card.height > view.contentY + chooser.availableHeight)
            view.contentY = Math.min(card.y, card.y + card.height - chooser.availableHeight)
    }

    function moveSelection(index, delta) {
        if (options.length === 0)
            return
        const target = (index + delta + options.length) % options.length
        selectionRequested(options[target].modeId)
        focusCard(target)
    }

    onVisibleChanged: if (visible) Qt.callLater(function() {
        if (!root.visible)
            return
        const selected = root.options.findIndex(option => option.modeId === root.selectedModeId)
        root.focusCard(Math.max(0, selected))
    })

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(Theme.windowBackground.r, Theme.windowBackground.g,
                       Theme.windowBackground.b, 0.92)
    }

    Rectangle {
        id: panel
        objectName: "pnl_mode_startup_selector"
        anchors.centerIn: parent
        readonly property bool compact: parent.width < 1024 || parent.height < 600
        width: Math.min(parent.width - (compact ? 24 : 80), 1024)
        height: Math.min(parent.height - (compact ? 24 : 64), 670)
        radius: Theme.radiusLarge
        color: Theme.surface
        border.color: Theme.border

        ColumnLayout {
            anchors.fill: parent
            anchors.leftMargin: panel.compact ? 18 : 52
            anchors.rightMargin: panel.compact ? 18 : 52
            anchors.topMargin: panel.compact ? 16 : 44
            anchors.bottomMargin: panel.compact ? 16 : 34
            spacing: 0

            Label {
                text: qsTr("选择工作模式")
                color: Theme.primaryText
                font.pixelSize: panel.compact ? 22 : 30
                font.weight: Font.Bold
                Layout.fillWidth: true
            }
            Label {
                text: root.subtitle
                color: Theme.secondaryText
                font.pixelSize: panel.compact ? 13 : 16
                Layout.topMargin: 8
                Layout.fillWidth: true
                wrapMode: Text.Wrap
            }

            ScrollView {
                id: chooser
                objectName: "scv_startup_modes"
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.topMargin: panel.compact ? 12 : 26
                Layout.bottomMargin: panel.compact ? 12 : 26
                clip: true
                contentWidth: availableWidth
                ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                ScrollBar.vertical.policy: panel.compact ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff

                GridLayout {
                    width: chooser.availableWidth
                    height: Math.max(implicitHeight, chooser.availableHeight)
                    columns: panel.compact ? 1 : Math.max(1, root.options.length)
                    columnSpacing: 20
                    rowSpacing: 8
                    uniformCellWidths: true

                    Repeater {
                        id: modeCards
                        model: root.options

                        delegate: AbstractButton {
                            id: modeCard
                            required property var modelData
                            required property int index
                            readonly property bool selected:
                                root.selectedModeId === modelData["modeId"]

                            objectName: "btn_mode_" + modelData["modeId"]
                            text: modelData["title"]
                            Layout.fillWidth: true
                            Layout.fillHeight: !panel.compact
                            Layout.minimumWidth: 0
                            leftPadding: panel.compact ? 12 : 34
                            rightPadding: panel.compact ? 12 : 34
                            topPadding: panel.compact ? 7 : 26
                            bottomPadding: panel.compact ? 8 : 24
                            hoverEnabled: true
                            focusPolicy: Qt.StrongFocus
                            Accessible.name: modelData["title"]
                            Accessible.description: modelData["description"]
                            onClicked: root.selectionRequested(modelData["modeId"])
                            onActiveFocusChanged: if (activeFocus) root.revealCard(modeCard)
                            Keys.priority: Keys.BeforeItem
                            Keys.onLeftPressed: root.moveSelection(index, -1)
                            Keys.onUpPressed: root.moveSelection(index, -1)
                            Keys.onRightPressed: root.moveSelection(index, 1)
                            Keys.onDownPressed: root.moveSelection(index, 1)
                            Keys.onReturnPressed: root.enterRequested(modelData["modeId"])
                            Keys.onEnterPressed: root.enterRequested(modelData["modeId"])

                            background: Rectangle {
                                radius: Theme.radius
                                color: modeCard.selected
                                       ? Theme.windowBackground
                                       : modeCard.hovered ? Theme.surfaceMuted
                                                          : Theme.surface
                                border.width: modeCard.visualFocus ? 3
                                                                   : modeCard.selected ? 2 : 1
                                border.color: modeCard.visualFocus
                                              ? Theme.accentDark
                                              : modeCard.selected ? Theme.accent
                                                                  : Theme.border
                            }

                            contentItem: ColumnLayout {
                                spacing: 0

                                RowLayout {
                                    Layout.fillWidth: true
                                    visible: !panel.compact

                                    ModernIcon {
                                        name: modeCard.modelData.iconName
                                        visible: !panel.compact
                                        iconSize: 52
                                        iconColor: modeCard.selected
                                                   ? Theme.accent : Theme.accentDark
                                    }
                                    Item { Layout.fillWidth: true }
                                    Rectangle {
                                        width: 28
                                        height: 28
                                        radius: 14
                                        color: modeCard.selected ? Theme.accent : "transparent"
                                        border.color: modeCard.selected ? Theme.accent : Theme.controlBorder

                                        ModernIcon {
                                            anchors.centerIn: parent
                                            visible: modeCard.selected
                                            name: "check"
                                            iconSize: 16
                                            iconColor: Theme.surface
                                        }
                                    }
                                }

                                Label {
                                    text: modeCard.modelData.title
                                    color: Theme.primaryText
                                    font.pixelSize: panel.compact ? 16 : 22
                                    font.weight: Font.Bold
                                    Layout.fillWidth: true
                                    Layout.topMargin: panel.compact ? 0 : 20
                                    wrapMode: Text.Wrap
                                }
                                Label {
                                    text: modeCard.modelData.description
                                    color: Theme.secondaryText
                                    font.pixelSize: 14
                                    lineHeight: 1.35
                                    wrapMode: Text.WordWrap
                                    Layout.fillWidth: true
                                    Layout.topMargin: panel.compact ? 2 : 8
                                }
                                Rectangle {
                                    visible: !panel.compact
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 1
                                    Layout.topMargin: 22
                                    Layout.bottomMargin: 16
                                    color: Theme.divider
                                }

                                Repeater {
                                    model: !panel.compact ? (modeCard.modelData.bullets || []) : []

                                    delegate: RowLayout {
                                        required property string modelData
                                        Layout.fillWidth: true
                                        Layout.topMargin: 6
                                        spacing: 10

                                        Rectangle {
                                            width: 22
                                            height: 22
                                            radius: 11
                                            color: modeCard.selected
                                                   ? Theme.accent : Theme.surfaceBlue
                                            border.color: modeCard.selected
                                                          ? Theme.accent : Theme.controlBorderHover

                                            ModernIcon {
                                                anchors.centerIn: parent
                                                name: "check"
                                                iconSize: 13
                                                iconColor: modeCard.selected
                                                           ? Theme.surface : Theme.secondaryText
                                            }
                                        }
                                        Label {
                                            text: modelData
                                            color: Theme.secondaryText
                                            font.pixelSize: 13
                                            wrapMode: Text.WordWrap
                                            Layout.fillWidth: true
                                        }
                                    }
                                }
                                Item { visible: !panel.compact; Layout.fillHeight: true }
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: Theme.divider
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: panel.compact ? 10 : 22
                spacing: 14

                Item { Layout.fillWidth: true }
                AppButton {
                    objectName: "btn_mode_enter"
                    text: root.selectedOption.actionText || qsTr("进入工作区")
                    primary: true
                    implicitWidth: 132
                    enabled: root.selectedModeId.length > 0
                    onClicked: root.enterRequested(root.selectedModeId)
                }
            }
        }
    }
}
