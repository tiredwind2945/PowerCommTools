import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import PowerComm.Controls

// 面向使用者的操作指南；协议行为以 IEC61850 客户端和服务端专题文档为准。
AppDialog {
    id: guideDialog
    objectName: "dlg_61850_documentation"
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(1040, parent ? Math.max(0, parent.width - 64) : 1040)
    height: Math.min(760, parent ? Math.max(0, parent.height - 64) : 760)
    modal: true
    title: qsTr("IEC61850 文档中心")
    standardButtons: Dialog.Close

    property int currentDocumentIndex: 0
    property int highlightedSectionIndex: -1

    readonly property var documents: [
        {
            "key": "quickstart", "title": qsTr("入门与工作模式"),
            "summary": qsTr("选择适合当前任务的工作模式。"),
            "sections": [
                {"heading": qsTr("客户端调试"), "body": qsTr("加载 SCD、ICD 或 CID 工程后连接远端 IED，查看点位、读取数据、执行控制和订阅报告。没有工程文件时也可以直接连接并浏览在线模型。")},
                {"heading": qsTr("模拟服务端"), "body": qsTr("加载工程模型，在本机模拟模型中的 IED。首次进入时选择模型文件；再次进入会尝试加载上次成功打开的文件，但不会自动启动服务或修改网络配置。")},
                {"heading": qsTr("文件查看"), "body": qsTr("无需连接设备即可浏览和校验 SCD、ICD、CID 和 SSD 文件。")}
            ]
        },
        {
            "key": "client", "title": qsTr("客户端连接与多 IED"),
            "summary": qsTr("每个 IED 使用独立会话，切换设备不会断开其他连接。"),
            "sections": [
                {"heading": qsTr("连接工程中的 IED"), "body": qsTr("导入工程后，在左侧 IED 列表选择设备，再点击上方“连接 IED”。需要时选择工程中的访问点和 A/B 网地址；端口和本地网卡可在连接设置中调整，默认端口为 102。")},
                {"heading": qsTr("连接不上：先分清 TCP 和 MMS"), "body": qsTr("网络调试显示 TCP 端口可达，只说明当次检测的端口接受了连接，不能证明 MMS 已关联。客户端显示“已关联”才是本次 MMS 关联成功。未关联时先核对同一目标的 IP、端口、访问点和本地出口网卡，再看通信日志的连接结果；单凭失败或超时不判断是网络、装置还是配置问题。")},
                {"heading": qsTr("切换与连接数量"), "body": qsTr("点击另一个 IED 可切换显示，再通过上方按钮连接该设备。最多同时连接或正在连接 10 个 IED；各会话的点值、报告和日志独立保留。控制或预置未结束时不能切换，更换工程前须断开所有会话。")},
                {"heading": qsTr("在线模型与重连"), "body": qsTr("未加载工程时可直接连接，在线模型缺少的描述和类型不会凭空补全。工程与远端模型不一致或在线核验尚未完成时，写入、控制和报告操作会受限制。断线后需手动重连并重新订阅报告。")}
            ]
        },
        {
            "key": "read", "title": qsTr("点位读取与品质时标"),
            "summary": qsTr("区分装置提供的数据与本工具的读取结果。"),
            "sections": [
                {"heading": qsTr("读取和自动刷新"), "body": qsTr("选择遥信或遥测点可查看对象详情并立即读取；也可批量读取当前分类的可见点。自动刷新按固定 1 秒周期尝试，忙碌时跳过；单轮最多读取 512 点，较大的点表会分轮继续读取。")},
                {"heading": qsTr("装置品质与装置时标"), "body": qsTr("装置品质和装置时标来自装置自身的 q、t；本机读取结果与本地接收时间仅表示本工具是否读取成功以及收到数据的时间。模型未声明 q 或 t 时，对应信息显示“—”，不会推断品质或时标。")},
                {"heading": qsTr("读取速度与显示"), "body": qsTr("工程模型声明 q 或 t 时，读取点值后会追加相应请求，因此大点表的实际刷新周期可能变长。可以通过表头筛选缩小范围；对象详情可收起，需要时双击点表行，或点击遥信、遥测页签右侧的箭头图标恢复。")}
            ]
        },
        {
            "key": "server", "title": qsTr("服务端模型与模拟"),
            "summary": qsTr("选择工程模型并配置本机网络后启动模拟服务。"),
            "sections": [
                {"heading": qsTr("启动服务"), "body": qsTr("选择 SCD、ICD 或 CID 文件后，在 IED 列表查看模型。启动时选择承载网卡和工程中的 MMS 服务地址，确认网络配置后启动；没有 Communication 服务地址的模型无法启动。")},
                {"heading": qsTr("网络地址"), "body": qsTr("程序按所选地址配置辅助 IP，不修改网卡原有主地址、DHCP、网关或 DNS。可在启动配置中设置每个 IED / AccessPoint 的连接上限及停止时是否清理本次添加的辅助地址。")},
                {"heading": qsTr("点位模拟"), "body": qsTr("单击点位查看对象详情，双击可编辑的遥信、遥测点修改模拟值。服务未启动时修改作为预设，启动后再尝试应用；预设值与实际读取值分别显示。服务运行时可在已启动的 IED 间切换查看。")}
            ]
        },
        {
            "key": "report", "title": qsTr("报告订阅与状态"),
            "summary": qsTr("客户端订阅报告，服务端展示已观察到的会话状态与事件。"),
            "sections": [
                {"heading": qsTr("客户端报告"), "body": qsTr("在客户端打开报告订阅页面，选择报告控制块后订阅或发起总召。报告条目显示成员、值、原因与接收时间；“已订阅”表示本工具的订阅结果，并非对装置 RptEna 的回读。")},
                {"heading": qsTr("已关联但没收到报告"), "body": qsTr("先用一个已知对象的读值核对 MMS 数据访问。然后区分本机是否订阅成功、当前连接是否收到条目：已订阅但列表为空时，先看是否清空过条目，再核对报告实例、数据集和触发条件。确认没有条目不等于装置没有发送，也不代表 RptEna 的实际状态。")},
                {"heading": qsTr("服务端报告状态"), "body": qsTr("服务端“报告状态”显示当前 IED 的在线会话和已观察到的报告控制块启停状态。尚未观察到相关事件时显示未知；会话断开或服务停止后，对应状态会清除。")},
                {"heading": qsTr("报告事件"), "body": qsTr("服务端“报告事件”入口可查看所有 IED 的报告记录。发送记录表示服务端提交了发送，不代表对端已经处理；可结合通信日志排查。")}
            ]
        },
        {
            "key": "file", "title": qsTr("工程文件查看"),
            "summary": qsTr("离线浏览工程结构、通信地址和校验结果。"),
            "sections": [
                {"heading": qsTr("浏览模型"), "body": qsTr("选择“文件查看”并打开 SCD、ICD、CID 或 SSD 文件。通过左侧模型树和搜索定位 IED、逻辑设备、逻辑节点与数据对象；选择 IED 可查看访问点和通信 IP 信息。")},
                {"heading": qsTr("校验与定位"), "body": qsTr("查看文件校验问题，按提示定位到相应模型内容。文件查看仅用于浏览和校验，不会连接装置或启动模拟服务。")}
            ]
        },
        {
            "key": "protocol-model", "title": qsTr("协议速查：模型与文件"),
            "summary": qsTr("常用模型层级、对象引用和 SCL 文件。"),
            "sections": [
                {"heading": qsTr("信息模型"), "body": qsTr("IED（智能电子设备）→ LD（逻辑设备）→ LN（逻辑节点）→ DO（数据对象）→ DA（数据属性）。对象引用用于定位具体数据；实际名称与结构以工程文件和装置模型为准。")},
                {"heading": qsTr("常见逻辑节点"), "body": qsTr("LLN0：逻辑设备公共信息；XCBR：断路器；MMXU：测量；PTOC：过电流保护。一个装置可包含多个逻辑设备和逻辑节点。")},
                {"heading": qsTr("SCL 文件"), "body": qsTr("SCD：站级系统配置；ICD：IED 能力描述；CID：配置后的 IED 描述；SSD：系统规格描述。文件中的通信地址与数据模型仍需和现场装置核对。")}
            ]
        },
        {
            "key": "protocol-data", "title": qsTr("协议速查：FC 与数据类型"),
            "summary": qsTr("功能约束、常见数据类及品质时标。"),
            "sections": [
                {"heading": qsTr("常见功能约束 FC"), "body": qsTr("ST：状态信息；MX：测量值；SP：设定值；CF：配置；CO：控制。FC 用于区分数据属性的用途，不表示该属性一定可写。")},
                {"heading": qsTr("常见公共数据类 CDC"), "body": qsTr("SPS：单点状态；DPS：双点状态；MV：测量值；SPC：单点可控状态；DPC：双点可控状态。具体对象包含哪些属性，以模型定义为准。")},
                {"heading": qsTr("品质和时标"), "body": qsTr("q 表示装置提供的品质信息，t 表示装置时标；可结合品质、时钟状态与本机接收时间分析数据。缺少 q 或 t 时，不应推断品质良好或使用本机时间代替装置时标。")}
            ]
        },
        {
            "key": "protocol-report", "title": qsTr("协议速查：报告与控制"),
            "summary": qsTr("数据集、报告控制块、触发原因和控制模型。"),
            "sections": [
                {"heading": qsTr("数据集与报告控制块"), "body": qsTr("DataSet 是数据成员集合，RCB（报告控制块）决定报告相关配置。URCB 为无缓冲报告；BRCB 可缓冲事件，但仍受装置配置和缓冲容量限制，不能保证断线期间事件不丢失。")},
                {"heading": qsTr("常见报告字段"), "body": qsTr("RptID：报告标识；DatSet：关联数据集；TrgOps：触发选项；BufTm：缓冲时间；IntgPd：完整性周期；ConfRev：配置版本。常见触发包括数据变化 dchg、品质变化 qchg、数据更新 dupd、周期和 GI（总召）。")},
                {"heading": qsTr("控制模型"), "body": qsTr("常见控制方式包括直接执行和先选择后执行（SBO）；是否需要增强安全检查取决于装置模型与配置。命令被受理不等于现场设备已动作，应结合状态点或报告确认。")}
            ]
        },
        {
            "key": "protocol-network", "title": qsTr("协议速查：通信方式"),
            "summary": qsTr("区分 MMS、GOOSE 和采样值通信。"),
            "sections": [
                {"heading": qsTr("MMS"), "body": qsTr("MMS 常用于客户端与服务端之间的模型浏览、读写、控制和报告，通常使用 TCP 102 端口；现场仍应核对装置端口和网络配置。")},
                {"heading": qsTr("GOOSE 与 SV"), "body": qsTr("GOOSE 常用于事件信息发布；SV（采样值）用于发布采样数据。二者是 IEC 61850 中与 MMS 不同的通信方式，本工具当前不提供 GOOSE 或 SV 调试功能。")}
            ]
        }
    ]

    function updateSearch() {
        searchResultModel.clear()
        highlightedSectionIndex = -1
        const query = searchField.text.trim().toLowerCase()
        if (!query)
            return
        for (let pageIndex = 0; pageIndex < documents.length; ++pageIndex) {
            const page = documents[pageIndex]
            const titleText = page.title + " " + page.summary
            if (titleText.toLowerCase().indexOf(query) >= 0)
                searchResultModel.append({pageIndex: pageIndex, sectionIndex: -1,
                                          pageTitle: page.title, snippet: page.summary})
            for (let sectionIndex = 0; sectionIndex < page.sections.length; ++sectionIndex) {
                const section = page.sections[sectionIndex]
                const text = section.heading + "：" + section.body
                const position = text.toLowerCase().indexOf(query)
                if (position < 0)
                    continue
                const start = Math.max(0, position - 20)
                const end = Math.min(text.length, position + query.length + 45)
                searchResultModel.append({pageIndex: pageIndex, sectionIndex: sectionIndex,
                                          pageTitle: page.title,
                                          snippet: (start > 0 ? "…" : "") + text.slice(start, end)
                                                   + (end < text.length ? "…" : "")})
            }
        }
    }

    function openSearchResult(index) {
        if (index < 0 || index >= searchResultModel.count)
            return
        const result = searchResultModel.get(index)
        currentDocumentIndex = result.pageIndex
        highlightedSectionIndex = result.sectionIndex
        const sectionIndex = result.sectionIndex
        Qt.callLater(function() {
            const flickable = documentContent.contentItem
            const section = sectionRepeater.itemAt(sectionIndex)
            if (!flickable || flickable.contentY === undefined)
                return
            const y = section ? section.mapToItem(documentBody, 0, 0).y : 0
            flickable.contentY = Math.max(0, Math.min(y - 12, flickable.contentHeight - flickable.height))
        })
    }

    ListModel { id: searchResultModel; objectName: "mdl_61850_documentation_search" }

    contentItem: RowLayout {
        spacing: 0

        Rectangle {
            Layout.preferredWidth: Math.min(270, guideDialog.availableWidth * 0.38)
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
                    spacing: 9
                    ModernIcon { name: "document"; iconSize: 19; iconColor: Theme.accent }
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
                        objectName: "le_61850_documentation_search"
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        placeholderText: qsTr("搜索标题和正文")
                        Accessible.name: qsTr("搜索文档")
                        onTextChanged: guideDialog.updateSearch()
                        onAccepted: guideDialog.openSearchResult(0)
                        Keys.onEscapePressed: clear()
                    }
                    AppToolButton {
                        visible: searchField.text.length > 0
                        Accessible.name: qsTr("清除搜索")
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("清除搜索")
                        onClicked: { searchField.clear(); searchField.forceActiveFocus() }
                        contentItem: ModernIcon { name: "close"; iconSize: 14; iconColor: Theme.secondaryText }
                    }
                }

                Label {
                    Layout.fillWidth: true
                    visible: searchField.text.trim().length > 0
                    text: searchResultModel.count > 0 ? qsTr("找到 %1 条结果").arg(searchResultModel.count)
                                                      : qsTr("没有找到匹配内容")
                    color: Theme.secondaryText
                    font.pixelSize: Theme.fontSmall
                    wrapMode: Text.WordWrap
                }
                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.divider }

                ListView {
                    id: documentTree
                    objectName: "lsv_61850_documentation_tree"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: searchField.text.trim().length === 0
                    model: guideDialog.documents
                    clip: true
                    spacing: 2
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }
                    delegate: Button {
                        id: documentRow
                        required property int index
                        required property var modelData
                        readonly property bool selected: index === guideDialog.currentDocumentIndex
                        objectName: "btn_61850_documentation_" + modelData.key
                        width: documentTree.width
                        height: 36
                        hoverEnabled: true
                        Accessible.name: modelData.title
                        background: Rectangle {
                            radius: Theme.radiusSmall
                            color: documentRow.selected ? Theme.accentSoft
                                 : documentRow.hovered || documentRow.down ? Theme.surfaceBlue : "transparent"
                            border.width: documentRow.visualFocus ? 1 : 0
                            border.color: Theme.accent
                        }
                        contentItem: RowLayout {
                            spacing: 8
                            ModernIcon { name: "document"; iconSize: 15; iconColor: documentRow.selected ? Theme.accent : Theme.accentDark }
                            Label {
                                Layout.fillWidth: true
                                text: documentRow.modelData.title
                                color: documentRow.selected ? Theme.accentDark : Theme.secondaryText
                                font.pixelSize: Theme.fontSmall
                                font.weight: documentRow.selected ? Font.DemiBold : Font.Normal
                                elide: Text.ElideRight
                            }
                        }
                        onClicked: {
                            guideDialog.currentDocumentIndex = index
                            guideDialog.highlightedSectionIndex = -1
                            documentContent.contentItem.contentY = 0
                        }
                    }
                }

                ListView {
                    id: searchResults
                    objectName: "lsv_61850_documentation_searchresults"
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
                        objectName: "btn_61850_documentation_result_" + index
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
                            Label { Layout.fillWidth: true; text: searchResult.pageTitle; color: Theme.primaryText; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold; elide: Text.ElideRight }
                            Label { Layout.fillWidth: true; text: searchResult.snippet; color: Theme.secondaryText; font.pixelSize: Theme.fontSmall; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight }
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

        ScrollView {
            id: documentContent
            objectName: "lsv_61850_documentation_content"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ScrollBar.vertical: AppScrollBar { policy: ScrollBar.AsNeeded }

            ColumnLayout {
                id: documentBody
                width: Math.max(0, documentContent.availableWidth - documentContent.effectiveScrollBarWidth)
                spacing: 12
                Label {
                    Layout.fillWidth: true
                    text: guideDialog.documents[guideDialog.currentDocumentIndex].title
                    color: Theme.headingText
                    font.pixelSize: Theme.fontHeading
                    font.weight: Font.Bold
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    text: guideDialog.documents[guideDialog.currentDocumentIndex].summary
                    color: Theme.mutedText
                    font.pixelSize: Theme.fontBody
                    wrapMode: Text.WordWrap
                }
                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.divider }
                Repeater {
                    id: sectionRepeater
                    model: guideDialog.documents[guideDialog.currentDocumentIndex].sections
                    delegate: ColumnLayout {
                        id: section
                        required property int index
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 8
                        Label {
                            Layout.fillWidth: true
                            text: section.modelData.heading
                            color: Theme.primaryText
                            font.pixelSize: Theme.fontSection
                            font.weight: Font.Bold
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            text: section.modelData.body
                            color: Theme.secondaryText
                            font.pixelSize: Theme.fontBody
                            lineHeight: 1.4
                            wrapMode: Text.WordWrap
                            background: Rectangle {
                                color: Theme.accentSoft
                                radius: Theme.radiusSmall
                                visible: guideDialog.highlightedSectionIndex === section.index
                            }
                        }
                    }
                }
            }
        }
    }
}
