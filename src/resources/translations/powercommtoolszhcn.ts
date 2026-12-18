<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="zh_CN">
<context>
    <name>AppPages</name>
    <message>
        <location filename="../../qml/AppPages.qml" line="34"/>
        <source>首页</source>
        <translation>首页</translation>
    </message>
    <message>
        <location filename="../../qml/AppPages.qml" line="35"/>
        <source>网络工具</source>
        <translation>网络工具</translation>
    </message>
    <message>
        <location filename="../../qml/AppPages.qml" line="42"/>
        <location filename="../../qml/AppPages.qml" line="54"/>
        <source>Client</source>
        <translation>客户端调试</translation>
    </message>
    <message>
        <location filename="../../qml/AppPages.qml" line="43"/>
        <source>Server simulator</source>
        <translation>模拟服务端</translation>
    </message>
    <message>
        <location filename="../../qml/AppPages.qml" line="44"/>
        <location filename="../../qml/AppPages.qml" line="56"/>
        <source>Log analysis</source>
        <translation>通信日志分析</translation>
    </message>
    <message>
        <location filename="../../qml/AppPages.qml" line="45"/>
        <source>Troubleshooting</source>
        <translation>故障排查</translation>
    </message>
    <message>
        <location filename="../../qml/AppPages.qml" line="55"/>
        <source>IED simulator</source>
        <translation>IED 模拟器</translation>
    </message>
    <message>
        <location filename="../../qml/AppPages.qml" line="70"/>
        <source>文件解析</source>
        <translation>文件解析</translation>
    </message>
    <message>
        <location filename="../../qml/AppPages.qml" line="71"/>
        <location filename="../../qml/AppPages.qml" line="172"/>
        <source>报文监视</source>
        <translation>报文监视</translation>
    </message>
    <message>
        <location filename="../../qml/AppPages.qml" line="72"/>
        <source>设置</source>
        <translation>设置</translation>
    </message>
    <message>
        <location filename="../../qml/AppPages.qml" line="66"/>
        <source>TCP 调试</source>
        <translation>TCP 调试</translation>
    </message>
    <message>
        <location filename="../../qml/AppPages.qml" line="67"/>
        <source>RTU 调试</source>
        <translation>RTU 调试</translation>
    </message>
    <message>
        <location filename="../../qml/AppPages.qml" line="157"/>
        <source>IEC 60870-5-103 规约工具工作区</source>
        <translation>IEC 60870-5-103 规约工具工作区</translation>
    </message>
    <message>
        <location filename="../../qml/AppPages.qml" line="173"/>
        <source>协议报文监视工作区尚未接入</source>
        <translation>协议报文监视工作区尚未接入</translation>
    </message>
</context>
<context>
    <name>ApplicationLogService</name>
    <message>
        <location filename="../../app/applicationlogging/applicationlogservice.cpp" line="80"/>
        <source>Too many files for the diagnostic bundle.</source>
        <translation>诊断包文件数量过多。</translation>
    </message>
    <message>
        <location filename="../../app/applicationlogging/applicationlogservice.cpp" line="96"/>
        <location filename="../../app/applicationlogging/applicationlogservice.cpp" line="116"/>
        <source>Could not read %1: %2</source>
        <translation>无法读取 %1：%2</translation>
    </message>
    <message>
        <location filename="../../app/applicationlogging/applicationlogservice.cpp" line="106"/>
        <location filename="../../app/applicationlogging/applicationlogservice.cpp" line="167"/>
        <source>The diagnostic bundle exceeds the ZIP format limits.</source>
        <translation>诊断包超出 ZIP 格式限制。</translation>
    </message>
    <message>
        <location filename="../../app/applicationlogging/applicationlogservice.cpp" line="196"/>
        <source>Could not finish the diagnostic bundle.</source>
        <translation>无法完成诊断包写入。</translation>
    </message>
    <message>
        <location filename="../../app/applicationlogging/applicationlogservice.cpp" line="278"/>
        <source>Could not create the log directory.</source>
        <translation>无法创建日志目录。</translation>
    </message>
    <message>
        <location filename="../../app/applicationlogging/applicationlogservice.cpp" line="282"/>
        <source>The operating system could not open the log directory.</source>
        <translation>操作系统无法打开日志目录。</translation>
    </message>
    <message>
        <location filename="../../app/applicationlogging/applicationlogservice.cpp" line="296"/>
        <source>Select a local ZIP file.</source>
        <translation>请选择本地 ZIP 文件。</translation>
    </message>
    <message>
        <location filename="../../app/applicationlogging/applicationlogservice.cpp" line="320"/>
        <source>Log file is too large to export: %1</source>
        <translation>日志文件过大，无法导出：%1</translation>
    </message>
    <message>
        <location filename="../../app/applicationlogging/applicationlogservice.cpp" line="292"/>
        <source>A diagnostic bundle export is already running.</source>
        <translation>已有诊断包导出任务正在进行。</translation>
    </message>
    <message>
        <source>Could not create a temporary diagnostic directory.</source>
        <translation>无法创建临时诊断目录。</translation>
    </message>
    <message>
        <source>Diagnostic bundle limits exceeded (256 files, 64 MiB per file, 256 MiB total). Save the recording separately or select a smaller recording.</source>
        <translation>诊断包超出限制（最多 256 个文件、单个文件 64 MiB、总计 256 MiB）。请单独保存录制，或选择较小的录制。</translation>
    </message>
    <message>
        <source>Diagnostic source is unavailable or is a link: %1</source>
        <translation>诊断数据源不可用或为链接：%1</translation>
    </message>
    <message>
        <source>The diagnostic log directory must not be a link.</source>
        <translation>诊断日志目录不能是链接。</translation>
    </message>
    <message>
        <source>The communication snapshot exceeds the 200000 record offline reading limit.</source>
        <translation>通信快照超出离线读取上限（200000 条记录）。</translation>
    </message>
    <message>
        <source>The communication recording directory is unavailable or is a link.</source>
        <translation>通信录制目录不可用或为链接。</translation>
    </message>
    <message>
        <source>The recording session metadata path must not be a link.</source>
        <translation>录制会话元数据路径不能是链接。</translation>
    </message>
    <message>
        <source>The recording session metadata is invalid or changed during export.</source>
        <translation>录制会话元数据无效，或在导出期间发生了变化。</translation>
    </message>
    <message>
        <source>The recording exceeds the 128 MiB offline reading limit. Save it separately or select a smaller recording.</source>
        <translation>录制超出离线读取上限（128 MiB）。请单独保存，或选择较小的录制。</translation>
    </message>
    <message>
        <source>Could not encode communication snapshot %1: %2</source>
        <translation>无法编码通信快照 %1：%2</translation>
    </message>
    <message>
        <source>The communication snapshot exceeds the diagnostic bundle size limits.</source>
        <translation>通信快照超出诊断包大小限制。</translation>
    </message>
    <message>
        <source>A diagnostic source changed into a link during export.</source>
        <translation>某个诊断数据源在导出期间变成了链接。</translation>
    </message>
    <message>
        <source>Could not read or stage diagnostic source: %1</source>
        <translation>无法读取诊断数据源或将其复制到临时目录：%1</translation>
    </message>
    <message>
        <source>A diagnostic source was truncated or could not be copied: %1</source>
        <translation>诊断数据源被截断或无法复制：%1</translation>
    </message>
    <message>
        <source>The recording exceeds the offline reading limits. Save it separately.</source>
        <translation>录制超出离线读取限制。请单独保存。</translation>
    </message>
    <message>
        <source>A recording line exceeds the offline reading limit. Save it separately.</source>
        <translation>录制中的某一行超出离线读取限制。请单独保存。</translation>
    </message>
    <message>
        <source>The diagnostic bundle exceeds 256 MiB. Save the recording separately.</source>
        <translation>诊断包超出 256 MiB。请单独保存录制。</translation>
    </message>
    <message>
        <source>A communication diagnostic source is unavailable or belongs to another thread.</source>
        <translation>某个通信诊断数据源不可用，或属于其他线程。</translation>
    </message>
</context>
<context>
    <name>CommunicationLogController</name>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="395"/>
        <source>已暂停显示，通信采集继续</source>
        <translation>已暂停显示，通信采集继续</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="440"/>
        <source>协议：%1 · 通道：%2 · 会话：%3
本地：%4
对端：%5
来源：%6</source>
        <translation>协议：%1 · 通道：%2 · 会话：%3
本地：%4
对端：%5
来源：%6</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="500"/>
        <source>未记录</source>
        <translation>未记录</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="506"/>
        <source>远端</source>
        <translation>远端</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="507"/>
        <source>本地</source>
        <translation>本地</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="508"/>
        <source>请求参数</source>
        <translation>请求参数</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="509"/>
        <source>请求状态</source>
        <translation>请求状态</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="510"/>
        <source>错误来源</source>
        <translation>错误来源</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="511"/>
        <source>失败阶段</source>
        <translation>失败阶段</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="512"/>
        <source>连接组</source>
        <translation>连接组</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="513"/>
        <source>连接尝试</source>
        <translation>连接尝试</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="514"/>
        <source>操作编号</source>
        <translation>操作编号</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="515"/>
        <source>请求编号</source>
        <translation>请求编号</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="516"/>
        <source>协议交换编号</source>
        <translation>协议交换编号</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="517"/>
        <source>错误域</source>
        <translation>错误域</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="518"/>
        <source>错误码</source>
        <translation>错误码</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="519"/>
        <source>错误上下文</source>
        <translation>错误上下文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="520"/>
        <source>快照点数</source>
        <translation>快照点数</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="521"/>
        <source>耗时(ms)</source>
        <translation>耗时(ms)</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="527"/>
        <source>记录来源</source>
        <translation>记录来源</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="528"/>
        <source>未提供明确关联，无法统计</source>
        <translation>未提供明确关联，无法统计</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="528"/>
        <source>未记录会话，无法统计关联报文</source>
        <translation>未记录会话，无法统计关联报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="530"/>
        <source>发送证据</source>
        <translation>发送证据</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="530"/>
        <source>保留记录中关联 TX 0 条</source>
        <translation>保留记录中关联 TX 0 条</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="531"/>
        <source>关联 TX %1 条 · %2%3</source>
        <translation>关联 TX %1 条 · %2%3</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="531"/>
        <source> 等</source>
        <translation> 等</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="532"/>
        <source>接收证据</source>
        <translation>接收证据</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="532"/>
        <source>关联 RX %1 条（不等同有效应答）</source>
        <translation>关联 RX %1 条（不等同有效应答）</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="533"/>
        <source>解析状态</source>
        <translation>解析状态</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="533"/>
        <source>无关联 RX 可核对</source>
        <translation>无关联 RX 可核对</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="534"/>
        <source>关联 RX：成功 %1 · 失败 %2 · 未提供结果 %3</source>
        <translation>关联 RX：成功 %1 · 失败 %2 · 未提供结果 %3</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="535"/>
        <source>连接状态</source>
        <translation>连接状态</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="536"/>
        <source>证据范围</source>
        <translation>证据范围</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="536"/>
        <source>仅统计已保留的明确关联记录；%1</source>
        <translation>仅统计已保留的明确关联记录；%1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="537"/>
        <source>其中 %1 条具备抓包导出条件</source>
        <translation>其中 %1 条具备抓包导出条件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="537"/>
        <source>无关联链路帧证据</source>
        <translation>无关联链路帧证据</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="540"/>
        <source>协议提交</source>
        <translation>协议提交</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="541"/>
        <source>关联限制</source>
        <translation>关联限制</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="595"/>
        <source>协议：%1
通道：%2
会话：%3
本地：%4
远端：%5
方向：%6
原始长度：%7 B
关联编号：%8</source>
        <translation>协议：%1
通道：%2
会话：%3
本地：%4
远端：%5
方向：%6
原始长度：%7 B
关联编号：%8</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="648"/>
        <source>没有同来源、同时基的上一条可见报文</source>
        <translation>没有同来源、同时基的上一条可见报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="649"/>
        <source>；不是请求响应耗时</source>
        <translation>；不是请求响应耗时</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="694"/>
        <source>已到最后一个异常</source>
        <translation>已到最后一个异常</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="694"/>
        <source>已到第一个异常</source>
        <translation>已到第一个异常</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="715"/>
        <source>当前通道/会话的已显示缓存中没有异常事件</source>
        <translation>当前通道/会话的已显示缓存中没有异常事件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="717"/>
        <source>；还有 %1 条事件待刷新</source>
        <translation>；还有 %1 条事件待刷新</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="736"/>
        <source>已定位当前通道/会话的最近异常：%1</source>
        <translation>已定位当前通道/会话的最近异常：%1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="881"/>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="908"/>
        <source>请先选择要复制的通信事件</source>
        <translation>请先选择要复制的通信事件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="885"/>
        <source>已复制 %1 条通信事件</source>
        <translation>已复制 %1 条通信事件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="895"/>
        <source>请先选择要复制的报文</source>
        <translation>请先选择要复制的报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="899"/>
        <source>已复制 %1 条报文</source>
        <translation>已复制 %1 条报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="912"/>
        <source>已复制完整事件详情</source>
        <translation>已复制完整事件详情</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="928"/>
        <source>通信事件已清空</source>
        <translation>通信事件已清空</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="943"/>
        <source>报文日志已清空</source>
        <translation>报文日志已清空</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="970"/>
        <source>筛选条件已重置</source>
        <translation>筛选条件已重置</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1018"/>
        <source>缺少明确的会话或关联编号，无法定位报文</source>
        <translation>缺少明确的会话或关联编号，无法定位报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1030"/>
        <source>关联事件不在当前日志缓存中，请恢复显示或检查日志省略提示</source>
        <translation>关联事件不在当前日志缓存中，请恢复显示或检查日志省略提示</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1045"/>
        <source>关联事件当前不可见</source>
        <translation>关联事件当前不可见</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1053"/>
        <source>请选择具有明确会话身份的事件</source>
        <translation>请选择具有明确会话身份的事件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1057"/>
        <source>当前事件没有关联信息，可查看同会话上下文</source>
        <translation>当前事件没有关联信息，可查看同会话上下文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1087"/>
        <source>关联报文：%1 条（仅统计已保留记录）</source>
        <translation>关联报文：%1 条（仅统计已保留记录）</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1088"/>
        <source>同会话上下文：%1 条，按事件时间定位；时间接近不代表请求关联</source>
        <translation>同会话上下文：%1 条，按事件时间定位；时间接近不代表请求关联</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1268"/>
        <source>没有可保存的事件或报文</source>
        <translation>没有可保存的事件或报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1289"/>
        <source>已冻结 %1
事件 %2 条、报文 %3 条，包含待刷新记录；不受当前筛选影响。
已省略：事件 %4 条、报文 %5 条；已清空：事件 %6 条、报文 %7 条。
仅保存当前仍保留的记录，不能恢复已省略或清空的内容。</source>
        <translation>已冻结 %1
事件 %2 条、报文 %3 条，包含待刷新记录；不受当前筛选影响。
已省略：事件 %4 条、报文 %5 条；已清空：事件 %6 条、报文 %7 条。
仅保存当前仍保留的记录，不能恢复已省略或清空的内容。</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1302"/>
        <source>请先保存现场快照</source>
        <translation>请先保存现场快照</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1401"/>
        <source>请选择本地导出文件</source>
        <translation>请选择本地导出文件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1420"/>
        <source>正在保存已冻结的日志…</source>
        <translation>正在保存已冻结的日志…</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1095"/>
        <source>当前报文没有可定位的关联编号</source>
        <translation>当前报文没有可定位的关联编号</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1099"/>
        <source>当前报文缺少明确的会话身份，无法定位关联事件</source>
        <translation>当前报文缺少明确的会话身份，无法定位关联事件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1114"/>
        <source>正在显示关联事件：%1</source>
        <translation>正在显示关联事件：%1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1128"/>
        <source>关联筛选已清除</source>
        <translation>关联筛选已清除</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1207"/>
        <source>当前筛选结果没有可导出的记录；现场快照可包含尚未显示的记录</source>
        <translation>当前筛选结果没有可导出的记录；现场快照可包含尚未显示的记录</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1220"/>
        <source>没有待保存的日志快照，请重新发起导出</source>
        <translation>没有待保存的日志快照，请重新发起导出</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1225"/>
        <source>不支持的导出格式：%1</source>
        <translation>不支持的导出格式：%1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1196"/>
        <source>不支持的记录类型：%1</source>
        <translation>不支持的记录类型：%1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1476"/>
        <source>通信事件缺少协议标识</source>
        <translation>通信事件缺少协议标识</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1478"/>
        <source>通信事件缺少通道标识</source>
        <translation>通信事件缺少通道标识</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1480"/>
        <source>通信事件缺少严重级别</source>
        <translation>通信事件缺少严重级别</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1482"/>
        <source>通信事件缺少分类键</source>
        <translation>通信事件缺少分类键</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1484"/>
        <source>通信事件摘要为空</source>
        <translation>通信事件摘要为空</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1494"/>
        <source>报文记录缺少协议标识</source>
        <translation>报文记录缺少协议标识</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1496"/>
        <source>报文记录缺少通道标识</source>
        <translation>报文记录缺少通道标识</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1500"/>
        <source>报文方向必须是 RX、TX 或 Unknown</source>
        <translation>报文方向必须是 RX、TX 或 Unknown</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1502"/>
        <source>报文记录缺少协议层标识</source>
        <translation>报文记录缺少协议层标识</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1504"/>
        <source>报文记录缺少消息类型键</source>
        <translation>报文记录缺少消息类型键</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1506"/>
        <source>完整原始报文不能为空</source>
        <translation>完整原始报文不能为空</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="396"/>
        <source>已恢复显示</source>
        <translation>已恢复显示</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="71"/>
        <source>协议回调采集</source>
        <translation>协议回调采集</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="73"/>
        <source>界面接收（受界面调度影响）</source>
        <translation>界面接收（受界面调度影响）</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="75"/>
        <source>Core 诊断创建</source>
        <translation>Core 诊断创建</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="76"/>
        <source>接入方提供</source>
        <translation>接入方提供</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="147"/>
        <source>已保存日志快照：%1</source>
        <translation>已保存日志快照：%1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="152"/>
        <source>日志保存失败；可从导出菜单重试已冻结的记录</source>
        <translation>日志保存失败；可从导出菜单重试已冻结的记录</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="685"/>
        <source>已定位到异常：%1</source>
        <translation>已定位到异常：%1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="693"/>
        <source>当前筛选结果没有异常事件</source>
        <translation>当前筛选结果没有异常事件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="656"/>
        <source>当前筛选结果没有可定位的事件</source>
        <translation>当前筛选结果没有可定位的事件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1188"/>
        <location filename="../../services/communicationlog/communicationlogcontroller.cpp" line="1397"/>
        <source>已有导出任务正在进行</source>
        <translation>已有导出任务正在进行</translation>
    </message>
</context>
<context>
    <name>CommunicationLogExporter</name>
    <message>
        <location filename="../../services/communicationlog/communicationlogexporter.cpp" line="229"/>
        <location filename="../../services/communicationlog/communicationlogexporter.cpp" line="250"/>
        <source>导出路径为空</source>
        <translation>导出路径为空</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogexporter.cpp" line="378"/>
        <location filename="../../services/communicationlog/communicationlogexporter.cpp" line="393"/>
        <source>写入导出文件失败</source>
        <translation>写入导出文件失败</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogexporter.cpp" line="120"/>
        <location filename="../../services/communicationlog/communicationlogexporter.cpp" line="258"/>
        <source>当前筛选结果没有可导出的报文</source>
        <translation>当前筛选结果没有可导出的报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogexporter.cpp" line="127"/>
        <source>序号 %1 没有完整原始帧，不能导出抓包文件</source>
        <translation>序号 %1 没有完整原始帧，不能导出抓包文件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogexporter.cpp" line="133"/>
        <source>序号 %1 未提供有效的抓包链路类型</source>
        <translation>序号 %1 未提供有效的抓包链路类型</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogexporter.cpp" line="141"/>
        <source>PCAP 不支持混合链路类型，请改用 PCAPNG</source>
        <translation>PCAP 不支持混合链路类型，请改用 PCAPNG</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogexporter.cpp" line="233"/>
        <source>通信事件不支持导出为抓包格式</source>
        <translation>通信事件不支持导出为抓包格式</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/communicationlogexporter.cpp" line="237"/>
        <source>当前筛选结果没有可导出的通信事件</source>
        <translation>当前筛选结果没有可导出的通信事件</translation>
    </message>
</context>
<context>
    <name>CommunicationLogPanel</name>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="185"/>
        <source>信息</source>
        <translation>信息</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="185"/>
        <source>警告</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="185"/>
        <source>错误</source>
        <translation>错误</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="185"/>
        <source>调试</source>
        <translation>调试</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="186"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="858"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1331"/>
        <source>发送</source>
        <translation>发送</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="186"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="858"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1331"/>
        <source>接收</source>
        <translation>接收</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="478"/>
        <source>说明：</source>
        <translation>说明：</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="439"/>
        <source>查看关联报文</source>
        <translation>查看关联报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="455"/>
        <source>摘要</source>
        <translation>摘要</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="455"/>
        <source>原始报文</source>
        <translation>原始报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="455"/>
        <source>上下文</source>
        <translation>上下文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="474"/>
        <source>方向：</source>
        <translation>方向：</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="475"/>
        <source>对端地址：</source>
        <translation>对端地址：</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="476"/>
        <source>本端地址：</source>
        <translation>本端地址：</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="477"/>
        <source>功能：</source>
        <translation>功能：</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="479"/>
        <source>时间：</source>
        <translation>时间：</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="483"/>
        <source>原始长度：</source>
        <translation>原始长度：</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="483"/>
        <source>%1 字节</source>
        <translation>%1 字节</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="484"/>
        <source>解析状态：</source>
        <translation>解析状态：</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="484"/>
        <source>已解析</source>
        <translation>已解析</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="484"/>
        <source>解析失败</source>
        <translation>解析失败</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="484"/>
        <source>尚无解析结果</source>
        <translation>尚无解析结果</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="485"/>
        <source>报文详情：</source>
        <translation>报文详情：</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="485"/>
        <source>请选择一条报文</source>
        <translation>请选择一条报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="512"/>
        <source>原始报文不可用</source>
        <translation>原始报文不可用</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="598"/>
        <source>文本文件 (*.txt)</source>
        <translation>文本文件 (*.txt)</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="598"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="644"/>
        <source>JSON 文件 (*.json)</source>
        <translation>JSON 文件 (*.json)</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="100"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="603"/>
        <source>PCAP 文件 (*.pcap)</source>
        <translation>PCAP 文件 (*.pcap)</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="101"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="605"/>
        <source>PCAPNG 文件 (*.pcapng)</source>
        <translation>PCAPNG 文件 (*.pcapng)</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="162"/>
        <source>当前筛选下暂无同会话报文</source>
        <translation>当前筛选下暂无同会话报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="162"/>
        <source>会话身份未记录，无法查看上下文</source>
        <translation>会话身份未记录，无法查看上下文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="168"/>
        <source>还有 %1 条报文待刷新；暂停显示不会停止采集</source>
        <translation>还有 %1 条报文待刷新；暂停显示不会停止采集</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="170"/>
        <source>当前筛选下没有匹配报文，请检查筛选条件</source>
        <translation>当前筛选下没有匹配报文，请检查筛选条件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="171"/>
        <source>当前缓存没有协议报文，请查看通信事件确认连接或采集状态</source>
        <translation>当前缓存没有协议报文，请查看通信事件确认连接或采集状态</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="176"/>
        <source>搜索：%1</source>
        <translation>搜索：%1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="178"/>
        <source>方向：%1</source>
        <translation>方向：%1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="180"/>
        <source>层级：%1</source>
        <translation>层级：%1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="182"/>
        <source>功能：%1</source>
        <translation>功能：%1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="191"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="194"/>
        <source>全部</source>
        <translation>全部</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="194"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="201"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="203"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="350"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1246"/>
        <source>未记录</source>
        <translation>未记录</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="194"/>
        <source>通道 %1</source>
        <translation>通道 %1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="199"/>
        <source>会话 %1</source>
        <translation>会话 %1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="201"/>
        <source>通道 %1 · </source>
        <translation>通道 %1 · </translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="202"/>
        <source>对端 %1 · 会话 %2</source>
        <translation>对端 %1 · 会话 %2</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="343"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="793"/>
        <source>事件详情</source>
        <translation>事件详情</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="350"/>
        <source>请求 / 关联号：%1    会话：%2</source>
        <translation>请求 / 关联号：%1    会话：%2</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="371"/>
        <source>事件上下文</source>
        <translation>事件上下文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="371"/>
        <source>通信证据</source>
        <translation>通信证据</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="406"/>
        <source>协议 TX 记录不等于链路已发送；关联 RX 不等于业务应答成功。</source>
        <translation>协议 TX 记录不等于链路已发送；关联 RX 不等于业务应答成功。</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="425"/>
        <source>部分日志已省略或裁剪</source>
        <translation>部分日志已省略或裁剪</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="426"/>
        <source>  待刷新 %1 条</source>
        <translation>  待刷新 %1 条</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="438"/>
        <source>复制完整详情</source>
        <translation>复制完整详情</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="440"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1220"/>
        <source>同会话上下文</source>
        <translation>同会话上下文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="480"/>
        <source>时间来源：</source>
        <translation>时间来源：</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="481"/>
        <source>与上一条可见报文间隔：</source>
        <translation>与上一条可见报文间隔：</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="482"/>
        <source>间隔计时来源：</source>
        <translation>间隔计时来源：</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="623"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="967"/>
        <source>保存现场快照</source>
        <translation>保存现场快照</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="643"/>
        <source>保存现场快照：全部缓存与待刷新事件、报文</source>
        <translation>保存现场快照：全部缓存与待刷新事件、报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="655"/>
        <source>当前连接状态</source>
        <translation>当前连接状态</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="684"/>
        <source>日志设置</source>
        <translation>日志设置</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="703"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="715"/>
        <source>事件保留条数</source>
        <translation>事件保留条数</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="718"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="730"/>
        <source>报文保留条数</source>
        <translation>报文保留条数</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="735"/>
        <source>降低保留条数会立即裁剪已缓存的记录；只影响界面缓存，不改变已导出的日志。</source>
        <translation>降低保留条数会立即裁剪已缓存的记录；只影响界面缓存，不改变已导出的日志。</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="746"/>
        <source>导出默认目录</source>
        <translation>导出默认目录</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="758"/>
        <source>未设置（使用系统默认目录）</source>
        <translation>未设置（使用系统默认目录）</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="765"/>
        <source>选择…</source>
        <translation>选择…</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="771"/>
        <source>清除</source>
        <translation>清除</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="782"/>
        <source>选择导出默认目录</source>
        <translation>选择导出默认目录</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="793"/>
        <source>报文详情</source>
        <translation>报文详情</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="803"/>
        <source>导出事件…</source>
        <translation>导出事件…</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="804"/>
        <source>导出报文…</source>
        <translation>导出报文…</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="805"/>
        <source>重试上次导出…</source>
        <translation>重试上次导出…</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="807"/>
        <source>再次保存现场快照…</source>
        <translation>再次保存现场快照…</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="813"/>
        <source>当前连接状态…</source>
        <translation>当前连接状态…</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="818"/>
        <source>复制选中事件</source>
        <translation>复制选中事件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="819"/>
        <source>复制完整事件详情</source>
        <translation>复制完整事件详情</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="820"/>
        <source>复制选中报文</source>
        <translation>复制选中报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="822"/>
        <source>报文筛选…</source>
        <translation>报文筛选…</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="823"/>
        <source>重置所有筛选</source>
        <translation>重置所有筛选</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="824"/>
        <source>定位关联事件</source>
        <translation>定位关联事件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="829"/>
        <source>查看事件详情</source>
        <translation>查看事件详情</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="830"/>
        <source>查看报文详情</source>
        <translation>查看报文详情</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="831"/>
        <source>收起详情</source>
        <translation>收起详情</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="833"/>
        <source>日志设置…</source>
        <translation>日志设置…</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="835"/>
        <source>清空全部事件</source>
        <translation>清空全部事件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="836"/>
        <source>清空全部报文</source>
        <translation>清空全部报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="845"/>
        <source>事件筛选</source>
        <translation>事件筛选</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="857"/>
        <source>报文筛选</source>
        <translation>报文筛选</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="858"/>
        <source>全部方向</source>
        <translation>全部方向</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="859"/>
        <source>全部层级</source>
        <translation>全部层级</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="860"/>
        <source>全部功能</source>
        <translation>全部功能</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="848"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="861"/>
        <source>完成</source>
        <translation>完成</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="874"/>
        <source>通信日志</source>
        <translation>通信日志</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="950"/>
        <source>暂停显示</source>
        <translation>暂停显示</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="952"/>
        <source>暂停显示不会停止协议采集</source>
        <translation>暂停显示不会停止协议采集</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="954"/>
        <source>自动跟随</source>
        <translation>自动跟随</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="980"/>
        <source>更多操作</source>
        <translation>更多操作</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="996"/>
        <source>通信对象</source>
        <translation>通信对象</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1001"/>
        <source>全部通道</source>
        <translation>全部通道</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1017"/>
        <source>全部会话</source>
        <translation>全部会话</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="957"/>
        <source>导出…</source>
        <translation>导出…</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1031"/>
        <source>通信事件</source>
        <translation>通信事件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1032"/>
        <source>协议报文</source>
        <translation>协议报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1063"/>
        <source>关联事件  %1</source>
        <translation>关联事件  %1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1063"/>
        <source>通信事件  %1</source>
        <translation>通信事件  %1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="846"/>
        <source>全部级别</source>
        <translation>全部级别</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="847"/>
        <source>全部分类</source>
        <translation>全部分类</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="927"/>
        <source>问题排查</source>
        <translation>问题排查</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="906"/>
        <source>全屏日志</source>
        <translation>全屏日志</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="906"/>
        <source>恢复面板大小</source>
        <translation>恢复面板大小</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="931"/>
        <source>查看排查结论，日志保持可用</source>
        <translation>查看排查结论，日志保持可用</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="919"/>
        <source>两侧搜索不同，输入可同时替换</source>
        <translation>两侧搜索不同，输入可同时替换</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="919"/>
        <source>同时搜索事件和报文</source>
        <translation>同时搜索事件和报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="965"/>
        <source>现场快照…</source>
        <translation>现场快照…</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="969"/>
        <source>冻结当前缓存与待刷新记录，通信继续</source>
        <translation>冻结当前缓存与待刷新记录，通信继续</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1008"/>
        <source>全部连接组</source>
        <translation>全部连接组</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1066"/>
        <source>仅看异常</source>
        <translation>仅看异常</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1070"/>
        <source>显示当前筛选范围内的警告和错误</source>
        <translation>显示当前筛选范围内的警告和错误</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1074"/>
        <source>最近异常</source>
        <translation>最近异常</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1078"/>
        <source>定位当前通道/会话缓存中的最近异常，并清除事件的搜索、级别、分类和关联筛选</source>
        <translation>定位当前通道/会话缓存中的最近异常，并清除事件的搜索、级别、分类和关联筛选</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1080"/>
        <source>筛选…</source>
        <translation>筛选…</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1099"/>
        <source>搜索：%1 · </source>
        <translation>搜索：%1 · </translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1100"/>
        <source>仅看异常（警告和错误） · </source>
        <translation>仅看异常（警告和错误） · </translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1101"/>
        <source>级别：%1 · </source>
        <translation>级别：%1 · </translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1102"/>
        <source>分类：%1 · </source>
        <translation>分类：%1 · </translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1103"/>
        <source>已筛选 %1 / %2 条</source>
        <translation>已筛选 %1 / %2 条</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1113"/>
        <source>清除事件筛选</source>
        <translation>清除事件筛选</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1121"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1283"/>
        <source>时间</source>
        <translation>时间</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1122"/>
        <source>级别</source>
        <translation>级别</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1123"/>
        <source>分类</source>
        <translation>分类</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1124"/>
        <source>事件内容</source>
        <translation>事件内容</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1144"/>
        <source>无匹配事件，请调整筛选</source>
        <translation>无匹配事件，请调整筛选</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1144"/>
        <source>暂无通信事件</source>
        <translation>暂无通信事件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1180"/>
        <source>收起 −</source>
        <translation>收起 −</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1180"/>
        <source>详情 +</source>
        <translation>详情 +</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1215"/>
        <source>关联报文  %1</source>
        <translation>关联报文  %1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1215"/>
        <source>协议报文  %1</source>
        <translation>协议报文  %1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1284"/>
        <source>方向</source>
        <translation>方向</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1285"/>
        <source>功能</source>
        <translation>功能</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1286"/>
        <source>说明</source>
        <translation>说明</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="165"/>
        <source>当前筛选下暂无关联报文</source>
        <translation>当前筛选下暂无关联报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="165"/>
        <source>此事件未提供关联信息，可切换全部报文</source>
        <translation>此事件未提供关联信息，可切换全部报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="166"/>
        <source>选择左侧事件，或切换全部报文</source>
        <translation>选择左侧事件，或切换全部报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1370"/>
        <source>当前关联条件：所选事件</source>
        <translation>当前关联条件：所选事件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1370"/>
        <source>当前关联条件：所选报文</source>
        <translation>当前关联条件：所选报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1386"/>
        <source>跳到最新</source>
        <translation>跳到最新</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1401"/>
        <source>显示已暂停</source>
        <translation>显示已暂停</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1401"/>
        <source>实时显示</source>
        <translation>实时显示</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="897"/>
        <source>搜索</source>
        <translation>搜索</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="899"/>
        <source>显示搜索框</source>
        <translation>显示搜索框</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="935"/>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="937"/>
        <source>隐藏搜索框</source>
        <translation>隐藏搜索框</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1218"/>
        <source>全部报文</source>
        <translation>全部报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1220"/>
        <source>关联请求 / 事件</source>
        <translation>关联请求 / 事件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1246"/>
        <source>同会话上下文 · %1</source>
        <translation>同会话上下文 · %1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1247"/>
        <source>关联报文 · %1</source>
        <translation>关联报文 · %1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1247"/>
        <source>所选事件</source>
        <translation>所选事件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1249"/>
        <source>× 返回全部</source>
        <translation>× 返回全部</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1259"/>
        <source> · 已筛选 %1 / %2 条</source>
        <translation> · 已筛选 %1 / %2 条</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1272"/>
        <source>清除报文筛选</source>
        <translation>清除报文筛选</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1373"/>
        <source>协议日志 · 不代表网络交付</source>
        <translation>协议日志 · 不代表网络交付</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1394"/>
        <source>新增 %1</source>
        <translation>新增 %1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1395"/>
        <source>待刷新 %1</source>
        <translation>待刷新 %1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1396"/>
        <source>已省略 %1</source>
        <translation>已省略 %1</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="1370"/>
        <source>事件 %1/%2 · 报文 %3/%4</source>
        <translation>事件 %1/%2 · 报文 %3/%4</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="494"/>
        <source>仅显示已捕获的 %1 字节，原始报文 %2 字节</source>
        <translation>仅显示已捕获的 %1 字节，原始报文 %2 字节</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="207"/>
        <source>%1 ms</source>
        <translation>%1 毫秒</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="503"/>
        <source>自动换行</source>
        <translation>自动换行</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="597"/>
        <source>导出当前筛选结果：通信事件</source>
        <translation>导出当前筛选结果：通信事件</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="597"/>
        <source>导出当前筛选结果：协议报文</source>
        <translation>导出当前筛选结果：协议报文</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="826"/>
        <source>上一个异常</source>
        <translation>上一个异常</translation>
    </message>
    <message>
        <location filename="../../services/communicationlog/CommunicationLogPanel.qml" line="827"/>
        <source>下一个异常</source>
        <translation>下一个异常</translation>
    </message>
</context>
<context>
    <name>ComtradeWaveformBrowser</name>
    <message>
        <location filename="../../modules/fileanalysis/ComtradeWaveformBrowser.qml" line="61"/>
        <source>通道</source>
        <translation>通道</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ComtradeWaveformBrowser.qml" line="75"/>
        <source>单位：%1</source>
        <translation>单位：%1</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ComtradeWaveformBrowser.qml" line="76"/>
        <source>数字量 0 / 1</source>
        <translation>数字量 0 / 1</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ComtradeWaveformBrowser.qml" line="81"/>
        <source>时间窗：%1%</source>
        <translation>时间窗：%1%</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ComtradeWaveformBrowser.qml" line="87"/>
        <source>显示全部</source>
        <translation>显示全部</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ComtradeWaveformBrowser.qml" line="133"/>
        <source>没有可显示的采样数据</source>
        <translation>没有可显示的采样数据</translation>
    </message>
</context>
<context>
    <name>DetectionResultModel</name>
    <message>
        <location filename="../../modules/network/detectionresultmodel.cpp" line="22"/>
        <location filename="../../modules/network/detectionresultmodel.cpp" line="43"/>
        <source>检测中</source>
        <translation>检测中</translation>
    </message>
    <message>
        <location filename="../../modules/network/detectionresultmodel.cpp" line="33"/>
        <location filename="../../modules/network/detectionresultmodel.cpp" line="44"/>
        <source>成功</source>
        <translation>成功</translation>
    </message>
    <message>
        <location filename="../../modules/network/detectionresultmodel.cpp" line="33"/>
        <location filename="../../modules/network/detectionresultmodel.cpp" line="45"/>
        <source>已取消</source>
        <translation>已取消</translation>
    </message>
    <message>
        <location filename="../../modules/network/detectionresultmodel.cpp" line="33"/>
        <location filename="../../modules/network/detectionresultmodel.cpp" line="45"/>
        <source>失败</source>
        <translation>失败</translation>
    </message>
</context>
<context>
    <name>DwgCanvas</name>
    <message>
        <location filename="../../modules/fileanalysis/dwgcanvas.cpp" line="286"/>
        <source>DWG 浏览仅支持本地文件。</source>
        <translation>DWG 浏览仅支持本地文件。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/dwgcanvas.cpp" line="305"/>
        <source>未找到开源 DWG 解码器 LibreDWG。请安装 dwg2dxf，或设置 POWERCOMM_LIBREDWG_DWG2DXF。</source>
        <translation>未找到开源 DWG 解码器 LibreDWG。请安装 dwg2dxf，或设置 POWERCOMM_LIBREDWG_DWG2DXF。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/dwgcanvas.cpp" line="311"/>
        <source>无法创建 DWG 浏览临时目录。</source>
        <translation>无法创建 DWG 浏览临时目录。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/dwgcanvas.cpp" line="320"/>
        <source>无法启动 LibreDWG：%1</source>
        <translation>无法启动 LibreDWG：%1</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/dwgcanvas.cpp" line="326"/>
        <source>DWG 解码超过 120 秒，已停止。</source>
        <translation>DWG 解码超过 120 秒，已停止。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/dwgcanvas.cpp" line="334"/>
        <source>LibreDWG 无法解码此 DWG 文件。</source>
        <translation>LibreDWG 无法解码此 DWG 文件。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/dwgcanvas.cpp" line="335"/>
        <source>LibreDWG 解码失败：%1</source>
        <translation>LibreDWG 解码失败：%1</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/dwgcanvas.cpp" line="345"/>
        <source>已加载 %1 个图元、%2 个可搜索文字。</source>
        <translation>已加载 %1 个图元、%2 个可搜索文字。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/dwgcanvas.cpp" line="349"/>
        <source> %1 个对象未参与显示。</source>
        <translation> %1 个对象未参与显示。</translation>
    </message>
