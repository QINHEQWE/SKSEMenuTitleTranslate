// SKSEMenuTitleTranslate - SKSE Menu Framework section title translator.
// Copyright (C) 2027 QINHEQWE
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License version 3 as
// published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.
//
// SKSEMenuTitleTranslate - 在外部把 SKSE Menu Framework 的分区标题翻译成其他语言。
// 原理：读取 JSON 词典，通过 SMF 3.x 官方导出 RenameSection 改名，不改任何原 DLL。
// 构建：见同目录 CMakeLists.txt / build.bat（CommonLibSSE-NG，MSVC x64，SE+AE 单 DLL 多版本）。

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
// NG 头文件假定调用方先引入伞形头（含 <array>/<source_location>/<filesystem>/spdlog 等），
// 且 REX 层禁止在 CommonLib 之前包含 <windows.h>，因此 NG 头全部放在最前。
#include <SKSE/Impl/PCH.h>
#include <SKSE/Interfaces.h>
#include <SKSE/API.h>
#include <windows.h>
#ifdef MAX_PATH
#undef MAX_PATH  // 避免污染 REX::W32::MAX_PATH 常量
#endif

#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <map>
#include <mutex>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <utility>
#include <vector>

#include "lang_tables.h"

namespace {

#ifndef SKMT_VER_MAJOR
#define SKMT_VER_MAJOR 2
#endif
#ifndef SKMT_VER_MINOR
#define SKMT_VER_MINOR 3
#endif
#ifndef SKMT_VER_PATCH
#define SKMT_VER_PATCH 2
#endif
#ifndef SKMT_VER_BUILD
#define SKMT_VER_BUILD 0
#endif
#ifndef SKMT_VERSION_STRING
#define SKMT_VERSION_STRING "2.3.2"
#endif
constexpr const char* kPluginVersionText = SKMT_VERSION_STRING;
constexpr size_t kMaxTranslationBytes = 1023;
constexpr size_t kMaxPathCandidateBytes = 1024;
constexpr const wchar_t* kLogFileName = L"SKSEMenuTitleTranslate.log";
constexpr const wchar_t* kDictFileName = L"SKSEMenuTitleTranslate.json";
constexpr const wchar_t* kLegacyDictFileName = L"SMFTitleTranslate.json";  // 兼容 v1.6 及更早版本的词典名
constexpr const wchar_t* kMissingFileName = L"SKSEMenuTitleTranslate_missing.json";  // 仅当词典无法安全写回时的兜底清单
constexpr const wchar_t* kIniFileName = L"SKSEMenuTitleTranslate.ini";
constexpr const char* kPageSectionName = "菜单标题翻译/实时编辑";  // 根分组「菜单标题翻译」下的子页面「实时编辑」
// 注意：SMF 3.x 平铺列表把根节点画成纯折叠容器（点击只展开子项，不打开页面），
// 只有根节点下的子项（RenderNode 遍历的 Children）点击才会设置 display_node 打开页面。

// ---------------------------------------------------------------- SKSE 接口（CommonLibSSE-NG）
// SKSE 加载器入口、PluginVersionData 布局与 Messaging 回调签名均由 CommonLibSSE-NG 定义；
// SMF 本体仍通过下方 GetProcAddress 动态绑定，不引入任何游戏内存结构或硬编码地址依赖。

// ---------------------------------------------------------------- SMF ABI（3.x 导出）
// SMF 导出的 igButton 第二个参数 ImVec2 是按值传递的 8 字节结构（已核对 SKSEMenuFramework.h）
struct ImVec2 { float x, y; };
using RenderFunction = void(__stdcall*)();

struct SmfApi {
    HMODULE module = nullptr;
    bool (*RenameSection)(const char* path, const char* newName) = nullptr;
    bool (*GetSectionFlags)(const char* path, std::uint32_t* out) = nullptr;
    std::int64_t (*RegisterEventPriority)(void(__stdcall* cb)(int), float priority) = nullptr;
    float (*GetMenuFrameworkVersion)() = nullptr;

    // 以下用于在 SMF 内绘制实时编辑页；签名严格照 SKSEMenuFramework.h
    void (*AddSectionItem)(const char* path, RenderFunction renderer) = nullptr;
    void (*TextUnformatted)(const char* text, const char* textEnd) = nullptr;
    bool (*Button)(const char* label, ImVec2 size) = nullptr;
    bool (*InputTextWithHint)(const char* label, const char* hint, char* buf, size_t bufSize, int flags, void* callback, void* userData) = nullptr;
    void (*SameLine)(float offsetFromStartX, float spacing) = nullptr;
    void (*Separator)() = nullptr;
    void (*SetNextItemWidth)(float itemWidth) = nullptr;
    bool (*IsItemDeactivatedAfterEdit)() = nullptr;

    // v2.1 界面美化（颜色用 _U32 版本：参数为 4 字节整数，避开 16 字节 ImVec4 按值传参的 ABI 细节）
    void (*PushStyleColorU32)(int idx, std::uint32_t col) = nullptr;
    void (*PopStyleColor)(int count) = nullptr;
    void (*ProgressBar)(float fraction, ImVec2 size, const char* overlay) = nullptr;
    void (*SeparatorText)(const char* label) = nullptr;
    bool (*SmallButton)(const char* label) = nullptr;
    bool (*BeginTabBar)(const char* strId, int flags) = nullptr;
    bool (*BeginTabItem)(const char* label, bool* pOpen, int flags) = nullptr;
    void (*EndTabItem)() = nullptr;
    void (*EndTabBar)() = nullptr;
    bool (*ComboStrArr)(const char* label, int* cur, const char* const items[], int count, int popupMaxHeight) = nullptr;

    bool Ready() const { return module && RenameSection && GetSectionFlags && RegisterEventPriority; }
    bool UiReady() const {
        return module && RenameSection && GetSectionFlags && AddSectionItem && TextUnformatted && Button &&
               InputTextWithHint && SameLine && Separator && SetNextItemWidth && IsItemDeactivatedAfterEdit &&
               PushStyleColorU32 && PopStyleColor && ProgressBar && SeparatorText && SmallButton &&
               BeginTabBar && BeginTabItem && EndTabItem && EndTabBar && ComboStrArr;
    }
};

constexpr int kSmfEventOpenMenu = 1;

// ---------------------------------------------------------------- 状态
SmfApi g_smf;                 // 主框架（接入顺序：AMF 优先，其次 SMF 本体）
SmfApi g_smfAlt;              // 并存的第二个框架（SMF 与 AMF 同时安装时各自接入）
SmfApi* g_curFw = &g_smf;     // 当前正在触发本插件回调的框架（菜单内实时编辑页绘制用；两个框架各有独立 ImGui 上下文）
std::wstring g_dir;      // 插件虚拟目录（MO2 下写这里会落 Overwrite）
std::wstring g_outDir;   // 实际输出目录：默认解析为 mod 的真实目录；失败时退回 g_dir
std::wstring g_dictFilePath;  // 本次实际使用的词典文件完整路径（新建或已存在）
bool g_outputDirOverridden = false;  // ini 显式指定了有效 OutputDir（仅启动初始化时写一次）

std::mutex g_mu;
std::mutex g_fileMu;  // 串行化词典文件的「读-合并-写」临界区（锁顺序：先 g_fileMu 后 g_mu，不反向嵌套）
std::mutex g_logMu;   // 串行化多线程日志写盘
std::atomic<bool> g_dictLoaded{false};
std::vector<std::pair<std::string, std::string>> g_entries;  // 原文 -> 译文
std::set<std::string> g_applied;   // 已确认生效（或无需处理）的原文
std::map<std::string, std::string> g_lastAppliedTarget;  // origKey -> 本进程最近一次成功改名到的完整路径（支持 中文A->中文B 与词典热重载）
std::set<std::string> g_warned;    // 已记过日志的问题键（避免刷屏）
bool g_collecting = false;
bool g_autoCollectDone = false;
std::atomic<bool> g_uiNeedSync{false};

void Log(const char* fmt, ...) {
    if (g_dir.empty()) return;
    // 先 vsnprintf 到普通缓冲（避免 ccs=UTF-8 文本模式在静态 CRT 下触发栈检查快速失败），
    // 拼好时间戳与 CRLF 后单次二进制追加写，并用互斥锁防多线程日志交错。
    char buf[2048];
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    if (n <= 0) return;
    if (n > static_cast<int>(sizeof(buf)) - 1) n = static_cast<int>(sizeof(buf)) - 1;

    SYSTEMTIME st{};
    GetLocalTime(&st);
    char head[32];
    std::snprintf(head, sizeof(head), "[%04u-%02u-%02u %02u:%02u:%02u.%03u] ",
        static_cast<unsigned>(st.wYear), static_cast<unsigned>(st.wMonth), static_cast<unsigned>(st.wDay),
        static_cast<unsigned>(st.wHour), static_cast<unsigned>(st.wMinute), static_cast<unsigned>(st.wSecond),
        static_cast<unsigned>(st.wMilliseconds));
    std::string line = std::string(head) + std::string(buf, static_cast<size_t>(n)) + "\r\n";

    std::lock_guard<std::mutex> logLock(g_logMu);
    std::wstring path = g_outDir + L"\\" + kLogFileName;
    FILE* f = nullptr;
    if (_wfopen_s(&f, path.c_str(), L"ab") != 0 || !f) {
        if (g_outDir == g_dir) return;
        path = g_dir + L"\\" + kLogFileName;
        if (_wfopen_s(&f, path.c_str(), L"ab") != 0 || !f) return;
    }
    fwrite(line.data(), 1, line.size(), f);
    fclose(f);
}

std::wstring DirOfModule(HMODULE mod) {
    constexpr DWORD kPathCap = 32768;
    wchar_t buf[kPathCap] = {};
    DWORD n = GetModuleFileNameW(mod, buf, kPathCap);
    if (n > kPathCap) n = kPathCap;
    if (n == 0) return L".";
    std::wstring s(buf, n);
    auto pos = s.find_last_of(L"\\/");
    return pos == std::wstring::npos ? std::wstring(L".") : s.substr(0, pos);
}

std::wstring GetOwnDir() {
    HMODULE self = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&GetOwnDir), &self)) {
        return L".";
    }
    return DirOfModule(self);
}

// ---------------------------------------------------------------- 工具
std::string Trim(const std::string& s) {
    size_t a = 0;
    size_t b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
    return s.substr(a, b - a);
}

std::string EscapeJson(const std::string& s) {
    std::string o;
    o.reserve(s.size() + 8);
    for (unsigned char c : s) {
        switch (c) {
            case '"': o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\b': o += "\\b"; break;
            case '\f': o += "\\f"; break;
            case '\n': o += "\\n"; break;
            case '\r': o += "\\r"; break;
            case '\t': o += "\\t"; break;
            default:
                if (c < 0x20) {
                    char b[8];
                    std::snprintf(b, sizeof(b), "\\u%04x", static_cast<unsigned>(c));
                    o += b;
                } else {
                    o += static_cast<char>(c);
                }
        }
    }
    return o;
}

// ---------------------------------------------------------------- 迷你 JSON（仅扁平 string -> string 对象）
bool ParseJsonString(const std::string& s, size_t& i, std::string& out) {
    if (i >= s.size() || s[i] != '"') return false;
    ++i;
    out.clear();
    while (i < s.size()) {
        unsigned char c = static_cast<unsigned char>(s[i++]);
        if (c == '"') return true;
        if (c != '\\') { out.push_back(static_cast<char>(c)); continue; }
        if (i >= s.size()) return false;
        char e = s[i++];
        switch (e) {
            case '"': out.push_back('"'); break;
            case '\\': out.push_back('\\'); break;
            case '/': out.push_back('/'); break;
            case 'b': out.push_back('\b'); break;
            case 'f': out.push_back('\f'); break;
            case 'n': out.push_back('\n'); break;
            case 'r': out.push_back('\r'); break;
            case 't': out.push_back('\t'); break;
            case 'u': {
                if (i + 4 > s.size()) return false;
                unsigned cp = 0;
                for (int k = 0; k < 4; ++k) {
                    char h = s[i++];
                    cp <<= 4;
                    if (h >= '0' && h <= '9') cp |= static_cast<unsigned>(h - '0');
                    else if (h >= 'a' && h <= 'f') cp |= static_cast<unsigned>(h - 'a' + 10);
                    else if (h >= 'A' && h <= 'F') cp |= static_cast<unsigned>(h - 'A' + 10);
                    else return false;
                }
                if (cp >= 0xD800 && cp <= 0xDBFF && i + 6 <= s.size() && s[i] == '\\' && s[i + 1] == 'u') {
                    unsigned lo = 0;
                    size_t j = i + 2;
                    bool ok = true;
                    for (int k = 0; k < 4; ++k) {
                        char h = s[j++];
                        lo <<= 4;
                        if (h >= '0' && h <= '9') lo |= static_cast<unsigned>(h - '0');
                        else if (h >= 'a' && h <= 'f') lo |= static_cast<unsigned>(h - 'a' + 10);
                        else if (h >= 'A' && h <= 'F') lo |= static_cast<unsigned>(h - 'A' + 10);
                        else { ok = false; break; }
                    }
                    if (ok && lo >= 0xDC00 && lo <= 0xDFFF) {
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                        i = j;
                    }
                }
                if (cp < 0x80) {
                    out.push_back(static_cast<char>(cp));
                } else if (cp < 0x800) {
                    out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
                    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
                } else if (cp < 0x10000) {
                    out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
                    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
                } else {
                    out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
                    out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
                    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
                }
                break;
            }
            default: return false;
        }
    }
    return false;
}

