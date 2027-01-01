# SKSEMenuTitleTranslate

用外部 JSON 词典翻译 **SKSE Menu Framework (SMF)** 3.x 主列表分区标题，并内置菜单内实时编辑器。通过 SMF 官方导出 `RenameSection` 在运行时改名，**不修改任何原 mod 的 DLL**。从 v2.3.0 起使用 **CommonLibSSE-NG** 构建。

> A lightweight SKSE plugin that translates SKSE Menu Framework section titles from an external JSON dictionary (or an in-menu live editor) via SMF's official `RenameSection` export. No original mod files are modified. Built with CommonLibSSE-NG; see [English summary](#english-summary).

## 功能

- **外置 JSON 词典**：`Data/SKSE/Plugins/SKSEMenuTitleTranslate.json`（即 mod 内的 `SKSE/Plugins/SKSEMenuTitleTranslate.json`）维护 `"原英文标题": "译文"`。首次进入游戏（SMF 已加载）时若文件不存在会自动创建 `{}`，无需手动新建。
- **菜单内实时编辑器**：按 F7 打开 SMF 菜单 → 展开 **「菜单标题翻译」** → 点击子项 **「实时编辑」**。支持回车/失焦提交、行内应用/清除、应用全部、一键恢复英文、重载词典、按原文搜索、手动「扫描新标题」。打字过程不改名、不写盘。
- **自动收集未翻译标题**：首次打开菜单时后台扫描磁盘 `Data\SKSE\Plugins\*.dll` 的数据段字符串，用 SMF `GetSectionFlags` 真实验证是否为已注册分区；支持变体扩展（`@前缀`、`.esp` 后缀、`名称+版本号` 日志串）和路径段切分（如 PDB 调试路径中嵌的标题），以 `"标题": ""` 形式追加进同一词典（不覆盖已有译文）。
- **多语言界面（17 种语言 + 自动识别）**：仿 LongLegSeatedFix，默认 `sLanguage=auto` 跟随 Windows 显示语言；也可在编辑器顶部下拉框实时切换，自动写回 `SKSEMenuTitleTranslate.ini`（保留注释与 `OutputDir`）。
- **区分明显的状态界面**：概览进度条、已翻译/未翻译/未提交修改三色徽标与计数、待翻译/已翻译/全部三个分页、红/绿操作结果横幅。
- **写到 mod 真实目录**：日志与词典默认通过真实句柄路径写回本 mod 所在磁盘目录，绕过 MO2 Overwrite 重定向；可用 ini `[Output] OutputDir=` 手动指定。

## 更新记录

- **v2.3.1**：实时编辑器的行内状态提示与顶部横幅改为「消息 ID + 参数」在渲染时按当前界面语言现拼，切换界面语言后「Active / 当前已生效」等旧提示立即跟随翻译（不再停在切换前语言的副本）。

## 运行要求与多版本兼容

- 必需：**SKSE64** 和 **SKSE Menu Framework 3.x**（Nexus 120352）。
- 本插件静态链接 CommonLibSSE-NG 与 CRT（`/MT`），运行时**不需要**用户单独安装 Address Library 或任何额外 DLL（SMF 自身的前置要求以 SMF 页面为准）。若显示非拉丁文字，请在 SMF 设置里开启对应字体字形（中文：`EnableChinese = true` 并选用支持中文的字体）。

v2.3.0 单 DLL 实机兼容测试（主菜单加载、到达 `kDataLoaded` message 8、接入 SMF 3.80、干净退出、无新 crash log，6/6 场景通过）：

| 运行时 | SKSE 版本 | 结果 |
|---|---|---|
| Skyrim SE 1.5.97 | 2.0.20 | 通过（含无 SMF / 有 SMF 两种场景） |
| Skyrim AE 1.6.1170 | 2.2.8 | 通过（含无 SMF / 有 SMF 两种场景） |
| Skyrim AE 1.7.104 | 2.3.1 | 通过（含无 SMF / 有 SMF 两种场景） |

## 安装（MO2 / Vortex）