</context>
<context>
    <name>DwgFileBrowser</name>
    <message>
        <location filename="../../modules/fileanalysis/DwgFileBrowser.qml" line="25"/>
        <source>DWG 图纸 · 滚轮缩放，按住左键拖动</source>
        <translation>DWG 图纸 · 滚轮缩放，按住左键拖动</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/DwgFileBrowser.qml" line="33"/>
        <source>输入点位名称</source>
        <translation>输入点位名称</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/DwgFileBrowser.qml" line="42"/>
        <source>文字定位</source>
        <translation>文字定位</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/DwgFileBrowser.qml" line="43"/>
        <source>%1 个匹配</source>
        <translation>%1 个匹配</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/DwgFileBrowser.qml" line="48"/>
        <source>上一个</source>
        <translation>上一个</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/DwgFileBrowser.qml" line="55"/>
        <source>定位</source>
        <translation>定位</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/DwgFileBrowser.qml" line="65"/>
        <source>%1 / %2</source>
        <translation>%1 / %2</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/DwgFileBrowser.qml" line="66"/>
        <source>— / %1</source>
        <translation>— / %1</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/DwgFileBrowser.qml" line="71"/>
        <source>缩小</source>
        <translation>缩小</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/DwgFileBrowser.qml" line="79"/>
        <source>局部</source>
        <translation>局部</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/DwgFileBrowser.qml" line="84"/>
        <source>放大</source>
        <translation>放大</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/DwgFileBrowser.qml" line="91"/>
        <source>适应窗口</source>
        <translation>适应窗口</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/DwgFileBrowser.qml" line="158"/>
        <source>已定位：%1</source>
        <translation>已定位：%1</translation>
    </message>
</context>
<context>
    <name>FileAnalysisPage</name>
    <message>
        <source>无法解析文件：%1</source>
        <translation>无法解析文件：%1</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="78"/>
        <source>打开工程数据文件</source>
        <translation>打开工程数据文件</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="80"/>
        <source>支持的文件 (*.scd *.cid *.icd *.ssd *.ccd *.rcd *.e *.cime *.xls *.xlsx *.csv *.cfg *.dat *.svg *.dwg)</source>
        <translation>支持的文件 (*.scd *.cid *.icd *.ssd *.ccd *.rcd *.e *.cime *.xls *.xlsx *.csv *.cfg *.dat *.svg *.dwg)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="81"/>
        <source>SCL 文件（SCD / ICD / CID / SSD） (*.scd *.cid *.icd *.ssd)</source>
        <translation>SCL 文件（SCD / ICD / CID / SSD） (*.scd *.cid *.icd *.ssd)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="82"/>
        <source>CCD 装置配置 (*.ccd)</source>
        <translation>CCD 装置配置 (*.ccd)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="83"/>
        <source>COMTRADE 录波 (*.cfg *.dat)</source>
        <translation>COMTRADE 录波 (*.cfg *.dat)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="84"/>
        <source>SVG 图形结构 (*.svg)</source>
        <translation>SVG 图形结构 (*.svg)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="85"/>
        <source>DWG 图纸 (*.dwg)</source>
        <translation>DWG 图纸 (*.dwg)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="86"/>
        <source>RCD 文件 (*.rcd)</source>
        <translation>RCD 文件 (*.rcd)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="87"/>
        <source>CIM/E 文件 (*.e *.cime)</source>
        <translation>CIM/E 文件 (*.e *.cime)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="88"/>
        <source>主站点表 (*.xls *.xlsx *.csv)</source>
        <translation>主站点表 (*.xls *.xlsx *.csv)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="89"/>
        <source>所有文件 (*)</source>
        <translation>所有文件 (*)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="102"/>
        <source>文件解析</source>
        <translation>文件解析</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="103"/>
        <source>电力标准化文件解析、校验与点表转换工具</source>
        <translation>电力标准化文件解析、校验与点表转换工具</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="106"/>
        <source>SCL/CCD · RCD · CIM/E · 点表 · CFG/DAT · SVG · DWG</source>
        <translation>SCL/CCD · RCD · CIM/E · 点表 · CFG/DAT · SVG · DWG</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="110"/>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="337"/>
        <source>打开文件</source>
        <translation>打开文件</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="118"/>
        <source>文件校验</source>
        <translation>文件校验</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="124"/>
        <source>重新加载</source>
        <translation>重新加载</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="130"/>
        <source>生成点表</source>
        <translation>生成点表</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="135"/>
        <source>将在点表转换阶段提供</source>
        <translation>将在点表转换阶段提供</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="185"/>
        <source>收起此消息</source>
        <translation>收起此消息</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="211"/>
        <source>原图</source>
        <translation>原图</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="217"/>
        <source>节点与属性</source>
        <translation>节点与属性</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="250"/>
        <source>波形</source>
        <translation>波形</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="256"/>
        <source>数据表</source>
        <translation>数据表</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="317"/>
        <source>正在解析文件…</source>
        <translation>正在解析文件…</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="317"/>
        <source>还没有打开文件</source>
        <translation>还没有打开文件</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisPage.qml" line="327"/>
        <source>打开 SCL/CCD、RCD、CIM/E、点表、CFG/DAT、SVG 或 DWG 开始浏览</source>
        <translation>打开 SCL/CCD、RCD、CIM/E、点表、CFG/DAT、SVG 或 DWG 开始浏览</translation>
    </message>
</context>
<context>
    <name>FileAnalysisSession</name>
    <message>
        <location filename="../../modules/fileanalysis/fileanalysissession.cpp" line="52"/>
        <source>打开文件</source>
        <translation>打开文件</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/fileanalysissession.cpp" line="74"/>
        <source>正在解析当前文件，请稍候。</source>
        <translation>正在解析当前文件，请稍候。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/fileanalysissession.cpp" line="83"/>
        <source>请选择本地文件。</source>
        <translation>请选择本地文件。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/fileanalysissession.cpp" line="85"/>
        <source>请选择 SCL/CCD、RCD、CIM/E、XLS/XLSX/CSV、CFG/DAT、SVG 或 DWG 文件。</source>
        <translation>请选择 SCL/CCD、RCD、CIM/E、XLS/XLSX/CSV、CFG/DAT、SVG 或 DWG 文件。</translation>
    </message>
</context>
<context>
    <name>FileAnalysisWorkspacePage</name>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="28"/>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="184"/>
        <source>打开文件</source>
        <translation>打开文件</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="136"/>
        <source>打开工程数据文件</source>
        <translation>打开工程数据文件</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="138"/>
        <source>支持的文件 (*.scd *.cid *.icd *.ssd *.ccd *.rcd *.e *.cime *.xls *.xlsx *.csv *.cfg *.dat *.svg *.dwg)</source>
        <translation>支持的文件 (*.scd *.cid *.icd *.ssd *.ccd *.rcd *.e *.cime *.xls *.xlsx *.csv *.cfg *.dat *.svg *.dwg)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="139"/>
        <source>SCL 文件（SCD / ICD / CID / SSD） (*.scd *.cid *.icd *.ssd)</source>
        <translation>SCL 文件（SCD / ICD / CID / SSD） (*.scd *.cid *.icd *.ssd)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="140"/>
        <source>CCD 装置配置 (*.ccd)</source>
        <translation>CCD 装置配置 (*.ccd)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="141"/>
        <source>COMTRADE 录波 (*.cfg *.dat)</source>
        <translation>COMTRADE 录波 (*.cfg *.dat)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="142"/>
        <source>SVG 图形结构 (*.svg)</source>
        <translation>SVG 图形结构 (*.svg)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="143"/>
        <source>DWG 图纸 (*.dwg)</source>
        <translation>DWG 图纸 (*.dwg)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="144"/>
        <source>RCD 文件 (*.rcd)</source>
        <translation>RCD 文件 (*.rcd)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="145"/>
        <source>CIM/E 文件 (*.e *.cime)</source>
        <translation>CIM/E 文件 (*.e *.cime)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="146"/>
        <source>主站点表 (*.xls *.xlsx *.csv)</source>
        <translation>主站点表 (*.xls *.xlsx *.csv)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="147"/>
        <source>所有文件 (*)</source>
        <translation>所有文件 (*)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="176"/>
        <source>文件解析</source>
        <translation>文件解析</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="177"/>
        <source>多文件模型浏览、校验与点表转换工作区</source>
        <translation>多文件模型浏览、校验与点表转换工作区</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="180"/>
        <source>SCL/CCD · RCD · CIM/E · 点表 · CFG/DAT · SVG · DWG</source>
        <translation>SCL/CCD · RCD · CIM/E · 点表 · CFG/DAT · SVG · DWG</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="191"/>
        <source>文件校验</source>
        <translation>文件校验</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="199"/>
        <source>重新加载</source>
        <translation>重新加载</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="206"/>
        <source>生成点表</source>
        <translation>生成点表</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="211"/>
        <source>将在点表转换阶段提供</source>
        <translation>将在点表转换阶段提供</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="331"/>
        <source>关闭标签页 (Ctrl+W)</source>
        <translation>关闭标签页 (Ctrl+W)</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/FileAnalysisWorkspacePage.qml" line="368"/>
        <source>在新标签页中打开文件 (Ctrl+T)</source>
        <translation>在新标签页中打开文件 (Ctrl+T)</translation>
    </message>
</context>
<context>
    <name>FileBrowserController</name>
    <message>
        <location filename="../../modules/fileanalysis/filebrowsercontroller.cpp" line="109"/>
        <source>正在解析当前文件，请稍候。</source>
        <translation>正在解析当前文件，请稍候。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowsercontroller.cpp" line="114"/>
        <source>请选择本地文件。</source>
        <translation>请选择本地文件。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowsercontroller.cpp" line="121"/>
        <source>请选择 CCD、RCD、CIM/E、XLS/XLSX/CSV、CFG/DAT、SVG 或 DWG 文件。</source>
        <translation>请选择 CCD、RCD、CIM/E、XLS/XLSX/CSV、CFG/DAT、SVG 或 DWG 文件。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowsercontroller.cpp" line="135"/>
        <source>正在解析 %1…</source>
        <translation>正在解析 %1…</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowsercontroller.cpp" line="161"/>
        <source>文件解析完成后才能关闭。</source>
        <translation>文件解析完成后才能关闭。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowsercontroller.cpp" line="199"/>
        <source>全部状态</source>
        <translation>全部状态</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowsercontroller.cpp" line="243"/>
        <source>文件已通过解析合法性检查；此格式尚无独立业务校验规则。</source>
        <translation>文件已通过解析合法性检查；此格式尚无独立业务校验规则。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowsercontroller.cpp" line="247"/>
        <source>校验摘要：%1 个诊断，其中 %2 个错误、%3 个警告。</source>
        <translation>校验摘要：%1 个诊断，其中 %2 个错误、%3 个警告。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowsercontroller.cpp" line="296"/>
        <source>已定位校验问题：%1。</source>
        <translation>已定位校验问题：%1。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowsercontroller.cpp" line="297"/>
        <source>已定位到相关分类：%1。</source>
        <translation>已定位到相关分类：%1。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowsercontroller.cpp" line="370"/>
        <source>文件解析失败。</source>
        <translation>文件解析失败。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowsercontroller.cpp" line="382"/>
        <source>解析完成：%1 条记录，%2 个诊断。</source>
        <translation>解析完成：%1 条记录，%2 个诊断。</translation>
    </message>
</context>
<context>
    <name>HomePage</name>
    <message>
        <location filename="../../qml/pages/HomePage.qml" line="15"/>
        <source>网络工具</source>
        <translation>网络工具</translation>
    </message>
    <message>
        <location filename="../../qml/pages/HomePage.qml" line="16"/>
        <source>网卡与路由、Ping、TCP / UDP 连通测试</source>
        <translation>网卡与路由、Ping、TCP / UDP 连通测试</translation>
    </message>
    <message>
        <location filename="../../qml/pages/HomePage.qml" line="24"/>
        <source>客户端 / 服务端通信测试与点表模拟</source>
        <translation>客户端 / 服务端通信测试与点表模拟</translation>
    </message>
    <message>
        <location filename="../../qml/pages/HomePage.qml" line="32"/>
        <source>模型与报告界面预览 · 协议通信尚未接入</source>
        <translation>模型与报告界面预览 · 协议通信尚未接入</translation>
    </message>
    <message>
        <location filename="../../qml/pages/HomePage.qml" line="40"/>
        <source>IEC 60870-5-103 · 功能尚未接入</source>
        <translation>IEC 60870-5-103 · 功能尚未接入</translation>
    </message>
    <message>
        <location filename="../../qml/pages/HomePage.qml" line="47"/>
        <source>文件解析</source>
        <translation>文件解析</translation>
    </message>
    <message>
        <location filename="../../qml/pages/HomePage.qml" line="48"/>
        <source>SCL、CIM/E、点表与录波等工程文件查看</source>
        <translation>SCL、CIM/E、点表与录波等工程文件查看</translation>
    </message>
    <message>
        <location filename="../../qml/pages/HomePage.qml" line="55"/>
        <source>报文监视</source>
        <translation>报文监视</translation>
    </message>
    <message>
        <location filename="../../qml/pages/HomePage.qml" line="56"/>
        <source>独立报文监视工作区 · 功能尚未接入</source>
        <translation>独立报文监视工作区 · 功能尚未接入</translation>
    </message>
    <message>
        <location filename="../../qml/pages/HomePage.qml" line="82"/>
        <source>工具入口</source>
        <translation>工具入口</translation>
    </message>
    <message>
        <location filename="../../qml/pages/HomePage.qml" line="125"/>
        <source>最近使用</source>
        <translation>最近使用</translation>
    </message>
    <message>
        <location filename="../../qml/pages/HomePage.qml" line="144"/>
        <source>最近使用记录尚未接入</source>
        <translation>最近使用记录尚未接入</translation>
    </message>
    <message>
        <location filename="../../qml/pages/HomePage.qml" line="151"/>
        <source>请从上方选择工具；已打开的工作区可通过左侧导航返回。</source>
        <translation>请从上方选择工具；已打开的工作区可通过左侧导航返回。</translation>
    </message>
</context>
<context>
    <name>Iec104ClientCommandDrawer</name>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="194"/>
        <source>合</source>
        <translation>合</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="123"/>
        <source>遥调操作</source>
        <translation>遥调操作</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="123"/>
        <source>遥控操作</source>
        <translation>遥控操作</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="133"/>
        <source>关闭操作面板</source>
        <translation>关闭操作面板</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="156"/>
        <source>名称</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="158"/>
        <source>当前值</source>
        <translation>当前值</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="160"/>
        <source>质量</source>
        <translation>质量</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="176"/>
        <source>命令值</source>
        <translation>命令值</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="187"/>
        <source>分</source>
        <translation>分</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="209"/>
        <source>输入短浮点设定值</source>
        <translation>输入短浮点设定值</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="235"/>
        <source>预置</source>
        <translation>预置</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="245"/>
        <source>执行</source>
        <translation>执行</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="284"/>
        <source>关联号：%1</source>
        <translation>关联号：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="298"/>
        <source>等待确认…</source>
        <translation>等待确认…</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="299"/>
        <source>发送执行</source>
        <translation>发送执行</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="300"/>
        <source>重新预置</source>
        <translation>重新预置</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="300"/>
        <source>发送预置</source>
        <translation>发送预置</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="322"/>
        <source>撤销选择</source>
        <translation>撤销选择</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="322"/>
        <source>关闭</source>
        <translation>关闭</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104ClientCommandDrawer.qml" line="335"/>
        <source>执行确认后自动收起；失败或超时将保留此窗口。</source>
        <translation>执行确认后自动收起；失败或超时将保留此窗口。</translation>
    </message>
</context>
<context>
    <name>Iec104ClientController</name>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="44"/>
        <source> 已跳过 %1 行无效数据。</source>
        <translation> 已跳过 %1 行无效数据。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="46"/>
        <source> %1 个重复地址采用文件中最后一条。</source>
        <translation> %1 个重复地址采用文件中最后一条。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="56"/>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="238"/>
        <source>IEC104 客户端通信</source>
        <translation>IEC104 客户端通信</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="84"/>
        <source>连接状态</source>
        <translation>连接状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="157"/>
        <source>总召完成，已接收实时数据 %1 点。</source>
        <translation>总召完成，已接收实时数据 %1 点。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="310"/>
        <source>已连接</source>
        <translation>已连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="312"/>
        <source>连接中</source>
        <translation>连接中</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="266"/>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="314"/>
        <source>等待自动重连</source>
        <translation>等待自动重连</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="48"/>
        <source> %1</source>
        <translation> %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="107"/>
        <source>IEC104 错误（错误码 %1）</source>
        <translation>IEC104 错误（错误码 %1）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="139"/>
        <source>失败</source>
        <translation>失败</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="150"/>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="815"/>
        <source>总召</source>
        <translation>总召</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="151"/>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="281"/>
        <source>总召完成</source>
        <translation>总召完成</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="152"/>
        <source>完成</source>
        <translation>完成</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="167"/>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="942"/>
        <source>（事件时刻）</source>
        <translation>（事件时刻）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="255"/>
        <source>连接中：建立 TCP / 等待 STARTDT</source>
        <translation>连接中：建立 TCP / 等待 STARTDT</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="258"/>
        <source>总召进行中，等待确认 / 结束</source>
        <translation>总召进行中，等待确认 / 结束</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="260"/>
        <source>总召失败，链路仍已连接</source>
        <translation>总召失败，链路仍已连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="262"/>
        <source>总召已完成</source>
        <translation>总召已完成</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="264"/>
        <source>STARTDT 已确认</source>
        <translation>STARTDT 已确认</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="268"/>
        <source>已断开</source>
        <translation>已断开</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="268"/>
        <source>尚未连接</source>
        <translation>尚未连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="270"/>
        <source>当前连接 · 连接组 %1 · 第 %2 次尝试 · 会话 %3 · %4</source>
        <translation>当前连接 · 连接组 %1 · 第 %2 次尝试 · 会话 %3 · %4</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="272"/>
        <source>当前连接 · %1</source>
        <translation>当前连接 · %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="282"/>
        <source>STARTDT 确认</source>
        <translation>STARTDT 确认</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="282"/>
        <source>尚无已确认阶段</source>
        <translation>尚无已确认阶段</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="283"/>
        <source>目标 %1 · 最近成功：%2</source>
        <translation>目标 %1 · 最近成功：%2</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="285"/>
        <source> · 最近异常：%1</source>
        <translation> · 最近异常：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="297"/>
        <source>当前缓存没有 IEC104 APDU；正在建立 TCP / 等待 STARTDT，请查看连接事件。</source>
        <translation>当前缓存没有 IEC104 APDU；正在建立 TCP / 等待 STARTDT，请查看连接事件。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="299"/>
        <source>当前缓存没有 IEC104 APDU；正在等待自动重连，可定位最近异常查看本次连接结果。</source>
        <translation>当前缓存没有 IEC104 APDU；正在等待自动重连，可定位最近异常查看本次连接结果。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="301"/>
        <source>STARTDT 已确认，当前缓存没有 IEC104 APDU；后续收发将在此显示，清空日志不影响连接。</source>
        <translation>STARTDT 已确认，当前缓存没有 IEC104 APDU；后续收发将在此显示，清空日志不影响连接。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="303"/>
        <source>当前连接已断开，缓存中没有 IEC104 APDU；可查看连接事件或重新连接。</source>
        <translation>当前连接已断开，缓存中没有 IEC104 APDU；可查看连接事件或重新连接。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="304"/>
        <source>尚未发起连接；连接后记录实际收发的 IEC104 APDU。</source>
        <translation>尚未发起连接；连接后记录实际收发的 IEC104 APDU。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="315"/>
        <source>未连接</source>
        <translation>未连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="347"/>
        <source>%1 bit/s</source>
        <translation>%1 bit/s</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="348"/>
        <source>%1 Kbit/s</source>
        <translation>%1 Kbit/s</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="436"/>
        <source>撤销确认：已接收</source>
        <translation>撤销确认：已接收</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="574"/>
        <source>设定值超出短浮点表示范围。</source>
        <translation>设定值超出短浮点表示范围。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="697"/>
        <source>连接参数自动保存失败，请检查配置写入权限。</source>
        <translation>连接参数自动保存失败，请检查配置写入权限。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="730"/>
        <source>连接中不能修改配置。</source>
        <translation>连接中不能修改配置。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="751"/>
        <source>连接配置已保存</source>
        <translation>连接配置已保存</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="764"/>
        <source>连接或重连期间不能修改高级设置。</source>
        <translation>连接或重连期间不能修改高级设置。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="783"/>
        <source>请先连接服务端，再发送总召。</source>
        <translation>请先连接服务端，再发送总召。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="789"/>
        <source>总召未发出：已有总召正在执行或发送失败。</source>
        <translation>总召未发出：已有总召正在执行或发送失败。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="793"/>
        <source>已发送总召，等待装置上送。</source>
        <translation>已发送总召，等待装置上送。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="803"/>
        <source>IEC104 Core 总召结果</source>
        <translation>IEC104 Core 总召结果</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="804"/>
        <source>（请求时刻）</source>
        <translation>（请求时刻）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="805"/>
        <source>公共地址 %1</source>
        <translation>公共地址 %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="816"/>
        <source>已提交总召请求，等待协议收发</source>
        <translation>已提交总召请求，等待协议收发</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="817"/>
        <source>已提交</source>
        <translation>已提交</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="830"/>
        <source>请先连接服务端，再测试链路。</source>
        <translation>请先连接服务端，再测试链路。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="835"/>
        <source>已发送链路测试帧，等待 TESTFR_CON。</source>
        <translation>已发送链路测试帧，等待 TESTFR_CON。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="859"/>
        <source>请输入有效的服务器 IP 地址。</source>
        <translation>请输入有效的服务器 IP 地址。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="863"/>
        <source>端口必须在 1–65535 之间。</source>
        <translation>端口必须在 1–65535 之间。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="941"/>
        <source>IEC104 客户端</source>
        <translation>IEC104 客户端</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="955"/>
        <source>公共地址 %1 · IOA %2</source>
        <translation>公共地址 %1 · IOA %2</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="958"/>
        <source>请求编号由 Core 随实际提交传递；仅关联明确匹配的报文，重复请求的应答可能无法归属</source>
        <translation>请求编号由 Core 随实际提交传递；仅关联明确匹配的报文，重复请求的应答可能无法归属</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="977"/>
        <source>连接组 %1 · %2</source>
        <translation>连接组 %1 · %2</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="979"/>
        <source>组 %1 · 尝试 %2 · 会话 %3 · %4</source>
        <translation>组 %1 · 尝试 %2 · 会话 %3 · %4</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="769"/>
        <source>本地 IP 无效；留空时由系统自动选择。</source>
        <translation>本地 IP 无效；留空时由系统自动选择。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="766"/>
        <source>公共地址必须在 0–65535 之间。</source>
        <translation>公共地址必须在 0–65535 之间。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="109"/>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="802"/>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="878"/>
        <source>错误</source>
        <translation>错误</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="992"/>
        <source>正在解析点表…</source>
        <translation>正在解析点表…</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="747"/>
        <source>配置保存失败，请检查当前用户的配置写入权限。</source>
        <translation>配置保存失败，请检查当前用户的配置写入权限。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="41"/>
        <source>已导入 %1 个遥信/遥测点、%2 个遥控/遥调点；未回读点显示为待接收。</source>
        <translation>已导入 %1 个遥信/遥测点、%2 个遥控/遥调点；未回读点显示为待接收。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="470"/>
        <source>连接已断开，原预置状态已失效。</source>
        <translation>连接已断开，原预置状态已失效。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="431"/>
        <source>正在等待预置确认</source>
        <translation>正在等待预置确认</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="130"/>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="138"/>
        <source>总召失败：%1</source>
        <translation>总召失败：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="432"/>
        <source>预置已确认，可以发送执行</source>
        <translation>预置已确认，可以发送执行</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="433"/>
        <source>正在等待执行确认</source>
        <translation>正在等待执行确认</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="434"/>
        <source>正在等待撤销确认</source>
        <translation>正在等待撤销确认</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="436"/>
        <source>激活确认：已接收</source>
        <translation>激活确认：已接收</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="437"/>
        <source>命令未完成</source>
        <translation>命令未完成</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="438"/>
        <source>等待操作</source>
        <translation>等待操作</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="482"/>
        <source>请先连接服务端，再执行遥控或遥调。</source>
        <translation>请先连接服务端，再执行遥控或遥调。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="487"/>
        <source>只能操作有效的遥控或遥调点。</source>
        <translation>只能操作有效的遥控或遥调点。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="491"/>
        <source>请先完成或撤销当前命令。</source>
        <translation>请先完成或撤销当前命令。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="467"/>
        <source>连接已断开，无法发送命令。</source>
        <translation>连接已断开，无法发送命令。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="468"/>
        <source>命令通道繁忙，未发送。</source>
        <translation>命令通道繁忙，未发送。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="540"/>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="644"/>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="653"/>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="666"/>
        <source>控制命令</source>
        <translation>控制命令</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="446"/>
        <source>发送遥控预置：IOA %1，命令值 %2</source>
        <translation>发送遥控预置：IOA %1，命令值 %2</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="447"/>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="450"/>
        <source>合</source>
        <translation>合</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="447"/>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="450"/>
        <source>分</source>
        <translation>分</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="449"/>
        <source>发送遥控执行：IOA %1，命令值 %2</source>
        <translation>发送遥控执行：IOA %1，命令值 %2</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="452"/>
        <source>发送遥调预置：IOA %1，设定值 %2</source>
        <translation>发送遥调预置：IOA %1，设定值 %2</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="455"/>
        <source>发送遥调执行：IOA %1，设定值 %2</source>
        <translation>发送遥调执行：IOA %1，设定值 %2</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="458"/>
        <source>发送命令撤销：IOA %1</source>
        <translation>发送命令撤销：IOA %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="469"/>
        <source>设备返回否定确认或命令超时。</source>
        <translation>设备返回否定确认或命令超时。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="460"/>
        <source>激活确认：已接收。请核对命令值后发送执行。</source>
        <translation>激活确认：已接收。请核对命令值后发送执行。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="464"/>
        <source>撤销确认：已接收。</source>
        <translation>撤销确认：已接收。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="462"/>
        <source>激活确认：已接收；设备状态：等待遥信或遥测回读。</source>
        <translation>激活确认：已接收；设备状态：等待遥信或遥测回读。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104clientcontroller.cpp" line="682"/>
        <source>请先选择点表，再连接服务端。</source>
        <translation>请先选择点表，再连接服务端。</translation>
    </message>
    <message>
        <source>STARTDT</source>
        <translation>STARTDT</translation>
    </message>
</context>
<context>
    <name>Iec104ConformanceDataEditor</name>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="169"/>
        <source>单点遥控命令 IOA</source>
        <translation>单点遥控命令 IOA</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="170"/>
        <source>双点遥控命令 IOA</source>
        <translation>双点遥控命令 IOA</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="171"/>
        <source>步调节命令 IOA</source>
        <translation>步调节命令 IOA</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="172"/>
        <source>位串命令 IOA</source>
        <translation>位串命令 IOA</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="173"/>
        <source>遥调命令 IOA</source>
        <translation>遥调命令 IOA</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="183"/>
        <source>请输入信息对象地址</source>
        <translation>请输入信息对象地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="185"/>
        <source>仅支持十六进制字符 0–9、A–F</source>
        <translation>仅支持十六进制字符 0–9、A–F</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="186"/>
        <source>仅支持十进制数字 0–9</source>
        <translation>仅支持十进制数字 0–9</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="188"/>
        <source>地址须在 0–16,777,215 之间</source>
        <translation>地址须在 0–16,777,215 之间</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="189"/>
        <source>连续对象地址超出 24 位范围</source>
        <translation>连续对象地址超出 24 位范围</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="257"/>
        <source>信息对象地址（IOA）</source>
        <translation>信息对象地址（IOA）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="270"/>
        <source>24 位地址</source>
        <translation>24 位地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="288"/>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="496"/>
        <source>遥信反馈 IOA</source>
        <translation>遥信反馈 IOA</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="288"/>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="496"/>
        <source>遥测反馈 IOA</source>
        <translation>遥测反馈 IOA</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="305"/>
        <source>初始反馈值</source>
        <translation>初始反馈值</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="313"/>
        <source>恢复默认</source>
        <translation>恢复默认</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="316"/>
        <source>恢复当前卡片默认值</source>
        <translation>恢复当前卡片默认值</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="335"/>
        <source>对象地址编码（SQ）</source>
        <translation>对象地址编码（SQ）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="343"/>
        <source>测试值</source>
        <translation>测试值</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="351"/>
        <source>对象数</source>
        <translation>对象数</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="365"/>
        <source>0 · 每个对象携带 IOA</source>
        <translation>0 · 每个对象携带 IOA</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="366"/>
        <source>1 · 后续地址连续递增</source>
        <translation>1 · 后续地址连续递增</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="401"/>
        <source>使用十六进制输入 IOA</source>
        <translation>使用十六进制输入 IOA</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="403"/>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="583"/>
        <source>十六进制</source>
        <translation>十六进制</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="423"/>
        <source>使用十进制输入 IOA</source>
        <translation>使用十进制输入 IOA</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="425"/>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="588"/>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="623"/>
        <source>十进制</source>
        <translation>十进制</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="452"/>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="493"/>
        <source>000000–FFFFFF</source>
        <translation>000000–FFFFFF</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="453"/>
        <source>0–16777215</source>
        <translation>0–16777215</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="454"/>
        <source>IOA 十六进制地址</source>
        <translation>IOA 十六进制地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="455"/>
        <source>IOA 十进制地址</source>
        <translation>IOA 十进制地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="533"/>
        <source>0 · 分</source>
        <translation>0 · 分</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="533"/>
        <source>1 · 合</source>
        <translation>1 · 合</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="543"/>
        <source>0 · 中间态</source>
        <translation>0 · 中间态</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="543"/>
        <source>1 · 分</source>
        <translation>1 · 分</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="543"/>
        <source>2 · 合</source>
        <translation>2 · 合</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="543"/>
        <source>3 · 不确定</source>
        <translation>3 · 不确定</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="594"/>
        <source>本次占用</source>
        <translation>本次占用</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="622"/>
        <source>反馈类型</source>
        <translation>反馈类型</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="625"/>
        <source>反馈 IOA 不能与命令 IOA 相同</source>
        <translation>反馈 IOA 不能与命令 IOA 相同</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="626"/>
        <source>反馈 IOA 必须在 1–16,777,215 之间</source>
        <translation>反馈 IOA 必须在 1–16,777,215 之间</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="637"/>
        <source>必填 · 独立配置</source>
        <translation>必填 · 独立配置</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="651"/>
        <source>执行方式</source>
        <translation>执行方式</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="656"/>
        <source>预置后执行（SBO）</source>
        <translation>预置后执行（SBO）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="656"/>
        <source>允许直接执行</source>
        <translation>允许直接执行</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="680"/>
        <source>命令携带 CP56Time2a，接收后校验并显示</source>
        <translation>命令携带 CP56Time2a，接收后校验并显示</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="681"/>
        <source>无命令时标</source>
        <translation>无命令时标</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="695"/>
        <source>单对象时 SQ=0/1 没有压缩差异，仅用于验证 SQ 标志。</source>
        <translation>单对象时 SQ=0/1 没有压缩差异，仅用于验证 SQ 标志。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="697"/>
        <source>SQ=1：仅首个对象携带 IOA，后续对象地址按 IOA + 1 连续递增。</source>
        <translation>SQ=1：仅首个对象携带 IOA，后续对象地址按 IOA + 1 连续递增。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="698"/>
        <source>SQ=0：每个对象携带完整 IOA；当前测试点仍按起始 IOA 连续生成。</source>
        <translation>SQ=0：每个对象携带完整 IOA；当前测试点仍按起始 IOA 连续生成。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="705"/>
        <source>步位置 -64…63；可设置瞬变位。</source>
        <translation>步位置 -64…63；可设置瞬变位。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="706"/>
        <source>32 位串：0…4294967295，也可输入 0x 十六进制。</source>
        <translation>32 位串：0…4294967295，也可输入 0x 十六进制。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="707"/>
        <source>累计量：-2147483648…2147483647；BCR 为序号、进位、调整和无效位。</source>
        <translation>累计量：-2147483648…2147483647；BCR 为序号、进位、调整和无效位。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="708"/>
        <source>成组单点：低 16 位为状态，高 16 位为变位检出。</source>
        <translation>成组单点：低 16 位为状态，高 16 位为变位检出。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="709"/>
        <source>归一化值范围：-1…0.999969482421875。</source>
        <translation>归一化值范围：-1…0.999969482421875。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="710"/>
        <source>标度化值范围：-32768…32767（整数）。</source>
        <translation>标度化值范围：-32768…32767（整数）。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="711"/>
        <source>命令执行成功后更新独立反馈 IOA；双点使用 0–3 状态，步调节按升/降修改位置，设点与位串保持各自线值编码。</source>
        <translation>命令执行成功后更新独立反馈 IOA；双点使用 0–3 状态，步调节按升/降修改位置，设点与位串保持各自线值编码。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="712"/>
        <source>自发上送 COT=3；总召返回已配置的类型、值、品质和时标。</source>
        <translation>自发上送 COT=3；总召返回已配置的类型、值、品质和时标。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="734"/>
        <source>瞬变位</source>
        <translation>瞬变位</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="737"/>
        <source>电能组</source>
        <translation>电能组</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="743"/>
        <source>留空使用本机时间；或 2026-09-21T12:30:00.000</source>
        <translation>留空使用本机时间；或 2026-09-21T12:30:00.000</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="748"/>
        <source>时间无效 IV</source>
        <translation>时间无效 IV</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="749"/>
        <source>夏令时 SU</source>
        <translation>夏令时 SU</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="754"/>
        <source>启动监听后由实验室主站发起命令。预置有效期 30 秒；执行必须匹配同一会话、类型、IOA、值和限定词。成功执行后以 COT=3 自发上送反馈。</source>
        <translation>启动监听后由实验室主站发起命令。预置有效期 30 秒；执行必须匹配同一会话、类型、IOA、值和限定词。成功执行后以 COT=3 自发上送反馈。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceDataEditor.qml" line="755"/>
        <source>多对象使用连续 IOA 和相同值；单帧最大 249 字节。缓存遥信事件可选择原事件时标并设置 NT=1 后上送。</source>
        <translation>多对象使用连续 IOA 和相同值；单帧最大 249 字节。缓存遥信事件可选择原事件时标并设置 NT=1 后上送。</translation>
    </message>
</context>
<context>
    <name>Iec104ConformanceFeedbackStrip</name>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="55"/>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="57"/>
        <source>合</source>
        <translation>合</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="55"/>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="57"/>
        <source>分</source>
        <translation>分</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="58"/>
        <source>中间态</source>
        <translation>中间态</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="58"/>
        <source>不确定</source>
        <translation>不确定</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="71"/>
        <source>IV · 无效</source>
        <translation>IV · 无效</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="73"/>
        <source>品质正常</source>
        <translation>品质正常</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="74"/>
        <source>品质 0x%1</source>
        <translation>品质 0x%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="94"/>
        <source>当前遥信反馈</source>
        <translation>当前遥信反馈</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="94"/>
        <source>当前遥测反馈</source>
        <translation>当前遥测反馈</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="161"/>
        <source>上送类型</source>
        <translation>上送类型</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="183"/>
        <source>已自发上送</source>
        <translation>已自发上送</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="184"/>
        <source>等待主站执行</source>
        <translation>等待主站执行</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="184"/>
        <source>尚未上送</source>
        <translation>尚未上送</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="198"/>
        <source>最近命令</source>
        <translation>最近命令</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="202"/>
        <source>暂无</source>
        <translation>暂无</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="208"/>
        <source>映射</source>
        <translation>映射</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="217"/>
        <source>预置确认</source>
        <translation>预置确认</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="217"/>
        <source>直接执行</source>
        <translation>直接执行</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="218"/>
        <source>执行成功</source>
        <translation>执行成功</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="218"/>
        <source>反馈已更新</source>
        <translation>反馈已更新</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="242"/>
        <source>查看关联报文</source>
        <translation>查看关联报文</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ConformanceFeedbackStrip.qml" line="250"/>
        <source>开始监听时自动配置受检点</source>
        <translation>开始监听时自动配置受检点</translation>
    </message>
</context>
<context>
    <name>Iec104ConformanceMatrix</name>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="80"/>
        <source>原会话已断开，但新会话未在时限内进入 STARTDT 传输状态</source>
        <translation>原会话已断开，但新会话未在时限内进入 STARTDT 传输状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="81"/>
        <source>目标会话未在时限内断开</source>
        <translation>目标会话未在时限内断开</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="93"/>
        <source>监听且主站已进入 STARTDT 传输状态；已设置测试 IOA 与值</source>
        <translation>监听且主站已进入 STARTDT 传输状态；已设置测试 IOA 与值</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="95"/>
        <source>已配置命令 IOA、反馈 IOA 和执行模式；主站已进入 STARTDT 传输状态</source>
        <translation>已配置命令 IOA、反馈 IOA 和执行模式；主站已进入 STARTDT 传输状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="96"/>
        <source>监听且主站已进入 STARTDT 传输状态</source>
        <translation>监听且主站已进入 STARTDT 传输状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="98"/>
        <source>在页面上发起该类型的自发上送</source>
        <translation>在页面上发起该类型的自发上送</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="100"/>
        <source>实验室主站下发该类型的控制命令</source>
        <translation>实验室主站下发该类型的控制命令</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="102"/>
        <source>实验室主站发起 QOI=20 总召</source>
        <translation>实验室主站发起 QOI=20 总召</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="103"/>
        <source>实验室主站按互操作表执行对应流程</source>
        <translation>实验室主站按互操作表执行对应流程</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="105"/>
        <source>匹配 TI/IOA 的本地自发上送请求由 Core 接受</source>
        <translation>匹配 TI/IOA 的本地自发上送请求由 Core 接受</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="107"/>
        <source>匹配 TI/IOA 的命令确认、执行及反馈由 Core 报告成功</source>
        <translation>匹配 TI/IOA 的命令确认、执行及反馈由 Core 报告成功</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="109"/>
        <source>匹配 CA、QOI=20 的总召应答由 Core 全部提交</source>
        <translation>匹配 CA、QOI=20 的总召应答由 Core 全部提交</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="110"/>
        <source>保留 APDU 供实验室按互操作表核验</source>
        <translation>保留 APDU 供实验室按互操作表核验</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="119"/>
        <source>恰有一个 TCP 会话，尚未进入 STARTDT 传输状态</source>
        <translation>恰有一个 TCP 会话，尚未进入 STARTDT 传输状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="120"/>
        <source>测试工具按会话强制断开 TCP 连接</source>
        <translation>测试工具按会话强制断开 TCP 连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="121"/>
        <source>目标会话在时限内关闭，服务端继续监听</source>
        <translation>目标会话在时限内关闭，服务端继续监听</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="130"/>
        <source>恰有一个 STARTDT 活动会话</source>
        <translation>恰有一个 STARTDT 活动会话</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="131"/>
        <source>测试工具强制断开目标会话；实验室主站重新连接并发送 STARTDT</source>
        <translation>测试工具强制断开目标会话；实验室主站重新连接并发送 STARTDT</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="132"/>
        <source>原会话关闭且服务继续监听；限时内不同会话进入 STARTDT 传输状态</source>
        <translation>原会话关闭且服务继续监听；限时内不同会话进入 STARTDT 传输状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="228"/>
        <source>等待与本用例匹配的 Core 事件</source>
        <translation>等待与本用例匹配的 Core 事件</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="229"/>
        <source>此流程需要实验室结合原始 APDU 判定</source>
        <translation>此流程需要实验室结合原始 APDU 判定</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="239"/>
        <source>未观察到足够证据，不能判为通过</source>
        <translation>未观察到足够证据，不能判为通过</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="271"/>
        <source>原会话已断开，新会话进入 STARTDT 传输状态</source>
        <translation>原会话已断开，新会话进入 STARTDT 传输状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="280"/>
        <source>传输状态结束，尚无充分判定证据</source>
        <translation>传输状态结束，尚无充分判定证据</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="307"/>
        <source>目标会话断开时服务端未继续监听</source>
        <translation>目标会话断开时服务端未继续监听</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="309"/>
        <source>未进入 STARTDT 的会话已断开，服务端仍在监听</source>
        <translation>未进入 STARTDT 的会话已断开，服务端仍在监听</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="323"/>
        <source>Core 已接受本地自发上送；对端接收仍需实验室核验</source>
        <translation>Core 已接受本地自发上送；对端接收仍需实验室核验</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="359"/>
        <source>Core 拒绝预期的正向命令</source>
        <translation>Core 拒绝预期的正向命令</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="364"/>
        <source>执行前未观察到本用例的预置确认</source>
        <translation>执行前未观察到本用例的预置确认</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="379"/>
        <source>反馈 IOA 与用例配置不符</source>
        <translation>反馈 IOA 与用例配置不符</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="381"/>
        <source>反馈类型与用例命令类型不符</source>
        <translation>反馈类型与用例命令类型不符</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="383"/>
        <source>执行成功但未提供反馈值</source>
        <translation>执行成功但未提供反馈值</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="385"/>
        <source>命令确认与反馈由 Core 报告成功；对端接收仍需实验室核验</source>
        <translation>命令确认与反馈由 Core 报告成功；对端接收仍需实验室核验</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="409"/>
        <source>总召应答已全部提交 Core 发送队列；对端接收仍需核验</source>
        <translation>总召应答已全部提交 Core 发送队列；对端接收仍需核验</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="411"/>
        <source>总召未完成</source>
        <translation>总召未完成</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="423"/>
        <source>请选择本地目录并先开始一个用例</source>
        <translation>请选择本地目录并先开始一个用例</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="428"/>
        <source>证据目录不存在</source>
        <translation>证据目录不存在</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="435"/>
        <source>无法建立证据目录</source>
        <translation>无法建立证据目录</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="445"/>
        <source>证据写入失败：%1</source>
        <translation>证据写入失败：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="456"/>
        <source>本地协议行为判定；不构成 IEC 符合性认证或对端接收证明</source>
        <translation>本地协议行为判定；不构成 IEC 符合性认证或对端接收证明</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="473"/>
        <source>证据清单写入失败：%1</source>
        <translation>证据清单写入失败：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104conformancematrix.cpp" line="476"/>
        <source>证据包已保存：%1</source>
        <translation>证据包已保存：%1</translation>
    </message>
