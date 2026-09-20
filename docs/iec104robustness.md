# IEC104 健壮性自动化流程

104 模块的链路健壮性与长稳由独立测试目标 `iec104robustnesstest`、CTest 用例
`iec104robustness` 承载。它按固定顺序跑完一条端到端流程，覆盖产品层可观察的契约，
用于发现常规功能回归无法暴露的链路与生命周期问题。

## 流程步骤与断言

| 步骤 | 做法 | 断言 |
| --- | --- | --- |
| 连接 | 客户端控制器连 Core 服务端并完成 STARTDT | `connected()`，收到帧，状态文案为“已连接” |
| 断线 | 主动断开 | 不进入自动重连，状态回到“未连接” |
| 自动重连 | 停止服务端后重启 | 期间 `retryPending()` 为“等待自动重连”，服务端恢复后自行连回 |
| 重连 1000 次 | 逐次连接/断开 1000 次 | 每轮都完成握手，服务端会话逐轮回收，结束时无残留会话 |
| 对端异常关闭 | 对端完成握手后暴力中断 TCP | 识别为异常断线、进入等待自动重连、通信日志留下断开记录，随后可连回正常服务端 |
| 半连接 | TCP 已建立但不回 STARTDT | 观察窗内不得误判为已连接；T1 超时后收敛到等待自动重连 |
| 超时 | 链路正常但对端不回激活确认 | 命令在确认超时后收敛为“命令未完成”，文案含“命令确认超时”，命令通道恢复可用 |
| 高并发收发 | 4 个会话并存，服务端持续自发上送，客户端同时总召、链路测试与上送 | 传输量增长、数据量有界、4 个会话在线、服务端收到主站上送 |
| 服务停止 | 服务端控制器停止监听 | 停止后清零会话，端口可回收并再次启动 |
| 服务再次启动 | 同一端口重新监听 | 客户端自动恢复传输，活跃会话重新建立 |
| 内存长期运行 | 反复连接、收发与异常中断，每秒采样工作集 | 轮次大于 0 且结束/峰值工作集相对基线增长不超过阈值（64 MB / 96 MB） |
| PointValue 输出契约 | 遥信/遥测点值与品质经总召与自发上送回到客户端模型 | 遥信输出合/分、遥测输出短浮点、品质码原样保留（IV/NT）、总召使用当前值、遥控联动反馈点沿用同一契约 |

对端异常关闭与半连接使用测试内的最小 TCP 对端桩制造（只识别 6 字节 U 帧 STARTDT_ACT），
不实现任何协议业务，也不替代 Core 的协议回归。

## 运行

```powershell
cmake -S . -B .build/iec104-robustness -G "Visual Studio 17 2022" -A x64 `
    -DPOWERCOMMTOOLS_BUILD_TESTS=ON -DCMAKE_PREFIX_PATH=C:/Qt/6.10.0/msvc2022_64
# tests 目录以 EXCLUDE_FROM_ALL 引入，测试工程不会进入 .sln，
# cmake --build --target 无法解析；直接构建该工程文件。
& "C:\Program Files\Microsoft Visual Studio\2022\Professional\MSBuild\Current\Bin\MSBuild.exe" `
    .build\iec104-robustness\tests\iec104robustness\iec104robustnesstest.vcxproj `
    /p:Configuration=Debug /p:Platform=x64 /m:8 /v:minimal
ctest --test-dir .build/iec104-robustness -C Debug -R "^iec104robustness$" --output-on-failure
```

该用例包含 1000 次重连与 60 秒长稳，CTest 超时设为 1800 秒。两个环境变量用于临时调整规模：

- `IEC104_ROBUSTNESS_RECONNECTS`：重连次数，默认 1000；
- `IEC104_ROBUSTNESS_LONG_RUN_MS`：长稳时长（毫秒），默认 60000。

逐帧日志会随压力用例暴增，测试内统一关闭 `powercomm.comm.packet.*` 分类；
统计行用 ASCII 输出，保证任何终端下可读。

## 消毒器

- **ASan**：本机 MSVC 14.44 支持 `/fsanitize=address`（已用越界写探针验证运行时生效）。
  配置时追加 `-DCMAKE_CXX_FLAGS=/fsanitize=address`，并把 Debug 的运行时检查换成
  `/MDd /Zi /Ob0 /Od`（`/RTC1` 与 ASan 冲突）；运行前把
  `VC\Tools\MSVC\<版本>\bin\HostX64\x64` 加入 `PATH` 以加载 ASan 运行时 DLL。
- **UBSan / TSan**：MSVC 不提供，编译器以 `warning D9002: 忽略未知选项` 直接忽略
  `/fsanitize=undefined` 与 `/fsanitize=thread`；本机也没有 clang-cl、MinGW 之外的
  LLVM 工具链或 WSL 可用，因此需要 UBSan/TSan 结论时必须在 Linux + clang 环境另跑。
