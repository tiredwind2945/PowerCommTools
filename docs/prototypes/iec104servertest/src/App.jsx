import { useEffect, useMemo, useRef, useState } from "react";
import {
  IconActivity,
  IconArrowsExchange,
  IconChevronDown,
  IconChevronRight,
  IconChevronUp,
  IconCircleCheckFilled,
  IconDownload,
  IconFileDescription,
  IconInfoCircle,
  IconCheck,
  IconMoon,
  IconPalette,
  IconPlayerPause,
  IconPlayerPlay,
  IconPlugConnected,
  IconSearch,
  IconSend,
  IconServer,
  IconSun,
  IconSquareRoundedX,
} from "@tabler/icons-react";

const processGroups = [
  {
    id: "status",
    name: "遥信类",
    items: [
      ["M_SP_NA_1", "单点信息"],
      ["M_DP_NA_1", "双点信息"],
      ["M_SP_TB_1", "带 CP56Time2a 单点"],
    ],
  },
  {
    id: "measurement",
    name: "遥测类",
    items: [
      ["M_ME_NA_1", "归一化值"],
      ["M_ME_NB_1", "标度化值"],
      ["M_ME_NC_1", "短浮点数"],
    ],
  },
];

const catalogSections = [
  {
    id: "monitor",
    name: "监视方向",
    description: "被测端向实验室主站上送",
    count: 13,
    supported: 6,
    branches: [
      { id: "process", name: "过程信息", count: 12, supported: 6 },
      { id: "monitor-system", name: "系统命令", count: 1, supported: 0 },
    ],
  },
  {
    id: "control",
    name: "控制方向",
    description: "实验室主站向被测端下发",
    count: 10,
    supported: 0,
    branches: [
      { id: "control-system", name: "系统命令", count: 6, supported: 0 },
      { id: "parameter", name: "参数命令", count: 4, supported: 0 },
    ],
  },
  {
    id: "file",
    name: "文件传输",
    description: "目录、文件与节段传输",
    count: 8,
    supported: 0,
    branches: [
      { id: "file-service", name: "文件服务", count: 8, supported: 0 },
    ],
  },
];

const connectedEvents = [
  { id: 1, time: "10:42:10.214", level: "信息", category: "连接", text: "实验室主站 192.168.1.10:51236 已连接", frames: [1] },
  { id: 2, time: "10:42:10.218", level: "信息", category: "链路", text: "收到 STARTDT 激活请求", frames: [1, 2] },
  { id: 3, time: "10:42:10.219", level: "信息", category: "链路", text: "已发送 STARTDT 激活确认", frames: [2] },
  { id: 4, time: "10:42:18.006", level: "信息", category: "受检", text: "已载入 LAB-ITEM-03，等待本机上送 M_SP_NA_1", frames: [] },
];

const connectedFrames = [
  { id: 1, time: "10:42:10.218", direction: "RX", type: "STARTDT act", summary: "68 04 07 00 00 00" },
  { id: 2, time: "10:42:10.219", direction: "TX", type: "STARTDT con", summary: "68 04 0B 00 00 00" },
];

function Field({ label, children, wide = false }) {
  return <label className={`field ${wide ? "wide" : ""}`}><span>{label}</span>{children}</label>;
}

function ThemeMenu({ theme, setTheme }) {
  const [open, setOpen] = useState(false);
  const menuRef = useRef(null);

  useEffect(() => {
    function closeMenu(event) {
      if (!menuRef.current?.contains(event.target)) setOpen(false);
    }
    document.addEventListener("pointerdown", closeMenu);
    return () => document.removeEventListener("pointerdown", closeMenu);
  }, []);

  const items = [
    { id: "light", label: "浅色模式", icon: IconSun },
    { id: "dark", label: "深色模式", icon: IconMoon },
  ];

  return (
    <div className="theme-menu" ref={menuRef}>
      <button
        type="button"
        className={`theme-trigger ${open ? "open" : ""}`}
        aria-label="切换主题"
        aria-expanded={open}
        title="切换主题"
        onClick={() => setOpen((value) => !value)}
      >
        <IconPalette size={23} stroke={1.7} />
      </button>
      {open && (
        <div className="theme-popover" role="menu">
          <div className="theme-popover-title">主题模式</div>
          {items.map((item) => {
            const ItemIcon = item.icon;
            const current = theme === item.id;
            return (
              <button
                type="button"
                role="menuitemradio"
                aria-checked={current}
                className={`theme-item ${current ? "current" : ""}`}
                key={item.id}
                onClick={() => { setTheme(item.id); setOpen(false); }}
              >
                <ItemIcon size={22} stroke={1.7} />
                <span>{item.label}</span>
                {current && <IconCheck size={16} stroke={2.2} />}
              </button>
            );
          })}
        </div>
      )}
    </div>
  );
}