void SkipWs(const std::string& s, size_t& i) {
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n')) ++i;
}

bool ParseDict(const std::string& src, std::vector<std::pair<std::string, std::string>>& out, std::string& err) {
    size_t i = 0;
    if (src.size() >= 3 && static_cast<unsigned char>(src[0]) == 0xEF &&
        static_cast<unsigned char>(src[1]) == 0xBB && static_cast<unsigned char>(src[2]) == 0xBF) {
        i = 3;
    }
    SkipWs(src, i);
    if (i >= src.size() || src[i] != '{') { err = "JSON 根节点必须是 { } 对象"; return false; }
    ++i;
    SkipWs(src, i);
    if (i < src.size() && src[i] == '}') return true;
    while (true) {
        SkipWs(src, i);
        std::string key, val;
        if (!ParseJsonString(src, i, key)) { err = "解析键名失败，位置 " + std::to_string(i); return false; }
        SkipWs(src, i);
        if (i >= src.size() || src[i] != ':') { err = "缺少冒号，位置 " + std::to_string(i); return false; }
        ++i;
        SkipWs(src, i);
        if (!ParseJsonString(src, i, val)) { err = "解析译文失败，键 " + key; return false; }
        out.emplace_back(std::move(key), std::move(val));
        SkipWs(src, i);
        if (i < src.size() && src[i] == ',') { ++i; continue; }
        if (i < src.size() && src[i] == '}') return true;
        err = "期望 ',' 或 '}'，位置 " + std::to_string(i);
        return false;
    }
}

bool FileExistsW(const std::wstring& path) {
    const DWORD a = GetFileAttributesW(path.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

// 在指定目录下找词典（新名优先，其次旧名）
bool FindDictInDir(const std::wstring& dir, std::wstring& out, bool& isLegacy) {
    if (dir.empty()) return false;
    const std::wstring pNew = dir + L"\\" + kDictFileName;
    if (FileExistsW(pNew)) { out = pNew; isLegacy = false; return true; }
    const std::wstring pOld = dir + L"\\" + kLegacyDictFileName;
    if (FileExistsW(pOld)) { out = pOld; isLegacy = true; return true; }
    return false;
}

std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return {};
    std::string out(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), out.data(), n, nullptr, nullptr);
    return out;
}

bool ReadFileString(const std::wstring& path, std::string& out) {
    out.clear();
    FILE* f = nullptr;
    if (_wfopen_s(&f, path.c_str(), L"rb") != 0 || !f) return false;
    char buf[8192];
    size_t n = 0;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) out.append(buf, n);
    const bool readOk = (ferror(f) == 0);
    fclose(f);
    return readOk;
}

// 统一文本解码：UTF-16LE/BE BOM 转 UTF-8，UTF-8 BOM 剥离，其余原样按字节返回（调用方自行按 UTF-8/ACP 解释）。
bool DecodeBytesToUtf8(const std::string& raw, std::string& out) {
    out.clear();
    if (raw.size() >= 2 &&
        ((static_cast<unsigned char>(raw[0]) == 0xFF && static_cast<unsigned char>(raw[1]) == 0xFE) ||
         (static_cast<unsigned char>(raw[0]) == 0xFE && static_cast<unsigned char>(raw[1]) == 0xFF))) {
        const bool be = (static_cast<unsigned char>(raw[0]) == 0xFE);
        const size_t bodyBytes = raw.size() - 2;
        if (bodyBytes % 2 != 0) return false;  // 奇数长度不是完整 UTF-16 码元，拒绝写回破坏原文件
        const auto* p = reinterpret_cast<const unsigned char*>(raw.data()) + 2;
        std::wstring w(bodyBytes / 2, L'\0');
        for (size_t i = 0; i < w.size(); ++i) {
            w[i] = static_cast<wchar_t>(be ? ((static_cast<unsigned>(p[2 * i]) << 8) | p[2 * i + 1])
                                           : (static_cast<unsigned>(p[2 * i]) | (static_cast<unsigned>(p[2 * i + 1]) << 8)));
        }
        if (!w.empty() && w.front() == L'\uFEFF') w.erase(0, 1);
        out = WideToUtf8(w);
        return true;
    }
    if (raw.size() >= 3 && static_cast<unsigned char>(raw[0]) == 0xEF &&
        static_cast<unsigned char>(raw[1]) == 0xBB && static_cast<unsigned char>(raw[2]) == 0xBF) {
        out.assign(raw.data() + 3, raw.size() - 3);
        return true;
    }
    out = raw;
    return true;
}

bool ReadTextFileUtf8(const std::wstring& path, std::string& out) {
    std::string raw;
    if (!ReadFileString(path, raw)) return false;
    return DecodeBytesToUtf8(raw, out);
}

// 原子写入：先写 .tmp 并刷新，再 MoveFileEx 替换；替换失败清理临时文件并返回 false，不退回非原子覆盖
bool WriteFileStringAtomic(const std::wstring& path, const std::string& data) {
    const std::wstring tmp = path + L".tmp";
    FILE* f = nullptr;
    if (_wfopen_s(&f, tmp.c_str(), L"wb") == 0 && f) {
        const size_t w = fwrite(data.data(), 1, data.size(), f);
        const bool flushed = (fflush(f) == 0);
        fclose(f);
        if (w == data.size() && flushed &&
            MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            return true;
        }
        DeleteFileW(tmp.c_str());
    }
    return false;
}

// 仅当目标文件不存在时原子创建空词典（CREATE_NEW 防 TOCTOU 覆盖用户文件）
bool CreateNewEmptyDictFile(const std::wstring& path) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                           CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    const char emptyJson[] = "{}\r\n";
    DWORD written = 0;
    const BOOL ok = WriteFile(h, emptyJson, static_cast<DWORD>(sizeof(emptyJson) - 1), &written, nullptr);
    CloseHandle(h);
    if (!ok || written != sizeof(emptyJson) - 1) {
        DeleteFileW(path.c_str());
        return false;
    }
    return true;
}

std::string SerializeDict(const std::vector<std::pair<std::string, std::string>>& pairs) {
    if (pairs.empty()) return "{}\r\n";
    std::string out = "{\r\n";
    for (size_t i = 0; i < pairs.size(); ++i) {
        out += "  \"";
        out += EscapeJson(pairs[i].first);
        out += "\": \"";
        out += EscapeJson(pairs[i].second);
        out += (i + 1 < pairs.size()) ? "\",\r\n" : "\"\r\n";
    }
    out += "}\r\n";
    return out;
}

// 词典文件路径：优先新名；不存在但有旧名则兼容旧名；都没有则准备新建到输出目录（mod 真实目录）
std::wstring PickExistingOrNewDictPath(bool& exists, bool& isLegacy) {
    exists = true;
    isLegacy = false;
    std::wstring found;
    if (g_outputDirOverridden) {
        if (FindDictInDir(g_outDir, found, isLegacy)) return found;
        if (FindDictInDir(g_dir, found, isLegacy)) return found;
    } else {
        if (FindDictInDir(g_dir, found, isLegacy)) return found;
        if (FindDictInDir(g_outDir, found, isLegacy)) return found;
    }
    exists = false;
    isLegacy = false;
    return g_outDir + L"\\" + kDictFileName;  // 写到 mod 真实目录，避免落 Overwrite
}

std::wstring RealDirOfFile(const std::wstring& file);

bool ParseLoadedDictSource(const std::string& src, const std::wstring& path, bool legacy) {
    std::vector<std::pair<std::string, std::string>> raw;
    std::string err;
    if (!ParseDict(src, raw, err)) {
        Log("[error] 词典解析失败（%s），本次不翻译；请检查 JSON 格式", err.c_str());
        return false;
    }
    std::map<std::string, std::string> dedup;
    for (auto& [k0, v0] : raw) {
        std::string k = Trim(k0);
        std::string v = Trim(v0);
        if (k.empty() || v.empty()) continue;
        if (v.size() > kMaxTranslationBytes) {
            Log("[warn] 译文超长（>%zu 字节），已忽略该条: %s", kMaxTranslationBytes, k.c_str());
            continue;
        }
        dedup[k] = v;
    }
    std::vector<std::pair<std::string, std::string>> entries(dedup.begin(), dedup.end());
    const size_t count = entries.size();
    {
        std::lock_guard<std::mutex> lock(g_mu);
        g_entries = std::move(entries);
        g_dictFilePath = path;
        g_dictLoaded.store(true);
    }
    if (legacy) Log("[info] 正在使用旧文件名 SMFTitleTranslate.json（建议改名为 SKSEMenuTitleTranslate.json）");
    Log("[info] 词典已载入，有效译文 %zu 条（值为空不改名；可编辑 JSON 重启生效，或在菜单「菜单标题翻译」页实时修改）", count);
    return true;
}

bool LoadDictionary() {
    bool exists = false, legacy = false;
    std::wstring path = PickExistingOrNewDictPath(exists, legacy);
    std::string src;
    if (!exists) {
        // 首次运行：仅在目标路径确实不存在时原子创建 {}（CREATE_NEW 保证绝不覆写已存在词典）
        src = "{}\r\n";
        if (!CreateNewEmptyDictFile(path)) {
            if (FileExistsW(path)) {
                // 并发窗口内文件已出现：按已有文件读取，绝不覆盖
                if (!ReadFileString(path, src)) return false;
                const std::wstring realDir = RealDirOfFile(path);
                if (!realDir.empty()) {
                    const auto pos = path.find_last_of(L"\\/");
                    if (pos != std::wstring::npos) path = realDir + L"\\" + path.substr(pos + 1);
                }
                return ParseLoadedDictSource(src, path, legacy);
            }
            const std::wstring fallback = g_dir + L"\\" + kDictFileName;  // 真实目录不可写时退回插件目录（MO2 下即 Overwrite）
            if (CreateNewEmptyDictFile(fallback)) {
                path = fallback;
            } else if (FileExistsW(fallback)) {
                if (!ReadFileString(fallback, src)) return false;
                return ParseLoadedDictSource(src, fallback, false);
            }
        }
        if (FileExistsW(path)) {
            Log("[info] 未找到词典文件，已自动创建空词典: %s", WideToUtf8(path).c_str());
        } else {
            Log("[warn] 词典不存在且目标目录不可写，暂用内存空词典（写盘保存可能失败）: %s", WideToUtf8(path).c_str());
        }
    } else {
        // 经 VFS 找到的文件转成磁盘真实路径，后续收集线程写回时也直接改 mod 目录里的真文件，不落 Overwrite
        const std::wstring realDir = RealDirOfFile(path);
        if (!realDir.empty()) {
            const auto pos = path.find_last_of(L"\\/");
            if (pos != std::wstring::npos) path = realDir + L"\\" + path.substr(pos + 1);
        }
        if (!ReadFileString(path, src)) {
            Log("[warn] 无法读取词典文件，本次不翻译: %s", WideToUtf8(path).c_str());
            return false;
        }
    }
    return ParseLoadedDictSource(src, path, legacy);
}

// ---------------------------------------------------------------- 应用翻译
std::string g_langSetting = "auto";           // "auto" 或 kLangCodes 之一
std::atomic<int> g_activeLangIdx{0};          // kLangTables 索引（0..kLangCount-1）

