import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

/// 遥控/遥调目标选择器：在可见点里按“引用 + 描述”关键字过滤后再选择。
/// 点表较大时才显示搜索框，小工程保持原来的单下拉交互。
/// `activated(index)` 回写的是被过滤前在可见点表中的行下标，页面据此定位目标。
ColumnLayout {
    id: root

    required property var optionLabels
    property int selectedIndex: -1
    /// 当前过滤结果数量（供页面测试断言）。
    readonly property int optionCount: filteredLabels.length
    readonly property bool searchVisible: optionLabels.length > 30 || searchField.text.length > 0
    signal activated(int index)

    property var filteredLabels: []
    property string keyword: ""

    function applyFilter(text) {
        const needle = (text || "").trim().toLowerCase()
        const labels = optionLabels
        const visible = []
        for (let index = 0; index < labels.length; ++index) {
            const label = labels[index]
            if (needle.length === 0 || label.toLowerCase().indexOf(needle) >= 0)
                visible.push({ "label": label, "row": index })
        }
        filteredLabels = visible
        if (visible.length === 0) {
            selectedIndex = -1
            targetBox.currentIndex = -1
            root.activated(-1)
            return
        }
        targetBox.currentIndex = 0
        selectedIndex = visible[0].row
        root.activated(selectedIndex)
    }

    function setSearchText(text) {
        searchField.text = text
        applyFilter(text)
    }

    onOptionLabelsChanged: applyFilter(searchField.text)
    Component.onCompleted: applyFilter("")

    AppTextField {
        id: searchField
        objectName: "le_61850_pointsearch"
        visible: root.searchVisible
        Layout.fillWidth: true
        Layout.preferredHeight: Theme.controlHeight
        placeholderText: qsTr("搜索引用或描述…")
        font.pixelSize: Theme.fontBody
        onTextEdited: root.applyFilter(text)
    }

    AppComboBox {
        id: targetBox
        Layout.fillWidth: true
        textRole: "label"
        model: root.filteredLabels
        enabled: root.filteredLabels.length > 0
        onActivated: index => {
            if (index < 0 || index >= root.filteredLabels.length)
                return
            root.selectedIndex = root.filteredLabels[index].row
            root.activated(root.selectedIndex)
        }
    }

    Label {
        Layout.fillWidth: true
        visible: root.filteredLabels.length === 0
        text: root.optionLabels.length === 0 ? qsTr("当前分类没有可选对象")
                                            : qsTr("没有匹配的对象")
        color: Theme.mutedText
        font.pixelSize: Theme.fontSmall
        wrapMode: Text.WordWrap
    }
}