function ListeningCard({ state, setState, expanded, setExpanded, announce }) {
  const connected = state === "connected";

  function start() {
    setState("waiting");
    announce("正在监听 0.0.0.0:2404，等待实验室连接…");
    window.setTimeout(() => {
      setState("connected");
      setExpanded(false);
      announce("实验室已连接，监听信息已自动收起");
    }, 900);
  }

  function stop() {
    setState("idle");
    setExpanded(true);
    announce("监听已停止");
  }

  if (connected && !expanded) {
    return (
      <section className="listen-card compact" aria-label="监听中">
        <div className="compact-status">
          <span className="live-dot" />
          <strong>监听中</strong>
          <i />
          <span>实验室已连接</span>
          <code>0.0.0.0:2404</code>
          <em>192.168.1.10:51236</em>
        </div>
        <button className="link-button" onClick={() => setExpanded(true)}>展开详情 <IconChevronDown size={16} /></button>
      </section>
    );
  }

  return (
    <section className="listen-card expanded">
      <div className="card-heading">
        <div className="heading-main">
          <span className="heading-icon"><IconPlugConnected size={19} /></span>
          <div><h2>受检监听</h2><p>{connected ? "实验室主站已接入当前受检会话" : "配置本机服务端，等待实验室主站接入"}</p></div>
        </div>
        {connected && <button className="link-button" onClick={() => setExpanded(false)}>收起 <IconChevronUp size={16} /></button>}
      </div>
      <div className="listen-body">
        <div className="connection-overview">
          <span className={`status-dot ${state}`} />
          <div>
            <strong>{state === "idle" ? "未开始监听" : state === "waiting" ? "正在等待实验室连接" : "监听中 · 实验室已连接"}</strong>
            <small>{connected ? "会话 192.168.1.10:51236" : "本工具作为从站 / 服务端"}</small>
          </div>
        </div>
        <div className="listen-fields">
          <Field label="监听地址"><input defaultValue="0.0.0.0" disabled={state !== "idle"} /></Field>
          <Field label="端口"><input defaultValue="2404" disabled={state !== "idle"} /></Field>
          <Field label="公共地址 CA"><input defaultValue="1" disabled={state !== "idle"} /></Field>
          <Field label="规约版本"><select defaultValue="DL/T 634.5104" disabled={state !== "idle"}><option>DL/T 634.5104</option><option>IEC 60870-5-104</option></select></Field>
        </div>
        {state === "idle" && <button className="primary" onClick={start}><IconPlayerPlay size={17} />开始监听</button>}
        {state === "waiting" && <button className="primary" disabled><span className="spinner" />等待连接</button>}
        {connected && <button className="danger" onClick={stop}><IconSquareRoundedX size={17} />停止监听</button>}
      </div>
    </section>
  );
}

