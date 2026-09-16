import QtQuick
import PowerComm.AppSupport
import PowerComm.Modbus

ProtocolApplicationWindow {
    applicationTitle: "PowerCommModbus"

    ModbusWorkspace {
        anchors.fill: parent
    }
}
