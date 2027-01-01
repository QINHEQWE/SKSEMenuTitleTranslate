// SKSEMenuTitleTranslate - 在外部把 SKSE Menu Framework 的分区标题翻译成其他语言。
// 原理：读取 JSON 词典，通过 SMF 3.x 官方导出 RenameSection 改名，不改任何原 DLL。
// 构建：见同目录 build.bat（MSVC x64，无第三方依赖）。

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr const char* kPluginVersionText = "1.8";
constexpr const wchar_t* kLogFileName = L"SKSEMenuTitleTranslate.log";
constexpr const wchar_t* kDictFileName = L"SKSEMenuTitleTranslate.json";
constexpr const wchar_t* kLegacyDictFileName = L"SMFTitleTranslate.json";  // 兼容 v1.6 及更早版本的词典名
constexpr const wchar_t* kMissingFileName = L"SKSEMenuTitleTranslate_missing.json";  // 仅当词典无法安全写回时的兜底清单
constexpr const wchar_t* kIniFileName = L"SKSEMenuTitleTranslate.ini";

// ---------------------------------------------------------------- SKSE ABI
using UInt32 = std::uint32_t;
using PluginHandle = UInt32;

enum : UInt32 { kInterface_Messaging = 5 };

struct SKSEInterface {
    UInt32 skseVersion;
    UInt32 runtimeVersion;
    UInt32 editorVersion;
    UInt32 isEditor;
    void* (*QueryInterface)(UInt32 id);
    PluginHandle (*GetPluginHandle)(void);
    UInt32 (*GetReleaseIndex)(void);
    const void* (*GetPluginInfo)(const char* name);
};

struct SKSEMessagingInterface {
    struct Message {
        const char* sender;
        UInt32 type;
        UInt32 dataLen;
        void* data;
    };
    using EventCallback = void (*)(Message* msg);
    enum : UInt32 {
        kMessage_PostLoad = 0,
        kMessage_PostPostLoad,
        kMessage_PreLoadGame,
        kMessage_PostLoadGame,
        kMessage_SaveGame,
        kMessage_DeleteGame,
        kMessage_InputLoaded,
        kMessage_NewGame,
        kMessage_DataLoaded
    };
    UInt32 interfaceVersion;
    bool (*RegisterListener)(PluginHandle listener, const char* sender, EventCallback handler);
    bool (*Dispatch)(PluginHandle sender, UInt32 messageType, void* data, UInt32 dataLen, const char* receiver);
    void* (*GetEventDispatcher)(UInt32 dispatcherId);
};

struct SKSEPluginVersionData {
    enum { kVersion = 1 };
    enum : UInt32 {
        kVersionIndependent_AddressLibraryPostAE = 1u << 0,
        kVersionIndependent_Signatures = 1u << 1,
        kVersionIndependent_StructsPost629 = 1u << 2,
    };
    enum : UInt32 {
        kVersionIndependentEx_NoStructUse = 1u << 0,
    };

    UInt32 dataVersion;
    UInt32 pluginVersion;
    char name[256];
    char author[256];
    char supportEmail[252];
    UInt32 versionIndependenceEx;
    UInt32 versionIndependence;
    UInt32 compatibleVersions[16];
    UInt32 seVersionRequired;
};

static_assert(sizeof(SKSEPluginVersionData) == 848);
static_assert(offsetof(SKSEPluginVersionData, versionIndependenceEx) == 772);
static_assert(offsetof(SKSEPluginVersionData, versionIndependence) == 776);
static_assert(offsetof(SKSEPluginVersionData, compatibleVersions) == 780);
static_assert(offsetof(SKSEPluginVersionData, seVersionRequired) == 844);

// ---------------------------------------------------------------- SMF ABI（3.x 导出）
struct SmfApi {
    HMODULE module = nullptr;
    bool (*RenameSection)(const char* path, const char* newName) = nullptr;
    bool (*GetSectionFlags)(const char* path, std::uint32_t* out) = nullptr;
    std::int64_t (*RegisterEventPriority)(void(__stdcall* cb)(int), float priority) = nullptr;
    float (*GetMenuFrameworkVersion)() = nullptr;
    bool Ready() const { return module && RenameSection && GetSectionFlags && RegisterEventPriority; }
};