function CapabilityCard({ selected, setSelected }) {
  const [open, setOpen] = useState({ monitor: true });
  const [query, setQuery] = useState("");
  const normalizedQuery = query.trim().toLowerCase();
  const filteredProcessGroups = processGroups.map((group) => ({
    ...group,
    items: group.items.filter(([code, name]) =>
      `${code} ${name}`.toLowerCase().includes(normalizedQuery)),
  })).filter((group) => group.items.length > 0);

  return (
    <section className="card capability-card">
      <div className="card-heading">
        <div className="heading-main"><span className="heading-icon"><IconFileDescription size={18} /></span><div><h2>测试目录</h2><p>按规约方向与业务类别选择测试项</p></div></div>
        <span className="count available">6 项可测</span>
      </div>
      <div className="search"><IconSearch size={16} /><input value={query} onChange={(event) => setQuery(event.target.value)} placeholder="搜索 Type ID 或测试项" /></div>
      <div className="catalog-tree">
        {catalogSections.map((section) => {
          const sectionOpen = open[section.id] || (normalizedQuery && section.id === "monitor");
          return (
            <div className={`catalog-section ${sectionOpen ? "open" : ""}`} key={section.id}>
              <button className="catalog-section-head" onClick={() => setOpen((value) => ({ ...value, [section.id]: !value[section.id] }))}>
                <span className="catalog-chevron">{sectionOpen ? <IconChevronDown size={16} /> : <IconChevronRight size={16} />}</span>
                <span className="catalog-section-copy"><strong>{section.name}</strong><small>{section.description}</small></span>
                <span className={`catalog-state ${section.supported ? "ready" : "pending"}`}>{section.supported ? `${section.supported} 可测` : "待支持"}</span>
                <b>{section.count}</b>
              </button>
              {sectionOpen && (
                <div className="catalog-section-body">
                  {section.branches.map((branch) => (
                    <div className="catalog-branch" key={branch.id}>
                      <div className={`catalog-branch-head ${branch.id === "process" ? "active" : ""}`}>
                        <span>{branch.name}</span>
                        <em>{branch.supported ? `${branch.supported}/${branch.count} 可测` : `${branch.count} 项 · 待支持`}</em>
                      </div>
                      {branch.id === "process" && filteredProcessGroups.map((group) => (
                        <div className="catalog-subgroup" key={group.id}>
                          <div className="catalog-subgroup-head"><span>{group.name}</span><b>{group.items.length}</b></div>
                          {group.items.map(([code, name]) => (
                            <button className={`catalog-item ${selected === code ? "selected" : ""}`} onClick={() => setSelected(code)} key={code}>
                              <i />
                              <span><code>{code}</code><small>{name}</small></span>
                              {selected !== code && <em>可测</em>}
                            </button>
                          ))}
                        </div>
                      ))}
                    </div>
                  ))}
                  {section.id === "monitor" && normalizedQuery && filteredProcessGroups.length === 0 && (
                    <div className="catalog-empty">没有匹配的已实现测试项</div>
                  )}
                </div>
              )}
            </div>
          );
        })}
      </div>
      <div className="catalog-footer"><span>实现进度</span><i><b /></i><strong>6 / 31</strong></div>
    </section>
  );
}

function UploadCard({ selected, connected, sent, onSend }) {
  const [test, setTest] = useState(false);
  const typeName = selected === "M_DP_NA_1" ? "双点信息" : selected.startsWith("M_ME") ? "测量值" : "单点信息";

  return (
    <section className="card upload-card">
      <div className="card-heading">
        <div className="heading-main"><span className="heading-icon"><IconSend size={18} /></span><div><h2>数据上送</h2><p>按实验室测试项配置并主动发送监视方向数据</p></div></div>
        <button className="link-button"><IconInfoCircle size={16} />测试说明</button>
      </div>
      <div className="test-title"><span>LAB-ITEM-03</span><strong>{selected} {typeName}上送</strong><em className={sent ? "success" : ""}>{sent ? "已上送，等待实验室判定" : "等待本机上送"}</em></div>
      <div className="request"><IconInfoCircle size={17} />实验室要求：上送 1 个{typeName}，SQ=0，COT=3 自发，IOA=1001，状态由分支为合。</div>
      <div className="form-grid">
        <Field label="Type ID"><select value={selected} readOnly><option>{selected}</option></select></Field>
        <Field label="SQ"><div className="segments"><button className="active">0</button><button>1</button></div></Field>
        <Field label="对象数"><input type="number" defaultValue="1" /></Field>
        <Field label="传送原因 COT"><select defaultValue="3"><option value="3">3 · 自发</option><option value="20">20 · 响应总召唤</option></select></Field>
        <Field label="公共地址 CA"><input type="number" defaultValue="1" /></Field>
        <Field label="信息地址 IOA"><input type="number" defaultValue="1001" /></Field>
        <Field label={typeName === "双点信息" ? "双点状态" : "单点状态"}><select defaultValue="1"><option value="1">1 · 合</option><option value="0">0 · 分</option></select></Field>
        <Field label="品质 QDS" wide><div className="checks">{["IV", "NT", "SB", "BL"].map((item) => <label key={item}><input type="checkbox" />{item}</label>)}</div></Field>
        <Field label="TEST"><button className={`switch ${test ? "on" : ""}`} onClick={() => setTest(!test)}><span><i /></span>{test ? "开启" : "关闭"}</button></Field>
      </div>
      <div className="send-row">
        <button className="link-button">更多参数 <IconChevronDown size={15} /></button>
        <button className="primary send" disabled={!connected} onClick={onSend}><IconSend size={18} />{sent ? "再次上送" : "向实验室上送数据"}</button>
        <small>{connected ? "仅发送至当前实验室会话" : "实验室连接后可上送"}</small>
      </div>
    </section>
  );
}