std::string ToLowerStr(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a'); return s; }

int FindLangIndexByCode(const std::string& code) {
    for (int i = 0; i < kLangCount; ++i) if (code == kLangCodes[i]) return i;
    return -1;
}

int ResolveAutoLangIndex() {
    wchar_t buf[LOCALE_NAME_MAX_LENGTH] = {};
    std::string loc;
    const int n = GetUserDefaultLocaleName(buf, LOCALE_NAME_MAX_LENGTH);
    if (n > 0) {
        int u8n = WideCharToMultiByte(CP_UTF8, 0, buf, n, nullptr, 0, nullptr, nullptr);
        if (u8n > 0) { loc.resize(static_cast<size_t>(u8n)); WideCharToMultiByte(CP_UTF8, 0, buf, n, loc.data(), u8n, nullptr, nullptr); }
        loc = ToLowerStr(loc);
    }
    if (loc.rfind("zh", 0) == 0) {
        if (loc.find("tw") != std::string::npos || loc.find("hk") != std::string::npos ||
            loc.find("mo") != std::string::npos || loc.find("hant") != std::string::npos) return FindLangIndexByCode("zht");
        return FindLangIndexByCode("zhs");
    }
    auto hasPrefix = [&](const char* pre) { return loc.rfind(pre, 0) == 0; };
    if (hasPrefix("ja")) return FindLangIndexByCode("ja");
    if (hasPrefix("ko")) return FindLangIndexByCode("ko");
    if (hasPrefix("de")) return FindLangIndexByCode("de");
    if (hasPrefix("fr")) return FindLangIndexByCode("fr");
    if (hasPrefix("it")) return FindLangIndexByCode("it");
    if (hasPrefix("es")) return FindLangIndexByCode("es");
    if (hasPrefix("pl")) return FindLangIndexByCode("pl");
    if (hasPrefix("ru")) return FindLangIndexByCode("ru");
    if (hasPrefix("pt")) return FindLangIndexByCode(loc.find("br") != std::string::npos ? "ptbr" : "pt");
    if (hasPrefix("hu")) return FindLangIndexByCode("hu");
    if (hasPrefix("tr")) return FindLangIndexByCode("tr");
    if (hasPrefix("uk")) return FindLangIndexByCode("uk");
    return FindLangIndexByCode("en");
}

void ApplyLanguageSetting() {
    const std::string code = ToLowerStr(Trim(g_langSetting));
    if (code != "auto") {
        const int idx = FindLangIndexByCode(code);
        if (idx >= 0) { g_activeLangIdx.store(idx); return; }
    }
    const int autoIdx = ResolveAutoLangIndex();
    g_activeLangIdx.store(autoIdx >= 0 ? autoIdx : 0);
}

// 自写 ini 文本级解析（不用 GetPrivateProfileString 避免系统缓存，且不丢注释与 OutputDir）
std::wstring GetIniRealPathForWrite() {
    const std::wstring virtualIni = g_dir + L"\\" + kIniFileName;
    const std::wstring realDir = RealDirOfFile(virtualIni);
    if (!realDir.empty()) return realDir + L"\\" + kIniFileName;
    return g_outDir + L"\\" + kIniFileName;
}

void LoadLanguageFromIni() {
    g_langSetting = "auto";
    const std::wstring iniPath = g_dir + L"\\" + kIniFileName;
    std::string src;
    if (!FileExistsW(iniPath) || !ReadTextFileUtf8(iniPath, src)) { ApplyLanguageSetting(); return; }
    bool inGeneral = false;
    size_t pos = 0;
    while (pos <= src.size()) {
        size_t end = src.find('\n', pos);
        if (end == std::string::npos) end = src.size();
        std::string line = Trim(src.substr(pos, end - pos));
        while (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty() && line[0] != ';' && line[0] != '#') {
            if (line.front() == '[') {
                const auto close = line.find(']');
                inGeneral = (close != std::string::npos && ToLowerStr(Trim(line.substr(1, close - 1))) == "general");
            }
            else if (inGeneral) {
                const auto eq = line.find('=');
                if (eq != std::string::npos && ToLowerStr(Trim(line.substr(0, eq))) == "slanguage") {
                    std::string val = Trim(line.substr(eq + 1));
                    const auto cpos = val.find_first_of(";#");
                    if (cpos != std::string::npos) val = Trim(val.substr(0, cpos));
                    g_langSetting = val;
                    break;
                }
            }
        }
        if (end == src.size()) break;
        pos = end + 1;
    }
    ApplyLanguageSetting();
}

bool SaveLanguageToIni(const std::string& code) {
    const std::wstring iniPath = GetIniRealPathForWrite();
    std::string src;
    if (FileExistsW(iniPath)) {
        if (!ReadTextFileUtf8(iniPath, src)) {
            Log("[error] ini 编码异常（如非完整 UTF-16 字节对齐），已取消语言写回以保护原文件: %s", WideToUtf8(iniPath).c_str());
            return false;
        }
    }

    std::vector<std::string> lines;
    size_t pos = 0;
    while (pos < src.size()) {
        size_t end = src.find('\n', pos);
        if (end == std::string::npos) end = src.size();
        std::string line = src.substr(pos, end - pos);
        while (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(line);
        pos = end + 1;
    }

    bool inGeneral = false, foundGen = false, replaced = false;
    std::vector<std::string> out;
    for (size_t i = 0; i < lines.size(); ++i) {
        const std::string tr = Trim(lines[i]);
        if (!tr.empty() && tr.front() == '[') {
            if (inGeneral && foundGen && !replaced) { out.push_back("sLanguage=" + code); replaced = true; }
            inGeneral = (ToLowerStr(tr) == "[general]");
            if (inGeneral) foundGen = true;
            out.push_back(lines[i]);
            continue;
        }
        bool isKey = false;
        if (inGeneral && !tr.empty() && tr[0] != ';' && tr[0] != '#') {
            const auto eq = tr.find('=');
            if (eq != std::string::npos && ToLowerStr(Trim(tr.substr(0, eq))) == "slanguage") isKey = true;
        }
        if (isKey) {
            if (!replaced) { out.push_back("sLanguage=" + code); replaced = true; }
        } else {
            out.push_back(lines[i]);
        }
    }
    if (!foundGen) {
        out.push_back("[General]");
        out.push_back("sLanguage=" + code);
    } else if (!replaced) {
        out.push_back("sLanguage=" + code);
    }

    std::string joined;
    for (const auto& l : out) { joined += l; joined += "\r\n"; }
    return WriteFileStringAtomic(iniPath, joined);
}

void SetLanguageSetting(const std::string& code) {
    g_langSetting = code;
    ApplyLanguageSetting();
    const bool ok = SaveLanguageToIni(code);
    Log("[info] UI language changed: sLanguage=%s (save ini: %s, activeIdx=%d)",
        code.c_str(), ok ? "ok" : "failed", g_activeLangIdx.load());
}

std::string MakeTargetPath(const std::string& origPath, const std::string& newLeaf) {
    const auto pos = origPath.find_last_of('/');
    if (pos == std::string::npos) return newLeaf;
    return origPath.substr(0, pos + 1) + newLeaf;
}

// ---------------------------------------------------------------- 实时编辑页：模型层（与 ImGui 解耦，可单测）
constexpr int kInputFlagEnterReturnsTrue = (1 << 6);  // 已核对 SMF 随附头文件 ImGuiInputTextFlags_EnterReturnsTrue = 1 << 6


const Lang& T() {
    int i = g_activeLangIdx.load();
    if (i < 0 || i >= kLangCount) i = 0;
    return kLangTables[i];
}

// 把模板中的 {} 依次替换为参数（不用 printf 格式串，零格式串崩溃风险）
std::string FillTmpl(const std::string& tmpl, std::initializer_list<std::string> vals) {
    std::string out = tmpl;
    for (const auto& v : vals) {
        const auto pos = out.find("{}");
        if (pos == std::string::npos) break;
        out.replace(pos, 2, v);
    }
    return out;
}

// 运行时消息不存“翻译后的文本副本”，只存消息 ID + 参数；
// 渲染时再用当前语言的 T() 现拼，这样切换界面语言后旧消息也会立刻跟随翻译。
enum class MsgId : int {
    None = 0,
    // 行内提示
    ActivePath,   // msgActivePrefix + arg(当前路径)
    DictReady, ErrCtrl, ErrSlash, ErrTooLong,
    TargetNow, NoSrcDup, SavedOnly, WasEn, Synced, Restored, Applied, DupFail, NoDirty, RowWriteFail,
    // 顶部横幅
    BannerSaved, BannerWriteFail, RowNotApplied, BannerRowFail,
    BannerScanBusy, BannerScanStart, BannerScanFail, BannerReloadOk, BannerReloadFail,
    // 带数字参数的模板消息：a/b/c 依次对应 fmtBatchOk / fmtBatchPartial / fmtResetDone 的 {}
    BatchOk, BatchPartial, ResetDone,
};

struct MsgParam {
    int a = 0, b = 0, c = 0;
    std::string arg;
};

bool IsErrMsg(MsgId id) {
    switch (id) {
        case MsgId::ErrCtrl: case MsgId::ErrSlash: case MsgId::ErrTooLong: case MsgId::NoSrcDup: case MsgId::DupFail:
        case MsgId::RowWriteFail: case MsgId::BannerWriteFail: case MsgId::RowNotApplied:
        case MsgId::BannerRowFail: case MsgId::BannerScanFail: case MsgId::BannerReloadFail:
            return true;
        default:
            return false;
    }
}

std::string RenderMsg(MsgId id, const MsgParam& p) {
    const Lang& L = T();
    switch (id) {
        case MsgId::ActivePath: return std::string(L.msgActivePrefix) + p.arg;
        case MsgId::DictReady: return L.msgDictReady;
        case MsgId::ErrCtrl: return L.errCtrl;
        case MsgId::ErrSlash: return L.errSlash;
        case MsgId::ErrTooLong: return L.errTooLong;
        case MsgId::TargetNow: return L.msgTargetNow;
        case MsgId::NoSrcDup: return L.msgNoSrcDup;
        case MsgId::SavedOnly: return L.msgSavedOnly;
        case MsgId::WasEn: return L.msgWasEn;
        case MsgId::Synced: return L.msgSynced;
        case MsgId::Restored: return L.msgRestored;
        case MsgId::Applied: return L.msgApplied;
        case MsgId::DupFail: return L.msgDupFail;
        case MsgId::NoDirty: return L.msgNoDirty;
        case MsgId::RowWriteFail: return L.rowWriteFail;
        case MsgId::BannerSaved: return L.bannerSaved;
        case MsgId::BannerWriteFail: return L.bannerWriteFail;
        case MsgId::RowNotApplied: return L.rowNotApplied;
        case MsgId::BannerRowFail: return L.bannerRowFail;
        case MsgId::BannerScanBusy: return L.bannerScanBusy;
        case MsgId::BannerScanStart: return L.bannerScanStart;
        case MsgId::BannerScanFail: return L.bannerScanFail;
        case MsgId::BannerReloadOk: return L.bannerReloadOk;
        case MsgId::BannerReloadFail: return L.bannerReloadFail;
        case MsgId::BatchOk: {
            const int total = p.a + p.b;
            return FillTmpl(L.fmtBatchOk, {std::to_string(total), std::to_string(p.a)});
        }
        case MsgId::BatchPartial: {
            const int total = p.a + p.b;
            return FillTmpl(L.fmtBatchPartial, {std::to_string(total), std::to_string(p.a), std::to_string(p.b)});
        }
        case MsgId::ResetDone:
            return FillTmpl(L.fmtResetDone, {std::to_string(p.a)});
        default:
            return std::string();
    }
}

struct UiRow {
    std::string origKey;       // 词典原始键（原文）
    std::string value;         // 词典里已保存的译文（"" 表示未翻译/保留英文）
    std::string currentPath;   // 当前在 SMF 菜单树里的路径（中文已生效时=译文路径，否则=origKey）
    char buf[kMaxTranslationBytes + 1] = {};       // 常驻输入缓冲（固定地址；只在渲染线程读写）
    MsgId msgId = MsgId::None; // 最近一次操作的结果提示（ID + 参数，渲染时按当前语言现拼）
    std::string msgArg;
    bool messageIsError = false;

    bool IsDirty() const { return std::string(buf) != value; }
    std::string MessageText() const { return RenderMsg(msgId, MsgParam{0, 0, 0, msgArg}); }
};

struct FileStamp {
    bool exists = false;
    std::uint64_t size = 0;
    std::uint64_t writeTime = 0;
    bool operator==(const FileStamp&) const = default;
};
FileStamp g_syncedDictStamp;  // 仅渲染线程访问

FileStamp GetFileStamp(const std::wstring& path) {
    FileStamp st;
    WIN32_FILE_ATTRIBUTE_DATA ad{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &ad) || (ad.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) return st;
    st.exists = true;
    st.size = (static_cast<std::uint64_t>(ad.nFileSizeHigh) << 32) | ad.nFileSizeLow;
    st.writeTime = (static_cast<std::uint64_t>(ad.ftLastWriteTime.dwHighDateTime) << 32) | ad.ftLastWriteTime.dwLowDateTime;
    return st;
}

std::vector<UiRow> g_uiRows;   // 仅游戏渲染线程访问（后台收集线程绝不碰它）
char g_filterBuf[256] = {};
MsgId g_bannerId = MsgId::None;   // 页面顶部横幅消息（主段）
MsgParam g_bannerP;
MsgId g_bannerTailId = MsgId::None;  // 追加段（写盘失败横幅后再追加批量结果）
MsgParam g_bannerTailP;
bool g_bannerError = false;

void SetBanner(MsgId id, int a = 0, int b = 0, int c = 0, const std::string& arg = std::string()) {
    g_bannerId = id;
    g_bannerP = MsgParam{a, b, c, arg};
    g_bannerTailId = MsgId::None;
    g_bannerTailP = MsgParam{};
    g_bannerError = IsErrMsg(id);
}

void AppendBanner(MsgId id, int a = 0, int b = 0, int c = 0) {
    g_bannerTailId = id;
    g_bannerTailP = MsgParam{a, b, c, std::string()};
}

void SetRowBuf(UiRow& r, const std::string& s) {
    std::memset(r.buf, 0, sizeof(r.buf));
    const size_t n = std::min(s.size(), sizeof(r.buf) - 1);
    if (n > 0) std::memcpy(r.buf, s.data(), n);
    r.buf[n] = '\0';
}

std::string LeafOfPath(const std::string& path) {
    const auto pos = path.find_last_of('/');
    return pos == std::string::npos ? path : path.substr(pos + 1);
}

// 校验非空译文作为 SMF 名称段是否合法；返回空串=合法，否则为错误原因
int ValidateLeafText(const std::string& s) {
    if (s.empty()) return 0;
    if (s.size() > kMaxTranslationBytes) return 3;
    for (unsigned char c : s) if (c < 0x20 || c == 0x7F) return 1;
    if (s.find('/') != std::string::npos || s.find('\\') != std::string::npos) return 2;
    return 0;
}


// 保存词典键值更新（updates 中 value="" 表示写入空值占位，不等于删除键）
// 规则：重读磁盘最新词典再合并，绝不覆盖外部新增/已修改的其它键；JSON 解析失败则拒绝写盘。
bool SaveEntriesToDictionary(const std::map<std::string, std::string>& updates) {
    if (updates.empty()) return true;
    std::lock_guard<std::mutex> fileLock(g_fileMu);  // 读-合并-写整体加锁，防与收集线程并发覆盖
    std::wstring dictPath;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        dictPath = g_dictFilePath;
    }
    if (dictPath.empty()) dictPath = g_outDir + L"\\" + kDictFileName;

    std::vector<std::pair<std::string, std::string>> raw;
    if (FileExistsW(dictPath)) {
        std::string src, err;
        if (!ReadFileString(dictPath, src) || !ParseDict(src, raw, err)) {
            Log("[error] 词典文件当前无法解析（可能外部编辑中），已放弃写盘保护原文件: %s", err.c_str());
            return false;
        }
    }

    // 合并更新：同键只保留第一条并更新值（同时清理历史重复键）
    std::vector<std::pair<std::string, std::string>> merged;
    std::set<std::string> seen;
    for (auto& kv : raw) {
        if (seen.count(kv.first)) continue;
        seen.insert(kv.first);
        auto it = updates.find(kv.first);
        if (it != updates.end()) merged.emplace_back(kv.first, it->second);
        else merged.emplace_back(kv.first, kv.second);
    }
    for (const auto& [k, v] : updates) {
        if (!seen.count(k)) merged.emplace_back(k, v);
    }

    if (!WriteFileStringAtomic(dictPath, SerializeDict(merged))) {
        Log("[error] 词典原子写入失败: %s", WideToUtf8(dictPath).c_str());
        return false;
    }

    // 同步内存中的非空词典 g_entries 与 g_applied，供 ApplyOnce 使用
    std::map<std::string, std::string> dedup;
    for (auto& kv : merged) {
        std::string k = Trim(kv.first), v = Trim(kv.second);
        if (!k.empty() && !v.empty() && v.size() <= kMaxTranslationBytes) dedup[k] = v;
    }
    {
        std::lock_guard<std::mutex> lock(g_mu);
        g_entries.clear();
        for (auto& kv : dedup) g_entries.emplace_back(kv.first, kv.second);
        // 若某键已有 lastAppliedTarget 且新译文对应 target 不同，保留 lastAppliedTarget 作为源路径候选由 ApplyOnce 核对；
        // 对值被清空的键清理 applied/lastTarget（恢复英文后由 ApplyOnce 不再处理）。
        for (const auto& [k, v] : updates) {
            if (Trim(v).empty()) { g_applied.erase(k); g_lastAppliedTarget.erase(k); }
        }
        g_dictLoaded.store(true);
    }
    g_syncedDictStamp = GetFileStamp(dictPath);  // 写盘后同步时间戳，避免下次开菜单多做一次重建覆盖刚写的行内提示
    return true;
}

// ---------------------------------------------------------------- 多框架助手（SMF 与 AMF 并存时对两个注册表同等操作）
bool AnyFrameworkReady() {
    return g_smf.Ready() || g_smfAlt.Ready();
}
bool AnySectionExists(const char* path, std::uint32_t* out) {
    if (g_smf.GetSectionFlags && g_smf.GetSectionFlags(path, out)) return true;
    if (g_smfAlt.GetSectionFlags && g_smfAlt.GetSectionFlags(path, out)) return true;
    return false;
}
// 在所有已接入框架中执行改名；返回成功的框架数（同一个分区名可能同时存在于两个注册表）
int RenameAllFrameworks(const char* path, const char* newName) {
    int n = 0;
    if (g_smf.RenameSection && g_smf.RenameSection(path, newName)) ++n;
    if (g_smfAlt.RenameSection && g_smfAlt.RenameSection(path, newName)) ++n;
    return n;
}
bool AnyRenameAvailable() {
    return (g_smf.RenameSection && g_smf.GetSectionFlags) || (g_smfAlt.RenameSection && g_smfAlt.GetSectionFlags);
}

// 估算某条目当前在 SMF 菜单树中的路径
std::string ResolveCurrentPath(const std::string& origKey, const std::string& value) {
    if (!g_smf.GetSectionFlags && !g_smfAlt.GetSectionFlags) return origKey;
    std::uint32_t fl = 0;
    if (AnySectionExists(origKey.c_str(), &fl)) return origKey;
    std::string lastPath;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        auto it = g_lastAppliedTarget.find(origKey);
        if (it != g_lastAppliedTarget.end()) lastPath = it->second;
    }
    // lastPath 是本进程实际改名到的路径；若优先返回已存在的 target 撞名路径，可能指向其它 mod 的同名分区
    if (!lastPath.empty() && lastPath != origKey && AnySectionExists(lastPath.c_str(), &fl)) return lastPath;
    const std::string cleanValue = Trim(value);
    if (!cleanValue.empty()) {
        const std::string target = MakeTargetPath(origKey, cleanValue);
        if (target != origKey && AnySectionExists(target.c_str(), &fl)) return target;
    }
    return origKey;
}

