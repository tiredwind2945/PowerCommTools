import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

// 模块内文档中心。正文与 docs/iec104.md 的产品契约保持一致；左侧目录只负责
// 组织和选择文档，不把协议规则或解析逻辑放入 QML。
AppDialog {
    id: guideDialog
    objectName: "dlg_104_documentation"
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(1040, parent ? parent.width - 64 : 1040)
    height: Math.min(760, parent ? parent.height - 64 : 760)
    modal: true
    title: qsTr("IEC104 文档中心")
    standardButtons: Dialog.Close

    property int currentDocumentIndex: 8
    property var highlightedSearchItem: null
    property int searchNavigationGeneration: 0

    function clearSearchHighlight() {
        ++searchNavigationGeneration
        if (highlightedSearchItem)
            highlightedSearchItem.searchHighlighted = false
        highlightedSearchItem = null
    }

    function updateSearch() {
        clearSearchHighlight()
        searchResultModel.clear()
        const query = searchField.text.trim().toLowerCase()
        if (!query)
            return
        for (let pageIndex = 0; pageIndex < documentStack.children.length; ++pageIndex) {
            const page = documentStack.children[pageIndex]
            if (typeof page.searchMatches !== "function")
                continue
            for (let rowIndex = 0; rowIndex < documentTreeModel.count; ++rowIndex) {
                const row = documentTreeModel.get(rowIndex)
                if (row.pageIndex === pageIndex && row.title.toLowerCase().indexOf(query) >= 0
                        && page.documentTitle.toLowerCase().indexOf(query) < 0) {
                    searchResultModel.append({pageIndex: pageIndex, segmentIndex: 0,
                                              pageTitle: page.documentTitle, snippet: row.title})
                    break
                }
            }
            const matches = page.searchMatches(query)
            for (let index = 0; index < matches.length; ++index) {
                const match = matches[index]
                const start = Math.max(0, match.position - 28)
                const end = Math.min(match.text.length, match.position + query.length + 48)
                searchResultModel.append({
                    pageIndex: pageIndex,
                    segmentIndex: match.segmentIndex,
                    pageTitle: page.documentTitle,
                    snippet: (start > 0 ? "…" : "") + match.text.slice(start, end)
                        + (end < match.text.length ? "…" : "")
                })
            }
        }
    }

    function openSearchResult(resultIndex) {
        if (resultIndex < 0 || resultIndex >= searchResultModel.count)
            return
        const result = searchResultModel.get(resultIndex)
        clearSearchHighlight()
        currentDocumentIndex = result.pageIndex
        let parentKey = ""
        for (let index = 0; index < documentTreeModel.count; ++index) {
            const row = documentTreeModel.get(index)
            if (row.pageIndex === result.pageIndex) {
                parentKey = row.parentKey
                break
            }
        }
        while (parentKey.length > 0) {
            let found = false
            for (let index = 0; index < documentTreeModel.count; ++index) {
                const row = documentTreeModel.get(index)
                if (row.rowKey === parentKey) {
                    parentKey = row.parentKey
                    documentTreeModel.setProperty(index, "expanded", true)
                    found = true
                    break
                }
            }
            if (!found) break
        }
        const page = documentStack.children[result.pageIndex]
        const segmentIndex = result.segmentIndex
        const generation = searchNavigationGeneration
        Qt.callLater(function() {
            if (generation === searchNavigationGeneration)
                highlightedSearchItem = page.showSearchMatch(segmentIndex)
        })
    }

    function rowVisible(parentKey) {
        if (parentKey.length === 0)
            return true
        for (let index = 0; index < documentTreeModel.count; ++index) {
            const parentRow = documentTreeModel.get(index)
            if (parentRow.rowKey === parentKey)
                return parentRow.expanded && rowVisible(parentRow.parentKey)
        }
        return false
    }

    component SectionTitle: Label {
        id: sectionTitleLabel
        property string searchableText: text
        property bool searchHighlighted: false
        Layout.fillWidth: true
        Layout.topMargin: 6
        color: Theme.primaryText
        font.pixelSize: Theme.fontSection
        font.weight: Font.Bold
        wrapMode: Text.WordWrap
        background: Rectangle { color: Theme.accentSoft; radius: Theme.radiusSmall; visible: sectionTitleLabel.searchHighlighted }
    }

    component RuleText: Label {
        id: ruleTextLabel
        property string searchableText: text
        property bool searchHighlighted: false
        Layout.fillWidth: true
        color: Theme.secondaryText
        font.pixelSize: Theme.fontBody
        lineHeight: 1.4
        wrapMode: Text.WordWrap
        background: Rectangle { color: Theme.accentSoft; radius: Theme.radiusSmall; visible: ruleTextLabel.searchHighlighted }
    }

    component FormulaCard: Rectangle {
        id: formulaCard
        property string firstFormula: ""
        property string secondFormula: ""
        property string searchableText: firstFormula + " " + secondFormula
        property bool searchHighlighted: false
        Layout.fillWidth: true
        implicitHeight: formulaLayout.implicitHeight + 24
        radius: Theme.radiusSmall
        color: Theme.surfaceMuted
        border.color: searchHighlighted ? Theme.accent : Theme.border
        border.width: searchHighlighted ? 2 : 1

        ColumnLayout {
            id: formulaLayout
            anchors.fill: parent
            anchors.margins: 12
            spacing: 6
            Label {
                Layout.fillWidth: true
                text: formulaCard.firstFormula
                color: Theme.primaryText
                font.family: "Cascadia Mono"
                font.pixelSize: Theme.fontBody
                wrapMode: Text.Wrap
            }
            Label {
                Layout.fillWidth: true
                visible: formulaCard.secondFormula.length > 0
                text: formulaCard.secondFormula
                color: Theme.primaryText
                font.family: "Cascadia Mono"
                font.pixelSize: Theme.fontBody
                wrapMode: Text.Wrap
            }
        }
    }

    component Callout: Rectangle {
        id: callout
        required property string message
        property string searchableText: message
        property bool searchHighlighted: false
        Layout.fillWidth: true
        Layout.topMargin: 4
        implicitHeight: calloutLabel.implicitHeight + 24
        radius: Theme.radiusSmall
        color: Theme.accentSoft
        border.color: Theme.accent
        border.width: searchHighlighted ? 2 : 1
        Label {
            id: calloutLabel
            anchors.fill: parent
            anchors.margins: 12
            text: callout.message
            color: Theme.accentDark
            font.pixelSize: Theme.fontBody
            font.weight: Font.DemiBold
            wrapMode: Text.WordWrap
        }
    }

    component GuideScreenshot: Rectangle {
        required property url imageSource
        Layout.fillWidth: true
        implicitHeight: Math.min(width, guideImage.implicitWidth) * guideImage.implicitHeight
                        / Math.max(1, guideImage.implicitWidth) + 2
        color: Theme.surfaceMuted
        border.color: Theme.border
        radius: Theme.radiusSmall

        Image {
            id: guideImage
            anchors.fill: parent
            anchors.margins: 1
            source: parent.imageSource
            fillMode: Image.PreserveAspectFit
        }
    }

    component DocumentPage: ScrollView {
        id: documentPage
        required property string documentTitle
        property string summary: ""
        default property alias documentContents: documentBody.data
        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical: AppScrollBar {
            parent: documentPage
            anchors.top: documentPage.top
            anchors.bottom: documentPage.bottom
            anchors.right: documentPage.right
            policy: ScrollBar.AsNeeded
        }

        function searchMatches(query) {
            const matches = []
            for (let index = 0; index < documentBody.children.length; ++index) {
                const item = documentBody.children[index]
                if (item.searchableText === undefined)
                    continue
                const text = String(item.searchableText)
                const position = text.toLowerCase().indexOf(query)
                if (position >= 0)
                    matches.push({segmentIndex: index, position: position, text: text})
            }
            return matches
        }

        function showSearchMatch(segmentIndex) {
            const item = documentBody.children[segmentIndex]
            if (!item || item.searchHighlighted === undefined)
                return null
            item.searchHighlighted = true
            const flickable = documentPage.contentItem
            if (flickable && flickable.contentY !== undefined) {
                const y = item.mapToItem(documentBody, 0, 0).y
                flickable.contentY = Math.max(0, Math.min(y - 12, flickable.contentHeight - flickable.height))
            }
            return item
        }

        ColumnLayout {
            id: documentBody
            width: Math.max(0, documentPage.availableWidth - documentPage.effectiveScrollBarWidth)
            spacing: 12

            Label {
                id: documentTitleLabel
                property string searchableText: text
                property bool searchHighlighted: false
                Layout.fillWidth: true
                text: documentPage.documentTitle
                color: Theme.headingText
                font.pixelSize: Theme.fontHeading
                font.weight: Font.Bold
                wrapMode: Text.WordWrap
                background: Rectangle { color: Theme.accentSoft; radius: Theme.radiusSmall; visible: documentTitleLabel.searchHighlighted }
            }
            Label {
                id: documentSummaryLabel
                property string searchableText: text
                property bool searchHighlighted: false
                Layout.fillWidth: true
                visible: documentPage.summary.length > 0
                text: documentPage.summary
                color: Theme.mutedText
                font.pixelSize: Theme.fontBody
                lineHeight: 1.35
                wrapMode: Text.WordWrap
                background: Rectangle { color: Theme.accentSoft; radius: Theme.radiusSmall; visible: documentSummaryLabel.searchHighlighted }
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.bottomMargin: 2
                implicitHeight: 1
                color: Theme.divider
            }
        }
    }

    ListModel {
        id: documentTreeModel
        ListElement { rowKey: "iec104"; parentKey: ""; title: "IEC104"; depth: 0; hasChildren: true; expanded: true; pageIndex: -1; iconName: "document" }
        ListElement { rowKey: "usage"; parentKey: "iec104"; title: qsTr("图文使用说明"); depth: 1; hasChildren: false; expanded: false; pageIndex: 8; iconName: "document" }
        ListElement { rowKey: "pointtable"; parentKey: "iec104"; title: qsTr("点表与地址"); depth: 1; hasChildren: true; expanded: true; pageIndex: -1; iconName: "folder" }
        ListElement { rowKey: "pointnumbering"; parentKey: "pointtable"; title: qsTr("序号、点号与 IOA"); depth: 2; hasChildren: false; expanded: false; pageIndex: 0; iconName: "document" }
        ListElement { rowKey: "import"; parentKey: "pointtable"; title: qsTr("导入与分段"); depth: 2; hasChildren: false; expanded: false; pageIndex: 1; iconName: "document" }
        ListElement { rowKey: "stability"; parentKey: "pointtable"; title: qsTr("地址稳定性"); depth: 2; hasChildren: false; expanded: false; pageIndex: 2; iconName: "document" }
        ListElement { rowKey: "operation"; parentKey: "iec104"; title: qsTr("操作与排查"); depth: 1; hasChildren: true; expanded: true; pageIndex: -1; iconName: "folder" }
        ListElement { rowKey: "connection"; parentKey: "operation"; title: qsTr("连接与公共地址"); depth: 2; hasChildren: false; expanded: false; pageIndex: 3; iconName: "document" }
        ListElement { rowKey: "parameters"; parentKey: "operation"; title: qsTr("协议参数与默认值"); depth: 2; hasChildren: false; expanded: false; pageIndex: 9; iconName: "document" }
        ListElement { rowKey: "control"; parentKey: "operation"; title: qsTr("控制与反馈"); depth: 2; hasChildren: false; expanded: false; pageIndex: 4; iconName: "document" }
        ListElement { rowKey: "quickstart"; parentKey: "operation"; title: qsTr("操作与问题排查"); depth: 2; hasChildren: false; expanded: false; pageIndex: 5; iconName: "document" }
        ListElement { rowKey: "logsession"; parentKey: "operation"; title: qsTr("通信日志与会话"); depth: 2; hasChildren: false; expanded: false; pageIndex: 6; iconName: "document" }
        ListElement { rowKey: "logsave"; parentKey: "operation"; title: qsTr("日志保存与复盘"); depth: 2; hasChildren: false; expanded: false; pageIndex: 7; iconName: "document" }
    }
    ListModel { id: searchResultModel; objectName: "mdl_104_documentation_search" }

    contentItem: RowLayout {
        spacing: 0

        Rectangle {
            Layout.preferredWidth: 270
            Layout.fillHeight: true
            color: Theme.surfaceMuted
            radius: Theme.radiusSmall
            border.color: Theme.border

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 6
                    Layout.rightMargin: 6
                    spacing: 9
                    ModernIcon {
                        name: "document"
                        iconSize: 19
                        iconColor: Theme.accent
                    }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("文档目录")
                        color: Theme.primaryText
                        font.pixelSize: Theme.fontSection
                        font.weight: Font.Bold
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    AppTextField {
                        id: searchField
                        objectName: "le_104_documentation_search"
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        placeholderText: qsTr("搜索标题和正文")
                        Accessible.name: qsTr("搜索文档")
                        onTextChanged: guideDialog.updateSearch()
                        onAccepted: guideDialog.openSearchResult(0)
                        Keys.onEscapePressed: clear()
                    }
                    AppToolButton {
                        objectName: "btn_104_documentation_clearsearch"
                        visible: searchField.text.length > 0
                        Accessible.name: qsTr("清除搜索")
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("清除搜索")
                        onClicked: { searchField.clear(); searchField.forceActiveFocus(); }
                        contentItem: ModernIcon { name: "close"; iconSize: 14; iconColor: Theme.secondaryText }
                    }
                }

                Label {
                    objectName: "lbl_104_documentation_searchcount"
                    Layout.fillWidth: true
                    visible: searchField.text.trim().length > 0
                    text: searchResultModel.count > 0
                        ? qsTr("找到 %1 条结果").arg(searchResultModel.count)
                        : qsTr("没有找到匹配内容")
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.WordWrap
                }

                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 1
                    color: Theme.divider
                }

                ListView {
                    id: documentTree
                    objectName: "lsv_104_documentation_tree"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: searchField.text.trim().length === 0
                    model: documentTreeModel
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    spacing: 2
                    ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }

                    delegate: Button {
                        id: treeRow
                        required property int index
                        required property string rowKey
                        required property string parentKey
                        required property string title
                        required property int depth
                        required property bool hasChildren
                        required property bool expanded
                        required property int pageIndex
                        required property string iconName
                        readonly property bool selected:
                            pageIndex >= 0 && pageIndex === guideDialog.currentDocumentIndex
                        objectName: "btn_104_documentation_" + rowKey
                        width: documentTree.width
                        height: visible ? 36 : 0
                        visible: guideDialog.rowVisible(parentKey)
                        hoverEnabled: true
                        leftPadding: 0
                        rightPadding: 0
                        Accessible.name: title

                        background: Rectangle {
                            radius: Theme.radiusSmall
                            color: treeRow.selected ? Theme.accentSoft
                                : treeRow.hovered || treeRow.down ? Theme.surfaceBlue
                                : "transparent"
                            border.width: treeRow.visualFocus ? 1 : 0
                            border.color: Theme.accent
                        }

                        contentItem: RowLayout {
                            spacing: 6
                            Item { Layout.preferredWidth: treeRow.depth * 15 + 2 }
                            ModernIcon {
                                Layout.preferredWidth: 14
                                name: "chevron"
                                visible: treeRow.hasChildren
                                rotation: treeRow.expanded ? 90 : 0
                                iconSize: 11
                                iconColor: Theme.mutedText
                            }
                            Item {
                                Layout.preferredWidth: 14
                                visible: !treeRow.hasChildren
                            }
                            ModernIcon {
                                Layout.preferredWidth: 16
                                name: treeRow.iconName
                                iconSize: 15
                                iconColor: treeRow.selected ? Theme.accent : Theme.accentDark
                            }
                            Label {
                                Layout.fillWidth: true
                                text: treeRow.title
                                color: treeRow.selected ? Theme.accentDark : Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                                font.weight: treeRow.selected ? Font.DemiBold : Font.Normal
                                elide: Text.ElideRight
                            }
                        }

                        onClicked: {
                            if (hasChildren)
                                documentTreeModel.setProperty(index, "expanded", !expanded)
                            else
                                guideDialog.currentDocumentIndex = pageIndex
                        }
                    }
                }
                ListView {
                    id: searchResults
                    objectName: "lsv_104_documentation_searchresults"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: searchField.text.trim().length > 0
                    model: searchResultModel
                    clip: true
                    spacing: 4
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }
                    delegate: Button {
                        id: searchResult
                        required property int index
                        required property string pageTitle
                        required property string snippet
                        objectName: "btn_104_documentation_result_" + index
                        width: searchResults.width
                        height: 70
                        hoverEnabled: true
                        Accessible.name: pageTitle + " · " + snippet
                        background: Rectangle {
                            radius: Theme.radiusSmall
                            color: searchResult.hovered || searchResult.down ? Theme.accentSoft : "transparent"
                            border.width: searchResult.visualFocus ? 1 : 0
                            border.color: Theme.accent
                        }
                        contentItem: ColumnLayout {
                            spacing: 3
                            Label {
                                Layout.fillWidth: true
                                text: searchResult.pageTitle
                                color: Theme.primaryText
                                font.pixelSize: Theme.fontSmall
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                            }
                            Label {
                                Layout.fillWidth: true
                                text: searchResult.snippet
                                color: Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                                wrapMode: Text.Wrap
                                maximumLineCount: 2
                                elide: Text.ElideRight
                            }
                        }
                        onClicked: guideDialog.openSearchResult(index)
                    }
                }
            }
        }

        Rectangle {
            Layout.preferredWidth: 1
            Layout.fillHeight: true
            Layout.leftMargin: 12
            Layout.rightMargin: 18
            color: Theme.divider
        }

        StackLayout {
            id: documentStack
            objectName: "stk_104_documentation"
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: guideDialog.currentDocumentIndex

            DocumentPage {
                documentTitle: qsTr("序号、点号与 IOA")
                summary: qsTr("界面显示、点表来源和协议通信分别使用不同字段；三者不能互相替代。")

                SectionTitle { text: qsTr("三个字段必须分开") }
                RuleText {
                    objectName: "lbl_104_guide_sequence_rule"
                    text: qsTr("序号：仅表示当前表格中的行次序，从 1 连续显示；排序、筛选或增删点后可以变化，不参与任何通信计算。")
                }
                RuleText {
                    objectName: "lbl_104_guide_point_rule"
                    text: qsTr("点号：来自原始 Excel/RCD 点表，原样保留，允许从 0 或 1 开始，也允许跳号。CSV 只有绝对 IOA 或通信中动态发现的点没有原始点号，界面显示“—”。")
                }
                RuleText {
                    objectName: "lbl_104_guide_ioa_rule"
                    text: qsTr("IOA：IEC104 实际通信地址。它由原始点号换算或直接取自 CSV，绝不使用界面序号计算。")
                }
                FormulaCard {
                    firstFormula: qsTr("0 基点号：IOA = BaseIOA + 点号")
                    secondFormula: qsTr("1 基点号：IOA = BaseIOA + 点号 - 1")
                }
                Callout {
                    message: qsTr("记忆要点：序号只管显示，点号保留原值，IOA 才用于通信。")
                }
            }

            DocumentPage {
                documentTitle: qsTr("点表导入与地址分段")
                summary: qsTr("规则由程序自动执行，同一份文件在客户端和模拟服务端会得到相同结果。")

                SectionTitle { text: qsTr("点号基准") }
                RuleText {
                    objectName: "lbl_104_guide_import_rule"
                    text: qsTr("遥信、遥测、遥控、遥调四个分组分别判断点号基准：分组内出现点号 0 就按 0 基，否则按 1 基。")
                }
                SectionTitle { text: qsTr("BaseIOA 来源") }
                RuleText {
                    text: qsTr("Excel 声明“104 通道起始位置”时优先作为 BaseIOA；未声明时使用固定分段。RCD 没有独立起始地址时也使用固定分段。")
                }
                FormulaCard {
                    firstFormula: qsTr("遥信 0x0001–0x4000 · 遥测 0x4001–0x6000")
                    secondFormula: qsTr("遥控 0x6001–0x6200 · 遥调 0x6201–0xFFFF")
                }
                RuleText {
                    text: qsTr("使用默认分段时，换算后超出对应段的点会被跳过，即使地址仍在 24 位范围内；导入后请查看摘要中的跳过行和基址判定。")
                }
                RuleText {
                    text: qsTr("Excel 点表声明起始地址时按声明地址换算，不受默认分段上限约束；CSV 直接使用绝对 IOA，仍须符合有效范围。")
                }
                SectionTitle { text: qsTr("绝对地址") }
                RuleText {
                    text: qsTr("CSV 的 IOA 列是绝对地址，直接使用，不再做点号换算；没有原始点号时界面显示“—”。")
                }
                SectionTitle { text: qsTr("文件与失败处理") }
                RuleText {
                    text: qsTr("支持本地 XLS、XLSX、CSV 和 RCD，文件不得超过 32 MiB。CSV 地址列必须命名为 IOA，还需包含 name 和 type；出现冲突的重复 IOA 时整批导入失败。")
                }
                RuleText {
                    text: qsTr("导入失败会保留原点表，并在导入窗口显示原因；修正文件后重试，CSV 编码无效时请另存为 UTF-8。导入成功后点表整体替换，请检查点数和跳过行。")
                }
            }

            DocumentPage {
                documentTitle: qsTr("地址稳定性与有效范围")
                summary: qsTr("现场后续加点时，已有通信地址必须保持稳定。")

                SectionTitle { text: qsTr("跳号保留") }
                RuleText {
                    text: qsTr("点号跳号产生的 IOA 地址空洞必须保留，不能按现有行数压缩。后续插入新点时，已有点的 IOA 不应改变，变化的只能是界面序号。")
                }
                SectionTitle { text: qsTr("有效范围") }
                RuleText {
                    text: qsTr("IOA 有效范围为 1–16777215；越界数据不能靠重排或压缩修复。")
                }
                Callout {
                    message: qsTr("禁止使用界面序号计算 IOA，也禁止为了连续显示而重排真实点号。")
                }
            }

            DocumentPage {
                documentTitle: qsTr("连接与公共地址")
                summary: qsTr("TCP 建立成功不代表 IEC104 应用层参数已经匹配。")

                SectionTitle { text: qsTr("参数规则") }
                RuleText {
                    text: qsTr("默认端口为 2404。公共地址（CA）必须与对端一致；本地或监听 IP 仅在需要指定网卡时调整。")
                }
                SectionTitle { text: qsTr("排查顺序") }
                RuleText {
                    text: qsTr("出现已连接但无数据、总召被拒绝或命令被拒绝时，优先核对 CA、点表 IOA 与点类型，再检查对端是否已进入数据传输状态。")
                }
            }

            DocumentPage {
                documentTitle: qsTr("控制与反馈")
                summary: qsTr("遥控、遥调命令与现场反馈是两个阶段，协议确认不等于设备动作完成。")

                SectionTitle { text: qsTr("同地址反馈") }
                RuleText {
                    text: qsTr("普通模拟服务端点表中，遥控与同 IOA 的遥信反馈点、遥调与同 IOA 的遥测反馈点共用地址；给控制行赋值时实际更新对应反馈点。")
                }
                SectionTitle { text: qsTr("规约测试反馈") }
                RuleText {
                    text: qsTr("PowerComm104Test 规约测试的遥控、遥调可分别配置命令 IOA 和关联反馈 IOA；反馈 IOA 必须与命令 IOA 不同。执行成功后按配置的反馈地址上送。")
                }
                SectionTitle { text: qsTr("执行结果") }
                RuleText {
                    text: qsTr("客户端可选单点、双点、升降、归一化、标度化或短浮点命令，并选择预置后执行或直接执行。激活确认只表示对端已受理协议阶段，最终状态应以遥信或遥测回读为准。")
                }
            }

            DocumentPage {
                documentTitle: qsTr("操作与问题排查")
                summary: qsTr("先确认连接和数据传输状态，再结合点表及通信日志定位问题。")

                SectionTitle { text: qsTr("客户端") }
                RuleText {
                    text: qsTr("填写服务器地址、端口和公共地址，按需导入点表并连接；连接后可执行总召。需要自动恢复时，在连接配置中开启自动重连并设置间隔。")
                }
                SectionTitle { text: qsTr("模拟服务端") }
                RuleText {
                    text: qsTr("先导入点表，配置监听地址、端口和公共地址，再启动监听。等待主站连接并进入 STARTDT 数据传输状态后，可赋值和主动上送。停止监听后可更换点表。")
                }
                SectionTitle { text: qsTr("问题排查") }
                RuleText {
                    text: qsTr("从日志工具栏打开“问题排查”，按连接、数据传输、总召或上送等步骤检查结果与证据。日志中的异常和关联报文可帮助进一步定位。")
                }
                Callout {
                    message: qsTr("排查结论基于本端观察，不能单独证明对端收到、处理或导致了问题；必要时结合对端日志或两端抓包。")
                }
            }

            DocumentPage {
                documentTitle: qsTr("通信日志与会话")
                summary: qsTr("连接组方便查看一次连接过程，单次会话用于区分每次连接尝试。")

                SectionTitle { text: qsTr("客户端连接组") }
                RuleText {
                    text: qsTr("一次有效的手动连接建立一个连接组，后续自动重连沿用该组；每次尝试都有独立会话号，即使尝试未能连上。手动断开后重新连接或主动更换目标时建立新组，即使 IP 相同也是如此。")
                }
                SectionTitle { text: qsTr("筛选范围") }
                RuleText {
                    text: qsTr("可根据记录中的来源按连接组、通道和会话筛选；选择连接组可查看其中各次尝试，再选择单次会话可缩小范围。选项来自已显示的保留记录，待刷新或已淘汰记录不会形成额外选项。")
                }
                RuleText {
                    text: qsTr("服务端按连接会话区分主站；同一 IP 的不同连接仍是不同会话。查看历史记录时，请核对会话和端点，避免混淆重连前后的报文。")
                }
            }

            DocumentPage {
                documentTitle: qsTr("日志保存与复盘")
                summary: qsTr("故障发生后可保存通信快照；等待偶发故障时可提前开始连续录制。两者可以同时使用。")

                SectionTitle { text: qsTr("暂停与导出") }
                RuleText {
                    text: qsTr("暂停显示只停止界面刷新，不停止通信或采集。普通事件或报文导出仅包含冻结时当前筛选下已显示的记录，暂停期间待刷新的记录不在其中。")
                }

                SectionTitle { text: qsTr("通信快照：故障发生后保存当前记录") }
                RuleText {
                    text: qsTr("1. 在需要留存的客户端或服务端页面，点击通信日志工具栏的“通信快照…”。系统立即冻结该页面当前日志中的全部保留和待刷新事件、报文；通信继续，选择保存位置期间的新记录不会进入这份快照。")
                }
                RuleText {
                    text: qsTr("2. 在确认窗口核对冻结时间、事件和报文数量、会话范围、已省略和已清空数量，再选择“保存”并指定 JSON 文件。快照不受当前搜索、连接组或会话筛选限制，可能包含其他会话及其端点、原始报文；转交前请确认保存范围。")
                }
                RuleText {
                    text: qsTr("3. 保存成功后，可点击日志底栏的“打开快照”离线查看。关闭保存窗口或保存失败不会丢弃冻结内容，可从底栏“继续保存”或“导出…”菜单重试；要放弃原快照或重新捕获，需要明确确认。未保存的快照只在当前会话内存中，关闭应用或所属离线查看窗口前请先保存。")
                }
                RuleText {
                    text: qsTr("快照只包含已到达当前日志控制器的记录，不是整个应用的状态或完整网络抓包。缓存和待刷新队列有上限，已淘汰、丢弃或清空的数据不能恢复。若快照超过离线查看的大小或记录数上限，系统会保留未保存的快照并提示重新捕获。")
                }

                SectionTitle { text: qsTr("连续录制：提前保存故障过程") }
                RuleText {
                    text: qsTr("1. 在需要记录的客户端或服务端页面，选择通信日志工具栏“导出… → 开始连续录制”。录制从开始后收到的记录起算，不会补录之前的缓存；客户端和服务端各自录制，需要两端证据时请分别开启。")
                }
                RuleText {
                    text: qsTr("2. 录制会把已受理的事件和报文持续写入磁盘，不受当前筛选、暂停显示、自动跟随和界面缓存上限影响。底栏显示“录制中”和记录数；鼠标悬停可查看录制目录。录制期间仍可操作日志或保存通信快照，快照不会停止录制。")
                }
                RuleText {
                    text: qsTr("3. 结束后选择“导出… → 停止连续录制”，检查结束提示中的记录数、分卷数及丢弃或写入错误。写入失败时录制会停止并提示原因；有丢弃或失败时，这段录制可能不完整，应结合其他证据排查。")
                }
                RuleText {
                    text: qsTr("每次录制使用独立目录，包含 session.json 摘要和一个或多个 part-*.jsonl 分卷。目录位于日志设置中的导出默认目录；未设置时使用应用数据目录下的 communicationlog/recordings。交接时请保留整个录制目录，不要只转交单个分卷。")
                }

                SectionTitle { text: qsTr("离线查看与选择建议") }
                RuleText {
                    text: qsTr("选择“更多操作 → 打开离线日志…”，打开通信快照 JSON、单个 JSONL 分卷或录制目录中的 session.json。打开 session.json 会读取旁边的全部分卷；打开单个分卷只包含该文件的记录。离线窗口可继续筛选并查看关联报文，原在线通信不受影响；诊断包需先解压。")
                }
                RuleText {
                    text: qsTr("故障已经发生、需要固定当前缓存时，用通信快照；需要等待偶发故障、保存开始录制后的过程时，用连续录制。快照不包含录制文件；交接时如需故障过程，请同时提供录制目录并检查“来源与范围”中的省略、丢弃和错误信息。")
                }
                Callout {
                    message: qsTr("两种方式保存的是本端观察到的协议日志，不能单独证明对端已收到或处理，也不能替代链路层抓包。")
                }
            }

            DocumentPage {
                documentTitle: qsTr("图文使用说明")
                summary: qsTr("从选择工作模式开始，了解客户端、模拟服务端和通信日志的常用操作。截图来自当前界面，主题颜色可能不同。")

                SectionTitle { text: qsTr("1. 选择工作模式") }
                RuleText { text: qsTr("启动 PowerComm104 后，选择“客户端调试”连接远端 IEC104 服务端；选择“模拟服务端”则在本机监听并响应主站。选中后点击右下角按钮进入。需要更换模式时，关闭并重新打开程序。") }
                GuideScreenshot { imageSource: "qrc:/qt/qml/PowerComm/IEC104/images/iec104guide/modes.png" }
                RuleText { text: qsTr("图：选择工作模式") }

                SectionTitle { text: qsTr("2. 客户端：建立连接并查看数据") }
                RuleText { text: qsTr("在左侧连接列表选择已有连接，或点击列表右上角“+”新建。填写连接名称、服务器 IP、端口和公共地址；默认端口为 2404，公共地址须与对端一致。点击“保存”后选择该连接的点表。") }
                RuleText { text: qsTr("在点表窗口点击“选择文件…”，选择 XLS、XLSX、CSV 或 RCD，再点击“开始导入”。CSV 使用 UTF-8；导入失败时查看窗口中的原因，修正后重试。取消导入会保留新建的空连接，之后可在连接卡片中导入点表。") }
                GuideScreenshot { imageSource: "qrc:/qt/qml/PowerComm/IEC104/images/iec104guide/import.png" }
                RuleText { text: qsTr("图：点表导入窗口；截图中的已有导入摘要已遮盖") }
                RuleText { text: qsTr("选中连接后点击“连接”。连接成功后程序自动总召，也可点击“发送总召”或“测试链路”。在数据区切换四遥、遥脉或变位/SOE；历史可筛选自发数据并导出已保留事件。切换连接只改变当前显示，其他连接继续运行。") }
                RuleText { text: qsTr("遥控和遥调操作前请核对目标连接、IOA、命令类型、执行方式和数值；按界面提示执行或撤销，并以遥信、遥测回读确认最终状态。") }

                SectionTitle { text: qsTr("3. 模拟服务端：监听与上送") }
                RuleText { text: qsTr("选择“模拟服务端”后，在监听侧栏选择点表并设置端口、最大客户端数；需要调整监听 IP 或公共地址时打开高级配置。点击“启动监听”；未导入点表时会先要求导入，导入成功后启动监听。") }
                RuleText { text: qsTr("主站接入并进入数据传输状态后，可在表格中双击点行赋值，或勾选点后点击“上送选中”，向选定主站发送当前值。上送每次可选 1–100 点；更换点表前须停止监听。") }

                SectionTitle { text: qsTr("4. 查看日志和排查问题") }
                RuleText { text: qsTr("页面底部的通信日志分别显示通信事件和协议报文。使用搜索、筛选或“仅看异常”缩小范围；选择事件后可查看有关联的报文。点击“问题排查”查看当前连接或监听状态及检查建议。") }
                GuideScreenshot { imageSource: "qrc:/qt/qml/PowerComm/IEC104/images/iec104guide/log.png" }
                RuleText { text: qsTr("图：通信日志与问题排查入口") }
                RuleText { text: qsTr("“暂停显示”只暂停界面刷新，不停止通信。需要保存当前记录时点击“通信快照…”；需要记录之后发生的过程时，从“导出…”开始连续录制。其他保存和离线查看步骤见“日志保存与复盘”。") }
                Callout { message: qsTr("连接无数据时先检查地址、端口、公共地址和点表，再结合问题排查、通信日志及对端记录定位。协议确认或本端上送不等于对端已处理。") }
            }

            DocumentPage {
                documentTitle: qsTr("协议参数与默认值")
                summary: qsTr("界面能改的参数按当前配置生效；界面不能改的参数由程序固定，用于核对对端设置。")

                SectionTitle { text: qsTr("界面可配置") }
                RuleText {
                    text: qsTr("端口：客户端连接和服务端监听默认 2404，修改后只影响本机。")
                }
                RuleText {
                    text: qsTr("公共地址（CA）：默认 1，范围 0–65535，必须与对端一致；不一致时对端按公共地址不匹配处理。")
                }
                RuleText {
                    text: qsTr("公共地址长度：默认 2 字节，可改为 1 字节。1 字节模式下客户端站地址为 1–254，服务端为 0–254（255 为广播地址），信息体地址仍为 3 字节。")
                }
                RuleText {
                    text: qsTr("自动重连：客户端默认开启，间隔默认 5 秒，可设 1–300 秒。")
                }
                RuleText {
                    text: qsTr("服务端：监听地址默认 0.0.0.0（全部网卡），最大客户端数默认 5，可设 1–10。")
                }

                SectionTitle { text: qsTr("程序固定") }
                RuleText {
                    text: qsTr("信息体地址（IOA）固定为 3 字节，有效范围 1–16777215；传送原因（COT）固定为 2 字节；单帧 ASDU 最大 249 字节。")
                }
                RuleText {
                    text: qsTr("发送窗口 K=12：对端未确认的发送帧达到上限时，新帧被丢弃并记为发送失败。接收确认窗口 W=8：未确认的接收帧达到 8 帧时发送确认。")
                }
                RuleText {
                    text: qsTr("超时：T1=15 秒等待发送确认，T2=10 秒内无数据即发送确认，T3=20 秒空闲时发送测试帧（心跳）；客户端建链等待 3 秒，服务端建链等待 10 秒。")
                }
                Callout {
                    message: qsTr("固定参数与对端不一致时，常见表现是建链失败、已连接但无数据、总召无应答或周期性断链；排查时先核对两端参数。")
                }
            }
        }
    }
}