constexpr int kSmfEventOpenMenu = 1;

// ---------------------------------------------------------------- 状态
SmfApi g_smf;
std::wstring g_dir;      // 插件虚拟目录（MO2 下写这里会落 Overwrite）
std::wstring g_outDir;   // 实际输出目录：默认解析为 mod 的真实目录；失败时退回 g_dir
std::wstring g_dictFilePath;  // 本次实际使用的词典文件完整路径（新建或已存在）

std::mutex g_mu;
bool g_dictLoaded = false;
std::vector<std::pair<std::string, std::string>> g_entries;  // 原文 -> 译文
std::set<std::string> g_applied;   // 已确认生效（或无需处理）的原文
std::set<std::string> g_warned;    // 已记过日志的问题键（避免刷屏）
bool g_collectStarted = false;

void Log(const char* fmt, ...) {
    if (g_dir.empty()) return;
    // 注意：不能把 FILE* 以 ccs=UTF-8（Unicode 文本）方式打开再 vfprintf —— 本机 UCRT + 静态 CRT 下会触发
    // FAST_FAIL_STACK_COOKIE_CHECK_FAILURE（0xC0000409, BEX64）直接崩游戏。这里先 vsnprintf 到普通缓冲，
    // 再以二进制追加写字节（源文件与 /utf-8 编译保证 fmt 与参数都是 UTF-8）。
    char buf[1024];
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    if (n <= 0) return;
    if (n > static_cast<int>(sizeof(buf)) - 1) n = static_cast<int>(sizeof(buf)) - 1;
    std::wstring path = g_outDir + L"\\" + kLogFileName;
    FILE* f = nullptr;
    if (_wfopen_s(&f, path.c_str(), L"ab") != 0 || !f) {
        if (g_outDir == g_dir) return;
        path = g_dir + L"\\" + kLogFileName;
        if (_wfopen_s(&f, path.c_str(), L"ab") != 0 || !f) return;
    }
    fwrite(buf, 1, static_cast<size_t>(n), f);
    fwrite("\r\n", 1, 2, f);
    fclose(f);
}

std::wstring DirOfModule(HMODULE mod) {
    wchar_t buf[MAX_PATH] = {};
    DWORD n = GetModuleFileNameW(mod, buf, MAX_PATH);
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
    fclose(f);
    return true;
}

// 原子写入：先写 .tmp 再 MoveFileEx 替换；若临时文件方式失败则直接覆盖写
bool WriteFileStringAtomic(const std::wstring& path, const std::string& data) {
    const std::wstring tmp = path + L".tmp";
    FILE* f = nullptr;
    if (_wfopen_s(&f, tmp.c_str(), L"wb") == 0 && f) {
        const size_t w = fwrite(data.data(), 1, data.size(), f);
        fclose(f);
        if (w == data.size() && MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            return true;
        }
        DeleteFileW(tmp.c_str());
    }
    if (_wfopen_s(&f, path.c_str(), L"wb") != 0 || !f) return false;
    const size_t w = fwrite(data.data(), 1, data.size(), f);
    fclose(f);
    return w == data.size();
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
    const std::wstring pNew = g_dir + L"\\" + kDictFileName;
    if (FileExistsW(pNew)) return pNew;
    const std::wstring pOld = g_dir + L"\\" + kLegacyDictFileName;
    if (FileExistsW(pOld)) { isLegacy = true; return pOld; }
    exists = false;
    isLegacy = false;
    return g_outDir + L"\\" + kDictFileName;  // 写到 mod 真实目录，避免落 Overwrite
}

std::wstring RealDirOfFile(const std::wstring& file);