</context>
<context>
    <name>Iec104DataModel</name>
    <message>
        <location filename="../../modules/iec104/client/iec104datamodel.cpp" line="68"/>
        <source>未命名点</source>
        <translation>未命名点</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104datamodel.cpp" line="82"/>
        <source>待接收</source>
        <translation>待接收</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104datamodel.cpp" line="265"/>
        <source>CP24 · %1:%2.%3（无日期/小时）</source>
        <translation>CP24 · %1:%2.%3（无日期/小时）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104datamodel.cpp" line="75"/>
        <source>合</source>
        <translation>合</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/iec104datamodel.cpp" line="75"/>
        <source>分</source>
        <translation>分</translation>
    </message>
    <message>
        <source>TypeID %1</source>
        <translation>类型标识 %1</translation>
    </message>
    <message>
        <source>%1（TypeID %2）</source>
        <translation>%1（类型标识 %2）</translation>
    </message>
    <message>
        <source>BCR %1 · %2</source>
        <translation>BCR %1 · %2</translation>
    </message>
</context>
<context>
    <name>Iec104EngineeringGuideDialog</name>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="16"/>
        <source>IEC104 文档中心</source>
        <translation>IEC104 文档中心</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="148"/>
        <source>点表与地址</source>
        <translation>点表与地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="149"/>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="297"/>
        <source>序号、点号与 IOA</source>
        <translation>序号、点号与 IOA</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="151"/>
        <source>地址稳定性</source>
        <translation>地址稳定性</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="152"/>
        <source>操作与排查</source>
        <translation>操作与排查</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="153"/>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="363"/>
        <source>连接与公共地址</source>
        <translation>连接与公共地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="154"/>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="377"/>
        <source>控制与反馈</source>
        <translation>控制与反馈</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="184"/>
        <source>文档目录</source>
        <translation>文档目录</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="298"/>
        <source>界面显示、点表来源和协议通信分别使用不同字段；三者不能互相替代。</source>
        <translation>界面显示、点表来源和协议通信分别使用不同字段；三者不能互相替代。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="300"/>
        <source>三个字段必须分开</source>
        <translation>三个字段必须分开</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="303"/>
        <source>序号：仅表示当前表格中的行次序，从 1 连续显示；排序、筛选或增删点后可以变化，不参与任何通信计算。</source>
        <translation>序号：仅表示当前表格中的行次序，从 1 连续显示；排序、筛选或增删点后可以变化，不参与任何通信计算。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="307"/>
        <source>点号：来自原始 Excel/RCD 点表，原样保留，允许从 0 或 1 开始，也允许跳号。CSV 只有绝对 IOA 或通信中动态发现的点没有原始点号，界面显示“—”。</source>
        <translation>点号：来自原始 Excel/RCD 点表，原样保留，允许从 0 或 1 开始，也允许跳号。CSV 只有绝对 IOA 或通信中动态发现的点没有原始点号，界面显示“—”。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="311"/>
        <source>IOA：IEC104 实际通信地址。它由原始点号换算或直接取自 CSV，绝不使用界面序号计算。</source>
        <translation>IOA：IEC104 实际通信地址。它由原始点号换算或直接取自 CSV，绝不使用界面序号计算。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="314"/>
        <source>0 基点号：IOA = BaseIOA + 点号</source>
        <translation>0 基点号：IOA = BaseIOA + 点号</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="315"/>
        <source>1 基点号：IOA = BaseIOA + 点号 - 1</source>
        <translation>1 基点号：IOA = BaseIOA + 点号 - 1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="323"/>
        <source>点表导入与地址分段</source>
        <translation>点表导入与地址分段</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="324"/>
        <source>规则由程序自动执行，同一份文件在客户端和模拟服务端会得到相同结果。</source>
        <translation>规则由程序自动执行，同一份文件在客户端和模拟服务端会得到相同结果。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="326"/>
        <source>点号基准</source>
        <translation>点号基准</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="329"/>
        <source>遥信、遥测、遥控、遥调四个分组分别判断点号基准：分组内出现点号 0 就按 0 基，否则按 1 基。</source>
        <translation>遥信、遥测、遥控、遥调四个分组分别判断点号基准：分组内出现点号 0 就按 0 基，否则按 1 基。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="331"/>
        <source>BaseIOA 来源</source>
        <translation>BaseIOA 来源</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="333"/>
        <source>Excel 声明“104 通道起始位置”时优先作为 BaseIOA；未声明时使用固定分段。RCD 没有独立起始地址时也使用固定分段。</source>
        <translation>Excel 声明“104 通道起始位置”时优先作为 BaseIOA；未声明时使用固定分段。RCD 没有独立起始地址时也使用固定分段。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="336"/>
        <source>遥信 0x0001 · 遥测 0x4001</source>
        <translation>遥信 0x0001 · 遥测 0x4001</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="337"/>
        <source>遥控 0x6001 · 遥调 0x6201</source>
        <translation>遥控 0x6001 · 遥调 0x6201</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="339"/>
        <source>绝对地址</source>
        <translation>绝对地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="341"/>
        <source>CSV 的 IOA 列是绝对地址，直接使用，不再做点号换算；没有原始点号时界面显示“—”。</source>
        <translation>CSV 的 IOA 列是绝对地址，直接使用，不再做点号换算；没有原始点号时界面显示“—”。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="346"/>
        <source>地址稳定性与有效范围</source>
        <translation>地址稳定性与有效范围</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="347"/>
        <source>现场后续加点时，已有通信地址必须保持稳定。</source>
        <translation>现场后续加点时，已有通信地址必须保持稳定。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="349"/>
        <source>跳号保留</source>
        <translation>跳号保留</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="351"/>
        <source>点号跳号产生的 IOA 地址空洞必须保留，不能按现有行数压缩。后续插入新点时，已有点的 IOA 不应改变，变化的只能是界面序号。</source>
        <translation>点号跳号产生的 IOA 地址空洞必须保留，不能按现有行数压缩。后续插入新点时，已有点的 IOA 不应改变，变化的只能是界面序号。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="353"/>
        <source>有效范围</source>
        <translation>有效范围</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="355"/>
        <source>IOA 有效范围为 1–16777215；越界数据不能靠重排或压缩修复。</source>
        <translation>IOA 有效范围为 1–16777215；越界数据不能靠重排或压缩修复。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="358"/>
        <source>禁止使用界面序号计算 IOA，也禁止为了连续显示而重排真实点号。</source>
        <translation>禁止使用界面序号计算 IOA，也禁止为了连续显示而重排真实点号。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="364"/>
        <source>TCP 建立成功不代表 IEC104 应用层参数已经匹配。</source>
        <translation>TCP 建立成功不代表 IEC104 应用层参数已经匹配。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="366"/>
        <source>参数规则</source>
        <translation>参数规则</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="368"/>
        <source>默认端口为 2404。公共地址（CA）必须与对端一致；本地或监听 IP 仅在需要指定网卡时调整。</source>
        <translation>默认端口为 2404。公共地址（CA）必须与对端一致；本地或监听 IP 仅在需要指定网卡时调整。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="370"/>
        <source>排查顺序</source>
        <translation>排查顺序</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="372"/>
        <source>出现已连接但无数据、总召被拒绝或命令被拒绝时，优先核对 CA、点表 IOA 与点类型，再检查对端是否已进入数据传输状态。</source>
        <translation>出现已连接但无数据、总召被拒绝或命令被拒绝时，优先核对 CA、点表 IOA 与点类型，再检查对端是否已进入数据传输状态。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="378"/>
        <source>遥控、遥调命令与现场反馈是两个阶段，协议确认不等于设备动作完成。</source>
        <translation>遥控、遥调命令与现场反馈是两个阶段，协议确认不等于设备动作完成。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="380"/>
        <source>同地址反馈</source>
        <translation>同地址反馈</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="382"/>
        <source>模拟服务端中，遥控与同 IOA 的遥信反馈点、遥调与同 IOA 的遥测反馈点共用地址；给控制行赋值时实际更新对应反馈点。</source>
        <translation>模拟服务端中，遥控与同 IOA 的遥信反馈点、遥调与同 IOA 的遥测反馈点共用地址；给控制行赋值时实际更新对应反馈点。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="384"/>
        <source>执行结果</source>
        <translation>执行结果</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="386"/>
        <source>客户端按预置、执行、撤销流程发送命令。激活确认只表示对端已受理协议阶段，最终状态应以遥信或遥测回读为准。</source>
        <translation>客户端按预置、执行、撤销流程发送命令。激活确认只表示对端已受理协议阶段，最终状态应以遥信或遥测回读为准。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="150"/>
        <source>导入与分段</source>
        <translation>导入与分段</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104EngineeringGuideDialog.qml" line="318"/>
        <source>记忆要点：序号只管显示，点号保留原值，IOA 才用于通信。</source>
        <translation>记忆要点：序号只管显示，点号保留原值，IOA 才用于通信。</translation>
    </message>
</context>
<context>
    <name>Iec104LogAnalysisPage</name>
    <message>
        <location filename="../../modules/iec104/Iec104LogAnalysisPage.qml" line="24"/>
        <source>Communication log analysis</source>
        <translation>通信日志分析</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104LogAnalysisPage.qml" line="31"/>
        <source>Inspect current IEC104 client and server sessions in one workspace</source>
        <translation>集中查看当前 IEC104 客户端和服务端会话</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104LogAnalysisPage.qml" line="37"/>
        <location filename="../../modules/iec104/Iec104LogAnalysisPage.qml" line="47"/>
        <source>Log source</source>
        <translation>日志来源</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104LogAnalysisPage.qml" line="46"/>
        <source>Client session</source>
        <translation>客户端会话</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104LogAnalysisPage.qml" line="46"/>
        <source>Server session</source>
        <translation>服务端会话</translation>
    </message>
</context>
<context>
    <name>Iec104Page</name>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="346"/>
        <source>连接参数</source>
        <translation>连接参数</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="382"/>
        <source>服务器 IP</source>
        <translation>服务器 IP</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="390"/>
        <source>端口</source>
        <translation>端口</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="213"/>
        <source>公共地址 (CA)</source>
        <translation>公共地址 (CA)</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="228"/>
        <source>本地 IP</source>
        <translation>本地 IP</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="405"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="502"/>
        <source>断开连接</source>
        <translation>断开连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="406"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="503"/>
        <source>取消连接</source>
        <translation>取消连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="407"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="459"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="504"/>
        <source>连接</source>
        <translation>连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="407"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="504"/>
        <source>取消重连</source>
        <translation>取消重连</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="423"/>
        <source>常用操作</source>
        <translation>常用操作</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="432"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="510"/>
        <source>发送总召</source>
        <translation>发送总召</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="440"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="517"/>
        <source>测试链路</source>
        <translation>测试链路</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="560"/>
        <source>%1 · %2</source>
        <translation>%1 · %2</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="577"/>
        <source>遥信</source>
        <translation>遥信</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="577"/>
        <source>遥测</source>
        <translation>遥测</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="112"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="134"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="594"/>
        <source>类型</source>
        <translation>类型</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="113"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="135"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="594"/>
        <source>名称</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="168"/>
        <source>断开连接？</source>
        <translation>断开连接？</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="172"/>
        <source>将断开与 %1:%2 的连接，当前实时数据保留在表格中；重新连接后会再次总召。</source>
        <translation>将断开与 %1:%2 的连接，当前实时数据保留在表格中；重新连接后会再次总召。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="184"/>
        <source>清空实时数据？</source>
        <translation>清空实时数据？</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="205"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="364"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="367"/>
        <source>高级设置</source>
        <translation>高级设置</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="219"/>
        <source>须与装置侧 ASDU 公共地址一致；连接失败或无数据时优先核对。</source>
        <translation>须与装置侧 ASDU 公共地址一致；连接失败或无数据时优先核对。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="233"/>
        <source>多网卡需要指定出口网口时填写；留空由系统自动选择。仅当前会话生效，不写入配置。</source>
        <translation>多网卡需要指定出口网口时填写；留空由系统自动选择。仅当前会话生效，不写入配置。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="257"/>
        <source>确定</source>
        <translation>确定</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="250"/>
        <source>取消</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="188"/>
        <source>将清空表格中的 %1 个实时数据点；已导入的点表定义不受影响。</source>
        <translation>将清空表格中的 %1 个实时数据点；已导入的点表定义不受影响。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="594"/>
        <source>值</source>
        <translation>值</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="594"/>
        <source>质量</source>
        <translation>质量</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="594"/>
        <source>时间</source>
        <translation>时间</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="769"/>
        <source>没有符合筛选条件的数据</source>
        <translation>没有符合筛选条件的数据</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="784"/>
        <source>自动滚动</source>
        <translation>自动滚动</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="792"/>
        <source>接收：%1    发送：%2    速率：%3</source>
        <translation>接收：%1    发送：%2    速率：%3</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="600"/>
        <source>过滤</source>
        <translation>过滤</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="601"/>
        <source>按%1过滤</source>
        <translation>按%1过滤</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="552"/>
        <source>双击遥控/遥调点进行操作</source>
        <translation>双击遥控/遥调点进行操作</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="578"/>
        <source>遥控</source>
        <translation>遥控</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="578"/>
        <source>遥调</source>
        <translation>遥调</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="810"/>
        <source>命令已被设备接收 · 查看通信日志</source>
        <translation>命令已被设备接收 · 查看通信日志</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="68"/>
        <source>点详情</source>
        <translation>点详情</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="100"/>
        <source>无（数据正常）</source>
        <translation>无（数据正常）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="102"/>
        <source>未知标志位</source>
        <translation>未知标志位</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="108"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="127"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="594"/>
        <source>序号</source>
        <translation>序号</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="109"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="128"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="594"/>
        <source>点号</source>
        <translation>点号</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="110"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="130"/>
        <source>信息对象地址</source>
        <translation>信息对象地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="111"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="132"/>
        <source>（十进制 %1）</source>
        <translation>（十进制 %1）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="114"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="136"/>
        <source>当前值</source>
        <translation>当前值</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="115"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="137"/>
        <source>质量描述</source>
        <translation>质量描述</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="116"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="138"/>
        <source>质量码</source>
        <translation>质量码</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="118"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="139"/>
        <source>质量位明细</source>
        <translation>质量位明细</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="119"/>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="140"/>
        <source>最后更新</source>
        <translation>最后更新</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="152"/>
        <source>复制全部内容</source>
        <translation>复制全部内容</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="297"/>
        <source>总召完成，已接收实时数据 %1 点</source>
        <translation>总召完成，已接收实时数据 %1 点</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="373"/>
        <source>收起连接侧栏</source>
        <translation>收起连接侧栏</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="468"/>
        <source>展开连接侧栏</source>
        <translation>展开连接侧栏</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="541"/>
        <source>数据点（已接收 %1 / 共 %2 点）</source>
        <translation>数据点（已接收 %1 / 共 %2 点）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="543"/>
        <source>数据点（显示 %1 / 共 %2 点，已接收 %3 点）</source>
        <translation>数据点（显示 %1 / 共 %2 点，已接收 %3 点）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="594"/>
        <source>IOA（HEX）</source>
        <translation>IOA（HEX）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="646"/>
        <source>对此点遥调…</source>
        <translation>对此点遥调…</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="646"/>
        <source>对此点遥控…</source>
        <translation>对此点遥控…</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="664"/>
        <source>查看点详情</source>
        <translation>查看点详情</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="676"/>
        <source>清空实时数据</source>
        <translation>清空实时数据</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104Page.qml" line="768"/>
        <source>点击&quot;连接&quot;后自动总召接收数据</source>
        <translation>点击&quot;连接&quot;后自动总召接收数据</translation>
    </message>
</context>
<context>
    <name>Iec104PointImportDialog</name>
    <message>
        <location filename="../../modules/iec104/pointtable/Iec104PointImportDialog.qml" line="20"/>
        <source>导入 IEC104 点表</source>
        <translation>导入 IEC104 点表</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/Iec104PointImportDialog.qml" line="27"/>
        <source>选择点表</source>
        <translation>选择点表</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/Iec104PointImportDialog.qml" line="28"/>
        <source>点表 (*.xlsx *.xls *.csv *.rcd)</source>
        <translation>点表 (*.xlsx *.xls *.csv *.rcd)</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/Iec104PointImportDialog.qml" line="37"/>
        <source>使用所选文件替换当前点表。遥控/遥调按同 IOA 反馈点导入并自动启用；数据初值为 0、质量为有效。须停止监听后导入。</source>
        <translation>使用所选文件替换当前点表。遥控/遥调按同 IOA 反馈点导入并自动启用；数据初值为 0、质量为有效。须停止监听后导入。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/Iec104PointImportDialog.qml" line="56"/>
        <source>尚未选择文件</source>
        <translation>尚未选择文件</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/Iec104PointImportDialog.qml" line="61"/>
        <source>选择文件…</source>
        <translation>选择文件…</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/Iec104PointImportDialog.qml" line="73"/>
        <source>CSV 编码</source>
        <translation>CSV 编码</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/Iec104PointImportDialog.qml" line="84"/>
        <source>Excel/RCD：每个四遥分组包含点号 0 时按 0 基，否则按 1 基；Excel 表头起始地址优先，未声明时使用四遥固定分段，跳号保留地址空洞。遇到重复映射时保留最后处理的条目。CSV：地址列 IOA 是绝对地址，另需 name、type（YX/YC/YK/YT），unit 可选。同类型重复 IOA 等地址冲突或无效数据会导致整表拒绝，不会按最后一行覆盖。文件上限 32 MiB。</source>
        <translation>Excel/RCD：每个四遥分组包含点号 0 时按 0 基，否则按 1 基；Excel 表头起始地址优先，未声明时使用四遥固定分段，跳号保留地址空洞。遇到重复映射时保留最后处理的条目。CSV：地址列 IOA 是绝对地址，另需 name、type（YX/YC/YK/YT），unit 可选。同类型重复 IOA 等地址冲突或无效数据会导致整表拒绝，不会按最后一行覆盖。文件上限 32 MiB。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/Iec104PointImportDialog.qml" line="98"/>
        <source>关闭</source>
        <translation>关闭</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/Iec104PointImportDialog.qml" line="101"/>
        <source>正在导入…</source>
        <translation>正在导入…</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/Iec104PointImportDialog.qml" line="101"/>
        <source>开始导入</source>
        <translation>开始导入</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/Iec104PointImportDialog.qml" line="45"/>
        <source>导入成功后将自动启动监听。</source>
        <translation>导入成功后将自动启动监听。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/Iec104PointImportDialog.qml" line="38"/>
        <source>替换点表描述并导入遥控/遥调定义，保留已收到的反馈值；未回读点显示“待接收”。同一类型按 IOA 匹配名称和单位。</source>
        <translation>替换点表描述并导入遥控/遥调定义，保留已收到的反馈值；未回读点显示“待接收”。同一类型按 IOA 匹配名称和单位。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/Iec104PointImportDialog.qml" line="46"/>
        <source>导入成功后将自动连接。</source>
        <translation>导入成功后将自动连接。</translation>
    </message>
</context>
<context>
    <name>Iec104PointImporter</name>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="50"/>
        <source>点表解析异常，原表未修改。</source>
        <translation>点表解析异常，原表未修改。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="91"/>
        <source>导入参数无效。</source>
        <translation>导入参数无效。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="96"/>
        <source>文件不存在或超过 32 MiB：%1</source>
        <translation>文件不存在或超过 32 MiB：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="109"/>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="214"/>
        <source>%1：%2</source>
        <translation>%1：%2</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="129"/>
        <source>IOA %1</source>
        <translation>IOA %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="132"/>
        <source>RCD 点号 %1</source>
        <translation>RCD 点号 %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="196"/>
        <source>RCD 基址判定：</source>
        <translation>RCD 基址判定：</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="205"/>
        <source>未从 RCD 中找到可导入的遥信或遥测点。</source>
        <translation>未从 RCD 中找到可导入的遥信或遥测点。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="216"/>
        <source>（位置 / CSV 记录行 %1）</source>
        <translation>（位置 / CSV 记录行 %1）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="348"/>
        <source>Excel 基址判定：</source>
        <translation>Excel 基址判定：</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="350"/>
        <source>CSV 使用绝对 IOA，无基址转换，共 %1 点</source>
        <translation>CSV 使用绝对 IOA，无基址转换，共 %1 点</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="360"/>
        <source>未找到可导入的遥信、遥测、遥控或遥调点。</source>
        <translation>未找到可导入的遥信、遥测、遥控或遥调点。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="201"/>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="356"/>
        <source>导入点数超过上限 %1，原表未修改。</source>
        <translation>导入点数超过上限 %1，原表未修改。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="68"/>
        <source>请选择本地 XLS、XLSX、CSV 或 RCD 点表。</source>
        <translation>请选择本地 XLS、XLSX、CSV 或 RCD 点表。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="235"/>
        <source>CSV 地址列必须命名为 IOA，不能把“%1”作为绝对地址导入。</source>
        <translation>CSV 地址列必须命名为 IOA，不能把“%1”作为绝对地址导入。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="256"/>
        <source>%1，第 %2 行，点号 %3</source>
        <translation>%1，第 %2 行，点号 %3</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="277"/>
        <source>%1：IOA 必须为 1–16777215，名称为 1–80 字，单位不超过 16 字。</source>
        <translation>%1：IOA 必须为 1–16777215，名称为 1–80 字，单位不超过 16 字。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="287"/>
        <source>%1：IOA %2 重复，与 %3 冲突。整批未导入。</source>
        <translation>%1：IOA %2 重复，与 %3 冲突。整批未导入。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="361"/>
        <source>未找到可导入的遥信或遥测点；遥控点当前不接入。</source>
        <translation>未找到可导入的遥信或遥测点；遥控点当前不接入。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/pointtable/iec104pointimporter.cpp" line="204"/>
        <source>未从 RCD 中找到可导入的遥信、遥测、遥控或遥调点。</source>
        <translation>未从 RCD 中找到可导入的遥信、遥测、遥控或遥调点。</translation>
    </message>
</context>
<context>
    <name>Iec104ServerAssignDialog</name>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="35"/>
        <source>点位赋值</source>
        <translation>点位赋值</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="63"/>
        <source>请输入有效的点值。</source>
        <translation>请输入有效的点值。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="87"/>
        <source>未命名点</source>
        <translation>未命名点</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="101"/>
        <source>IOA %1（十进制 %2） · 当前值 %3 · 质量 %4</source>
        <translation>IOA %1（十进制 %2） · 当前值 %3 · 质量 %4</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="111"/>
        <source>遥控/遥调与同 IOA 的反馈点共用地址：赋值写入该反馈点，不影响控制允许项。</source>
        <translation>遥控/遥调与同 IOA 的反馈点共用地址：赋值写入该反馈点，不影响控制允许项。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="120"/>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="134"/>
        <source>点值</source>
        <translation>点值</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="126"/>
        <source>分</source>
        <translation>分</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="126"/>
        <source>合</source>
        <translation>合</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="145"/>
        <source>质量</source>
        <translation>质量</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="151"/>
        <source>有效</source>
        <translation>有效</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="151"/>
        <source>无效</source>
        <translation>无效</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="151"/>
        <source>非当前值</source>
        <translation>非当前值</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="152"/>
        <source>被替代</source>
        <translation>被替代</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="152"/>
        <source>被封锁</source>
        <translation>被封锁</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="152"/>
        <source>溢出</source>
        <translation>溢出</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="159"/>
        <source>立即变位上送（COT=3）</source>
        <translation>立即变位上送（COT=3）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="164"/>
        <source>不勾选时只更新总召数据源，主站下次总召才看到该值。</source>
        <translation>不勾选时只更新总召数据源，主站下次总召才看到该值。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="172"/>
        <source>测试位（T=1）</source>
        <translation>测试位（T=1）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="178"/>
        <source>本次立即变位在 COT 中置测试位 T=1；主站可能按测试数据处理而不写入实时库。</source>
        <translation>本次立即变位在 COT 中置测试位 T=1；主站可能按测试数据处理而不写入实时库。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="190"/>
        <source>取消</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerAssignDialog.qml" line="197"/>
        <source>确定</source>
        <translation>确定</translation>
    </message>
</context>
<context>
    <name>Iec104ServerCommandDrawer</name>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerCommandDrawer.qml" line="74"/>
        <source>收到%1命令</source>
        <translation>收到%1命令</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerCommandDrawer.qml" line="82"/>
        <source>关闭命令面板</source>
        <translation>关闭命令面板</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerCommandDrawer.qml" line="102"/>
        <source>名称</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerCommandDrawer.qml" line="104"/>
        <source>来源</source>
        <translation>来源</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerCommandDrawer.qml" line="108"/>
        <source>会话 %1 · %2</source>
        <translation>会话 %1 · %2</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerCommandDrawer.qml" line="110"/>
        <source>会话 %1</source>
        <translation>会话 %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerCommandDrawer.qml" line="115"/>
        <source>命令</source>
        <translation>命令</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerCommandDrawer.qml" line="117"/>
        <source>响应方式</source>
        <translation>响应方式</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerCommandDrawer.qml" line="118"/>
        <source>按当前受检点映射自动校验并确认</source>
        <translation>按当前受检点映射自动校验并确认</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerCommandDrawer.qml" line="151"/>
        <source>关联号：%1</source>
        <translation>关联号：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerCommandDrawer.qml" line="159"/>
        <source>执行并更新反馈值或撤销确认后自动收起；被拒绝的命令将保留，便于核对日志。</source>
        <translation>执行并更新反馈值或撤销确认后自动收起；被拒绝的命令将保留，便于核对日志。</translation>
    </message>
</context>
<context>
    <name>Iec104ServerConformancePage</name>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="34"/>
        <source>单点信息</source>
        <translation>单点信息</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="35"/>
        <source>双点信息</source>
        <translation>双点信息</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="36"/>
        <source>步位置信息</source>
        <translation>步位置信息</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="37"/>
        <source>32 位串</source>
        <translation>32 位串</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="38"/>
        <source>归一化值</source>
        <translation>归一化值</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="39"/>
        <source>标度化值</source>
        <translation>标度化值</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="40"/>
        <source>短浮点数</source>
        <translation>短浮点数</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="41"/>
        <source>累计量</source>
        <translation>累计量</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="42"/>
        <source>带变位检出的成组单点</source>
        <translation>带变位检出的成组单点</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="43"/>
        <source>不带品质的归一化值</source>
        <translation>不带品质的归一化值</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="44"/>
        <source>带 CP56Time2a 单点</source>
        <translation>带 CP56Time2a 单点</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="45"/>
        <source>带 CP56Time2a 双点</source>
        <translation>带 CP56Time2a 双点</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="48"/>
        <source>单点遥控</source>
        <translation>单点遥控</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="49"/>
        <source>双点遥控</source>
        <translation>双点遥控</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="50"/>
        <source>步调节命令</source>
        <translation>步调节命令</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="51"/>
        <source>归一化值遥调</source>
        <translation>归一化值遥调</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="52"/>
        <source>标度化值遥调</source>
        <translation>标度化值遥调</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="53"/>
        <source>短浮点遥调</source>
        <translation>短浮点遥调</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="54"/>
        <source>32 位串命令</source>
        <translation>32 位串命令</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="55"/>
        <source>带时标单点遥控</source>
        <translation>带时标单点遥控</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="56"/>
        <source>带时标双点遥控</source>
        <translation>带时标双点遥控</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="57"/>
        <source>带时标步调节</source>
        <translation>带时标步调节</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="58"/>
        <source>带时标归一化遥调</source>
        <translation>带时标归一化遥调</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="59"/>
        <source>带时标标度化遥调</source>
        <translation>带时标标度化遥调</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="60"/>
        <source>带时标短浮点遥调</source>
        <translation>带时标短浮点遥调</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="61"/>
        <source>带时标 32 位串命令</source>
        <translation>带时标 32 位串命令</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="62"/>
        <source>初始化结束</source>
        <translation>初始化结束</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="63"/>
        <source>总召唤</source>
        <translation>总召唤</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="64"/>
        <source>电能脉冲召唤</source>
        <translation>电能脉冲召唤</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="65"/>
        <source>读命令</source>
        <translation>读命令</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="66"/>
        <source>时钟同步</source>
        <translation>时钟同步</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="67"/>
        <source>复位进程</source>
        <translation>复位进程</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="68"/>
        <source>带时标测试命令</source>
        <translation>带时标测试命令</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="69"/>
        <source>归一化参数</source>
        <translation>归一化参数</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="70"/>
        <source>标度化参数</source>
        <translation>标度化参数</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="71"/>
        <source>短浮点参数</source>
        <translation>短浮点参数</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="72"/>
        <source>参数激活</source>
        <translation>参数激活</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="73"/>
        <source>文件准备就绪</source>
        <translation>文件准备就绪</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="74"/>
        <source>节准备就绪</source>
        <translation>节准备就绪</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="75"/>
        <source>目录/文件/节召唤</source>
        <translation>目录/文件/节召唤</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="76"/>
        <source>最后的节/段</source>
        <translation>最后的节/段</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="77"/>
        <source>文件/节确认</source>
        <translation>文件/节确认</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="78"/>
        <source>文件段</source>
        <translation>文件段</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="79"/>
        <source>文件目录</source>
        <translation>文件目录</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="80"/>
        <source>请求日志文件</source>
        <translation>请求日志文件</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="83"/>
        <source>遥信</source>
        <translation>遥信</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="83"/>
        <source>单点、双点与时标状态</source>
        <translation>单点、双点与时标状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="84"/>
        <source>遥测</source>
        <translation>遥测</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="84"/>
        <source>归一化、标度化与短浮点量</source>
        <translation>归一化、标度化与短浮点量</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="85"/>
        <source>状态量/位串</source>
        <translation>状态量/位串</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="85"/>
        <source>步位置与 32 位串</source>
        <translation>步位置与 32 位串</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="86"/>
        <source>累计量/遥脉</source>
        <translation>累计量/遥脉</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="86"/>
        <source>累计量和电能脉冲数据</source>
        <translation>累计量和电能脉冲数据</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="87"/>
        <source>遥控 / 遥调</source>
        <translation>遥控 / 遥调</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="87"/>
        <source>完整命令族、直控/SBO、时标与反馈</source>
        <translation>完整命令族、直控/SBO、时标与反馈</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="88"/>
        <source>系统命令</source>
        <translation>系统命令</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="88"/>
        <source>初始化、召唤、校时与测试</source>
        <translation>初始化、召唤、校时与测试</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="89"/>
        <source>参数命令</source>
        <translation>参数命令</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="89"/>
        <source>参数读写与激活</source>
        <translation>参数读写与激活</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="90"/>
        <source>文件传输</source>
        <translation>文件传输</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="90"/>
        <source>目录、文件与节段传输</source>
        <translation>目录、文件与节段传输</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="145"/>
        <source>上送</source>
        <translation>上送</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="147"/>
        <source>文件</source>
        <translation>文件</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="148"/>
        <source>下发</source>
        <translation>下发</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="197"/>
        <source>判定中</source>
        <translation>判定中</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="198"/>
        <source>本地通过</source>
        <translation>本地通过</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="199"/>
        <source>失败</source>
        <translation>失败</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="200"/>
        <source>待外部判定</source>
        <translation>待外部判定</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="201"/>
        <source>证据不足</source>
        <translation>证据不足</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="202"/>
        <source>未运行</source>
        <translation>未运行</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="268"/>
        <source>监听中</source>
        <translation>监听中</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="274"/>
        <source>实验室主站已进入传输状态</source>
        <translation>实验室主站已进入传输状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="284"/>
        <source>展开详情</source>
        <translation>展开详情</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="300"/>
        <source>受检监听</source>
        <translation>受检监听</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="307"/>
        <source>实验室已连接</source>
        <translation>实验室已连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="308"/>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="765"/>
        <source>等待实验室连接</source>
        <translation>等待实验室连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="308"/>
        <source>未开始监听</source>
        <translation>未开始监听</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="318"/>
        <source>传输会话 %1</source>
        <translation>传输会话 %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="319"/>
        <source>已建链，等待 STARTDT</source>
        <translation>已建链，等待 STARTDT</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="326"/>
        <source>收起</source>
        <translation>收起</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="337"/>
        <source>监听地址</source>
        <translation>监听地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="348"/>
        <source>端口</source>
        <translation>端口</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="360"/>
        <source>公共地址 CA</source>
        <translation>公共地址 CA</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="372"/>
        <source>规约</source>
        <translation>规约</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="387"/>
        <source>停止监听</source>
        <translation>停止监听</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="387"/>
        <source>开始监听</source>
        <translation>开始监听</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="416"/>
        <source>可控异常链路</source>
        <translation>可控异常链路</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="426"/>
        <source>仅断开当前单一会话；服务端继续监听。重连由实验室主站发起。</source>
        <translation>仅断开当前单一会话；服务端继续监听。重连由实验室主站发起。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="432"/>
        <source>时限</source>
        <translation>时限</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="440"/>
        <source>秒</source>
        <translation>秒</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="443"/>
        <source>STARTDT 前断链</source>
        <translation>STARTDT 前断链</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="456"/>
        <source>断链并验证重连</source>
        <translation>断链并验证重连</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="490"/>
        <source>测试目录</source>
        <translation>测试目录</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="496"/>
        <source>用例矩阵</source>
        <translation>用例矩阵</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="519"/>
        <source>搜索 Type ID、名称或分组</source>
        <translation>搜索 Type ID、名称或分组</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="729"/>
        <source>目录覆盖</source>
        <translation>目录覆盖</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="764"/>
        <source>提交中…</source>
        <translation>提交中…</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="764"/>
        <source>已提交，待实验室判定</source>
        <translation>已提交，待实验室判定</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="765"/>
        <source>链路已启动</source>
        <translation>链路已启动</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="773"/>
        <source>当前记录：</source>
        <translation>当前记录：</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="779"/>
        <source>自动判定：</source>
        <translation>自动判定：</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="794"/>
        <source>开始判定</source>
        <translation>开始判定</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="802"/>
        <source>导出证据包</source>
        <translation>导出证据包</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="833"/>
        <source>主站 STARTDT 后自动上送初始化结束；模拟复位后再次上送。</source>
        <translation>主站 STARTDT 后自动上送初始化结束；模拟复位后再次上送。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="834"/>
        <source>主站下发总召，服务端返回确认、已配置测试数据和结束。先在监视类型中配置数据源。</source>
        <translation>主站下发总召，服务端返回确认、已配置测试数据和结束。先在监视类型中配置数据源。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="835"/>
        <source>先配置累计量（15）及电能组，主站下发电能召唤。支持分组、冻结、冻结并复位和复位。</source>
        <translation>先配置累计量（15）及电能组，主站下发电能召唤。支持分组、冻结、冻结并复位和复位。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="836"/>
        <source>主站读取已配置 IOA，返回当前值；未知地址返回否定响应。</source>
        <translation>主站读取已配置 IOA，返回当前值；未知地址返回否定响应。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="837"/>
        <source>主站下发时钟同步，服务端检查时标并应答；不修改操作系统时间。</source>
        <translation>主站下发时钟同步，服务端检查时标并应答；不修改操作系统时间。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="838"/>
        <source>主站下发复位 QRP=1/2，清理在途过程并返回确认及初始化结束；保留配置和点值。</source>
        <translation>主站下发复位 QRP=1/2，清理在途过程并返回确认及初始化结束；保留配置和点值。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="839"/>
        <source>主站下发带 CP56Time2a 的测试命令，检查地址、时标和传送原因后回显确认。</source>
        <translation>主站下发带 CP56Time2a 的测试命令，检查地址、时标和传送原因后回显确认。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="840"/>
        <source>主站下发参数并由服务端保存，支持归一化、标度化、短浮点参数及参数激活/撤销。详细参数和值记录在通信日志；非法参数否定确认。</source>
        <translation>主站下发参数并由服务端保存，支持归一化、标度化、短浮点参数及参数激活/撤销。详细参数和值记录在通信日志；非法参数否定确认。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="841"/>
        <source>选择一个本地文件作为被测端提供的文件。实验室主站可查询目录、选择/召唤文件、召唤节、接收段并确认；日志文件请求按文件修改时间匹配查询时间范围。</source>
        <translation>选择一个本地文件作为被测端提供的文件。实验室主站可查询目录、选择/召唤文件、召唤节、接收段并确认；日志文件请求按文件修改时间匹配查询时间范围。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="848"/>
        <source>实验室主站向命令 IOA 下发所选命令。服务端校验类型、值、QU/QL、直控或预置流程及 CP56Time2a；执行成功后更新独立反馈 IOA，并以 COT=3 上送对应监视类型。</source>
        <translation>实验室主站向命令 IOA 下发所选命令。服务端校验类型、值、QU/QL、直控或预置流程及 CP56Time2a；执行成功后更新独立反馈 IOA，并以 COT=3 上送对应监视类型。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="863"/>
        <source>文件服务配置（停止监听后修改）</source>
        <translation>文件服务配置（停止监听后修改）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="869"/>
        <source>未选择文件：仅提供空目录</source>
        <translation>未选择文件：仅提供空目录</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="872"/>
        <source>选择文件</source>
        <translation>选择文件</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="880"/>
        <source>文件编号</source>
        <translation>文件编号</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="885"/>
        <source>文件大小 1 字节至 8 MiB，发送时每节最多 64 KiB；后台读取，不修改源文件。主站上传的文件保存在会话内存中，可再次下载；停止监听后清除。文件编号是协议编号。</source>
        <translation>文件大小 1 字节至 8 MiB，发送时每节最多 64 KiB；后台读取，不修改源文件。主站上传的文件保存在会话内存中，可再次下载；停止监听后清除。文件编号是协议编号。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="895"/>
        <source>配置总召/读取数据源</source>
        <translation>配置总召/读取数据源</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="905"/>
        <source>上送中…</source>
        <translation>上送中…</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="905"/>
        <source>向实验室上送</source>
        <translation>向实验室上送</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="918"/>
        <source>缓存遥信事件</source>
        <translation>缓存遥信事件</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="925"/>
        <source>补送缓存 (%1)</source>
        <translation>补送缓存 (%1)</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="932"/>
        <source>清空缓存</source>
        <translation>清空缓存</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="966"/>
        <source>选择测试文件</source>
        <translation>选择测试文件</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="971"/>
        <source>选择证据包保存位置</source>
        <translation>选择证据包保存位置</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="976"/>
        <source>IEC 60870-5-104 用例矩阵</source>
        <translation>IEC 60870-5-104 用例矩阵</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="991"/>
        <source>自动判定仅覆盖本地可观察行为；本地通过不代表实验室或对端验收通过。</source>
        <translation>自动判定仅覆盖本地可观察行为；本地通过不代表实验室或对端验收通过。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerConformancePage.qml" line="1002"/>
        <source>前提：%1
