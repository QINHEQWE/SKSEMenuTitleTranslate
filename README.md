# SKSEMenuTitleTranslate

用外部 JSON 词典翻译 **SKSE Menu Framework (SMF)** 3.x 主列表分区标题，并内置菜单内实时编辑器。通过 SMF 官方导出 `RenameSection` 在运行时改名，**不修改任何原 mod 的 DLL**。使用 CommonLibSSE-NG `v16.4.0` 构建，单 DLL 兼容 Skyrim SE 与 AE。

> A lightweight SKSE plugin that translates SKSE Menu Framework section titles from an external JSON dictionary (or an in-menu live editor) via SMF's official `RenameSection` export. No original mod files are modified. Built with CommonLibSSE-NG v16.4.0; see [English summary](#english-summary).

## 功能

- **外置 JSON 词典**：`Data/SKSE/Plugins/SKSEMenuTitleTranslate.json`（即 mod 内的 `SKSE/Plugins/SKSEMenuTitleTranslate.json`）维护 `"原英文标题": "译文"`。首次进入游戏（SMF 已加载）时若文件不存在会自动创建 `{}`；已存在的词典（包括 `OutputDir` 指定目录下的词典）**绝不会被空 `{}` 覆盖**。
- **菜单内实时编辑器**：按 F7 打开 SMF 菜单 → 展开 **「菜单标题翻译」**（分组与子页名固定为中文）→ 点击子项 **「实时编辑」**。支持回车/失焦提交、行内应用/清除、应用全部、全部恢复英文、从文件重载词典、按原文或输入框文字搜索过滤、手动「扫描新标题」。打字过程不改名、不写盘。
- **外部编辑后实时重载**：直接编辑 JSON 后点「从文件重载词典」，新增/修改的译文立即应用；被清空（`""`）或删除的键若在当前会话已被改名，会立即恢复英文原名（若目标英文路径被其它分区占用则跳过并记日志）。
- **自动收集未翻译标题**：首次打开菜单时后台扫描磁盘 `Data\SKSE\Plugins\*.dll` 数据段字符串，用 SMF `GetSectionFlags` 验证是否为已注册分区（验证失败的字符串做 negative-cache 去重，不重复查询 SMF）。支持变体扩展（`@前缀`、前导杂字符剥离（如 `?Attack Trails`→`Attack Trails`）、`.esp` 等后缀、名称+版本号截断）和最长 1024 字符路径串的分段切分（切出每段再按 3–80 字符校验），以 `"标题": ""` 追加进词典（不覆盖已有译文或已有空值键）。
- **多语言界面（16 种语言 + auto）**：`sLanguage=auto` 跟随 Windows 显示语言；也可在编辑器顶部下拉框实时切换并写回 ini（保留注释与 `OutputDir`）。ini 支持 UTF-8（含/不含 BOM）及 UTF-16LE/BE（带 BOM）读取，写回统一为 UTF-8 无 BOM。
- **真实目录落盘**：日志与词典默认写到本插件所在的真实磁盘目录（通过文件句柄解析，MO2 下即 mod 的真实文件夹），避开 Overwrite；也可用 ini `[Output] OutputDir=` 指定其它目录。

## 更新记录

- **v2.3.3**：
  - 修复自动收集漏采"字符串常量紧贴前面数值常量"的分区名：例如 `Attack Trails` 在 `AttackTrails.dll` 中紧跟在 float `1.0f` 之后（末字节 `0x3F` 即可打印的 `?`），整段被切成 `?Attack Trails` 导致验证失败、永远收不进词典。`MakeNameVariants` 新增前导杂字符剥离（去掉开头 1~3 个非字母字符或数字再验证，如 `?Attack Trails`→`Attack Trails`、`1Attack Trails`→`Attack Trails`），所有变体仍必须通过 `GetSectionFlags` 验证。
  - 新增 **Apocrypha Menu Framework（AMF，Nexus 190114）支持**：框架识别顺序与 AMF 兼容 mod 的官方头文件一致（`!ApocryphaMenuFramework` → `ApocryphaMenuFramework` → `SKSEMenuFramework`）。两个框架并存时**同时接入**——AMF 感知的 mod（如 Auto Draw 1.0.9+）注册进 AMF，只认 `SKSEMenuFramework.dll` 的 mod（如 Attack Trails）注册进 SMF，两个注册表各自收集、各自改名、各自注册实时编辑页（编辑页绘制使用当前菜单所属框架的 ig* 导出与 ImGui 上下文）；核心导出缺失的框架自动跳过并记日志。
