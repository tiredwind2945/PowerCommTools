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

        Loader {
            id: logPanelLoader
            Layout.fillWidth: true
            Layout.fillHeight: true
            active: root.visible
            sourceComponent: sourceSelector.currentIndex === 0
                             ? clientLogPanelComponent : serverLogPanelComponent
        }

        Component {
            id: clientLogPanelComponent
            CommunicationLogPanel {
                objectName: "pnl_104_loganalysis_client"
                // 整页铺满日志，没有可压缩的高度，关掉整卡折叠入口。
                collapsible: false
                logController: root.clientLogController
                detailsExpanded: true
                active: root.visible
            }
        }

        Component {
            id: serverLogPanelComponent
            CommunicationLogPanel {
                objectName: "pnl_104_loganalysis_server"
                collapsible: false
                logController: root.serverLogController
                detailsExpanded: true
                active: root.visible
            }
        }
    }
}