操作：%2
判据：%3</source>
        <translation>前提：%1
操作：%2
判据：%3</translation>
    </message>
</context>
<context>
    <name>Iec104ServerController</name>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="58"/>
        <source>导入后超过 10000 点，原表未修改。</source>
        <translation>导入后超过 10000 点，原表未修改。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="86"/>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="686"/>
        <source>IEC104 服务端通信</source>
        <translation>IEC104 服务端通信</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="410"/>
        <source>IOA %1：%2</source>
        <translation>IOA %1：%2</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="411"/>
        <source>IOA %1 已提交协议发送队列（不代表对端确认）</source>
        <translation>IOA %1 已提交协议发送队列（不代表对端确认）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="882"/>
        <source>请先导入点表，再启动监听</source>
        <translation>请先导入点表，再启动监听</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="512"/>
        <source>启动中</source>
        <translation>启动中</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="117"/>
        <source>IEC104 错误（错误码 %1）</source>
        <translation>IEC104 错误（错误码 %1）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="129"/>
        <source>本地已停止监听，会话已关闭</source>
        <translation>本地已停止监听，会话已关闭</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="141"/>
        <source>客户端 TCP 连接已建立</source>
        <translation>客户端 TCP 连接已建立</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="150"/>
        <source>客户端 TCP 连接已断开</source>
        <translation>客户端 TCP 连接已断开</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="158"/>
        <source>链路激活（STARTDT 确认）</source>
        <translation>链路激活（STARTDT 确认）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="158"/>
        <source>链路去激活（STOPDT）</source>
        <translation>链路去激活（STOPDT）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="186"/>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="193"/>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="205"/>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="418"/>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="768"/>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="804"/>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="834"/>
        <source>配置监听 %1:%2</source>
        <translation>配置监听 %1:%2</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="194"/>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="206"/>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="835"/>
        <source>连接状态</source>
        <translation>连接状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="195"/>
        <source>连接被拒绝：%1</source>
        <translation>连接被拒绝：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="196"/>
        <source>IEC104 Core 连接策略</source>
        <translation>IEC104 Core 连接策略</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="207"/>
        <source>I 帧在 T1（%1 秒）内未收到确认；%2</source>
        <translation>I 帧在 T1（%1 秒）内未收到确认；%2</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="208"/>
        <source>连接保留</source>
        <translation>连接保留</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="208"/>
        <source>按策略断开连接</source>
        <translation>按策略断开连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="209"/>
        <source>IEC104 Core I 帧确认超时</source>
        <translation>IEC104 Core I 帧确认超时</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="210"/>
        <source>本地发送的 I 帧未在 T1 内收到 IEC104 确认；不能据此判定远端故障。</source>
        <translation>本地发送的 I 帧未在 T1 内收到 IEC104 确认；不能据此判定远端故障。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="274"/>
        <source>IEC104 服务端命令回调</source>
        <translation>IEC104 服务端命令回调</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="276"/>
        <source>IOA %1 · 类型 %2 · 限定词 %3</source>
        <translation>IOA %1 · 类型 %2 · 限定词 %3</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="281"/>
        <source>收到命令</source>
        <translation>收到命令</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="283"/>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="316"/>
        <source>Core 交换身份关联请求及匹配响应</source>
        <translation>Core 交换身份关联请求及匹配响应</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="284"/>
        <source>仅原始请求帧精确关联；缺少交换身份的发送帧保持独立</source>
        <translation>仅原始请求帧精确关联；缺少交换身份的发送帧保持独立</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="308"/>
        <source>IEC104 服务端命令结果回调</source>
        <translation>IEC104 服务端命令结果回调</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="313"/>
        <source>IOA %1 · 类型 %2</source>
        <translation>IOA %1 · 类型 %2</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="314"/>
        <source>已接受</source>
        <translation>已接受</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="314"/>
        <source>已拒绝</source>
        <translation>已拒绝</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="317"/>
        <source>命令结果来自 Core 结构化回调；缺少交换身份的发送帧保持独立</source>
        <translation>命令结果来自 Core 结构化回调；缺少交换身份的发送帧保持独立</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="420"/>
        <source>点值上送</source>
        <translation>点值上送</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="421"/>
        <source>IEC104 Core 点值提交结果</source>
        <translation>IEC104 Core 点值提交结果</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="426"/>
        <source>提交失败</source>
        <translation>提交失败</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="426"/>
        <source>已提交协议发送队列</source>
        <translation>已提交协议发送队列</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="459"/>
        <source>IOA %1 赋值上送失败：%2</source>
        <translation>IOA %1 赋值上送失败：%2</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="464"/>
        <source>已提交协议发送队列（不代表对端确认），等待实验室判定</source>
        <translation>已提交协议发送队列（不代表对端确认），等待实验室判定</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="465"/>
        <source>IOA %1 已赋值并以测试位（T=1）变位上送</source>
        <translation>IOA %1 已赋值并以测试位（T=1）变位上送</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="466"/>
        <source>IOA %1 已赋值并立即变位上送</source>
        <translation>IOA %1 已赋值并立即变位上送</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="503"/>
        <source>点表已达到 10000 点上限，已拒绝接收该点</source>
        <translation>点表已达到 10000 点上限，已拒绝接收该点</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="513"/>
        <source>监听中</source>
        <translation>监听中</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="514"/>
        <source>停止中</source>
        <translation>停止中</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="515"/>
        <source>已停止</source>
        <translation>已停止</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="521"/>
        <source>当前监听 · %1 · TCP 连接 %2 · STARTDT 已激活 %3</source>
        <translation>当前监听 · %1 · TCP 连接 %2 · STARTDT 已激活 %3</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="527"/>
        <source>监听 %1:%2 · 全部在线会话，历史日志筛选不改变实时状态</source>
        <translation>监听 %1:%2 · 全部在线会话，历史日志筛选不改变实时状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="530"/>
        <source> · 等待客户端 TCP 连接</source>
        <translation> · 等待客户端 TCP 连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="532"/>
        <source> · %1 个连接尚未激活 STARTDT</source>
        <translation> · %1 个连接尚未激活 STARTDT</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="534"/>
        <source> · 监听失败：%1</source>
        <translation> · 监听失败：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="544"/>
        <source>监听状态正在切换，当前缓存没有 IEC104 APDU；请查看监听事件。</source>
        <translation>监听状态正在切换，当前缓存没有 IEC104 APDU；请查看监听事件。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="546"/>
        <source>当前未监听，缓存中没有 IEC104 APDU；请检查监听状态和最近异常。</source>
        <translation>当前未监听，缓存中没有 IEC104 APDU；请检查监听状态和最近异常。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="548"/>
        <source>监听已启动，正在等待客户端 TCP 连接；收到 IEC104 APDU 后将在此显示。</source>
        <translation>监听已启动，正在等待客户端 TCP 连接；收到 IEC104 APDU 后将在此显示。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="550"/>
        <source>已有 TCP 连接，尚无已激活的 STARTDT 会话；请查看客户端连接与激活事件。</source>
        <translation>已有 TCP 连接，尚无已激活的 STARTDT 会话；请查看客户端连接与激活事件。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="551"/>
        <source>已有 STARTDT 会话，当前缓存没有 IEC104 APDU；后续收发将在此显示，清空日志不影响监听。</source>
        <translation>已有 STARTDT 会话，当前缓存没有 IEC104 APDU；后续收发将在此显示，清空日志不影响监听。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="557"/>
        <source>单点遥控</source>
        <translation>单点遥控</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="558"/>
        <source>双点遥控</source>
        <translation>双点遥控</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="559"/>
        <source>步调节</source>
        <translation>步调节</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="560"/>
        <source>归一化遥调</source>
        <translation>归一化遥调</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="561"/>
        <source>标度化遥调</source>
        <translation>标度化遥调</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="562"/>
        <source>短浮点遥调</source>
        <translation>短浮点遥调</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="563"/>
        <source>位串命令</source>
        <translation>位串命令</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="577"/>
        <source>预置</source>
        <translation>预置</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="578"/>
        <source>执行</source>
        <translation>执行</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="579"/>
        <source>撤销</source>
        <translation>撤销</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="580"/>
        <source>命令</source>
        <translation>命令</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="586"/>
        <source>合</source>
        <translation>合</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="586"/>
        <source>分</source>
        <translation>分</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1233"/>
        <source> %1</source>
        <translation> %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="612"/>
        <source>命令传输原因非法</source>
        <translation>命令传输原因非法</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="614"/>
        <source>命令长度、公共地址或测试位非法</source>
        <translation>命令长度、公共地址或测试位非法</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="616"/>
        <source>未找到匹配的预置</source>
        <translation>未找到匹配的预置</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="618"/>
        <source>控制地址未配置或反馈点无效</source>
        <translation>控制地址未配置或反馈点无效</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="640"/>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="668"/>
        <source>命令已被服务端拒绝</source>
        <translation>命令已被服务端拒绝</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="640"/>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="668"/>
        <source>已拒绝：%1</source>
        <translation>已拒绝：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="628"/>
        <source>预置确认已返回，等待执行</source>
        <translation>预置确认已返回，等待执行</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="588"/>
        <source>合（2）</source>
        <translation>合（2）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="588"/>
        <source>分（1）</source>
        <translation>分（1）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="590"/>
        <source>升（2）</source>
        <translation>升（2）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="590"/>
        <source>降（1）</source>
        <translation>降（1）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="596"/>
        <source>，时标=%1</source>
        <translation>，时标=%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="598"/>
        <source>%1%2 IOA=%3，值=%4，限定词=%5%6</source>
        <translation>%1%2 IOA=%3，值=%4，限定词=%5%6</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="629"/>
        <source>执行确认已返回，等待反馈值更新</source>
        <translation>执行确认已返回，等待反馈值更新</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="630"/>
        <source>撤销确认已返回</source>
        <translation>撤销确认已返回</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="631"/>
        <source>确认已返回</source>
        <translation>确认已返回</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="758"/>
        <source>收到总召请求</source>
        <translation>收到总召请求</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="759"/>
        <source>总召请求已接受</source>
        <translation>总召请求已接受</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="760"/>
        <source>总召应答提交中</source>
        <translation>总召应答提交中</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="761"/>
        <source>总召应答已全部提交（不代表对端已收到）</source>
        <translation>总召应答已全部提交（不代表对端已收到）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="762"/>
        <source>总召请求被拒绝</source>
        <translation>总召请求被拒绝</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="763"/>
        <source>总召应答提交超时</source>
        <translation>总召应答提交超时</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="764"/>
        <source>总召过程已中断</source>
        <translation>总召过程已中断</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="773"/>
        <source>总召</source>
        <translation>总召</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="774"/>
        <source>IEC104 Core 总召过程</source>
        <translation>IEC104 Core 总召过程</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="777"/>
        <source>CA %1 · QOI %2 · COT %3 · TEST %4 · PN %5</source>
        <translation>CA %1 · QOI %2 · COT %3 · TEST %4 · PN %5</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="783"/>
        <source>%1 / %2 ASDU（含确认与结束，非网络送达）</source>
        <translation>%1 / %2 ASDU（含确认与结束，非网络送达）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="786"/>
        <source>Core 总召处理：%1</source>
        <translation>Core 总召处理：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="788"/>
        <source>Core 交换身份关联请求及匹配响应；提交数量不等于 TX 抓包数量</source>
        <translation>Core 交换身份关联请求及匹配响应；提交数量不等于 TX 抓包数量</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="789"/>
        <source>仅请求原始帧可精确关联；应答数量来自 Core 提交队列，不等于 TX 抓包数量</source>
        <translation>仅请求原始帧可精确关联；应答数量来自 Core 提交队列，不等于 TX 抓包数量</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="805"/>
        <source>服务端</source>
        <translation>服务端</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="806"/>
        <source>IEC104 服务端</source>
        <translation>IEC104 服务端</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="813"/>
        <source>监听状态：%1（事件时刻，非客户端连接状态）</source>
        <translation>监听状态：%1（事件时刻，非客户端连接状态）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="836"/>
        <source>IEC104 Core 会话状态</source>
        <translation>IEC104 Core 会话状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="848"/>
        <source>请先停止监听再修改参数</source>
        <translation>请先停止监听再修改参数</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="851"/>
        <source>端口必须为 1–65535</source>
        <translation>端口必须为 1–65535</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="852"/>
        <source>客户端数必须为 1–10</source>
        <translation>客户端数必须为 1–10</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="864"/>
        <source>请先停止监听，再修改高级参数。</source>
        <translation>请先停止监听，再修改高级参数。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="867"/>
        <source>请输入有效的监听 IPv4 地址；0.0.0.0 表示监听全部网卡。</source>
        <translation>请输入有效的监听 IPv4 地址；0.0.0.0 表示监听全部网卡。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="869"/>
        <source>公共地址必须在 0–65535 之间。</source>
        <translation>公共地址必须在 0–65535 之间。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="887"/>
        <source>监听参数自动保存失败，请检查配置写入权限。</source>
        <translation>监听参数自动保存失败，请检查配置写入权限。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="916"/>
        <source>监听配置已保存</source>
        <translation>监听配置已保存</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="927"/>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="937"/>
        <source>响应设置保存失败，请检查当前用户的配置写入权限。</source>
        <translation>响应设置保存失败，请检查当前用户的配置写入权限。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1046"/>
        <source>没有可传输的目标客户端</source>
        <translation>没有可传输的目标客户端</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1048"/>
        <source>每次请选择 1–100 点上送</source>
        <translation>每次请选择 1–100 点上送</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1077"/>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1088"/>
        <source>IOA %1 不在点表中，无法赋值。</source>
        <translation>IOA %1 不在点表中，无法赋值。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1079"/>
        <source>IOA %1 不是遥信或遥控点，不能赋布尔值。</source>
        <translation>IOA %1 不是遥信或遥控点，不能赋布尔值。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1090"/>
        <source>IOA %1 不是遥测或遥调点，不能赋数值。</source>
        <translation>IOA %1 不是遥测或遥调点，不能赋数值。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1093"/>
        <source>点值超出短浮点表示范围。</source>
        <translation>点值超出短浮点表示范围。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1102"/>
        <source>质量码必须在 0–255 之间。</source>
        <translation>质量码必须在 0–255 之间。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1104"/>
        <source>请先启动监听，再立即变位上送。</source>
        <translation>请先启动监听，再立即变位上送。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1111"/>
        <source>IOA %1 已赋值（未上送），下次总召应答返回该值</source>
        <translation>IOA %1 已赋值（未上送），下次总召应答返回该值</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1121"/>
        <source>赋值参数非法，未上送。</source>
        <translation>赋值参数非法，未上送。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1155"/>
        <source>请先停止监听，再导入模拟点表。</source>
        <translation>请先停止监听，再导入模拟点表。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1159"/>
        <source>正在解析点表…</source>
        <translation>正在解析点表…</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1226"/>
        <source>已替换点表：%1 个遥信/遥测，%2 个遥控/遥调；初值 0、质量有效。</source>
        <translation>已替换点表：%1 个遥信/遥测，%2 个遥控/遥调；初值 0、质量有效。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1229"/>
        <source> 已跳过 %1 行无效数据。</source>
        <translation> 已跳过 %1 行无效数据。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1231"/>
        <source> %1 个重复地址采用文件中最后一条。</source>
        <translation> %1 个重复地址采用文件中最后一条。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="914"/>
        <source>配置保存失败，请检查当前用户的配置写入权限。</source>
        <translation>配置保存失败，请检查当前用户的配置写入权限。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="956"/>
        <source>请先启动规约测试监听并等待当前发送完成。</source>
        <translation>请先启动规约测试监听并等待当前发送完成。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="959"/>
        <source>未知的异常链路用例。</source>
        <translation>未知的异常链路用例。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="961"/>
        <source>断链判定时限必须在 1–60 秒之间。</source>
        <translation>断链判定时限必须在 1–60 秒之间。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="963"/>
        <source>异常链路测试要求恰好一个主站会话。</source>
        <translation>异常链路测试要求恰好一个主站会话。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="970"/>
        <source>当前会话的 STARTDT 状态与所选异常链路用例不符。</source>
        <translation>当前会话的 STARTDT 状态与所选异常链路用例不符。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="981"/>
        <source>无法启动异常链路用例。</source>
        <translation>无法启动异常链路用例。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="983"/>
        <source>异常链路用例 %1：请求断开会话 %2，判定时限 %3 秒。</source>
        <translation>异常链路用例 %1：请求断开会话 %2，判定时限 %3 秒。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1011"/>
        <source>反馈 IOA %1 的点类型为%2，与命令 IOA %3 的%4要求不符：已撤销该控制允许项</source>
        <translation>反馈 IOA %1 的点类型为%2，与命令 IOA %3 的%4要求不符：已撤销该控制允许项</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1015"/>
        <source>遥调</source>
        <translation>遥调</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="1015"/>
        <source>遥控</source>
        <translation>遥控</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="570"/>
        <source>未配置点位</source>
        <translation>未配置点位</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="667"/>
        <source>地址未配置，服务端将返回否定确认</source>
        <translation>地址未配置，服务端将返回否定确认</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="661"/>
        <source>已收到执行，等待反馈值更新</source>
        <translation>已收到执行，等待反馈值更新</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="662"/>
        <source>已收到撤销，正在返回确认</source>
        <translation>已收到撤销，正在返回确认</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="660"/>
        <source>已收到预置，正在返回确认</source>
        <translation>已收到预置，正在返回确认</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="272"/>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="306"/>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="371"/>
        <source>控制命令</source>
        <translation>控制命令</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="371"/>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="678"/>
        <source>命令已应用，反馈值已更新</source>
        <translation>命令已应用，反馈值已更新</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servercontroller.cpp" line="663"/>
        <source>已收到命令，正在返回确认</source>
        <translation>已收到命令，正在返回确认</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="82"/>
        <source>请先停止监听再配置文件服务。</source>
        <translation>请先停止监听再配置文件服务。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="83"/>
        <source>请选择本地测试文件。</source>
        <translation>请选择本地测试文件。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="86"/>
        <source>文件 IOA 必须是 1–16777215 的十进制数或 0x 十六进制数。</source>
        <translation>文件 IOA 必须是 1–16777215 的十进制数或 0x 十六进制数。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="88"/>
        <source>文件 IOA 必须在 1–16777215，文件编号必须在 1–255。</source>
        <translation>文件 IOA 必须在 1–16777215，文件编号必须在 1–255。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="142"/>
        <source>请先启用规约测试配置。</source>
        <translation>请先启用规约测试配置。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="144"/>
        <source>请先停止监听再配置遥控/遥调受检点。</source>
        <translation>请先停止监听再配置遥控/遥调受检点。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="146"/>
        <source>命令类型必须是 45–51 或带 CP56Time2a 的 58–64。</source>
        <translation>命令类型必须是 45–51 或带 CP56Time2a 的 58–64。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="148"/>
        <source>命令 IOA 必须在 1–16777215 之间。</source>
        <translation>命令 IOA 必须在 1–16777215 之间。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="150"/>
        <source>反馈 IOA 必须在 1–16777215 之间。</source>
        <translation>反馈 IOA 必须在 1–16777215 之间。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="152"/>
        <source>命令 IOA 与反馈 IOA 必须使用不同地址。</source>
        <translation>命令 IOA 与反馈 IOA 必须使用不同地址。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="155"/>
        <source>初始反馈值不符合关联反馈类型 %1 的取值范围。</source>
        <translation>初始反馈值不符合关联反馈类型 %1 的取值范围。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="161"/>
        <source>命令限定词超出当前类型允许范围 0–%1。</source>
        <translation>命令限定词超出当前类型允许范围 0–%1。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="175"/>
        <source>命令 IOA %1 已被其它测试数据占用。请更换地址。</source>
        <translation>命令 IOA %1 已被其它测试数据占用。请更换地址。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="180"/>
        <source>反馈 IOA %1 已被其它类型的测试数据占用。请更换地址。</source>
        <translation>反馈 IOA %1 已被其它类型的测试数据占用。请更换地址。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="209"/>
        <source>规约测试遥调点</source>
        <translation>规约测试遥调点</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="209"/>
        <source>规约测试遥控点</source>
        <translation>规约测试遥控点</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="214"/>
        <source>点表已达到 10000 点上限，无法配置受检点。</source>
        <translation>点表已达到 10000 点上限，无法配置受检点。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="222"/>
        <source>规约测试遥信反馈点</source>
        <translation>规约测试遥信反馈点</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="222"/>
        <source>规约测试遥测反馈点</source>
        <translation>规约测试遥测反馈点</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="228"/>
        <source>点表已达到 10000 点上限，无法配置反馈点。</source>
        <translation>点表已达到 10000 点上限，无法配置反馈点。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="241"/>
        <source>无法配置命令关联反馈点。</source>
        <translation>无法配置命令关联反馈点。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="258"/>
        <source>已配置命令 TI=%1，IOA %2 → %3 反馈 IOA %4；%5，限定词=%6。</source>
        <translation>已配置命令 TI=%1，IOA %2 → %3 反馈 IOA %4；%5，限定词=%6。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="262"/>
        <source>允许直接执行</source>
        <translation>允许直接执行</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="262"/>
        <source>要求预置后执行</source>
        <translation>要求预置后执行</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="273"/>
        <source>事件缓存仅适用于遥信。</source>
        <translation>事件缓存仅适用于遥信。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="274"/>
        <source>事件缓存已达到 1000 条上限。</source>
        <translation>事件缓存已达到 1000 条上限。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="282"/>
        <source>已缓存遥信事件；补送时保持原时标并置 NT=1。</source>
        <translation>已缓存遥信事件；补送时保持原时标并置 NT=1。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="288"/>
        <source>没有缓存事件。</source>
        <translation>没有缓存事件。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="297"/>
        <source>请等待缓存事件上送完成。</source>
        <translation>请等待缓存事件上送完成。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="320"/>
        <source>请等待上一次数据提交完成。</source>
        <translation>请等待上一次数据提交完成。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="324"/>
        <source>当前测试类型不支持手工数据上送。</source>
        <translation>当前测试类型不支持手工数据上送。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="331"/>
        <source>IOA 必须在 1–16777215 之间。</source>
        <translation>IOA 必须在 1–16777215 之间。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="334"/>
        <source>对象数或品质码非法。</source>
        <translation>对象数或品质码非法。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="335"/>
        <source>测试值必须为有限数值。</source>
        <translation>测试值必须为有限数值。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="337"/>
        <source>单点值必须为 0 或 1。</source>
        <translation>单点值必须为 0 或 1。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="339"/>
        <source>请先启动监听并等待实验室主站进入传输状态。</source>
        <translation>请先启动监听并等待实验室主站进入传输状态。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="355"/>
        <source>时标格式应为 ISO 日期时间，例如 2026-09-21T12:30:00.000。</source>
        <translation>时标格式应为 ISO 日期时间，例如 2026-09-21T12:30:00.000。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="362"/>
        <source>值、IOA 范围或对象数不符合类型要求（单帧 ASDU 最大 249 字节）。</source>
        <translation>值、IOA 范围或对象数不符合类型要求（单帧 ASDU 最大 249 字节）。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="375"/>
        <source>规约测试点</source>
        <translation>规约测试点</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104serverconformance.cpp" line="384"/>
        <source>已配置测试数据源，等待主站召唤。</source>
        <translation>已配置测试数据源，等待主站召唤。</translation>
    </message>
</context>
<context>
    <name>Iec104ServerPage</name>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="490"/>
        <source>序号</source>
        <translation>序号</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="490"/>
        <source>点号</source>
        <translation>点号</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="151"/>
        <source>停止监听？</source>
        <translation>停止监听？</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="76"/>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="228"/>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="231"/>
        <source>高级配置</source>
        <translation>高级配置</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="89"/>
        <source>仅 IPv4；0.0.0.0 监听全部网卡。仅当前会话生效，不写入配置。</source>
        <translation>仅 IPv4；0.0.0.0 监听全部网卡。仅当前会话生效，不写入配置。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="98"/>
        <source>公共地址 (CA)</source>
        <translation>公共地址 (CA)</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="104"/>
        <source>须与主站侧 ASDU 公共地址一致；不匹配时总召与命令会被拒绝。仅当前会话生效。</source>
        <translation>须与主站侧 ASDU 公共地址一致；不匹配时总召与命令会被拒绝。仅当前会话生效。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="120"/>
        <source>取消</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="127"/>
        <source>确定</source>
        <translation>确定</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="155"/>
        <source>将断开 %1 个客户端，保留当前点表。</source>
        <translation>将断开 %1 个客户端，保留当前点表。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="167"/>
        <source>断开客户端？</source>
        <translation>断开客户端？</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="171"/>
        <source>断开 %1，服务继续监听。</source>
        <translation>断开 %1，服务继续监听。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="456"/>
        <source>%1 · %2 个连接</source>
        <translation>%1 · %2 个连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="217"/>
        <source>监听参数</source>
        <translation>监听参数</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="84"/>
        <source>监听 IP</source>
        <translation>监听 IP</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="237"/>
        <source>收起监听侧栏</source>
        <translation>收起监听侧栏</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="245"/>
        <source>端口</source>
        <translation>端口</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="253"/>
        <source>最大客户端</source>
        <translation>最大客户端</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="264"/>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="403"/>
        <source>停止监听</source>
        <translation>停止监听</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="264"/>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="403"/>
        <source>启动监听</source>
        <translation>启动监听</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="273"/>
        <source>监听 %1:%2 · CA %3</source>
        <translation>监听 %1:%2 · CA %3</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="287"/>
        <source>响应设置</source>
        <translation>响应设置</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="289"/>
        <source>自动响应总召</source>
        <translation>自动响应总召</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="294"/>
        <source>应答时钟同步</source>
        <translation>应答时钟同步</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="300"/>
        <source>客户端会话</source>
        <translation>客户端会话</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="321"/>
        <source>断开</source>
        <translation>断开</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="332"/>
        <source>传输中 · STARTDT</source>
        <translation>传输中 · STARTDT</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="332"/>
        <source>已连接 · 等待 STARTDT</source>
        <translation>已连接 · 等待 STARTDT</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="342"/>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="429"/>
        <source>等待主站连接…</source>
        <translation>等待主站连接…</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="342"/>
        <source>启动监听后，在此显示接入的主站。</source>
        <translation>启动监听后，在此显示接入的主站。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="357"/>
        <source>监听</source>
        <translation>监听</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="366"/>
        <source>展开监听侧栏</source>
        <translation>展开监听侧栏</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="410"/>
        <source>%1 / %2 个连接</source>
        <translation>%1 / %2 个连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="419"/>
        <source>查看会话</source>
        <translation>查看会话</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="449"/>
        <source>数据点 %1</source>
        <translation>数据点 %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="471"/>
        <source>遥信</source>
        <translation>遥信</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="471"/>
        <source>遥测</source>
        <translation>遥测</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="490"/>
        <source>选择</source>
        <translation>选择</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="490"/>
        <source>类型</source>
        <translation>类型</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="490"/>
        <source>名称</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="490"/>
        <source>当前值</source>
        <translation>当前值</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="490"/>
        <source>质量</source>
        <translation>质量</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="490"/>
        <source>提交时间</source>
        <translation>提交时间</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="490"/>
        <source>IOA（HEX）</source>
        <translation>IOA（HEX）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="540"/>
        <source>赋值…</source>
        <translation>赋值…</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="586"/>
        <source>选择 IOA %1</source>
        <translation>选择 IOA %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="633"/>
        <source>没有符合筛选条件的数据</source>
        <translation>没有符合筛选条件的数据</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="660"/>
        <source>测试位（T=1）</source>
        <translation>测试位（T=1）</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="665"/>
        <source>本地主动上送（含赋值的立即变位）在 COT 中置测试位 T=1，供现场核对链路；主站可能按测试数据处理而不写入实时库，核对完请取消勾选。</source>
        <translation>本地主动上送（含赋值的立即变位）在 COT 中置测试位 T=1，供现场核对链路；主站可能按测试数据处理而不写入实时库，核对完请取消勾选。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="675"/>
        <source>把表格中勾选的点（1–100 个）当前值和品质，以自发上送（COT=3）发给左侧选择的目标主站；不改变点值，需要改值请双击该行赋值。</source>
        <translation>把表格中勾选的点（1–100 个）当前值和品质，以自发上送（COT=3）发给左侧选择的目标主站；不改变点值，需要改值请双击该行赋值。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="697"/>
        <source>当前以测试位上送</source>
        <translation>当前以测试位上送</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="546"/>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="641"/>
        <source>全选</source>
        <translation>全选</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="642"/>
        <source>取消选择</source>
        <translation>取消选择</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="643"/>
        <source>已选 %1</source>
        <translation>已选 %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="670"/>
        <source>提交中…</source>
        <translation>提交中…</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="670"/>
        <source>上送选中</source>
        <translation>上送选中</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="645"/>
        <source>接收：%1 APDU    发送：%2 APDU</source>
        <translation>接收：%1 APDU    发送：%2 APDU</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="496"/>
        <source>过滤</source>
        <translation>过滤</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="497"/>
        <source>按%1过滤</source>
        <translation>按%1过滤</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="472"/>
        <source>遥控</source>
        <translation>遥控</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="472"/>
        <source>遥调</source>
        <translation>遥调</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/Iec104ServerPage.qml" line="550"/>
        <source>全不选</source>
        <translation>全不选</translation>
    </message>
</context>
<context>
    <name>Iec104ServerPointModel</name>
    <message>
        <location filename="../../modules/iec104/server/iec104servermodels.cpp" line="21"/>
        <source>合</source>
        <translation>合</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servermodels.cpp" line="21"/>
        <source>分</source>
        <translation>分</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servermodels.cpp" line="45"/>
        <source>未知类型</source>
        <translation>未知类型</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/server/iec104servermodels.cpp" line="61"/>
        <source>未命名点</source>
        <translation>未命名点</translation>
    </message>
</context>
<context>
    <name>Iec104ServerSessionModel</name>
    <message>
        <location filename="../../modules/iec104/server/iec104servermodels.cpp" line="311"/>
        <source>全部传输中客户端</source>
        <translation>全部传输中客户端</translation>
    </message>
</context>
<context>
    <name>Iec104Shared</name>
    <message>
        <location filename="../../modules/iec104/shared/iec104corecontract.cpp" line="13"/>
        <source>遥信</source>
        <translation>遥信</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/shared/iec104corecontract.cpp" line="14"/>
        <source>遥测</source>
        <translation>遥测</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/shared/iec104corecontract.cpp" line="15"/>
        <source>遥控</source>
        <translation>遥控</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/shared/iec104corecontract.cpp" line="16"/>
        <source>遥调</source>
        <translation>遥调</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/shared/iec104logrecords.cpp" line="158"/>
        <source>协议事件</source>
        <translation>协议事件</translation>
    </message>
</context>
<context>
    <name>Iec104TableCopyMenu</name>
    <message>
        <location filename="../../modules/iec104/shared/Iec104TableCopyMenu.qml" line="75"/>
        <source>复制内容</source>
        <translation>复制内容</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/shared/Iec104TableCopyMenu.qml" line="85"/>
        <source>复制整行</source>
        <translation>复制整行</translation>
    </message>
</context>
<context>
    <name>Iec104TroubleshootingPage</name>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="18"/>
        <source>Connection parameters</source>
        <translation>连接参数</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="21"/>
        <source>Target %1:%2 · common address %3</source>
        <translation>目标 %1:%2 · 公共地址 %3</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="27"/>
        <source>TCP and STARTDT</source>
        <translation>TCP 与 STARTDT</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="35"/>
        <source>Protocol traffic</source>
        <translation>协议通信</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="38"/>
        <source>Received %1 · sent %2 · %3</source>
        <translation>接收 %1 · 发送 %2 · %3</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="44"/>
        <source>Point table</source>
        <translation>点表</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="47"/>
        <source>%1 point definitions loaded; %2 data rows currently visible</source>
        <translation>已加载 %1 个点定义；当前显示 %2 行数据</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="50"/>
        <source>No point table is loaded; received values may lack names</source>
        <translation>未加载点表；接收值可能缺少名称</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="54"/>
        <source>Listening parameters</source>
        <translation>监听参数</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="57"/>
        <source>Listen on %1:%2 · common address %3</source>
        <translation>监听 %1:%2 · 公共地址 %3</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="63"/>
        <source>Listening service</source>
        <translation>监听服务</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="71"/>
        <source>Client sessions</source>
        <translation>客户端会话</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="75"/>
        <source>%1 connected · %2 in data transfer</source>
        <translation>%1 个已连接 · %2 个进入数据传输</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="80"/>
        <source>Point table and traffic</source>
        <translation>点表与通信</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="84"/>
        <source>%1 points · received %2 · sent %3</source>
        <translation>%1 个点 · 接收 %2 · 发送 %3</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="106"/>
        <source>Normal</source>
        <translation>正常</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="107"/>
        <source>Check</source>
        <translation>需检查</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="108"/>
        <source>Problem</source>
        <translation>异常</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="109"/>
        <source>Not started</source>
        <translation>未启动</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="178"/>
        <source>IEC104 troubleshooting</source>
        <translation>IEC104 故障排查</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="185"/>
        <source>Live checks based on the current client and server state</source>
        <translation>根据当前客户端和服务端状态实时检查</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="191"/>
        <source>Target</source>
        <translation>排查对象</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="200"/>
        <source>Client</source>
        <translation>客户端</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="200"/>
        <source>Server</source>
        <translation>服务端</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="201"/>
        <source>Troubleshooting target</source>
        <translation>排查对象</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="233"/>
        <source>Target %1:%2 · online %3</source>
        <translation>目标 %1:%2 · 在线 %3</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="237"/>
        <source>Listen on %1:%2 · %3 clients</source>
        <translation>监听 %1:%2 · %3 个客户端</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="248"/>
        <source>Open client</source>
        <translation>打开客户端</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="248"/>
        <source>Open server</source>
        <translation>打开服务端</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="256"/>
        <source>View logs</source>
        <translation>查看日志</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="287"/>
        <source>Recommended check order</source>
        <translation>建议检查顺序</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="295"/>
        <source>Verify IP, port and common address, then check TCP, STARTDT, general interrogation and received frames.</source>
        <translation>先确认 IP、端口和公共地址，再检查 TCP、STARTDT、总召以及接收报文。</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/Iec104TroubleshootingPage.qml" line="296"/>
        <source>Load the point table and start listening, then check client connection, STARTDT and general interrogation responses.</source>
        <translation>先加载点表并启动监听，再检查客户端连接、STARTDT 和总召响应。</translation>
    </message>
