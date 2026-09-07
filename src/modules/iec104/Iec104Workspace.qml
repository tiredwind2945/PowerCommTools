import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerCommTools

ColumnLayout {
    spacing: 0
    SectionTabs {
        id: tabs
        objectName: "tab_104_role"
        Layout.fillWidth: true
        Layout.leftMargin: 18
        Layout.rightMargin: 18
        titles: [qsTr("客户端 Client"), qsTr("服务端 Server")]
    }
    StackLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        currentIndex: tabs.currentIndex
        Iec104Page {}
        Iec104ServerPage {}
    }
}
