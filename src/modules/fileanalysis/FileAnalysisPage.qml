pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PowerComm.FileAnalysis
import PowerComm.Controls

Item {
    id: root

    property bool embedded: false
    property bool desktopLayout: false
    property bool sclOnly: false
    property bool sessionActive: true
    readonly property url sourceFileUrl: session.sourceFileUrl
    readonly property bool structuredActive: session.structuredActive
    readonly property var activeController: session.activeController
    readonly property bool loading: session.loading
    readonly property bool hasDocument: session.hasDocument
    readonly property bool loadFailed: !loading && !hasDocument
                                       && sourceFileUrl.toString().length > 0 && session.errorMessage.length > 0
    readonly property bool svgActive: structuredActive && session.structuredController.viewerKind === "svg"
    readonly property bool dwgActive: structuredActive && session.structuredController.viewerKind === "dwg"
    readonly property bool comtradeActive: structuredActive
                                            && session.structuredController.viewerKind === "comtrade"
    property bool svgStructureVisible: false
    property bool comtradeTableVisible: false
    onLoadingChanged: {
        if (loading) {
            svgStructureVisible = false
            comtradeTableVisible = false
        }
    }
    readonly property string fileName: session.fileName
    readonly property string filePath: activeController.filePath
    readonly property string fileType: session.fileType
    readonly property int validationErrorCount:
        activeController.validationSummary.errorCount || 0
    readonly property int validationWarningCount:
        activeController.validationSummary.warningCount || 0
    property alias dataObjectTableView: scdBrowser.dataObjectTableView
    signal requestOpen()

    onSessionActiveChanged: {
        if (!sessionActive)
            validationPanel.close()
    }

    function openSelectedFile(fileUrl) {
        return session.openFile(fileUrl)
    }

    function resetDocument() {
        if (session.closeFile())
            validationPanel.close()
    }

    function locateSclComparisonObject(category, path) {
        return scdBrowser.locateComparisonObject(category, path)
    }

    function validateDocument() {
        if (session.validateCurrentFile())
            validationPanel.open()
    }

    function reloadDocument() {
        session.reload()
    }

    function requestOpenFile() {
        if (embedded)
            requestOpen()
        else
            openDialog.open()
    }

    FileAnalysisSession {
        id: session
    }

    FileDialog {
        id: openDialog
        title: qsTr("打开工程数据文件")
        nameFilters: [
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
        onAccepted: root.openSelectedFile(selectedFile)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: root.embedded ? 0 : 16
        spacing: 8

        PageHeader {
            visible: !root.embedded
            Layout.fillWidth: true
            title: qsTr("文件解析")
            subtitle: qsTr("电力标准化文件解析、校验与点表转换工具")
            iconName: "document"
            highlighted: true
            badgeText: qsTr("SCL/CCD · RCD · CIM/E · 点表 · CFG/DAT · SVG · DWG")

            AppButton {
                objectName: "btn_fileanalysis_open"
                text: qsTr("打开文件")
                iconName: "folder"
                primary: true
                enabled: !root.activeController.loading
                onClicked: openDialog.open()
            }
            AppButton {
                objectName: "btn_fileanalysis_validate"
                text: qsTr("文件校验")
                iconName: "check"
                enabled: root.activeController.hasDocument && !root.activeController.loading
                onClicked: root.validateDocument()
            }
            AppButton {
                text: qsTr("重新加载")
                iconName: "refresh"
                enabled: root.activeController.hasDocument && !root.activeController.loading
                onClicked: root.reloadDocument()
            }
            AppButton {
                text: qsTr("生成点表")
                iconName: "report"
                primary: true
                enabled: false
                ToolTip.visible: hovered
                ToolTip.text: qsTr("将在点表转换阶段提供")
            }
        }

        Rectangle {
            visible: root.desktopLayout
                     ? root.hasDocument && session.errorMessage.length > 0
                     : root.activeController.loading || session.errorMessage.length > 0
                       || session.statusMessage.length > 0
            Layout.fillWidth: true
            Layout.preferredHeight: 34
            radius: Theme.radiusSmall
            color: session.errorMessage.length > 0 ? Theme.dangerSoft
                                                       : root.activeController.loading ? Theme.accentSoft
                                                                            : Theme.surfaceMuted
            border.color: session.errorMessage.length > 0 ? Theme.dangerBorder : Theme.border

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 11
                anchors.rightMargin: 11
                spacing: 8

                BusyIndicator {
                    visible: root.activeController.loading
                    running: visible
                    Layout.preferredWidth: 18
                    Layout.preferredHeight: 18
                }
                ModernIcon {
                    visible: !root.activeController.loading
                    name: session.errorMessage.length > 0 ? "pulse" : "check"
                    iconSize: 16
                    iconColor: session.errorMessage.length > 0 ? Theme.danger : Theme.success
                }
                Label {
                    Layout.fillWidth: true
                    text: session.errorMessage.length > 0 ? session.errorMessage
                                                              : session.statusMessage
                    color: session.errorMessage.length > 0 ? Theme.danger : Theme.secondaryText
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }
                AppToolButton {
                    id: statusCloseButton
                    objectName: "btn_fileanalysis_status_close"
                    visible: root.activeController.hasDocument && !root.activeController.loading
                    Layout.preferredWidth: 28
                    Layout.preferredHeight: 28
                    Layout.maximumHeight: 28
                    Layout.alignment: Qt.AlignVCenter
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("收起此消息")
                    contentItem: ModernIcon {
                        name: "close"
                        iconSize: 13
                        iconColor: Theme.mutedText
                    }
                    background: Rectangle {
                        radius: 5
                        color: statusCloseButton.hovered ? Theme.surface : "transparent"
                    }
                    onClicked: session.dismissStatusMessage()
                }
            }
        }

        Component {
            id: svgModeControls
            RowLayout {
                spacing: 5
                AppButton {
                    objectName: "btn_svg_original"
                    text: qsTr("原图")
                    compact: root.desktopLayout
                    primary: !root.svgStructureVisible
                    onClicked: root.svgStructureVisible = false
                }
                AppButton {
                    objectName: "btn_svg_structure"
                    text: qsTr("节点与属性")
                    compact: root.desktopLayout
                    primary: root.svgStructureVisible
                    onClicked: root.svgStructureVisible = true
                }
            }
        }

        RowLayout {
            visible: root.hasDocument && root.svgActive
                     && (!root.desktopLayout || root.svgStructureVisible)
            Layout.fillWidth: true
            Label {
                visible: !root.desktopLayout
                Layout.fillWidth: true
                text: root.fileName
                color: Theme.primaryText
                elide: Text.ElideMiddle
            }
            Loader {
                active: parent.visible
                sourceComponent: svgModeControls
            }
            Item { visible: root.desktopLayout; Layout.fillWidth: true }
        }

        SvgFileBrowser {
            objectName: "pnl_svg_browser"
            visible: root.hasDocument && root.svgActive && !root.svgStructureVisible
            Layout.fillWidth: true
            Layout.fillHeight: true
            source: root.hasDocument && root.svgActive ? root.sourceFileUrl : ""
            leadingControls: root.desktopLayout ? svgModeControls : null
        }

        DwgFileBrowser {
            objectName: "pnl_dwg_browser"
            visible: root.hasDocument && root.dwgActive
            Layout.fillWidth: true
            Layout.fillHeight: true
            source: root.hasDocument && root.dwgActive ? root.sourceFileUrl : ""
            compactLayout: root.desktopLayout
        }

        RowLayout {
            visible: root.hasDocument && root.comtradeActive
            Layout.fillWidth: true
            Label {
                visible: !root.desktopLayout
                Layout.fillWidth: true
                text: root.fileName
                color: Theme.primaryText
                elide: Text.ElideMiddle
            }
            AppButton {
                objectName: "btn_comtrade_waveform"
                text: qsTr("波形")
                primary: !root.comtradeTableVisible
                onClicked: root.comtradeTableVisible = false
            }
            AppButton {
                objectName: "btn_comtrade_table"
                text: qsTr("数据表")
                primary: root.comtradeTableVisible
                onClicked: root.comtradeTableVisible = true
            }
            Item { visible: root.desktopLayout; Layout.fillWidth: true }
        }

        ComtradeWaveformBrowser {
            objectName: "pnl_comtrade_waveform"
            visible: root.hasDocument && root.comtradeActive && !root.comtradeTableVisible
            Layout.fillWidth: true
            Layout.fillHeight: true
            controller: session.structuredController
        }

        StructuredFileBrowser {
            visible: root.hasDocument && root.structuredActive
                     && !root.dwgActive
                     && (!root.svgActive || root.svgStructureVisible)
                     && (!root.comtradeActive || root.comtradeTableVisible)
            Layout.fillWidth: true
            Layout.fillHeight: true
            controller: session.structuredController
        }

        Rectangle {
            objectName: "pnl_fileanalysis_empty"
            visible: !root.hasDocument
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.radius
            color: Theme.surface
            border.color: Theme.border

            ColumnLayout {
                anchors.centerIn: parent
                width: Math.min(420, parent.width - 40)
                spacing: 10

                BusyIndicator {
                    visible: root.loading
                    running: visible
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 42
                    Layout.preferredHeight: 42
                }
                Rectangle {
                    visible: !root.loading
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 62
                    Layout.preferredHeight: 62
                    radius: 16
                    color: Theme.accentSoft
                    ModernIcon {
                        anchors.centerIn: parent
                        name: "document"
                        iconSize: 30
                        iconColor: Theme.accent
                    }
                }
                Label {
                    Layout.fillWidth: true
                    objectName: "lbl_fileanalysis_placeholder_title"
                    text: root.loading ? qsTr("正在解析文件…")
                          : root.loadFailed ? qsTr("无法解析文件：%1").arg(root.fileName)
                                            : qsTr("还没有打开文件")
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter
                    color: Theme.primaryText
                    font.pixelSize: 18
                    font.weight: Font.Bold
                }
                Label {
                    Layout.fillWidth: true
                    text: root.loading
                          ? root.fileName
                          : root.loadFailed ? session.errorMessage
                          : root.sclOnly ? qsTr("打开 SCD、ICD、CID 或 SSD 文件开始浏览")
                                         : qsTr("打开 SCL/CCD、RCD、CIM/E、点表、CFG/DAT、SVG 或 DWG 开始浏览")
                    horizontalAlignment: Text.AlignHCenter
                    color: Theme.secondaryText
                    font.pixelSize: 13
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                }
                AppButton {
                    objectName: "btn_fileanalysis_empty_open"
                    visible: !root.loading
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("打开文件")
                    iconName: "folder"
                    primary: true
                    onClicked: root.requestOpenFile()
                }
            }
        }

        ScdFileBrowser {
            id: scdBrowser
            visible: root.hasDocument && !root.structuredActive
            Layout.fillWidth: true
            Layout.fillHeight: true
            controller: session.scdController
            compactWorkspace: root.desktopLayout
        }

        Rectangle {
            objectName: "bar_fileanalysis_status_footer"
            visible: root.desktopLayout && root.hasDocument && session.statusMessage.length > 0
                     && !root.loading && session.errorMessage.length === 0
            Layout.fillWidth: true
            Layout.preferredHeight: 26
            radius: Theme.radiusSmall
            color: Theme.surfaceMuted
            border.color: Theme.divider

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 5
                spacing: 6
                ModernIcon { name: "check"; iconSize: 14; iconColor: Theme.successText }
                Label {
                    Layout.fillWidth: true
                    text: session.statusMessage
                    textFormat: Text.PlainText
                    color: Theme.secondaryText
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }
                AppToolButton {
                    id: dismissFooter
                    objectName: "btn_fileanalysis_footer_close"
                    Layout.preferredWidth: 22
                    Layout.preferredHeight: 22
                    Accessible.name: qsTr("收起此消息")
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("收起此消息")
                    contentItem: ModernIcon {
                        name: "close"
                        iconSize: 12
                        iconColor: Theme.secondaryText
                    }
                    onClicked: session.dismissStatusMessage()
                }
            }
        }
    }

    ValidationIssuesPanel {
        id: validationPanel
        anchors.fill: parent
        controller: root.activeController
    }
}
