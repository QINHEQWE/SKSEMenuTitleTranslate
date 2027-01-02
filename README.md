# SKSEMenuTitleTranslate

A lightweight SKSE plugin that translates **SKSE Menu Framework (SMF)** 3.x top-level section titles from an external JSON dictionary, with a built-in in-menu live editor. It renames sections at runtime through SMF's official `RenameSection` export and **never modifies any original mod DLL**. Since v2.3.0 it is built with **CommonLibSSE-NG**.

## Features

- **External JSON dictionary**: `Data/SKSE/Plugins/SKSEMenuTitleTranslate.json` (i.e. `SKSE/Plugins/SKSEMenuTitleTranslate.json` inside the mod) stores `"Original Title": "Translation"` pairs. If the file is missing on first launch (with SMF loaded) an empty `{}` is created automatically.
- **In-menu live editor**: Open the SMF menu (default F7), expand the plugin's group, and click its sub-page (the group/sub-page labels are currently fixed Chinese: `菜单标题翻译` → `实时编辑`). Supports commit with Enter or on focus loss, per-row Apply / Clear, Apply All, reset everything to English, reload from file, search by original or translated text, and a manual "Scan for new titles". Typing does not rename or write to disk.
- **Automatic collection of untranslated titles**: On first open, a background scan reads strings from the data sections of `Data\SKSE\Plugins\*.dll` and verifies each candidate against SMF `GetSectionFlags` to confirm that it is actually a registered section. Variant expansion (`@` prefixes, `.esp` suffixes, `name + version` log strings) and path-segment splitting (for titles embedded in PDB debug paths) are supported; new entries are appended to the same dictionary as `"Title": ""` without overwriting existing translations.
- **Multilingual UI (17 languages + auto)**: `sLanguage=auto` in `SKSEMenuTitleTranslate.ini` follows the Windows display language by default; the language can also be switched live from the dropdown at the top of the editor, which writes the choice back to the ini (comments and `OutputDir` preserved).
- **Clear status display**: overview progress bar, three-color badges and counters for translated / untranslated / unapplied edits, three tabs (Untranslated / Translated / All), and red/green result banners.
- **Writes to the real mod directory**: the log and dictionary are written through real-handle paths back to the mod's own folder on disk, bypassing MO2 Overwrite redirection; the target can be overridden with `[Output] OutputDir=` in the ini.

## Changelog

- **v2.3.1**: Row status notes and the top banner in the live editor are now stored as a message ID plus parameters and rendered on the fly in the current UI language, so messages such as "Active: ..." follow a language switch immediately instead of staying in the previous language.
- **v2.3.0**: Rebuilt with CommonLibSSE-NG v16.4.0 so a single DLL works on multiple game versions; license changed to GPL-3.0.

## Requirements and multi-version support

