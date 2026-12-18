import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

Panel {
    id: root
    required property var serialPorts
    required property bool serialOpen
    required property bool ready
    required property string statusText
    required property string connectText
    required property string disconnectText
    required property string portObjectName
    required property string actionObjectName
    property bool selectFirstPort: true
    readonly property bool compactTools: width < 1114
    signal refreshRequested()
    signal connectRequested(string portName, int baudRate, int parity, int stopBits,
                            string linkAddress, string commonAddress)
    signal disconnectRequested()

    component FieldLabel: Label {
        color: Theme.secondaryText
        font.pixelSize: Theme.fontSmall
    }

    Layout.fillWidth: true
    Layout.preferredHeight: root.compactTools ? 104 : 66
    contentPadding: 10

    GridLayout {
        anchors.fill: parent
        columns: root.compactTools ? 1 : 2
        columnSpacing: 10
        rowSpacing: 6

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            FieldLabel { text: qsTr("串口") }
            AppComboBox {
                id: port
                objectName: root.portObjectName
                Layout.preferredWidth: 129
                model: root.serialPorts
                currentIndex: root.selectFirstPort && count > 0 ? 0 : -1
                displayText: currentIndex >= 0 ? currentText : (count > 0 ? qsTr("请选择串口") : qsTr("未发现串口"))
                enabled: !root.serialOpen
                Accessible.name: qsTr("串口")
            }
            AppButton {
                iconName: "refresh"
                compact: true
                text: qsTr("刷新")
                enabled: !root.serialOpen
                onClicked: {
                    const previous = port.currentText
                    root.refreshRequested()
                    const found = root.serialPorts.indexOf(previous)
                    port.currentIndex = found >= 0 ? found : (root.selectFirstPort && port.count > 0 ? 0 : -1)
                }
            }
            FieldLabel { text: qsTr("波特率") }
            AppComboBox {
                id: baud
                Layout.preferredWidth: 86
                model: ["9600", "19200"]
                enabled: !root.serialOpen
                Accessible.name: qsTr("波特率")
            }
            FieldLabel { text: qsTr("帧格式") }
            AppComboBox {
                id: framing
                Layout.preferredWidth: 84
                model: ["8-E-1", "8-N-1", "8-O-1", "8-N-2"]
                enabled: !root.serialOpen
                Accessible.name: qsTr("帧格式")
            }
            FieldLabel { text: qsTr("链路地址") }
            AppTextField {
                id: linkAddress
                Layout.preferredWidth: 48
                enabled: !root.serialOpen
                text: "1"
                validator: IntValidator { bottom: 0; top: 254 }
                Accessible.name: qsTr("链路地址")
            }
            FieldLabel { text: qsTr("公共地址") }
            AppTextField {
                id: commonAddress
                Layout.preferredWidth: 48
                enabled: !root.serialOpen
                text: linkAddress.text
                validator: IntValidator { bottom: 0; top: 254 }
                Accessible.name: qsTr("公共地址")
            }
            Item { Layout.fillWidth: true }
        }

        RowLayout {
            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
            spacing: 10
            Rectangle {
                Layout.preferredWidth: linkLabel.implicitWidth + 34
                Layout.preferredHeight: 30
                radius: 15
                color: root.ready ? Theme.successSoft : Theme.surfaceMuted
                border.color: root.ready ? Theme.successBorder : Theme.border
                RowLayout {
                    anchors.centerIn: parent
                    spacing: 7
                    Rectangle {
                        Layout.preferredWidth: 8
                        Layout.preferredHeight: 8
                        radius: 4
                        color: root.ready ? Theme.success
                            : (root.serialOpen ? Theme.warning : Theme.mutedText)
                    }
                    Label {
                        id: linkLabel
                        text: root.statusText
                        color: root.ready ? Theme.success : Theme.secondaryText
                        font.pixelSize: Theme.fontSmall
                        font.weight: Font.DemiBold
                    }
                }
            }
            AppButton {
                objectName: root.actionObjectName
                Layout.preferredWidth: Math.max(110, implicitWidth)
                text: root.serialOpen ? root.disconnectText : root.connectText
                primary: !root.serialOpen
                enabled: root.serialOpen || (port.currentIndex >= 0
                         && linkAddress.acceptableInput && commonAddress.acceptableInput)
                onClicked: {
                    if (root.serialOpen)
                        root.disconnectRequested()
                    else
                        root.connectRequested(port.currentText, Number(baud.currentText),
                            [1, 0, 2, 0][framing.currentIndex], framing.currentIndex === 3 ? 2 : 1,
                            linkAddress.text, commonAddress.text)
                }
            }
        }
    }
}