function Progress({ sent }) {
  const current = sent ? 4 : 3;
  const steps = ["等待实验室连接", "链路已启动", "配置测试项", "上送测试数据", "等待实验室判定"];
  return (
    <section className="card progress-card">
      <div className="progress-name"><IconActivity size={18} /><strong>受检进度</strong><small>LAB-ITEM-03</small></div>
      <div className="steps">
        {steps.map((name, index) => {
          const number = index + 1;
          return <div className={`step ${number < current ? "done" : ""} ${number === current ? "active" : ""}`} key={name}><i /><span>{number < current ? <IconCircleCheckFilled size={22} /> : number}</span><b>{name}</b></div>;
        })}
      </div>
    </section>
  );
}

function CommunicationLog({ events, frames, selectedId, setSelectedId }) {
  const [query, setQuery] = useState("");
  const [paused, setPaused] = useState(false);
  const [following, setFollowing] = useState(true);
  const selected = events.find((event) => event.id === selectedId);
  const linked = selected?.frames?.length ? frames.filter((frame) => selected.frames.includes(frame.id)) : [];
  const visible = events.filter((event) => `${event.time}${event.level}${event.category}${event.text}`.toLowerCase().includes(query.toLowerCase()));

  function exportLog() {
    const csv = ["时间,级别,分类,事件内容", ...events.map((event) => `${event.time},${event.level},${event.category},${event.text}`)].join("\n");
    const url = URL.createObjectURL(new Blob([`\ufeff${csv}`], { type: "text/csv;charset=utf-8" }));
    const anchor = document.createElement("a");
    anchor.href = url;
    anchor.download = "iec104-session-log.csv";
    anchor.click();
    URL.revokeObjectURL(url);
  }

  return (
    <section className="card log-card">
      <div className="log-toolbar">
        <div className="heading-main"><span className="heading-icon"><IconArrowsExchange size={18} /></span><div><h2>通信日志</h2><p>IEC104 · 服务端 · 当前会话</p></div></div>
        <label>通信对象 <select><option>当前实验室会话</option></select></label>
        <div className="search log-search"><IconSearch size={15} /><input value={query} onChange={(event) => setQuery(event.target.value)} placeholder="搜索事件或报文" /></div>
        <button className={paused ? "active" : ""} onClick={() => setPaused(!paused)}>{paused ? <IconPlayerPlay size={16} /> : <IconPlayerPause size={16} />}{paused ? "继续显示" : "暂停显示"}</button>
        <button className={following ? "active" : ""} onClick={() => setFollowing(!following)}><IconActivity size={16} />自动跟随</button>
        <button onClick={exportLog}><IconDownload size={16} />导出…</button>
      </div>
      <div className="log-body">
        <div className="log-pane">
          <div className="pane-title"><strong>通信事件</strong><span>{visible.length}</span><i /><select><option>全部级别</option></select><select><option>全部分类</option></select></div>
          <div className="event-head"><span>时间</span><span>级别</span><span>分类</span><span>事件内容</span></div>
          <div className="rows events">
            {visible.length ? visible.map((event) => <button className={`event-row ${event.id === selectedId ? "selected" : ""}`} onClick={() => setSelectedId(event.id)} key={event.id}><span>{event.time}</span><span className="blue">{event.level}</span><span>{event.category}</span><span>{event.text}</span></button>) : <div className="empty"><IconActivity size={26} /><span>等待通信事件</span></div>}
          </div>
        </div>
        <div className="log-pane frames">
          <div className="pane-title"><strong>关联报文</strong><span>{linked.length}</span><i /><em>仅显示所选事件的关联报文</em></div>
          <div className="frame-head"><span>时间</span><span>方向</span><span>类型</span><span>报文摘要</span></div>
          <div className="rows">
            {linked.length ? linked.map((frame) => <div className="frame-row" key={frame.id}><span>{frame.time}</span><span><b className={frame.direction.toLowerCase()}>{frame.direction}</b></span><code>{frame.type}</code><code>{frame.summary}</code></div>) : <div className="empty"><IconArrowsExchange size={26} /><span>当前事件无关联报文</span></div>}
          </div>
        </div>
      </div>
      <div className="log-footer"><span>当前关联：所选事件</span><i /><span>{paused ? "显示已暂停" : "实时显示"}</span><b className={paused ? "paused" : ""} /></div>
    </section>
  );
}