- Required: **SKSE64** and **SKSE Menu Framework 3.x** (Nexus 120352).
- CommonLibSSE-NG and the CRT are statically linked (`/MT`), so **no** Address Library or extra DLL is needed at runtime (SMF's own requirements are listed on its page). To display non-Latin text, enable the corresponding font glyphs in the SMF settings (for Chinese: `EnableChinese = true` with a font that supports Chinese).

Single-DLL real-runtime compatibility test on v2.3.0 (main menu load, reached `kDataLoaded` message 8, SMF 3.80 attached, clean exit, no new crash log — 6/6 scenarios passed):

| Runtime | SKSE version | Result |
|---|---|---|
| Skyrim SE 1.5.97 | 2.0.20 | Passed (both without SMF and with SMF) |
| Skyrim AE 1.6.1170 | 2.2.8 | Passed (both without SMF and with SMF) |
| Skyrim AE 1.7.104 | 2.3.1 | Passed (both without SMF and with SMF) |

## Installation (MO2 / Vortex)

1. Download the latest `SKSEMenuTitleTranslate_vX.Y.Z.zip` from [Releases](https://github.com/QINHEQWE/SKSEMenuTitleTranslate/releases) (contains `SKSE/Plugins/SKSEMenuTitleTranslate.dll` plus `LICENSE` and `README.md` at the root; personal dictionary JSON / ini are not included) and install it through MO2.
2. Launch the game and open the SMF menu once (default F7) to apply the dictionary and auto-create the dictionary JSON if missing.

Uninstall: simply disable the mod in MO2; no other mod's files are modified.

## Dictionary format and rules

File: `Data/SKSE/Plugins/SKSEMenuTitleTranslate.json` (UTF-8, BOM tolerated, flat JSON object).

```json
{
  "Original Title A": "Translated A",
  "Original Title B": "Translated B"
}
```

- **Key**: the English title as shown in the menu (case-sensitive, leading/trailing whitespace trimmed automatically).
- **Keep English**: delete the entry, or leave the value empty (`""`, treated as pending / no rename).
- **Translation restrictions**: must not contain `/` (SMF path separator) or control characters, and must not collide with another title (otherwise the row is skipped and logged).
- After editing the JSON externally, click "Reload from file" in the live editor or restart the game; changes made in the in-menu editor take effect immediately and are written back to disk.

### Optional ini (`SKSEMenuTitleTranslate.ini`)

See `SKSEMenuTitleTranslate.ini.example` in the repository:
- `[Output] OutputDir=<absolute real path>`: overrides the log/dictionary output directory (empty or omitted = auto-detect the real plugin directory).
- `[General] sLanguage=auto`: UI language, `auto` or `en/zhs/zht/ja/ko/de/fr/it/es/pl/ru/ptbr/pt/hu/tr/uk/ar`.

## Log

Same directory, `SKSEMenuTitleTranslate.log` (rewritten on every launch):
- `[ok] A -> B`: rename succeeded; `(re-applied)` marks a re-application for late-registered or repeated original names
- `[miss]`: the original title is not currently in the menu (retried on the next menu open; logged once per entry to avoid spam)
- `[warn]`: duplicate names, illegal characters, or SMF rejecting a rename

## Building (CommonLibSSE-NG)

Requirements: VS 2022 (MSVC x64, C++23), CMake ≥ 3.21, Ninja, vcpkg (`x64-windows-static` with `spdlog`, `fmt`, `directxtk`, `rapidcsv` installed), and CommonLibSSE-NG sources (developed against tag `v16.4.0`).

- Put the source tree under a **pure ASCII path** to avoid MSBuild encoding issues.
- Use the bundled `build.bat` (override the default paths via the environment variables `VCPKG_ROOT`, `COMMONLIBSSE_NG_DIR`, `HDE64_SRC_DIR`), or invoke CMake directly:

```bat
cmake -B build -S . -G Ninja ^
  -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_TOOLCHAIN_FILE=C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake ^
  -DVCPKG_MANIFEST_MODE=OFF -DVCPKG_TARGET_TRIPLET=x64-windows-static ^
  -DENABLE_SKYRIM_SE=ON -DENABLE_SKYRIM_AE=ON -DENABLE_SKYRIM_VR=OFF -DBUILD_TESTS=OFF ^
  -DCOMMONLIBSSE_NG_DIR=C:/path/to/CommonLibSSE-NG
cmake --build build
```

Output: `build/SKSEMenuTitleTranslate.dll` (a single DLL covers SE 1.5.97 and all AE versions). To change UI strings, edit and run `python build_lang_tables.py` to regenerate `lang_tables.h` (built-in field-count validation).

## License

- This project as a whole is licensed under **GPL-3.0 (GNU General Public License version 3)**; the full text is in `LICENSE` at the repository root and is also included at the root of the release zip. Code was written with AI assistance.
- Statically linked **CommonLibSSE-NG** (GPL-3.0-or-later with Modding Exception / Linking Exception) is compatible with GPL-3.0; copyright and license notices for statically linked third-party components are in the `LICENSES/` directory of the GitHub repository.

Credits:
- [SKSE Menu Framework](https://github.com/QTR-Modding/SKSE-Menu-Framework-3) (Thiago / QTR-Modding) for the `RenameSection` and related exports
- [CommonLibSSE-NG](https://github.com/alandtse/CommonLibSSE-NG) for the SKSE interfaces and multi-version declarations
- The [SKSE](https://skse.silverlock.org/) team

## Limitations

Translates section titles only, not widget labels inside mod pages. Uninstalling may leave custom category/order keys in SMF's menu config keyed by translated names.
