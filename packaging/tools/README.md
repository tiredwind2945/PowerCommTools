# 打包工具模块

存放打包流程需要的第三方二进制模块，不参与应用程序编译，也不被主程序链接。

## 7zSD.sfx

| 项目 | 内容 |
| --- | --- |
| 文件 | `7zSD.sfx`（129024 字节） |
| 来源 | 7-Zip 26.02 官方发行版的自解压模块 |
| 版本 | FileVersion 26.02 / ProductVersion 26.02 |
| 作者 / 版权 | Igor Pavlov，Copyright (c) 1999-2026 Igor Pavlov |
| 许可证 | 7-Zip 许可证：GNU LGPL，另含 unRAR restriction |
| 本地修改 | 无，原样保存 |
| 用途 | `packaging/package_standalone_windows.ps1` 把 7z 归档与 SFX 配置合并为单文件自解压 exe |

该模块只作为独立封装器拼接在生成物前面，不链接进 PowerCommTools，
因此不改变产品自身的许可证。分发单文件包时应保留其原始版权声明；
如需替换模块，把同源版本的 `7zSD.sfx` 覆盖到本目录即可，无需修改脚本。

升级方式：从 7-Zip 官方发行版或 LZMA SDK 取得新的 `7zSD.sfx`，更新本文件的
版本、大小与版权信息，并重新验证 `package_standalone_windows.ps1` 生成的包能正常启动。
