import { useEffect, useMemo, useState } from "react";
import {
  IconActivity, IconArrowLeft, IconArrowsExchange, IconCheck, IconChevronDown,
  IconChevronRight, IconChevronUp, IconCircleCheckFilled, IconClipboardList, IconDeviceDesktop, IconDownload,
  IconInfoCircle, IconMoon, IconPalette, IconPlayerPlay, IconPlugConnected,
  IconSearch, IconSun, IconUnlink,
} from "@tabler/icons-react";
import { IoaEditor } from "./App.jsx";

// Prototype coverage is deliberately separate from executable Engine cases.
const groups = [
  { id: "link", name: "链路与传输", note: "TCP、U/S/I 帧、序号与定时器", cases: [
    ["LINK-01", "连接与 STARTDT", "U 帧", "action", "建立 TCP 后发送 STARTDT act", "收到 STARTDT con，进入数据传输状态", "U 帧与会话状态"],
    ["LINK-02", "STOPDT 与恢复传输", "U 帧", "planned", "发送 STOPDT act，再次发送 STARTDT act", "停止期间无 I 帧传输；恢复确认后继续", "两次确认与 I 帧时序"],
    ["LINK-03", "TESTFR 链路测试", "U 帧", "action", "发送 TESTFR act", "在规定等待时间内收到 TESTFR con", "测试帧及 t3 时序"],
    ["LINK-04", "I/S 帧序号与确认", "I / S 帧", "planned", "连续发送及接收 I 帧，观察 S 帧", "N(S)、N(R) 连续且确认窗口符合配置", "原始 APDU 与收发序号"],
    ["LINK-05", "t0 / t1 / t2 / t3、k / w", "链路参数", "planned", "分别制造连接、确认和空闲边界", "超时、确认与窗口行为符合配置", "计时点、帧序列与断链原因"],
    ["LINK-06", "断链、重连与会话隔离", "生命周期", "action", "断开链路后重新连接", "新会话独立启动，不重放有副作用命令", "两次会话标识与状态迁移"],
  ] },
  { id: "monitor", name: "采集与监视方向", note: "总召、遥信、遥测、时标与品质", cases: [
    ["DATA-01", "总召单点值核对", "C_IC_NA_1 · M_SP_NA_1", "case", "发起 QOI=20 总召，核对指定 IOA", "收到 COT=20 的期望单点值及总召结束", "总召请求、点值、品质与结束事件", 1],
    ["DATA-02", "总召短浮点值核对", "C_IC_NA_1 · M_ME_NC_1", "case", "发起 QOI=20 总召，核对指定 IOA", "收到 COT=20 的期望浮点值及总召结束", "总召请求、点值、品质与结束事件", 13],
    ["DATA-03", "双点、步位置与位串", "TI 3 / 5 / 7", "planned", "召唤并核对多种状态对象", "类型、值域与点号映射一致", "ASDU 类型、IOA、值与品质"],
    ["DATA-04", "归一化、标度化与累计量", "TI 9 / 11 / 15 / 21", "planned", "召唤与自发变化，比较量程和计数", "数值编码、累计量限定词与传送原因正确", "原始值、工程值与限定词"],
    ["DATA-05", "自发、周期与背景上送", "COT 1 / 2 / 3", "planned", "在从站触发不同上送方式", "原因、对象与上送时序可区分", "COT、时序与原始帧"],
    ["DATA-06", "带时标信息", "CP56Time2a", "planned", "接收带时标遥信或遥测", "时标有效位、时间值及本机接收时间可核对", "原始时标与解码时间"],
    ["DATA-07", "SQ、多对象与品质位", "VSQ / QDS", "planned", "发送连续与离散 IOA、置 IV/NT/SB/BL", "对象数、地址增长及品质位逐项保留", "VSQ、IOA 和每个对象的 QDS"],
    ["DATA-08", "客户端上送单点与短浮点", "TI 1 / 13", "action", "在指定测试拓扑中由客户端发送监视方向对象", "远端接收与方向处理需人工核验", "请求、原始 ASDU 与远端接收记录"],
  ] },
  { id: "control", name: "遥控与遥调", note: "预置、执行、撤销、确认与反馈", cases: [
    ["CTRL-01", "单点双步遥控", "C_SC_NA_1 · TI 45", "case", "对指定 IOA 发送预置与执行", "两阶段均收到肯定确认", "预置、执行确认与关联反馈", 45],
    ["CTRL-02", "短浮点双步遥调", "C_SE_NC_1 · TI 50", "case", "对指定 IOA 发送预置与执行", "两阶段均收到肯定确认", "预置、执行确认与关联反馈", 50],
    ["CTRL-03", "双点、升降与其余设点类型", "TI 46–49 / 51", "planned", "选择并执行各控制类型", "限定词、值域及确认与反馈对应", "两阶段命令和返回 ASDU"],
    ["CTRL-04", "单步预置、执行与撤销", "ACTCON / DEACTCON", "action", "分别提交预置、执行与撤销命令", "各阶段响应可观察；完整自动判定待接入", "P/N 位、COT 与阶段时序"],
    ["CTRL-06", "否定确认与命令超时", "ACTCON / 超时", "planned", "对无效 IOA 和超时场景操作", "否定确认或超时被清晰区分", "错误原因、P/N 位与等待时序"],
    ["CTRL-05", "带时标命令", "TI 58–64", "planned", "发送带时标控制并核对时限", "时标、执行窗口及反馈一致", "命令时标与确认时间"],
  ] },
  { id: "system", name: "系统与公共 ASDU", note: "地址、传送原因、校时与系统命令", cases: [
    ["SYS-01", "时钟同步", "C_CS_NA_1 · TI 103", "action", "发送时钟同步命令", "确认和从站时间需人工核验", "请求、确认与校时前后时间"],
    ["SYS-02", "读命令与电度总召", "TI 101 / 102", "planned", "按 IOA 或召唤限定词读取", "返回对象、传送原因与终止标志正确", "请求限定词及返回 ASDU"],
    ["SYS-03", "复位进程与初始化结束", "TI 70 / 105", "planned", "发送复位进程并观察初始化结束", "复位确认与初始化标志相符", "复位请求和初始化事件"],
    ["SYS-04", "CA、IOA、COT 与 TEST/P/N", "ASDU 公共头", "planned", "覆盖地址边界和肯定、否定、测试位", "各字段不串扰且错误地址有明确响应", "ASDU 头字段及错误码"],
    ["SYS-05", "测试命令", "C_TS_TA_1 · TI 107", "planned", "发送带时标测试命令", "测试响应与时标、序号一致", "请求与响应 ASDU"],
  ] },
  { id: "extension", name: "参数、文件与互操作", note: "可选服务及设备能力协商", cases: [
    ["EXT-01", "参数读写与激活", "TI 110–113", "planned", "读取、写入并激活参数", "阶段确认、参数值与失败原因可追溯", "参数 ASDU 与激活响应"],
    ["EXT-02", "目录与文件传输", "TI 120–127", "planned", "请求目录、文件、节和段", "节顺序、校验及完成确认正确", "目录、段序号及确认"],
    ["EXT-03", "不同从站与地址配置", "互操作", "planned", "切换 CA、IOA 宽度及设备能力", "只启用双方明确支持的服务", "能力记录与链路配置"],
  ] },
  { id: "negative", name: "异常与边界", note: "错误帧、非法时序、丢包与中断", cases: [
    ["NEG-01", "非法长度与控制域", "APDU 格式", "planned", "注入格式错误的 APDU", "拒绝或断链行为可观察，不误判成功", "原始帧、错误和会话状态"],
    ["NEG-02", "非法时序与序号", "I / S / U 帧", "planned", "在 STOPDT 或错误序号下发送数据", "状态机与确认行为符合规定", "帧序、计时与断链原因"],
    ["NEG-03", "断线、超时、取消与证据截断", "测试生命周期", "planned", "运行中断开或取消、制造证据上限", "结果保持失败或未判定，截断可观察", "运行状态、丢失计数与导出清单"],
  ] },
];

