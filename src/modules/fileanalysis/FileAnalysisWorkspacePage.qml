pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PowerComm.FileAnalysis
import PowerComm.Controls

Item {
    id: root
    objectName: "page_fileanalysis_workspace"

    property bool sclOnly: false
    // Other hosts still use the regular workspace header.
    property bool desktopLayout: false
    readonly property bool hasDocumentTabs: documentModel.count > 1
                                            || documentModel.get(0).fileUrl.length > 0
    property int currentTabIndex: 0
    readonly property int tabCount: documentModel.count
    readonly property var activeDocument:
        documentRepeater.count > currentTabIndex && currentTabIndex >= 0
        ? documentRepeater.itemAt(currentTabIndex) : null

    onCurrentTabIndexChanged: Qt.callLater(root.ensureCurrentTabVisible)

    function normalizedFileUrl(fileUrl) {
        const value = fileUrl ? fileUrl.toString() : ""
        return Qt.platform.os === "windows" ? value.toLowerCase() : value
    }

    function fileNameFromUrl(fileUrl) {
        if (!fileUrl || fileUrl.length === 0)
            return qsTr("打开文件")
        const parts = fileUrl.toString().split("/")
        return decodeURIComponent(parts[parts.length - 1])
    }

    function findDocument(fileUrl) {
        const normalized = root.normalizedFileUrl(fileUrl)
        for (let index = 0; index < documentModel.count; ++index) {
            if (root.normalizedFileUrl(documentModel.get(index).fileUrl) === normalized)
                return index
        }
        return -1
    }

    function ensureCurrentTabVisible() {
        const tab = tabRepeater.itemAt(root.currentTabIndex)
        if (!tab)
            return
        if (tab.x < tabFlickable.contentX)
            tabFlickable.contentX = tab.x
        else if (tab.x + tab.width > tabFlickable.contentX + tabFlickable.width)
            tabFlickable.contentX = Math.min(
                        Math.max(0, tabFlickable.contentWidth - tabFlickable.width),
                        tab.x + tab.width - tabFlickable.width)
    }

    function openFileInTab(fileUrl) {
        const sourceUrl = fileUrl.toString()
        const normalized = root.normalizedFileUrl(sourceUrl)
        if (normalized.length === 0)
            return

        const existingIndex = root.findDocument(normalized)
        if (existingIndex >= 0) {
            root.currentTabIndex = existingIndex
            Qt.callLater(function() {
                const document = documentRepeater.itemAt(existingIndex)
                if (document && !document.loading && !document.hasDocument)
                    document.openSelectedFile(fileUrl)
            })
            return
        }

        const active = root.activeDocument
        if (active && !active.hasDocument && !active.loading
                && documentModel.get(root.currentTabIndex).fileUrl.length === 0) {
            const targetIndex = root.currentTabIndex
            documentModel.setProperty(targetIndex, "fileUrl", sourceUrl)
            Qt.callLater(function() {
                const document = documentRepeater.itemAt(targetIndex)
                if (document)
                    document.openSelectedFile(fileUrl)
            })
            return
        }

        documentModel.append({ "fileUrl": sourceUrl })
        const targetIndex = documentModel.count - 1
        root.currentTabIndex = targetIndex
        Qt.callLater(function() {
            const document = documentRepeater.itemAt(targetIndex)
            if (document)
                document.openSelectedFile(fileUrl)
        })
    }

    function chooseFile() {
        openDialog.open()
    }

    function closeTab(index) {
        if (index < 0 || index >= documentModel.count)
            return
        const document = documentRepeater.itemAt(index) as FileAnalysisPage
        if (document && document.loading)
            return

        if (documentModel.count === 1) {
            if (document)
                document.resetDocument()
            documentModel.setProperty(0, "fileUrl", "")
            root.currentTabIndex = 0
            return
        }

        let nextIndex = root.currentTabIndex
        if (index < root.currentTabIndex)
            --nextIndex
        else if (index === root.currentTabIndex)
            nextIndex = Math.min(index, documentModel.count - 2)
        documentModel.remove(index)
        root.currentTabIndex = Math.max(0, nextIndex)
    }

    function showSclComparison() {
        const opened = []
        let baselineIndex = -1
        for (let index = 0; index < documentRepeater.count; ++index) {
            const tab = documentRepeater.itemAt(index)
            if (!tab || !tab.hasDocument || tab.loading || tab.structuredActive)
                continue
            if (tab === root.activeDocument)
                baselineIndex = opened.length
            opened.push({ "controller": tab.activeController, "url": tab.sourceFileUrl.toString(),
                          "label": tab.filePath })
        }
        compareDialog.showSources(opened, baselineIndex)
    }

    SclCompareDialog {
        id: compareDialog
        onRequestLocate: function(url, category, path) {
            const index = root.findDocument(url)
            const tab = index >= 0 ? documentRepeater.itemAt(index) : null
            if (!tab) {
                compareDialog.reportLocationResult(false)
                return
            }
            const previous = root.currentTabIndex
            root.currentTabIndex = index
            const found = tab.locateSclComparisonObject(category, path)
            if (!found)
                root.currentTabIndex = previous
            compareDialog.reportLocationResult(found)
        }
    }

    function selectNextTab(offset) {
        if (documentModel.count < 2)
            return
        root.currentTabIndex = (root.currentTabIndex + offset + documentModel.count)
                               % documentModel.count
    }

    ListModel {
        id: documentModel
        ListElement { fileUrl: "" }
    }

    FileDialog {
        id: openDialog
        title: qsTr("打开工程数据文件")
        nameFilters: root.sclOnly ? [
            qsTr("SCL 文件（SCD / ICD / CID / SSD） (*.scd *.cid *.icd *.ssd)")
        ] : [
            qsTr("支持的文件 (*.scd *.cid *.icd *.ssd *.ccd *.rcd *.e *.cime *.xls *.xlsx *.csv *.cfg *.dat *.svg *.dwg)"),
            qsTr("SCL 文件（SCD / ICD / CID / SSD） (*.scd *.cid *.icd *.ssd)"),
            qsTr("CCD 装置配置 (*.ccd)"),
            qsTr("COMTRADE 录波 (*.cfg *.dat)"),
            qsTr("SVG 图形结构 (*.svg)"),
            qsTr("DWG 图纸 (*.dwg)"),
            qsTr("RCD 文件 (*.rcd)"),
            qsTr("CIM/E 文件 (*.e *.cime)"),
            qsTr("主站点表 (*.xls *.xlsx *.csv)"),
            qsTr("所有文件 (*)")
        ]
        onAccepted: root.openFileInTab(selectedFile)
    }

    Shortcut {
        sequence: "Ctrl+T"
        onActivated: root.chooseFile()
    }
    Shortcut {
        sequence: "Ctrl+W"
        onActivated: root.closeTab(root.currentTabIndex)
    }
    Shortcut {
        sequence: "Ctrl+Tab"
        onActivated: root.selectNextTab(1)
    }
    Shortcut {
        sequence: "Ctrl+Shift+Tab"
        onActivated: root.selectNextTab(-1)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: root.desktopLayout ? 12 : 16
        spacing: root.desktopLayout ? 6 : 8

        PageHeader {
            visible: !root.desktopLayout
            Layout.fillWidth: true
            title: qsTr("文件解析")
            subtitle: root.sclOnly ? qsTr("多文件模型浏览与校验工作区")
                                   : qsTr("多文件模型浏览、校验与点表转换工作区")
            iconName: "document"
            highlighted: true
            badgeText: root.sclOnly ? "SCD / ICD / CID / SSD"
                                    : qsTr("SCL/CCD · RCD · CIM/E · 点表 · CFG/DAT · SVG · DWG")

            AppButton {
                objectName: "btn_fileanalysis_open"
                text: qsTr("打开文件")
                iconName: "folder"
                primary: true
                onClicked: root.chooseFile()
            }
            AppButton {
                objectName: "btn_fileanalysis_validate"
                text: qsTr("文件校验")
                iconName: "check"
                enabled: root.activeDocument && root.activeDocument.hasDocument
                         && !root.activeDocument.loading
                onClicked: root.activeDocument.validateDocument()
            }
            AppButton {
                objectName: "btn_fileanalysis_reload"
                text: qsTr("重新加载")
                iconName: "refresh"
                enabled: root.activeDocument && root.activeDocument.hasDocument
                         && !root.activeDocument.loading
                onClicked: root.activeDocument.reloadDocument()
            }
            AppButton {
                text: qsTr("生成点表")
                visible: !root.sclOnly
                iconName: "report"
                primary: true
                enabled: false
                ToolTip.visible: hovered
                ToolTip.text: qsTr("将在点表转换阶段提供")
            }
        }

        Rectangle {
            id: documentBar
            objectName: "bar_fileanalysis_documents"
            Layout.fillWidth: true
            visible: !root.desktopLayout || root.hasDocumentTabs
            Layout.preferredHeight: root.desktopLayout ? 40 : 42
            radius: Theme.radiusSmall
            color: Theme.surface
            border.color: Theme.border

            Row {
                anchors.left: parent.left
                anchors.leftMargin: 6
                anchors.verticalCenter: parent.verticalCenter
                height: parent.height
                spacing: 5

                Flickable {
                    id: tabFlickable
                    width: Math.min(tabRow.width,
                                    Math.max(0, documentBar.width - addTabButton.width - 17
                                              - (documentActions.visible ? documentActions.width + 8 : 0)))
                    height: parent.height
                    contentWidth: tabRow.width
                    contentHeight: height
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    flickableDirection: Flickable.HorizontalFlick

                    Row {
                        id: tabRow
                        height: parent.height
                        spacing: 4

                        Repeater {
                            id: tabRepeater
                            model: documentModel

                            Rectangle {
                                id: tabDelegate
                                required property int index
                                required property string fileUrl
                                readonly property var documentItem:
                                    documentRepeater.count > index
                                    ? documentRepeater.itemAt(index) : null
                                readonly property bool active: root.currentTabIndex === index
                                width: root.desktopLayout
                                       ? Math.max(124, Math.min(230, tabName.implicitWidth + 72
                                                           + (tabDelegate.documentItem
                                                              && (tabDelegate.documentItem.validationErrorCount > 0
                                                                  || tabDelegate.documentItem.validationWarningCount > 0)
                                                              ? 52 : 0)))
                                       : 220
                                height: tabRow.height - 8
                                anchors.verticalCenter: parent.verticalCenter
                                radius: 7
                                color: active ? Theme.accentSoft
                                              : tabMouse.containsMouse ? Theme.surfaceMuted
                                                                       : "transparent"
                                border.color: active ? Theme.chipBorder : "transparent"
                                ToolTip.visible: tabMouse.containsMouse
                                                 && tabDelegate.fileUrl.length > 0
                                ToolTip.text: tabDelegate.fileUrl
                                ToolTip.delay: 500

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 9
                                    anchors.rightMargin: 4
                                    spacing: 6

                                    BusyIndicator {
                                        visible: tabDelegate.documentItem
                                                 && tabDelegate.documentItem.loading
                                        running: visible
                                        Layout.preferredWidth: 16
                                        Layout.preferredHeight: 16
                                    }
                                    ModernIcon {
                                        visible: !tabDelegate.documentItem
                                                 || !tabDelegate.documentItem.loading
                                        name: "document"
                                        iconSize: 15
                                        iconColor: tabDelegate.active ? Theme.accent
                                                                      : Theme.mutedText
                                    }
                                    Label {
                                        id: tabName
                                        Layout.fillWidth: true
                                        text: tabDelegate.documentItem
                                              ? tabDelegate.documentItem.fileName
                                              : root.fileNameFromUrl(tabDelegate.fileUrl)
                                        color: tabDelegate.active ? Theme.accentDark
                                                                  : Theme.secondaryText
                                        font.pixelSize: 12
                                        font.weight: tabDelegate.active ? Font.DemiBold
                                                                        : Font.Normal
                                        elide: Text.ElideMiddle
                                    }
                                    Label {
                                        visible: tabDelegate.documentItem
                                                 && tabDelegate.documentItem.validationErrorCount > 0
                                        text: "E " + (tabDelegate.documentItem
                                                       ? tabDelegate.documentItem.validationErrorCount : 0)
                                        color: Theme.danger
                                        font.pixelSize: 10
                                        font.weight: Font.Bold
                                    }
                                    Label {
                                        visible: tabDelegate.documentItem
                                                 && tabDelegate.documentItem.validationWarningCount > 0
                                        text: "W " + (tabDelegate.documentItem
                                                       ? tabDelegate.documentItem.validationWarningCount : 0)
                                        color: Theme.warningText
                                        font.pixelSize: 10
                                        font.weight: Font.Bold
                                    }
                                    AppToolButton {
                                        id: tabCloseButton
                                        objectName: "btn_fileanalysis_tab_close_" + tabDelegate.index
                                        Layout.preferredWidth: 26
                                        Layout.preferredHeight: 26
                                        enabled: !tabDelegate.documentItem
                                                 || !tabDelegate.documentItem.loading
                                        ToolTip.visible: hovered
                                        ToolTip.text: qsTr("关闭标签页 (Ctrl+W)")
                                        contentItem: ModernIcon {
                                            name: "close"
                                            iconSize: 13
                                            iconColor: Theme.mutedText
                                            opacity: tabCloseButton.enabled ? 1 : 0.4
                                        }
                                        background: Rectangle {
                                            radius: 5
                                            color: tabCloseButton.hovered ? Theme.surface : "transparent"
                                        }
                                        onClicked: root.closeTab(tabDelegate.index)
                                    }
                                }

                                MouseArea {
                                    id: tabMouse
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.rightMargin: 30
                                    anchors.top: parent.top
                                    anchors.bottom: parent.bottom
                                    hoverEnabled: true
                                    onClicked: root.currentTabIndex = tabDelegate.index
                                }
                            }
                        }
                    }
                }

                AppToolButton {
                    id: addTabButton
                    objectName: "btn_fileanalysis_tab_add"
                    width: 32
                    height: 32
                    anchors.verticalCenter: parent.verticalCenter
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("在新标签页中打开文件 (Ctrl+T)")
                    contentItem: ModernIcon {
                        name: "plus"
                        iconSize: 18
                        iconColor: Theme.accent
                    }
                    background: Rectangle {
                        radius: 6
                        color: addTabButton.hovered ? Theme.accentSoft : "transparent"
                    }
                    onClicked: root.chooseFile()
                }
            }

            RowLayout {
                id: documentActions
                visible: root.desktopLayout
                anchors.right: parent.right
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                spacing: 6

                AppButton {
                    objectName: "btn_fileanalysis_desktop_compare"
                    text: qsTr("版本对比")
                    compact: true
                    visible: root.activeDocument && root.activeDocument.hasDocument
                             && !root.activeDocument.structuredActive
                    enabled: root.activeDocument && !root.activeDocument.loading
                    onClicked: root.showSclComparison()
                }
                AppButton {
                    objectName: "btn_fileanalysis_desktop_validate"
                    text: qsTr("文件校验")
                    iconName: "check"
                    compact: true
                    enabled: root.activeDocument && root.activeDocument.hasDocument
                             && !root.activeDocument.loading
                    onClicked: root.activeDocument.validateDocument()
                }
                AppButton {
                    objectName: "btn_fileanalysis_desktop_reload"
                    text: qsTr("重新加载")
                    iconName: "refresh"
                    compact: true
                    enabled: root.activeDocument && root.activeDocument.hasDocument
                             && !root.activeDocument.loading
                    onClicked: root.activeDocument.reloadDocument()
                }
            }
        }

        StackLayout {
            id: documentStack
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: root.currentTabIndex

            Repeater {
                id: documentRepeater
                model: documentModel

                FileAnalysisPage {
                    required property int index
                    required property string fileUrl
                    embedded: true
                    desktopLayout: root.desktopLayout
                    sclOnly: root.sclOnly
                    sessionActive: root.currentTabIndex === index
                    onRequestOpen: root.chooseFile()
                }
            }
        }
    }
}