</context>
<context>
    <name>Iec61850ClientController</name>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="518"/>
        <source>自动选择出口网卡</source>
        <translation>自动选择出口网卡</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="158"/>
        <source>MMS 关联成功，正在浏览远端模型…</source>
        <translation>MMS 关联成功，正在浏览远端模型…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="159"/>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="847"/>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="859"/>
        <source>关联</source>
        <translation>关联</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="176"/>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="858"/>
        <source>连接已断开，保留最后一次模型快照</source>
        <translation>连接已断开，保留最后一次模型快照</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1775"/>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1783"/>
        <source>异常</source>
        <translation>异常</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="197"/>
        <source>协议</source>
        <translation>协议</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="108"/>
        <source>IEC 61850 客户端通信</source>
        <translation>IEC 61850 客户端通信</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="177"/>
        <source>连接未建立，请检查地址、端口和网络</source>
        <translation>连接未建立，请检查地址、端口和网络</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="214"/>
        <source>远端没有返回可浏览的逻辑设备</source>
        <translation>远端没有返回可浏览的逻辑设备</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="233"/>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="240"/>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1301"/>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1314"/>
        <source>读取</source>
        <translation>读取</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="234"/>
        <source>读取 %1 失败：%2</source>
        <translation>读取 %1 失败：%2</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="241"/>
        <source>读取 %1 = %2</source>
        <translation>读取 %1 = %2</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="254"/>
        <source>写入 %1/%2 失败：%3</source>
        <translation>写入 %1/%2 失败：%3</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="259"/>
        <source>写入 %1/%2 成功，正在回读确认</source>
        <translation>写入 %1/%2 成功，正在回读确认</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="274"/>
        <source>控制 %1/%2 失败：%3</source>
        <translation>控制 %1/%2 失败：%3</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="290"/>
        <source>Select 成功，但无法提交 Operate 请求</source>
        <translation>Select 成功，但无法提交 Operate 请求</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="292"/>
        <source>Select 成功，正在执行 %1/%2…</source>
        <translation>Select 成功，正在执行 %1/%2…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="297"/>
        <source>已选择 %1/%2，请在 10 秒内执行</source>
        <translation>已选择 %1/%2，请在 10 秒内执行</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="307"/>
        <source>控制 %1/%2 已由设备受理</source>
        <translation>控制 %1/%2 已由设备受理</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="308"/>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1662"/>
        <source>控制</source>
        <translation>控制</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="320"/>
        <source>报告控制 %1/%2 失败：%3</source>
        <translation>报告控制 %1/%2 失败：%3</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="329"/>
        <source>已触发 %1 的完整性扫描</source>
        <translation>已触发 %1 的完整性扫描</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="330"/>
        <source>报告订阅状态已更新：%1</source>
        <translation>报告订阅状态已更新：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="331"/>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1337"/>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1730"/>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1760"/>
        <source>报告</source>
        <translation>报告</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="423"/>
        <source>已连接</source>
        <translation>已连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="425"/>
        <source>正在连接</source>
        <translation>正在连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="426"/>
        <source>未连接</source>
        <translation>未连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="467"/>
        <source>请先断开连接再切换访问点</source>
        <translation>请先断开连接再切换访问点</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="481"/>
        <source>已选择 %1 · %2</source>
        <translation>已选择 %1 · %2</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="546"/>
        <source>配置保存失败，请检查当前用户的配置写入权限。</source>
        <translation>配置保存失败，请检查当前用户的配置写入权限。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="570"/>
        <source>MMS 远端设备</source>
        <translation>MMS 远端设备</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="679"/>
        <source>请先断开连接再加载工程模型</source>
        <translation>请先断开连接再加载工程模型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="683"/>
        <source>请选择本地 SCD、ICD 或 CID 文件</source>
        <translation>请选择本地 SCD、ICD 或 CID 文件</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="689"/>
        <source>仅支持 SCD、ICD 和 CID 文件</source>
        <translation>仅支持 SCD、ICD 和 CID 文件</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="694"/>
        <source>正在解析 %1…</source>
        <translation>正在解析 %1…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="752"/>
        <source>已加载 %1 · %2 个 IED</source>
        <translation>已加载 %1 · %2 个 IED</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="753"/>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1076"/>
        <source>模型</source>
        <translation>模型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="762"/>
        <source>请先断开当前 IED 再切换</source>
        <translation>请先断开当前 IED 再切换</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="776"/>
        <source>已选择 %1，四遥数据已切换</source>
        <translation>已选择 %1，四遥数据已切换</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="824"/>
        <source>请输入有效的 IED IP 地址</source>
        <translation>请输入有效的 IED IP 地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="828"/>
        <source>端口必须在 1 到 65535 之间</source>
        <translation>端口必须在 1 到 65535 之间</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="832"/>
        <source>本地绑定地址无效或不属于本机网卡</source>
        <translation>本地绑定地址无效或不属于本机网卡</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="846"/>
        <source>正在连接 %1:%2…</source>
        <translation>正在连接 %1:%2…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="976"/>
        <source>无法启动远端模型浏览</source>
        <translation>无法启动远端模型浏览</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="991"/>
        <source>无法浏览逻辑设备 %1</source>
        <translation>无法浏览逻辑设备 %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1051"/>
        <source>IED @ %1</source>
        <translation>IED @ %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1052"/>
        <source>在线浏览模型</source>
        <translation>在线浏览模型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1075"/>
        <source>远端模型浏览完成 · %1 个四遥点</source>
        <translation>远端模型浏览完成 · %1 个四遥点</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1167"/>
        <source>远端模型与所选 IED 不匹配；已禁止写入、遥控和报告控制</source>
        <translation>远端模型与所选 IED 不匹配；已禁止写入、遥控和报告控制</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1199"/>
        <source>正在读取 %1…</source>
        <translation>正在读取 %1…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1226"/>
        <source>当前分类没有可读取的点</source>
        <translation>当前分类没有可读取的点</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1237"/>
        <source>当前分类共有 %1 个点，本轮从第 %2 个点读取 %3 个，后续轮次继续刷新</source>
        <translation>当前分类共有 %1 个点，本轮从第 %2 个点读取 %3 个，后续轮次继续刷新</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1239"/>
        <source>当前分类共有 %1 个点，本轮先读取前 %2 个；请用分类或过滤缩小范围</source>
        <translation>当前分类共有 %1 个点，本轮先读取前 %2 个；请用分类或过滤缩小范围</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1241"/>
        <source>正在读取 %1 个%2点…</source>
        <translation>正在读取 %1 个%2点…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1262"/>
        <source>无法提交读取请求 %1/%2</source>
        <translation>无法提交读取请求 %1/%2</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1276"/>
        <source>%1数据读取完成</source>
        <translation>%1数据读取完成</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1422"/>
        <source>BOOLEAN 仅接受 true、false、on、off、1 或 0</source>
        <translation>BOOLEAN 仅接受 true、false、on、off、1 或 0</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1433"/>
        <source>%1 需要有限数值</source>
        <translation>%1 需要有限数值</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1444"/>
        <source>%1 需要 0 到 4294967295 之间的整数</source>
        <translation>%1 需要 0 到 4294967295 之间的整数</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1457"/>
        <source>%1 需要 32 位整数</source>
        <translation>%1 需要 32 位整数</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1461"/>
        <source>暂不支持写入基本类型 %1</source>
        <translation>暂不支持写入基本类型 %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1462"/>
        <source>未知</source>
        <translation>未知</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1473"/>
        <source>当前点不支持写入</source>
        <translation>当前点不支持写入</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1477"/>
        <source>远端模型与所选 IED 不匹配，已拒绝写入</source>
        <translation>远端模型与所选 IED 不匹配，已拒绝写入</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1485"/>
        <source>写入值格式无效</source>
        <translation>写入值格式无效</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1493"/>
        <source>无法提交写入请求</source>
        <translation>无法提交写入请求</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1498"/>
        <source>正在写入 %1…</source>
        <translation>正在写入 %1…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1499"/>
        <source>写入</source>
        <translation>写入</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1511"/>
        <source>请选择遥控点</source>
        <translation>请选择遥控点</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1516"/>
        <source>控制对象引用缺少域名：%1</source>
        <translation>控制对象引用缺少域名：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1524"/>
        <source>控制对象引用缺少 LN/FC/DO 结构：%1</source>
        <translation>控制对象引用缺少 LN/FC/DO 结构：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1589"/>
        <source>控制对象或连接状态已变化，请重新确认遥控参数</source>
        <translation>控制对象或连接状态已变化，请重新确认遥控参数</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1601"/>
        <source>远端模型与所选 IED 不匹配，已拒绝遥控</source>
        <translation>远端模型与所选 IED 不匹配，已拒绝遥控</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1537"/>
        <source>在线模型没有提供控制值类型，请选择 SPC Boolean 或 DPC 双点</source>
        <translation>在线模型没有提供控制值类型，请选择 SPC Boolean 或 DPC 双点</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1616"/>
        <source>当前对象是直接控制模型，不需要 Select</source>
        <translation>当前对象是直接控制模型，不需要 Select</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1652"/>
        <source>无法提交遥控请求</source>
        <translation>无法提交遥控请求</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1659"/>
        <source>正在%1 %2/%3…</source>
        <translation>正在%1 %2/%3…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1661"/>
        <source>选择</source>
        <translation>选择</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1661"/>
        <source>执行</source>
        <translation>执行</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1715"/>
        <source>远端模型与所选 IED 不匹配，已拒绝报告控制</source>
        <translation>远端模型与所选 IED 不匹配，已拒绝报告控制</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1723"/>
        <source>无法提交报告订阅请求</source>
        <translation>无法提交报告订阅请求</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1728"/>
        <source>正在%1 %2…</source>
        <translation>正在%1 %2…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1728"/>
        <source>启用</source>
        <translation>启用</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1728"/>
        <source>停用</source>
        <translation>停用</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1744"/>
        <source>请先启用所选报告控制块再触发 GI</source>
        <translation>请先启用所选报告控制块再触发 GI</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1748"/>
        <source>远端模型与所选 IED 不匹配，已拒绝完整性扫描</source>
        <translation>远端模型与所选 IED 不匹配，已拒绝完整性扫描</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1754"/>
        <source>无法提交完整性扫描请求</source>
        <translation>无法提交完整性扫描请求</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1759"/>
        <source>正在触发 %1 的完整性扫描…</source>
        <translation>正在触发 %1 的完整性扫描…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1390"/>
        <source>原始报文</source>
        <translation>原始报文</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1391"/>
        <source>%1 · %2 字节</source>
        <translation>%1 · %2 字节</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1391"/>
        <source>发送</source>
        <translation>发送</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1391"/>
        <source>接收</source>
        <translation>接收</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1302"/>
        <source>开始批量读取 %1 个%2点</source>
        <translation>开始批量读取 %1 个%2点</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1315"/>
        <source>批量读取完成：成功 %1，失败 %2</source>
        <translation>批量读取完成：成功 %1，失败 %2</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1335"/>
        <source>窗口内收到 %1 份报告 · %2 个数据项 · 最新 SqNum %3</source>
        <translation>窗口内收到 %1 份报告 · %2 个数据项 · 最新 SqNum %3</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1333"/>
        <source>窗口内收到 %1 份报告 · %2 个数据项 · 最新 SqNum %3 · 缓冲溢出</source>
        <translation>窗口内收到 %1 份报告 · %2 个数据项 · 最新 SqNum %3 · 缓冲溢出</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="1339"/>
        <source>数据集：%1</source>
        <translation>数据集：%1</translation>
    </message>
</context>
<context>
    <name>Iec61850ClientPage</name>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="23"/>
        <source>未选择 IED</source>
        <translation>未选择 IED</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="49"/>
        <source>无法执行</source>
        <translation>无法执行</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="49"/>
        <source>当前对象不支持遥控</source>
        <translation>当前对象不支持遥控</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="53"/>
        <source>合闸（双点 ctlVal = 2）</source>
        <translation>合闸（双点 ctlVal = 2）</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="54"/>
        <source>分闸（双点 ctlVal = 1）</source>
        <translation>分闸（双点 ctlVal = 1）</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="55"/>
        <source>合闸（BOOLEAN true）</source>
        <translation>合闸（BOOLEAN true）</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="56"/>
        <source>分闸（BOOLEAN false）</source>
        <translation>分闸（BOOLEAN false）</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="58"/>
        <source>直接控制（Direct Operate）</source>
        <translation>直接控制（Direct Operate）</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="60"/>
        <source>普通安全控制（SBO + Operate）</source>
        <translation>普通安全控制（SBO + Operate）</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="61"/>
        <source>增强安全控制（SBOw + Operate）</source>
        <translation>增强安全控制（SBOw + Operate）</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="64"/>
        <source>MMS 控制对象</source>
        <translation>MMS 控制对象</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="67"/>
        <source>控制来源</source>
        <translation>控制来源</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="67"/>
        <source>orCat = %1 · 标识 %2</source>
        <translation>orCat = %1 · 标识 %2</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="71"/>
        <source>遥信</source>
        <translation>遥信</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="71"/>
        <source>遥测</source>
        <translation>遥测</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="71"/>
        <source>遥控</source>
        <translation>遥控</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="71"/>
        <source>遥调</source>
        <translation>遥调</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="104"/>
        <source>选择 IEC 61850 工程模型</source>
        <translation>选择 IEC 61850 工程模型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="105"/>
        <source>SCL 模型 (*.scd *.icd *.cid)</source>
        <translation>SCL 模型 (*.scd *.icd *.cid)</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="105"/>
        <source>所有文件 (*)</source>
        <translation>所有文件 (*)</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="135"/>
        <source>报告订阅  %1</source>
        <translation>报告订阅  %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="158"/>
        <source>%1 完整模型</source>
        <translation>%1 完整模型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="165"/>
        <source>按 LD / LN / DO / DA 查看协议层级；主工作区仍以 IED 的四遥信息为中心。</source>
        <translation>按 LD / LN / DO / DA 查看协议层级；主工作区仍以 IED 的四遥信息为中心。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="175"/>
        <source>搜索 LD / LN / DO / DA…</source>
        <translation>搜索 LD / LN / DO / DA…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="189"/>
        <source>确认执行遥控</source>
        <translation>确认执行遥控</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="213"/>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="243"/>
        <source>参数</source>
        <translation>参数</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="214"/>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="244"/>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="987"/>
        <source>值</source>
        <translation>值</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="47"/>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="63"/>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="815"/>
        <source>控制对象</source>
        <translation>控制对象</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="48"/>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="247"/>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="503"/>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="856"/>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="992"/>
        <source>描述</source>
        <translation>描述</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="65"/>
        <source>控制值</source>
        <translation>控制值</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="204"/>
        <source>将通过 IEC 61850 Control 服务按下列参数执行遥控。</source>
        <translation>将通过 IEC 61850 Control 服务按下列参数执行遥控。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="205"/>
        <source>当前选择无法生成遥控命令，请返回修改控制对象或控制值类型。</source>
        <translation>当前选择无法生成遥控命令，请返回修改控制对象或控制值类型。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="647"/>
        <source>自动刷新在上方工具条中开关，周期固定 1 秒</source>
        <translation>自动刷新在上方工具条中开关，周期固定 1 秒</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="845"/>
        <source>分闸 off</source>
        <translation>分闸 off</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="66"/>
        <source>控制模式</source>
        <translation>控制模式</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="229"/>
        <source>确认执行遥调</source>
        <translation>确认执行遥调</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="236"/>
        <source>将向所选遥调点写入新设定值，并在成功后回读确认。</source>
        <translation>将向所选遥调点写入新设定值，并在成功后回读确认。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="246"/>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="952"/>
        <source>遥调对象</source>
        <translation>遥调对象</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="248"/>
        <source>设点值</source>
        <translation>设点值</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="249"/>
        <source>写入约束</source>
        <translation>写入约束</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="269"/>
        <source>远端 IED</source>
        <translation>远端 IED</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="288"/>
        <source>端口</source>
        <translation>端口</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="298"/>
        <source>本地网卡</source>
        <translation>本地网卡</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="321"/>
        <source>加载工程模型…</source>
        <translation>加载工程模型…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="346"/>
        <source>%1 · 已关联</source>
        <translation>%1 · 已关联</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="354"/>
        <source>模型对象</source>
        <translation>模型对象</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="355"/>
        <source>IED</source>
        <translation>IED</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="359"/>
        <source>断开连接</source>
        <translation>断开连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="360"/>
        <source>取消连接</source>
        <translation>取消连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="360"/>
        <source>连接 IED</source>
        <translation>连接 IED</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="433"/>
        <source>IED 列表</source>
        <translation>IED 列表</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="434"/>
        <source>%1 个</source>
        <translation>%1 个</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="435"/>
        <source>尚未加载 SCD / ICD / CID</source>
        <translation>尚未加载 SCD / ICD / CID</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="447"/>
        <source>搜索 IED 名称或描述…</source>
        <translation>搜索 IED 名称或描述…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="448"/>
        <source>加载模型后在这里选择要连接的 IED</source>
        <translation>加载模型后在这里选择要连接的 IED</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="449"/>
        <source>没有匹配的 IED</source>
        <translation>没有匹配的 IED</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="450"/>
        <source>已选择 %1</source>
        <translation>已选择 %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="451"/>
        <source>查看完整模型</source>
        <translation>查看完整模型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="487"/>
        <source>%1 · 遥信数据  ·  %2 项</source>
        <translation>%1 · 遥信数据  ·  %2 项</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="488"/>
        <source>%1 · 遥测数据  ·  %2 项</source>
        <translation>%1 · 遥测数据  ·  %2 项</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="503"/>
        <source>对象引用</source>
        <translation>对象引用</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="503"/>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="855"/>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="969"/>
        <source>当前值</source>
        <translation>当前值</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="508"/>
        <source>过滤</source>
        <translation>过滤</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="509"/>
        <source>按%1过滤</source>
        <translation>按%1过滤</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="894"/>
        <source>命令顺序（静态说明）</source>
        <translation>命令顺序（静态说明）</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="897"/>
        <source>由设备控制模型决定是否需要</source>
        <translation>由设备控制模型决定是否需要</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="898"/>
        <source>互锁检查随命令发送</source>
        <translation>互锁检查随命令发送</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="899"/>
        <source>结果确认</source>
        <translation>结果确认</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="899"/>
        <source>按状态点值或报告人工确认</source>
        <translation>按状态点值或报告人工确认</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="1026"/>
        <source>写入顺序（静态说明）</source>
        <translation>写入顺序（静态说明）</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="1029"/>
        <source>值类型校验</source>
        <translation>值类型校验</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="1029"/>
        <source>必须与 SCL 基本类型一致</source>
        <translation>必须与 SCL 基本类型一致</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="1031"/>
        <source>写入成功后自动回读该点</source>
        <translation>写入成功后自动回读该点</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="579"/>
        <source>读取所选</source>
        <translation>读取所选</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="503"/>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="638"/>
        <source>读取状态</source>
        <translation>读取状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="503"/>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="639"/>
        <source>本地接收时间</source>
        <translation>本地接收时间</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="587"/>
        <source>批量读取</source>
        <translation>批量读取</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="599"/>
        <source>自动刷新 · 1 s</source>
        <translation>自动刷新 · 1 s</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="601"/>
        <source>共 %1 项</source>
        <translation>共 %1 项</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="617"/>
        <source>对象详情</source>
        <translation>对象详情</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="653"/>
        <source>立即读取</source>
        <translation>立即读取</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="670"/>
        <source>遥信与遥测保持只读；遥控、遥调操作在对应分类内完成并二次确认。</source>
        <translation>遥信与遥测保持只读；遥控、遥调操作在对应分类内完成并二次确认。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="692"/>
        <source>%1 · 报告控制块  ·  %2 项</source>
        <translation>%1 · 报告控制块  ·  %2 项</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="699"/>
        <source>启用所选</source>
        <translation>启用所选</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="713"/>
        <source>RCB 对象引用</source>
        <translation>RCB 对象引用</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="713"/>
        <source>类型</source>
        <translation>类型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="713"/>
        <source>数据集</source>
        <translation>数据集</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="713"/>
        <source>触发选项</source>
        <translation>触发选项</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="713"/>
        <source>状态</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="713"/>
        <source>最后报告</source>
        <translation>最后报告</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="775"/>
        <source>选中 %1 · %2</source>
        <translation>选中 %1 · %2</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="776"/>
        <source>当前 IED 没有报告控制块</source>
        <translation>当前 IED 没有报告控制块</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="783"/>
        <source>取消订阅</source>
        <translation>取消订阅</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="783"/>
        <source>启用订阅</source>
        <translation>启用订阅</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="791"/>
        <source>完整性扫描 GI</source>
        <translation>完整性扫描 GI</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="832"/>
        <source>控制值类型</source>
        <translation>控制值类型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="836"/>
        <source>自动（按 SCL）</source>
        <translation>自动（按 SCL）</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="836"/>
        <source>DPC 双点</source>
        <translation>DPC 双点</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="841"/>
        <source>期望终态</source>
        <translation>期望终态</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="845"/>
        <source>合闸 on</source>
        <translation>合闸 on</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="852"/>
        <source>互锁与状态检查</source>
        <translation>互锁与状态检查</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="853"/>
        <source>结果</source>
        <translation>结果</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="857"/>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="990"/>
        <source>公共数据类</source>
        <translation>公共数据类</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="858"/>
        <source>互锁检查</source>
        <translation>互锁检查</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="858"/>
        <source>随命令请求</source>
        <translation>随命令请求</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="859"/>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="993"/>
        <source>连接状态</source>
        <translation>连接状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="867"/>
        <source>仅选择 Select</source>
        <translation>仅选择 Select</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="877"/>
        <source>选择并执行</source>
        <translation>选择并执行</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="897"/>
        <source>Select 选择</source>
        <translation>Select 选择</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="898"/>
        <source>Operate 执行</source>
        <translation>Operate 执行</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="924"/>
        <source>安全提示</source>
        <translation>安全提示</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="927"/>
        <source>默认启用二次确认，不提供连续控制；互锁检查随 Control 命令发送，最终动作结果仍应通过状态点或报告确认。</source>
        <translation>默认启用二次确认，不提供连续控制；互锁检查随 Control 命令发送，最终动作结果仍应通过状态点或报告确认。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="974"/>
        <source>目标设点</source>
        <translation>目标设点</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="986"/>
        <source>约束与属性</source>
        <translation>约束与属性</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="989"/>
        <source>功能约束</source>
        <translation>功能约束</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="991"/>
        <source>基本类型</source>
        <translation>基本类型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="1001"/>
        <source>写入前将校验范围、权限和设备控制模型</source>
        <translation>写入前将校验范围、权限和设备控制模型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="1007"/>
        <source>写入设点</source>
        <translation>写入设点</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="1030"/>
        <source>SetPoint 写入</source>
        <translation>SetPoint 写入</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="1030"/>
        <source>由设备控制模型决定是否接受</source>
        <translation>由设备控制模型决定是否接受</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="1031"/>
        <source>回读验证</source>
        <translation>回读验证</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="1056"/>
        <source>操作原则</source>
        <translation>操作原则</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="1059"/>
        <source>遥调与遥控分开呈现，避免把连续量设点误认为开关量操作；每次写入都保留确认和回读。</source>
        <translation>遥调与遥控分开呈现，避免把连续量设点误认为开关量操作；每次写入都保留确认和回读。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="254"/>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="257"/>
        <source>展开详情</source>
        <translation>展开详情</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="924"/>
        <location filename="../../modules/iec61850/client/Iec61850ClientPage.qml" line="927"/>
        <source>收起详情</source>
        <translation>收起详情</translation>
    </message>
</context>
<context>
    <name>Iec61850ClientReportModel</name>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientmodels.cpp" line="23"/>
        <source>已订阅</source>
        <translation>已订阅</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientmodels.cpp" line="23"/>
        <source>未订阅</source>
        <translation>未订阅</translation>
    </message>
</context>
<context>
    <name>Iec61850EngineeringGuideDialog</name>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="15"/>
        <source>IEC61850 文档中心</source>
        <translation>IEC61850 文档中心</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="23"/>
        <source>入门与工作模式</source>
        <translation>入门与工作模式</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="24"/>
        <source>选择适合当前任务的工作模式。</source>
        <translation>选择适合当前任务的工作模式。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="26"/>
        <source>客户端调试</source>
        <translation>客户端调试</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="26"/>
        <source>加载 SCD、ICD 或 CID 工程后连接远端 IED，查看点位、读取数据、执行控制和订阅报告。没有工程文件时也可以直接连接并浏览在线模型。</source>
        <translation>加载 SCD、ICD 或 CID 工程后连接远端 IED，查看点位、读取数据、执行控制和订阅报告。没有工程文件时也可以直接连接并浏览在线模型。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="27"/>
        <source>模拟服务端</source>
        <translation>模拟服务端</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="27"/>
        <source>加载工程模型，在本机模拟模型中的 IED。首次进入时选择模型文件；再次进入会尝试加载上次成功打开的文件，但不会自动启动服务或修改网络配置。</source>
        <translation>加载工程模型，在本机模拟模型中的 IED。首次进入时选择模型文件；再次进入会尝试加载上次成功打开的文件，但不会自动启动服务或修改网络配置。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="28"/>
        <source>文件查看</source>
        <translation>文件查看</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="28"/>
        <source>无需连接设备即可浏览和校验 SCD、ICD、CID 和 SSD 文件。</source>
        <translation>无需连接设备即可浏览和校验 SCD、ICD、CID 和 SSD 文件。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="32"/>
        <source>客户端连接与多 IED</source>
        <translation>客户端连接与多 IED</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="33"/>
        <source>每个 IED 使用独立会话，切换设备不会断开其他连接。</source>
        <translation>每个 IED 使用独立会话，切换设备不会断开其他连接。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="35"/>
        <source>连接工程中的 IED</source>
        <translation>连接工程中的 IED</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="35"/>
        <source>导入工程后，在左侧 IED 列表选择设备，再点击上方“连接 IED”。需要时选择工程中的访问点和 A/B 网地址；端口和本地网卡可在连接设置中调整，默认端口为 102。</source>
        <translation>导入工程后，在左侧 IED 列表选择设备，再点击上方“连接 IED”。需要时选择工程中的访问点和 A/B 网地址；端口和本地网卡可在连接设置中调整，默认端口为 102。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="36"/>
        <source>切换与连接数量</source>
        <translation>切换与连接数量</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="36"/>
        <source>点击另一个 IED 可切换显示，再通过上方按钮连接该设备。最多同时连接或正在连接 10 个 IED；各会话的点值、报告和日志独立保留。控制或预置未结束时不能切换，更换工程前须断开所有会话。</source>
        <translation>点击另一个 IED 可切换显示，再通过上方按钮连接该设备。最多同时连接或正在连接 10 个 IED；各会话的点值、报告和日志独立保留。控制或预置未结束时不能切换，更换工程前须断开所有会话。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="37"/>
        <source>在线模型与重连</source>
        <translation>在线模型与重连</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="37"/>
        <source>未加载工程时可直接连接，在线模型缺少的描述和类型不会凭空补全。工程与远端模型不一致或在线核验尚未完成时，写入、控制和报告操作会受限制。断线后需手动重连并重新订阅报告。</source>
        <translation>未加载工程时可直接连接，在线模型缺少的描述和类型不会凭空补全。工程与远端模型不一致或在线核验尚未完成时，写入、控制和报告操作会受限制。断线后需手动重连并重新订阅报告。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="41"/>
        <source>点位读取与品质时标</source>
        <translation>点位读取与品质时标</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="42"/>
        <source>区分装置提供的数据与本工具的读取结果。</source>
        <translation>区分装置提供的数据与本工具的读取结果。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="44"/>
        <source>读取和自动刷新</source>
        <translation>读取和自动刷新</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="44"/>
        <source>选择遥信或遥测点可查看对象详情并立即读取；也可批量读取当前分类的可见点。自动刷新按固定 1 秒周期尝试，忙碌时跳过；单轮最多读取 512 点，较大的点表会分轮继续读取。</source>
        <translation>选择遥信或遥测点可查看对象详情并立即读取；也可批量读取当前分类的可见点。自动刷新按固定 1 秒周期尝试，忙碌时跳过；单轮最多读取 512 点，较大的点表会分轮继续读取。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="45"/>
        <source>装置品质与装置时标</source>
        <translation>装置品质与装置时标</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="45"/>
        <source>装置品质和装置时标来自装置自身的 q、t；本机读取结果与本地接收时间仅表示本工具是否读取成功以及收到数据的时间。模型未声明 q 或 t 时，对应信息显示“—”，不会推断品质或时标。</source>
        <translation>装置品质和装置时标来自装置自身的 q、t；本机读取结果与本地接收时间仅表示本工具是否读取成功以及收到数据的时间。模型未声明 q 或 t 时，对应信息显示“—”，不会推断品质或时标。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="46"/>
        <source>读取速度与显示</source>
        <translation>读取速度与显示</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="46"/>
        <source>工程模型声明 q 或 t 时，读取点值后会追加相应请求，因此大点表的实际刷新周期可能变长。可以通过表头筛选缩小范围；对象详情可收起，需要时双击点表行，或点击遥信、遥测页签右侧的箭头图标恢复。</source>
        <translation>工程模型声明 q 或 t 时，读取点值后会追加相应请求，因此大点表的实际刷新周期可能变长。可以通过表头筛选缩小范围；对象详情可收起，需要时双击点表行，或点击遥信、遥测页签右侧的箭头图标恢复。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="50"/>
        <source>服务端模型与模拟</source>
        <translation>服务端模型与模拟</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="51"/>
        <source>选择工程模型并配置本机网络后启动模拟服务。</source>
        <translation>选择工程模型并配置本机网络后启动模拟服务。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="53"/>
        <source>启动服务</source>
        <translation>启动服务</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="53"/>
        <source>选择 SCD、ICD 或 CID 文件后，在 IED 列表查看模型。启动时选择承载网卡和工程中的 MMS 服务地址，确认网络配置后启动；没有 Communication 服务地址的模型无法启动。</source>
        <translation>选择 SCD、ICD 或 CID 文件后，在 IED 列表查看模型。启动时选择承载网卡和工程中的 MMS 服务地址，确认网络配置后启动；没有 Communication 服务地址的模型无法启动。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="54"/>
        <source>网络地址</source>
        <translation>网络地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="54"/>
        <source>程序按所选地址配置辅助 IP，不修改网卡原有主地址、DHCP、网关或 DNS。可在启动配置中设置每个 IED / AccessPoint 的连接上限及停止时是否清理本次添加的辅助地址。</source>
        <translation>程序按所选地址配置辅助 IP，不修改网卡原有主地址、DHCP、网关或 DNS。可在启动配置中设置每个 IED / AccessPoint 的连接上限及停止时是否清理本次添加的辅助地址。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="55"/>
        <source>点位模拟</source>
        <translation>点位模拟</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="55"/>
        <source>单击点位查看对象详情，双击可编辑的遥信、遥测点修改模拟值。服务未启动时修改作为预设，启动后再尝试应用；预设值与实际读取值分别显示。服务运行时可在已启动的 IED 间切换查看。</source>
        <translation>单击点位查看对象详情，双击可编辑的遥信、遥测点修改模拟值。服务未启动时修改作为预设，启动后再尝试应用；预设值与实际读取值分别显示。服务运行时可在已启动的 IED 间切换查看。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="59"/>
        <source>报告订阅与状态</source>
        <translation>报告订阅与状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="60"/>
        <source>客户端订阅报告，服务端展示已观察到的会话状态与事件。</source>
        <translation>客户端订阅报告，服务端展示已观察到的会话状态与事件。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="62"/>
        <source>客户端报告</source>
        <translation>客户端报告</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="62"/>
        <source>在客户端打开报告订阅页面，选择报告控制块后订阅或发起总召。报告条目显示成员、值、原因与接收时间；“已订阅”表示本工具的订阅结果，并非对装置 RptEna 的回读。</source>
        <translation>在客户端打开报告订阅页面，选择报告控制块后订阅或发起总召。报告条目显示成员、值、原因与接收时间；“已订阅”表示本工具的订阅结果，并非对装置 RptEna 的回读。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="63"/>
        <source>服务端报告状态</source>
        <translation>服务端报告状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="63"/>
        <source>服务端“报告状态”显示当前 IED 的在线会话和已观察到的报告控制块启停状态。尚未观察到相关事件时显示未知；会话断开或服务停止后，对应状态会清除。</source>
        <translation>服务端“报告状态”显示当前 IED 的在线会话和已观察到的报告控制块启停状态。尚未观察到相关事件时显示未知；会话断开或服务停止后，对应状态会清除。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="64"/>
        <source>报告事件</source>
        <translation>报告事件</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="64"/>
        <source>服务端“报告事件”入口可查看所有 IED 的报告记录。发送记录表示服务端提交了发送，不代表对端已经处理；可结合通信日志排查。</source>
        <translation>服务端“报告事件”入口可查看所有 IED 的报告记录。发送记录表示服务端提交了发送，不代表对端已经处理；可结合通信日志排查。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="68"/>
        <source>工程文件查看</source>
        <translation>工程文件查看</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="69"/>
        <source>离线浏览工程结构、通信地址和校验结果。</source>
        <translation>离线浏览工程结构、通信地址和校验结果。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="71"/>
        <source>浏览模型</source>
        <translation>浏览模型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="71"/>
        <source>选择“文件查看”并打开 SCD、ICD、CID 或 SSD 文件。通过左侧模型树和搜索定位 IED、逻辑设备、逻辑节点与数据对象；选择 IED 可查看访问点和通信 IP 信息。</source>
        <translation>选择“文件查看”并打开 SCD、ICD、CID 或 SSD 文件。通过左侧模型树和搜索定位 IED、逻辑设备、逻辑节点与数据对象；选择 IED 可查看访问点和通信 IP 信息。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="72"/>
        <source>校验与定位</source>
        <translation>校验与定位</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="72"/>
        <source>查看文件校验问题，按提示定位到相应模型内容。文件查看仅用于浏览和校验，不会连接装置或启动模拟服务。</source>
        <translation>查看文件校验问题，按提示定位到相应模型内容。文件查看仅用于浏览和校验，不会连接装置或启动模拟服务。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="76"/>
        <source>协议速查：模型与文件</source>
        <translation>协议速查：模型与文件</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="77"/>
        <source>常用模型层级、对象引用和 SCL 文件。</source>
        <translation>常用模型层级、对象引用和 SCL 文件。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="79"/>
        <source>信息模型</source>
        <translation>信息模型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="79"/>
        <source>IED（智能电子设备）→ LD（逻辑设备）→ LN（逻辑节点）→ DO（数据对象）→ DA（数据属性）。对象引用用于定位具体数据；实际名称与结构以工程文件和装置模型为准。</source>
        <translation>IED（智能电子设备）→ LD（逻辑设备）→ LN（逻辑节点）→ DO（数据对象）→ DA（数据属性）。对象引用用于定位具体数据；实际名称与结构以工程文件和装置模型为准。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="80"/>
        <source>常见逻辑节点</source>
        <translation>常见逻辑节点</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="80"/>
        <source>LLN0：逻辑设备公共信息；XCBR：断路器；MMXU：测量；PTOC：过电流保护。一个装置可包含多个逻辑设备和逻辑节点。</source>
        <translation>LLN0：逻辑设备公共信息；XCBR：断路器；MMXU：测量；PTOC：过电流保护。一个装置可包含多个逻辑设备和逻辑节点。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="81"/>
        <source>SCL 文件</source>
        <translation>SCL 文件</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="81"/>
        <source>SCD：站级系统配置；ICD：IED 能力描述；CID：配置后的 IED 描述；SSD：系统规格描述。文件中的通信地址与数据模型仍需和现场装置核对。</source>
        <translation>SCD：站级系统配置；ICD：IED 能力描述；CID：配置后的 IED 描述；SSD：系统规格描述。文件中的通信地址与数据模型仍需和现场装置核对。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="85"/>
        <source>协议速查：FC 与数据类型</source>
        <translation>协议速查：FC 与数据类型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="86"/>
        <source>功能约束、常见数据类及品质时标。</source>
        <translation>功能约束、常见数据类及品质时标。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="88"/>
        <source>常见功能约束 FC</source>
        <translation>常见功能约束 FC</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="88"/>
        <source>ST：状态信息；MX：测量值；SP：设定值；CF：配置；CO：控制。FC 用于区分数据属性的用途，不表示该属性一定可写。</source>
        <translation>ST：状态信息；MX：测量值；SP：设定值；CF：配置；CO：控制。FC 用于区分数据属性的用途，不表示该属性一定可写。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="89"/>
        <source>常见公共数据类 CDC</source>
        <translation>常见公共数据类 CDC</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="89"/>
        <source>SPS：单点状态；DPS：双点状态；MV：测量值；SPC：单点可控状态；DPC：双点可控状态。具体对象包含哪些属性，以模型定义为准。</source>
        <translation>SPS：单点状态；DPS：双点状态；MV：测量值；SPC：单点可控状态；DPC：双点可控状态。具体对象包含哪些属性，以模型定义为准。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="90"/>
        <source>品质和时标</source>
        <translation>品质和时标</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="90"/>
        <source>q 表示装置提供的品质信息，t 表示装置时标；可结合品质、时钟状态与本机接收时间分析数据。缺少 q 或 t 时，不应推断品质良好或使用本机时间代替装置时标。</source>
        <translation>q 表示装置提供的品质信息，t 表示装置时标；可结合品质、时钟状态与本机接收时间分析数据。缺少 q 或 t 时，不应推断品质良好或使用本机时间代替装置时标。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="94"/>
        <source>协议速查：报告与控制</source>
        <translation>协议速查：报告与控制</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="95"/>
        <source>数据集、报告控制块、触发原因和控制模型。</source>
        <translation>数据集、报告控制块、触发原因和控制模型。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="97"/>
        <source>数据集与报告控制块</source>
        <translation>数据集与报告控制块</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="97"/>
        <source>DataSet 是数据成员集合，RCB（报告控制块）决定报告相关配置。URCB 为无缓冲报告；BRCB 可缓冲事件，但仍受装置配置和缓冲容量限制，不能保证断线期间事件不丢失。</source>
        <translation>DataSet 是数据成员集合，RCB（报告控制块）决定报告相关配置。URCB 为无缓冲报告；BRCB 可缓冲事件，但仍受装置配置和缓冲容量限制，不能保证断线期间事件不丢失。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="98"/>
        <source>常见报告字段</source>
        <translation>常见报告字段</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="98"/>
        <source>RptID：报告标识；DatSet：关联数据集；TrgOps：触发选项；BufTm：缓冲时间；IntgPd：完整性周期；ConfRev：配置版本。常见触发包括数据变化 dchg、品质变化 qchg、数据更新 dupd、周期和 GI（总召）。</source>
        <translation>RptID：报告标识；DatSet：关联数据集；TrgOps：触发选项；BufTm：缓冲时间；IntgPd：完整性周期；ConfRev：配置版本。常见触发包括数据变化 dchg、品质变化 qchg、数据更新 dupd、周期和 GI（总召）。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="99"/>
        <source>控制模型</source>
        <translation>控制模型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="99"/>
        <source>常见控制方式包括直接执行和先选择后执行（SBO）；是否需要增强安全检查取决于装置模型与配置。命令被受理不等于现场设备已动作，应结合状态点或报告确认。</source>
        <translation>常见控制方式包括直接执行和先选择后执行（SBO）；是否需要增强安全检查取决于装置模型与配置。命令被受理不等于现场设备已动作，应结合状态点或报告确认。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="103"/>
        <source>协议速查：通信方式</source>
        <translation>协议速查：通信方式</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="104"/>
        <source>区分 MMS、GOOSE 和采样值通信。</source>
        <translation>区分 MMS、GOOSE 和采样值通信。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="106"/>
        <source>MMS</source>
        <translation>MMS</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="106"/>
        <source>MMS 常用于客户端与服务端之间的模型浏览、读写、控制和报告，通常使用 TCP 102 端口；现场仍应核对装置端口和网络配置。</source>
        <translation>MMS 常用于客户端与服务端之间的模型浏览、读写、控制和报告，通常使用 TCP 102 端口；现场仍应核对装置端口和网络配置。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="107"/>
        <source>GOOSE 与 SV</source>
        <translation>GOOSE 与 SV</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="107"/>
        <source>GOOSE 常用于事件信息发布；SV（采样值）用于发布采样数据。二者是 IEC 61850 中与 MMS 不同的通信方式，本工具当前不提供 GOOSE 或 SV 调试功能。</source>
        <translation>GOOSE 常用于事件信息发布；SV（采样值）用于发布采样数据。二者是 IEC 61850 中与 MMS 不同的通信方式，本工具当前不提供 GOOSE 或 SV 调试功能。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="181"/>
        <source>文档目录</source>
        <translation>文档目录</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="196"/>
        <source>搜索标题和正文</source>
        <translation>搜索标题和正文</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="197"/>
        <source>搜索文档</source>
        <translation>搜索文档</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="204"/>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="206"/>
        <source>清除搜索</source>
        <translation>清除搜索</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="215"/>
        <source>找到 %1 条结果</source>
        <translation>找到 %1 条结果</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850EngineeringGuideDialog.qml" line="216"/>
        <source>没有找到匹配内容</source>
        <translation>没有找到匹配内容</translation>
    </message>
</context>
<context>
    <name>Iec61850IedTree</name>
    <message>
        <location filename="../../modules/iec61850/common/Iec61850IedTree.qml" line="150"/>
        <source>正在连接</source>
        <translation>正在连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/common/Iec61850IedTree.qml" line="151"/>
        <source>已连接</source>
        <translation>已连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/common/Iec61850IedTree.qml" line="152"/>
        <source>%1 个会话</source>
        <translation>%1 个会话</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/common/Iec61850IedTree.qml" line="153"/>
        <source>运行中</source>
        <translation>运行中</translation>
    </message>
</context>
<context>
    <name>Iec61850NavigationTree</name>
    <message>
        <location filename="../../modules/iec61850/common/Iec61850NavigationTree.qml" line="10"/>
        <source>搜索节点…</source>
        <translation>搜索节点…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/common/Iec61850NavigationTree.qml" line="76"/>
        <source>没有匹配的节点</source>
        <translation>没有匹配的节点</translation>
    </message>
</context>
<context>
    <name>Iec61850NetworkAdapterModel</name>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkmodels.cpp" line="27"/>
        <source>已连接 · 无 IPv4</source>
        <translation>已连接 · 无 IPv4</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkmodels.cpp" line="28"/>
        <source>已连接</source>
        <translation>已连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkmodels.cpp" line="29"/>
        <source>未连接</source>
        <translation>未连接</translation>
    </message>
