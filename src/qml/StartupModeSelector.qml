import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

Item {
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

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(Theme.windowBackground.r, Theme.windowBackground.g,
                       Theme.windowBackground.b, 0.92)
    }

    Rectangle {
        id: panel
        objectName: "pnl_mode_startup_selector"
        anchors.centerIn: parent
        width: Math.min(parent.width - 80, 1024)
        height: Math.min(parent.height - 64, 670)
        radius: Theme.radiusLarge
        color: Theme.surface
        border.color: Theme.border

        ColumnLayout {
            anchors.fill: parent
            anchors.leftMargin: 52
            anchors.rightMargin: 52
            anchors.topMargin: 44
            anchors.bottomMargin: 34
            spacing: 0

            Label {
                text: qsTr("选择工作模式")
                color: Theme.primaryText
                font.pixelSize: 30
                font.weight: Font.Bold
                Layout.fillWidth: true
            }
            Label {
                text: root.subtitle
                color: Theme.secondaryText
                font.pixelSize: 16
                Layout.topMargin: 8
                Layout.fillWidth: true
            }

            RowLayout {
                id: optionRow
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.topMargin: 26
                Layout.bottomMargin: 26
                spacing: 20
                uniformCellSizes: true

                Repeater {
                    model: root.options

                    delegate: AbstractButton {
                        id: modeCard
                        required property var modelData
                        readonly property bool selected:
                            root.selectedModeId === modelData["modeId"]

                        objectName: "btn_mode_" + modelData["modeId"]
                        text: modelData["title"]
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        leftPadding: 34
                        rightPadding: 34
                        topPadding: 26
                        bottomPadding: 24
                        hoverEnabled: true
                        focusPolicy: Qt.StrongFocus
                        Accessible.name: modelData["title"]
                        Accessible.description: modelData["description"]
                        onClicked: root.selectionRequested(modelData["modeId"])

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

                                ModernIcon {
                                    name: modeCard.modelData.iconName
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
                                font.pixelSize: 22
                                font.weight: Font.Bold
                                Layout.fillWidth: true
                                Layout.topMargin: 20
                            }
                            Label {
                                text: modeCard.modelData.description
                                color: Theme.secondaryText
                                font.pixelSize: 14
                                lineHeight: 1.35
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                                Layout.topMargin: 8
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 1
                                Layout.topMargin: 22
                                Layout.bottomMargin: 16
                                color: Theme.divider
                            }

                            Repeater {
                                model: modeCard.modelData.bullets || []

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
                            Item { Layout.fillHeight: true }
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
                Layout.topMargin: 22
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
