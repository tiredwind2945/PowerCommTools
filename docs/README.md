# 文档索引

- [项目架构](../ARCHITECTURE.md)
- [开发约束](../AGENTS.md)
- [构建说明](build.md)
- [日志系统](logging.md)
- [设置持久化](settings.md)
- [界面语言与翻译](internationalization.md)
- [网络工具实现说明](networktools.md)
- [IEC104 客户端实现说明](iec104client.md)
- [IEC104 服务端实现说明](iec104server.md)
- [IEC61850 客户端实现说明](iec61850client.md)
- [IEC61850 服务端实现说明](iec61850server.md)
- [通用通信信息输出窗口需求设计](design/communicationlogrequirements.md)
- [Modbus RTU 调试](design/modbusrtu.md)
- [Modbus TCP 调试](design/modbustcp.md)
- [文件解析模块需求与审核结论](design/文件解析模块_需求设计_v2.md)
- [界面设计验证记录](designqa.md)
- [网络检测需求](design/network/networkdiagnosticsrequirements.md)
- [网卡、IP 与路由需求](design/network/networkinforequirements.md)

模块设计文档应随对应功能落地，不提前创建空白设计层。

- [IEC104 点号设计规则](iec104pointnumbering.md)：真实点号、界面序号、IOA 换算及导入判定规则。
- [IEC104 健壮性自动化流程](iec104robustness.md)：重连压力、异常链路、高并发、长稳与输出契约的独立回归。
