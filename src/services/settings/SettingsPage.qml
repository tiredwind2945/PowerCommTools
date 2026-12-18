import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services

Item {
    id: root
    readonly property string title: qsTr("Settings")
    property string logOperationState: ""
    property string logOperationDetail: ""
    signal openLogDirectoryRequested()
    signal exportDiagnosticBundleRequested(url target)

    function setLogOperationResult(state, detail) {
        logOperationState = state
        logOperationDetail = detail || ""
    }

    FileDialog {
        id: diagnosticBundleDialog
        title: qsTr("Export diagnostic bundle")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "zip"
        nameFilters: [qsTr("ZIP archive (*.zip)")]
        onAccepted: root.exportDiagnosticBundleRequested(selectedFile)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 18

        PageHeader {
            Layout.fillWidth: true
            title: root.title
            subtitle: qsTr("Application preferences")
            iconName: "settings"
        }
        Label {
            text: qsTr("Interface language")
            color: Theme.primaryText
            font.pixelSize: 16
        }
        AppComboBox {
            id: languageBox
            objectName: "cmb_settings_language"
            Layout.preferredWidth: 260
            readonly property var languageCodes: ["system", "zh-CN", "en", "ja", "ko", "fr"]
            translationContext: "SettingsPage"
            model: [QT_TR_NOOP("Follow system"), "简体中文", "English", "日本語", "한국어", "Français"]
            currentIndex: languageCodes.indexOf(LanguageService.language)
            Accessible.name: qsTr("Interface language")
            onActivated: index => {
                if (!LanguageService.setLanguage(languageCodes[index])) {
                    currentIndex = Qt.binding(() => languageCodes.indexOf(LanguageService.language))
                    languageError.visible = true
                } else {
                    languageError.visible = false
                }
            }
        }
        Label {
            Layout.fillWidth: true
            text: qsTr("Changes apply immediately. Active connections and workspace data are preserved.")
            wrapMode: Text.WordWrap
            color: Theme.secondaryText
        }
        Label {
            id: languageError
            Layout.fillWidth: true
            visible: false
            text: qsTr("Could not load the language resources. The previous language is still active.")
            wrapMode: Text.WordWrap
            color: Theme.danger
        }

        Label {
            text: qsTr("Diagnostics")
            color: Theme.primaryText
            font.pixelSize: 16
        }
        Panel {
            Layout.fillWidth: true
            Layout.preferredHeight: diagnosticsLayout.implicitHeight + 32

            ColumnLayout {
                id: diagnosticsLayout
                anchors.fill: parent
                spacing: 12

                Label {
                    Layout.fillWidth: true
                    text: qsTr("Process logs are stored in the application data directory. The diagnostic bundle contains logs and a basic environment summary, but not settings or opened documents.")
                    wrapMode: Text.WordWrap
                    color: Theme.secondaryText
                }
                RowLayout {
                    spacing: 10
                    AppButton {
                        objectName: "btn_settings_openlogs"
                        text: qsTr("Open log directory")
                        iconName: "folder"
                        onClicked: root.openLogDirectoryRequested()
                    }
                    AppButton {
                        objectName: "btn_settings_exportdiagnostics"
                        text: qsTr("Export diagnostic bundle")
                        iconName: "upload"
                        onClicked: diagnosticBundleDialog.open()
                    }
                    Item { Layout.fillWidth: true }
                }
                Label {
                    Layout.fillWidth: true
                    visible: root.logOperationState.length > 0
                    text: root.logOperationState === "opened"
                          ? qsTr("Log directory opened.")
                          : root.logOperationState === "exported"
                            ? qsTr("Diagnostic bundle exported.")
                            : root.logOperationState === "exporting"
                              ? qsTr("Exporting diagnostic bundle…")
                              : qsTr("Operation failed: %1").arg(root.logOperationDetail)
                    wrapMode: Text.WordWrap
                    color: root.logOperationState === "failed"
                           ? Theme.danger
                           : root.logOperationState === "exporting" ? Theme.secondaryText : Theme.success
                }
            }
        }
        Item { Layout.fillHeight: true }
    }
}
