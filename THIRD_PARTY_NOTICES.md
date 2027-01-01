# Third-Party Notices

本项目（SKSEMenuTitleTranslate）整体以 **GNU General Public License version 3（GPL-3.0）** 许可证发布，许可证全文见根目录 `LICENSE`。
自 v2.3.0 起构建系统改用 **CommonLibSSE-NG** 静态链接（提供统一的 SKSE 入口声明 `SKSEPluginInfo` 与 SKSE Messaging 封装），GPL-3.0 与 CommonLibSSE-NG 的 GPL-3.0-or-later 完全兼容。第三方组件的原始版权与许可证归属如下：

## 1. CommonLibSSE-NG v16.4.0

- 上游仓库：https://github.com/alandtse/CommonLibSSE-NG
- 对应版本：tag `v16.4.0`（提交 `9955ae3b18dd0aedbebb58fa207a4b7180eb6d67`）
- 上游许可证：**GPL-3.0-or-later WITH Modding Exception AND GPL-3.0 Linking Exception (with Corresponding Source)**
  - 许可证原文：`LICENSES/CommonLibSSE-NG-GPL-3.0.txt` 与 `LICENSES/CommonLibSSE-NG-EXCEPTIONS.md`
  - 上游保留的早期 MIT 归属声明：`LICENSES/CommonLibSSE-NG-legacy-MIT.txt`（仅为上游历史版权归属记录，不代表本插件的当前许可证）
- 对应源码（Corresponding Source）：本仓库 tag `v2.3.0` 的完整源码为本插件对应源码；所链接的 CommonLibSSE-NG 源码包 `CommonLibSSE-NG-16.4.0.zip`（上游 tag 原包，SHA-256 `42452f1be4f219eb72ef5950301caa623b0da07be065da327bde0a0b81bbfd37`）随 GitHub Release v2.3.0 一并提供，也可从上游 tag 下载。发布包根目录同时附带 `LICENSE`（GPL-3.0 全文）、`README.md` 与本文件。

## 2. 通过 CommonLibSSE-NG 静态链接的构建依赖（x64-windows-static）

以下组件在编译时静态链接（或头文件内联）进 DLL。它们各自的许可证保持原样，用户运行时不需要单独安装这些库：

| 组件 | 版本 | 许可证 | 版权文本位置（GitHub 仓库内） |
|---|---|---|---|
| spdlog | 1.17.0 (#1) | MIT | `LICENSES/spdlog-copyright.txt` |
| fmt | 12.2.1 | MIT | `LICENSES/fmt-copyright.txt` |
| DirectXTK | 2026-05-07 (#1) | MIT | `LICENSES/directxtk-copyright.txt` |
| DirectXMath | 2026-06-12 | MIT | `LICENSES/directxmath-copyright.txt` |
| rapidcsv | 9.07 | BSD-3-Clause | `LICENSES/rapidcsv-copyright.txt` |
| hde64 / MinHook 指令长度解码器 | 随 NG FetchContent | BSD-3-Clause 等（见原文） | `LICENSES/hde64-LICENSE.txt` |

## 3. 运行时接口互操作（非链接依赖）

- **SKSE64**：本插件通过 SKSE 公开加载器接口（`SKSE::LoadInterface` / `MessagingInterface`）与 SKSE 交互，不随包分发任何 SKSE 二进制文件。
- **SKSE Menu Framework (SMF)**：通过运行时 `GetProcAddress` 解析其公开导出函数（`RenameSection`、`ig*` 等）互操作，不修改、不打包 SMF 本体文件。SMF 本体采用 GPL-3.0（其 API 头文件为 LGPL-2.1）；本项目源码未包含 SMF 头文件。