</context>
<context>
    <name>Iec61850NetworkConfigDialog</name>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="21"/>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="44"/>
        <source>启动前网络配置</source>
        <translation>启动前网络配置</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="50"/>
        <source>选择本机承载网卡，并确认要在本机模拟的 IED 服务地址</source>
        <translation>选择本机承载网卡，并确认要在本机模拟的 IED 服务地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="55"/>
        <source>每个 IED 最大连接数</source>
        <translation>每个 IED 最大连接数</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="72"/>
        <source>A 网</source>
        <translation>A 网</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="72"/>
        <source>B 网</source>
        <translation>B 网</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="133"/>
        <source>B 网承载网卡</source>
        <translation>B 网承载网卡</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="133"/>
        <source>A 网承载网卡</source>
        <translation>A 网承载网卡</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="139"/>
        <source>重新扫描</source>
        <translation>重新扫描</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="177"/>
        <source>%1，IPv4 %2，%3</source>
        <translation>%1，IPv4 %2，%3</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="179"/>
        <source>未配置</source>
        <translation>未配置</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="211"/>
        <source>未配置 IPv4</source>
        <translation>未配置 IPv4</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="235"/>
        <source>未发现物理网卡</source>
        <translation>未发现物理网卡</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="254"/>
        <source>本机主 IPv4</source>
        <translation>本机主 IPv4</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="256"/>
        <source>子网掩码</source>
        <translation>子网掩码</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="275"/>
        <source>B 网 IED 服务地址</source>
        <translation>B 网 IED 服务地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="275"/>
        <source>A 网 IED 服务地址</source>
        <translation>A 网 IED 服务地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="281"/>
        <source>全选</source>
        <translation>全选</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="288"/>
        <source>全不选</source>
        <translation>全不选</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="305"/>
        <source>IED</source>
        <translation>IED</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="306"/>
        <source>访问点</source>
        <translation>访问点</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="307"/>
        <source>SCD 服务地址</source>
        <translation>SCD 服务地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="308"/>
        <source>状态</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="360"/>
        <source>已选择 %1 / %2 个服务地址</source>
        <translation>已选择 %1 / %2 个服务地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="365"/>
        <source>将作为 /32 辅助 IP 添加</source>
        <translation>将作为 /32 辅助 IP 添加</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="391"/>
        <source>需要管理员权限；仅添加辅助 IP，不修改现有地址、DHCP、网关或 DNS</source>
        <translation>需要管理员权限；仅添加辅助 IP，不修改现有地址、DHCP、网关或 DNS</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="399"/>
        <source>停止服务时移除本次添加的辅助 IP</source>
        <translation>停止服务时移除本次添加的辅助 IP</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="406"/>
        <source>取消</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850NetworkConfigDialog.qml" line="412"/>
        <source>设置网络并启动服务</source>
        <translation>设置网络并启动服务</translation>
    </message>
</context>
<context>
    <name>Iec61850PointModel</name>
    <message>
        <location filename="../../modules/iec61850/common/iec61850pointmodels.cpp" line="256"/>
        <source>良好</source>
        <translation>良好</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/common/iec61850pointmodels.cpp" line="257"/>
        <source>已失效</source>
        <translation>已失效</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/common/iec61850pointmodels.cpp" line="258"/>
        <location filename="../../modules/iec61850/common/iec61850pointmodels.cpp" line="268"/>
        <source>读取失败</source>
        <translation>读取失败</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/common/iec61850pointmodels.cpp" line="259"/>
        <location filename="../../modules/iec61850/common/iec61850pointmodels.cpp" line="269"/>
        <source>未读取</source>
        <translation>未读取</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/common/iec61850pointmodels.cpp" line="266"/>
        <source>已读取</source>
        <translation>已读取</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/common/iec61850pointmodels.cpp" line="267"/>
        <source>数据陈旧</source>
        <translation>数据陈旧</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/common/iec61850pointmodels.cpp" line="110"/>
        <source>模拟可改</source>
        <translation>模拟可改</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/common/iec61850pointmodels.cpp" line="110"/>
        <source>客户端请求</source>
        <translation>客户端请求</translation>
    </message>
</context>
<context>
    <name>Iec61850PropertyTable</name>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850PropertyTable.qml" line="11"/>
        <source>属性名</source>
        <translation>属性名</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/Iec61850PropertyTable.qml" line="12"/>
        <source>值</source>
        <translation>值</translation>
    </message>
</context>
<context>
    <name>Iec61850ServerController</name>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="130"/>
        <source>IEC 61850 服务端通信</source>
        <translation>IEC 61850 服务端通信</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="166"/>
        <source>%1 个 IED 服务已启动 · 端口 %2</source>
        <translation>%1 个 IED 服务已启动 · 端口 %2</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="168"/>
        <source>%1 已在 %2:%3 启动</source>
        <translation>%1 已在 %2:%3 启动</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="190"/>
        <source>服务已停止，辅助 IP 按设置保留</source>
        <translation>服务已停止，辅助 IP 按设置保留</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="196"/>
        <source>服务已停止</source>
        <translation>服务已停止</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="210"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="224"/>
        <source>连接</source>
        <translation>连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="211"/>
        <source>MMS 会话已建立 · %1</source>
        <translation>MMS 会话已建立 · %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="225"/>
        <source>MMS 会话已断开 · %1</source>
        <translation>MMS 会话已断开 · %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="243"/>
        <source>传输</source>
        <translation>传输</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="251"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="304"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="314"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="324"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="330"/>
        <source>报告</source>
        <translation>报告</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="252"/>
        <source>本批已提交 %1 份报告</source>
        <translation>本批已提交 %1 份报告</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="260"/>
        <source>服务</source>
        <translation>服务</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="288"/>
        <source>写入</source>
        <translation>写入</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="289"/>
        <source>客户端写入 %1/%2 · %3 = %4</source>
        <translation>客户端写入 %1/%2 · %3 = %4</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="305"/>
        <source>报告已提交 · %1</source>
        <translation>报告已提交 · %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="307"/>
        <source>已交给协议发送路径，不代表对端业务已处理。</source>
        <translation>已交给协议发送路径，不代表对端业务已处理。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="315"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="357"/>
        <source>%1 · %2</source>
        <translation>%1 · %2</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="316"/>
        <source>已启用</source>
        <translation>已启用</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="316"/>
        <source>已停用</source>
        <translation>已停用</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="331"/>
        <source>GI 完成 · %1 · %2 项/%3 段 · %4 ms</source>
        <translation>GI 完成 · %1 · %2 项/%3 段 · %4 ms</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="356"/>
        <source>模拟</source>
        <translation>模拟</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="362"/>
        <source>%1：%2</source>
        <translation>%1：%2</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="401"/>
        <source>清理网络中</source>
        <translation>清理网络中</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="401"/>
        <source>配置网络中</source>
        <translation>配置网络中</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="403"/>
        <source>启动中</source>
        <translation>启动中</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="405"/>
        <source>运行中</source>
        <translation>运行中</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="405"/>
        <source>网络中断</source>
        <translation>网络中断</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="406"/>
        <source>停止中</source>
        <translation>停止中</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="407"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="409"/>
        <source>已停止</source>
        <translation>已停止</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="599"/>
        <source>请先停止服务再加载模型</source>
        <translation>请先停止服务再加载模型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="600"/>
        <source>正在加载模型，请稍候</source>
        <translation>正在加载模型，请稍候</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="604"/>
        <source>请选择本地 SCD、ICD 或 CID 文件</source>
        <translation>请选择本地 SCD、ICD 或 CID 文件</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="611"/>
        <source>仅支持 SCD、ICD 和 CID 文件</source>
        <translation>仅支持 SCD、ICD 和 CID 文件</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="616"/>
        <source>正在解析 %1…</source>
        <translation>正在解析 %1…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="693"/>
        <source>已加载 %1 · %2 个 IED</source>
        <translation>已加载 %1 · %2 个 IED</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="694"/>
        <source>模型</source>
        <translation>模型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="704"/>
        <source>当前操作完成后再切换 IED</source>
        <translation>当前操作完成后再切换 IED</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="714"/>
        <source>该 IED 未在本次服务中启动</source>
        <translation>该 IED 未在本次服务中启动</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="721"/>
        <source>已选择 IED：%1</source>
        <translation>已选择 IED：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="729"/>
        <source>请先加载 SCD、ICD 或 CID 模型</source>
        <translation>请先加载 SCD、ICD 或 CID 模型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="730"/>
        <source>当前状态不能配置网络</source>
        <translation>当前状态不能配置网络</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="734"/>
        <source>模型的 Communication 节中没有可用的 MMS IED 地址</source>
        <translation>模型的 Communication 节中没有可用的 MMS IED 地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="739"/>
        <source>未发现可用的物理网卡</source>
        <translation>未发现可用的物理网卡</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="743"/>
        <source>请选择承载网卡和要模拟的 IED 地址</source>
        <translation>请选择承载网卡和要模拟的 IED 地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="946"/>
        <source>请输入有效的监听 IP 地址</source>
        <translation>请输入有效的监听 IP 地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="950"/>
        <source>端口必须为 1–65535</source>
        <translation>端口必须为 1–65535</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="969"/>
        <source>请先加载模型并选择 IED</source>
        <translation>请先加载模型并选择 IED</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="989"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1036"/>
        <source>请至少选择一个有服务地址的 IED</source>
        <translation>请至少选择一个有服务地址的 IED</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1018"/>
        <source>当前状态不能启动服务</source>
        <translation>当前状态不能启动服务</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1022"/>
        <source>检测到上次未完成清理的辅助 IP，正在先尝试安全清理；完成后请再次启动。</source>
        <translation>检测到上次未完成清理的辅助 IP，正在先尝试安全清理；完成后请再次启动。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1030"/>
        <source>请选择一张已连接且配置了 IPv4 的物理网卡</source>
        <translation>请选择一张已连接且配置了 IPv4 的物理网卡</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1043"/>
        <source>所选 IED 存在重复服务地址：%1</source>
        <translation>所选 IED 存在重复服务地址：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1053"/>
        <source>Linux 上监听 %1 端口需要 CAP_NET_BIND_SERVICE 或以 root 运行；网络尚未修改。</source>
        <translation>Linux 上监听 %1 端口需要 CAP_NET_BIND_SERVICE 或以 root 运行；网络尚未修改。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1055"/>
        <source>端口 %1 当前不可用：%2；网络尚未修改。</source>
        <translation>端口 %1 当前不可用：%2；网络尚未修改。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1075"/>
        <source>正在申请管理员权限并配置 %1 个 IED 服务地址…</source>
        <translation>正在申请管理员权限并配置 %1 个 IED 服务地址…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1101"/>
        <source>服务已停止，但辅助 IP 清理失败：%1</source>
        <translation>服务已停止，但辅助 IP 清理失败：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1126"/>
        <source>服务已停止，已移除本次添加的辅助 IP</source>
        <translation>服务已停止，已移除本次添加的辅助 IP</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1173"/>
        <source>正在清理本次添加的辅助 IP…</source>
        <translation>正在清理本次添加的辅助 IP…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1254"/>
        <source>请先启动服务再修改模拟值</source>
        <translation>请先启动服务再修改模拟值</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1264"/>
        <source>遥控和遥调值由客户端请求更新</source>
        <translation>遥控和遥调值由客户端请求更新</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1270"/>
        <source>%1 的输入值与 %2 类型不匹配</source>
        <translation>%1 的输入值与 %2 类型不匹配</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1277"/>
        <source>无法提交模拟值更新</source>
        <translation>无法提交模拟值更新</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1349"/>
        <source>承载网卡断开或服务 IP 已丢失，IEC 61850 网络中断</source>
        <translation>承载网卡断开或服务 IP 已丢失，IEC 61850 网络中断</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1350"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1360"/>
        <source>网络</source>
        <translation>网络</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1359"/>
        <source>承载网卡和服务 IP 已恢复</source>
        <translation>承载网卡和服务 IP 已恢复</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1411"/>
        <source>原始报文</source>
        <translation>原始报文</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1412"/>
        <source>%1 · %2 字节</source>
        <translation>%1 · %2 字节</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1412"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1437"/>
        <source>发送</source>
        <translation>发送</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1412"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1437"/>
        <source>接收</source>
        <translation>接收</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1436"/>
        <source>%1 · %2 · %3 字节</source>
        <translation>%1 · %2 · %3 字节</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1449"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="1457"/>
        <source>异常</source>
        <translation>异常</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="565"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="576"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="591"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="823"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="959"/>
        <source>配置保存失败，请检查当前用户的配置写入权限。</source>
        <translation>配置保存失败，请检查当前用户的配置写入权限。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="325"/>
        <source>GI 开始 · %1 · %2 项</source>
        <translation>GI 开始 · %1 · %2 项</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="244"/>
        <source>流量高于监控上限，已省略 %1 条报文预览</source>
        <translation>流量高于监控上限，已省略 %1 条报文预览</translation>
    </message>
</context>
<context>
    <name>Iec61850ServerPage</name>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="15"/>
        <source>遥信数据</source>
        <translation>遥信数据</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="15"/>
        <source>遥测数据</source>
        <translation>遥测数据</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="15"/>
        <source>遥控数据</source>
        <translation>遥控数据</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="15"/>
        <source>遥调数据</source>
        <translation>遥调数据</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="26"/>
        <source>加载 IEC 61850 模型</source>
        <translation>加载 IEC 61850 模型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="28"/>
        <source>SCL 模型 (*.scd *.icd *.cid)</source>
        <translation>SCL 模型 (*.scd *.icd *.cid)</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="28"/>
        <source>所有文件 (*)</source>
        <translation>所有文件 (*)</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="36"/>
        <source>停止 IEC 61850 服务？</source>
        <translation>停止 IEC 61850 服务？</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="41"/>
        <source>将断开 %1 个客户端，并移除本次添加的辅助 IP；可能再次请求管理员权限。当前模型和模拟值表将保留。</source>
        <translation>将断开 %1 个客户端，并移除本次添加的辅助 IP；可能再次请求管理员权限。当前模型和模拟值表将保留。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="42"/>
        <source>将断开 %1 个客户端；本次添加的辅助 IP 将保留。当前模型和模拟值表将保留。</source>
        <translation>将断开 %1 个客户端；本次添加的辅助 IP 将保留。当前模型和模拟值表将保留。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="53"/>
        <source>IEC 61850 操作失败</source>
        <translation>IEC 61850 操作失败</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="324"/>
        <source>访问点</source>
        <translation>访问点</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="324"/>
        <source>读取状态</source>
        <translation>读取状态</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="324"/>
        <source>观测时间</source>
        <translation>观测时间</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="329"/>
        <source>过滤</source>
        <translation>过滤</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="330"/>
        <source>按%1过滤</source>
        <translation>按%1过滤</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="179"/>
        <source>%1 · %2 个连接</source>
        <translation>%1 · %2 个连接</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="139"/>
        <source>正在解析…</source>
        <translation>正在解析…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="139"/>
        <source>加载模型</source>
        <translation>加载模型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="146"/>
        <source>当前 IED</source>
        <translation>当前 IED</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="149"/>
        <source>未选择</source>
        <translation>未选择</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="188"/>
        <source>服务地址</source>
        <translation>服务地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="190"/>
        <source>由 SCD 与网卡映射决定</source>
        <translation>由 SCD 与网卡映射决定</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="194"/>
        <source>端口</source>
        <translation>端口</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="206"/>
        <source>停止服务</source>
        <translation>停止服务</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="206"/>
        <source>启动服务</source>
        <translation>启动服务</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="251"/>
        <source>%1 个</source>
        <translation>%1 个</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="263"/>
        <source>搜索 IED 名称或描述…</source>
        <translation>搜索 IED 名称或描述…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="252"/>
        <source>尚未加载 SCD / ICD / CID</source>
        <translation>尚未加载 SCD / ICD / CID</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="265"/>
        <source>没有匹配的 IED</source>
        <translation>没有匹配的 IED</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="264"/>
        <source>加载模型后在这里选择要模拟的 IED</source>
        <translation>加载模型后在这里选择要模拟的 IED</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="69"/>
        <source>%1 完整模型</source>
        <translation>%1 完整模型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="76"/>
        <source>按 LD / LN / DO / DA 查看协议层级；主工作区仍以 IED 的四遥信息为中心。</source>
        <translation>按 LD / LN / DO / DA 查看协议层级；主工作区仍以 IED 的四遥信息为中心。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="86"/>
        <source>搜索 LD / LN / DO / DA…</source>
        <translation>搜索 LD / LN / DO / DA…</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="267"/>
        <source>已选择 %1</source>
        <translation>已选择 %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="267"/>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="295"/>
        <source>未选择 IED</source>
        <translation>未选择 IED</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="268"/>
        <source>查看完整模型</source>
        <translation>查看完整模型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="294"/>
        <source>%1 · %2 · %3 项</source>
        <translation>%1 · %2 · %3 项</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="306"/>
        <source>双击当前值可修改模拟值</source>
        <translation>双击当前值可修改模拟值</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="307"/>
        <source>值由 MMS 客户端请求更新</source>
        <translation>值由 MMS 客户端请求更新</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="324"/>
        <source>名称</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="324"/>
        <source>引用路径</source>
        <translation>引用路径</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="324"/>
        <source>数据类型</source>
        <translation>数据类型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="324"/>
        <source>当前值</source>
        <translation>当前值</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="324"/>
        <source>属性</source>
        <translation>属性</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="369"/>
        <source>%1，%2，当前值 %3</source>
        <translation>%1，%2，当前值 %3</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="474"/>
        <source>请先加载 SCD、ICD 或 CID 模型</source>
        <translation>请先加载 SCD、ICD 或 CID 模型</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="475"/>
        <source>当前 IED 中没有可归类的四遥数据</source>
        <translation>当前 IED 中没有可归类的四遥数据</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="475"/>
        <source>当前分类或搜索条件下没有数据</source>
        <translation>当前分类或搜索条件下没有数据</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="488"/>
        <source>显示 %1 / %2 项 · %3</source>
        <translation>显示 %1 / %2 项 · %3</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="489"/>
        <source>本地修改为模拟值</source>
        <translation>本地修改为模拟值</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="489"/>
        <source>由 MMS 客户端请求更新</source>
        <translation>由 MMS 客户端请求更新</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="494"/>
        <source>Enter 确认 · Esc 取消</source>
        <translation>Enter 确认 · Esc 取消</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="14"/>
        <source>遥信</source>
        <translation>遥信</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="14"/>
        <source>遥测</source>
        <translation>遥测</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="14"/>
        <source>遥控</source>
        <translation>遥控</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="14"/>
        <source>遥调</source>
        <translation>遥调</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/Iec61850ServerPage.qml" line="250"/>
        <source>IED 列表</source>
        <translation>IED 列表</translation>
    </message>
</context>
<context>
    <name>Iec61850ServiceAddressModel</name>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkmodels.cpp" line="84"/>
        <source>未配置</source>
        <translation>未配置</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkmodels.cpp" line="87"/>
        <source>缺少地址</source>
        <translation>缺少地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkmodels.cpp" line="87"/>
        <source>待配置</source>
        <translation>待配置</translation>
    </message>
</context>
<context>
    <name>Iec61850Workspace</name>
    <message>
        <location filename="../../modules/iec61850/Iec61850Workspace.qml" line="38"/>
        <source>IEC 61850 communication log analysis</source>
        <translation>IEC 61850 通信日志分析</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/Iec61850Workspace.qml" line="39"/>
        <source>Offline log import and frame analysis are not available yet</source>
        <translation>离线日志导入与报文分析功能尚未接入</translation>
    </message>
</context>
<context>
    <name>Main</name>
    <message>
        <location filename="../../qml/Main.qml" line="16"/>
        <source>PowerCommTools</source>
        <translation>PowerCommTools</translation>
    </message>
    <message>
        <location filename="../../qml/Main.qml" line="115"/>
        <location filename="../../qml/Main.qml" line="118"/>
        <source>查看 IEC104 文档</source>
        <translation>查看 IEC104 文档</translation>
    </message>
    <message>
        <location filename="../../app/powercomm104/Main.qml" line="11"/>
        <source>选择本次要使用的 IEC 60870-5-104 端</source>
        <translation>选择本次要使用的 IEC 60870-5-104 端</translation>
    </message>
    <message>
        <location filename="../../app/powercomm104/Main.qml" line="15"/>
        <location filename="../../app/powercomm61850/Main.qml" line="13"/>
        <source>客户端调试</source>
        <translation>客户端调试</translation>
    </message>
    <message>
        <location filename="../../app/powercomm104/Main.qml" line="16"/>
        <source>连接远端 104 服务端，读取点表、收发报文并执行控制</source>
        <translation>连接远端 104 服务端，读取点表、收发报文并执行控制</translation>
    </message>
    <message>
        <location filename="../../app/powercomm104/Main.qml" line="18"/>
        <location filename="../../app/powercomm61850/Main.qml" line="16"/>
        <source>进入客户端</source>
        <translation>进入客户端</translation>
    </message>
    <message>
        <location filename="../../app/powercomm104/Main.qml" line="20"/>
        <source>连接远端 104 服务端</source>
        <translation>连接远端 104 服务端</translation>
    </message>
    <message>
        <location filename="../../app/powercomm104/Main.qml" line="21"/>
        <source>读取点表并实时监视数据</source>
        <translation>读取点表并实时监视数据</translation>
    </message>
    <message>
        <location filename="../../app/powercomm104/Main.qml" line="22"/>
        <source>发送控制命令并查看响应</source>
        <translation>发送控制命令并查看响应</translation>
    </message>
    <message>
        <location filename="../../app/powercomm104/Main.qml" line="27"/>
        <location filename="../../app/powercomm61850/Main.qml" line="25"/>
        <source>模拟服务端</source>
        <translation>模拟服务端</translation>
    </message>
    <message>
        <location filename="../../app/powercomm104/Main.qml" line="28"/>
        <source>本机监听 2404 端口，维护模拟点表并响应客户端</source>
        <translation>本机监听 2404 端口，维护模拟点表并响应客户端</translation>
    </message>
    <message>
        <location filename="../../app/powercomm104/Main.qml" line="30"/>
        <location filename="../../app/powercomm61850/Main.qml" line="28"/>
        <source>进入服务端</source>
        <translation>进入服务端</translation>
    </message>
    <message>
        <location filename="../../app/powercomm104/Main.qml" line="32"/>
        <source>本机监听 2404 端口</source>
        <translation>本机监听 2404 端口</translation>
    </message>
    <message>
        <location filename="../../app/powercomm104/Main.qml" line="33"/>
        <source>维护模拟点表与实时值</source>
        <translation>维护模拟点表与实时值</translation>
    </message>
    <message>
        <location filename="../../app/powercomm104/Main.qml" line="34"/>
        <source>响应读取、控制与总召请求</source>
        <translation>响应读取、控制与总召请求</translation>
    </message>
    <message>
        <location filename="../../app/powercomm61850/Main.qml" line="9"/>
        <source>选择本次要使用的 IEC 61850 工作端</source>
        <translation>选择本次要使用的 IEC 61850 工作端</translation>
    </message>
    <message>
        <location filename="../../app/powercomm61850/Main.qml" line="14"/>
        <source>加载工程模型，连接远端 IED 并读取、控制数据对象</source>
        <translation>加载工程模型，连接远端 IED 并读取、控制数据对象</translation>
    </message>
    <message>
        <location filename="../../app/powercomm61850/Main.qml" line="18"/>
        <source>浏览 IED 与逻辑节点模型</source>
        <translation>浏览 IED 与逻辑节点模型</translation>
    </message>
    <message>
        <location filename="../../app/powercomm61850/Main.qml" line="19"/>
        <source>读取遥信、遥测与报告</source>
        <translation>读取遥信、遥测与报告</translation>
    </message>
    <message>
        <location filename="../../app/powercomm61850/Main.qml" line="20"/>
        <source>执行遥控、遥调操作</source>
        <translation>执行遥控、遥调操作</translation>
    </message>
    <message>
        <location filename="../../app/powercomm61850/Main.qml" line="26"/>
        <source>加载 SCD/ICD/CID 模型，在本机模拟 IED 服务</source>
        <translation>加载 SCD/ICD/CID 模型，在本机模拟 IED 服务</translation>
    </message>
    <message>
        <location filename="../../app/powercomm61850/Main.qml" line="30"/>
        <source>选择模型中的目标 IED</source>
        <translation>选择模型中的目标 IED</translation>
    </message>
    <message>
        <location filename="../../app/powercomm61850/Main.qml" line="31"/>
        <source>配置 MMS 服务地址</source>
        <translation>配置 MMS 服务地址</translation>
    </message>
    <message>
        <location filename="../../app/powercomm61850/Main.qml" line="32"/>
        <source>维护模拟值并响应客户端</source>
        <translation>维护模拟值并响应客户端</translation>
    </message>
    <message>
        <location filename="../../app/powercommmodbus/Main.qml" line="9"/>
        <source>选择本次要使用的 Modbus 调试方式</source>
        <translation>选择本次要使用的 Modbus 调试方式</translation>
    </message>
    <message>
        <location filename="../../app/powercommmodbus/Main.qml" line="13"/>
        <source>TCP 原型调试</source>
        <translation>TCP 原型调试</translation>
    </message>
    <message>
        <location filename="../../app/powercommmodbus/Main.qml" line="14"/>
        <source>使用确定性 MBAP/PDU 与模拟响应验证请求参数和展示流程</source>
        <translation>使用确定性 MBAP/PDU 与模拟响应验证请求参数和展示流程</translation>
    </message>
    <message>
        <location filename="../../app/powercommmodbus/Main.qml" line="16"/>
        <source>进入 TCP 调试</source>
        <translation>进入 TCP 调试</translation>
    </message>
    <message>
        <location filename="../../app/powercommmodbus/Main.qml" line="18"/>
        <source>编辑常用读写请求</source>
        <translation>编辑常用读写请求</translation>
    </message>
    <message>
        <location filename="../../app/powercommmodbus/Main.qml" line="19"/>
        <source>检查 MBAP/PDU 原始字节</source>
        <translation>检查 MBAP/PDU 原始字节</translation>
    </message>
    <message>
        <location filename="../../app/powercommmodbus/Main.qml" line="20"/>
        <source>使用隔离的模拟响应数据</source>
        <translation>使用隔离的模拟响应数据</translation>
    </message>
    <message>
        <location filename="../../app/powercommmodbus/Main.qml" line="25"/>
        <source>RTU 主站调试</source>
        <translation>RTU 主站调试</translation>
    </message>
    <message>
        <location filename="../../app/powercommmodbus/Main.qml" line="26"/>
        <source>通过真实串口发送 RTU 请求，解析响应与 CRC 校验结果</source>
        <translation>通过真实串口发送 RTU 请求，解析响应与 CRC 校验结果</translation>
    </message>
    <message>
        <location filename="../../app/powercommmodbus/Main.qml" line="28"/>
        <source>进入 RTU 调试</source>
        <translation>进入 RTU 调试</translation>
    </message>
    <message>
        <location filename="../../app/powercommmodbus/Main.qml" line="30"/>
        <source>配置串口与帧格式</source>
        <translation>配置串口与帧格式</translation>
    </message>
    <message>
        <location filename="../../app/powercommmodbus/Main.qml" line="31"/>
        <source>发送 03、04、06、10 请求</source>
        <translation>发送 03、04、06、10 请求</translation>
    </message>
    <message>
        <location filename="../../app/powercommmodbus/Main.qml" line="32"/>
        <source>查看重组帧与通信日志</source>
        <translation>查看重组帧与通信日志</translation>
    </message>
</context>
<context>
    <name>ModbusRtuController</name>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="41"/>
        <source>03 读保持寄存器</source>
        <translation>03 读保持寄存器</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="44"/>
        <source>04 读输入寄存器</source>
        <translation>04 读输入寄存器</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="47"/>
        <source>06 写单个寄存器</source>
        <translation>06 写单个寄存器</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="49"/>
        <source>10 写多个寄存器</source>
        <translation>10 写多个寄存器</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="124"/>
        <source>协议地址 %1</source>
        <translation>协议地址 %1</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="128"/>
        <source>%1（从 30001 起）</source>
        <translation>%1（从 30001 起）</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="132"/>
        <source>%1（从 40001 起）</source>
        <translation>%1（从 40001 起）</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="135"/>
        <source>%1（协议地址）</source>
        <translation>%1（协议地址）</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="188"/>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="523"/>
        <source>FC%1 · %2 · %3 个</source>
        <translation>FC%1 · %2 · %3 个</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="225"/>
        <source>串口错误：%1</source>
        <translation>串口错误：%1</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="239"/>
        <source>等待从站响应超时</source>
        <translation>等待从站响应超时</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="260"/>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="752"/>
        <source>未发现串口，请连接设备后刷新</source>
        <translation>未发现串口，请连接设备后刷新</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="261"/>
        <source>串口未连接</source>
        <translation>串口未连接</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="270"/>
        <source>未选择串口</source>
        <translation>未选择串口</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="277"/>
        <source>线电压 A</source>
        <translation>线电压 A</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="278"/>
        <source>线电压 B</source>
        <translation>线电压 B</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="279"/>
        <source>线电压 C</source>
        <translation>线电压 C</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="280"/>
        <source>相电压 A</source>
        <translation>相电压 A</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="281"/>
        <source>相电压 B</source>
        <translation>相电压 B</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="282"/>
        <source>相电压 C</source>
        <translation>相电压 C</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="283"/>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="287"/>
        <source>频率</source>
        <translation>频率</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="284"/>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="288"/>
        <source>功率因数</source>
        <translation>功率因数</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="289"/>
        <source>有功功率</source>
        <translation>有功功率</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="290"/>
        <source>无功功率</source>
        <translation>无功功率</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="293"/>
        <source>控制输出</source>
        <translation>控制输出</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="296"/>
        <source>运行状态字</source>
        <translation>运行状态字</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="300"/>
        <source>读取三相电压</source>
        <translation>读取三相电压</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="303"/>
        <source>读取频率与功率因数</source>
        <translation>读取频率与功率因数</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="306"/>
        <source>写入控制字</source>
        <translation>写入控制字</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="309"/>
        <source>自定义请求</source>
        <translation>自定义请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="329"/>
        <source>等待响应期间不能切换请求</source>
        <translation>等待响应期间不能切换请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="341"/>
        <source>请求已切换，尚未读取</source>
        <translation>请求已切换，尚未读取</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="342"/>
        <source>串口未连接，尚未读取</source>
        <translation>串口未连接，尚未读取</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="357"/>
        <source>串口已断开</source>
        <translation>串口已断开</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="358"/>
        <source>串口 %1 已断开</source>
        <translation>串口 %1 已断开</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="366"/>
        <source>未发现可用串口，请连接设备后刷新</source>
        <translation>未发现可用串口，请连接设备后刷新</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="382"/>
        <source>串口已连接，可发送请求</source>
        <translation>串口已连接，可发送请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="383"/>
        <source>串口 %1 已连接</source>
        <translation>串口 %1 已连接</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="414"/>
        <source>从站地址必须为 1..247</source>
        <translation>从站地址必须为 1..247</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="422"/>
        <source>仅支持功能码 03、04、06 和 10</source>
        <translation>仅支持功能码 03、04、06 和 10</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="429"/>
        <source>起始地址无效，可输入 0..65535 或 40001 起的寄存器地址</source>
        <translation>起始地址无效，可输入 0..65535 或 40001 起的寄存器地址</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="452"/>
        <source>写入值“%1”无效，允许 0..65535 或 0x 十六进制</source>
        <translation>写入值“%1”无效，允许 0..65535 或 0x 十六进制</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="491"/>
        <source>等待响应期间不能修改请求</source>
        <translation>等待响应期间不能修改请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="508"/>
        <source>寄存器</source>
        <translation>寄存器</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="534"/>
        <source>请求参数已更新，帧长 %1 字节</source>
        <translation>请求参数已更新，帧长 %1 字节</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="554"/>
        <source>写操作不能自动轮询，轮询已停止</source>
        <translation>写操作不能自动轮询，轮询已停止</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="566"/>
        <source>为防止重复写入，仅 03/04 读取请求可加入轮询</source>
        <translation>为防止重复写入，仅 03/04 读取请求可加入轮询</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="572"/>
        <source>已将“%1”加入轮询，需手动开启自动轮询</source>
        <translation>已将“%1”加入轮询，需手动开启自动轮询</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="582"/>
        <source>请先连接串口</source>
        <translation>请先连接串口</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="602"/>
        <source>串口写入失败</source>
        <translation>串口写入失败</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="607"/>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="887"/>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="904"/>
        <source>从站 %1</source>
        <translation>从站 %1</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="611"/>
        <source>正在等待从站响应…</source>
        <translation>正在等待从站响应…</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="643"/>
        <source>收到无对应请求的完整 RTU 帧</source>
        <translation>收到无对应请求的完整 RTU 帧</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="673"/>
        <source>从站返回异常码 0x%1</source>
        <translation>从站返回异常码 0x%1</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="682"/>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="738"/>
        <source>响应 %1 项 · CRC 正确</source>
        <translation>响应 %1 项 · CRC 正确</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="708"/>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="734"/>
        <source>写入确认</source>
        <translation>写入确认</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="708"/>
        <source>正常</source>
        <translation>正常</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="714"/>
        <source>寄存器 %1</source>
        <translation>寄存器 %1</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="727"/>
        <source>写入寄存器数量</source>
        <translation>写入寄存器数量</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="727"/>
        <source>个</source>
        <translation>个</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="754"/>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="758"/>
        <source>串口 %1 已消失，已切换到 %2</source>
        <translation>串口 %1 已消失，已切换到 %2</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="755"/>
        <source>已发现 %1 个串口，请选择后连接</source>
        <translation>已发现 %1 个串口，请选择后连接</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="786"/>
        <source>等待响应期间不能载入模板</source>
        <translation>等待响应期间不能载入模板</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="795"/>
        <source>已载入 4 个内置请求模板</source>
        <translation>已载入 4 个内置请求模板</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="807"/>
        <source>等待响应期间不能新建请求</source>
        <translation>等待响应期间不能新建请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="811"/>
        <source>新建请求 %1</source>
        <translation>新建请求 %1</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="818"/>
        <source>已创建请求，可编辑参数后发送</source>
        <translation>已创建请求，可编辑参数后发送</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="829"/>
        <source>等待响应期间不能删除请求</source>
        <translation>等待响应期间不能删除请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="844"/>
        <source>已删除请求</source>
        <translation>已删除请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="864"/>
        <source>串口</source>
        <translation>串口</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="891"/>
        <source>请求</source>
        <translation>请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="892"/>
        <source>发送请求：从站 %1，功能码 %2，地址 %3，数量 %4</source>
        <translation>发送请求：从站 %1，功能码 %2，地址 %3，数量 %4</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="911"/>
        <source>%1（%2，%3 个）</source>
        <translation>%1（%2，%3 个）</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtucontroller.cpp" line="956"/>
        <source>响应</source>
        <translation>响应</translation>
    </message>
</context>
<context>
    <name>ModbusRtuPage</name>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="98"/>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="107"/>
        <source>串口</source>
        <translation>串口</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="106"/>
        <source>未发现串口</source>
        <translation>未发现串口</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="110"/>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="118"/>
        <source>波特率</source>
        <translation>波特率</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="120"/>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="128"/>
        <source>帧格式</source>
        <translation>帧格式</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="132"/>
        <source>RS-485 方向控制</source>
        <translation>RS-485 方向控制</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="135"/>
        <source>RS-485 半双工收发方向控制</source>
        <translation>RS-485 半双工收发方向控制</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="142"/>
        <source>刷新</source>
        <translation>刷新</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="150"/>
        <source>载入模板</source>
        <translation>载入模板</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="172"/>
        <source>串口未连接</source>
        <translation>串口未连接</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="183"/>
        <source>断开串口</source>
        <translation>断开串口</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="183"/>
        <source>连接串口</source>
        <translation>连接串口</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="232"/>
        <source>请求列表</source>
        <translation>请求列表</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="239"/>
        <source>%1 个</source>
        <translation>%1 个</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="252"/>
        <source>搜索请求名称或地址…</source>
        <translation>搜索请求名称或地址…</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="253"/>
        <source>搜索请求</source>
        <translation>搜索请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="351"/>
        <source>新建请求</source>
        <translation>新建请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="360"/>
        <source>删除</source>
        <translation>删除</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="387"/>
        <source>未选择请求</source>
        <translation>未选择请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="408"/>
        <source>从站</source>
        <translation>从站</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="413"/>
        <source>从站地址</source>
        <translation>从站地址</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="420"/>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="426"/>
        <source>功能码</source>
        <translation>功能码</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="425"/>
        <source>03 读保持寄存器</source>
        <translation>03 读保持寄存器</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="425"/>
        <source>04 读输入寄存器</source>
        <translation>04 读输入寄存器</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="425"/>
        <source>06 写单个寄存器</source>
        <translation>06 写单个寄存器</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="425"/>
        <source>10 写多个寄存器</source>
        <translation>10 写多个寄存器</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="432"/>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="437"/>
        <source>起始地址</source>
        <translation>起始地址</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="443"/>
        <source>数量</source>
        <translation>数量</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="448"/>
        <source>寄存器数量</source>
        <translation>寄存器数量</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="456"/>
        <source>写入值</source>
        <translation>写入值</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="462"/>
        <source>例：1</source>
        <translation>例：1</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="462"/>
        <source>逗号分隔</source>
        <translation>逗号分隔</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="463"/>
        <source>写入寄存器值</source>
        <translation>写入寄存器值</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="473"/>
        <source>发送中…</source>
        <translation>发送中…</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="473"/>
        <source>发送</source>
        <translation>发送</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="484"/>
        <source>添加到轮询</source>
        <translation>添加到轮询</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="502"/>
        <source>响应数据（%1 项）</source>
        <translation>响应数据（%1 项）</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="509"/>
        <source>选择行可查看原始字节</source>
        <translation>选择行可查看原始字节</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="522"/>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="663"/>
        <source>地址</source>
        <translation>地址</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="522"/>
        <source>名称</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="522"/>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="668"/>
        <source>原始值</source>
        <translation>原始值</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="522"/>
        <source>解析值</source>
        <translation>解析值</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="522"/>
        <source>单位</source>
        <translation>单位</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="522"/>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="671"/>
        <source>状态</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="557"/>
        <source>发送请求后在此显示解析结果</source>
        <translation>发送请求后在此显示解析结果</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="558"/>
        <source>连接串口并发送请求后显示数据</source>
        <translation>连接串口并发送请求后显示数据</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="654"/>
        <source>响应详情</source>
        <translation>响应详情</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="664"/>
        <source>寄存器偏移</source>
        <translation>寄存器偏移</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="760"/>
        <source>仅功能码 03/04 可加入轮询。轮询默认关闭，写寄存器请求不会被重复发送。</source>
        <translation>仅功能码 03/04 可加入轮询。轮询默认关闭，写寄存器请求不会被重复发送。</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="665"/>
        <source>数据类型</source>
        <translation>数据类型</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="666"/>
        <source>字节序</source>
        <translation>字节序</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="666"/>
        <source>AB（高字节在前）</source>
        <translation>AB（高字节在前）</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="667"/>
        <source>原始字节</source>
        <translation>原始字节</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="669"/>
        <source>缩放系数</source>
        <translation>缩放系数</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="670"/>
        <source>工程值</source>
        <translation>工程值</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="671"/>
        <source>未读取</source>
        <translation>未读取</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="672"/>
        <source>完整报文</source>
        <translation>完整报文</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="703"/>
        <source>轮询策略</source>
        <translation>轮询策略</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="716"/>
        <source>自动轮询</source>
        <translation>自动轮询</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="720"/>
        <source>自动轮询：%1</source>
        <translation>自动轮询：%1</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="721"/>
        <source>自动轮询（先添加读取请求）</source>
        <translation>自动轮询（先添加读取请求）</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="735"/>
        <source>每 1 秒</source>
        <translation>每 1 秒</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="735"/>
        <source>每 2 秒</source>
        <translation>每 2 秒</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="735"/>
        <source>每 5 秒</source>
        <translation>每 5 秒</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="741"/>
        <source>立即读取</source>
        <translation>立即读取</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="172"/>
        <source>串口 · 已连接</source>
        <translation>串口 · 已连接</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusRtuPage.qml" line="632"/>
        <source>接收：%1   发送：%2</source>
        <translation>接收：%1   发送：%2</translation>
    </message>
