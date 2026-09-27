import { useEffect, useMemo, useRef, useState } from "react";
import {
  IconActivity,
  IconArrowLeft,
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

const catalogGroups = [
  {
    id: "signalling",
    name: "遥信",
    description: "单点、双点与时标状态",
    items: [
      [1, "M_SP_NA_1", "单点信息"],
      [3, "M_DP_NA_1", "双点信息"],
      [20, "M_PS_NA_1", "带变位检出的成组单点"],
      [30, "M_SP_TB_1", "带 CP56Time2a 单点"],
      [31, "M_DP_TB_1", "带 CP56Time2a 双点"],
    ],
  },
  {
    id: "measurement",
    name: "遥测",
    description: "归一化、标度化与短浮点量",
    items: [
      [9, "M_ME_NA_1", "归一化值"],
      [11, "M_ME_NB_1", "标度化值"],
      [13, "M_ME_NC_1", "短浮点数"],
      [21, "M_ME_ND_1", "不带品质的归一化值"],
    ],
  },
  {
    id: "state",
    name: "状态量 / 位串",
    description: "步位置与 32 位串",
    items: [
      [5, "M_ST_NA_1", "步位置信息"],
      [7, "M_BO_NA_1", "32 位串"],
    ],
  },
  {
    id: "counter",
    name: "累计量 / 遥脉",
    description: "累计量和电能脉冲数据",
    items: [[15, "M_IT_NA_1", "累计量"]],
  },
  {
    id: "control",
    name: "遥控 / 遥调",
    description: "预置、执行、撤销与反馈",
    items: [
      [45, "C_SC_NA_1", "单点遥控"],
      [50, "C_SE_NC_1", "短浮点遥调"],
    ],
  },
  {
    id: "system",
    name: "系统命令",
    description: "初始化、召唤、校时与测试",
    items: [
      [70, "M_EI_NA_1", "初始化结束"],
      [100, "C_IC_NA_1", "总召唤"],
      [101, "C_CI_NA_1", "电能脉冲召唤"],
      [102, "C_RD_NA_1", "读命令"],
      [103, "C_CS_NA_1", "时钟同步"],
      [105, "C_RP_NA_1", "复位进程"],
      [107, "C_TS_TA_1", "带时标测试命令"],
    ],
  },
  {
    id: "parameter",
    name: "参数命令",
    description: "参数读写与激活",
    items: [
      [110, "P_ME_NA_1", "归一化参数"],
      [111, "P_ME_NB_1", "标度化参数"],
      [112, "P_ME_NC_1", "短浮点参数"],
      [113, "P_AC_NA_1", "参数激活"],
    ],
  },
  {
    id: "file",
    name: "文件传输",
    description: "目录、文件与节段传输",
    items: [
      [120, "F_FR_NA_1", "文件准备就绪"],
      [121, "F_SR_NA_1", "节准备就绪"],
      [122, "F_SC_NA_1", "目录 / 文件 / 节召唤"],
      [123, "F_LS_NA_1", "最后的节 / 段"],
      [124, "F_AF_NA_1", "文件 / 节确认"],
      [125, "F_SG_NA_1", "文件段"],
      [126, "F_DR_TA_1", "文件目录"],
      [127, "F_SC_NB_1", "请求日志文件"],
    ],
  },
];

const catalogItems = catalogGroups.flatMap((group) =>
  group.items.map(([typeId, code, name]) => ({ typeId, code, name, group: group.name })));

function directionFor(code) {
  if (code.startsWith("M_")) return { label: "上送", tone: "upload" };
  if (code.startsWith("F_")) return { label: "文件", tone: "file" };
  return { label: "下发", tone: "download" };
}

const connectedEvents = [
  { id: 1, time: "10:42:10.214", level: "信息", category: "连接", text: "实验室主站 192.168.1.10:51236 已连接", frames: [1] },
  { id: 2, time: "10:42:10.218", level: "信息", category: "链路", text: "收到 STARTDT 激活请求", frames: [1, 2] },
  { id: 3, time: "10:42:10.219", level: "信息", category: "链路", text: "已发送 STARTDT 激活确认", frames: [2] },
  { id: 4, time: "14:32:17.908", level: "信息", category: "遥控", text: "收到 C_SC_NA_1 预置：IOA=24577，控合（1）", frames: [3, 4] },
  { id: 5, time: "14:32:18.301", level: "信息", category: "遥控", text: "收到 C_SC_NA_1 执行：IOA=24577，控合（1）", frames: [5, 6] },
  { id: 6, time: "14:32:18.326", level: "信息", category: "反馈", text: "遥信已更新为合（1），M_SP_NA_1 已以 COT=3 自发上送", frames: [7] },
];

const connectedFrames = [
  { id: 1, time: "10:42:10.218", direction: "RX", type: "STARTDT act", summary: "68 04 07 00 00 00" },
  { id: 2, time: "10:42:10.219", direction: "TX", type: "STARTDT con", summary: "68 04 0B 00 00 00" },
  { id: 3, time: "14:32:17.908", direction: "RX", type: "C_SC_NA_1 预置", summary: "68 0E 00 00 00 00 2D 01 06 00 01 00 01 60 00 81" },
  { id: 4, time: "14:32:17.910", direction: "TX", type: "C_SC_NA_1 确认", summary: "68 0E 00 00 00 00 2D 01 07 00 01 00 01 60 00 81" },
  { id: 5, time: "14:32:18.301", direction: "RX", type: "C_SC_NA_1 执行", summary: "68 0E 02 00 00 00 2D 01 06 00 01 00 01 60 00 01" },
  { id: 6, time: "14:32:18.303", direction: "TX", type: "C_SC_NA_1 确认", summary: "68 0E 02 00 00 00 2D 01 07 00 01 00 01 60 00 01" },
  { id: 7, time: "14:32:18.326", direction: "TX", type: "M_SP_NA_1", summary: "68 0E 04 00 00 00 01 01 03 00 01 00 01 60 00 01" },
];

function Field({ label, children, wide = false }) {
  return <label className={`field ${wide ? "wide" : ""}`}><span>{label}</span>{children}</label>;
}

export function IoaEditor({ count, onChange, initialIoa = 1001, requirementLabel = "使用测试要求 1001", title = "信息对象地址（IOA）" }) {
  const [base, setBase] = useState("hex");
  const [text, setText] = useState(initialIoa.toString(16).toUpperCase().padStart(6, "0"));
  const maxIoa = 0xFFFFFF;
  const radix = base === "hex" ? 16 : 10;
  const pattern = base === "hex" ? /^[0-9a-fA-F]+$/ : /^\d+$/;
  const value = text && pattern.test(text) ? Number.parseInt(text, radix) : Number.NaN;
  const objectCount = Number(count);
  const lastValue = value + objectCount - 1;
  const validCount = Number.isInteger(objectCount) && objectCount >= 1 && objectCount <= 127;
  const valid = Number.isInteger(value) && value >= 0 && value <= maxIoa && validCount && lastValue <= maxIoa;
  const formatHex = (number) => `0x${number.toString(16).toUpperCase().padStart(6, "0")}`;

  useEffect(() => {
    onChange(valid ? value : null);
  }, [onChange, valid, value]);

  useEffect(() => {
    setBase("hex");
    setText(initialIoa.toString(16).toUpperCase().padStart(6, "0"));
  }, [initialIoa]);

  function switchBase(nextBase) {
    if (nextBase === base) return;
    if (Number.isInteger(value) && value >= 0 && value <= maxIoa) {
      setText(nextBase === "hex" ? value.toString(16).toUpperCase().padStart(6, "0") : String(value));
    }
    setBase(nextBase);
  }

  function restoreRequirement() {
    setBase("hex");
    setText(initialIoa.toString(16).toUpperCase().padStart(6, "0"));
  }

  function handlePaste(event) {
    const pasted = event.clipboardData.getData("text").trim();
    if (/^0x[0-9a-f]+$/i.test(pasted)) {
      event.preventDefault();
      setBase("hex");
      setText(pasted.slice(2).toUpperCase());
    }
  }

  const error = !text
    ? "请输入信息对象地址"
    : !pattern.test(text)
      ? `仅支持${base === "hex" ? "十六进制字符 0–9、A–F" : "十进制数字 0–9"}`
      : !Number.isInteger(value) || value < 0 || value > maxIoa
        ? "地址须在 0–16,777,215 之间"
        : !validCount
          ? "对象数须在 1–127 之间"
          : lastValue > maxIoa
            ? "连续对象地址超出 24 位范围"
            : "";

  return (
    <div className={`ioa-editor ${valid ? "valid" : "invalid"}`}>
      <div className="ioa-heading">
        <span>{title}</span>
        <em>24 位地址</em>
        <button type="button" onClick={restoreRequirement}>{requirementLabel}</button>
      </div>
      <div className="ioa-controls">
        <div className="ioa-mode" aria-label="IOA 输入进制">
          <button type="button" className={base === "hex" ? "active" : ""} aria-pressed={base === "hex"} onClick={() => switchBase("hex")}>十六进制</button>
          <button type="button" className={base === "decimal" ? "active" : ""} aria-pressed={base === "decimal"} onClick={() => switchBase("decimal")}>十进制</button>
        </div>
        <label className="ioa-entry">
          {base === "hex" && <span>0x</span>}
          <input
            value={text}
            aria-label={`IOA ${base === "hex" ? "十六进制" : "十进制"}地址`}
            aria-invalid={!valid}
            aria-describedby="ioa-help"
            inputMode={base === "hex" ? "text" : "numeric"}
            onChange={(event) => setText(base === "hex" ? event.target.value.toUpperCase() : event.target.value)}
            onPaste={handlePaste}
          />
        </label>
      </div>
      <div className="ioa-meta" id="ioa-help">
        {valid ? (
          <>
            <span><b>十六进制</b>{formatHex(value)}</span>
            <span><b>十进制</b>{value.toLocaleString("zh-CN")}</span>
            <span className="ioa-range"><b>本次占用</b>{objectCount === 1 ? formatHex(value) : `${formatHex(value)} – ${formatHex(lastValue)}`}</span>
          </>
        ) : <span className="ioa-error">{error}</span>}
      </div>
    </div>
  );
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
  const [open, setOpen] = useState({ control: true });
  const [query, setQuery] = useState("");
  const normalizedQuery = query.trim().toLowerCase();
  const filteredGroups = catalogGroups.map((group) => {
    const groupMatches = `${group.name} ${group.description}`.toLowerCase().includes(normalizedQuery);
    return {
      ...group,
      items: groupMatches ? group.items : group.items.filter(([typeId, code, name]) =>
        `${typeId} ${code} ${name}`.toLowerCase().includes(normalizedQuery)),
    };
  }).filter((group) => group.items.length > 0);

  return (
    <section className="card capability-card">
      <div className="card-heading">
        <div className="heading-main"><span className="heading-icon"><IconFileDescription size={18} /></span><div><h2>测试目录</h2><p>按规约业务类别选择 Type ID</p></div></div>
        <span className="count available">33 项覆盖</span>
      </div>
      <div className="search"><IconSearch size={16} /><input value={query} onChange={(event) => setQuery(event.target.value)} placeholder="搜索 Type ID、名称或分组" /></div>
      <div className="catalog-tree">
        {filteredGroups.map((group) => {
          const groupOpen = open[group.id] || normalizedQuery;
          return (
            <div className={`catalog-section ${groupOpen ? "open" : ""}`} key={group.id}>
              <button
                className="catalog-section-head"
                aria-expanded={Boolean(groupOpen)}
                onClick={() => !normalizedQuery && setOpen((value) => ({ ...value, [group.id]: !value[group.id] }))}
              >
                <span className="catalog-chevron">{groupOpen ? <IconChevronDown size={16} /> : <IconChevronRight size={16} />}</span>
                <span className="catalog-section-copy"><strong>{group.name}</strong><small>{group.description}</small></span>
                <b>{group.items.length}</b>
              </button>
              {groupOpen && (
                <div className="catalog-section-body">
                  {group.items.map(([typeId, code, name]) => {
                    const direction = directionFor(code);
                    return (
                      <button className={`catalog-item ${selected === code ? "selected" : ""}`} onClick={() => setSelected(code)} key={code}>
                        <span className="catalog-type">{typeId}</span>
                        <span><code>{code}</code><small>{name}</small></span>
                        <em className={`direction ${direction.tone}`}>{direction.label}</em>
                      </button>
                    );
                  })}
                </div>
              )}
            </div>
          );
        })}
        {filteredGroups.length === 0 && <div className="catalog-empty">没有匹配的测试项</div>}
      </div>
      <div className="catalog-footer"><span>目录覆盖</span><i><b /></i><strong>33 / 33</strong></div>
    </section>
  );
}

function ControlCard({ selected, connected }) {
  const remoteControl = selected === "C_SC_NA_1";
  const defaultIoa = remoteControl ? 0x6001 : 0x6201;
  const defaultFeedbackIoa = remoteControl ? 0x0001 : 0x4001;
  const [ioa, setIoa] = useState(defaultIoa);
  const [feedbackIoaInput, setFeedbackIoaInput] = useState(defaultFeedbackIoa.toString(16).toUpperCase().padStart(6, "0"));
  const selectedItem = catalogItems.find((item) => item.code === selected);

  useEffect(() => {
    setIoa(defaultIoa);
    setFeedbackIoaInput(defaultFeedbackIoa.toString(16).toUpperCase().padStart(6, "0"));
  }, [remoteControl]);

  const feedbackIoaValid = /^[0-9A-Fa-f]{1,6}$/.test(feedbackIoaInput);
  const feedbackIoa = feedbackIoaValid ? Number.parseInt(feedbackIoaInput, 16) : null;
  const commandIoaText = Number.isInteger(ioa)
    ? `0x${ioa.toString(16).toUpperCase().padStart(6, "0")}`
    : "—";
  const feedbackIoaText = Number.isInteger(feedbackIoa)
    ? `0x${feedbackIoa.toString(16).toUpperCase().padStart(6, "0")}`
    : "地址无效";
  const feedbackName = remoteControl ? "当前遥信反馈" : "当前遥测反馈";
  const feedbackValue = remoteControl ? "合" : "37.25";
  const feedbackCode = remoteControl ? "1" : "37.25";
  const feedbackType = remoteControl ? "M_SP_NA_1" : "M_ME_NC_1";

  return (
    <section className="card upload-card control-card">
      <div className="card-heading">
        <div className="heading-main"><span className="heading-icon"><IconArrowsExchange size={18} /></span><div><h2>遥控 / 遥调受检</h2><p>将主站命令与关联反馈点闭环展示</p></div></div>
        <button className="link-button"><IconInfoCircle size={16} />测试说明</button>
      </div>
      <div className="test-title">
        <span>{remoteControl ? "LAB-CTRL-01" : "LAB-SET-01"}</span>
        <strong>{selected} {selectedItem?.name}</strong>
        <em className={connected ? "success" : ""}>{connected ? "受检点已启用" : "待启动监听"}</em>
      </div>
      <div className="control-config">
        <IoaEditor
          count={1}
          onChange={setIoa}
          initialIoa={remoteControl ? 0x6001 : 0x6201}
          requirementLabel={remoteControl ? "使用默认 0x006001" : "使用默认 0x006201"}
          title={remoteControl ? "遥控命令 IOA" : "遥调命令 IOA"}
        />
        <div className="control-config-side">
          <div className="feedback-ioa-setting">
            <div className="feedback-ioa-heading">
              <strong>{remoteControl ? "遥信反馈 IOA" : "遥测反馈 IOA"}</strong>
              <em>必填 · 独立配置</em>
            </div>
            <label className={`feedback-ioa-entry ${!feedbackIoaValid ? "invalid" : ""}`}>
              <span>0x</span>
              <input
                aria-label={remoteControl ? "遥信反馈 IOA" : "遥测反馈 IOA"}
                value={feedbackIoaInput}
                maxLength={6}
                onChange={(event) => setFeedbackIoaInput(event.target.value.toUpperCase())}
              />
            </label>
            <div className="feedback-ioa-meta">
              <span>反馈类型 <code>{feedbackType}</code></span>
              <span className={!feedbackIoaValid ? "invalid" : ""}>
                {feedbackIoaValid ? `十进制 ${Number.parseInt(feedbackIoaInput, 16)}` : "请输入 000000–FFFFFF"}
              </span>
            </div>
          </div>
          <Field label={remoteControl ? "初始遥信反馈" : "初始遥测反馈"}>
            {remoteControl
              ? <select defaultValue="0"><option value="0">分（0）</option><option value="1">合（1）</option></select>
              : <input defaultValue="0" />}
          </Field>
          <p>执行成功后按上述映射更新反馈，并以 COT=3 自发上送。</p>
        </div>
      </div>
      <div className={`feedback-strip ${connected ? "applied" : "waiting"}`}>
        <div className="feedback-current">
          <span>{feedbackName}</span>
          <strong>{connected ? feedbackValue : remoteControl ? "分" : "0.00"}</strong>
          <b>{connected ? feedbackCode : "0"}</b>
        </div>
        <i />
        <div className="feedback-meta"><span className="quality-dot" />{connected ? "品质正常" : "等待命令"}</div>
        <div className="feedback-meta"><small>IOA</small><code>{feedbackIoaText}</code></div>
        <div className="feedback-meta"><small>上送类型</small><code>{feedbackType} · COT=3</code></div>
        <div className="feedback-time"><strong>{connected ? "14:32:18.326" : "—"}</strong><small>{connected ? "已自发上送" : "尚未上送"}</small></div>
      </div>
      <div className="command-trace">
        <span>最近{remoteControl ? "遥控" : "遥调"}</span>
        <strong>{connected ? remoteControl ? "控合（1）" : "37.25" : "暂无"}</strong>
        <i />
        <span>映射</span>
        <code>{commandIoaText} → {feedbackIoaText}</code>
        <i />
        <em className={connected ? "done" : ""}>{connected ? "预置确认" : "等待预置"}</em>
        <IconChevronRight size={13} />
        <em className={connected ? "done" : ""}>{connected ? "执行成功" : "等待执行"}</em>
        <IconChevronRight size={13} />
        <em className={connected ? "done" : ""}>{connected ? "反馈已更新" : "等待反馈"}</em>
        <button className="link-button">查看关联报文 <IconChevronRight size={14} /></button>
      </div>
    </section>
  );
}

function UploadCard({ selected, connected, sent, onSend }) {
  const [test, setTest] = useState(false);
  const [objectCount, setObjectCount] = useState(1);
  const [ioa, setIoa] = useState(1001);
  const selectedItem = catalogItems.find((item) => item.code === selected);
  const typeName = selectedItem?.name ?? "测试项";

  return (
    <section className="card upload-card">
      <div className="card-heading">
        <div className="heading-main"><span className="heading-icon"><IconSend size={18} /></span><div><h2>数据上送</h2><p>按实验室测试项配置并主动发送监视方向数据</p></div></div>
        <button className="link-button"><IconInfoCircle size={16} />测试说明</button>
      </div>
      <div className="test-title"><span>LAB-ITEM-03</span><strong>{selected} {typeName}上送</strong><em className={sent ? "success" : ""}>{sent ? "已上送，等待实验室判定" : "等待本机上送"}</em></div>
      <div className="request"><IconInfoCircle size={17} />实验室要求：上送 1 个{typeName}，SQ=0，COT=3 自发，IOA=1001（0x0003E9），状态由分支为合。</div>
      <div className="form-grid">
        <Field label="Type ID"><select value={selected} readOnly><option>{selected}</option></select></Field>
        <Field label="SQ"><div className="segments"><button type="button" className="active">0</button><button type="button">1</button></div></Field>
        <Field label="对象数"><input type="number" min="1" max="127" value={objectCount} onChange={(event) => setObjectCount(event.target.value)} /></Field>
        <Field label="传送原因 COT"><select defaultValue="3"><option value="3">3 · 自发</option><option value="20">20 · 响应总召唤</option></select></Field>
        <Field label="公共地址 CA"><input type="number" defaultValue="1" /></Field>
        <Field label={typeName === "双点信息" ? "双点状态" : "单点状态"}><select defaultValue="1"><option value="1">1 · 合</option><option value="0">0 · 分</option></select></Field>
        <IoaEditor count={objectCount} onChange={setIoa} />
        <Field label="品质 QDS" wide><div className="checks">{["IV", "NT", "SB", "BL"].map((item) => <label key={item}><input type="checkbox" />{item}</label>)}</div></Field>
        <Field label="TEST"><button type="button" className={`switch ${test ? "on" : ""}`} onClick={() => setTest(!test)}><span><i /></span>{test ? "开启" : "关闭"}</button></Field>
      </div>
      <div className="send-row">
        <button className="link-button">更多参数 <IconChevronDown size={15} /></button>
        <button className="primary send" disabled={!connected || ioa === null} onClick={() => onSend(ioa)}><IconSend size={18} />{sent ? "再次上送" : "向实验室上送数据"}</button>
        <small>{ioa === null ? "请先修正 IOA" : connected ? "仅发送至当前实验室会话" : "实验室连接后可上送"}</small>
      </div>
    </section>
  );
}

function Progress({ sent, command = false, connected = false }) {
  const current = command ? (connected ? 5 : 1) : sent ? 4 : 3;
  const steps = command
    ? ["等待实验室连接", "链路已启动", "等待主站命令", "更新并上送反馈", "等待实验室判定"]
    : ["等待实验室连接", "链路已启动", "配置测试项", "上送测试数据", "等待实验室判定"];
  return (
    <section className="card progress-card">
      <div className="progress-name"><IconActivity size={18} /><strong>受检进度</strong><small>{command ? "LAB-CTRL-01" : "LAB-ITEM-03"}</small></div>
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

export function App({ onBack }) {
  const [theme, setTheme] = useState(() => localStorage.getItem("iec104-prototype-theme") === "dark" ? "dark" : "light");
  const [connection, setConnection] = useState("connected");
  const [expanded, setExpanded] = useState(false);
  const [selectedType, setSelectedType] = useState("C_SC_NA_1");
  const [sent, setSent] = useState(false);
  const [events, setEvents] = useState([]);
  const [frames, setFrames] = useState([]);
  const [selectedEvent, setSelectedEvent] = useState(0);
  const [status, setStatus] = useState("命令已应用，关联遥信反馈已更新并自发上送");
  const connected = connection === "connected";
  const selectedCommand = selectedType === "C_SC_NA_1" || selectedType === "C_SE_NC_1";

  useEffect(() => {
    localStorage.setItem("iec104-prototype-theme", theme);
  }, [theme]);

  useEffect(() => {
    if (connected && events.length === 0) {
      setEvents(connectedEvents);
      setFrames(connectedFrames);
      setSelectedEvent(6);
    }
  }, [connected, events.length]);

  const headerState = useMemo(() => connection === "idle" ? "未监听" : connection === "waiting" ? "等待实验室连接" : "实验室已连接", [connection]);

  function send(ioa) {
    const now = new Date();
    const time = `${now.toLocaleTimeString("zh-CN", { hour12: false })}.${String(now.getMilliseconds()).padStart(3, "0")}`;
    const frameId = frames.length + 1;
    const eventId = events.length + 1;
    const ioaBytes = [ioa & 0xFF, (ioa >> 8) & 0xFF, (ioa >> 16) & 0xFF]
      .map((byte) => byte.toString(16).toUpperCase().padStart(2, "0"))
      .join(" ");
    setFrames((value) => [...value, { id: frameId, time, direction: "TX", type: selectedType, summary: `68 0E 00 00 00 00 01 01 03 00 01 00 ${ioaBytes} 01` }]);
    const ioaHex = `0x${ioa.toString(16).toUpperCase().padStart(6, "0")}`;
    setEvents((value) => [...value, { id: eventId, time, level: "信息", category: "受检", text: `已向实验室上送 ${selectedType}，IOA=${ioa}（${ioaHex}），状态=合`, frames: [frameId] }]);
    setSelectedEvent(eventId);
    setSent(true);
    setStatus("测试数据已上送，等待实验室判定");
  }

  return (
    <div className="app-shell" data-theme={theme}>
      <header className="app-header">
        <button type="button" className="back-to-launcher" onClick={onBack}><IconArrowLeft size={16} />首页</button>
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
          <div className="work-column">
            {selectedCommand
              ? <ControlCard selected={selectedType} connected={connected} />
              : <UploadCard selected={selectedType} connected={connected} sent={sent} onSend={send} />}
            <Progress sent={sent} command={selectedCommand} connected={connected} />
          </div>
        </div>
        <CommunicationLog events={events} frames={frames} selectedId={selectedEvent} setSelectedId={setSelectedEvent} />
      </main>
      <footer><span>{status}</span><span>网页原型 · 演示数据</span><i /><span>规约：DL/T 634.5104</span><span>CA：1</span></footer>
    </div>
  );
}
