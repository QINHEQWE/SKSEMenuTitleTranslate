# Third-Party Notices

本仓库中 **作者原创源码**（`plugin.cpp`、`lang_tables.h`、`build_lang_tables.py`、`CMakeLists.txt`、`build.bat` 等）以 **MIT** 许可证授权（见根目录 `LICENSE`）。

自 v2.3.0 起，构建系统改用 **CommonLibSSE-NG** 静态链接以提供统一的 SKSE 入口声明（`SKSEPluginInfo`）与 SKSE Messaging 封装。二进制 DLL 的第三方组件及许可证如下：

## 1. CommonLibSSE-NG v16.4.0

- 上游仓库：https://github.com/alandtse/CommonLibSSE-NG
- 对应版本：tag `v16.4.0`（提交 `9955ae3b18dd0aedbebb58fa207a4b7180eb6d67`）
- 许可证：**GPL-3.0-or-later WITH Modding Exception AND GPL-3.0 Linking Exception (with Corresponding Source)**
  - 原文：`LICENSES/CommonLibSSE-NG-GPL-3.0.txt` 与 `LICENSES/CommonLibSSE-NG-EXCEPTIONS.md`
  - 上游同时保留早期 MIT 代码归属声明：`LICENSES/CommonLibSSE-NG-legacy-MIT.txt`
- 对本项目的适用说明：
  - NG 的 **Modding Exception** 明确将 Skyrim（及其变体）列为 Modded Code：Skyrim mod 链接 NG 不会使该 mod 自身的代码被 GPL 覆盖，因此本插件原创代码继续以 MIT 发布。
  - 对应源码（Corresponding Source / 可重建源码）：本仓库对应 tag `v2.3.0` 的完整源码即为本插件对应源码；所链接的 CommonLibSSE-NG 对应源码包 `CommonLibSSE-NG-16.4.0.zip`（上游 tag 源码原包，SHA-256 `42452f1be4f219eb72ef5950301caa623b0da07be065da327bde0a0b81bbfd37`）随 Release v2.3.0 一并提供，也可从上游 tag 直接下载。

## 2. 通过 CommonLibSSE-NG 静态链接的构建依赖（x64-windows-static）

以下组件在编译时静态链接（或头文件内联）进 DLL，运行时**不需要用户单独安装任何 DLL 或 mod 前置**（除 SKSE 本身与翻译目标 SMF）：

| 组件 | 版本 | 许可证 | 版权文本位置 |
|---|---|---|---|
| spdlog | 1.17.0 (#1) | MIT | `LICENSES/spdlog-copyright.txt` |
| fmt | 12.2.1 | MIT | `LICENSES/fmt-copyright.txt` |
| DirectXTK | 2026-05-07 (#1) | MIT | `LICENSES/directxtk-copyright.txt` |
| DirectXMath | 2026-06-12 | MIT | `LICENSES/directxmath-copyright.txt` |
| rapidcsv | 9.07 | BSD-3-Clause | `LICENSES/rapidcsv-copyright.txt` |
| hde64 / MinHook 指令长度解码器 | 随 NG FetchContent | BSD-3-Clause (MinHook) / hde64 声明 | `LICENSES/hde64-LICENSE.txt` |

## 3. 运行时接口互操作（非链接依赖）

- **SKSE64**：本插件通过 SKSE 公开加载器接口（`SKSE::LoadInterface` / `MessagingInterface`）与 SKSE 交互，不随包分发任何 SKSE 二进制文件。
- **SKSE Menu Framework (SMF)**：通过运行时 `GetProcAddress` 解析其公开导出函数（`RenameSection`、`ig*` 等）互操作，不修改、不打包 SMF 本体文件。SMF 本体采用 GPL-3.0（其 API 头文件为 LGPL-2.1）；本项目源码未包含 SMF 头文件。