</context>
<context>
    <name>ModbusRtuSerialAdapter</name>
    <message>
        <location filename="../../modules/modbus/modbusrtuserialadapter.cpp" line="132"/>
        <source>未发现可用串口，请先刷新串口列表</source>
        <translation>未发现可用串口，请先刷新串口列表</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtuserialadapter.cpp" line="157"/>
        <source>无法置位 RTS，RS-485 发送方向不可用</source>
        <translation>无法置位 RTS，RS-485 发送方向不可用</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbusrtuserialadapter.cpp" line="165"/>
        <source>串口写入未完成</source>
        <translation>串口写入未完成</translation>
    </message>
</context>
<context>
    <name>ModbusTcpController</name>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="192"/>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="359"/>
        <source>正在连接 %1:%2…</source>
        <translation>正在连接 %1:%2…</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="199"/>
        <source>已连接，可发送请求</source>
        <translation>已连接，可发送请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="200"/>
        <source>已连接 %1:%2</source>
        <translation>已连接 %1:%2</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="212"/>
        <source>连接超时</source>
        <translation>连接超时</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="212"/>
        <source>连接已断开</source>
        <translation>连接已断开</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="215"/>
        <source>已断开连接</source>
        <translation>已断开连接</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="222"/>
        <source>Modbus TCP 通信错误</source>
        <translation>Modbus TCP 通信错误</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="237"/>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="316"/>
        <source>未连接</source>
        <translation>未连接</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="244"/>
        <source>读取保持寄存器</source>
        <translation>读取保持寄存器</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="245"/>
        <source>读取输入寄存器</source>
        <translation>读取输入寄存器</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="246"/>
        <source>写入单个寄存器</source>
        <translation>写入单个寄存器</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="247"/>
        <source>写入多个寄存器</source>
        <translation>写入多个寄存器</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="305"/>
        <source>等待响应期间不能切换请求</source>
        <translation>等待响应期间不能切换请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="316"/>
        <source>请求已切换，尚未发送</source>
        <translation>请求已切换，尚未发送</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="354"/>
        <source>连接参数无效：%1</source>
        <translation>连接参数无效：%1</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="371"/>
        <source>连接配置已保存：%1:%2，单元 %3</source>
        <translation>连接配置已保存：%1:%2，单元 %3</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="372"/>
        <source>连接配置保存失败：%1:%2</source>
        <translation>连接配置保存失败：%1:%2</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="400"/>
        <source>仅支持功能码 03、04、06 和 10</source>
        <translation>仅支持功能码 03、04、06 和 10</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="410"/>
        <source>起始地址无效，可输入 0..65535 或 40001 起的寄存器地址</source>
        <translation>起始地址无效，可输入 0..65535 或 40001 起的寄存器地址</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="475"/>
        <source>FC%1 · 逻辑地址 %2 · %3 个</source>
        <translation>FC%1 · 逻辑地址 %2 · %3 个</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="480"/>
        <source>请求参数已保存</source>
        <translation>请求参数已保存</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="490"/>
        <source>正在连接，请稍候</source>
        <translation>正在连接，请稍候</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="491"/>
        <source>请先连接 Modbus TCP 从站</source>
        <translation>请先连接 Modbus TCP 从站</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="527"/>
        <source>请求下发失败：%1</source>
        <translation>请求下发失败：%1</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="535"/>
        <source>正在等待从站响应…</source>
        <translation>正在等待从站响应…</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="548"/>
        <source>为防止重复写入，仅 03/04 读取请求可自动轮询</source>
        <translation>为防止重复写入，仅 03/04 读取请求可自动轮询</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="559"/>
        <source>等待响应期间不能新建请求</source>
        <translation>等待响应期间不能新建请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="563"/>
        <source>新建请求 %1</source>
        <translation>新建请求 %1</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="567"/>
        <source>已创建请求，可编辑参数后保存或发送</source>
        <translation>已创建请求，可编辑参数后保存或发送</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="576"/>
        <source>等待响应期间不能删除请求</source>
        <translation>等待响应期间不能删除请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="585"/>
        <source>已删除请求</source>
        <translation>已删除请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="647"/>
        <source>TX 0x%1</source>
        <translation>TX 0x%1</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="650"/>
        <source> · RX 0x%1</source>
        <translation> · RX 0x%1</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="661"/>
        <source>—（未发送）</source>
        <translation>—（未发送）</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="671"/>
        <source>%1 ms</source>
        <translation>%1 ms</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="710"/>
        <source>请求失败：%1</source>
        <translation>请求失败：%1</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="732"/>
        <source>从站异常响应：功能码 0x%1，异常码 0x%2</source>
        <translation>从站异常响应：功能码 0x%1，异常码 0x%2</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="734"/>
        <source>从站异常：异常码 0x%1</source>
        <translation>从站异常：异常码 0x%1</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="736"/>
        <source>写入确认：%1 个寄存器 · %2 ms</source>
        <translation>写入确认：%1 个寄存器 · %2 ms</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="739"/>
        <source>响应 %1 项 · %2 ms</source>
        <translation>响应 %1 项 · %2 ms</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="760"/>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="787"/>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="801"/>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="828"/>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="850"/>
        <source>本机 / TCP 客户端</source>
        <translation>本机 / TCP 客户端</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="764"/>
        <source>连接</source>
        <translation>连接</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="791"/>
        <source>请求</source>
        <translation>请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="792"/>
        <source>发送请求：单元 %1，功能码 %2，逻辑地址 %3，数量 %4</source>
        <translation>发送请求：单元 %1，功能码 %2，逻辑地址 %3，数量 %4</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="808"/>
        <source>%1（逻辑地址 %2，数量 %3）</source>
        <translation>%1（逻辑地址 %2，数量 %3）</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/modbustcpcontroller.cpp" line="854"/>
        <source>响应</source>
        <translation>响应</translation>
    </message>
</context>
<context>
    <name>ModbusTcpPage</name>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="90"/>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="97"/>
        <source>服务器 IP</source>
        <translation>服务器 IP</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="99"/>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="106"/>
        <source>端口</source>
        <translation>端口</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="108"/>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="115"/>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="410"/>
        <source>单元标识</source>
        <translation>单元标识</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="121"/>
        <source>保存配置</source>
        <translation>保存配置</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="148"/>
        <source>已连接</source>
        <translation>已连接</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="149"/>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="162"/>
        <source>连接中…</source>
        <translation>连接中…</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="149"/>
        <source>未连接</source>
        <translation>未连接</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="161"/>
        <source>断开连接</source>
        <translation>断开连接</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="162"/>
        <source>连接</source>
        <translation>连接</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="203"/>
        <source>请求列表</source>
        <translation>请求列表</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="205"/>
        <source>%1 个</source>
        <translation>%1 个</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="211"/>
        <source>搜索请求名称或地址…</source>
        <translation>搜索请求名称或地址…</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="212"/>
        <source>搜索请求</source>
        <translation>搜索请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="254"/>
        <source>新建请求</source>
        <translation>新建请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="255"/>
        <source>删除</source>
        <translation>删除</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="268"/>
        <source>未选择请求</source>
        <translation>未选择请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="269"/>
        <source>Modbus TCP</source>
        <translation>Modbus TCP</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="276"/>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="284"/>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="411"/>
        <source>功能码</source>
        <translation>功能码</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="282"/>
        <source>03（读取保持寄存器）</source>
        <translation>03（读取保持寄存器）</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="282"/>
        <source>04（读取输入寄存器）</source>
        <translation>04（读取输入寄存器）</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="282"/>
        <source>06（写单个寄存器）</source>
        <translation>06（写单个寄存器）</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="282"/>
        <source>16（写多个寄存器）</source>
        <translation>16（写多个寄存器）</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="289"/>
        <source>起始地址</source>
        <translation>起始地址</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="290"/>
        <source>逻辑起始地址</source>
        <translation>逻辑起始地址</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="294"/>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="295"/>
        <source>数量</source>
        <translation>数量</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="302"/>
        <source>写入值</source>
        <translation>写入值</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="308"/>
        <source>例：1</source>
        <translation>例：1</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="308"/>
        <source>逗号分隔</source>
        <translation>逗号分隔</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="309"/>
        <source>写入寄存器值</source>
        <translation>写入寄存器值</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="312"/>
        <source>PDU 偏移：%1</source>
        <translation>PDU 偏移：%1</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="318"/>
        <source>保存</source>
        <translation>保存</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="321"/>
        <source>发送中…</source>
        <translation>发送中…</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="321"/>
        <source>发送请求</source>
        <translation>发送请求</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="326"/>
        <source>响应数据（%1 个寄存器）</source>
        <translation>响应数据（%1 个寄存器）</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="328"/>
        <source>选择行可查看原始字节</source>
        <translation>选择行可查看原始字节</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="335"/>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="412"/>
        <source>逻辑地址</source>
        <translation>逻辑地址</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="335"/>
        <source>十六进制</source>
        <translation>十六进制</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="335"/>
        <source>UInt16</source>
        <translation>UInt16</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="335"/>
        <source>Int16</source>
        <translation>Int16</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="335"/>
        <source>Float32（双寄存器）</source>
        <translation>Float32（双寄存器）</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="354"/>
        <source>发送请求后在此显示解析结果</source>
        <translation>发送请求后在此显示解析结果</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="355"/>
        <source>连接从站并发送请求后显示数据</source>
        <translation>连接从站并发送请求后显示数据</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="365"/>
        <source>地址 %1，无符号 %2，有符号 %3，浮点 %4</source>
        <translation>地址 %1，无符号 %2，有符号 %3，浮点 %4</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="392"/>
        <source>已发送：%1   异常：%2</source>
        <translation>已发送：%1   异常：%2</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="403"/>
        <source>事务详情</source>
        <translation>事务详情</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="407"/>
        <source>事务 ID</source>
        <translation>事务 ID</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="408"/>
        <source>协议 ID</source>
        <translation>协议 ID</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="409"/>
        <source>长度</source>
        <translation>长度</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="413"/>
        <source>PDU 偏移</source>
        <translation>PDU 偏移</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="414"/>
        <source>耗时</source>
        <translation>耗时</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="431"/>
        <source>TX · %1 字节（未发送预览）</source>
        <translation>TX · %1 字节（未发送预览）</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="432"/>
        <source>TX · %1 字节</source>
        <translation>TX · %1 字节</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="436"/>
        <source>RX · %1 字节</source>
        <translation>RX · %1 字节</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="437"/>
        <source>尚无响应</source>
        <translation>尚无响应</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="450"/>
        <source>自动轮询只下发 03/04 读取请求，写寄存器不会被重复发送。</source>
        <translation>自动轮询只下发 03/04 读取请求，写寄存器不会被重复发送。</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="460"/>
        <source>再次发送</source>
        <translation>再次发送</translation>
    </message>
    <message>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="461"/>
        <location filename="../../modules/modbus/ModbusTcpPage.qml" line="462"/>
        <source>自动轮询</source>
        <translation>自动轮询</translation>
    </message>
</context>
<context>
    <name>NetworkAdapterCard</name>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterCard.qml" line="36"/>
        <source>网卡列表</source>
        <translation>网卡列表</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterCard.qml" line="42"/>
        <source>正在刷新…</source>
        <translation>正在刷新…</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterCard.qml" line="49"/>
        <source>刷新</source>
        <translation>刷新</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterCard.qml" line="55"/>
        <source>导出</source>
        <translation>导出</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterCard.qml" line="82"/>
        <source>序号</source>
        <translation>序号</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterCard.qml" line="83"/>
        <source>网卡名称</source>
        <translation>网卡名称</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterCard.qml" line="84"/>
        <source>状态</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterCard.qml" line="85"/>
        <source>IPv4 地址</source>
        <translation>IPv4 地址</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterCard.qml" line="86"/>
        <source>子网掩码</source>
        <translation>子网掩码</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterCard.qml" line="87"/>
        <source>网关</source>
        <translation>网关</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterCard.qml" line="88"/>
        <source>MAC 地址</source>
        <translation>MAC 地址</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterCard.qml" line="89"/>
        <source>DNS</source>
        <translation>DNS</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterCard.qml" line="90"/>
        <source>速率</source>
        <translation>速率</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterCard.qml" line="157"/>
        <source>未检测到网络接口</source>
        <translation>未检测到网络接口</translation>
    </message>
</context>
<context>
    <name>NetworkAdapterDetailCard</name>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterDetailCard.qml" line="21"/>
        <source>网卡详情</source>
        <translation>网卡详情</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterDetailCard.qml" line="43"/>
        <source>网卡名称</source>
        <translation>网卡名称</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterDetailCard.qml" line="44"/>
        <source>状态</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterDetailCard.qml" line="45"/>
        <source>IPv4 地址</source>
        <translation>IPv4 地址</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterDetailCard.qml" line="46"/>
        <source>子网掩码</source>
        <translation>子网掩码</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterDetailCard.qml" line="47"/>
        <source>默认网关</source>
        <translation>默认网关</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterDetailCard.qml" line="48"/>
        <source>MAC 地址</source>
        <translation>MAC 地址</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterDetailCard.qml" line="49"/>
        <source>首选 DNS</source>
        <translation>首选 DNS</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterDetailCard.qml" line="50"/>
        <source>备用 DNS</source>
        <translation>备用 DNS</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterDetailCard.qml" line="51"/>
        <source>连接速度</source>
        <translation>连接速度</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterDetailCard.qml" line="52"/>
        <source>接口索引</source>
        <translation>接口索引</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterDetailCard.qml" line="53"/>
        <source>DHCP</source>
        <translation>DHCP</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterDetailCard.qml" line="54"/>
        <source>描述</source>
        <translation>描述</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterDetailCard.qml" line="91"/>
        <source>复制</source>
        <translation>复制</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterDetailCard.qml" line="92"/>
        <source>复制%1</source>
        <translation>复制%1</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterDetailCard.qml" line="105"/>
        <source>用此网卡 Ping</source>
        <translation>用此网卡 Ping</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkAdapterDetailCard.qml" line="114"/>
        <source>用此网卡测 TCP</source>
        <translation>用此网卡测 TCP</translation>
    </message>
</context>
<context>
    <name>NetworkDiagnosticsController</name>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="28"/>
        <source>电力远动通信</source>
        <translation>电力远动通信</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="29"/>
        <source>MMS over TCP</source>
        <translation>MMS over TCP</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="30"/>
        <source>工业自动化通信</source>
        <translation>工业自动化通信</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="31"/>
        <source>Web 服务</source>
        <translation>Web 服务</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="32"/>
        <source>HTTPS Web 服务</source>
        <translation>HTTPS Web 服务</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="33"/>
        <source>远程登录</source>
        <translation>远程登录</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="59"/>
        <source>请输入目标 IP 或域名</source>
        <translation>请输入目标 IP 或域名</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="62"/>
        <source>目标 IP 地址格式无效</source>
        <translation>目标 IP 地址格式无效</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="66"/>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="68"/>
        <source>域名格式无效</source>
        <translation>域名格式无效</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="82"/>
        <source>请选择检测类型并检查次数、超时和端口范围</source>
        <translation>请选择检测类型并检查次数、超时和端口范围</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="91"/>
        <source>源地址已不可用，或与检测地址族不匹配</source>
        <translation>源地址已不可用，或与检测地址族不匹配</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="97"/>
        <source>=== 开始检测 %1；源地址：%2；超时：%3 ms ===</source>
        <translation>=== 开始检测 %1；源地址：%2；超时：%3 ms ===</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="97"/>
        <source>自动路由</source>
        <translation>自动路由</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="129"/>
        <source>=== 检测结束 ===</source>
        <translation>=== 检测结束 ===</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="140"/>
        <source>自动选择（默认路由）</source>
        <translation>自动选择（默认路由）</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="164"/>
        <source>请选择本地日志文件</source>
        <translation>请选择本地日志文件</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="168"/>
        <source>日志保存失败：%1</source>
        <translation>日志保存失败：%1</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="169"/>
        <source>日志已保存</source>
        <translation>日志已保存</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="175"/>
        <source>配置已保存</source>
        <translation>配置已保存</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="183"/>
        <source>预设名称或端口无效，最多支持 100 项</source>
        <translation>预设名称或端口无效，最多支持 100 项</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="186"/>
        <source>自定义协议</source>
        <translation>自定义协议</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkdiagnosticscontroller.cpp" line="177"/>
        <source>配置保存失败，请检查当前用户的配置写入权限。</source>
        <translation>配置保存失败，请检查当前用户的配置写入权限。</translation>
    </message>
</context>
<context>
    <name>NetworkDiagnosticsPage</name>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="225"/>
        <source>保存详细检测日志</source>
        <translation>保存详细检测日志</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="227"/>
        <source>日志 (*.log)</source>
        <translation>日志 (*.log)</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="227"/>
        <source>文本 (*.txt)</source>
        <translation>文本 (*.txt)</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="232"/>
        <source>自定义协议端口</source>
        <translation>自定义协议端口</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="238"/>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="667"/>
        <source>协议名称</source>
        <translation>协议名称</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="242"/>
        <source>例如：工程服务</source>
        <translation>例如：工程服务</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="245"/>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="516"/>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="672"/>
        <source>端口</source>
        <translation>端口</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="288"/>
        <source>网络检测设置</source>
        <translation>网络检测设置</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="289"/>
        <source>配置目标地址、源网卡和超时参数</source>
        <translation>配置目标地址、源网卡和超时参数</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="298"/>
        <source>目标 IP / 域名</source>
        <translation>目标 IP / 域名</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="301"/>
        <source>本地网卡（指定源 IP）</source>
        <translation>本地网卡（指定源 IP）</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="308"/>
        <source>输入 IP 或域名</source>
        <translation>输入 IP 或域名</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="345"/>
        <source>Ping 检测</source>
        <translation>Ping 检测</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="351"/>
        <source>TCP 端口检测</source>
        <translation>TCP 端口检测</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="358"/>
        <source>发送次数</source>
        <translation>发送次数</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="372"/>
        <source>超时（ms）</source>
        <translation>超时（ms）</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="387"/>
        <source>目标端口</source>
        <translation>目标端口</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="400"/>
        <source>连续 Ping（不停止）</source>
        <translation>连续 Ping（不停止）</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="422"/>
        <source>IPv6 检测</source>
        <translation>IPv6 检测</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="441"/>
        <source>开始检测</source>
        <translation>开始检测</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="450"/>
        <source>停止中…</source>
        <translation>停止中…</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="450"/>
        <source>停止</source>
        <translation>停止</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="455"/>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="493"/>
        <source>清空结果</source>
        <translation>清空结果</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="459"/>
        <source>保存配置</source>
        <translation>保存配置</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="477"/>
        <source>检测结果（Ping 与 TCP）</source>
        <translation>检测结果（Ping 与 TCP）</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="478"/>
        <source>实时显示每次检测结果</source>
        <translation>实时显示每次检测结果</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="485"/>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="595"/>
        <source>自动滚动</source>
        <translation>自动滚动</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="516"/>
        <source>类型</source>
        <translation>类型</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="516"/>
        <source>目标地址</source>
        <translation>目标地址</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="516"/>
        <source>状态</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="516"/>
        <source>响应时间</source>
        <translation>响应时间</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="516"/>
        <source>失败原因</source>
        <translation>失败原因</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="516"/>
        <source>时间</source>
        <translation>时间</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="562"/>
        <source>暂无检测结果</source>
        <translation>暂无检测结果</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="587"/>
        <source>详细检测日志</source>
        <translation>详细检测日志</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="588"/>
        <source>显示检测过程、源地址与错误详情</source>
        <translation>显示检测过程、源地址与错误详情</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="602"/>
        <source>清空</source>
        <translation>清空</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="606"/>
        <source>保存</source>
        <translation>保存</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="610"/>
        <source>复制</source>
        <translation>复制</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="655"/>
        <source>常用协议端口</source>
        <translation>常用协议端口</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="656"/>
        <source>使用仅填写端口，不启动检测</source>
        <translation>使用仅填写端口，不启动检测</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="660"/>
        <source>+ 自定义协议</source>
        <translation>+ 自定义协议</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="677"/>
        <source>说明</source>
        <translation>说明</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="683"/>
        <source>操作</source>
        <translation>操作</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkDiagnosticsPage.qml" line="720"/>
        <source>使用</source>
        <translation>使用</translation>
    </message>
    <message>
        <source>&lt;1 ms</source>
        <translation>&lt;1 毫秒</translation>
    </message>
    <message>
        <source>%1 ms</source>
        <translation>%1 毫秒</translation>
    </message>
</context>
<context>
    <name>NetworkEventLogCard</name>
    <message>
        <location filename="../../modules/network/info/NetworkEventLogCard.qml" line="30"/>
        <source>网络事件日志</source>
        <translation>网络事件日志</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkEventLogCard.qml" line="33"/>
        <source>记录本次页面运行期间发现的网卡和默认路由变化</source>
        <translation>记录本次页面运行期间发现的网卡和默认路由变化</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkEventLogCard.qml" line="40"/>
        <source>清空日志</source>
        <translation>清空日志</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkEventLogCard.qml" line="45"/>
        <source>清空网络事件日志</source>
        <translation>清空网络事件日志</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkEventLogCard.qml" line="56"/>
        <source>时间</source>
        <translation>时间</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkEventLogCard.qml" line="57"/>
        <source>类型</source>
        <translation>类型</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkEventLogCard.qml" line="58"/>
        <source>网卡</source>
        <translation>网卡</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkEventLogCard.qml" line="59"/>
        <source>事件描述</source>
        <translation>事件描述</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkEventLogCard.qml" line="82"/>
        <source>警告</source>
        <translation>警告</translation>
    </message>
</context>
<context>
    <name>NetworkInfoController</name>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="192"/>
        <source>请输入有效的 IPv4 地址。</source>
        <translation>请输入有效的 IPv4 地址。</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="198"/>
        <source>未找到可用路由。</source>
        <translation>未找到可用路由。</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="201"/>
        <source>匹配到路由，但出口接口没有可用 IPv4 地址。</source>
        <translation>匹配到路由，但出口接口没有可用 IPv4 地址。</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="209"/>
        <source>直连</source>
        <translation>直连</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="221"/>
        <source>请选择本地导出文件。</source>
        <translation>请选择本地导出文件。</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="239"/>
        <source>网络概览
</source>
        <translation>网络概览
</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="242"/>
        <source>
网卡
</source>
        <translation>
网卡
</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="248"/>
        <source>
路由
</source>
        <translation>
路由
</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="252"/>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="372"/>
        <source>在链路上</source>
        <translation>在链路上</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="262"/>
        <source>导出失败：%1</source>
        <translation>导出失败：%1</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="266"/>
        <source>网络信息已导出。</source>
        <translation>网络信息已导出。</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="282"/>
        <source>当前网卡不可用于测试，请选择已连接且具有 IPv4 地址的网卡。</source>
        <translation>当前网卡不可用于测试，请选择已连接且具有 IPv4 地址的网卡。</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="300"/>
        <source>全部网卡</source>
        <translation>全部网卡</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="357"/>
        <source>当前系统未配置默认路由。</source>
        <translation>当前系统未配置默认路由。</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="360"/>
        <source>默认路由对应接口当前不可用。</source>
        <translation>默认路由对应接口当前不可用。</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="362"/>
        <source>检测到多个默认路由，访问目标设备时可能走错网卡。</source>
        <translation>检测到多个默认路由，访问目标设备时可能走错网卡。</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="365"/>
        <source>未检测到明显路由冲突，基础配置正常。</source>
        <translation>未检测到明显路由冲突，基础配置正常。</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="387"/>
        <source>已读取 %1 张网卡和 %2 条 IPv4 路由。</source>
        <translation>已读取 %1 张网卡和 %2 条 IPv4 路由。</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="398"/>
        <source>检测到新网卡，IPv4 地址 %1。</source>
        <translation>检测到新网卡，IPv4 地址 %1。</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="404"/>
        <source>网络状态更新：%1，IPv4 地址 %2。</source>
        <translation>网络状态更新：%1，IPv4 地址 %2。</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="412"/>
        <source>默认路由发生变化：%1。</source>
        <translation>默认路由发生变化：%1。</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="449"/>
        <source>未知</source>
        <translation>未知</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="450"/>
        <source>已启用</source>
        <translation>已启用</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="450"/>
        <source>已关闭</source>
        <translation>已关闭</translation>
    </message>
</context>
<context>
    <name>NetworkInfoPage</name>
    <message>
        <location filename="../../modules/network/info/NetworkInfoPage.qml" line="20"/>
        <source>导出网络信息</source>
        <translation>导出网络信息</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkInfoPage.qml" line="22"/>
        <source>JSON 文件 (*.json)</source>
        <translation>JSON 文件 (*.json)</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkInfoPage.qml" line="22"/>
        <source>文本文件 (*.txt)</source>
        <translation>文本文件 (*.txt)</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkInfoPage.qml" line="82"/>
        <source>失败</source>
        <translation>失败</translation>
    </message>
</context>
<context>
    <name>NetworkOverviewCard</name>
    <message>
        <location filename="../../modules/network/info/NetworkOverviewCard.qml" line="20"/>
        <source>网络概览与路由查询</source>
        <translation>网络概览与路由查询</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkOverviewCard.qml" line="27"/>
        <source>默认出口</source>
        <translation>默认出口</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkOverviewCard.qml" line="29"/>
        <source>当前源 IP</source>
        <translation>当前源 IP</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkOverviewCard.qml" line="33"/>
        <source>复制</source>
        <translation>复制</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkOverviewCard.qml" line="35"/>
        <source>默认网关</source>
        <translation>默认网关</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkOverviewCard.qml" line="37"/>
        <source>默认路由</source>
        <translation>默认路由</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkOverviewCard.qml" line="39"/>
        <source>活动网卡</source>
        <translation>活动网卡</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkOverviewCard.qml" line="52"/>
        <source>正在读取网络状态…</source>
        <translation>正在读取网络状态…</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkOverviewCard.qml" line="59"/>
        <source>目标 IP 路由查询</source>
        <translation>目标 IP 路由查询</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkOverviewCard.qml" line="66"/>
        <source>例如 192.168.1.200</source>
        <translation>例如 192.168.1.200</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkOverviewCard.qml" line="72"/>
        <source>查询</source>
        <translation>查询</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkOverviewCard.qml" line="89"/>
        <source>目标：%1
匹配：%2 · 下一跳：%3
出口：%4 · 源 IP：%5 · Metric：%6</source>
        <translation>目标：%1
匹配：%2 · 下一跳：%3
出口：%4 · 源 IP：%5 · Metric：%6</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/NetworkOverviewCard.qml" line="93"/>
        <source>输入目标 IPv4 地址，查看系统实际出口。</source>
        <translation>输入目标 IPv4 地址，查看系统实际出口。</translation>
    </message>
</context>
<context>
    <name>NetworkProbeAdapter</name>
    <message>
        <location filename="../../modules/network/networkprobeadapter.cpp" line="17"/>
        <source>连接超时</source>
        <translation>连接超时</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkprobeadapter.cpp" line="17"/>
        <location filename="../../modules/network/networkprobeadapter.cpp" line="50"/>
        <source>请求超时</source>
        <translation>请求超时</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkprobeadapter.cpp" line="21"/>
        <source>连接被拒绝</source>
        <translation>连接被拒绝</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkprobeadapter.cpp" line="26"/>
        <source>无法启动系统 ping</source>
        <translation>无法启动系统 ping</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkprobeadapter.cpp" line="48"/>
        <source>未收到 Echo 回复；详见日志</source>
        <translation>未收到 Echo 回复；详见日志</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkprobeadapter.cpp" line="52"/>
        <source>目标或网络不可达</source>
        <translation>目标或网络不可达</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkprobeadapter.cpp" line="54"/>
        <source>权限不足</source>
        <translation>权限不足</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkprobeadapter.cpp" line="77"/>
        <source>解析域名：%1</source>
        <translation>解析域名：%1</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkprobeadapter.cpp" line="86"/>
        <source>域名解析失败或无对应地址族：%1</source>
        <translation>域名解析失败或无对应地址族：%1</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkprobeadapter.cpp" line="92"/>
        <source>目标与所选 IPv4 / IPv6 地址族不匹配</source>
        <translation>目标与所选 IPv4 / IPv6 地址族不匹配</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkprobeadapter.cpp" line="94"/>
        <source>解析地址：%1；源地址：%2</source>
        <translation>解析地址：%1；源地址：%2</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkprobeadapter.cpp" line="94"/>
        <source>自动路由</source>
        <translation>自动路由</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkprobeadapter.cpp" line="99"/>
        <source>源地址绑定失败：%1</source>
        <translation>源地址绑定失败：%1</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkprobeadapter.cpp" line="104"/>
        <source>未找到系统 ping</source>
        <translation>未找到系统 ping</translation>
    </message>
    <message>
        <location filename="../../modules/network/networkprobeadapter.cpp" line="137"/>
        <source>已取消</source>
        <translation>已取消</translation>
    </message>
</context>
<context>
    <name>NetworkToolsPage</name>
    <message>
        <location filename="../../modules/network/NetworkToolsPage.qml" line="40"/>
        <source>网络检测</source>
        <translation>网络检测</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkToolsPage.qml" line="41"/>
        <source>网卡 / IP / 路由</source>
        <translation>网卡 / IP / 路由</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkToolsPage.qml" line="42"/>
        <source>ARP</source>
        <translation>ARP</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkToolsPage.qml" line="117"/>
        <source>ARP 工具</source>
        <translation>ARP 工具</translation>
    </message>
    <message>
        <location filename="../../modules/network/NetworkToolsPage.qml" line="124"/>
        <source>ARP 查询与诊断将在后续版本提供</source>
        <translation>ARP 查询与诊断将在后续版本提供</translation>
    </message>
</context>
<context>
    <name>PlaceholderPage</name>
    <message>
        <location filename="../../qml/components/PlaceholderPage.qml" line="52"/>
        <source>基础界面入口已预留，后续按开发优先级接入功能。</source>
        <translation>基础界面入口已预留，后续按开发优先级接入功能。</translation>
    </message>
</context>
<context>
    <name>ProtocolApplicationWindow</name>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="16"/>
        <source>选择本次要使用的工作模式</source>
        <translation>选择本次要使用的工作模式</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="28"/>
        <source>选择工作模式</source>
        <translation>选择工作模式</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="38"/>
        <source>日志目录已打开。</source>
        <translation>日志目录已打开。</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="39"/>
        <source>正在导出诊断包…</source>
        <translation>正在导出诊断包…</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="41"/>
        <source>诊断包已导出：%1</source>
        <translation>诊断包已导出：%1</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="42"/>
        <source>操作失败：%1</source>
        <translation>操作失败：%1</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="188"/>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="191"/>
        <source>查看文档</source>
        <translation>查看文档</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="209"/>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="212"/>
        <source>设置</source>
        <translation>设置</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="238"/>
        <source>主题模式</source>
        <translation>主题模式</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="258"/>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="271"/>
        <source>界面语言</source>
        <translation>界面语言</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="269"/>
        <source>跟随系统</source>
        <translation>跟随系统</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="287"/>
        <source>无法加载语言资源，当前语言保持不变。</source>
        <translation>无法加载语言资源，当前语言保持不变。</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="303"/>
        <source>日志与诊断</source>
        <translation>日志与诊断</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="315"/>
        <source>打开日志目录</source>
        <translation>打开日志目录</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="327"/>
        <source>导出诊断包…</source>
        <translation>导出诊断包…</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="355"/>
        <source>关于…</source>
        <translation>关于…</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="464"/>
        <source>关于</source>
        <translation>关于</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="484"/>
        <source>版本</source>
        <translation>版本</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="509"/>
        <source>日志目录</source>
        <translation>日志目录</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="532"/>
        <source>导出诊断包</source>
        <translation>导出诊断包</translation>
    </message>
    <message>
        <location filename="../../qml/ProtocolApplicationWindow.qml" line="535"/>
        <source>ZIP 压缩包 (*.zip)</source>
        <translation>ZIP 压缩包 (*.zip)</translation>
    </message>
</context>
<context>
    <name>QObject</name>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="78"/>
        <source>所选网卡标识无效，请重新扫描网卡。</source>
        <translation>所选网卡标识无效，请重新扫描网卡。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="80"/>
        <source>网络助手请求不能同时保留和移除辅助 IP。</source>
        <translation>网络助手请求不能同时保留和移除辅助 IP。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="104"/>
        <source>所选网卡已变化，请重新扫描后再试。</source>
        <translation>所选网卡已变化，请重新扫描后再试。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="107"/>
        <source>所选接口不是以太网或无线网卡。</source>
        <translation>所选接口不是以太网或无线网卡。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="109"/>
        <source>所选接口是虚拟网卡，已拒绝修改。</source>
        <translation>所选接口是虚拟网卡，已拒绝修改。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="82"/>
        <source>没有需要配置的 IED 服务地址。</source>
        <translation>没有需要配置的 IED 服务地址。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="84"/>
        <source>一次最多配置 2048 个 IED 服务地址。</source>
        <translation>一次最多配置 2048 个 IED 服务地址。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="89"/>
        <source>IED 服务地址无效：%1</source>
        <translation>IED 服务地址无效：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="91"/>
        <source>IED 服务地址重复：%1</source>
        <translation>IED 服务地址重复：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="125"/>
        <source>网络助手请求格式无效。</source>
        <translation>网络助手请求格式无效。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="130"/>
        <source>网络助手请求版本不受支持。</source>
        <translation>网络助手请求版本不受支持。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="161"/>
        <source>管理员网络助手返回了无效结果。</source>
        <translation>管理员网络助手返回了无效结果。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="168"/>
        <source>管理员网络助手返回字段不完整。</source>
        <translation>管理员网络助手返回字段不完整。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="176"/>
        <source>管理员网络助手返回了无效地址列表。</source>
        <translation>管理员网络助手返回了无效地址列表。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="214"/>
        <source>%1失败（Windows 错误 %2）。</source>
        <translation>%1失败（Windows 错误 %2）。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="255"/>
        <source>所选网卡在提权期间已变化，请重新扫描。</source>
        <translation>所选网卡在提权期间已变化，请重新扫描。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="260"/>
        <source>定位网卡</source>
        <translation>定位网卡</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="267"/>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="411"/>
        <source>枚举 IPv4 地址</source>
        <translation>枚举 IPv4 地址</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="300"/>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="712"/>
        <source>地址 %1 已被外部修改，未删除该地址。</source>
        <translation>地址 %1 已被外部修改，未删除该地址。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="304"/>
        <source>移除辅助 IP %1</source>
        <translation>移除辅助 IP %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="311"/>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="704"/>
        <source>地址 %1 已存在于其他网卡或存在重复绑定。</source>
        <translation>地址 %1 已存在于其他网卡或存在重复绑定。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="328"/>
        <source>添加辅助 IP %1</source>
        <translation>添加辅助 IP %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="330"/>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="348"/>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="357"/>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="367"/>
        <source>
回滚失败：%1</source>
        <translation>
