# PowerCommTools 架构说明

本文档是项目结构、依赖方向和运行时边界的统一入口。开发与 AI 修改约束见
[AGENTS.md](AGENTS.md)，产品目标和使用入口见 [README.md](README.md)。

## 1. 系统定位

PowerCommTools 是电力通信桌面工具集的产品层，使用 Qt 6、QML/Qt Quick、C++17
和 CMake。它负责界面、交互、流程编排、配置、日志和数据展示；协议状态机、报文
编解码和工程数据解析属于 PowerCommCore。

```text
QML / Qt Quick UI
        ↓
ViewModel / Controller
        ↓
Product Service / Adapter
        ↓
PowerCommCore
        ↓
第三方协议库
```

依赖只能向下。QML 不直接访问协议库，PowerCommCore 不依赖任何 PowerCommTools
类型。跨线程结果通过 signals/slots 或异步接口回到 GUI 线程。

## 2. 当前重要边界

PowerCommTools 采用 Qt 6。同级 PowerCommCore 默认仍使用 Qt 5.15，但已提供并验证
Common、DataModel、Data 与 IEC104 的 Qt 6 构建路径；本项目在进程内启用 Data（SCL、
RCD、CIM/E 与 XLS/XLSX 点表解析）和 IEC104 公共目标。Core 的 IEC103、FileTransfer、
TimeSync 与 IEC61850 协议模块仍不得与本项目混合链接，除非后续分别完成 Qt 6 迁移和
回归；保留 Qt 5 的能力必须通过独立进程和稳定 IPC 契约隔离。

禁止把 Core 协议代码复制到本仓库作为临时绕过。

## 3. 目录职责

```text
powercommtools/
├── .build/                 CMake 中间文件（忽略）
├── install/                cmake --install 的可运行树（忽略）
├── dist/                   最终发布包（忽略）
├── cmake/                  可复用 CMake 模块
├── docs/                   产品、开发和运维文档
├── packaging/              Windows/Linux 打包脚本
├── src/
│   ├── app/                入口与应用级组装
│   ├── qml/                应用外壳、共享纯视觉组件和主题
│   ├── resources/          应用图标、翻译和编译期资源
│   ├── modules/            IEC104、网络诊断等完整产品模块
│   ├── datatools/          SCD/CIM-E 等数据工具的页面与编排
│   └── services/           跨页面设置、日志和工作区服务
├── tests/                  非 UI 核心逻辑测试
└── third_party/            本产品直接拥有的少量第三方依赖与许可证
```

安装器图标、清单和发布模板等非运行时资源放入 `packaging/resources/`；文档图片放入
`docs/images/`。三类资源不得混用。

`src/qml/` 只保存应用外壳和两个以上功能稳定复用的纯视觉类型。协议工具、网络诊断
等完整产品功能统一放入 `src/modules/`；数据查看与转换功能放入 `src/datatools/`。
功能专属 QML 页面与其 Controller、Model 放在同一目录，物理目录不要求与 QML 资源
别名一致。只有产生真实职责时才增加目录；需要跨模块复用的 C++ QML 类型形成后，再
建立对应共享目录。

## 4. QML 与 C++ 边界

- QML 负责布局、视觉状态、输入和轻量交互。
- ViewModel/Controller 暴露小而稳定的属性、命令和信号。
- Service 管理配置、日志、文件和跨页面生命周期。
- `src/services/communicationlog` 提供跨协议复用的通信事件/报文 QML 面板、展示模型、
  批量缓冲和导出编排；它只接收协议模块适配后的记录，不访问协议栈，也不解析协议字节。
- 大数据列表使用 C++ `QAbstractItemModel`，不在 QML 中维护协议数据副本。
- 文件校验规则由 PowerCommCore 返回结构化结果，产品侧将其适配为只读问题 Model，并负责
  筛选及定位回当前浏览上下文；QML 不推断或复制校验规则。
- 文件解析多标签工作区在 `src/datatools/fileanalysis` 内管理文档会话；每个标签独立拥有
  Controller、数据 Model、筛选和选中状态，工作区级操作只转发给当前活动会话。
- 网络、解析、导入和批量任务不得阻塞 GUI 线程。
- QML 文件采用 PascalCase；C++ 文件仍采用全小写无分隔符命名。

## 5. 构建与发布布局

```text
源码 ──cmake configure/build──> .build/<preset>/
     ──cmake install──────────> install/<preset>/
     ──packaging──────────────> dist/PowerCommTools_<version>/ 或压缩包
```

打包只消费已安装的 Release 树，不从编译中间目录任意抓取文件。Windows 使用
`windeployqt --qmldir` 收集 Qt/QML 运行时；Linux 打包入口先保留明确检查，待目标
发行版和部署格式确定后再完善，不假定开发机产物可直接跨发行版运行。

## 6. 初期模块顺序

1. 应用外壳、导航、主题和错误边界；
2. 统一日志与设置；
3. 在已验证的 Qt 6 边界内接入 PowerCommCore IEC104；
4. 完成 IEC104 Client 的遥控等剩余能力，再实现 Server、报文监视、点表和批量模拟；
5. 再进入 IEC61850 与数据查看工具。