1. 从 [Releases](https://github.com/QINHEQWE/SKSEMenuTitleTranslate/releases) 下载最新版 `SKSEMenuTitleTranslate_vX.Y.Z.zip`（包含 `SKSE/Plugins/SKSEMenuTitleTranslate.dll`，以及根目录附带的 `LICENSE` 许可证与 `README.md` 说明文件；不包含个人词典 JSON/ini），用 MO2 直接安装启用。
2. 进游戏打开一次 SMF 菜单（默认 F7）即应用词典并自动生成词典 JSON。

卸载：MO2 取消勾选本 mod 即可，不修改任何其他 mod 的文件。

## 词典格式与规则

文件：`Data/SKSE/Plugins/SKSEMenuTitleTranslate.json`（UTF-8，支持 BOM，扁平对象）。

```json
{
  "Original Title A": "译文甲",
  "Original Title B": "译文乙"
}
```

- **键**：菜单里显示的英文原文（区分大小写，首尾空白自动 trim）。
- **保留英文**：删除该条，或值留空 `""`（空值视为待填/不改名）。
- **译文限制**：不能含 `/`（SMF 路径分隔符）、控制字符，不能与别的标题撞名（否则跳过并记日志）。
- 外部直接改 JSON 文件后，在实时编辑器点「重载词典」或重启游戏生效；在菜单编辑器里修改则立即生效并写回文件。

### 可选 ini（`SKSEMenuTitleTranslate.ini`）

见仓库 `SKSEMenuTitleTranslate.ini.example`：
- `[Output] OutputDir=<真实绝对路径>`：覆盖日志/词典输出目录（留空或省略则自动探测插件真实目录）。
- `[General] sLanguage=auto`：界面语言，`auto` 或 `en/zhs/zht/ja/ko/de/fr/it/es/pl/ru/ptbr/pt/hu/tr/uk/ar`。

## 日志说明

同目录 `SKSEMenuTitleTranslate.log`（每次启动重写）：
- `[ok] A -> B`：已成功改名；`(重新/再次应用)` 表示对晚注册或重复出现的原名补改
- `[miss]`：原文当前不在菜单中（后续开菜单会重试，同条只记一次避免刷屏）
- `[warn]`：重名、非法字符或 SMF 拒绝改名等告警

## 编译（CommonLibSSE-NG）

要求：VS 2022（MSVC x64，C++23）、CMake ≥ 3.21、Ninja、vcpkg（`x64-windows-static` 安装好 `spdlog`、`fmt`、`directxtk`、`rapidcsv`）、CommonLibSSE-NG 源码（开发使用 tag `v16.4.0`）。

- 源码路径请放在**纯 ASCII 路径**下构建（避免中文路径触发 MSBuild 编码问题）。
- 用本机 `build.bat`（注释为英文；可通过环境变量 `VCPKG_ROOT`、`COMMONLIBSSE_NG_DIR`、`HDE64_SRC_DIR` 覆盖默认路径），或直接 CMake：

```bat
cmake -B build -S . -G Ninja ^
  -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_TOOLCHAIN_FILE=C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake ^
  -DVCPKG_MANIFEST_MODE=OFF -DVCPKG_TARGET_TRIPLET=x64-windows-static ^
  -DENABLE_SKYRIM_SE=ON -DENABLE_SKYRIM_AE=ON -DENABLE_SKYRIM_VR=OFF -DBUILD_TESTS=OFF ^
  -DCOMMONLIBSSE_NG_DIR=C:/path/to/CommonLibSSE-NG
cmake --build build
```

产物：`build/SKSEMenuTitleTranslate.dll`（同一份 DLL 通吃 SE 1.5.97 与 AE 各版本）。`lang_tables.h` 若需改文案，先编辑并运行 `python build_lang_tables.py` 重新生成（内置字段数校验）。

## 许可证（License）

- 本项目整体采用 **GPL-3.0（GNU General Public License version 3）** 许可证，全文见根目录 `LICENSE`（仓库源码与发布 zip 根目录均附带该文件）。代码编写有 AI 辅助。
- 静态链接的 **CommonLibSSE-NG**（GPL-3.0-or-later 附带 Modding Exception / Linking Exception）与 GPL-3.0 兼容；静态链接的第三方组件版权与许可证见 `LICENSES/` 目录（位于 GitHub 仓库内）。

致谢：
- [SKSE Menu Framework](https://github.com/QTR-Modding/SKSE-Menu-Framework-3)（Thiago / QTR-Modding）提供 `RenameSection` 等导出接口
- [CommonLibSSE-NG](https://github.com/alandtse/CommonLibSSE-NG) 提供 SKSE 接口与多版本声明封装
- [SKSE](https://skse.silverlock.org/) 团队

---

## English summary

**What it does**: Renames top-level section titles in the **SKSE Menu Framework (SMF) 3.x** from an external JSON dictionary (`SKSE/Plugins/SKSEMenuTitleTranslate.json`, `"Original Title": "Translation"`), using SMF's official `RenameSection` export. Never modifies original mod DLLs.

**Requirements**: SKSE64 and SMF 3.x. v2.3.0+ is built with CommonLibSSE-NG (statically linked, static CRT): one DLL works on **Skyrim SE 1.5.97 (SKSE 2.0.20)**, **AE 1.6.1170 (SKSE 2.2.8)** and **AE 1.7.104 (SKSE 2.3.1)** — all three verified in-game on real runtimes (tested both without SMF and with SMF 3.80 loaded).

**Install & use**: Install the release zip (contains `SKSE/Plugins/SKSEMenuTitleTranslate.dll` plus `LICENSE` and `README.md` at the root) via MO2/Vortex. Launch the game and open the SMF menu (default F7): the dictionary JSON is auto-created on first run if missing, and untranslated section titles found on disk are appended as `"Title": ""`. Fill values (or edit live) and open the group `菜单标题翻译` → sub-page `实时编辑` to rename in real time without restarting. Empty values keep English.

**In-game UI language**: The editor UI itself supports 17 languages plus `auto` (Windows locale detection), selectable from the dropdown at the top of the editor page or `sLanguage=` under `[General]` in `SKSEMenuTitleTranslate.ini`.

**Limitations**: Translates section titles only, not widget labels inside mod pages. Uninstalling may leave custom category/order keys in SMF's menu config keyed by translated names.

**License**: **GPL-3.0** (full text in `LICENSE`, also included in the release zip alongside `README.md`). Bundled static dependencies keep their respective licenses; see the `LICENSES/` directory in the GitHub repository.