bool LoadDictionary() {
    bool exists = false, legacy = false;
    std::wstring path = PickExistingOrNewDictPath(exists, legacy);
    std::string src;
    if (!exists) {
        // 首次运行：自动创建空词典 {}，用户只需填写/追加，无需手动新建文件
        src = "{}\r\n";
        if (!WriteFileStringAtomic(path, src)) {
            path = g_dir + L"\\" + kDictFileName;  // 真实目录不可写时退回插件目录（MO2 下即 Overwrite）
            WriteFileStringAtomic(path, src);
        }
        Log("[info] 未找到词典文件，已自动创建空词典: %s", WideToUtf8(path).c_str());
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
    std::vector<std::pair<std::string, std::string>> raw;
    std::string err;
    if (!ParseDict(src, raw, err)) {
        Log("[error] 词典解析失败（%s），本次不翻译；请检查 JSON 格式", err.c_str());
        return false;
    }
    // trim + 去重（同一键后者覆盖前者）+ 丢弃空值（空值视为"待填写/保留英文"）
    std::map<std::string, std::string> dedup;
    for (auto& [k0, v0] : raw) {
        std::string k = Trim(k0);
        std::string v = Trim(v0);
        if (k.empty() || v.empty()) continue;
        dedup[k] = v;
    }
    std::vector<std::pair<std::string, std::string>> entries(dedup.begin(), dedup.end());
    const size_t count = entries.size();
    {
        std::lock_guard<std::mutex> lock(g_mu);
        g_entries = std::move(entries);
        g_dictFilePath = path;
        g_dictLoaded = true;
    }
    if (legacy) Log("[info] 正在使用旧文件名 SMFTitleTranslate.json（建议改名为 SKSEMenuTitleTranslate.json）");
    Log("[info] 词典已载入，有效译文 %zu 条（值为空的条目不会改名，填入译文重启后生效）", count);
    return true;
}

// ---------------------------------------------------------------- 应用翻译
std::string MakeTargetPath(const std::string& origPath, const std::string& newLeaf) {
    const auto pos = origPath.find_last_of('/');
    if (pos == std::string::npos) return newLeaf;
    return origPath.substr(0, pos + 1) + newLeaf;
}

bool WarnOnce(const std::string& key) {
    std::lock_guard<std::mutex> lock(g_mu);
    return g_warned.insert(key).second;
}

void ApplyOnce() {
    if (!g_smf.Ready() || !g_dictLoaded) return;
    std::vector<std::pair<std::string, std::string>> snapshot;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        snapshot = g_entries;
    }
    for (const auto& [orig, trans] : snapshot) {
        if (orig == trans) continue;
        if (trans.find('/') != std::string::npos) {
            if (WarnOnce("slash:" + orig)) Log("[warn] 译文含 '/'，SMF 不允许作为名称，已跳过: %s -> %s", orig.c_str(), trans.c_str());
            continue;
        }
        bool applied = false;
        {
            std::lock_guard<std::mutex> lock(g_mu);
            applied = g_applied.count(orig) != 0;
        }
        const std::string target = MakeTargetPath(orig, trans);
        std::uint32_t flags = 0;
        const bool origExists = g_smf.GetSectionFlags(orig.c_str(), &flags);
        if (applied && !origExists) continue;  // 正常状态：已改好且原节点不存在

        if (!origExists) {
            // 走到这里只可能是尚未成功排队过（applied 且原节点已消失的已在上面 continue）。
            // 不允许凭“目标名存在”把未验证过的键标记为完成，避免掩盖拼错的键名。
            if (g_smf.GetSectionFlags(target.c_str(), &flags)) {
                if (WarnOnce("tgt:" + orig)) {
                    Log("[miss] 未找到原文，且目标译名已存在（可能键名有误或译名冲突）: %s -> %s", orig.c_str(), trans.c_str());
                }
            } else if (WarnOnce("nf:" + orig)) {
                Log("[miss] 未找到分区（可能尚未注册或键名有误）: %s", orig.c_str());
            }
            continue;
        }

        // 原节点还在：若目标名已被别的分区占用则无法改名
        if (g_smf.GetSectionFlags(target.c_str(), &flags)) {
            if (WarnOnce("dup:" + orig)) Log("[warn] 译名与已有分区重名，已跳过: %s -> %s", orig.c_str(), trans.c_str());
            continue;
        }
        if (g_smf.RenameSection(orig.c_str(), trans.c_str())) {
            std::lock_guard<std::mutex> lock(g_mu);
            g_applied.insert(orig);
            Log("[ok] %s -> %s%s", orig.c_str(), trans.c_str(), applied ? " (重新应用)" : "");
        } else if (WarnOnce("fail:" + orig)) {
            Log("[warn] 改名请求被 SMF 拒绝: %s -> %s", orig.c_str(), trans.c_str());
        }
    }
}