export function App() {
  const [theme, setTheme] = useState(() => localStorage.getItem("iec104-prototype-theme") === "dark" ? "dark" : "light");
  const [connection, setConnection] = useState("idle");
  const [expanded, setExpanded] = useState(true);
  const [selectedType, setSelectedType] = useState("M_SP_NA_1");
  const [sent, setSent] = useState(false);
  const [events, setEvents] = useState([]);
  const [frames, setFrames] = useState([]);
  const [selectedEvent, setSelectedEvent] = useState(0);
  const [status, setStatus] = useState("请先启动监听，等待实验室连接");
  const connected = connection === "connected";

  useEffect(() => {
    localStorage.setItem("iec104-prototype-theme", theme);
  }, [theme]);

  useEffect(() => {
    if (connected && events.length === 0) {
      setEvents(connectedEvents);
      setFrames(connectedFrames);
      setSelectedEvent(2);
    }
  }, [connected, events.length]);

  const headerState = useMemo(() => connection === "idle" ? "未监听" : connection === "waiting" ? "等待实验室连接" : "实验室已连接", [connection]);

  function send() {
    const now = new Date();
    const time = `${now.toLocaleTimeString("zh-CN", { hour12: false })}.${String(now.getMilliseconds()).padStart(3, "0")}`;
    const frameId = frames.length + 1;
    const eventId = events.length + 1;
    setFrames((value) => [...value, { id: frameId, time, direction: "TX", type: selectedType, summary: "68 0E 00 00 00 00 01 01 03 00 01 00 E9 03 00 01" }]);
    setEvents((value) => [...value, { id: eventId, time, level: "信息", category: "受检", text: `已向实验室上送 ${selectedType}，IOA=1001，状态=合`, frames: [frameId] }]);
    setSelectedEvent(eventId);
    setSent(true);
    setStatus("测试数据已上送，等待实验室判定");
  }

  return (
    <div className="app-shell" data-theme={theme}>
      <header className="app-header">
        <span className="brand"><IconServer size={23} /></span>
        <div className="title"><strong>IEC 104 服务端规约测试配合工具</strong><small>被测端 · 从站 / 服务端</small></div>
        <i />
        <span className={`header-state ${connected ? "online" : ""}`}><b />{headerState}</span>
        <button className="record"><IconFileDescription size={17} />受检记录</button>
        <ThemeMenu theme={theme} setTheme={setTheme} />
      </header>
      <main className="workspace">
        <ListeningCard state={connection} setState={setConnection} expanded={expanded} setExpanded={setExpanded} announce={setStatus} />
        <div className="main-grid">
          <CapabilityCard selected={selectedType} setSelected={setSelectedType} />
          <div className="work-column"><UploadCard selected={selectedType} connected={connected} sent={sent} onSend={send} /><Progress sent={sent} /></div>
        </div>
        <CommunicationLog events={events} frames={frames} selectedId={selectedEvent} setSelectedId={setSelectedEvent} />
      </main>
      <footer><span>{status}</span><i /><span>规约：DL/T 634.5104</span><span>CA：1</span></footer>
    </div>
  );
}