回滚失败：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="345"/>
        <source>回读服务地址 %1</source>
        <translation>回读服务地址 %1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="353"/>
        <source>地址 %1 未就绪或检测到冲突（DAD=%2）。</source>
        <translation>地址 %1 未就绪或检测到冲突（DAD=%2）。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="365"/>
        <source>等待地址重复检测超时，请检查网线及 IP 冲突。</source>
        <translation>等待地址重复检测超时，请检查网线及 IP 冲突。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="433"/>
        <source>无法创建网络恢复记录访问控制。</source>
        <translation>无法创建网络恢复记录访问控制。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="442"/>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="761"/>
        <source>其他 IEC 61850 网络操作正在执行。</source>
        <translation>其他 IEC 61850 网络操作正在执行。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="458"/>
        <source>无法打开管理员网络恢复记录（%1）。</source>
        <translation>无法打开管理员网络恢复记录（%1）。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="463"/>
        <source>网络恢复记录权限不安全，拒绝修改网络。</source>
        <translation>网络恢复记录权限不安全，拒绝修改网络。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="470"/>
        <source>无法清除网络恢复记录（%1）。</source>
        <translation>无法清除网络恢复记录（%1）。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="476"/>
        <source>无法写入网络恢复记录（%1）。</source>
        <translation>无法写入网络恢复记录（%1）。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="490"/>
        <source>管理员网络恢复记录无效，未修改网络。</source>
        <translation>管理员网络恢复记录无效，未修改网络。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="507"/>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="813"/>
        <source>管理员网络恢复记录损坏，禁止覆盖。</source>
        <translation>管理员网络恢复记录损坏，禁止覆盖。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="508"/>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="814"/>
        <source>管理员网络恢复记录内容无效，禁止修改网络。</source>
        <translation>管理员网络恢复记录内容无效，禁止修改网络。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="526"/>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="832"/>
        <source>另一 IEC 61850 实例（%1，PID %2）正在使用本机辅助 IP；请先在该实例中停止服务或清理网络后再试。</source>
        <translation>另一 IEC 61850 实例（%1，PID %2）正在使用本机辅助 IP；请先在该实例中停止服务或清理网络后再试。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="537"/>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="843"/>
        <source>上次 IEC 61850 网络改动未能恢复：%1</source>
        <translation>上次 IEC 61850 网络改动未能恢复：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="569"/>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="877"/>
        <source>无法保存恢复记录，网络尚未修改：%1</source>
        <translation>无法保存恢复记录，网络尚未修改：%1</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="594"/>
        <source>管理员网络助手通信超时；恢复记录将在下次操作时处理。</source>
        <translation>管理员网络助手通信超时；恢复记录将在下次操作时处理。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="597"/>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="618"/>
        <source>管理员网络助手通信</source>
        <translation>管理员网络助手通信</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="605"/>
        <source>无法创建管理员网络助手通信事件。</source>
        <translation>无法创建管理员网络助手通信事件。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="624"/>
        <source>管理员网络助手请求未完整写入。</source>
        <translation>管理员网络助手请求未完整写入。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="655"/>
        <source>无法执行系统 ip 命令。</source>
        <translation>无法执行系统 ip 命令。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="658"/>
        <source>系统 ip 命令失败（退出码 %1）。</source>
        <translation>系统 ip 命令失败（退出码 %1）。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="728"/>
        <source>辅助地址 %1 的系统回读与请求不一致。</source>
        <translation>辅助地址 %1 的系统回读与请求不一致。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="750"/>
        <source>网络助手没有取得 root 权限。</source>
        <translation>网络助手没有取得 root 权限。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="756"/>
        <source>无法创建 IEC 61850 网络操作锁。</source>
        <translation>无法创建 IEC 61850 网络操作锁。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="772"/>
        <source>管理员网络恢复记录权限不安全，拒绝修改网络。</source>
        <translation>管理员网络恢复记录权限不安全，拒绝修改网络。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="779"/>
        <source>无法清除管理员网络恢复记录。</source>
        <translation>无法清除管理员网络恢复记录。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="784"/>
        <source>无法写入管理员网络恢复记录。</source>
        <translation>无法写入管理员网络恢复记录。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="788"/>
        <source>无法提交管理员网络恢复记录。</source>
        <translation>无法提交管理员网络恢复记录。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1258"/>
        <source>回滚地址 %1 失败：%2</source>
        <translation>回滚地址 %1 失败：%2</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1267"/>
        <source>缺少 iputils arping，未修改网络；请安装后重新配置辅助 IP。</source>
        <translation>缺少 iputils arping，未修改网络；请安装后重新配置辅助 IP。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1273"/>
        <source>无法识别 arping 工具版本，未修改该地址。</source>
        <translation>无法识别 arping 工具版本，未修改该地址。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1277"/>
        <source>需要 iputils 版本的 arping 执行辅助 IP 冲突检测。</source>
        <translation>需要 iputils 版本的 arping 执行辅助 IP 冲突检测。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1284"/>
        <source>地址 %1 的冲突检测无法完成，未添加该地址。</source>
        <translation>地址 %1 的冲突检测无法完成，未添加该地址。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1287"/>
        <source>地址 %1 存在冲突或探测失败（退出码 %2）：%3</source>
        <translation>地址 %1 存在冲突或探测失败（退出码 %2）：%3</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="786"/>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="791"/>
        <source>无法保护管理员网络恢复记录权限。</source>
        <translation>无法保护管理员网络恢复记录权限。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="803"/>
        <source>无法安全读取管理员网络恢复记录。</source>
        <translation>无法安全读取管理员网络恢复记录。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="909"/>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1235"/>
        <source>当前平台尚不支持自动配置 IEC 61850 服务地址。</source>
        <translation>当前平台尚不支持自动配置 IEC 61850 服务地址。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1066"/>
        <source>网络助手请求归属进程不匹配。</source>
        <translation>网络助手请求归属进程不匹配。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1085"/>
        <source>网络助手请求归属进程无效或已退出。</source>
        <translation>网络助手请求归属进程无效或已退出。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1112"/>
        <source>选中的 IED 地址过多，超出网络助手单次请求上限。</source>
        <translation>选中的 IED 地址过多，超出网络助手单次请求上限。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1123"/>
        <source>无法创建管理员网络助手访问控制。</source>
        <translation>无法创建管理员网络助手访问控制。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1136"/>
        <source>无法创建管理员网络助手安全管道。</source>
        <translation>无法创建管理员网络助手安全管道。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1141"/>
        <source>无法创建管理员网络助手连接事件。</source>
        <translation>无法创建管理员网络助手连接事件。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1148"/>
        <source>无法等待管理员网络助手连接。</source>
        <translation>无法等待管理员网络助手连接。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1167"/>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1225"/>
        <source>已取消管理员授权，网络未修改。</source>
        <translation>已取消管理员授权，网络未修改。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1168"/>
        <source>启动管理员网络助手</source>
        <translation>启动管理员网络助手</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1179"/>
        <source>管理员网络助手身份校验失败。</source>
        <translation>管理员网络助手身份校验失败。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1196"/>
        <source>管理员网络助手未正常退出；恢复记录将在下次操作时处理。</source>
        <translation>管理员网络助手未正常退出；恢复记录将在下次操作时处理。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1202"/>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1232"/>
        <source>管理员网络助手退出状态与返回结果不一致。</source>
        <translation>管理员网络助手退出状态与返回结果不一致。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1217"/>
        <source>管理员网络助手未能完成。</source>
        <translation>管理员网络助手未能完成。</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850networkhelper.cpp" line="1242"/>
        <source>管理员网络助手返回了请求之外的地址。</source>
        <translation>管理员网络助手返回了请求之外的地址。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="43"/>
        <source>是</source>
        <translation>是</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="43"/>
        <source>否</source>
        <translation>否</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="61"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="217"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="277"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="402"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="499"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="529"/>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="61"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="66"/>
        <source>遥测</source>
        <translation>遥测</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="63"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="228"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="279"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="404"/>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="62"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="67"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="98"/>
        <source>遥控</source>
        <translation>遥控</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="65"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="240"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="281"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="406"/>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="63"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="68"/>
        <source>遥调</source>
        <translation>遥调</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="86"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="87"/>
        <source>第 %1 行 / 记录</source>
        <translation>第 %1 行 / 记录</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="130"/>
        <location filename="../../modules/fileanalysis/validationissuemodel.cpp" line="8"/>
        <source>错误</source>
        <translation>错误</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="132"/>
        <location filename="../../modules/fileanalysis/validationissuemodel.cpp" line="10"/>
        <source>警告</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="137"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="153"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="308"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="324"/>
        <source>点号</source>
        <translation>点号</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="138"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="154"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="310"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="326"/>
        <source>类别</source>
        <translation>类别</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="139"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="155"/>
        <source>描述</source>
        <translation>描述</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="141"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="157"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="745"/>
        <source>类型</source>
        <translation>类型</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="142"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="158"/>
        <source>别名 / 模式</source>
        <translation>别名 / 模式</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="143"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="159"/>
        <source>参数</source>
        <translation>参数</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="144"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="318"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="481"/>
        <source>状态</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="152"/>
        <source>序号</source>
        <translation>序号</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="169"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="250"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="496"/>
        <source>正常</source>
        <translation>正常</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="172"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="264"/>
        <source>RCD 区段</source>
        <translation>RCD 区段</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="172"/>
        <source>转发信息</source>
        <translation>转发信息</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="174"/>
        <source>内部序号</source>
        <translation>内部序号</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="182"/>
        <source>RCD 转发点表</source>
        <translation>RCD 转发点表</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="199"/>
        <source>极性</source>
        <translation>极性</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="200"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="215"/>
        <source>带时标</source>
        <translation>带时标</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="201"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="216"/>
        <source>合并参与量</source>
        <translation>合并参与量</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="210"/>
        <source>系数 %1 / 死区 %2</source>
        <translation>系数 %1 / 死区 %2</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="212"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="237"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="477"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="489"/>
        <source>系数</source>
        <translation>系数</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="213"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="238"/>
        <source>偏移</source>
        <translation>偏移</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="214"/>
        <source>死区</source>
        <translation>死区</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="224"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="236"/>
        <source>控制模式</source>
        <translation>控制模式</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="225"/>
        <source>超时</source>
        <translation>超时</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="225"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="230"/>
        <source>%1 ms</source>
        <translation>%1 ms</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="226"/>
        <source>闭锁点</source>
        <translation>闭锁点</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="227"/>
        <source>闭锁状态</source>
        <translation>闭锁状态</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="239"/>
        <source>关联遥测</source>
        <translation>关联遥测</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="242"/>
        <source>系数 %1</source>
        <translation>系数 %1</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="250"/>
        <source>异常</source>
        <translation>异常</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="252"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="283"/>
        <source>合并量</source>
        <translation>合并量</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="255"/>
        <source>公式</source>
        <translation>公式</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="260"/>
        <source>生成量</source>
        <translation>生成量</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="261"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="266"/>
        <source>表达式</source>
        <translation>表达式</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="262"/>
        <source>诊断</source>
        <translation>诊断</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="264"/>
        <source>合并计算生成量</source>
        <translation>合并计算生成量</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="265"/>
        <source>标识</source>
        <translation>标识</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="273"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="417"/>
        <source>全部点</source>
        <translation>全部点</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="292"/>
        <source>全部转发点</source>
        <translation>全部转发点</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="293"/>
        <source>遥信转发点</source>
        <translation>遥信转发点</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="294"/>
        <source>遥测转发点</source>
        <translation>遥测转发点</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="295"/>
        <source>遥控转发点</source>
        <translation>遥控转发点</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="296"/>
        <source>遥调转发点</source>
        <translation>遥调转发点</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="297"/>
        <source>合并计算量</source>
        <translation>合并计算量</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="309"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="325"/>
        <source>点名称</source>
        <translation>点名称</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="311"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="332"/>
        <source>起始 IOA</source>
        <translation>起始 IOA</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="312"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="327"/>
        <source>间隔</source>
        <translation>间隔</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="313"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="328"/>
        <source>设备</source>
        <translation>设备</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="314"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="329"/>
        <source>变比</source>
        <translation>变比</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="315"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="330"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="747"/>
        <source>单位</source>
        <translation>单位</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="316"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="331"/>
        <source>来源行</source>
        <translation>来源行</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="317"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="333"/>
        <source>工作表</source>
        <translation>工作表</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="339"/>
        <source>已识别</source>
        <translation>已识别</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="342"/>
        <source>来源工作表</source>
        <translation>来源工作表</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="343"/>
        <source>表头行</source>
        <translation>表头行</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="355"/>
        <source>存在无效点号</source>
        <translation>存在无效点号</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="356"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="366"/>
        <source>%1 行未导入</source>
        <translation>%1 行未导入</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="358"/>
        <source>检查点号是否为空或包含非数字字符</source>
        <translation>检查点号是否为空或包含非数字字符</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="365"/>
        <source>存在空点名称</source>
        <translation>存在空点名称</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="368"/>
        <source>补充点名称后重新加载文件</source>
        <translation>补充点名称后重新加载文件</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="375"/>
        <source>点号重复</source>
        <translation>点号重复</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="376"/>
        <source>%1 行重复</source>
        <translation>%1 行重复</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="378"/>
        <source>确保同一工作表中的点号唯一</source>
        <translation>确保同一工作表中的点号唯一</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="390"/>
        <source>主站点表浏览</source>
        <translation>主站点表浏览</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="417"/>
        <source>全部工作表</source>
        <translation>全部工作表</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="420"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="460"/>
        <source>遥信点</source>
        <translation>遥信点</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="422"/>
        <source>遥信表</source>
        <translation>遥信表</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="424"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="461"/>
        <source>遥测点</source>
        <translation>遥测点</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="426"/>
        <source>遥测表</source>
        <translation>遥测表</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="428"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="462"/>
        <source>遥控点</source>
        <translation>遥控点</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="430"/>
        <source>遥控表</source>
        <translation>遥控表</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="432"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="463"/>
        <source>遥调点</source>
        <translation>遥调点</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="434"/>
        <source>遥调表</source>
        <translation>遥调表</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="459"/>
        <source>全部主站点</source>
        <translation>全部主站点</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="475"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="487"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="638"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="746"/>
        <source>名称</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="476"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="488"/>
        <source>点类型</source>
        <translation>点类型</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="478"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="490"/>
        <source>基准值</source>
        <translation>基准值</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="479"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="491"/>
        <source>所属厂站</source>
        <translation>所属厂站</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="499"/>
        <source>CIM/E 实体</source>
        <translation>CIM/E 实体</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="501"/>
        <source>厂站 mRID</source>
        <translation>厂站 mRID</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="502"/>
        <source>厂站路径</source>
        <translation>厂站路径</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="510"/>
        <source>CIM/E 模型浏览</source>
        <translation>CIM/E 模型浏览</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="542"/>
        <source>遥测 FesYC</source>
        <translation>遥测 FesYC</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="545"/>
        <source>遥信 FesYX</source>
        <translation>遥信 FesYX</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="555"/>
        <source>%1 · 遥测 FesYC</source>
        <translation>%1 · 遥测 FesYC</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="557"/>
        <source>%1 · 遥信 FesYX</source>
        <translation>%1 · 遥信 FesYX</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="561"/>
        <source>全部实体</source>
        <translation>全部实体</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="565"/>
        <source>全部遥测 / 遥信实体</source>
        <translation>全部遥测 / 遥信实体</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="612"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="810"/>
        <source>节点索引</source>
        <translation>节点索引</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="612"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="636"/>
        <source>层级</source>
        <translation>层级</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="613"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="811"/>
        <source>父节点索引</source>
        <translation>父节点索引</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="614"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="811"/>
        <source>命名空间</source>
        <translation>命名空间</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="614"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="640"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="812"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="818"/>
        <source>文本</source>
        <translation>文本</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="627"/>
        <source>CCD 装置配置浏览</source>
        <translation>CCD 装置配置浏览</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="635"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="816"/>
        <source>节点</source>
        <translation>节点</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="637"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="817"/>
        <source>元素</source>
        <translation>元素</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="641"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="818"/>
        <source>属性</source>
        <translation>属性</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="648"/>
        <source>GOOSE 发布</source>
        <translation>GOOSE 发布</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="649"/>
        <source>GOOSE 订阅</source>
        <translation>GOOSE 订阅</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="650"/>
        <source>SV 发布</source>
        <translation>SV 发布</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="651"/>
        <source>SV 订阅</source>
        <translation>SV 订阅</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="652"/>
        <source>CRC</source>
        <translation>CRC</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="653"/>
        <source>扩展配置</source>
        <translation>扩展配置</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="686"/>
        <source>缺少配对文件：%1.%2（应与所选文件位于同一目录）。</source>
        <translation>缺少配对文件：%1.%2（应与所选文件位于同一目录）。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="688"/>
        <source>发现多个同名 %1 配对文件，请保留唯一配对文件。</source>
        <translation>发现多个同名 %1 配对文件，请保留唯一配对文件。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="699"/>
        <source>COMTRADE 录波浏览</source>
        <translation>COMTRADE 录波浏览</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="720"/>
        <source>厂站</source>
        <translation>厂站</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="720"/>
        <source>装置</source>
        <translation>装置</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="721"/>
        <source>版本</source>
        <translation>版本</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="721"/>
        <source>DAT 编码</source>
        <translation>DAT 编码</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="722"/>
        <source>频率 / Hz</source>
        <translation>频率 / Hz</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="722"/>
        <source>开始时间</source>
        <translation>开始时间</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="723"/>
        <source>触发时间</source>
        <translation>触发时间</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="723"/>
        <source>采样数</source>
        <translation>采样数</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="724"/>
        <source>CFG 文件</source>
        <translation>CFG 文件</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="725"/>
        <source>DAT 文件</source>
        <translation>DAT 文件</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="727"/>
        <source>录波信息</source>
        <translation>录波信息</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="728"/>
        <source>项目</source>
        <translation>项目</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="728"/>
        <source>值</source>
        <translation>值</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="732"/>
        <source>模拟量</source>
        <translation>模拟量</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="734"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="741"/>
        <source>回路</source>
        <translation>回路</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="734"/>
        <source>一次值</source>
        <translation>一次值</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="735"/>
        <source>二次值</source>
        <translation>二次值</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="736"/>
        <source>偏移 / μs</source>
        <translation>偏移 / μs</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="740"/>
        <source>状态量</source>
        <translation>状态量</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="742"/>
        <source>正常状态</source>
        <translation>正常状态</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="744"/>
        <source>通道</source>
        <translation>通道</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="745"/>
        <source>通道号</source>
        <translation>通道号</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="746"/>
        <source>相别</source>
        <translation>相别</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="751"/>
        <source>采样率</source>
        <translation>采样率</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="752"/>
        <source>采样率 / Hz</source>
        <translation>采样率 / Hz</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="752"/>
        <source>结束采样号</source>
        <translation>结束采样号</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="753"/>
        <source>采样号</source>
        <translation>采样号</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="754"/>
        <source>相对时间 / s</source>
        <translation>相对时间 / s</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="779"/>
        <source>采样数据（a × 原始值 + b）</source>
        <translation>采样数据（a × 原始值 + b）</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="790"/>
        <source>SVG 结构浏览</source>
        <translation>SVG 结构浏览</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="816"/>
        <source>父节点</source>
        <translation>父节点</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="819"/>
        <source>全部节点（文档顺序）</source>
        <translation>全部节点（文档顺序）</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="820"/>
        <source>分组</source>
        <translation>分组</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="883"/>
        <source>不支持的文件类型。</source>
        <translation>不支持的文件类型。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="59"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="202"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="275"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="400"/>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="534"/>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="64"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="69"/>
        <source>遥信</source>
        <translation>遥信</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="76"/>
        <source>已更新</source>
        <translation>已更新</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="77"/>
        <source>已取消</source>
        <translation>已取消</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="78"/>
        <source>已超时</source>
        <translation>已超时</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="79"/>
        <source>已拒绝</source>
        <translation>已拒绝</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="81"/>
        <source>未知结果</source>
        <translation>未知结果</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="639"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="88"/>
        <source>关联</source>
        <translation>关联</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="90"/>
        <source>模型查询</source>
        <translation>模型查询</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="92"/>
        <source>读取</source>
        <translation>读取</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="94"/>
        <source>写入</source>
        <translation>写入</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="96"/>
        <source>报告控制</source>
        <translation>报告控制</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="100"/>
        <source>数据变化</source>
        <translation>数据变化</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="102"/>
        <source>总召</source>
        <translation>总召</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="104"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="106"/>
        <source>原始报文</source>
        <translation>原始报文</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="627"/>
        <source>无法建立工程模型快照</source>
        <translation>无法建立工程模型快照</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="632"/>
        <source>无法完整读取工程模型文件</source>
        <translation>无法完整读取工程模型文件</translation>
    </message>
    <message>
        <location filename="../../modules/iec61850/client/iec61850clientcontroller.cpp" line="709"/>
        <location filename="../../modules/iec61850/server/iec61850servercontroller.cpp" line="645"/>
        <source>文件中没有可用的 IED</source>
        <translation>文件中没有可用的 IED</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="831"/>
        <source>DWG 图纸浏览</source>
        <translation>DWG 图纸浏览</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="835"/>
        <source>无法读取 DWG 文件。</source>
        <translation>无法读取 DWG 文件。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowseradapter.cpp" line="840"/>
        <source>文件不是有效的 DWG 图纸。</source>
        <translation>文件不是有效的 DWG 图纸。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/dwgscene.cpp" line="368"/>
        <source>无法读取 LibreDWG 导出的图形数据。</source>
        <translation>无法读取 LibreDWG 导出的图形数据。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/dwgscene.cpp" line="454"/>
        <source>LibreDWG 导出的 DXF 数据格式无效。</source>
        <translation>LibreDWG 导出的 DXF 数据格式无效。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/dwgscene.cpp" line="582"/>
        <source>图纸中没有可显示的模型空间图元。</source>
        <translation>图纸中没有可显示的模型空间图元。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowsercontroller.cpp" line="15"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="37"/>
        <source>%1 B</source>
        <translation>%1 B</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowsercontroller.cpp" line="17"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="39"/>
        <source>%1 KB</source>
        <translation>%1 KB</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/filebrowsercontroller.cpp" line="18"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="40"/>
        <source>%1 MB</source>
        <translation>%1 MB</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/validationissuemodel.cpp" line="12"/>
        <source>通过</source>
        <translation>通过</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/validationissuemodel.cpp" line="13"/>
        <source>提示</source>
        <translation>提示</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="29"/>
        <location filename="../../modules/network/info/networkinfomodels.cpp" line="15"/>
        <source>已禁用</source>
        <translation>已禁用</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="31"/>
        <location filename="../../modules/network/info/networkinfomodels.cpp" line="17"/>
        <source>已启用，未连接</source>
        <translation>已启用，未连接</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfocontroller.cpp" line="32"/>
        <location filename="../../modules/network/info/networkinfomodels.cpp" line="18"/>
        <source>已连接</source>
        <translation>已连接</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfomodels.cpp" line="67"/>
        <source>未知</source>
        <translation>未知</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfomodels.cpp" line="68"/>
        <source>已启用</source>
        <translation>已启用</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfomodels.cpp" line="69"/>
        <source>已关闭</source>
        <translation>已关闭</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfomodels.cpp" line="137"/>
        <source>在链路上</source>
        <translation>在链路上</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfoprovider.cpp" line="48"/>
        <source>默认路由</source>
        <translation>默认路由</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfoprovider.cpp" line="50"/>
        <source>直连</source>
        <translation>直连</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfoprovider.cpp" line="51"/>
        <source>系统</source>
        <translation>系统</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfoprovider.cpp" line="51"/>
        <source>静态</source>
        <translation>静态</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfoprovider.cpp" line="141"/>
        <source>部分网卡详细信息读取失败（错误码 %1）。</source>
        <translation>部分网卡详细信息读取失败（错误码 %1）。</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfoprovider.cpp" line="170"/>
        <location filename="../../modules/network/info/networkinfoprovider.cpp" line="176"/>
        <location filename="../../modules/network/info/networkinfoprovider.cpp" line="241"/>
        <source>IPv4 路由表读取失败。</source>
        <translation>IPv4 路由表读取失败。</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/networkinfoprovider.cpp" line="288"/>
        <source>当前平台暂不支持读取 IPv4 路由表。</source>
        <translation>当前平台暂不支持读取 IPv4 路由表。</translation>
    </message>
</context>
<context>
    <name>RouteTableCard</name>
    <message>
        <location filename="../../modules/network/info/RouteTableCard.qml" line="38"/>
        <source>IPv4 路由表</source>
        <translation>IPv4 路由表</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/RouteTableCard.qml" line="47"/>
        <source>按网卡筛选路由</source>
        <translation>按网卡筛选路由</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/RouteTableCard.qml" line="54"/>
        <source>搜索目标网络或网关</source>
        <translation>搜索目标网络或网关</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/RouteTableCard.qml" line="58"/>
        <source>刷新</source>
        <translation>刷新</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/RouteTableCard.qml" line="59"/>
        <source>导出</source>
        <translation>导出</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/RouteTableCard.qml" line="77"/>
        <source>目标网络</source>
        <translation>目标网络</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/RouteTableCard.qml" line="78"/>
        <source>子网掩码</source>
        <translation>子网掩码</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/RouteTableCard.qml" line="79"/>
        <source>网关</source>
        <translation>网关</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/RouteTableCard.qml" line="80"/>
        <source>接口</source>
        <translation>接口</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/RouteTableCard.qml" line="81"/>
        <source>源 IP</source>
        <translation>源 IP</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/RouteTableCard.qml" line="82"/>
        <source>跃点数</source>
        <translation>跃点数</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/RouteTableCard.qml" line="83"/>
        <source>类型</source>
        <translation>类型</translation>
    </message>
    <message>
        <location filename="../../modules/network/info/RouteTableCard.qml" line="119"/>
        <source>当前未读取到匹配的 IPv4 路由</source>
        <translation>当前未读取到匹配的 IPv4 路由</translation>
    </message>
</context>
<context>
    <name>ScdFileBrowser</name>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="43"/>
        <source>名称</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="46"/>
        <source>数据类型</source>
        <translation>数据类型</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="47"/>
        <source>描述</source>
        <translation>描述</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="49"/>
        <source>映射状态</source>
        <translation>映射状态</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="83"/>
        <source>模型树</source>
        <translation>模型树</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="91"/>
        <source>逻辑模型</source>
        <translation>逻辑模型</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="102"/>
        <source>搜索 IED、LD、LN、DO…</source>
        <translation>搜索 IED、LD、LN、DO…</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="231"/>
        <source>打开 SCL 文件开始浏览</source>
        <translation>打开 SCL 文件开始浏览</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="275"/>
        <source>模型详情</source>
        <translation>模型详情</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="282"/>
        <source>重置筛选</source>
        <translation>重置筛选</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="290"/>
        <source>隐藏右栏</source>
        <translation>隐藏右栏</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="291"/>
        <source>显示右栏</source>
        <translation>显示右栏</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="302"/>
        <source>复制当前位置</source>
        <translation>复制当前位置</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="323"/>
        <source>当前位置：%1</source>
        <translation>当前位置：%1</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="324"/>
        <source>请选择模型节点</source>
        <translation>请选择模型节点</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="370"/>
        <source>IEC 61850 SCL 模型节点</source>
        <translation>IEC 61850 SCL 模型节点</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="450"/>
        <source>数据对象列表（Data Objects）</source>
        <translation>数据对象列表（Data Objects）</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="589"/>
        <source>关联信息</source>
        <translation>关联信息</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="604"/>
        <source>%1 个关联，%2 个成员</source>
        <translation>%1 个关联，%2 个成员</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="612"/>
        <source>报告触发条件</source>
        <translation>报告触发条件</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="613"/>
        <source>通信地址</source>
        <translation>通信地址</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="673"/>
        <source>文件信息</source>
        <translation>文件信息</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="698"/>
        <source>未打开文件</source>
        <translation>未打开文件</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="710"/>
        <source>Edition %1 · %2</source>
        <translation>Edition %1 · %2</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="729"/>
        <source>IED 数量</source>
        <translation>IED 数量</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="730"/>
        <source>LD 数量</source>
        <translation>LD 数量</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="731"/>
        <source>LN 数量</source>
        <translation>LN 数量</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="732"/>
        <source>DO 数量</source>
        <translation>DO 数量</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="759"/>
        <source>修改时间：%1</source>
        <translation>修改时间：%1</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ScdFileBrowser.qml" line="768"/>
        <source>路径：%1</source>
        <translation>路径：%1</translation>
    </message>
</context>
<context>
    <name>ScdViewerController</name>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="170"/>
        <source>正在解析当前文件，请稍候。</source>
        <translation>正在解析当前文件，请稍候。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="175"/>
        <source>请选择本地 SCL 文件。</source>
        <translation>请选择本地 SCL 文件。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="183"/>
        <source>暂不支持该文件类型，请选择 SCD、CID、ICD 或 SSD 文件。</source>
        <translation>暂不支持该文件类型，请选择 SCD、CID、ICD 或 SSD 文件。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="194"/>
        <source>正在解析 %1…</source>
        <translation>正在解析 %1…</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="231"/>
        <source>文件解析完成后才能关闭。</source>
        <translation>文件解析完成后才能关闭。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="273"/>
        <source>基础校验完成：%1 个错误，%2 个警告。</source>
        <translation>基础校验完成：%1 个错误，%2 个警告。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="305"/>
        <source>未能在模型树中定位 %1。</source>
        <translation>未能在模型树中定位 %1。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="310"/>
        <source>已定位校验问题：%1。</source>
        <translation>已定位校验问题：%1。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="368"/>
        <source>文件解析失败。</source>
        <translation>文件解析失败。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="382"/>
        <source>解析完成：%1 个 IED，%2 个 DataSet，%3 个 ReportControl。</source>
        <translation>解析完成：%1 个 IED，%2 个 DataSet，%3 个 ReportControl。</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="425"/>
        <source>未配置</source>
        <translation>未配置</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="452"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="470"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="480"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="490"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="499"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="511"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="521"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="531"/>
        <source>类型</source>
        <translation>类型</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="452"/>
        <source>IED（智能电子设备）</source>
        <translation>IED（智能电子设备）</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="453"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="471"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="500"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="512"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="522"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="532"/>
        <source>名称</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="453"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="482"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="494"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="501"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="512"/>
        <source>描述</source>
        <translation>描述</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="454"/>
        <source>制造商</source>
        <translation>制造商</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="454"/>
        <source>设备类型</source>
        <translation>设备类型</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="455"/>
        <source>配置版本</source>
        <translation>配置版本</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="456"/>
        <source>AccessPoint</source>
        <translation>AccessPoint</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="457"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="472"/>
        <source>LD 数量</source>
        <translation>LD 数量</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="458"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="473"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="483"/>
        <source>LN 数量</source>
        <translation>LN 数量</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="471"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="482"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="493"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="513"/>
        <source>所属 IED</source>
        <translation>所属 IED</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="480"/>
        <source>LD（逻辑设备）</source>
        <translation>LD（逻辑设备）</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="481"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="492"/>
        <source>inst</source>
        <translation>inst</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="481"/>
        <source>ldName</source>
        <translation>ldName</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="484"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="495"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="504"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="517"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="529"/>
        <source>SCL 路径</source>
        <translation>SCL 路径</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="490"/>
        <source>LN（逻辑节点）</source>
        <translation>LN（逻辑节点）</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="491"/>
        <source>lnClass</source>
        <translation>lnClass</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="492"/>
        <source>prefix</source>
        <translation>prefix</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="493"/>
        <source>lnType</source>
        <translation>lnType</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="494"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="514"/>
        <source>所属 LD</source>
        <translation>所属 LD</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="499"/>
        <source>DO（数据对象）</source>
        <translation>DO（数据对象）</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="500"/>
        <source>CDC</source>
        <translation>CDC</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="501"/>
        <source>数据类型</source>
        <translation>数据类型</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="502"/>
        <source>DA / BDA 数量</source>
        <translation>DA / BDA 数量</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="503"/>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="515"/>
        <source>所属 LN</source>
        <translation>所属 LN</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/scdviewercontroller.cpp" line="516"/>
        <source>成员数量</source>
        <translation>成员数量</translation>
    </message>
</context>
<context>
    <name>SettingsPage</name>
    <message>
        <location filename="../../services/settings/SettingsPage.qml" line="10"/>
        <source>Settings</source>
        <translation>设置</translation>
    </message>
    <message>
        <location filename="../../services/settings/SettingsPage.qml" line="23"/>
        <location filename="../../services/settings/SettingsPage.qml" line="109"/>
        <source>Export diagnostic bundle</source>
        <translation>导出诊断包</translation>
    </message>
    <message>
        <location filename="../../services/settings/SettingsPage.qml" line="26"/>
        <source>ZIP archive (*.zip)</source>
        <translation>ZIP 压缩包 (*.zip)</translation>
    </message>
    <message>
        <location filename="../../services/settings/SettingsPage.qml" line="38"/>
        <source>Application preferences</source>
        <translation>应用偏好设置</translation>
    </message>
    <message>
        <location filename="../../services/settings/SettingsPage.qml" line="42"/>
        <location filename="../../services/settings/SettingsPage.qml" line="54"/>
        <source>Interface language</source>
        <translation>界面语言</translation>
    </message>
    <message>
        <location filename="../../services/settings/SettingsPage.qml" line="52"/>
        <source>Follow system</source>
        <translation>跟随系统</translation>
    </message>
    <message>
        <location filename="../../services/settings/SettingsPage.qml" line="66"/>
        <source>Changes apply immediately. Active connections and workspace data are preserved.</source>
        <translation>切换立即生效，保留当前连接与工作区数据。</translation>
    </message>
    <message>
        <location filename="../../services/settings/SettingsPage.qml" line="74"/>
        <source>Could not load the language resources. The previous language is still active.</source>
        <translation>无法加载语言资源，已保留之前的语言。</translation>
    </message>
    <message>
        <location filename="../../services/settings/SettingsPage.qml" line="80"/>
        <source>Diagnostics</source>
        <translation>诊断</translation>
    </message>
    <message>
        <location filename="../../services/settings/SettingsPage.qml" line="95"/>
        <source>Process logs are stored in the application data directory. The diagnostic bundle contains logs and a basic environment summary, but not settings or opened documents.</source>
        <translation>进程日志保存在应用数据目录中。诊断包包含日志和基本环境摘要，不包含设置或已打开的文档。</translation>
    </message>
    <message>
        <location filename="../../services/settings/SettingsPage.qml" line="103"/>
        <source>Open log directory</source>
        <translation>打开日志目录</translation>
    </message>
    <message>
        <location filename="../../services/settings/SettingsPage.qml" line="119"/>
        <source>Log directory opened.</source>
        <translation>已打开日志目录。</translation>
    </message>
    <message>
        <location filename="../../services/settings/SettingsPage.qml" line="121"/>
        <source>Diagnostic bundle exported.</source>
        <translation>诊断包已导出。</translation>
    </message>
    <message>
        <location filename="../../services/settings/SettingsPage.qml" line="124"/>
        <source>Operation failed: %1</source>
        <translation>操作失败：%1</translation>
    </message>
    <message>
        <location filename="../../services/settings/SettingsPage.qml" line="123"/>
        <source>Exporting diagnostic bundle…</source>
        <translation>正在导出诊断包…</translation>
    </message>
</context>
<context>
    <name>StartupModeSelector</name>
    <message>
        <location filename="../../qml/StartupModeSelector.qml" line="11"/>
        <source>选择本次要使用的工作模式</source>
        <translation>选择本次要使用的工作模式</translation>
    </message>
    <message>
        <location filename="../../qml/StartupModeSelector.qml" line="51"/>
        <source>选择工作模式</source>
        <translation>选择工作模式</translation>
    </message>
    <message>
        <location filename="../../qml/StartupModeSelector.qml" line="220"/>
        <source>进入工作区</source>
        <translation>进入工作区</translation>
    </message>
</context>
<context>
    <name>StructuredFileBrowser</name>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="23"/>
        <source>异常</source>
        <translation>异常</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="23"/>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="381"/>
        <source>错误</source>
        <translation>错误</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="25"/>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="381"/>
        <source>警告</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="105"/>
        <source>%1 · %2 · 修改时间 %3</source>
        <translation>%1 · %2 · 修改时间 %3</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="144"/>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="350"/>
        <source>%1 条记录</source>
        <translation>%1 条记录</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="183"/>
        <source>工作表</source>
        <translation>工作表</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="184"/>
        <source>模型树</source>
        <translation>模型树</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="185"/>
        <source>录波数据</source>
        <translation>录波数据</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="186"/>
        <source>图形结构</source>
        <translation>图形结构</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="187"/>
        <source>配置分区</source>
        <translation>配置分区</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="187"/>
        <source>点表分类</source>
        <translation>点表分类</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="197"/>
        <source>搜索厂站、点名、mRID…</source>
        <translation>搜索厂站、点名、mRID…</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="199"/>
        <source>搜索当前分类…</source>
        <translation>搜索当前分类…</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="199"/>
        <source>搜索点号、描述、Reference…</source>
        <translation>搜索点号、描述、Reference…</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="284"/>
        <source>主要分类</source>
        <translation>主要分类</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="286"/>
        <source>次要分类</source>
        <translation>次要分类</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="288"/>
        <source>诊断</source>
        <translation>诊断</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="344"/>
        <source>CIM/E 标准化实体 · PowerCommCore 解析结果</source>
        <translation>CIM/E 标准化实体 · PowerCommCore 解析结果</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="366"/>
        <source>%1（%2 条）</source>
        <translation>%1（%2 条）</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="380"/>
        <source>全部状态</source>
        <translation>全部状态</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="380"/>
        <source>正常</source>
        <translation>正常</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="380"/>
        <source>已识别</source>
        <translation>已识别</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="386"/>
        <source>重置筛选</source>
        <translation>重置筛选</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="394"/>
        <source>隐藏右栏</source>
        <translation>隐藏右栏</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="394"/>
        <source>显示右栏</source>
        <translation>显示右栏</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="479"/>
        <source>当前筛选没有记录</source>
        <translation>当前筛选没有记录</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="506"/>
        <source>来源字段</source>
        <translation>来源字段</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="506"/>
        <source>记录详情</source>
        <translation>记录详情</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="514"/>
        <source>标准视图</source>
        <translation>标准视图</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="514"/>
        <source>来源视图</source>
        <translation>来源视图</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="580"/>
        <source>校验摘要</source>
        <translation>校验摘要</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="622"/>
        <source>已解析；尚无独立业务校验规则</source>
        <translation>已解析；尚无独立业务校验规则</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/StructuredFileBrowser.qml" line="622"/>
        <source>未发现需要处理的问题</source>
        <translation>未发现需要处理的问题</translation>
    </message>
</context>
<context>
    <name>SvgFileBrowser</name>
    <message>
        <location filename="../../modules/fileanalysis/SvgFileBrowser.qml" line="57"/>
        <source>SVG 原图 · 滚轮缩放，按住拖动</source>
        <translation>SVG 原图 · 滚轮缩放，按住拖动</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/SvgFileBrowser.qml" line="62"/>
        <source>缩小</source>
        <translation>缩小</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/SvgFileBrowser.qml" line="72"/>
        <source>放大</source>
        <translation>放大</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/SvgFileBrowser.qml" line="78"/>
        <source>适应窗口</source>
        <translation>适应窗口</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/SvgFileBrowser.qml" line="167"/>
        <source>无法显示此 SVG 图像。可切换到结构视图查看节点与属性。</source>
        <translation>无法显示此 SVG 图像。可切换到结构视图查看节点与属性。</translation>
    </message>
</context>
<context>
    <name>TableFilterHeader</name>
    <message>
        <location filename="../../qml/components/TableFilterHeader.qml" line="404"/>
        <source>显示全部列</source>
        <translation>显示全部列</translation>
    </message>
</context>
<context>
    <name>ThemeMenuButton</name>
    <message>
        <location filename="../../qml/ThemeMenuButton.qml" line="24"/>
        <source>切换主题</source>
        <translation>切换主题</translation>
    </message>
    <message>
        <location filename="../../qml/ThemeMenuButton.qml" line="51"/>
        <source>主题模式</source>
        <translation>主题模式</translation>
    </message>
</context>
<context>
    <name>ThemeModeList</name>
    <message>
        <location filename="../../qml/ThemeModeList.qml" line="15"/>
        <source>标准模式</source>
        <translation>标准模式</translation>
    </message>
    <message>
        <location filename="../../qml/ThemeModeList.qml" line="20"/>
        <source>浅色模式</source>
        <translation>浅色模式</translation>
    </message>
    <message>
        <location filename="../../qml/ThemeModeList.qml" line="25"/>
        <source>深色模式</source>
        <translation>深色模式</translation>
    </message>
</context>
<context>
    <name>ValidationIssuesPanel</name>
    <message>
        <location filename="../../modules/fileanalysis/ValidationIssuesPanel.qml" line="84"/>
        <source>文件校验结果</source>
        <translation>文件校验结果</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ValidationIssuesPanel.qml" line="90"/>
        <source>筛选问题并定位到对应模型节点或数据记录</source>
        <translation>筛选问题并定位到对应模型节点或数据记录</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ValidationIssuesPanel.qml" line="111"/>
        <location filename="../../modules/fileanalysis/ValidationIssuesPanel.qml" line="188"/>
        <source>错误</source>
        <translation>错误</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ValidationIssuesPanel.qml" line="112"/>
        <location filename="../../modules/fileanalysis/ValidationIssuesPanel.qml" line="188"/>
        <source>警告</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ValidationIssuesPanel.qml" line="113"/>
        <location filename="../../modules/fileanalysis/ValidationIssuesPanel.qml" line="188"/>
        <source>提示</source>
        <translation>提示</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ValidationIssuesPanel.qml" line="165"/>
        <source>搜索规则、对象或问题描述…</source>
        <translation>搜索规则、对象或问题描述…</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ValidationIssuesPanel.qml" line="188"/>
        <source>全部级别</source>
        <translation>全部级别</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ValidationIssuesPanel.qml" line="197"/>
        <source>共显示 %1 个校验条目</source>
        <translation>共显示 %1 个校验条目</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ValidationIssuesPanel.qml" line="282"/>
        <source>对象：%1</source>
        <translation>对象：%1</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ValidationIssuesPanel.qml" line="283"/>
        <source>对象：当前文件</source>
        <translation>对象：当前文件</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ValidationIssuesPanel.qml" line="291"/>
        <source>建议：%1</source>
        <translation>建议：%1</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ValidationIssuesPanel.qml" line="292"/>
        <source>建议：结合规则说明检查源文件</source>
        <translation>建议：结合规则说明检查源文件</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ValidationIssuesPanel.qml" line="304"/>
        <source>定位</source>
        <translation>定位</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ValidationIssuesPanel.qml" line="304"/>
        <source>仅提示</source>
        <translation>仅提示</translation>
    </message>
    <message>
        <location filename="../../modules/fileanalysis/ValidationIssuesPanel.qml" line="334"/>
        <source>当前筛选没有校验条目</source>
        <translation>当前筛选没有校验条目</translation>
    </message>
</context>
<context>
    <name>Iec104TriagePopup</name>
    <message>
        <location filename="../../modules/iec104/client/Iec104TriagePopup.qml" line="21"/>
        <source>问题排查</source>
        <translation>问题排查</translation>
    </message>
    <message>
        <location filename="../../modules/iec104/client/Iec104TriagePopup.qml" line="78"/>
        <source>关闭</source>
        <translation>关闭</translation>
    </message>
</context>
<context>
    <name>Iec103MasterController</name>
    <message>
        <source>FUN %1 / INF %2 · %3</source>
        <translation>FUN %1 / INF %2 · %3</translation>
    </message>
</context>
</TS>