// 从磁盘词典重建/同步 UI 行；preserveDirty=true 时只保留未提交的输入缓冲，非脏行提示按磁盘最新状态重算
bool SyncUiRowsFromDisk(bool preserveDirty) {
    std::wstring dictPath;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        dictPath = g_dictFilePath;
    }
    if (dictPath.empty()) dictPath = g_outDir + L"\\" + kDictFileName;

    std::vector<std::pair<std::string, std::string>> raw;
    if (FileExistsW(dictPath)) {
        std::string src, err;
        if (!ReadFileString(dictPath, src) || !ParseDict(src, raw, err)) return false;
    }

    std::unordered_map<std::string, size_t> oldIndex;
    if (preserveDirty) {
        oldIndex.reserve(g_uiRows.size());
        for (size_t i = 0; i < g_uiRows.size(); ++i) oldIndex.emplace(g_uiRows[i].origKey, i);
    }

    std::vector<UiRow> next;
    std::set<std::string> seen;
    for (const auto& kv : raw) {
        std::string k = Trim(kv.first);
        std::string v = Trim(kv.second);
        if (k.empty() || seen.count(k)) continue;
        seen.insert(k);
        if (v.size() > kMaxTranslationBytes) {
            Log("[warn] 译文超长（>%zu 字节），未载入编辑器列表: %s", kMaxTranslationBytes, k.c_str());
            continue;
        }

        UiRow r;
        r.origKey = k;
        r.value = v;
        SetRowBuf(r, v);
        r.currentPath = ResolveCurrentPath(k, v);
        if (!v.empty()) {
            if (r.currentPath != k) { r.msgId = MsgId::ActivePath; r.msgArg = r.currentPath; }
            else { r.msgId = MsgId::DictReady; r.msgArg.clear(); }
        } else { r.msgId = MsgId::None; r.msgArg.clear(); }
        r.messageIsError = false;

        if (preserveDirty) {
            const auto oit = oldIndex.find(k);
            if (oit != oldIndex.end() && g_uiRows[oit->second].IsDirty()) {
                SetRowBuf(r, g_uiRows[oit->second].buf);
            }
        }
        next.push_back(std::move(r));
    }
    g_uiRows = std::move(next);
    g_syncedDictStamp = GetFileStamp(dictPath);
    return true;
}

// 模型层核心：把某一行改成 desiredValRaw（空串=恢复英文并清空词典对应值）
// 结果先记入 toSave，由调用方统一 SaveEntriesToDictionary 落盘，避免每行写一次文件。
bool ApplyRowModel(UiRow& r, const std::string& desiredValRaw, std::map<std::string, std::string>& toSave) {
    const std::string newVal = Trim(desiredValRaw);
    const int valErr = ValidateLeafText(newVal);
    if (valErr != 0) {
        r.msgId = (valErr == 1) ? MsgId::ErrCtrl : (valErr == 3 ? MsgId::ErrTooLong : MsgId::ErrSlash);
        r.msgArg.clear();
        r.messageIsError = true;
        return false;
    }

    const std::string origLeaf = LeafOfPath(r.origKey);
    const std::string targetLeaf = newVal.empty() ? origLeaf : newVal;
    const std::string targetPath = MakeTargetPath(r.origKey, targetLeaf);

    std::uint32_t fl = 0;
    std::string srcPath;
    if (AnySectionExists(r.currentPath.c_str(), &fl)) srcPath = r.currentPath;
    else if (r.currentPath != r.origKey && AnySectionExists(r.origKey.c_str(), &fl)) srcPath = r.origKey;
    if (srcPath.empty()) {
        std::string lastPath;
        {
            std::lock_guard<std::mutex> lock(g_mu);
            auto it = g_lastAppliedTarget.find(r.origKey);
            if (it != g_lastAppliedTarget.end()) lastPath = it->second;
        }
        if (!lastPath.empty() && lastPath != r.currentPath && AnySectionExists(lastPath.c_str(), &fl)) srcPath = lastPath;
    }

    // 分支 A：菜单树里当前找不到源节点（对应 mod 未加载等）
    if (srcPath.empty()) {
        if (targetPath != r.origKey && AnySectionExists(targetPath.c_str(), &fl)) {
            // 若目标正是本条词典已有的译文路径，则视为已生效
            if (Trim(r.value) == newVal && !newVal.empty()) {
                r.currentPath = targetPath;
                r.msgId = MsgId::TargetNow; r.msgArg.clear();
                r.messageIsError = false;
                toSave[r.origKey] = newVal;
                return true;
            }
            r.msgId = MsgId::NoSrcDup; r.msgArg.clear();
            r.messageIsError = true;
            return false;
        }
        // 存进词典，等 ApplyOnce 在分区注册后/下次启动时自动应用
        toSave[r.origKey] = newVal;
        r.value = newVal;
        SetRowBuf(r, newVal);
        r.currentPath = r.origKey;
        {
            std::lock_guard<std::mutex> lock(g_mu);
            g_applied.erase(r.origKey);  // 尚未在菜单里落地，保持可被 ApplyOnce 重试
            g_lastAppliedTarget.erase(r.origKey);
        }
        r.msgId = MsgId::SavedOnly; r.msgArg.clear();
        r.messageIsError = false;
        return true;
    }

    // 分支 B：菜单里当前名字已经等于目标路径（例如重复点应用、或恢复一个本来就是英文的节点）
    if (srcPath == targetPath) {
        toSave[r.origKey] = newVal;
        r.value = newVal;
        SetRowBuf(r, newVal);
        r.currentPath = srcPath;
        { std::lock_guard<std::mutex> lock(g_mu); if (newVal.empty()) { g_applied.erase(r.origKey); g_lastAppliedTarget.erase(r.origKey); } else { g_applied.insert(r.origKey); g_lastAppliedTarget[r.origKey] = targetPath; } }
        r.msgId = newVal.empty() ? MsgId::WasEn : MsgId::Synced; r.msgArg.clear();
        r.messageIsError = false;
        return true;
    }

    // 分支 C：真正调用框架 RenameSection（同步校验重名/路径合法性；两个框架并存时各自改名）
    if (RenameAllFrameworks(srcPath.c_str(), targetLeaf.c_str()) > 0) {
        toSave[r.origKey] = newVal;
        r.value = newVal;
        SetRowBuf(r, newVal);
        r.currentPath = targetPath;
        {
            std::lock_guard<std::mutex> lock(g_mu);
            if (newVal.empty()) { g_applied.erase(r.origKey); g_lastAppliedTarget.erase(r.origKey); }
            else { g_applied.insert(r.origKey); g_lastAppliedTarget[r.origKey] = targetPath; }
        }
        r.msgId = newVal.empty() ? MsgId::Restored : MsgId::Applied; r.msgArg.clear();
        r.messageIsError = false;
        return true;
    }

    r.msgId = MsgId::DupFail; r.msgArg.clear();
    r.messageIsError = true;
    return false;
}