const allCases = groups.flatMap((group) => group.cases.map(([id, title, code, support, stimulus, expected, evidence, typeId]) => ({
  id, title, code, support, stimulus, expected, evidence, typeId, groupId: group.id, groupName: group.name,
})));
const supportLabel = { case: "引擎用例", action: "基础动作", planned: "待接入" };
const groupPrecondition = {
  link: "确认目标端口可达，记录 t0–t3、k/w 和重连策略。",
  monitor: "确认被测从站点表、CA、IOA、类型和值及总召响应范围。",
  control: "确认命令权限、命令 IOA、执行方式和对应反馈点。",
  system: "确认被测设备支持的系统命令、地址与时间基准。",
  extension: "确认可选服务已启用，并准备合成参数或文件数据。",
  negative: "在隔离测试环境中确认异常注入许可及恢复步骤。",
};
const defaultIoa = (item) => item.typeId === 45 || item.typeId === 50 ? 24577 : 1001;
const displayTime = () => new Date().toLocaleTimeString("zh-CN", { hour12: false });

export function ClientApp({ onBack }) {
  const [theme, setTheme] = useState(() => localStorage.getItem("iec104-prototype-theme") === "dark" ? "dark" : "light");
  const [themeOpen, setThemeOpen] = useState(false);
  const [endpoint, setEndpoint] = useState("192.0.2.10");
  const [port, setPort] = useState("2404");
  const [ca, setCa] = useState("1");
  const [localAddress, setLocalAddress] = useState("");
  const [connected, setConnected] = useState(false);
  const [connectionExpanded, setConnectionExpanded] = useState(true);
  const [selectedId, setSelectedId] = useState("DATA-01");
  const [openGroups, setOpenGroups] = useState({ monitor: true });
  const [query, setQuery] = useState("");
  const [ioa, setIoa] = useState(1001);
  const [expectedValue, setExpectedValue] = useState("1");
  const [timeout, setTimeoutValue] = useState("5000");
  const [tab, setTab] = useState("plan");
  const [previewedId, setPreviewedId] = useState(null);
  const [events, setEvents] = useState([]);
  const [eventQuery, setEventQuery] = useState("");
  const [communicationEvents, setCommunicationEvents] = useState([]);
  const [communicationQuery, setCommunicationQuery] = useState("");
  const [communicationCategory, setCommunicationCategory] = useState("all");
  const [selectedCommunicationId, setSelectedCommunicationId] = useState(null);
  const [notice, setNotice] = useState("选择测试项，核对前置条件与预期证据");
  const [error, setError] = useState("");

  useEffect(() => { localStorage.setItem("iec104-prototype-theme", theme); }, [theme]);
  const selected = allCases.find((item) => item.id === selectedId);
  const filtered = useMemo(() => {
    const term = query.trim().toLowerCase();
    return groups.map((group) => ({ ...group, cases: allCases.filter((item) => item.groupId === group.id &&
      (!term || `${item.id} ${item.title} ${item.code} ${group.name}`.toLowerCase().includes(term))) }))
      .filter((group) => group.cases.length);
  }, [query]);
  const matchingEvents = events.filter((event) => `${event.time} ${event.title} ${event.detail}`.toLowerCase().includes(eventQuery.toLowerCase()));
  const visibleCommunicationEvents = communicationEvents.filter((event) =>
    (communicationCategory === "all" || event.category === communicationCategory)
    && `${event.time} ${event.category} ${event.detail}`.toLowerCase().includes(communicationQuery.toLowerCase()));
  const selectedCommunication = visibleCommunicationEvents.find((event) => event.id === selectedCommunicationId);
  const validEndpoint = endpoint.trim().length > 0 && Number(port) >= 1 && Number(port) <= 65535 && Number(ca) >= 1 && Number(ca) <= 65535;
  const validCase = Number(ioa) >= 1 && Number(ioa) <= 0xffffff && Number(timeout) >= 200 && Number(timeout) <= 60000 &&
    (selected.typeId === 1 || selected.typeId === 45 ? ["0", "1"].includes(expectedValue) : Number.isFinite(Number(expectedValue)));

  function record(title, detail) {
    setEvents((items) => [{ id: Date.now() + Math.random(), time: displayTime(), title, detail }, ...items].slice(0, 100));
  }
  function recordCommunication(category, detail) {
    const event = { id: Date.now() + Math.random(), time: displayTime(), category, detail };
    setCommunicationEvents((items) => [event, ...items].slice(0, 100));
    setSelectedCommunicationId(event.id);
  }
  function choose(item) {
    setSelectedId(item.id);
    setIoa(defaultIoa(item));
    setExpectedValue(item.typeId === 13 || item.typeId === 50 ? "37.25" : "1");
    setError("");
    setTab("plan");
    setPreviewedId(null);
    setNotice(`已选择 ${item.id}，请核对测试条件`);
  }
  function toggleConnection() {
    if (connected) {
      setConnected(false);
      setConnectionExpanded(true);
      setPreviewedId(null);
      record("演示断开", "页面演示状态已重置；未发送真实 STOPDT 或 TCP 请求");
      recordCommunication("连接", "断开操作预演；没有发送 STOPDT 或 TCP 报文");
      setNotice("演示连接已断开，测试结果仍未判定");
      return;
    }
    if (!validEndpoint) { setError("请填写有效远端地址、端口和公共地址"); return; }
    setError("");
    setConnected(true);
    setConnectionExpanded(false);
    record("演示连接", `${endpoint}:${port} · CA ${ca}；仅更新原型界面，未连接设备`);
    recordCommunication("连接", `连接操作预演：${endpoint}:${port}，CA ${ca}；未建立 TCP / STARTDT`);
    setNotice("演示连接已建立；真实链路状态需由引擎提供");
  }
  function previewSteps() {
    if (selected.support === "case" && !validCase) { setError("请填写有效 IOA、期望值和 200–60000 ms 超时"); return; }
    if (!connected) { setError("请先打开演示连接，以预览连接后的测试步骤"); return; }
    setError("");
    record("步骤预演 · 待观察", `${selected.id}：${selected.stimulus}；预期：${selected.expected}。无真实报文或判定。`);
    recordCommunication("用例", `${selected.id} 刺激步骤预演；尚无引擎请求或远端响应`);
    setPreviewedId(selected.id);
    setTab("evidence");
    setNotice(`${selected.id} 的步骤已加入演示记录；证据和结论仍待真实引擎`);
  }
  function downloadPlan() {
    const content = allCases.map((item) => `${item.id}\t${item.groupName}\t${item.title}\t${supportLabel[item.support]}\t${item.stimulus}\t${item.expected}\t${item.evidence}`).join("\n");
    const blob = new Blob([`编号\t分类\t测试项\t当前能力\t刺激\t预期\t所需证据\n${content}\n`], { type: "text/tab-separated-values;charset=utf-8" });
    const url = URL.createObjectURL(blob);
    const link = document.createElement("a");
    link.href = url;
    link.download = "iec104-client-review-plan.tsv";
    link.click();
    URL.revokeObjectURL(url);
    setNotice("已下载界面评审清单；清单不是测试证据");
  }

  const progressSteps = ["配置目标", "演示连接", "选择测试项", "步骤预演", "真实证据待核验"];
  const progress = !connected ? 2 : previewedId === selected.id ? 5 : 4;
  const isCommandCase = selected.typeId === 45 || selected.typeId === 50;

  return <div className="app-shell client-shell" data-theme={theme}>
    <header className="app-header">
      <button type="button" className="back-to-launcher" onClick={onBack}><IconArrowLeft size={16} />首页</button>
      <span className="brand"><IconDeviceDesktop size={22} /></span>
      <div className="title"><strong>IEC 104 客户端规约测试工作台</strong><small>测试端 · 主站 / 客户端</small></div>
      <i />
      <span className={`header-state ${connected ? "online" : ""}`}><b />{connected ? "演示连接" : "未连接"}</span>
      <button type="button" className="record" onClick={() => document.getElementById("client-communication")?.scrollIntoView({ behavior: "smooth" })}><IconClipboardList size={17} />测试记录</button>
      <div className="theme-menu"><button type="button" className="theme-trigger" aria-label="切换主题" aria-expanded={themeOpen} onClick={() => setThemeOpen(!themeOpen)}><IconPalette size={22} /></button>
        {themeOpen && <div className="theme-popover" role="menu"><div className="theme-popover-title">主题模式</div>{[["light", "浅色模式", IconSun], ["dark", "深色模式", IconMoon]].map(([id, label, Icon]) =>
          <button key={id} type="button" role="menuitemradio" aria-checked={theme === id} className={`theme-item ${theme === id ? "current" : ""}`} onClick={() => { setTheme(id); setThemeOpen(false); }}><Icon size={20} /><span>{label}</span>{theme === id && <IconCheck size={16} />}</button>)}</div>}
      </div>
    </header>

    <main className="workspace client-workspace">
      {connected && !connectionExpanded ? <section className="listen-card compact" aria-label="客户端连接摘要">
        <div className="compact-status"><span className="live-dot" /><strong>演示连接</strong><i /><span>被测从站</span><code>{endpoint}:{port}</code><em>CA {ca} · STARTDT 待核验</em></div>
        <button type="button" className="link-button" onClick={() => setConnectionExpanded(true)}>展开详情 <IconChevronDown size={16} /></button>
      </section> : <section className="listen-card expanded">
        <div className="card-heading"><div className="heading-main"><span className="heading-icon"><IconPlugConnected size={19} /></span><div><h2>被测从站连接</h2><p>配置远端服务端，主动建立客户端测试会话</p></div></div>
          {connected && <button type="button" className="link-button" onClick={() => setConnectionExpanded(false)}>收起 <IconChevronUp size={16} /></button>}
        </div>
        <div className="listen-body client-connect-body"><div className="connection-overview"><span className={`status-dot ${connected ? "connected" : "idle"}`} /><div><strong>{connected ? "演示连接已打开" : "未连接被测从站"}</strong><small>{connected ? "真实 TCP / STARTDT 仍待引擎确认" : "本工具作为主站 / 客户端"}</small></div></div>
          <div className="listen-fields client-connection-fields">
            <label className="field"><span>远端地址</span><input aria-label="远端地址" value={endpoint} disabled={connected} onChange={(event) => setEndpoint(event.target.value)} /></label>
            <label className="field"><span>端口</span><input aria-label="端口" type="number" min="1" max="65535" value={port} disabled={connected} onChange={(event) => setPort(event.target.value)} /></label>
            <label className="field"><span>公共地址 CA</span><input aria-label="公共地址 CA" type="number" min="1" max="65535" value={ca} disabled={connected} onChange={(event) => setCa(event.target.value)} /></label>
            <label className="field"><span>本地绑定地址</span><input aria-label="本地绑定地址" placeholder="系统默认" value={localAddress} disabled={connected} onChange={(event) => setLocalAddress(event.target.value)} /></label>
          </div>
          <button type="button" className={connected ? "danger" : "primary"} onClick={toggleConnection}>{connected ? <IconUnlink size={17} /> : <IconPlayerPlay size={17} />}{connected ? "演示断开" : "演示连接"}</button>
        </div>
      </section>}
      {error && <div className="client-error" role="alert">{error}</div>}

      <div className="main-grid client-main-grid">
        <div className="client-catalog-column">
        <section className="card capability-card client-catalog"><div className="card-heading"><div className="heading-main"><span className="heading-icon"><IconClipboardList size={18} /></span><div><h2>测试目录</h2><p>按规约行为类别选择测试项</p></div></div><span className="count available">{allCases.length} 项设计</span></div>
          <div className="search"><IconSearch size={16} /><input aria-label="搜索客户端测试目录" value={query} onChange={(event) => setQuery(event.target.value)} placeholder="搜索编号、类型或分组" /></div>
          <div className="catalog-tree">{filtered.map((group) => { const open = Boolean(openGroups[group.id] || query.trim()); return <div className={`catalog-section ${open ? "open" : ""}`} key={group.id}>
            <button type="button" className="catalog-section-head" aria-expanded={open} onClick={() => !query.trim() && setOpenGroups((old) => ({ ...old, [group.id]: !old[group.id] }))}><span className="catalog-chevron">{open ? <IconChevronDown size={16} /> : <IconChevronRight size={16} />}</span><span className="catalog-section-copy"><strong>{group.name}</strong><small>{group.note}</small></span><b>{group.cases.length}</b></button>
            {open && <div className="catalog-section-body">{group.cases.map((item) => <button type="button" key={item.id} className={`catalog-item ${selectedId === item.id ? "selected" : ""}`} onClick={() => choose(item)}><span className="catalog-type">{item.id.split("-")[1]}</span><span><code>{item.id} · {item.code}</code><small>{item.title}</small></span><em className={`direction client-${item.support}`}>{item.support === "case" ? "用例" : item.support === "action" ? "动作" : "待接入"}</em></button>)}</div>}
          </div>; })}{filtered.length === 0 && <div className="catalog-empty">没有匹配的测试项</div>}</div>
          <div className="catalog-footer client-catalog-footer"><span>现有引擎用例</span><i><b style={{ width: `${allCases.filter((item) => item.support === "case").length / allCases.length * 100}%` }} /></i><strong>{allCases.filter((item) => item.support === "case").length} / {allCases.length}</strong><button type="button" onClick={downloadPlan} aria-label="下载评审清单"><IconDownload size={14} /></button></div>
        </section>
        </div>

        <div className="work-column client-work-column">
          <section className="card progress-card client-progress-card"><div className="progress-name"><IconActivity size={18} /><span><strong>测试进度</strong><small>{selected.id}</small></span></div><div className="steps">{progressSteps.map((name, index) => <div className={`step ${index + 1 < progress ? "done" : ""} ${index + 1 === progress ? "active" : ""}`} key={name}><i /><span>{index + 1 < progress ? <IconCircleCheckFilled size={22} /> : index + 1}</span><b>{name}</b></div>)}</div></section>
          <section className="card upload-card client-work-card">
            <div className="card-heading"><div className="heading-main"><span className="heading-icon"><IconArrowsExchange size={18} /></span><div><h2>{selected.groupId === "control" ? "遥控 / 遥调测试" : "客户端测试操作"}</h2><p>配置刺激与期望，核对被测从站响应</p></div></div><button type="button" className="link-button" onClick={() => setTab(tab === "plan" ? "evidence" : "plan")}><IconInfoCircle size={16} />{tab === "plan" ? "测试说明" : "返回配置"}</button></div>
            <div className="test-title"><span>{selected.id}</span><strong>{selected.title}</strong><em className={previewedId === selected.id ? "previewed" : ""}>{previewedId === selected.id ? "步骤已预演 · 未判定" : supportLabel[selected.support]}</em></div>
            <div className="request"><IconInfoCircle size={17} /><span>{selected.stimulus}</span></div>
            {tab === "plan" ? <>
              {selected.support === "case" ? <div className="client-form-area">
                <div className="client-form-fields">
                  <label className="field"><span>Type ID</span><input value={selected.typeId} disabled /></label>
                  <label className="field"><span>{isCommandCase ? "命令值" : "期望点值"}</span><input aria-label="期望值" value={expectedValue} onChange={(event) => setExpectedValue(event.target.value)} /></label>
                  <label className="field"><span>等待超时 ms</span><input aria-label="等待超时" type="number" min="200" max="60000" value={timeout} onChange={(event) => setTimeoutValue(event.target.value)} /></label>
                  <label className="field"><span>{isCommandCase ? "命令阶段" : "召唤限定词"}</span><input value={isCommandCase ? "预置 → 执行" : "QOI 20 · 站总召"} disabled /></label>
                </div>
                <IoaEditor key={selected.id} count={1} initialIoa={defaultIoa(selected)} onChange={setIoa} requirementLabel="恢复默认地址" title="目标信息对象地址（IOA）" />
              </div> : <div className="client-design-state"><span className={`support ${selected.support}`}>{supportLabel[selected.support]}</span><strong>当前为规约测试设计项</strong><p>{selected.support === "action" ? "引擎已有基础动作接口；完整测试条件和自动判定仍需补齐。" : "当前引擎尚无对应测试动作。可先评审刺激、预期和证据要求。"}</p></div>}
              <div className="client-criteria-strip"><div><small>前置条件</small><span>{groupPrecondition[selected.groupId]}</span></div><div><small>预期结果</small><span>{selected.expected}</span></div><div><small>证据要求</small><span>{selected.evidence}</span></div></div>
              <div className="send-row client-send-row"><button type="button" className="link-button" onClick={() => setTab("evidence")}>判定依据 <IconChevronDown size={15} /></button><button type="button" className="primary send" onClick={previewSteps}><IconPlayerPlay size={17} />预演测试步骤</button><small>{connected ? "仅生成页面演示记录，不发送报文" : "演示连接后可预演步骤"}</small></div>
            </> : <div className="client-evidence-detail"><div><strong>前置条件</strong><p>{groupPrecondition[selected.groupId]}</p></div><div><strong>刺激与预期</strong><p>{selected.stimulus}</p><p>{selected.expected}</p></div><div><strong>所需证据</strong><p>{selected.evidence}</p></div><p className="client-judgement-note">当前结论：未判定。{selected.support === "case" ? "现有引擎仅对指定点值或双步命令的本地可观察条件给出判定。" : "该项目尚未建立完整自动判定。"}网页原型没有真实 APDU。</p></div>}
          </section>
        </div>
      </div>

      <section className="card log-card client-communication" id="client-communication" aria-label="客户端通信事件">
        <div className="log-toolbar"><div className="heading-main"><span className="heading-icon"><IconArrowsExchange size={18} /></span><div><h2>通信日志</h2><p>IEC104 · 客户端 · 当前演示会话</p></div></div>
          <label>通信对象 <select aria-label="通信对象"><option>当前被测从站</option></select></label>
          <div className="search log-search"><IconSearch size={15} /><input aria-label="搜索通信事件" value={communicationQuery} onChange={(event) => setCommunicationQuery(event.target.value)} placeholder="搜索事件或报文" /></div><span className="client-demo-label">无真实 APDU</span>
        </div>
        <div className="log-body"><div className="log-pane"><div className="pane-title"><strong>通信事件</strong><span>{visibleCommunicationEvents.length}</span><i /><select aria-label="通信事件分类" value={communicationCategory} onChange={(event) => setCommunicationCategory(event.target.value)}><option value="all">全部分类</option><option value="连接">连接</option><option value="用例">用例</option></select></div>
          <div className="event-head"><span>时间</span><span>级别</span><span>分类</span><span>事件内容</span></div>
          <div className="rows events">{visibleCommunicationEvents.length ? visibleCommunicationEvents.map((event) => <button type="button" className={`event-row ${event.id === selectedCommunicationId ? "selected" : ""}`} onClick={() => setSelectedCommunicationId(event.id)} key={event.id}><span>{event.time}</span><span className="blue">演示</span><span>{event.category}</span><span title={event.detail}>{event.detail}</span></button>) : <div className="empty"><IconActivity size={25} /><span>{communicationEvents.length ? "没有匹配的通信事件" : "等待通信事件；当前未接入引擎"}</span></div>}</div>
        </div><div className="log-pane frames"><div className="pane-title"><strong>关联报文</strong><span>0</span><i /><em>仅显示所选事件的关联报文</em></div><div className="frame-head"><span>时间</span><span>方向</span><span>类型</span><span>报文摘要</span></div><div className="rows"><div className="empty"><IconArrowsExchange size={25} /><span>{selectedCommunication ? "所选演示事件无真实关联报文" : "选择通信事件查看关联报文"}</span></div></div></div></div>
        <div className="log-footer"><span>{selectedCommunication ? `所选：${selectedCommunication.category} · ${selectedCommunication.time}` : "当前会话：未连接"}</span><i /><span>真实 APDU 0 帧 · 待引擎接入</span><b className="paused" /></div>
      </section>
      <section className="card client-record" id="client-record"><div className="card-heading"><div className="heading-main"><span className="heading-icon"><IconClipboardList size={18} /></span><div><h2>测试操作记录</h2><p>保存本页的配置与步骤预演，供评审流程使用</p></div></div><span className="client-demo-label">演示记录</span></div><div className="client-record-tools"><label className="search"><IconSearch size={15} /><input aria-label="搜索操作记录" placeholder="搜索记录" value={eventQuery} onChange={(event) => setEventQuery(event.target.value)} /></label><span>{matchingEvents.length} 条显示 / {events.length} 条记录</span></div><div className="client-record-list">{matchingEvents.length ? matchingEvents.map((event) => <div key={event.id} className="client-record-row"><time>{event.time}</time><strong>{event.title}</strong><span>{event.detail}</span></div>) : <div className="client-record-empty">{events.length ? "没有匹配的演示记录" : "暂无操作记录。连接或预演步骤后将在这里显示。"}</div>}</div></section>
    </main>
    <footer><span>{notice}</span><i /><span>网页原型 · 无真实通信 / 判定</span><span>规约：DL/T 634.5104</span><span>CA：{ca}</span></footer>
  </div>;
}
