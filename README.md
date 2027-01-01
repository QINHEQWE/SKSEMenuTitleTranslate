# SKSEMenuTitleTranslate

外部词典方式翻译 **SKSE Menu Framework (SMF)**（v1.7 起插件及文件名统一为 `SKSEMenuTitleTranslate`；兼容读取旧版 `SMFTitleTranslate.json` 词典） 主列表分区标题的 SKSE 插件。不修改任何原 mod 的 DLL，通过 SMF 3.x 官方导出 `RenameSection` 在运行时改菜单树显示名；零第三方前置依赖（不需要 Address Library / Engine Fixes / CommonLibSSE）。

> A lightweight SKSE plugin that translates **SKSE Menu Framework** section titles from an external JSON dictionary via SMF's official `RenameSection` export. No original mod files are modified and no Address Library is required. See [English summary](#english-summary) below.

## 功能

- **外置词典**：`SKSE/Plugins/SKSEMenuTitleTranslate.json`（即游戏内 `Data/SKSE/Plugins/`） 维护 `"原英文标题": "译文"`，支持任何目标语言（只要 SMF 字体含对应字形）。
- **幂等自动补改**：每次打开菜单（SMF `kOpenMenu`）核对分区真实状态——支持 mod 晚注册、已改标题又以英文名重新出现时自动补改、重名自动跳过并记录。
- **自动收集未译标题（含变体与路径段识别）**：还支持分区名只嵌在 PDB 调试路径里的 mod（按 `\` / `/` 切段候选）。
- **自动收集未译标题（含变体识别）**：分区名是运行时拼接的 mod（DLL 数据段只有 `@标题`、`标题.esp`、`标题 1.2.3: 日志` 等拼接形态）也会通过变体扩展 + SMF 真实验证被自动收录。
- （原）**自动收集未译标题**：首次打开菜单时后台线程从磁盘读取 `Data\SKSE\Plugins\*.dll` 数据段字符串，并用 SMF `GetSectionFlags` 验证是否为已注册分区，直接以 `"标题": ""` 形式追加进主词典 `SKSEMenuTitleTranslate.json`（不覆盖已填写的译文；若词典正被编辑导致解析失败，不覆盖原文件，改为输出兜底清单 `SKSEMenuTitleTranslate_missing.json`）。不读取进程内存。
- **直接写到 mod 真实目录**：日志和缺失模板默认直接写入本 mod 的真实文件夹，绕过 MO2 Overwrite 重定向。
- **异常与版本兼容**：全入口 `try/catch(...)` 兜底（异常只写日志不外抛）；声明为签名级版本无关 + `NoStructUse`（SE / AE 通用，不绑定具体游戏版本）。每次启动日志重写，问题各只记一次不刷屏。

## 运行要求

- SKSE64（Skyrim SE / AE）
- [SKSE Menu Framework](https://www.nexusmods.com/skyrimspecialedition/mods/120352) **3.x**（需导出 `RenameSection`、`GetSectionFlags`、`RegisterEventPriority`；已在 3.x API 3.80 上实测）
- 中文字形：若在 SMF 中显示中文，需确保 SMF 字体已启用中文支持（`SKSEMenuFramework.ini` 的 `[Fonts] EnableChinese = true` + 支持中文的 `PrimaryFont`，或在 SMF 游戏内设置里选择支持中文字体）。其它语言对应开启相应 `Enable...` 字形选项。

## 安装（MO2 / Vortex）

1. 到 [Releases](https://github.com/QINHEQWE/SKSEMenuTitleTranslate/releases) 下载 `SKSEMenuTitleTranslate_v1.6.zip`，用 MO2 直接安装并启用（放在 SMF 之上/之下均可，本插件不覆盖其文件）。
2. 进游戏按 F7（或你配置的按键）打开菜单，即会应用词典。

卸载：MO2 里取消勾选本 mod 即可，不残留任何原 mod 文件改动。

## 词典与补译流程

词典位置：`SKSE/Plugins/SKSEMenuTitleTranslate.json`（即游戏内 `Data/SKSE/Plugins/`）（UTF-8，支持 BOM；扁平 JSON 对象）。

```json
{
  "Attack Trails": "攻击拖尾",
  "AlwaysActive": "后台常驻"
}
```

规则：
- **键**：菜单列表里显示的英文原文，逐字符匹配（区分大小写；首尾空白会 trim；同一键重复以后者为准）。
- **保留英文**：删除该条或把值留空 `""`（空值会被忽略）。
- **译文不能含 `/`**（SMF 路径分隔符），否则该条跳过并写 warn。
- **改词典后重启游戏生效**。

补译新 mod 的标题：
1. 首次打开菜单后等 1–2 秒，后台扫描完成。
2. 打开词典 `SKSE/Plugins/SKSEMenuTitleTranslate.json`，里面已经自动列好了未翻译标题（值为 `""`）。
3. 把想翻译的值填成目标语言（或交给 AI 批量填），重启游戏生效；值为空或删掉条目保持英文。

### 输出文件位置与可选 ini 覆盖

默认输出目录解析顺序：
1. 同目录 `SKSEMenuTitleTranslate.ini`（参考仓库内 `SKSEMenuTitleTranslate.ini.example`）中 `[Output]` 下的 `OutputDir=<真实绝对路径>`（非空且目录存在才生效）。
2. 自动探测：对经 VFS 打开的本插件文件用 `GetFinalPathNameByHandleW` 取磁盘真实目录（MO2 下即本 mod 真实目录）。
3. 两者都失败时回退到插件虚拟目录（MO2 下会落到 Overwrite，并在日志第二行标明）。

若往目标目录写文件失败，会再临时尝试写插件虚拟目录作为兜底。日志第二行会写明实际生效模式。

## 日志说明

日志为同目录 `SKSEMenuTitleTranslate.log`：
- `[ok] A -> B`：已提交改名；带 `(重新应用)` 表示补改重复出现的原名
- `[miss] 未找到分区…`：原文当前不在菜单中（每次开菜单会重试，同一条只记一次日志）
- `[miss] 未找到原文，且目标译名已存在…`：原文不存在但目标中文名已被占用（可能是键名写错或撞译名）
- `[warn] 译名与已有分区重名…` / `[warn] 译文含 '/'…` / `[warn] 改名请求被 SMF 拒绝…`

## 已知限制与注意事项

- **只翻译主列表分区标题**，不翻译各 mod 窗口内部的按钮、滑块、文本（那些需要按 mod 的 `ig*` 文本 hook 方案，如 SMMFTranslator）。要完整菜单中文化请考虑 SMMFTranslator 等工具。
- **卸载后菜单自定义分类/排序可能需重排**：`RenameSection` 在根节点上会把 SMF 配置（`SKSEMenuFrameworkMenuConfig.json`）里的分类、排序、归档键迁移为新名字。以后停用本插件，菜单回到英文名，但配置里记的是中文键，自定义顺序可能对不上（SMF 机制本身的行为）。如果你没有给菜单做分类/排序，则完全无感。
- **撞名**：两条原文不能译成同一个中文（第二条被拒并写 warn）；加后缀区分即可。
- **与其它改标题插件的关系**：不要和会改同一标题的 `RenameSection` 类汉化同时对同一条目改名，先改者生效。
- **缺失自动收集的范围限制**：只扫 `Data\SKSE\Plugins\` 顶层 `*.dll`（不递归子目录），候选限长 3–80 可打印 ASCII 且不含 `/`。因此非英文标题、超长标题或位于子目录的插件标题需要手动加键。

## 编译

无需 vcpkg、CommonLibSSE、Address Library；`plugin.cpp`（及内嵌界面多语言头文件 `lang_tables.h`） 自包含（只含 Win32 和最小 SKSE/SMF ABI 声明）。

```bat
build.bat
```

或直接执行（VS 2022 开发者命令提示符）：

```
cl /nologo /O2 /std:c++20 /EHsc /MT /utf-8 /W3 /Fo"build\\" /Fe"SKSEMenuTitleTranslate.dll" /LD plugin.cpp /link /DLL /NOLOGO
```

编译产物放到 `<MO2 mod>\SKSE\Plugins\SKSEMenuTitleTranslate.dll`，旁边会自动生成 `SKSEMenuTitleTranslate.json`。

## 验证状态

- 实机验证环境：Skyrim AE 1.6.1170、SKSE 2.2.8、SKSE Menu Framework（API 版本读数为 3.80，2026-12-07 版 DLL）。实机确认：正常加载、25/25 初始词条改名成功、磁盘收集扫描 384 个插件 DLL 提取出 37 个未译菜单名。
- 当前发布版本 v2.2.0 在沙盒与单元测试中通过（模拟 SMF 桩 多项用例（含自动建词典、自动回填、v2.0 真 DLL 导出全链路仿真与并发写盘压测等 36 项端到端断言）：幂等、晚注册、重名、键名错误不误判完成、注册监听失败处理、GBK/UTF-8 ini 解析等）。

## License

MIT（见 `LICENSE`）。代码编写有 AI 辅助。

致谢：[SKSE Menu Framework](https://github.com/QTR-Modding/SKSE-Menu-Framework-3)（Thiago / QTR-Modding）提供的 `RenameSection` / `GetSectionFlags` / 事件导出；SKSE 团队。

---

## English summary

**What it does**: Renames sections in the SKSE Menu Framework control panel from an external JSON dictionary (`SKSE/Plugins/SKSEMenuTitleTranslate.json`, `"Original Title": "Translated Title"`), using SMF's official `RenameSection` export. It never modifies any original mod DLL.

**Install**: Download `SKSEMenuTitleTranslate_v1.6.zip` from Releases and install with MO2. Requires SKSE64 and SKSE Menu Framework 3.x. For non-Latin target languages enable the matching font glyph range in SMF settings.

**In-game editor (v2.0+)**: A group `菜单标题翻译` (Menu Title Translation) with a sub-item `实时编辑` is automatically added to the SMF menu (expand the group and click `实时编辑` to open the editor). Edit titles and press Enter (or click outside the input box), or click Apply — titles rename immediately and save to the JSON dictionary without restarting the game. Also includes Scan for new titles, Reset all to English, Reload dictionary from file, and Filter search. Editing the JSON file directly still works (restart to apply).

**Usage**: No manual setup needed. On first launch the plugin creates `SKSEMenuTitleTranslate.json` (`{}`) in the mod's `SKSE/Plugins/` folder automatically; after opening the menu once, untranslated section titles are appended into that same file as `"Title": ""` entries. Fill in the values (or ask an AI to translate the file) and restart the game. Empty values or deleted entries keep English. Logs (`SKSEMenuTitleTranslate.log`) are written to the mod's real folder under MO2 (override with `OutputDir=` in `SKSEMenuTitleTranslate.ini`).

**Limitations**: Translates top-level section titles only (not widget labels inside mod pages). Uninstalling may leave custom category/order entries in SMF's menu config keyed by the translated names.