void StartCollectorOnce();

void __stdcall OnSmfEvent(int type) {
    if (type != kSmfEventOpenMenu) return;
    try {
        ApplyOnce();
        StartCollectorOnce();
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
    std::vector<unsigned char> bytes;
    if (!ReadWholeFile(iniPath, bytes)) return {};
    std::string s(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    if (s.size() >= 3 && static_cast<unsigned char>(s[0]) == 0xEF && static_cast<unsigned char>(s[1]) == 0xBB &&
        static_cast<unsigned char>(s[2]) == 0xBF) {
        s.erase(0, 3);
    }
    size_t pos = 0;
    while (pos < s.size()) {
        const size_t eol = s.find_first_of("\r\n", pos);
        std::string line = s.substr(pos, eol == std::string::npos ? std::string::npos : eol - pos);
        pos = (eol == std::string::npos) ? s.size() : eol + 1;
        line = Trim(line);
        if (line.empty() || line[0] == ';' || line[0] == '#' || line[0] == '[') continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = Trim(line.substr(0, eq));
        if (_stricmp(key.c_str(), "OutputDir") != 0) continue;
        const std::string val = Trim(line.substr(eq + 1));
        if (val.empty()) return {};
        std::wstring w;
        // MB_ERR_INVALID_CHARS 可严格判定是否合法 UTF-8（仅长度探测会把非法字节静默替换而不报错）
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
    const std::wstring ini = dllDir + L"\\" + kIniFileName;
    if (GetFileAttributesW(ini.c_str()) != INVALID_FILE_ATTRIBUTES) {
        const std::wstring v = ReadIniOutputDir(ini);
        if (!v.empty() && DirExists(v)) return v;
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

void TryAddCandidate(const char* s, size_t len, std::set<std::string>& found, const std::set<std::string>& known) {
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t')) --len;
    while (len > 0 && (s[0] == ' ' || s[0] == '\t')) { ++s; --len; }
    if (len < 3 || len > 80) return;
    if (std::memchr(s, '/', len) != nullptr) return;  // 只收集顶层标题候选，不猜嵌套路径
    std::string cand(s, len);
    if (known.count(cand) || found.count(cand)) return;
    std::uint32_t flags = 0;
    if (g_smf.GetSectionFlags(cand.c_str(), &flags)) found.insert(std::move(cand));
}

void ScanBuffer(const unsigned char* p, size_t n, std::set<std::string>& found, const std::set<std::string>& known) {
    size_t i = 0;
    while (i < n) {
        if (p[i] < 0x20 || p[i] > 0x7E) { ++i; continue; }
        const size_t start = i;
        while (i < n && p[i] >= 0x20 && p[i] <= 0x7E) ++i;
        const size_t len = i - start;
        if (len >= 3 && len <= 80) TryAddCandidate(reinterpret_cast<const char*>(p + start), len, found, known);
    }
}

void CollectFromImage(const std::vector<unsigned char>& b, std::set<std::string>& found, const std::set<std::string>& known) {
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
        ScanBuffer(b.data() + rptr, sz, found, known);
    }
}

DWORD WINAPI CollectorThread(LPVOID) {
    try {
        std::set<std::string> known;
        {
            std::lock_guard<std::mutex> lock(g_mu);
            for (const auto& [k, v] : g_entries) known.insert(k);
        }
        std::set<std::string> found;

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
                CollectFromImage(bytes, found, known);
                ++files;
            }
        } while (FindNextFileW(hf, &fd));
        FindClose(hf);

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

void StartCollectorOnce() {
    bool start = false;
    {
        std::lock_guard<std::mutex> lock(g_mu);
        if (!g_collectStarted && g_dictLoaded) {
            g_collectStarted = true;
            start = true;
        }
    }
    if (!start) return;
    HANDLE h = CreateThread(nullptr, 0, CollectorThread, nullptr, 0, nullptr);
    if (h) CloseHandle(h);
}

// ---------------------------------------------------------------- 接入
void AttachToSmf() {
    g_smf.module = GetModuleHandleW(L"SKSEMenuFramework.dll");
    if (!g_smf.module) g_smf.module = GetModuleHandleW(L"SKSEMenuFramework");
    if (!g_smf.module) { Log("[error] 未找到 SKSEMenuFramework.dll"); return; }
    g_smf.RenameSection = reinterpret_cast<decltype(g_smf.RenameSection)>(GetProcAddress(g_smf.module, "RenameSection"));
    g_smf.GetSectionFlags = reinterpret_cast<decltype(g_smf.GetSectionFlags)>(GetProcAddress(g_smf.module, "GetSectionFlags"));
    g_smf.RegisterEventPriority = reinterpret_cast<decltype(g_smf.RegisterEventPriority)>(GetProcAddress(g_smf.module, "RegisterEventPriority"));
    g_smf.GetMenuFrameworkVersion = reinterpret_cast<decltype(g_smf.GetMenuFrameworkVersion)>(GetProcAddress(g_smf.module, "GetMenuFrameworkVersion"));
    if (!g_smf.Ready()) {
        Log("[error] SMF 导出不全（需要 RenameSection / GetSectionFlags / RegisterEventPriority，请使用 SMF 3.x），本次不翻译");
        return;
    }
    Log("[info] 已接入 SKSEMenuFramework %.2f", g_smf.GetMenuFrameworkVersion ? g_smf.GetMenuFrameworkVersion() : 0.0f);
    LoadDictionary();
    g_smf.RegisterEventPriority(OnSmfEvent, -100.0f);
}

void OnSkseMessage(SKSEMessagingInterface::Message* msg) {
    if (!msg || msg->type != SKSEMessagingInterface::kMessage_DataLoaded) return;
    try {
        AttachToSmf();
    } catch (...) {
        Log("[error] 接入 SKSE Menu Framework 时发生异常");
    }
}

}  // namespace

// SKSE 2.2.x 只加载带 SKSEPlugin_Version 的插件（没有该导出时日志会写 "no version data" 并跳过）。
// 本插件不使用任何游戏结构 / 硬编码地址，声明为版本无关（仅签名级、无结构依赖）。
extern "C" __declspec(dllexport) SKSEPluginVersionData SKSEPlugin_Version = {
    SKSEPluginVersionData::kVersion,
    0x00010800,
    "SKSEMenuTitleTranslate",
    "QINHEQWE",
    "",
    SKSEPluginVersionData::kVersionIndependentEx_NoStructUse,
    SKSEPluginVersionData::kVersionIndependent_Signatures,
    {0},
    0,
};

extern "C" __declspec(dllexport) bool SKSEPlugin_Load(const SKSEInterface* skse) {
    try {
        if (!skse) return false;
        g_dir = GetOwnDir();
        g_outDir = ResolveOutputDir(g_dir);
        TryTruncateLog(g_outDir);  // 只清理实际使用的输出目录，不再往 Overwrite 写空文件
        Log("[info] SKSEMenuTitleTranslate %s loaded", kPluginVersionText);
        Log("[info] 输出目录：%s", g_outDir == g_dir ? "插件目录（虚拟，MO2 下即 Overwrite）" : "插件所在真实目录");
        auto* messaging = static_cast<SKSEMessagingInterface*>(skse->QueryInterface(kInterface_Messaging));
        if (!messaging) { Log("[error] 无法取得 SKSE Messaging 接口"); return false; }
        if (!messaging->RegisterListener(skse->GetPluginHandle(), "SKSE", OnSkseMessage)) {
            Log("[error] SKSE RegisterListener 失败，本插件无法接收 DataLoaded 消息，已退出");
            return false;
        }
        return true;
    } catch (...) {
        return false;  // 不让异常穿过 DLL 边界
    }
}
