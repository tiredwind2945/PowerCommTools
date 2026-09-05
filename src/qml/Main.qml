import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools

ApplicationWindow {
    width: 1280
    height: 800
    minimumWidth: 960
    minimumHeight: 600
    visible: true
    title: qsTr("PowerCommTools")
    color: Theme.windowBackground

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 224
            color: Theme.navigationBackground

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 20
                spacing: 12
                Label {
                    text: qsTr("PowerCommTools")
                    color: "white"
                    font.pixelSize: 21
                    font.bold: true
                }
                Label {
                    text: qsTr("电力通信工具集")
                    color: Theme.mutedText
                }
                Item {
                    Layout.preferredHeight: 16
                }
                Button {
                    Layout.fillWidth: true
                    text: qsTr("概览")
                }
                Item {
                    Layout.fillHeight: true
                }
                Label {
                    text: qsTr("基础框架 0.1.0")
                    color: Theme.mutedText
                    font.pixelSize: 12
                }
            }
        }

        AppPage {
            Layout.fillWidth: true
            Layout.fillHeight: true
            title: qsTr("工具概览")
            description: qsTr("Qt 6 + QML 应用地基已就绪。IEC104 等工具将在 PowerCommCore 完成 Qt 6 兼容后接入。")
        }
    }
}
