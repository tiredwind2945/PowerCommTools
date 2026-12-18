# 界面语言与翻译

[English](internationalization.md) · **简体中文**

## 当前交付范围

设置页提供“跟随系统 / 简体中文 / English”，选择立即生效并持久化。协议独立程序不加载
完整工具集的设置页，改由窗口标题栏的设置弹窗提供同一组语言选项，主题模式与日志诊断也在
该弹窗中，版本与路径信息经“关于”小弹窗查看；四个程序各自保存 `interface/language`，互不影响。
当前翻译覆盖应用导航、首页、设置页、各独立程序入口的端选择页与标题栏设置弹窗、IEC104 Client/Server
（含服务端点值赋值、规约测试用例矩阵与受检点配置）、IEC61850 Client/Server、网络诊断、
文件分析、点表导入、Modbus RTU 调试原型、产品侧 `tr()` 提示及共享通信日志面板。英语与简体中文
目录覆盖当前全部产品模块；新增界面文字仍须在合入前同步并审校两份目录。

已有记录（日志摘要、已发生的错误、导入结果等）保留生成时的文字，切换后不重新解释
历史记录。PowerCommCore 返回的协议事件、解析错误和工程字段保持原文；后续应通过
稳定错误码与参数在产品层本地化，不得通过反向匹配错误文本推断业务语义。

## 服务与生命周期

- `src/services/language/LanguageService` 管理 `QTranslator`，经统一 Settings Service
  在 `interface/language` 保存 `system`、`zh-CN` 或 `en`，不访问协议对象。
- QML 宿主使用 `languageqmltypes.h` 的 foreign singleton 注册。生产应用只有一个
  QML 引擎和一个语言服务；翻译器是进程级资源，不支持多个引擎同时选择不同语言。
- 完整工具集经设置页切换语言；`ProtocolApplicationWindow` 的标题栏设置弹窗为协议独立
  程序提供同一入口（主题列表 `ThemeModeList` 的文案同样按上下文翻译），切换后经
  `QQmlEngine::retranslate()` 原地刷新，不重建页面。
- 应用入口在加载页面前创建语言服务；服务的生命周期由引擎管理，切换调用
  `QQmlEngine::retranslate()`，不重新加载组件或断开通信。
- 首次启动默认跟随系统；按系统 UI 语言优先顺序匹配英语或简体中文，其余回退英语。
  繁体中文不自动映射为简体中文。系统语言在启动时或重新选择“跟随系统”时解析，
  不监控操作系统设置的实时变化。
- 无效持久化值按跟随系统处理；无效运行时选择返回失败，不改设置。新资源先加载再
  替换旧翻译器，加载失败时保留当前语言并在设置页显示错误。
- C++ 的连接状态、点表类型、质量显示和网络检测状态通过应用 `LanguageChange` 事件发出
  显示更新；不重建模型、不重新采集数据。导航页面用稳定数量和组件实例装配，翻译只
  更新标签。
- ComboBox 的业务选项保持稳定，`AppComboBox.translationContext` 只翻译显示文字，
  不因语言变化重置筛选、点类型、质量或地址换算规则。

## 翻译资源与开发约定

资源位于 `src/resources/translations/`：`powercommtoolsen.ts` 与
`powercommtoolszhcn.ts`。LinguistTools 在构建时生成 `.qm`，经
`powercommtools_language` 目标嵌入 `/i18n`，安装不依赖开发机目录或外置翻译文件。

新增用户文字使用英文源文本以及 `qsTr()` / `tr()`，动态参数用 `%1` 等占位符，
不拼接句子。现有中文源文本本阶段保留，避免大范围修改已有业务及测试；两份目录
为这些旧文本提供明确翻译。缺失条目由 Qt 回退源文本，因此旧中文源文本缺译时仍会
显示中文，不能宣称所有缺译均能回退英文。修改源文本后必须同步两份目录。

稳定模型中的文字用 `QT_TR_NOOP()` 标记，再用正确上下文的 `qsTranslate()` 显示。
上下文必须与提取的 QML 文件名或 C++ 类名一致。共享层的四遥名称映射是唯一例外：
`iec104corecontract.cpp` 用命名空间 `Iec104Shared` 作为上下文，客户端与服务端共用条目，
避免同一份名称在两个模块的模型上下文里重复维护。协议标识（IOA、COT、ASDU、STARTDT
等）、用户点名和数据不翻译。语言选择不调用 `QLocale::setDefault()`，不改变数值、
时区、日期和导出字段契约。日志和导出的原始记录不会在切换语言时被改写。

更新目录可调用已配置目录中的显式目标（不会构建主程序）：

```powershell
cmake --build .build/languagetestsqt610 --config Debug --target powercommtools_translations_update
```

然后使用 Qt Linguist 审校两份 `.ts`。普通构建只编译翻译资源，不自动改写源目录。
提取清单递归包含 `src/app`、`src/qml`、`src/modules` 和 `src/services` 中的 QML/C++ 源码，
新增产品模块或独立程序入口无需另行登记目录；仍须确认新增生产源码已加入所属 CMake 目标。

## 术语

| 中文 | 英文 |
| --- | --- |
| 遥信 | Indications；单点使用 Single-point indication |
| 遥测 | Measurements |
| 遥控 | Controls |
| 遥调 | Setpoints |
| 总召唤 | General interrogation |
| 完整性扫描 | Integrity scan |
| 网卡 | Network adapter；空间不足时使用 Adapter |
| 点表 | Point table |
| 公共地址 | Common address (CA) |
| 信息体地址 | Information object address (IOA) |
| 品质 / 质量 | Quality |
| 非当前值 | Not topical |
| 主动上送 | Spontaneous transmission |

## 验证

独立语言测试不依赖协议模块，也不构建或运行主程序：

```powershell
cmake -S tests/language -B .build/languagetestsqt610 -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH=<Qt6.10目录>
cmake --build .build/languagetestsqt610 --config Debug --target languageservicetest --parallel 4
ctest --test-dir .build/languagetestsqt610 -C Debug -R "^languageservice$" --output-on-failure
```

`languageservice` 覆盖系统匹配、回退、无效选择、保存恢复、重复切换、设置页原地刷新、
目录完成度、英文目录残留中文与占位符。`applicationnavigation` 覆盖网络诊断、文件分析、
IEC61850 Client 页面原地切换，以及真实本地 IEC104 连接中的切换回归；验证控制器、
连接、数据、选中点、筛选和当前工作区保持，模型通过显示通知刷新。
使用构建说明中的独立完整测试目录，显式构建 `applicationnavigationtest` 并筛选
`^applicationnavigation$`。受影响控件与模块的回归目标见构建说明。
