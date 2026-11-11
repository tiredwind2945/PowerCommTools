import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.IEC61850

Item {
    id: root

    required property var iedModel
    required property string title
    required property string statusText
    required property string fileName
    required property string currentIedName
    required property int iedCount
    required property bool hasModel

    property bool interactionEnabled: true
    property string viewMode: "client"
    property bool clientConnected: false
    property bool clientConnecting: false
    property var clientIedStates: ({})
    property var activeIedNames: []
    property var iedSessionCounts: ({})
    property bool showFullModelAction: false
    property string searchObjectName
    property string listObjectName
    property string searchPlaceholder
    property string emptyText
    property string noMatchText
    property string footerText
    property string fullModelActionText
    property string fullModelActionObjectName

    signal searchTextEdited(string text)
    signal iedActivated(int row)
    signal fullModelRequested()

    function activeServerIed(iedName) {
        return viewMode === "server" && activeIedNames.indexOf(iedName) >= 0
    }

    function sessionCount(iedName) {
        const count = iedSessionCounts[iedName]
        return count === undefined ? 0 : Number(count)
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 42
            Layout.leftMargin: 12
            Layout.rightMargin: 12

            Label {
                Layout.fillWidth: true
                text: root.title
                color: Theme.primaryText
                font.pixelSize: Theme.fontSection
                font.weight: Font.Bold
                elide: Text.ElideRight
            }
            Label {
                text: root.statusText
                color: Theme.mutedText
                font.pixelSize: Theme.fontSmall
                font.weight: Font.Medium
            }
        }

        AppTextField {
            objectName: root.searchObjectName
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.controlHeight
            Layout.leftMargin: 12
            Layout.rightMargin: 12
            Layout.bottomMargin: 10
            placeholderText: root.searchPlaceholder
            font.pixelSize: Theme.fontBody
            leftPadding: 30
            onTextEdited: root.searchTextEdited(text)

            AppIcon {
                anchors.left: parent.left
                anchors.leftMargin: 9
                anchors.verticalCenter: parent.verticalCenter
                name: "search"
                iconSize: Theme.iconSmall
                iconColor: Theme.mutedText
            }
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

                AppIcon {
                    name: "document"
                    iconSize: Theme.iconControl
                    iconColor: Theme.accent
                }
                Label {
                    Layout.fillWidth: true
                    text: root.fileName
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontSmall
                    font.weight: Font.DemiBold
                    elide: Text.ElideMiddle
                }
            }
        }

        ListView {
            id: iedList
            objectName: root.listObjectName
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: root.iedModel
            ScrollBar.vertical: AppScrollBar {
                policy: ScrollBar.AsNeeded
            }

            delegate: Rectangle {
                id: iedRow
                required property int index
                required property string iedName
                required property string iedDescription
                required property string manufacturer
                required property string iedAddress

                readonly property bool selected: iedName === root.currentIedName
                readonly property string clientState: root.clientIedStates[iedName] || ""
                readonly property bool connecting: root.viewMode === "client"
                    && (clientState === "connecting" || (selected && root.clientConnecting))
                readonly property bool active: root.viewMode === "client"
                    ? clientState === "connected" || (selected && root.clientConnected)
                    : root.activeServerIed(iedName)
                readonly property int sessions: root.viewMode === "server"
                    ? root.sessionCount(iedName) : 0
                readonly property string runtimeStatus: connecting ? qsTr("正在连接")
                    : active && root.viewMode === "client" ? qsTr("已连接")
                    : active && sessions > 0 ? qsTr("%1 个会话").arg(sessions)
                    : active ? qsTr("运行中") : ""
                readonly property string descriptionText: iedDescription || manufacturer
                readonly property string secondaryText: iedAddress.length > 0
                    ? iedAddress + (descriptionText.length > 0 ? " · " + descriptionText : "")
                    : descriptionText

                width: iedList.width
                height: 54
                color: selected ? Theme.accentSoft
                    : iedMouse.containsMouse ? Theme.surfaceMuted : Theme.surface
                border.width: activeFocus ? 2 : 0
                border.color: Theme.accent
                activeFocusOnTab: root.interactionEnabled
                Accessible.role: Accessible.Button
                Accessible.name: iedRow.secondaryText.length > 0
                    ? iedRow.iedName + "，" + iedRow.secondaryText : iedRow.iedName

                Rectangle {
                    visible: iedRow.selected
                    anchors.left: parent.left
                    width: 3
                    height: parent.height
                    color: Theme.accent
                }
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 13
                    anchors.rightMargin: 9
                    spacing: 9

                    AppIcon {
                        name: "computer"
                        iconSize: Theme.iconControl
                        iconColor: iedRow.selected ? Theme.accent : Theme.secondaryText
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 6

                            Label {
                                Layout.fillWidth: true
                                text: iedRow.iedName
                                color: Theme.primaryText
                                font.pixelSize: Theme.fontBody
                                font.weight: iedRow.selected ? Font.DemiBold : Font.Medium
                                elide: Text.ElideRight
                            }
                            RowLayout {
                                visible: iedRow.runtimeStatus.length > 0
                                spacing: 4

                                Rectangle {
                                    Layout.preferredWidth: 7
                                    Layout.preferredHeight: 7
                                    radius: 4
                                    color: iedRow.connecting ? Theme.warning : Theme.success
                                }
                                Label {
                                    objectName: "lbl_61850_iedstatus_" + iedRow.iedName
                                    text: iedRow.runtimeStatus
                                    color: iedRow.connecting ? Theme.warning : Theme.success
                                    font.pixelSize: Theme.fontSmall
                                    font.weight: Font.DemiBold
                                }
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: iedRow.secondaryText.length > 0 ? iedRow.secondaryText : "—"
                            color: Theme.mutedText
                            font.pixelSize: Theme.fontSmall
                            elide: Text.ElideRight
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
                MouseArea {
                    id: iedMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: root.interactionEnabled ? Qt.PointingHandCursor : Qt.ForbiddenCursor
                    onClicked: if (root.interactionEnabled) root.iedActivated(iedRow.index)
                }
                Keys.onSpacePressed: if (root.interactionEnabled) root.iedActivated(iedRow.index)
                Keys.onReturnPressed: if (root.interactionEnabled) root.iedActivated(iedRow.index)
            }

            Label {
                anchors.centerIn: parent
                width: parent.width - 30
                visible: iedList.count === 0
                text: root.hasModel ? root.noMatchText : root.emptyText
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                color: Theme.mutedText
                font.pixelSize: Theme.fontBody
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: Theme.divider
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 52
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            spacing: 8

            Label {
                Layout.fillWidth: true
                text: root.footerText
                color: Theme.mutedText
                font.pixelSize: Theme.fontSmall
                elide: Text.ElideRight
            }
            AppButton {
                objectName: root.fullModelActionObjectName
                visible: root.showFullModelAction
                text: root.fullModelActionText
                iconName: "tree"
                compact: true
                subtle: true
                enabled: root.iedCount > 0
                onClicked: root.fullModelRequested()
            }
        }
    }
}
