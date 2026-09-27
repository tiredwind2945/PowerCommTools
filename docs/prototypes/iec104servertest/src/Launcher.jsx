import { useState } from "react";
import {
  IconActivity,
  IconDeviceDesktop,
  IconLayersIntersect,
  IconPlayerPlay,
  IconServer,
  IconSitemap,
} from "@tabler/icons-react";

const protocols = [
  { id: "iec104", name: "IEC 104", icon: IconSitemap },
  { id: "iec61850", name: "IEC 61850", icon: IconLayersIntersect },
  { id: "cms", name: "CMS", icon: IconServer },
];

export function Launcher({ onEnterServer, onEnterClient }) {
  const [selected, setSelected] = useState("iec104");
  const protocol = protocols.find((item) => item.id === selected);
  const serverAvailable = selected === "iec104";

  return (
    <div className="launcher">
      <header className="launcher-header">
        <span className="launcher-brand" aria-hidden="true"><IconActivity size={28} stroke={2.1} /></span>
        <strong>PowerCommTest</strong>
        <span className="launcher-header-divider" />
        <span>电力通信规约测试软件</span>
      </header>

      <div className="launcher-body">
        <nav className="launcher-nav" aria-label="选择测试规约">
          {protocols.map((item) => {
            const Icon = item.icon;
            return (
              <button
                key={item.id}
                type="button"
                className={selected === item.id ? "launcher-nav-item selected" : "launcher-nav-item"}
                aria-current={selected === item.id ? "page" : undefined}
                onClick={() => setSelected(item.id)}
              >
                <Icon size={32} stroke={1.8} aria-hidden="true" />
                <span>{item.name}</span>
              </button>
            );
          })}
        </nav>

        <main className="launcher-main">
          <h1>{protocol.name}</h1>
          <p className="launcher-subtitle">选择本工具在测试中的角色</p>

          <div className="launcher-roles">
            <section className={serverAvailable ? "launcher-role available" : "launcher-role"} aria-labelledby="client-title">
              <IconDeviceDesktop className="launcher-role-icon" size={58} stroke={1.7} aria-hidden="true" />
              <div className="launcher-role-title">
                <h2 id="client-title">客户端测试</h2>
                <span className={serverAvailable ? "launcher-status partial" : "launcher-status planned"}>{serverAvailable ? "原型可评审 · 部分引擎能力" : "规划中"}</span>
              </div>
              <p>{serverAvailable
                ? <><span className="launcher-description-wide">本工具作为 IEC 104 客户端，模拟主站，<br />对被测从站进行测试。</span><span className="launcher-description-compact">本工具模拟 IEC 104 主站，测试被测从站。</span></>
                : `本工具作为 ${protocol.name} 客户端，连接被测设备并进行测试。`}</p>
              {serverAvailable && <>
                <p className="launcher-capability">覆盖链路、采集、控制与扩展服务测试设计。</p>
                <button type="button" className="launcher-enter" onClick={onEnterClient}>
                  <IconPlayerPlay size={27} stroke={1.8} aria-hidden="true" />评审客户端界面
                </button>
              </>}
            </section>

            <section className={serverAvailable ? "launcher-role available" : "launcher-role"} aria-labelledby="server-title">
              <IconServer className="launcher-role-icon" size={58} stroke={1.7} aria-hidden="true" />
              <div className="launcher-role-title">
                <h2 id="server-title">服务端测试</h2>
                <span className={serverAvailable ? "launcher-status partial" : "launcher-status planned"}>
                  {serverAvailable ? "已接入 · 部分用例" : "规划中"}
                </span>
              </div>
              <p>{serverAvailable
                ? <><span className="launcher-description-wide">本工具作为 IEC 104 服务端，模拟从站，<br />等待被测主站连接并进行测试。</span><span className="launcher-description-compact">本工具模拟 IEC 104 从站，等待被测主站连接。</span></>
                : `本工具作为 ${protocol.name} 服务端，等待被测设备连接并进行测试。`}</p>
              {serverAvailable && <>
                <p className="launcher-capability">当前支持监听、点值上送及部分用例。</p>
                <button type="button" className="launcher-enter" onClick={onEnterServer}>
                  <IconPlayerPlay size={27} stroke={1.8} aria-hidden="true" />进入测试
                </button>
              </>}
            </section>
          </div>
          <p className="launcher-prototype-note">网页界面原型；测试页中的通信与结果为演示数据。</p>
        </main>
      </div>
    </div>
  );
}