- **v2.3.2**：
  - 修复 `[Output] OutputDir=` 指向独立目录时，已有词典在下次启动被 `{}` 清空的数据丢失问题；`OutputDir` 目录与插件目录现在都会查找新名和旧名词典；首次创建使用 `CREATE_NEW` 防竞态覆盖。
  - 修复外部把译文清空/删除后「重载词典」无法恢复英文、UI 误报未翻译的问题；行内清除也可回退到本进程上次生效路径。
  - ini 读取统一支持 UTF-8 BOM 与 UTF-16LE/BE，修复带 BOM ini 读不到 `sLanguage`、保存后重复 `[General]` 段及 UTF-16 ini 被窄字节写坏的问题；`OutputDir` 只在 `[Output]` 段内生效。
  - 自动收集：验证失败的候选字符串纳入 negative cache 去重，消除同一字符串每次出现都查询 SMF 的调用风暴；路径串先按分隔符切段再按段做长度限制，修复超长 PDB 路径永不切段的问题。
  - 界面语言移除 `ar`（SMF 字形加载器无阿拉伯字范围且无 RTL 整形支持），现为 **16 种语言 + auto**；文案中的 `—`/`…`/`’` 等替换为 ASCII `-`/`...`/`'`，匈牙利语改写避开 SMF 字范围外的 `ő`/`ű`，其余语言在对应 SMF 字形开关下字覆盖完整。
  - 每次开菜单仅在磁盘词典时间戳/大小变化时重读重建列表；同步旧行改为哈希索引查找（不再 O(N²) 线性查找）；非脏行状态提示按当前词典重新计算；写盘失败时保留未改动条目的内存词典。
  - 日志加互斥锁、单次写入并带毫秒时间戳；原子写替换失败时不再退回非原子覆盖；`SKSEPlugin_Version` / `SKSEPlugin_Query` 版本号改为由 CMake `project(VERSION)` 单点注入（2.3.2.0）。
- **v2.3.1**：实时编辑器的行内状态提示与顶部横幅改为「消息 ID + 参数」在渲染时按当前界面语言现拼，切换界面语言后立即跟随新语言。

## 运行要求与多版本兼容

- 必需：**SKSE64** 和 **SKSE Menu Framework 3.x**（Nexus 120352；内部版本 3.8，对应 Nexus 包 3.24）**或 Apocrypha Menu Framework**（Nexus 190114，SMF 的独立替代实现，公开 API 兼容；两个框架并存时本插件会同时接入）。
- 静态链接 CommonLibSSE-NG 与 CRT（`/MT`），运行时**不需要** Address Library 或额外 MSVC 运行库。由于本插件不做任何内存 patch/trampoline，构建 NG 时已关闭 `SKSE_SUPPORT_PATCH_SAFETY`（不需要 hde64/minhook）。
- 非拉丁文字需要在 **SMF 设置**（`SKSEMenuFramework.ini` 的 `[Fonts]`）开启对应字形开关并选用含对应字形的字体：

  | 界面语言代码 | 需要开启的 SMF `[Fonts]` 开关 |
  |---|---|
  | `zhs` / `zht`（简/繁中） | `EnableChinese = true` |
  | `ja`（日） | `EnableJapanese = true` |
  | `ko`（韩） | `EnableKorean = true` |
  | `ru` / `uk`（俄 / 乌克兰） | `EnableCyrillic = true` |
  | `pl`（波兰） | `EnablePolish = true` |
  | `tr`（土耳其） | `EnableTurkish = true` |
  | `en` `de` `fr` `it` `es` `ptbr` `pt` `hu` | 无需额外开关（默认 Latin 范围即可完整显示） |

  `sLanguage` 若填了已不支持的代码（如旧版的 `ar`），会自动回退到系统语言对应的受支持语言。

