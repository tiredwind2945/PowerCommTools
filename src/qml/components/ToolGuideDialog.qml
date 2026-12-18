import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

AppDialog {
    id: root
    required property string guideKey
    required property var chapters
    objectName: "dlg_" + guideKey + "_documentation"
    modal: true
    width: parent ? Math.min(1040, parent.width - 32) : 1040
    height: parent ? Math.min(720, parent.height - 48) : 720
    standardButtons: Dialog.Close

    property int initialChapter: 0
    property int selectedChapter: initialChapter
    readonly property bool narrow: width < 730
    readonly property var currentChapter: chapters[selectedChapter] ?? chapters[0]
    readonly property string query: search.text.trim().toLowerCase()
    readonly property var matches: {
        const results = []
        for (let i = 0; i < chapters.length; ++i) {
            const chapter = chapters[i]
            const offset = chapter.body.toLowerCase().indexOf(query)
            if (query.length === 0 || offset >= 0
                    || chapter.title.toLowerCase().indexOf(query) >= 0) {
                const start = Math.max(0, offset - 12)
                const snippet = query.length > 0 && offset >= 0
                    ? (start > 0 ? "…" : "") + chapter.body.slice(start, offset + 35)
                        .replace(/[\n\r#*`]/g, " ").replace(/ +/g, " ").trim()
                    : ""
                results.push({ index: i, title: chapter.title, snippet: snippet })
            }
        }
        return results
    }

    function selectChapter(index: int) {
        if (index >= 0 && index < chapters.length) {
            selectedChapter = index
            scroll.contentItem.contentY = 0
            const term = query
            Qt.callLater(function() {
                if (root.selectedChapter !== index || root.query !== term || !root.visible)
                    return
                const plain = chapterText.getText(0, chapterText.length)
                const offset = term.length > 0 ? plain.toLowerCase().indexOf(term) : -1
                if (offset < 0) {
                    chapterText.deselect()
                    return
                }
                chapterText.select(offset, offset + term.length)
                const hit = chapterText.positionToRectangle(offset)
                const top = chapterText.y + hit.y - 36
                scroll.contentItem.contentY = Math.max(0,
                    Math.min(top, scroll.contentItem.contentHeight - scroll.availableHeight))
            })
        }
    }

    onQueryChanged: if (query.length === 0) chapterText.deselect()

    contentItem: GridLayout {
        columns: root.narrow ? 1 : 2
        columnSpacing: 14
        rowSpacing: 10

        Panel {
            Layout.fillWidth: root.narrow
            Layout.preferredWidth: root.narrow ? 0 : 222
            Layout.fillHeight: !root.narrow
            Layout.preferredHeight: root.narrow ? 140 : 0
            contentPadding: 8

            ColumnLayout {
                anchors.fill: parent
                spacing: 6
                Label {
                    text: qsTr("文档目录")
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontSection
                    font.weight: Font.DemiBold
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    AppTextField {
                        id: search
                        objectName: "le_" + root.guideKey + "_documentation_search"
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        placeholderText: qsTr("搜索标题和正文")
                        Accessible.name: qsTr("搜索文档")
                        onAccepted: {
                            if (root.matches.length > 0)
                                root.selectChapter(root.matches[0].index)
                        }
                    }
                    AppButton {
                        objectName: "btn_" + root.guideKey + "_documentation_clear"
                        visible: search.text.length > 0
                        compact: true
                        text: qsTr("清除")
                        onClicked: {
                            search.clear()
                            search.forceActiveFocus()
                        }
                    }
                }

                Label {
                    Layout.fillWidth: true
                    visible: root.query.length > 0
                    text: root.matches.length > 0 ? qsTr("找到 %1 个章节").arg(root.matches.length)
                                                   : qsTr("没有找到匹配内容")
                    font.pixelSize: Theme.fontSmall
                    color: Theme.secondaryText
                    elide: Text.ElideRight
                }

                ListView {
                    id: directory
                    objectName: "lsv_" + root.guideKey + "_documentation_directory"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 3
                    boundsBehavior: Flickable.StopAtBounds
                    model: root.matches
                    ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }

                    delegate: Button {
                        id: entry
                        required property var modelData
                        readonly property bool selected: root.selectedChapter === modelData.index
                        width: directory.width
                        height: modelData.snippet ? 54 : 36
                        hoverEnabled: true
                        text: modelData.title
                        Accessible.name: text
                        onClicked: root.selectChapter(modelData.index)
                        background: Rectangle {
                            radius: Theme.radiusSmall
                            color: entry.selected ? Theme.accentSoft
                                : entry.hovered ? Theme.surfaceMuted : Theme.surface
                            border.color: entry.visualFocus ? Theme.accent : "transparent"
                        }
                        contentItem: ColumnLayout {
                            spacing: 2
                            Label {
                                Layout.fillWidth: true
                                text: entry.text
                                textFormat: Text.PlainText
                                font.weight: entry.selected ? Font.DemiBold : Font.Normal
                                color: entry.selected ? Theme.accentDark : Theme.primaryText
                                elide: Text.ElideRight
                            }
                            Label {
                                Layout.fillWidth: true
                                visible: text.length > 0
                                text: entry.modelData.snippet
                                textFormat: Text.PlainText
                                font.pixelSize: Theme.fontSmall
                                color: Theme.secondaryText
                                elide: Text.ElideRight
                            }
                        }
                    }
                }
            }
        }

        ScrollView {
            id: scroll
            objectName: "scv_" + root.guideKey + "_documentation_body"
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ScrollBar.vertical: AppScrollBar {
                parent: scroll
                anchors.top: parent.top
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                policy: ScrollBar.AsNeeded
            }

            ColumnLayout {
                width: scroll.availableWidth
                spacing: 10

                Label {
                    Layout.fillWidth: true
                    Layout.leftMargin: 10
                    Layout.rightMargin: 10
                    text: root.currentChapter.title
                    textFormat: Text.PlainText
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontSection
                    font.weight: Font.Bold
                    wrapMode: Text.Wrap
                }
                TextArea {
                    id: chapterText
                    objectName: "txt_" + root.guideKey + "_documentation"
                    Layout.fillWidth: true
                    padding: 10
                    readOnly: true
                    selectByMouse: true
                    persistentSelection: true
                    textFormat: TextEdit.MarkdownText
                    wrapMode: TextEdit.Wrap
                    text: root.currentChapter.body
                    onLinkActivated: link => {
                        if (chapterImage.visible && link.includes("images/")
                                && link.split("/").pop() === root.currentChapter.image.split("/").pop())
                            scroll.contentItem.contentY = Math.max(0, Math.min(chapterImage.y - 16,
                                scroll.contentItem.contentHeight - scroll.availableHeight))
                    }
                    color: Theme.primaryText
                    font.pixelSize: Theme.fontBody
                    background: null
                }
                Image {
                    id: chapterImage
                    objectName: "img_" + root.guideKey + "_documentation"
                    Layout.fillWidth: true
                    Layout.leftMargin: 10
                    Layout.rightMargin: 10
                    Layout.preferredHeight: sourceSize.width > 0 ? width * sourceSize.height / sourceSize.width : 0
                    source: root.currentChapter.image
                    visible: status === Image.Ready
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                    mipmap: true
                }
                Label {
                    Layout.fillWidth: true
                    Layout.leftMargin: 10
                    Layout.rightMargin: 10
                    visible: root.currentChapter.image.length > 0
                    text: root.currentChapter.caption ?? ""
                    font.pixelSize: Theme.fontSmall
                    color: Theme.secondaryText
                    wrapMode: Text.Wrap
                }
            }
        }
    }
}
