# Third-Party Notices

本项目（SKSEMenuTitleTranslate）整体以 **GNU General Public License version 3（GPL-3.0）** 许可发布，全文见根目录 `LICENSE`。

自 v2.3.0 起改用 **CommonLibSSE-NG** 构建（静态链接、`/MT` 静态 CRT）。CommonLibSSE-NG 自身为
GPL-3.0-or-later WITH Modding Exception AND GPL-3.0 Linking Exception，与 GPL-3.0 兼容。
本项目不再使用 MIT 许可证；早期版本的 MIT 声明已随换协议作废。

## 1. CommonLibSSE-NG v16.4.0

- 上游：https://github.com/alandtse/CommonLibSSE-NG
- 版本：tag `v16.4.0`（commit `9955ae3b18dd0aedbebb58fa207a4b7180eb6d67`）
- 许可证：GPL-3.0-or-later WITH Modding Exception AND GPL-3.0 Linking Exception
  - 原文：`LICENSES/CommonLibSSE-NG-GPL-3.0.txt`、`LICENSES/CommonLibSSE-NG-EXCEPTIONS.md`
- 对应源码：本仓库 tag `v2.3.0` 的源码 + 上游源码包 `CommonLibSSE-NG-16.4.0.zip`
  （SHA-256 `42452f1be4f219eb72ef5950301caa623b0da07be065da327bde0a0b81bbfd37`，随 GitHub Release 提供）

## 2. 实际静态链接进 DLL 的第三方组件

以下库的代码被链接进 `SKSEMenuTitleTranslate.dll`（导入表只依赖 KERNEL32/ole32/VERSION/USER32/SHELL32 等系统 DLL），
按它们各自的许可证保留版权声明：

| 组件 | 版本 | 许可证 | 版权文本 |
|---|---|---|---|
| spdlog | 1.17.0 (#1) | MIT | `LICENSES/spdlog-copyright.txt` |
| fmt | 12.2.1 | MIT | `LICENSES/fmt-copyright.txt` |

MIT 要求再分发二进制时随附版权声明与许可证文本，故本文件与 `LICENSES/` 目录保留。

## 3. 运行时互操作（非链接依赖，未分发其二进制）

- **SKSE64**：通过公开加载器接口（`SKSE::LoadInterface` / `MessagingInterface`）交互。
- **SKSE Menu Framework (SMF)**：通过运行时 `GetProcAddress` 解析其公开导出（`RenameSection`、`ig*` 等），不打包 SMF 本体，也不包含其头文件。