### 版本验证说明

- 本仓库官方 v2.3.1 发布版曾在 SE 1.5.97 (SKSE 2.0.20)、AE 1.6.1170 (SKSE 2.2.8)、AE 1.7.104 (SKSE 2.3.1) 实机通过主菜单加载测试（6/6）。
- v2.3.2 同样在这三个运行时（带 SMF 3.80）及 AE 1.6.1170 无 SMF 场景实机验证通过：DLL 版本 `02030020` 加载成功、到达 `kDataLoaded` (message 8)、接入 SMF 3.80、UTF-8 BOM ini 正确识别、词典正常载入、无新增 crash log；并在 MO2 完整加载环境（385 个插件文件）实测 67 条词典全部生效、语言切换与扫描正常、无警告或错误日志。

## 安装（MO2 / Vortex）

1. 安装 zip（包含 `SKSE/Plugins/SKSEMenuTitleTranslate.dll` 与根目录 `README.md`、`LICENSES/` 目录，不包含个人词典 JSON/ini）。**不要同时启用两个都含 `SKSEMenuTitleTranslate.dll` 的 mod 文件夹**。
2. 进游戏到达 `kDataLoaded`（数据加载完成）时会自动接入 SMF、载入词典（若文件不存在则自动创建空 `{}`）；打开一次 SMF 菜单（默认 F7）即应用/补改标题并触发一次后台新标题收集。

卸载：MO2 取消勾选本 mod 即可，不修改任何其他 mod 的文件。卸载后 SMF 自己的 `SKSEMenuFrameworkMenuConfig.json` 中可能保留以译名记录的分类/排序键，这是 SMF 侧配置的正常现象。

## 词典格式与规则

文件：`Data/SKSE/Plugins/SKSEMenuTitleTranslate.json`（UTF-8，支持 BOM，扁平对象）。

```json
{
  "Original Title A": "译文甲",
  "Original Title B": "译文乙"
}
```