bool WarnOnce(const std::string& key) {
    std::lock_guard<std::mutex> lock(g_mu);
    return g_warned.insert(key).second;
}

void ApplyOnce() {
    if (!AnyFrameworkReady() || !g_dictLoaded.load()) return;
    std::vector<std::pair<std::string, std::string>> snapshot;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        snapshot = g_entries;
    }
    for (const auto& [orig, trans] : snapshot) {
        if (orig == trans) continue;
        if (ValidateLeafText(Trim(trans)) != 0) {
            if (WarnOnce("invalid:" + orig)) Log("[warn] 译文含非法字符（/ 或 \\ 或控制符）或超长（>%zu 字节），已跳过: %s -> %s", kMaxTranslationBytes, orig.c_str(), trans.c_str());
            continue;
        }
        const std::string cleanTrans = Trim(trans);
        const std::string target = MakeTargetPath(orig, cleanTrans);
        std::uint32_t flags = 0;

        std::string lastPath;
        bool applied = false;
        {
            std::lock_guard<std::mutex> lock(g_mu);
            applied = g_applied.count(orig) != 0;
            auto it = g_lastAppliedTarget.find(orig);
            if (it != g_lastAppliedTarget.end()) lastPath = it->second;
        }

        // 源路径选择：优先英文原名；原名不在而本进程上次改到的路径在，则用上次的路径（支持 中文A->中文B）
        std::string srcPath = orig;
        const bool origExists = AnySectionExists(orig.c_str(), &flags);
        if (!origExists && !lastPath.empty() && lastPath != orig && AnySectionExists(lastPath.c_str(), &flags)) {
            srcPath = lastPath;
        }

        if (!AnySectionExists(srcPath.c_str(), &flags)) {
            if (AnySectionExists(target.c_str(), &flags)) {
                // 源节点已不在但目标在：若目标就是本条译文对应的目标则视为已完成
                std::lock_guard<std::mutex> lock(g_mu);
                g_applied.insert(orig);
                g_lastAppliedTarget[orig] = target;
            } else if (WarnOnce("nf:" + orig)) {
                Log("[miss] 未找到分区（可能尚未注册或键名有误）: %s", orig.c_str());
            }
            continue;
        }

        if (srcPath == target) {
            std::lock_guard<std::mutex> lock(g_mu);
            g_applied.insert(orig);
            g_lastAppliedTarget[orig] = target;
            continue;  // 已经是目标名，无需改名
        }

        if (AnySectionExists(target.c_str(), &flags)) {
            if (WarnOnce("dup:" + orig)) Log("[warn] 译名与已有分区重名，已跳过: %s -> %s", orig.c_str(), cleanTrans.c_str());
            continue;
        }

        if (RenameAllFrameworks(srcPath.c_str(), cleanTrans.c_str()) > 0) {
            {
                std::lock_guard<std::mutex> lock(g_mu);
                g_applied.insert(orig);
                g_lastAppliedTarget[orig] = target;
            }
            Log("[ok] %s -> %s%s", srcPath.c_str(), cleanTrans.c_str(), (applied || srcPath != orig) ? " (重新/再次应用)" : "");
        } else if (WarnOnce("fail:" + orig + ">" + cleanTrans)) {
            Log("[warn] 改名请求被 SMF 拒绝: %s -> %s", srcPath.c_str(), cleanTrans.c_str());
        }
    }
}

// 词典热重载后：把已从词典中移除或清空的键在本会话改到的中文名恢复为英文原名
void RevertRemovedTranslations() {
    if (!AnyFrameworkReady() || !AnyRenameAvailable()) return;
    std::vector<std::pair<std::string, std::string>> candidates;  // (origKey, lastAppliedTarget)
    {
        std::lock_guard<std::mutex> lock(g_mu);
        std::set<std::string> activeKeys;
        for (const auto& kv : g_entries) activeKeys.insert(kv.first);
        for (const auto& kv : g_lastAppliedTarget) {
            if (!activeKeys.count(kv.first)) candidates.emplace_back(kv.first, kv.second);
        }
    }
    for (const auto& [orig, lastPath] : candidates) {
        std::uint32_t fl = 0;
        const std::string origLeaf = LeafOfPath(orig);
        const std::string targetOrig = MakeTargetPath(orig, origLeaf);
        if (lastPath.empty() || lastPath == targetOrig || !AnySectionExists(lastPath.c_str(), &fl)) {
            std::lock_guard<std::mutex> lock(g_mu);
            g_applied.erase(orig);
            g_lastAppliedTarget.erase(orig);
            continue;
        }
        if (AnySectionExists(targetOrig.c_str(), &fl)) {
            if (WarnOnce("revertdup:" + orig)) {
                Log("[warn] 重载词典恢复英文跳过（原英文名已被其它分区占用）: %s -> %s", lastPath.c_str(), targetOrig.c_str());
            }
            continue;
        }
        if (RenameAllFrameworks(lastPath.c_str(), origLeaf.c_str()) > 0) {
            {
                std::lock_guard<std::mutex> lock(g_mu);
                g_applied.erase(orig);
                g_lastAppliedTarget.erase(orig);
            }
            Log("[ok] 重载词典恢复英文: %s -> %s", lastPath.c_str(), targetOrig.c_str());
        }
    }
}

bool StartCollector(bool manual);

void __stdcall OnSmfEvent(int type) {
    if (type != kSmfEventOpenMenu) return;
    try {
        ApplyOnce();
        g_uiNeedSync.store(true);
        StartCollector(false);
    } catch (...) {
        Log("[error] 处理 kOpenMenu 事件时发生异常，已忽略");
    }
}

// ---------------------------------------------------------------- 缺失标题收集（从磁盘读插件 DLL，后台线程）
bool ReadU16(const std::vector<unsigned char>& b, size_t off, std::uint16_t& v) {
    if (off > b.size() || b.size() - off < 2) return false;
    v = static_cast<std::uint16_t>(b[off] | (static_cast<std::uint16_t>(b[off + 1]) << 8));
    return true;
}

bool ReadU32(const std::vector<unsigned char>& b, size_t off, std::uint32_t& v) {
    if (off > b.size() || b.size() - off < 4) return false;
    v = static_cast<std::uint32_t>(b[off]) | (static_cast<std::uint32_t>(b[off + 1]) << 8) |
        (static_cast<std::uint32_t>(b[off + 2]) << 16) | (static_cast<std::uint32_t>(b[off + 3]) << 24);
    return true;
}

bool ReadWholeFile(const std::wstring& path, std::vector<unsigned char>& out) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz{};
    bool ok = false;
    if (GetFileSizeEx(h, &sz) && sz.QuadPart > 0 && sz.QuadPart <= (256LL << 20)) {
        out.resize(static_cast<size_t>(sz.QuadPart));
        size_t done = 0;
        ok = true;
        while (done < out.size()) {
            DWORD got = 0;
            const DWORD want = static_cast<DWORD>(std::min<size_t>(out.size() - done, 1u << 24));
            if (!ReadFile(h, out.data() + done, want, &got, nullptr) || got == 0) { ok = false; break; }
            done += got;
        }
    }
    CloseHandle(h);
    return ok;
}

