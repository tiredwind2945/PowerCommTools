import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

Rectangle {
    id: root
    required property var navigationModel
    property int currentIndex: 0
    property string currentSubPage: ""
    property var subPageSelections: ({})
    property string expandedGroupKey: ""
    signal navigate(int index)
    signal navigateSubPage(int index, string childKey)

    function subPageFor(groupKey) {
        const remembered = root.subPageSelections
                           ? root.subPageSelections[groupKey] : undefined
        if (remembered !== undefined && remembered !== null
                && String(remembered).length > 0)
            return String(remembered)

        const currentEntry = root.navigationModel
                             ? root.navigationModel[root.currentIndex] : null
        return currentEntry && currentEntry.key === groupKey
                ? root.currentSubPage : ""
    }

    function expandCurrentGroup() {
        const entry = root.navigationModel
                      ? root.navigationModel[root.currentIndex] : null
        if (entry && entry.children && entry.children.length > 0)
            root.expandedGroupKey = entry.key
    }

    onCurrentIndexChanged: expandCurrentGroup()
    Component.onCompleted: expandCurrentGroup()

    // Windows 原生材质下用半透明底色让 Mica 透出，与标题栏半透明处理一致；
    // 颜色取自主题令牌，保证深色模式跟随主题切换。
    color: Qt.platform.os === "windows"
           ? Qt.rgba(Theme.navigationBackground.r, Theme.navigationBackground.g,
                     Theme.navigationBackground.b, 0.82)
           : Theme.navigationBackground
    border.color: Theme.divider

    ColumnLayout {
        anchors.fill: parent
        anchors.topMargin: 10
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        anchors.bottomMargin: 16
        spacing: 5

        Repeater {
            model: root.navigationModel

            delegate: ColumnLayout {
                id: navGroup
                property var entry: modelData
                property int navIndex: index
                objectName: "grp_navigation_" + entry.key
                readonly property bool hasChildren: entry.children !== undefined
                                                    && entry.children !== null
                                                    && entry.children.length > 0
                readonly property bool groupExpanded: hasChildren && root.expandedGroupKey === entry.key
                Layout.fillWidth: true
                spacing: 3

                Button {
                    id: navButton
                    objectName: "btn_navigation_" + navGroup.entry.key
                    readonly property bool selected: root.currentIndex === navGroup.navIndex
                    Layout.fillWidth: true
                    implicitHeight: 42
                    leftPadding: 45
                    rightPadding: navGroup.hasChildren ? 34 : 10
                    text: navGroup.entry.label
                    font.pixelSize: 13
                    font.weight: selected ? Font.DemiBold : Font.Medium
                    onClicked: {
                        if (!navGroup.hasChildren) {
                            root.navigate(navGroup.navIndex)
                            return
                        }

                        root.expandedGroupKey = navGroup.groupExpanded ? "" : navGroup.entry.key
                        if (!selected) {
                            const rememberedChild = root.subPageFor(navGroup.entry.key)
                            const childKey = rememberedChild.length > 0
                                           ? rememberedChild
                                           : navGroup.entry.children[0].key
                            root.navigateSubPage(navGroup.navIndex, childKey)
                        }
                    }

                    background: Rectangle {
                        radius: 8
                        color: navButton.selected
                               ? (navGroup.hasChildren ? Theme.accentSoft : Theme.accent)
                               : navButton.hovered ? Theme.accentSoft : "transparent"
                    }

                    contentItem: Text {
                        text: navButton.text
                        color: navButton.selected
                               ? (navGroup.hasChildren ? Theme.accentDark : "white")
                               : Theme.secondaryText
                        font: navButton.font
                        verticalAlignment: Text.AlignVCenter
                        horizontalAlignment: Text.AlignLeft
                        elide: Text.ElideRight
                    }

                    AppIcon {
                        anchors.left: parent.left
                        anchors.leftMargin: 15
                        anchors.verticalCenter: parent.verticalCenter
                        name: navGroup.entry.icon
                        iconSize: 17
                        iconColor: navButton.selected && !navGroup.hasChildren
                                   ? "white" : Theme.accentDark
                    }

                    AppIcon {
                        visible: navGroup.hasChildren
                        anchors.right: parent.right
                        anchors.rightMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        name: "chevron"
                        rotation: navGroup.groupExpanded ? 90 : 0
                        iconSize: 12
                        iconColor: navButton.selected ? Theme.accentDark : Theme.secondaryText
                    }
                }

                Repeater {
                    model: navGroup.hasChildren && navGroup.groupExpanded
                           ? navGroup.entry.children.length : 0

                    delegate: Button {
                        id: childButton
                        required property int index
                        property var childEntry: navGroup.entry.children[index]
                        readonly property bool selected: root.currentIndex === navGroup.navIndex
                                                         && root.subPageFor(navGroup.entry.key) === childEntry.key
                        objectName: "btn_navigation_" + childEntry.key
                        Layout.fillWidth: true
                        Layout.leftMargin: 18
                        implicitHeight: 36
                        leftPadding: 40
                        rightPadding: 8
                        text: childEntry.label
                        font.pixelSize: Theme.fontSmall
                        font.weight: selected ? Font.DemiBold : Font.Normal
                        onClicked: {
                            root.expandedGroupKey = navGroup.entry.key
                            root.navigateSubPage(navGroup.navIndex, childEntry.key)
                        }

                        background: Rectangle {
                            radius: Theme.radiusSmall
                            color: childButton.selected ? Theme.accentSoft
                                                       : childButton.hovered ? Theme.surfaceBlue
                                                                             : "transparent"
                            Rectangle {
                                visible: childButton.selected
                                anchors.left: parent.left
                                anchors.leftMargin: 2
                                anchors.verticalCenter: parent.verticalCenter
                                width: 3
                                height: 20
                                radius: 2
                                color: Theme.accent
                            }
                        }

                        contentItem: Text {
                            text: childButton.text
                            color: childButton.selected ? Theme.accentDark : Theme.secondaryText
                            font: childButton.font
                            verticalAlignment: Text.AlignVCenter
                            horizontalAlignment: Text.AlignLeft
                            elide: Text.ElideRight
                        }

                        AppIcon {
                            anchors.left: parent.left
                            anchors.leftMargin: 14
                            anchors.verticalCenter: parent.verticalCenter
                            name: childButton.childEntry.icon
                            iconSize: 14
                            iconColor: childButton.selected ? Theme.accent : Theme.secondaryText
                        }
                    }
                }
            }
        }

        Item {
            Layout.fillHeight: true
        }

        Label {
            Layout.leftMargin: 8
            text: "PowerCommTools\nv0.1.0"
            color: Theme.mutedText
            font.pixelSize: 11
            lineHeight: 1.35
        }
    }
}