- **键**：菜单里显示的英文原文路径（区分大小写，首尾空白自动 trim）。嵌套路径可用 `/` 分隔父分组，如 `"Group/Original Title"`。
- **保留英文**：删除该键，或值留空 `""`。在实时编辑器里点「重载词典」或重启游戏后，会撤销当前会话已应用的中文名恢复英文。
- **译文限制**：非空译文不能含 `/`、`\` 或控制字符，UTF-8 长度不能超过 1023 字节，不能与当前已有分区撞路径（冲突时跳过并记日志，不改名）。
- 外部直接改 JSON 后点「重载词典」立即生效（写盘时若 JSON 正处于语法损坏状态，插件拒绝覆盖原文件）。

### 可选 ini（`SKSEMenuTitleTranslate.ini`）

见仓库 `SKSEMenuTitleTranslate.ini.example`（放在 `SKSE/Plugins/` 下）：
- `[Output] OutputDir=<真实绝对路径>`：覆盖日志/词典读写目录（仅 `[Output]` 段内生效）。留空、省略或目录无效则自动探测插件真实目录。`OutputDir` 目录下已有的词典会被直接读取使用，不会被清空。
- `[General] sLanguage=auto`：界面语言，`auto` 或 `en/zhs/zht/ja/ko/de/fr/it/es/pl/ru/ptbr/pt/hu/tr/uk`。

## 日志说明

词典同目录 `SKSEMenuTitleTranslate.log`（每次启动重写），每行带时间戳：
- `[ok] A -> B`：已成功请求改名（SMF 队列投影已确认路径）；`(重新/再次应用)` 表示对上次生效路径或重复应用补改
- `[miss]`：原文当前不在菜单中（后续开菜单会重试，同条只记一次避免刷屏）
- `[warn]` / `[error]`：重名、非法字符/超长译文、文件写盘失败或解析失败告警

## 编译（CommonLibSSE-NG v16.4.0）

要求：VS 2022（MSVC x64，C++23，含 VS 自带 CMake/Ninja 组件）、vcpkg（`x64-windows-static` 静态库三元组，已安装 `spdlog`、`fmt`、`directxtk`、`rapidcsv`）、CommonLibSSE-NG **`v16.4.0`** 源码（含其 `extern/openvr` 子模块）。

1. 把 NG 放到仓库默认路径 `extern/CommonLibSSE-NG`（推荐连子模块一起克隆，纯 ASCII 路径）：

   ```bat
   git clone --depth 1 --branch v16.4.0 --recurse-submodules https://github.com/alandtse/CommonLibSSE-NG.git extern\CommonLibSSE-NG
   ```

   若 NG 放在别处，设环境变量 `COMMONLIBSSE_NG_DIR` 或在 CMake 中传 `-DCOMMONLIBSSE_NG_DIR=<路径>`。**仓库本身不含 vendored NG 源码**，需自行拉取官方 v16.4.0。

2. 双击或命令行运行本仓库 `build.bat`（自动用 `vswhere` 定位 VS 工具链与 SDK，也可在末尾透传 `--parallel 8` 等 CMake 构建参数）：

   ```bat
   set VCPKG_ROOT=C:\dev\vcpkg
   set COMMONLIBSSE_NG_DIR=D:\path\to\CommonLibSSE-NG
   build.bat
   ```

   或直接 CMake（`SKSE_SUPPORT_PATCH_SAFETY` 已在项目 `CMakeLists.txt` 中关闭，不会联网拉取 minhook）：

   ```bat
   cmake -B build -S . -G Ninja ^
     -DCMAKE_BUILD_TYPE=Release ^
     -DCMAKE_TOOLCHAIN_FILE=C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake ^
     -DVCPKG_MANIFEST_MODE=OFF -DVCPKG_TARGET_TRIPLET=x64-windows-static ^
     -DENABLE_SKYRIM_SE=ON -DENABLE_SKYRIM_AE=ON -DENABLE_SKYRIM_VR=OFF -DBUILD_TESTS=OFF ^
     -DCOMMONLIBSSE_NG_DIR=C:/path/to/CommonLibSSE-NG
   cmake --build build
   ```

产物：`build/SKSEMenuTitleTranslate.dll`。修改界面文案请先编辑 `build_lang_tables.py` 再运行 `python build_lang_tables.py`（脚本固定写到自身同目录的 `lang_tables.h`，并校验字段数与 `{}` 占位符数）。

## 许可证（License）

- **Copyright (C) 2027 QINHEQWE**。本项目整体采用 **GPL-3.0（GNU General Public License version 3）** 许可证，按原样提供、不作任何明示或默示担保（as-is, without warranty）。未修改的 GPL-3.0 许可证全文：仓库根目录为 `LICENSE`，发布 zip 内位于 `LICENSES/CommonLibSSE-NG-GPL-3.0.txt`（正文与 `LICENSE` 完全相同），完整对应源码位于 GitHub 仓库。代码编写有 AI 辅助。
- 静态链接的 **CommonLibSSE-NG**（alandtse/CommonLibSSE-NG，GPL-3.0-or-later 附带 Modding Exception / Linking Exception）与 GPL-3.0 兼容；静态链接的第三方组件版权与许可证文本（spdlog/fmt MIT、CommonLibSSE-NG 及例外条款）随仓库与发布 zip 中的 `LICENSES/` 目录一并提供。

致谢：
- [SKSE Menu Framework](https://github.com/QTR-Modding/SKSE-Menu-Framework-3)（Thiago / QTR-Modding）提供 `RenameSection` 等导出接口
- [CommonLibSSE-NG](https://github.com/alandtse/CommonLibSSE-NG) 提供 SKSE 接口与多版本声明封装
- [SKSE](https://skse.silverlock.org/) 团队

---

## English summary

**What it does**: Renames section titles in **SKSE Menu Framework (SMF) 3.x** (internal SMF version 3.8, Nexus package 3.24) from `SKSE/Plugins/SKSEMenuTitleTranslate.json` (`"Original Title": "Translation"`) via SMF's official `RenameSection` export, or live from the built-in editor page (`菜单标题翻译` → `实时编辑`). Original mod files are never modified.

**Requirements**: SKSE64 and SMF 3.x. Static CommonLibSSE-NG + static CRT (`/MT`); no Address Library needed.

**Dictionary behavior**:
- Missing dictionary creates `{}` on first load and is never overwritten. An existing dictionary in `[Output] OutputDir=` is loaded directly (new name and legacy `SMFTitleTranslate.json` checked in both `OutputDir` and the plugin directory).
- After external JSON edits, **Reload from file** applies new/changed translations and immediately restores English for entries that were cleared (`""`) or removed from the JSON (skips and logs if the original path is occupied by another node).
- Value restrictions: no `/`, `\` or control characters; max 1023 UTF-8 bytes; must not collide with an existing section path.

**Editor UI language**: 16 languages plus `auto` (Windows UI locale), selectable in the dropdown or via `[General] sLanguage=` in `SKSEMenuTitleTranslate.ini`. Arabic was removed because SMF has no Arabic glyph range toggle or RTL shaping. Non-Latin scripts require enabling SMF's matching `[Fonts]` glyph toggle (`EnableChinese` for `zhs`/`zht`, `EnableJapanese` for `ja`, `EnableKorean` for `ko`, `EnableCyrillic` for `ru`/`uk`, `EnablePolish` for `pl`, `EnableTurkish` for `tr`). INI files in UTF-8 (with/without BOM) or UTF-16LE/BE BOM are supported and saved back as UTF-8 without BOM.

**Automatic title collection**: Background scan of `Data\SKSE\Plugins\*.dll` data-section strings verified via SMF `GetSectionFlags`. Failed candidates are cached to avoid repeated SMF queries, and path strings up to 1024 characters are split into segments (each 3–80 chars) before verification. New titles are appended as `"Title": ""` without overwriting existing keys.

**Building**: CMake (C++23) + CommonLibSSE-NG **v16.4.0** source (with its `openvr` submodule; NG itself is not vendored in this repo). `CMakeLists.txt` disables `SKSE_SUPPORT_PATCH_SAFETY` (the plugin uses no memory patches, so hde64/minhook is not fetched). vcpkg static triplet `x64-windows-static` needs `spdlog`, `fmt`, `directxtk`, `rapidcsv` (required by NG v16.4.0). Run `build.bat` (auto-detects VS via `vswhere`, `COMMONLIBSSE_NG_DIR` overridable) or pass `-DCOMMONLIBSSE_NG_DIR=...` to CMake. Single-source version is injected from `project(VERSION)` (2.3.3.0).

**License**: Copyright (C) 2027 QINHEQWE. GPL-3.0 (version 3), provided as-is without warranty. Unmodified GPL-3.0 text is included as root `LICENSE` in the repository and as `LICENSES/CommonLibSSE-NG-GPL-3.0.txt` inside the release zip (identical text); third-party license notices (CommonLibSSE-NG exceptions, spdlog/fmt MIT) are bundled in `LICENSES/` inside both the zip and the GitHub repository. Full corresponding source is public in this repository (see the `v2.3.3` tag for this release).