bool DirExists(const std::wstring& d) {
    const DWORD a = GetFileAttributesW(d.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

std::wstring StripLongPathPrefix(std::wstring p) {
    if (p.rfind(L"\\\\?\\UNC\\", 0) == 0) return L"\\\\" + p.substr(8);
    if (p.rfind(L"\\\\?\\", 0) == 0) return p.substr(4);
    return p;
}

// 取某个“经 VFS 打开的”文件在磁盘上的真实所在目录（USVFS 把虚拟路径解析到真实文件，句柄的最终路径即真实路径）。
std::wstring RealDirOfFile(const std::wstring& file) {
    HANDLE h = CreateFileW(file.c_str(), FILE_READ_ATTRIBUTES,
                           FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return {};
    std::wstring buf(32768, L'\0');
    const DWORD n = GetFinalPathNameByHandleW(h, buf.data(), static_cast<DWORD>(buf.size()),
                                              FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
    CloseHandle(h);
    if (n == 0 || n >= buf.size()) return {};
    buf.resize(n);
    std::wstring p = StripLongPathPrefix(buf);
    const auto pos = p.find_last_of(L"\\/");
    if (pos == std::wstring::npos) return {};
    return p.substr(0, pos);
}

// 可选配置 SKSEMenuTitleTranslate.ini：[Output] OutputDir=<真实绝对目录>，优先级高于自动解析。
std::wstring ReadIniOutputDir(const std::wstring& iniPath) {
    std::string raw;
    if (!ReadFileString(iniPath, raw)) return {};
    std::string s;
    if (!DecodeBytesToUtf8(raw, s)) return {};
    bool inOutput = false;
    size_t pos = 0;
    while (pos < s.size()) {
        const size_t eol = s.find_first_of("\r\n", pos);
        std::string line = s.substr(pos, eol == std::string::npos ? std::string::npos : eol - pos);
        pos = (eol == std::string::npos) ? s.size() : eol + 1;
        line = Trim(line);
        if (line.empty() || line[0] == ';' || line[0] == '#') continue;
        if (line[0] == '[') {
            const size_t close = line.find(']');
            if (close != std::string::npos) {
                const std::string sec = Trim(line.substr(1, close - 1));
                inOutput = (_stricmp(sec.c_str(), "Output") == 0);
            } else {
                inOutput = false;
            }
            continue;
        }
        if (!inOutput) continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = Trim(line.substr(0, eq));
        if (_stricmp(key.c_str(), "OutputDir") != 0) continue;
        const std::string val = Trim(line.substr(eq + 1));
        if (val.empty()) return {};
        std::wstring w;
        const bool isUtf8 = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, val.c_str(),
                                                static_cast<int>(val.size()), nullptr, 0) > 0;
        const UINT cp = isUtf8 ? CP_UTF8 : CP_ACP;
        const int wlen = MultiByteToWideChar(cp, 0, val.c_str(), static_cast<int>(val.size()), nullptr, 0);
        if (wlen <= 0) return {};
        w.resize(static_cast<size_t>(wlen));
        MultiByteToWideChar(cp, 0, val.c_str(), static_cast<int>(val.size()), w.data(), wlen);
        while (!w.empty() && (w.back() == L'\\' || w.back() == L'/')) w.pop_back();
        return w;
    }
    return {};
}

// 解析实际输出目录：
//  1) SKSEMenuTitleTranslate.ini 的 OutputDir（若存在且有效）；
//  2) 自动：对词典/ini/自身 DLL 经 VFS 打开，取句柄真实路径所在目录 —— MO2 下即为 mod 的真实文件夹，直接写它可绕过 Overwrite；
//  3) 都失败：退回插件虚拟目录（老行为，落在 Overwrite）。
std::wstring ResolveOutputDir(const std::wstring& dllDir) {
    g_outputDirOverridden = false;
    const std::wstring ini = dllDir + L"\\" + kIniFileName;
    if (GetFileAttributesW(ini.c_str()) != INVALID_FILE_ATTRIBUTES) {
        const std::wstring v = ReadIniOutputDir(ini);
        if (!v.empty() && DirExists(v)) {
            g_outputDirOverridden = true;
            return v;
        }
    }
    const wchar_t* names[] = {kDictFileName, kLegacyDictFileName, kIniFileName, L"SKSEMenuTitleTranslate.dll"};
    for (const wchar_t* name : names) {
        const std::wstring f = dllDir + L"\\" + name;
        if (GetFileAttributesW(f.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
        const std::wstring d = RealDirOfFile(f);
        if (!d.empty() && DirExists(d)) return d;
    }
    return dllDir;
}

void TryTruncateLog(const std::wstring& dir) {
    if (dir.empty()) return;
    std::wstring p = dir + L"\\" + kLogFileName;
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"wb") == 0 && f) fclose(f);
}

void TryAddCandidate(const char* s, size_t len, std::set<std::string>& found,
                     const std::unordered_set<std::string>& known, std::unordered_set<std::string>& unverified) {
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t')) --len;
    while (len > 0 && (s[0] == ' ' || s[0] == '\t')) { ++s; --len; }
    if (len < 3 || len > kMaxPathCandidateBytes) return;
    if (std::memchr(s, '/', len) != nullptr || std::memchr(s, '\\', len) != nullptr) {
        const char* segStart = s;
        size_t segLen = 0;
        for (size_t i = 0; i <= len; ++i) {
            if (i == len || s[i] == '/' || s[i] == '\\') {
                if (segLen >= 3) TryAddCandidate(segStart, segLen, found, known, unverified);
                segStart = s + i + 1;
                segLen = 0;
            } else {
                ++segLen;
            }
        }
        return;
    }
    if (len > 80) return;
    std::string cand(s, len);
    if (known.count(cand) || found.count(cand) || unverified.count(cand)) return;
    std::uint32_t flags = 0;
    if (AnySectionExists(cand.c_str(), &flags)) found.insert(std::move(cand));
    else unverified.insert(std::move(cand));
}

void ScanBuffer(const unsigned char* p, size_t n, std::set<std::string>& found,
                const std::unordered_set<std::string>& known, std::unordered_set<std::string>& unverified) {
    size_t i = 0;
    while (i < n) {
        if (p[i] < 0x20 || p[i] > 0x7E) { ++i; continue; }
        const size_t start = i;
        while (i < n && p[i] >= 0x20 && p[i] <= 0x7E) ++i;
        const size_t len = i - start;
        if (len >= 3 && len <= kMaxPathCandidateBytes) TryAddCandidate(reinterpret_cast<const char*>(p + start), len, found, known, unverified);
    }
}

void CollectFromImage(const std::vector<unsigned char>& b, std::set<std::string>& found,
                      const std::unordered_set<std::string>& known, std::unordered_set<std::string>& unverified) {
    std::uint32_t peOff = 0;
    if (!ReadU32(b, 0x3C, peOff)) return;
    std::uint32_t sig = 0;
    if (!ReadU32(b, peOff, sig) || sig != IMAGE_NT_SIGNATURE) return;
    std::uint16_t nsec = 0, optSz = 0, magic = 0;
    if (!ReadU16(b, peOff + 6, nsec) || !ReadU16(b, peOff + 20, optSz) || !ReadU16(b, peOff + 24, magic)) return;
    if (magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) return;  // 只处理 64 位 PE
    const size_t secTable = static_cast<size_t>(peOff) + 24 + optSz;
    for (std::uint16_t i = 0; i < nsec; ++i) {
        const size_t s = secTable + static_cast<size_t>(i) * 40;
        std::uint32_t vsz = 0, va = 0, rsz = 0, rptr = 0, chars = 0;
        if (!ReadU32(b, s + 8, vsz) || !ReadU32(b, s + 12, va) || !ReadU32(b, s + 16, rsz) ||
            !ReadU32(b, s + 20, rptr) || !ReadU32(b, s + 36, chars)) {
            return;
        }
        (void)va;
        if (chars & IMAGE_SCN_MEM_EXECUTE) continue;               // 只扫数据段
        if (!(chars & IMAGE_SCN_CNT_INITIALIZED_DATA)) continue;
        const size_t sz = std::min<size_t>(vsz, rsz);
        if (sz == 0 || rptr > b.size() || sz > b.size() - rptr) continue;
        ScanBuffer(b.data() + rptr, sz, found, known, unverified);
    }
}

// ImU32 颜色编码（与 ImGui IM_COL32 一致：0xAABBGGRR）
constexpr std::uint32_t Col32(int r, int g, int b, int a = 255) {
    return (static_cast<std::uint32_t>(a) << 24) | (static_cast<std::uint32_t>(b) << 16) |
           (static_cast<std::uint32_t>(g) << 8) | static_cast<std::uint32_t>(r);
}
constexpr int kImGuiColText = 0;  // ImGuiCol_Text = 0（已核对头文件枚举首项）

constexpr std::uint32_t kColGreen = Col32(105, 220, 135);   // 已翻译 / 成功
constexpr std::uint32_t kColAmber = Col32(255, 192, 75);    // 未翻译（琥珀）
constexpr std::uint32_t kColBlue = Col32(105, 205, 255);    // 未提交输入（亮蓝）
constexpr std::uint32_t kColRed = Col32(250, 115, 115);     // 错误
constexpr std::uint32_t kColMuted = Col32(165, 175, 190);   // 次要文字/原文对照（柔和灰蓝）

struct ScopedColor {
    const SmfApi& api;
    bool on = false;
    ScopedColor(const SmfApi& a, std::uint32_t col) : api(a) {
        if (api.PushStyleColorU32 && api.PopStyleColor) { api.PushStyleColorU32(kImGuiColText, col); on = true; }
    }
    ~ScopedColor() { if (on) api.PopStyleColor(1); }
    ScopedColor(const ScopedColor&) = delete;
    ScopedColor& operator=(const ScopedColor&) = delete;
};

std::string LowerAscii(std::string s) {
    for (char& c : s) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

// 运行时拼接分区名的常见形态变体（全部仍需 GetSectionFlags 验证通过才会收录）
// 例："@X"→"X"；"X.esp"→"X"；"X 1.2.3: log"→"X"（版本号前）；"X: log"→"X"（冒号前）
std::vector<std::string> MakeNameVariants(const std::string& s) {
    std::vector<std::string> out;
    auto tryAdd = [&](const std::string& raw) {
        std::string v = Trim(raw);
        if (v.size() < 3 || v.size() > 80 || v == s) return;
        if (v.find('/') != std::string::npos) return;
        if (std::find(out.begin(), out.end(), v) == out.end()) out.push_back(v);
    };
    if (!s.empty() && s[0] == '@') tryAdd(s.substr(1));
    // 前缀垃圾剥离：DLL 里的字符串常量常紧贴前面的数值常量，其末字节可能是可打印 ASCII
    // （例如 float 1.0f 的 0x3F 就是 '?'，把 "Attack Trails" 粘成 "?Attack Trails"）。
    // 整串验证失败后，尝试去掉开头 1~3 个字符（前缀须为非字母字符或数字，遇到字母即停止）再验证。
    for (size_t i = 1; i <= 3 && i + 2 < s.size(); ++i) {
        const unsigned char prev = static_cast<unsigned char>(s[i - 1]);
        const unsigned char cur = static_cast<unsigned char>(s[i]);
        if (std::isalnum(prev) && !std::isdigit(prev)) break;  // 前缀以字母开头：不是数值常量的尾巴
        if (!std::isalnum(cur)) continue;                      // 还没走到分区名的首字符
        tryAdd(s.substr(i));
    }
    const std::string lower = LowerAscii(s);
    static const char* kSuffixes[] = { ".esp", ".esm", ".dll", ".ini", ".txt", ".log" };
    for (const char* suf : kSuffixes) {
        const size_t n = std::strlen(suf);
        if (lower.size() > n && lower.compare(lower.size() - n, n, suf) == 0) tryAdd(s.substr(0, s.size() - n));
    }
    // 版本号截断：找 " 空格+数字.数字" 模式，截到该空格前
    for (size_t i = 1; i + 3 < s.size(); ++i) {
        if (s[i] == ' ' && std::isdigit(static_cast<unsigned char>(s[i + 1]))) {
            size_t j = i + 1;
            bool hasDot = false;
            while (j < s.size() && std::isdigit(static_cast<unsigned char>(s[j]))) ++j;
            if (j < s.size() && s[j] == '.') { hasDot = true; }
            if (hasDot) { tryAdd(s.substr(0, i)); break; }
        }
    }
    const size_t colon = s.find(": ");
    if (colon != std::string::npos && colon >= 3) tryAdd(s.substr(0, colon));
    return out;
}

DWORD WINAPI CollectorThread(LPVOID) {
    struct CollectDoneGuard {
        ~CollectDoneGuard() {
            {
                std::lock_guard<std::mutex> lock(g_mu);
                g_collecting = false;
            }
            g_uiNeedSync.store(true);
        }
    } doneGuard;

    try {
        std::unordered_set<std::string> known;
        {
            std::lock_guard<std::mutex> lock(g_mu);
            for (const auto& [k, v] : g_entries) known.insert(k);
        }
        std::set<std::string> found;
        std::unordered_set<std::string> unverified;  // 整串验证失败的候选（运行时拼接的分区名藏在这里）

        const std::wstring exeDir = DirOfModule(nullptr);
        const std::wstring baseDir = exeDir + L"\\Data\\SKSE\\Plugins";
        const std::wstring pattern = baseDir + L"\\*.dll";
        WIN32_FIND_DATAW fd{};
        HANDLE hf = FindFirstFileW(pattern.c_str(), &fd);
        if (hf == INVALID_HANDLE_VALUE) {
            Log("[warn] 找不到 Data\\SKSE\\Plugins 目录，跳过缺失标题收集");
            return 0;
        }
        size_t files = 0;
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            if (_wcsicmp(fd.cFileName, L"SKSEMenuTitleTranslate.dll") == 0 ||
                _wcsicmp(fd.cFileName, L"SMFTitleTranslate.dll") == 0) continue;
            std::vector<unsigned char> bytes;
            if (ReadWholeFile(baseDir + L"\\" + fd.cFileName, bytes)) {
                CollectFromImage(bytes, found, known, unverified);
                ++files;
            }
        } while (FindNextFileW(hf, &fd));
        FindClose(hf);

        // 变体扩展：对整串验证失败的候选生成派生形式（剥 @ 前缀 / .esp 等后缀 / 版本号与冒号截断），
        // 每个变体仍必须通过 GetSectionFlags 真实验证，错误变体会被 SMF 天然拒绝。
        {
            std::uint32_t vf = 0;
            for (const auto& cand : unverified) {
                for (const auto& v : MakeNameVariants(cand)) {
                    if (found.count(v) || known.count(v) || unverified.count(v)) continue;
                    if (AnySectionExists(v.c_str(), &vf)) { found.insert(v); break; }
                }
            }
        }

        std::lock_guard<std::mutex> fileLock(g_fileMu);  // 与 UI 保存共用同一把文件锁，杜绝读-改-写交叉覆盖
        std::wstring dictPath;
        {
            std::lock_guard<std::mutex> lock(g_mu);
            dictPath = g_dictFilePath.empty() ? (g_outDir + L"\\" + kDictFileName) : g_dictFilePath;
        }

        // 重新读取磁盘上的词典，避免覆盖用户在扫描期间刚填写的译文
        std::string src;
        std::vector<std::pair<std::string, std::string>> raw;
        std::string err;
        bool canMerge = true;
        if (FileExistsW(dictPath)) {
            if (!ReadFileString(dictPath, src) || !ParseDict(src, raw, err)) {
                canMerge = false;
                Log("[warn] 词典文件当前无法解析（可能正在编辑中），不覆盖原文件（%s）", err.c_str());
            }
        } else {
            raw.clear();  // 词典被移走则重建
        }

        std::set<std::string> existingKeys;
        for (const auto& kv : raw) existingKeys.insert(kv.first);

        size_t added = 0;
        for (const auto& name : found) {  // found 已排除有非空译文的条目
            if (!existingKeys.count(name)) {
                raw.emplace_back(name, std::string());  // 值为空，LoadDictionary 会忽略
                existingKeys.insert(name);
                ++added;
            }
        }

        bool wrote = false;
        if (canMerge && added > 0) {
            wrote = WriteFileStringAtomic(dictPath, SerializeDict(raw));
            if (!wrote) Log("[warn] 词典写回失败: %s", WideToUtf8(dictPath).c_str());
        } else if (canMerge) {
            wrote = true;  // 无需新增，也不动用户文件
        }

        if (!wrote) {
            // 兜底：词典正被编辑或不可写时，把全部未译项写到 missing.json，不丢信息
            std::vector<std::pair<std::string, std::string>> fb;
            for (const auto& kv : raw) if (Trim(kv.second).empty()) fb.emplace_back(kv.first, std::string());
            for (const auto& name : found) fb.emplace_back(name, std::string());
            std::sort(fb.begin(), fb.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
            fb.erase(std::unique(fb.begin(), fb.end(), [](const auto& a, const auto& b) { return a.first == b.first; }), fb.end());
            const std::string out = SerializeDict(fb);
            std::wstring fbPath = g_outDir + L"\\" + kMissingFileName;
            if (!WriteFileStringAtomic(fbPath, out)) WriteFileStringAtomic(g_dir + L"\\" + kMissingFileName, out);
            Log("[warn] 已改为输出兜底清单 SKSEMenuTitleTranslate_missing.json（%zu 项）", fb.size());
        }
        if (added > 0 && wrote) {
            Log("[info] 扫描了 %zu 个插件文件：已向词典追加 %zu 个未翻译标题（值为空），填入译文重启后生效: %s",
                files, added, WideToUtf8(dictPath).c_str());
        } else {
            Log("[info] 扫描了 %zu 个插件文件：没有新增未翻译标题", files);
        }
    } catch (...) {
        Log("[error] 缺失标题收集线程异常，已终止");
    }
    return 0;
}

bool StartCollector(bool manual) {
    {
        std::lock_guard<std::mutex> lock(g_mu);
        if (g_collecting) return false;
        if (!g_dictLoaded.load()) return false;
        if (!manual && g_autoCollectDone) return false;
        g_collecting = true;
        if (!manual) g_autoCollectDone = true;
    }
    HANDLE h = CreateThread(nullptr, 0, CollectorThread, nullptr, 0, nullptr);
    if (!h) {
        std::lock_guard<std::mutex> lock(g_mu);
        g_collecting = false;
        Log("[error] 无法启动收集线程");
        return false;
    }
    CloseHandle(h);
    return true;
}

// ---------------------------------------------------------------- 实时编辑页：ImGui 绘制层（仅游戏渲染线程执行）
void FlushUpdatesToDisk(const std::map<std::string, std::string>& toSave) {
    if (toSave.empty()) return;
    if (SaveEntriesToDictionary(toSave)) {
        SetBanner(MsgId::BannerSaved);
    } else {
        SetBanner(MsgId::BannerWriteFail);
        // 内存 g_entries 同步为菜单当前已生效的状态，避免下次 ApplyOnce 把刚改的标题又改回旧值；
        // 同时在对应行提示里标明未持久化，重启后会还原。
        std::map<std::string, std::string> curVals;
        {
            std::lock_guard<std::mutex> lock(g_mu);
            for (const auto& kv : g_entries) curVals[kv.first] = kv.second;
        }
        for (auto& r : g_uiRows) {
            if (!toSave.count(r.origKey)) continue;
            r.msgId = MsgId::RowWriteFail; r.msgArg.clear();
            r.messageIsError = true;
            const std::string v = Trim(r.value);
            if (v.empty()) curVals.erase(r.origKey);
            else curVals[r.origKey] = v;
        }
        {
            std::lock_guard<std::mutex> lock(g_mu);
            g_entries.clear();
            for (const auto& kv : curVals) g_entries.emplace_back(kv.first, kv.second);
        }
    }
}

void __stdcall RenderTranslatorPage() {
    try {
        auto& smf = *g_curFw;  // 由哪个框架的菜单触发绘制，就用哪个框架的 ig* 导出（ImGui 上下文各自独立）
        static bool s_uiInitDone = false;
        const bool wantSync = g_uiNeedSync.exchange(false);
        if (!s_uiInitDone || wantSync) {
            std::wstring curDictPath;
            {
                std::lock_guard<std::mutex> lock(g_mu);
                curDictPath = g_dictFilePath.empty() ? (g_outDir + L"\\" + kDictFileName) : g_dictFilePath;
            }
            if (!s_uiInitDone || GetFileStamp(curDictPath) != g_syncedDictStamp) {
                if (SyncUiRowsFromDisk(true)) s_uiInitDone = true;
                else g_uiNeedSync.store(true);  // 文件正被外部编辑导致解析失败时，下一帧重试
            } else {
                s_uiInitDone = true;
            }
        }

        size_t nTotal = g_uiRows.size();
        size_t nDone = 0, nDirty = 0;
        for (const auto& r : g_uiRows) {
            if (!r.value.empty()) ++nDone;
            if (r.IsDirty()) ++nDirty;
        }
        const size_t nTodo = (nTotal >= nDone) ? (nTotal - nDone) : 0;

        // ---------------- 语言下拉框（仿 LongLegSeatedFix：实时切换并写回 ini） ----------------
        {
            int cur = 0;
            for (int i = 0; i < kLangComboCount; ++i) {
                if (g_langSetting == kLangComboCodes[i]) { cur = i; break; }
            }
            const std::string cbLabel = std::string(T().langLabel) + "##smtt_lang_combo";
            smf.SetNextItemWidth(240.0f);
            if (smf.ComboStrArr(cbLabel.c_str(), &cur, kLangComboNames, kLangComboCount, 12)) {
                if (cur >= 0 && cur < kLangComboCount) SetLanguageSetting(kLangComboCodes[cur]);
            }
        }

        // ---------------- 顶部仪表盘 ----------------
        smf.SeparatorText(T().overview);
        {
            smf.TextUnformatted((std::string(T().stTotal) + std::to_string(nTotal) + "   ").c_str(), nullptr);
            smf.SameLine(0.0f, 0.0f);
            {
                ScopedColor c(smf, kColGreen);
                smf.TextUnformatted((std::string(T().stDone) + std::to_string(nDone) + "   ").c_str(), nullptr);
            }
            smf.SameLine(0.0f, 0.0f);
            {
                ScopedColor c(smf, nTodo > 0 ? kColAmber : kColMuted);
                smf.TextUnformatted((std::string(T().stTodo) + std::to_string(nTodo) + "   ").c_str(), nullptr);
            }
            smf.SameLine(0.0f, 0.0f);
            {
                ScopedColor c(smf, nDirty > 0 ? kColBlue : kColMuted);
                smf.TextUnformatted((std::string(T().stDirty) + std::to_string(nDirty)).c_str(), nullptr);
            }
        }
        {
            const float frac = (nTotal > 0) ? static_cast<float>(nDone) / static_cast<float>(nTotal) : 1.0f;
            const int pct = (nTotal > 0) ? static_cast<int>(frac * 100.0f + 0.5f) : 100;
            const std::string overlay = std::to_string(nDone) + " / " + std::to_string(nTotal) + "  (" + std::to_string(pct) + "%)";
            smf.ProgressBar(frac, ImVec2{420.0f, 0.0f}, overlay.c_str());
        }

        // ---------------- 操作工具栏 ----------------
        smf.SeparatorText(T().actions);
        bool isCollecting = false;
        {
            std::lock_guard<std::mutex> lock(g_mu);
            isCollecting = g_collecting;
        }

        const std::string applyLabel = FillTmpl(T().applyBtn, {std::to_string(nDirty)}) + "##smtt_btn_apply";
        if (smf.Button(applyLabel.c_str(), ImVec2{0.0f, 0.0f})) {
            std::map<std::string, std::string> toSave;
            size_t okCnt = 0, failCnt = 0;
            for (auto& r : g_uiRows) {
                if (!r.IsDirty()) continue;
                if (ApplyRowModel(r, std::string(r.buf), toSave)) ++okCnt; else ++failCnt;
            }
            FlushUpdatesToDisk(toSave);
            const MsgId batchId = (failCnt > 0) ? MsgId::BatchPartial : MsgId::BatchOk;
            if (g_bannerError) AppendBanner(batchId, (int)okCnt, (int)failCnt);
            else SetBanner(batchId, (int)okCnt, (int)failCnt);
        }
        smf.SameLine(0.0f, -1.0f);
        const std::string scanLabel = std::string(T().scanBtn) + "##smtt_btn_scan";
        if (smf.Button(scanLabel.c_str(), ImVec2{0.0f, 0.0f})) {
            if (isCollecting) {
                SetBanner(MsgId::BannerScanBusy);
            } else if (StartCollector(true)) {
                SetBanner(MsgId::BannerScanStart);
            } else {
                SetBanner(MsgId::BannerScanFail);
            }
        }

        const std::string resetLabel = std::string(T().resetBtn) + "##smtt_btn_reset";
        if (smf.Button(resetLabel.c_str(), ImVec2{0.0f, 0.0f})) {
            std::map<std::string, std::string> toSave;
            size_t resetCnt = 0;
            for (auto& r : g_uiRows) {
                if (r.value.empty() && !r.IsDirty() && r.currentPath == r.origKey) continue;
                if (ApplyRowModel(r, std::string(), toSave)) ++resetCnt;
            }
            FlushUpdatesToDisk(toSave);
            if (!g_bannerError) {
                SetBanner(MsgId::ResetDone, (int)resetCnt);
            }
        }
        smf.SameLine(0.0f, -1.0f);
        const std::string reloadLabel = std::string(T().reloadBtn) + "##smtt_btn_reload";
        if (smf.Button(reloadLabel.c_str(), ImVec2{0.0f, 0.0f})) {
            if (LoadDictionary()) {
                RevertRemovedTranslations();
                ApplyOnce();
                SyncUiRowsFromDisk(false);
                SetBanner(MsgId::BannerReloadOk);
            } else {
                SetBanner(MsgId::BannerReloadFail);
            }
        }
        smf.SameLine(0.0f, -1.0f);
        {
            ScopedColor c(smf, isCollecting ? kColBlue : kColMuted);
            smf.TextUnformatted(isCollecting ? T().scanningSuffix : "", nullptr);
        }

        if (g_bannerId != MsgId::None) {
            std::string bannerText = RenderMsg(g_bannerId, g_bannerP);
            if (g_bannerTailId != MsgId::None) {
                const std::string tail = RenderMsg(g_bannerTailId, g_bannerTailP);
                if (!tail.empty()) bannerText += " " + tail;
            }
            if (!bannerText.empty()) {
                ScopedColor c(smf, g_bannerError ? kColRed : kColGreen);
                smf.TextUnformatted(bannerText.c_str(), nullptr);
            }
        }

        // ---------------- 过滤 + 标签页 ----------------
        smf.SeparatorText(T().listHeader);
        smf.SetNextItemWidth(360.0f);
        smf.InputTextWithHint("##smtt_filter", T().filterHint, g_filterBuf, sizeof(g_filterBuf), 0, nullptr, nullptr);

        const std::string filterLower = LowerAscii(g_filterBuf);

        auto renderRows = [&](int mode) {
            size_t shown = 0;
            for (size_t i = 0; i < g_uiRows.size(); ++i) {
                auto& r = g_uiRows[i];
                if (mode == 0 && !r.value.empty()) continue;
                if (mode == 1 && r.value.empty()) continue;
                if (!filterLower.empty() &&
                    LowerAscii(r.origKey).find(filterLower) == std::string::npos &&
                    LowerAscii(r.buf).find(filterLower) == std::string::npos) {
                    continue;
                }
                ++shown;

                {
                    const char* badge = r.IsDirty() ? T().badgeDirty : (r.value.empty() ? T().badgeTodo : T().badgeDone);
                    std::uint32_t col = r.IsDirty() ? kColBlue : (r.value.empty() ? kColAmber : kColGreen);
                    ScopedColor c(smf, col);
                    smf.TextUnformatted(badge, nullptr);
                }
                smf.SameLine(0.0f, 0.0f);
                {
                    ScopedColor c(smf, kColMuted);
                    smf.TextUnformatted((std::string(T().origPrefix) + r.origKey).c_str(), nullptr);
                }

                smf.SetNextItemWidth(380.0f);
                const std::string label = "##smtt_val_" + std::to_string(i);
                const bool enterPressed = smf.InputTextWithHint(
                    label.c_str(), T().inputHint, r.buf, sizeof(r.buf),
                    kInputFlagEnterReturnsTrue, nullptr, nullptr);
                const bool focusLostAfterEdit = smf.IsItemDeactivatedAfterEdit();

                smf.SameLine(0.0f, -1.0f);
                if (smf.SmallButton((std::string(T().rowApply) + "##smtt_row_apply_" + std::to_string(i)).c_str())) {
                    if (r.IsDirty()) {
                        std::map<std::string, std::string> toSave;
                        if (ApplyRowModel(r, std::string(r.buf), toSave)) FlushUpdatesToDisk(toSave);
                        else { SetBanner(MsgId::RowNotApplied); }
                    } else {
                        r.msgId = MsgId::NoDirty; r.msgArg.clear();
                        r.messageIsError = false;
                    }
                }
                smf.SameLine(0.0f, -1.0f);
                if (smf.SmallButton((std::string(T().rowClear) + "##smtt_row_clear_" + std::to_string(i)).c_str())) {
                    std::map<std::string, std::string> toSave;
                    if (ApplyRowModel(r, std::string(), toSave)) FlushUpdatesToDisk(toSave);
                }

                if (enterPressed || focusLostAfterEdit) {
                    if (r.IsDirty()) {
                        std::map<std::string, std::string> toSave;
                        if (ApplyRowModel(r, std::string(r.buf), toSave)) FlushUpdatesToDisk(toSave);
                        else { SetBanner(MsgId::BannerRowFail); }
                    }
                }

                if (r.msgId != MsgId::None) {
                    const std::string& msgArg = (r.msgId == MsgId::ActivePath) ? r.currentPath : r.msgArg;
                    const std::string rowMsg = RenderMsg(r.msgId, MsgParam{0, 0, 0, msgArg});
                    if (!rowMsg.empty()) {
                        smf.SameLine(0.0f, 12.0f);
                        ScopedColor c(smf, r.messageIsError ? kColRed : kColMuted);
                        smf.TextUnformatted(rowMsg.c_str(), nullptr);
                    }
                }
                smf.Separator();
            }
            if (shown == 0) {
                if (mode == 0) {
                    ScopedColor c(smf, g_uiRows.empty() ? kColMuted : kColGreen);
                    smf.TextUnformatted(g_uiRows.empty() ? T().emptyDict : T().noTodo, nullptr);
                } else {
                    ScopedColor c(smf, kColMuted);
                    smf.TextUnformatted(g_uiRows.empty() ? T().emptyDict : T().emptyCategory, nullptr);
                }
            }
        };

        if (smf.BeginTabBar("##smtt_tabbar", 0)) {
            const std::string t1 = std::string(T().tabTodo) + " (" + std::to_string(nTodo) + ")##smtt_tab_todo";
            if (smf.BeginTabItem(t1.c_str(), nullptr, 0)) { renderRows(0); smf.EndTabItem(); }

            const std::string t2 = std::string(T().tabDone) + " (" + std::to_string(nDone) + ")##smtt_tab_done";
            if (smf.BeginTabItem(t2.c_str(), nullptr, 0)) { renderRows(1); smf.EndTabItem(); }

            const std::string t3 = std::string(T().tabAll) + " (" + std::to_string(nTotal) + ")##smtt_tab_all";
            if (smf.BeginTabItem(t3.c_str(), nullptr, 0)) { renderRows(2); smf.EndTabItem(); }

            smf.EndTabBar();
        }
    } catch (...) {
        // 异常绝不抛出 ImGui/SMF 渲染循环；记录一次日志便于排查空白页问题
        Log("[error] RenderTranslatorPage 捕获到异常，本帧绘制已中止");
    }
}

// 两个框架并存时，同一编辑页注册进两个菜单；回调入口先切换当前框架，
// 绘制调用（ig* 导出与 ImGui 上下文）才能落到真正调用本回调的那一方。
void __stdcall RenderTranslatorPagePrimary() {
    g_curFw = &g_smf;
    RenderTranslatorPage();
}
void __stdcall RenderTranslatorPageAlt() {
    g_curFw = &g_smfAlt;
    RenderTranslatorPage();
}

// ---------------------------------------------------------------- 接入
// 解析一个框架模块的核心导出；导出齐全返回 true（不齐则复位并跳过该框架）
bool AttachOneFramework(SmfApi& fw, HMODULE mod, const char* label) {
    if (!mod) return false;
    fw.module = mod;  // 必须先设置模块句柄：Ready() 以 module 非空为前提
    fw.RenameSection = reinterpret_cast<decltype(fw.RenameSection)>(GetProcAddress(mod, "RenameSection"));
    fw.GetSectionFlags = reinterpret_cast<decltype(fw.GetSectionFlags)>(GetProcAddress(mod, "GetSectionFlags"));
    fw.RegisterEventPriority = reinterpret_cast<decltype(fw.RegisterEventPriority)>(GetProcAddress(mod, "RegisterEventPriority"));
    fw.GetMenuFrameworkVersion = reinterpret_cast<decltype(fw.GetMenuFrameworkVersion)>(GetProcAddress(mod, "GetMenuFrameworkVersion"));
    if (!fw.Ready()) {
        Log("[warn] %s 模块已加载但核心导出不全（需要 RenameSection / GetSectionFlags / RegisterEventPriority），跳过", label);
        fw = SmfApi{};
        return false;
    }
    Log("[info] 已接入 %s %.2f", label, fw.GetMenuFrameworkVersion ? fw.GetMenuFrameworkVersion() : 0.0f);
    return true;
}

// 在一个框架内注册 kOpenMenu 事件与菜单内实时编辑页（界面 ig* 导出按需解析）
void AttachFrameworkUi(SmfApi& fw, void(__stdcall* ev)(int), void(__stdcall* renderer)(), const char* label) {
    fw.RegisterEventPriority(ev, -100.0f);
    fw.AddSectionItem = reinterpret_cast<decltype(fw.AddSectionItem)>(GetProcAddress(fw.module, "AddSectionItem"));
    fw.TextUnformatted = reinterpret_cast<decltype(fw.TextUnformatted)>(GetProcAddress(fw.module, "igTextUnformatted"));
    fw.Button = reinterpret_cast<decltype(fw.Button)>(GetProcAddress(fw.module, "igButton"));
    fw.InputTextWithHint = reinterpret_cast<decltype(fw.InputTextWithHint)>(GetProcAddress(fw.module, "igInputTextWithHint"));
    fw.SameLine = reinterpret_cast<decltype(fw.SameLine)>(GetProcAddress(fw.module, "igSameLine"));
    fw.Separator = reinterpret_cast<decltype(fw.Separator)>(GetProcAddress(fw.module, "igSeparator"));
    fw.SetNextItemWidth = reinterpret_cast<decltype(fw.SetNextItemWidth)>(GetProcAddress(fw.module, "igSetNextItemWidth"));
    fw.IsItemDeactivatedAfterEdit = reinterpret_cast<decltype(fw.IsItemDeactivatedAfterEdit)>(GetProcAddress(fw.module, "igIsItemDeactivatedAfterEdit"));
    fw.PushStyleColorU32 = reinterpret_cast<decltype(fw.PushStyleColorU32)>(GetProcAddress(fw.module, "igPushStyleColor_U32"));
    fw.PopStyleColor = reinterpret_cast<decltype(fw.PopStyleColor)>(GetProcAddress(fw.module, "igPopStyleColor"));
    fw.ProgressBar = reinterpret_cast<decltype(fw.ProgressBar)>(GetProcAddress(fw.module, "igProgressBar"));
    fw.SeparatorText = reinterpret_cast<decltype(fw.SeparatorText)>(GetProcAddress(fw.module, "igSeparatorText"));
    fw.SmallButton = reinterpret_cast<decltype(fw.SmallButton)>(GetProcAddress(fw.module, "igSmallButton"));
    fw.BeginTabBar = reinterpret_cast<decltype(fw.BeginTabBar)>(GetProcAddress(fw.module, "igBeginTabBar"));
    fw.BeginTabItem = reinterpret_cast<decltype(fw.BeginTabItem)>(GetProcAddress(fw.module, "igBeginTabItem"));
    fw.EndTabItem = reinterpret_cast<decltype(fw.EndTabItem)>(GetProcAddress(fw.module, "igEndTabItem"));
    fw.EndTabBar = reinterpret_cast<decltype(fw.EndTabBar)>(GetProcAddress(fw.module, "igEndTabBar"));
    fw.ComboStrArr = reinterpret_cast<decltype(fw.ComboStrArr)>(GetProcAddress(fw.module, "igCombo_Str_arr"));
    if (fw.UiReady()) {
        fw.AddSectionItem(kPageSectionName, renderer);
        Log("[info] 已在 %s 注册菜单内实时编辑页：%s", label, kPageSectionName);
    } else {
        Log("[warn] %s 缺少部分界面导出，该菜单内实时编辑页未启用（JSON 词典与自动翻译功能不受影响）", label);
    }
}

void AttachToSmf() {
    // 框架识别顺序与 AMF 兼容 mod 的官方头文件一致：AMF（MO2 前缀名 / 本名）优先，其次 SMF 本体。
    // 两个框架并存时同时接入：AMF 感知的 mod（如 Auto Draw）注册进 AMF，
    // 只认 SKSEMenuFramework 的 mod（如 Attack Trails）注册进 SMF，两个注册表各自都能翻译。
    HMODULE amf = GetModuleHandleW(L"!ApocryphaMenuFramework");
    if (!amf) amf = GetModuleHandleW(L"ApocryphaMenuFramework");
    HMODULE smf = GetModuleHandleW(L"SKSEMenuFramework.dll");
    if (!smf) smf = GetModuleHandleW(L"SKSEMenuFramework");

    bool ok1 = false, ok2 = false;
    const char* label1 = nullptr;
    const char* label2 = nullptr;
    if (amf && smf && amf != smf) {
        ok1 = AttachOneFramework(g_smf, amf, "Apocrypha Menu Framework");
        label1 = "Apocrypha Menu Framework";
        ok2 = AttachOneFramework(g_smfAlt, smf, "SKSE Menu Framework");
        label2 = "SKSE Menu Framework";
    } else if (amf) {
        ok1 = AttachOneFramework(g_smf, amf, "Apocrypha Menu Framework");
        label1 = "Apocrypha Menu Framework";
    } else {
        ok1 = AttachOneFramework(g_smf, smf, "SKSE Menu Framework");
        label1 = "SKSE Menu Framework";
    }
    if (!ok1 && !ok2) {
        if (!amf && !smf) Log("[error] 未找到 SKSEMenuFramework.dll / ApocryphaMenuFramework.dll（需要 SMF 3.x 或 AMF 2.x 及以上）");
        else Log("[error] 菜单框架核心导出不全，本次不翻译");
        return;
    }
    LoadDictionary();
    if (ok1) AttachFrameworkUi(g_smf, &OnSmfEvent, &RenderTranslatorPagePrimary, label1);
    if (ok2) AttachFrameworkUi(g_smfAlt, &OnSmfEvent, &RenderTranslatorPageAlt, label2);
}

void OnSkseMessage(SKSE::MessagingInterface::Message* msg) {
    if (!msg || msg->type != SKSE::MessagingInterface::kDataLoaded) return;
    try {
        AttachToSmf();
    } catch (...) {
        Log("[error] 接入 SKSE Menu Framework 时发生异常");
    }
}

}  // namespace

// SKSEPluginInfo 同时导出 SKSEPlugin_Version（848B PluginDeclaration，含版本无关声明）
// 与旧式 SKSEPlugin_Query（供 SKSE 2.0.x 等旧加载器识别）。
// 本插件不使用任何游戏结构 / 硬编码地址 / REL 地址库查找，声明为结构独立 + 签名级版本无关（vi=2），
// 避免声明 AddressLibrary(vi=1) 导致 SKSE 在 AL 库文件缺失时以 "address library needs to be updated" 拒载；
// 最低 SKSE 版本不设限（兼容 2.0.20）。
using namespace std::literals;
SKSEPluginInfo(
    .Version = REL::Version{ SKMT_VER_MAJOR, SKMT_VER_MINOR, SKMT_VER_PATCH, SKMT_VER_BUILD },
    .Name = "SKSEMenuTitleTranslate"sv,
    .Author = "QINHEQWE"sv,
    .SupportEmail = ""sv,
    .StructCompatibility = SKSE::StructCompatibility::Independent,
    .RuntimeCompatibility = SKSE::VersionIndependence::SignatureScanning,
    .MinimumSKSEVersion = REL::Version{ 0, 0, 0, 0 }
)

extern "C" __declspec(dllexport) bool SKSEPlugin_Load(const SKSE::LoadInterface* skse) {
    try {
        if (!skse || skse->IsEditor()) return false;
        // 关闭 NG 自带的 spdlog 文件日志（.log=false），继续使用插件自己的 UTF-8 日志，避免多写一份文件。
        SKSE::Init(skse, SKSE::InitInfo{ .log = false });
        g_dir = GetOwnDir();
        g_outDir = ResolveOutputDir(g_dir);
        TryTruncateLog(g_outDir);  // 只清理实际使用的输出目录，不再往 Overwrite 写空文件
        LoadLanguageFromIni();
        Log("[info] SKSEMenuTitleTranslate %s loaded (ui sLanguage=%s, activeIdx=%d)", kPluginVersionText, g_langSetting.c_str(), g_activeLangIdx.load());
        Log("[info] CommonLibSSE-NG entry: runtime=0x%08X skse=0x%08X handle=%u", skse->RuntimeVersion().pack(), skse->SKSEVersion(), SKSE::GetPluginHandle());
        Log("[info] 输出目录：%s（%s）", WideToUtf8(g_outDir).c_str(), g_outputDirOverridden ? "ini OutputDir 指定" : (g_outDir == g_dir ? "插件目录，MO2 下可能重定向到 Overwrite" : "插件所在真实目录"));
        const auto* messaging = SKSE::GetMessagingInterface();
        if (!messaging) { Log("[error] 无法取得 SKSE Messaging 接口"); return false; }
        if (!messaging->RegisterListener("SKSE", &OnSkseMessage)) {
            Log("[error] SKSE RegisterListener 失败，本插件无法接收 DataLoaded 消息，已退出");
            return false;
        }
        return true;
    } catch (...) {
        return false;  // 不让异常穿过 DLL 边界
    }
}
