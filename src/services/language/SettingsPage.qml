import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools

Item {
    id: root
    readonly property string title: qsTr("Settings")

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
            readonly property var languageCodes: ["system", "zh-CN", "en"]
            translationContext: "SettingsPage"
            model: [QT_TR_NOOP("Follow system"), "简体中文", "English"]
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
        Item { Layout.fillHeight: true }
    }
}
