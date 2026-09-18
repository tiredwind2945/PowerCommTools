import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls
import PowerComm.Services
import PowerComm.IEC104

Item {
    id: root
    objectName: "page_104_loganalysis"
    required property CommunicationLogController clientLogController
    required property CommunicationLogController serverLogController

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Label {
                text: qsTr("Communication log analysis")
                color: Theme.primaryText
                font.pixelSize: Theme.fontSection
                font.weight: Font.Bold
            }
            Label {
                Layout.fillWidth: true
                text: qsTr("Inspect current IEC104 client and server sessions in one workspace")
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
                elide: Text.ElideRight
            }
            Label {
                text: qsTr("Log source")
                color: Theme.secondaryText
                font.pixelSize: Theme.fontSmall
            }
            AppComboBox {
                id: sourceSelector
                objectName: "cmb_104_log_source"
                Layout.preferredWidth: 156
                translationContext: "Iec104LogAnalysisPage"
                model: [QT_TR_NOOP("Client session"), QT_TR_NOOP("Server session")]
                Accessible.name: qsTr("Log source")
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: sourceSelector.currentIndex

            CommunicationLogPanel {
                objectName: "pnl_104_loganalysis_client"
                logController: root.clientLogController
                detailsExpanded: true
            }
            CommunicationLogPanel {
                objectName: "pnl_104_loganalysis_server"
                logController: root.serverLogController
                detailsExpanded: true
            }
        }
    }
}
