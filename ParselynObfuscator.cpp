#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <uxtheme.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <bcrypt.h>
#include <xmllite.h>
#include <shlwapi.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include <random>
#include <memory>
#include <cstdint>
#include <cwctype>
#include <iomanip>
#include <chrono>
#include <ctime>
#include <cwchar>
#include <cstdlib>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "xmllite.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "uxtheme.lib")

namespace fs = std::filesystem;

static HINSTANCE gInst{};
static HWND gMain{}, gProject{}, gParselyn{}, gPlan{}, gOutput{}, gStyle{}, gMinLen{}, gMaxLen{}, gExcludeClasses{}, gSkipPublic{}, gPreserveNamespaces{}, gExclusions{}, gProgress{}, gLog{}, gStatus{};
static HFONT gFont{}, gSmallFont{};
static fs::path gRunLogPath;
static const COLORREF BG = RGB(10, 16, 13), PANEL = RGB(17, 28, 22), PANEL2 = RGB(22, 38, 29), GREEN = RGB(45, 220, 115), TEXT = RGB(222, 239, 228), MUTED = RGB(137, 166, 148), BORDER = RGB(42, 83, 59);

struct FileRec { std::wstring rel, hash, full; };
struct SymbolRec { std::wstring id, name, kind, access, flags; };
struct OccRec { std::wstring rel, oldName, symbolId, full; uint64_t offset{}, length{}; };
struct Plan { bool complete = false; std::wstring language; std::vector<FileRec> files; std::vector<SymbolRec> symbols; std::vector<OccRec> occs; std::vector<std::wstring> reservedNames; };

static std::wstring Trim(std::wstring s) { while (!s.empty() && iswspace(s.front())) s.erase(s.begin()); while (!s.empty() && iswspace(s.back())) s.pop_back(); return s; }
static std::wstring Lower(std::wstring s) { std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return (wchar_t)towlower(c); }); return s; }
static std::wstring GetText(HWND h) { int n = GetWindowTextLengthW(h); std::wstring s((size_t)n + 1, L'\0'); GetWindowTextW(h, s.data(), n + 1); s.resize(n); return s; }
static void SetText(HWND h, const std::wstring& s) { SetWindowTextW(h, s.c_str()); }
static std::string WideToUtf8(const std::wstring& s);
static void Log(const std::wstring& s) { std::wstring line = s + L"\r\n"; if (gLog) { int n = GetWindowTextLengthW(gLog); SendMessageW(gLog, EM_SETSEL, n, n); SendMessageW(gLog, EM_REPLACESEL, FALSE, (LPARAM)line.c_str()); }if (!gRunLogPath.empty()) { std::ofstream f(gRunLogPath, std::ios::binary | std::ios::app); if (f) { std::string u = WideToUtf8(line); f.write(u.data(), (std::streamsize)u.size()); } } }
static HWND Add(HWND parent, const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id = 0) { HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | ((wcscmp(cls, L"STATIC") == 0) ? 0 : WS_TABSTOP) | style, x, y, w, h, parent, (HMENU)(INT_PTR)id, gInst, nullptr); if (c && gFont) SendMessageW(c, WM_SETFONT, (WPARAM)gFont, TRUE); if (c && (wcscmp(cls, L"BUTTON") == 0 || wcscmp(cls, L"EDIT") == 0 || wcscmp(cls, L"COMBOBOX") == 0)) SetWindowTheme(c, L"", L""); return c; }
static void Label(HWND p, const wchar_t* t, int x, int y, int w = 180) { HWND h = Add(p, L"STATIC", t, SS_LEFT, x, y, w, 22); if (h && gSmallFont)SendMessageW(h, WM_SETFONT, (WPARAM)gSmallFont, TRUE); }
static std::wstring BrowseFolder(HWND owner, const std::wstring& title) {
    IFileDialog* dialog = nullptr;
    HRESULT hr = CoCreateInstance(__uuidof(FileOpenDialog), nullptr, CLSCTX_INPROC_SERVER, __uuidof(IFileDialog), reinterpret_cast<void**>(&dialog));
    if (FAILED(hr) || !dialog)return {};
    DWORD options = 0; dialog->GetOptions(&options);
    dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    dialog->SetTitle(title.c_str());
    std::wstring result;
    if (SUCCEEDED(dialog->Show(owner))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dialog->GetResult(&item)) && item) { PWSTR path = nullptr; if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path)result = path; if (path)CoTaskMemFree(path); item->Release(); }
    }
    dialog->Release(); return result;
}
static std::wstring BrowseFile(HWND owner, const wchar_t* filter) { std::vector<wchar_t> file(32768, L'\0'); OPENFILENAMEW ofn{}; ofn.lStructSize = sizeof(ofn); ofn.hwndOwner = owner; ofn.lpstrFilter = filter; ofn.lpstrFile = file.data(); ofn.nMaxFile = (DWORD)file.size(); ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST; return GetOpenFileNameW(&ofn) ? std::wstring(file.data()) : L""; }
static std::wstring Utf8ToWide(const std::string& s) { if (s.empty())return {}; int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), (int)s.size(), nullptr, 0); if (!n)return {}; std::wstring w(n, L'\0'); MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n); return w; }
static std::string WideToUtf8(const std::wstring& s) { if (s.empty())return {}; int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0, nullptr, nullptr); std::string a(n, '\0'); WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), a.data(), n, nullptr, nullptr); return a; }
static int Hex(wchar_t c) { if (c >= L'0' && c <= L'9')return c - L'0'; if (c >= L'a' && c <= L'f')return c - L'a' + 10; if (c >= L'A' && c <= L'F')return c - L'A' + 10; return -1; }
static std::wstring Dec(const std::wstring& s) { std::string in = WideToUtf8(s), b; for (size_t i = 0; i < in.size(); ++i) { if (in[i] == '%' && i + 2 < in.size()) { int a = Hex((wchar_t)in[i + 1]), c = Hex((wchar_t)in[i + 2]); if (a >= 0 && c >= 0) { b.push_back((char)(a * 16 + c)); i += 2; continue; } } b.push_back(in[i]); } return Utf8ToWide(b); }
static std::vector<std::wstring> Split(const std::wstring& s) { std::vector<std::wstring> v; size_t p = 0; for (;;) { size_t q = s.find(L'\t', p); v.push_back(s.substr(p, q == s.npos ? s.size() - p : q - p)); if (q == s.npos)break; p = q + 1; }return v; }
static bool SafeRel(const std::wstring& r);
static std::wstring XmlAttr(IXmlReader* reader, const wchar_t* name) {
    if (FAILED(reader->MoveToAttributeByName(name, nullptr))) return {};
    const wchar_t* value = nullptr;
    UINT valueLength = 0;
    if (FAILED(reader->GetValue(&value, &valueLength))) {
        reader->MoveToElement();
        return {};
    }
    std::wstring result;
    if (value && valueLength) result.assign(value, valueLength);
    reader->MoveToElement();
    return result;
}
static bool XmlTrue(const std::wstring& value) { return Lower(value) == L"true" || value == L"1"; }
static bool MatchesSymbolToken(std::wstring token, const std::wstring& symbolName) {
    if (!token.empty() && token.front() == L'@') token.erase(token.begin());
    if (token.size() >= 2 && token.front() == L'[' && token.back() == L']') token = token.substr(1, token.size() - 2);
    return Lower(token) == Lower(symbolName);
}
static bool ReadPlan(const fs::path& p, Plan& out, std::wstring& err) {
    IStream* stream = nullptr;
    IXmlReader* reader = nullptr;
    HRESULT hr = SHCreateStreamOnFileEx(p.c_str(), STGM_READ | STGM_SHARE_DENY_WRITE, FILE_ATTRIBUTE_NORMAL, FALSE, nullptr, &stream);
    if (FAILED(hr) || !stream) { err = L"Cannot open Parselyn XML feed."; return false; }
    hr = CreateXmlReader(__uuidof(IXmlReader), reinterpret_cast<void**>(&reader), nullptr);
    if (FAILED(hr) || !reader) { stream->Release(); err = L"Could not initialize the Windows XML reader. Ensure XmlLite is available."; return false; }
    hr = reader->SetProperty(XmlReaderProperty_DtdProcessing, DtdProcessing_Prohibit);
    if (FAILED(hr)) { reader->Release(); stream->Release(); err = L"Could not disable DTD processing in the XML reader."; return false; }
    hr = reader->SetInput(stream);
    if (FAILED(hr)) { reader->Release(); stream->Release(); err = L"Could not read the Parselyn XML feed."; return false; }

    bool rootSeen = false, rootClosed = false, inReserved = false;
    std::unordered_set<std::wstring> ids, paths;
    std::unordered_map<std::wstring, std::wstring> filePaths;
    std::unordered_map<std::wstring, std::wstring> symbolNames;
    std::wstring currentSymbol;
    XmlNodeType nodeType{};
    while ((hr = reader->Read(&nodeType)) == S_OK) {
        if (nodeType == XmlNodeType_Element) {
            const wchar_t* local = nullptr;
            UINT localLength = 0;
            if (FAILED(reader->GetLocalName(&local, &localLength)) || !local) continue;
            std::wstring name(local);
            if (name == L"ParselynExchange") {
                if (rootSeen) { err = L"Duplicate XML root element."; goto fail; }
                rootSeen = true;
                if (XmlAttr(reader, L"schemaVersion") != L"1" || XmlAttr(reader, L"documentType") != L"obfuscator-feed" ||
                    !XmlTrue(XmlAttr(reader, L"analysisComplete")) || !XmlTrue(XmlAttr(reader, L"authorized")) ||
                    XmlAttr(reader, L"offsetUnit") != L"UTF-16-code-units") {
                    err = L"Parselyn XML feed is unauthorized, incomplete, or uses an unsupported schema/offset unit."; goto fail;
                }
                out.complete = true;
            }
            else if (name == L"File") {
                std::wstring full = XmlAttr(reader, L"path"), rel = XmlAttr(reader, L"relativePath"), hash = Lower(XmlAttr(reader, L"sha256"));
                if (full.empty() || !fs::path(full).is_absolute() || !SafeRel(rel) || hash.size() != 64 ||
                    !std::all_of(hash.begin(), hash.end(), [](wchar_t c) {return (c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'f'); })) {
                    err = L"Invalid file path, relative path, or SHA-256 fingerprint in Parselyn XML."; goto fail;
                }
                if (!paths.insert(Lower(rel)).second) { err = L"Duplicate file path in Parselyn XML: " + rel; goto fail; }
                out.files.push_back({ rel,hash,full });
                filePaths.emplace(Lower(rel), full);
            }
            else if (name == L"Symbol") {
                SymbolRec symbol;
                symbol.id = XmlAttr(reader, L"identity"); symbol.name = XmlAttr(reader, L"name");
                symbol.kind = XmlAttr(reader, L"kind"); symbol.access = XmlAttr(reader, L"accessibility");
                bool approved = XmlTrue(XmlAttr(reader, L"approvedForRename"));
                bool isExtern = XmlTrue(XmlAttr(reader, L"isExtern"));
                bool isVirtual = XmlTrue(XmlAttr(reader, L"isVirtual"));
                bool isOverride = XmlTrue(XmlAttr(reader, L"isOverride"));
                bool isInterface = XmlTrue(XmlAttr(reader, L"isInterfaceMember"));
                if (symbol.id.empty() || symbol.name.empty() || Lower(symbol.access) != L"private" || !approved || isExtern || isVirtual || isOverride || isInterface ||
                    (symbol.kind != L"Field" && symbol.kind != L"Property" && symbol.kind != L"Event" && symbol.kind != L"Method")) {
                    err = L"A symbol is not an explicitly approved private, non-extern, non-virtual, non-override, non-interface member."; goto fail;
                }
                if (!ids.insert(symbol.id).second) { err = L"Duplicate symbol identity in Parselyn XML."; goto fail; }
                symbol.flags = L"approved=1;safe=private-bound";
                currentSymbol = symbol.id;
                symbolNames.emplace(symbol.id, symbol.name);
                out.symbols.push_back(std::move(symbol));
            }
            else if (name == L"Occurrence") {
                OccRec occurrence;
                occurrence.full = XmlAttr(reader, L"file");
                occurrence.rel = XmlAttr(reader, L"relativeFile");
                occurrence.oldName = XmlAttr(reader, L"oldText");
                occurrence.symbolId = XmlAttr(reader, L"symbolIdentity");
                try { occurrence.offset = std::stoull(XmlAttr(reader, L"offset")); occurrence.length = std::stoull(XmlAttr(reader, L"length")); }
                catch (...) { err = L"Invalid occurrence offset or length in Parselyn XML."; goto fail; }
                if (occurrence.symbolId.empty()) occurrence.symbolId = currentSymbol;
                if (occurrence.full.empty() || !fs::path(occurrence.full).is_absolute() || occurrence.length == 0 || occurrence.oldName.empty() || occurrence.length != occurrence.oldName.size() ||
                    !SafeRel(occurrence.rel) || occurrence.symbolId.empty() || (!currentSymbol.empty() && occurrence.symbolId != currentSymbol)) {
                    err = L"Invalid occurrence path, symbol identity, old text, or UTF-16 length in Parselyn XML."; goto fail;
                }
                out.occs.push_back(std::move(occurrence));
            }
            else if (name == L"ReservedNames") {
                inReserved = !reader->IsEmptyElement();
            }
            else if (name == L"Project" && out.language.empty()) {
                out.language = XmlAttr(reader, L"language");
            }
        }
        else if (nodeType == XmlNodeType_Text && inReserved) {
            const wchar_t* value = nullptr;
            UINT valueLength = 0;
            if (SUCCEEDED(reader->GetValue(&value, &valueLength)) && value && valueLength) {
                std::wstring reserved = Trim(std::wstring(value, valueLength));
                if (!reserved.empty()) out.reservedNames.push_back(reserved);
            }
        }
        else if (nodeType == XmlNodeType_EndElement) {
            const wchar_t* local = nullptr;
            UINT localLength = 0;
            if (SUCCEEDED(reader->GetLocalName(&local, &localLength)) && local) {
                std::wstring name(local);
                if (name == L"ReservedNames") inReserved = false;
                else if (name == L"Symbol") currentSymbol.clear();
                else if (name == L"ParselynExchange") rootClosed = true;
            }
        }
    }
    if (FAILED(hr)) { err = L"Malformed XML in Parselyn feed."; goto fail; }
    if (!rootSeen || !rootClosed || !out.complete) { err = L"Parselyn XML feed is missing its authorized root document."; goto fail; }
    if (out.files.empty() || out.symbols.empty() || out.occs.empty()) { err = L"Parselyn XML feed contains no complete set of files, approved symbols, and occurrences."; goto fail; }
    for (const auto& occurrence : out.occs) {
        if (!ids.count(occurrence.symbolId)) { err = L"Occurrence references a symbol that is not approved in the XML feed."; goto fail; }
        if (!MatchesSymbolToken(occurrence.oldName, symbolNames.at(occurrence.symbolId))) { err = L"Occurrence oldText does not identify its approved symbol name."; goto fail; }
        if (!paths.count(Lower(occurrence.rel))) { err = L"Occurrence references a file absent from XML file fingerprints: " + occurrence.rel; goto fail; }
        if (Lower(fs::path(filePaths.at(Lower(occurrence.rel))).lexically_normal().wstring()) != Lower(fs::path(occurrence.full).lexically_normal().wstring())) { err = L"Occurrence absolute path does not match its file fingerprint record: " + occurrence.rel; goto fail; }
    }
    for (const auto& symbol : out.symbols) {
        if (std::none_of(out.occs.begin(), out.occs.end(), [&](const OccRec& o) {return o.symbolId == symbol.id; })) {
            err = L"Approved symbol has no source occurrences in the XML feed."; goto fail;
        }
    }
    reader->Release(); stream->Release();
    return true;
fail:
    reader->Release(); stream->Release();
    return false;
}
static std::wstring Sha256(const std::vector<unsigned char>& data) { BCRYPT_ALG_HANDLE alg{}; BCRYPT_HASH_HANDLE hash{}; DWORD objLen = 0, cb = 0; if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0)return {}; BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&objLen, sizeof(objLen), &cb, 0); std::vector<UCHAR> obj(objLen); UCHAR digest[32]{}; if (BCryptCreateHash(alg, &hash, obj.data(), objLen, nullptr, 0, 0) < 0) { BCryptCloseAlgorithmProvider(alg, 0); return{}; } if (!data.empty())BCryptHashData(hash, (PUCHAR)data.data(), (ULONG)data.size(), 0); BCryptFinishHash(hash, digest, 32, 0); BCryptDestroyHash(hash); BCryptCloseAlgorithmProvider(alg, 0); std::wstringstream ss; ss << std::hex << std::setfill(L'0'); for (auto c : digest)ss << std::setw(2) << (int)c; return ss.str(); }
static bool ReadBytes(const fs::path& p, std::vector<unsigned char>& b) { std::ifstream f(p, std::ios::binary); if (!f)return false; b.assign(std::istreambuf_iterator<char>(f), {}); return f.good() || f.eof(); }
static bool WriteBytes(const fs::path& p, const std::vector<unsigned char>& b) { std::ofstream f(p, std::ios::binary | std::ios::trunc); if (!f)return false; if (!b.empty())f.write((const char*)b.data(), b.size()); return !!f; }
struct Source { std::wstring text; bool utf16 = false, bom = false; };
static bool Decode(const std::vector<unsigned char>& b, Source& s) { if (b.size() >= 2 && b[0] == 0xfe && b[1] == 0xff)return false; if (b.size() >= 2 && b[0] == 0xff && b[1] == 0xfe) { s.utf16 = true; s.bom = true; if ((b.size() - 2) % 2)return false; s.text.assign((const wchar_t*)(b.data() + 2), (b.size() - 2) / 2); return true; } size_t off = (b.size() >= 3 && b[0] == 0xef && b[1] == 0xbb && b[2] == 0xbf) ? 3 : 0; s.bom = off == 3; std::string a((const char*)b.data() + off, b.size() - off); s.text = Utf8ToWide(a); return !s.text.empty() || a.empty(); }
static std::vector<unsigned char> Encode(const Source& s) { std::vector<unsigned char>b; if (s.utf16) { if (s.bom) { b.push_back(0xff); b.push_back(0xfe); }auto p = (const unsigned char*)s.text.data(); b.insert(b.end(), p, p + s.text.size() * 2); } else { if (s.bom)b = { 0xef,0xbb,0xbf }; auto a = WideToUtf8(s.text); b.insert(b.end(), a.begin(), a.end()); }return b; }
static bool SafeRel(const std::wstring& r) { if (r.empty())return false; fs::path p(r); if (p.is_absolute() || p.has_root_name())return false; for (auto& c : p)if (c == L"..")return false; return true; }
static bool Within(const fs::path& root, const fs::path& p) { auto a = fs::weakly_canonical(root), b = fs::weakly_canonical(p); auto i = a.begin(), j = b.begin(); for (; i != a.end(); ++i, ++j)if (j == b.end() || Lower(i->wstring()) != Lower(j->wstring()))return false; return true; }
class Names { std::mt19937_64 rng{ std::random_device{}() }; std::unordered_set<std::wstring> used; std::wstring alphabet; public: Names(const std::wstring& style) :alphabet(style == L"O0o" ? L"O0o" : style == L"vWw" ? L"vWw" : L"I1lL") {} std::wstring Make(int n) { std::uniform_int_distribution<size_t>d(0, alphabet.size() - 1); for (int tries = 0; tries < 100000; ++tries) { std::wstring x; for (int i = 0; i < n; ++i)x += alphabet[d(rng)]; if (x.empty() || iswdigit(x[0]))continue; if (used.insert(x).second)return x; }return{}; } };
                                                                                                                                 static bool IsExcluded(const std::wstring& name, const std::wstring& list) { std::wistringstream in(list); std::wstring x; while (std::getline(in, x, L'\n'))if (Lower(Trim(x)) == Lower(name))return true; return false; }
                                                                                                                                 static std::wstring QuoteArg(const std::wstring& value) { std::wstring out = L"\""; size_t slashes = 0; for (wchar_t c : value) { if (c == L'\\') { ++slashes; continue; }if (c == L'\"') { out.append(slashes * 2 + 1, L'\\'); out += c; slashes = 0; continue; }out.append(slashes, L'\\'); slashes = 0; out += c; }out.append(slashes * 2, L'\\'); out += L'\"'; return out; }
                                                                                                                                 static fs::path AppDirectory() { std::vector<wchar_t>b(32768, L'\0'); DWORD n = GetModuleFileNameW(nullptr, b.data(), (DWORD)b.size()); if (!n || n >= b.size())return fs::current_path(); return fs::path(std::wstring(b.data(), n)).parent_path(); }
                                                                                                                                 static std::wstring Timestamp() { std::time_t t = std::time(nullptr); std::tm tm{}; localtime_s(&tm, &t); wchar_t b[32]{}; swprintf_s(b, L"%04d-%02d-%02d_%02d-%02d-%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec); return b; }
                                                                                                                                 static std::wstring ReadUtf8Text(const fs::path& p) { std::ifstream f(p, std::ios::binary); if (!f)return{}; std::string a((std::istreambuf_iterator<char>(f)), {}); return Utf8ToWide(a); }
                                                                                                                                 static bool RunParselynAnalysis() {
                                                                                                                                     SetText(gPlan, L"");
                                                                                                                                     fs::path root = Trim(GetText(gProject)); fs::path engine = Trim(GetText(gParselyn));
                                                                                                                                     if (root.empty() || !fs::exists(root)) { MessageBoxW(gMain, L"Select a valid solution, project, or project root first.", L"Parselyn analysis", MB_ICONWARNING); return false; }
                                                                                                                                     std::error_code rootEc; root = fs::absolute(root, rootEc); if (rootEc) { MessageBoxW(gMain, L"Could not resolve the project input to an absolute path.", L"Parselyn analysis", MB_ICONERROR); return false; }SetText(gProject, root.wstring());
                                                                                                                                     if (engine.empty())engine = AppDirectory() / L"Parselyn.exe"; std::error_code engineEc; engine = fs::absolute(engine, engineEc); if (engineEc) { MessageBoxW(gMain, L"Could not resolve the Parselyn executable path.", L"Parselyn engine path", MB_ICONERROR); return false; }SetText(gParselyn, engine.wstring()); if (!fs::is_regular_file(engine)) { MessageBoxW(gMain, (L"Parselyn.exe was not found:\r\n" + engine.wstring() + L"\r\n\r\nBuild Parselyn and select its executable.").c_str(), L"Parselyn engine missing", MB_ICONERROR); return false; }
                                                                                                                                     fs::path logsRoot = AppDirectory() / L"logs"; std::wstring stamp = Timestamp(); fs::path logDir = logsRoot / stamp; for (int suffix = 1; fs::exists(logDir); ++suffix)logDir = logsRoot / (stamp + L"_" + std::to_wstring(suffix)); std::error_code ec; fs::create_directories(logDir, ec); if (ec) { MessageBoxW(gMain, L"Could not create the timestamped analysis log directory.", L"Logging error", MB_ICONERROR); return false; }
                                                                                                                                     gRunLogPath = logDir / L"obfuscator.log"; fs::path feed = logDir / L"obfuscator-feed.xml", reportDir = logDir / L"reports", why = logDir / L"whyunchanged.txt", log = logDir / L"parselyn.log";
                                                                                                                                     std::wstring cmd = QuoteArg(engine.wstring()) + L" --project " + QuoteArg(root.wstring()) + L" --report-dir " + QuoteArg(reportDir.wstring()) + L" --obfuscator-feed " + QuoteArg(feed.wstring()) + L" --why-unchanged " + QuoteArg(why.wstring()) + L" --log " + QuoteArg(log.wstring()) + L" --configuration Release --platform AnyCPU";
                                                                                                                                     std::vector<wchar_t> buffer(cmd.begin(), cmd.end()); buffer.push_back(L'\0'); STARTUPINFOW si{}; si.cb = sizeof(si); PROCESS_INFORMATION pi{};
                                                                                                                                     Log(L"Starting Parselyn XML semantic analysis: " + root.wstring()); Log(L"Analysis logs: " + logDir.wstring());
                                                                                                                                     BOOL started = CreateProcessW(engine.c_str(), buffer.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, engine.parent_path().c_str(), &si, &pi);
                                                                                                                                     if (!started) { DWORD e = GetLastError(); Log(L"Parselyn launch failed: " + std::to_wstring(e)); MessageBoxW(gMain, (L"Windows could not start Parselyn.exe. Error: " + std::to_wstring(e)).c_str(), L"Parselyn launch failed", MB_ICONERROR); return false; }
                                                                                                                                     WaitForSingleObject(pi.hProcess, INFINITE); DWORD code = 3; GetExitCodeProcess(pi.hProcess, &code); CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
                                                                                                                                     if (code != 0) { std::wstring details = ReadUtf8Text(log); if (!details.empty())Log(details); if (code == 4) { Log(L"Parselyn completed analysis but found no safe private members to rename."); MessageBoxW(gMain, L"Parselyn completed semantic analysis, but no symbols met the conservative rename rules. No output copy was created.", L"No eligible symbols", MB_ICONINFORMATION); SetText(gStatus, L"Analysis complete — no eligible symbols were found."); return false; }Log(L"Parselyn refused to authorize a complete XML feed. Exit code=" + std::to_wstring(code)); MessageBoxW(gMain, (L"Parselyn did not authorize an XML rename feed. No obfuscation was started.\r\nExit code: " + std::to_wstring(code) + L"\r\n\r\nSee logs:\r\n" + logDir.wstring()).c_str(), L"Semantic analysis incomplete", MB_ICONWARNING); SetText(gStatus, L"Analysis incomplete — no symbols were renamed."); return false; }
                                                                                                                                     Plan parsed; std::wstring err; if (!ReadPlan(feed, parsed, err)) { Log(L"Generated XML feed rejected: " + err); MessageBoxW(gMain, err.c_str(), L"Generated XML feed rejected", MB_ICONERROR); return false; }
                                                                                                                                     SetText(gPlan, feed.wstring()); Log(L"Parselyn approved " + std::to_wstring(parsed.symbols.size()) + L" private symbols and " + std::to_wstring(parsed.occs.size()) + L" exact occurrences in XML."); SetText(gStatus, L"Semantic analysis complete — XML rename feed is ready."); SendMessageW(gProgress, PBM_SETPOS, 100, 0); return true;
                                                                                                                                 }

                                                                                                                                 static bool Execute() {
                                                                                                                                     Plan plan; std::wstring err; fs::path root = Trim(GetText(gProject)), planFile = Trim(GetText(gPlan)); if (!planFile.empty())gRunLogPath = planFile.parent_path() / L"obfuscator.log"; if (root.empty() || planFile.empty()) { MessageBoxW(gMain, L"Select the project root and Parselyn XML rename feed first.", L"Missing input", MB_ICONWARNING); return false; }std::error_code rootEc; root = fs::absolute(root, rootEc); if (rootEc) { MessageBoxW(gMain, L"Could not resolve the project root to an absolute path.", L"Invalid project", MB_ICONERROR); return false; } if (!fs::is_directory(root)) { MessageBoxW(gMain, L"The selected project root does not exist.", L"Invalid project", MB_ICONERROR); return false; } if (!ReadPlan(planFile, plan, err)) { MessageBoxW(gMain, err.c_str(), L"XML rename feed rejected", MB_ICONERROR); Log(L"XML FEED REJECTED: " + err); return false; }
                                                                                                                                     std::wstring style = (int)SendMessageW(gStyle, CB_GETCURSEL, 0, 0) == 1 ? L"vWw" : (int)SendMessageW(gStyle, CB_GETCURSEL, 0, 0) == 2 ? L"I1lL" : L"O0o"; int minN = _wtoi(GetText(gMinLen).c_str()), maxN = _wtoi(GetText(gMaxLen).c_str()); if (minN < 4 || maxN < minN || maxN>64) { MessageBoxW(gMain, L"Name length must be between 4 and 64, with maximum >= minimum.", L"Invalid settings", MB_ICONWARNING); return false; }
                                                                                                                                     std::wstring excludes = GetText(gExclusions); Names gen(style); std::unordered_map<std::wstring, std::wstring> replacements; std::unordered_set<std::wstring> reserved; for (const auto& n : plan.reservedNames)reserved.insert(Lower(n)); for (auto& s : plan.symbols)reserved.insert(Lower(s.name)); std::mt19937 rng((unsigned)std::chrono::steady_clock::now().time_since_epoch().count()); std::uniform_int_distribution<int> len(minN, maxN);
                                                                                                                                     for (auto& s : plan.symbols) { bool skip = IsExcluded(s.name, excludes); if (SendMessageW(gExcludeClasses, BM_GETCHECK, 0, 0) == BST_CHECKED && (s.kind.find(L"Class") != s.kind.npos || s.kind.find(L"Type") != s.kind.npos))skip = true; if (SendMessageW(gSkipPublic, BM_GETCHECK, 0, 0) == BST_CHECKED && (Lower(s.access).find(L"public") != s.access.npos || Lower(s.access).find(L"protected") != s.access.npos))skip = true; if (SendMessageW(gPreserveNamespaces, BM_GETCHECK, 0, 0) == BST_CHECKED && Lower(s.kind).find(L"namespace") != s.kind.npos)skip = true; if (skip)continue; std::wstring n; for (int tries = 0; tries < 1000; ++tries) { n = gen.Make(len(rng)); if (!n.empty() && !reserved.count(Lower(n)))break; n.clear(); }if (n.empty()) { MessageBoxW(gMain, L"Could not generate a collision-free name.", L"Name generation failed", MB_ICONERROR); return false; }reserved.insert(Lower(n)); replacements[s.id] = n; }
                                                                                                                                     if (replacements.empty()) { MessageBoxW(gMain, L"No approved symbols remain after the selected exclusions.", L"Nothing to rename", MB_ICONINFORMATION); return false; }
                                                                                                                                     // Verify every plan file fingerprint before creating output.
                                                                                                                                     std::unordered_map<std::wstring, FileRec*> files; for (auto& f : plan.files) { if (!SafeRel(f.rel)) { err = L"Unsafe relative path in XML feed: " + f.rel; break; }fs::path src = root / fs::path(f.rel); if (!Within(root, src)) { err = L"XML feed path escapes project root: " + f.rel; break; }std::error_code pathEc; fs::path declared = fs::weakly_canonical(fs::path(f.full), pathEc); if (pathEc) { err = L"Could not resolve the XML feed absolute file path: " + f.rel; break; }fs::path expected = fs::weakly_canonical(src, pathEc); if (pathEc || Lower(declared.wstring()) != Lower(expected.wstring())) { err = L"XML feed absolute path does not match the selected project root and relative path: " + f.rel; break; }std::vector<unsigned char>b; if (!ReadBytes(src, b)) { err = L"Cannot read source file: " + f.rel; break; }if (Sha256(b) != f.hash) { err = L"Source changed since Parselyn analysis: " + f.rel; break; }files[Lower(f.rel)] = &f; }if (!err.empty()) { MessageBoxW(gMain, err.c_str(), L"Source validation failed", MB_ICONERROR); Log(err); return false; }
                                                                                                                                     struct Edit { uint64_t off, len; std::wstring oldName, newName; }; std::unordered_map<std::wstring, std::vector<Edit>> edits; for (auto& o : plan.occs) { auto it = replacements.find(o.symbolId); if (it == replacements.end())continue; if (!files.count(Lower(o.rel))) { err = L"Occurrence references a file absent from FILE records: " + o.rel; break; }edits[Lower(o.rel)].push_back({ o.offset,o.length,o.oldName,it->second }); }if (!err.empty()) { MessageBoxW(gMain, err.c_str(), L"Invalid plan", MB_ICONERROR); return false; }
                                                                                                                                     std::wstring outText = Trim(GetText(gOutput)); fs::path outParent; if (outText.empty())outParent = AppDirectory() / L"Apps"; else outParent = fs::path(outText); std::error_code ec; outParent = fs::absolute(outParent, ec); if (ec) { MessageBoxW(gMain, L"Output directory could not be resolved to an absolute path.", L"Output error", MB_ICONERROR); return false; }
                                                                                                                                     if (Within(root, outParent)) { MessageBoxW(gMain, L"The output directory cannot be inside the source project. Choose a sibling or external directory so the copy cannot recurse into itself.", L"Unsafe output location", MB_ICONERROR); return false; }
                                                                                                                                     std::wstring base = root.filename().wstring() + L"_OBF"; fs::path final = outParent / base; for (int i = 1; fs::exists(final); ++i)final = outParent / (base + L"_" + std::to_wstring(i)); fs::path stage = final; stage += L".tmp"; for (int i = 1; fs::exists(stage); ++i) { stage = final; stage += L"_tmp" + std::to_wstring(i); } // Preflight all projected paths before creating stage.
                                                                                                                                     size_t deepest = stage.native().size(); for (auto it = fs::recursive_directory_iterator(root, ec); !ec && it != fs::recursive_directory_iterator(); ++it) { auto rel = fs::relative(it->path(), root, ec); if (ec)break; deepest = std::max(deepest, (stage / rel).native().size()); }if (ec) { MessageBoxW(gMain, L"Output rejected: the complete project tree could not be enumerated for path-length preflight. No output was created.", L"Project tree preflight", MB_ICONERROR); Log(L"Project tree enumeration failed during path preflight: " + Utf8ToWide(ec.message())); return false; }if (deepest >= 260) { MessageBoxW(gMain, L"Output rejected: a projected destination path reaches the traditional Windows MAX_PATH limit. No output was created.", L"Path length preflight", MB_ICONERROR); Log(L"MAX_PATH preflight rejected output; deepest projected path length=" + std::to_wstring(deepest)); return false; }
                                                                                                                                     fs::create_directories(outParent, ec); if (ec) { MessageBoxW(gMain, L"Cannot create output directory after path preflight.", L"Output error", MB_ICONERROR); return false; }
                                                                                                                                     SendMessageW(gProgress, PBM_SETPOS, 5, 0); Log(L"Validated Parselyn plan: " + std::to_wstring(plan.symbols.size()) + L" approved symbols, " + std::to_wstring(plan.occs.size()) + L" occurrences.");
                                                                                                                                     fs::create_directories(stage, ec); if (ec) { MessageBoxW(gMain, L"Cannot create staging output directory.", L"Output error", MB_ICONERROR); return false; }bool ok = true; try { for (auto it = fs::recursive_directory_iterator(root); it != fs::recursive_directory_iterator(); ++it) { auto rel = fs::relative(it->path(), root); auto dst = stage / rel; if (it->is_symlink()) { ok = false; err = L"Reparse point/symlink encountered; refusing unsafe project copy: " + rel.wstring(); break; }if (it->is_directory())fs::create_directories(dst); else if (it->is_regular_file()) { fs::create_directories(dst.parent_path()); fs::copy_file(it->path(), dst, fs::copy_options::none); } } }
                                                                                                                                     catch (const std::exception& e) { ok = false; err = L"Project copy failed: " + Utf8ToWide(e.what()); }
                                                                                                                                     if (ok) { for (const auto& file : plan.files) { std::vector<unsigned char> snapshot; fs::path staged = stage / fs::path(file.rel); if (!ReadBytes(staged, snapshot) || Sha256(snapshot) != file.hash) { ok = false; err = L"Staged project snapshot does not match Parselyn analysis: " + file.rel; break; } } }
                                                                                                                                     if (ok) { size_t done = 0; for (auto& kv : edits) { auto fi = files.find(kv.first); if (fi == files.end())continue; fs::path src = stage / fs::path(fi->second->rel); std::vector<unsigned char>b; if (!ReadBytes(src, b)) { ok = false; err = L"Cannot read staged edit source: " + fi->second->rel; break; }if (Sha256(b) != fi->second->hash) { ok = false; err = L"Copied source snapshot changed during staging: " + fi->second->rel; break; }Source s; if (!Decode(b, s)) { ok = false; err = L"Unsupported or invalid source encoding: " + fi->second->rel; break; }auto& es = kv.second; std::sort(es.begin(), es.end(), [](auto& a, auto& b) {return a.off > b.off; }); uint64_t previous = UINT64_MAX; for (auto& e : es) { if (e.off > s.text.size() || e.len > s.text.size() - e.off || e.off + e.len > previous || s.text.compare((size_t)e.off, (size_t)e.len, e.oldName) != 0) { ok = false; err = L"Occurrence validation failed (offset/name/overlap): " + fi->second->rel; break; }s.text.replace((size_t)e.off, (size_t)e.len, e.newName); previous = e.off; }if (!ok)break; auto bytes = Encode(s); if (!WriteBytes(stage / fs::path(fi->second->rel), bytes)) { ok = false; err = L"Cannot write transformed file: " + fi->second->rel; break; }++done; SendMessageW(gProgress, PBM_SETPOS, 10 + (int)(85.0 * done / std::max<size_t>(1, edits.size())), 0); } }
                                                                                                                                     if (ok) { fs::rename(stage, final, ec); if (ec) { ok = false; err = L"Cannot commit staged output: " + Utf8ToWide(ec.message()); } }if (!ok) { std::error_code cleanup; fs::remove_all(stage, cleanup); MessageBoxW(gMain, err.c_str(), L"Obfuscation stopped safely", MB_ICONERROR); Log(L"FAILED: " + err); SendMessageW(gProgress, PBM_SETPOS, 0, 0); return false; }SendMessageW(gProgress, PBM_SETPOS, 100, 0); Log(L"SUCCESS: output created at " + final.wstring()); SetText(gStatus, L"Completed — originals were not modified."); MessageBoxW(gMain, (L"Obfuscated project copy created:\r\n" + final.wstring()).c_str(), L"Parselyn Obfuscator", MB_ICONINFORMATION); return true;
                                                                                                                                 }
                                                                                                                                 static void CreateUI(HWND h) {
                                                                                                                                     gPlan = CreateWindowExW(0, L"EDIT", L"", WS_CHILD, 0, 0, 0, 0, h, (HMENU)(INT_PTR)102, gInst, nullptr);
                                                                                                                                     gFont = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI"); gSmallFont = CreateFontW(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
                                                                                                                                     Label(h, L"PROJECT ROOT  (select the solution/project folder)", 30, 100, 520); gProject = Add(h, L"EDIT", L"", ES_AUTOHSCROLL | WS_BORDER, 30, 124, 790, 30, 101); Add(h, L"BUTTON", L"Browse…", BS_PUSHBUTTON, 832, 124, 110, 30, 201);
                                                                                                                                     Label(h, L"PARSELYN SEMANTIC ENGINE  (.EXE)", 30, 174, 420); gParselyn = Add(h, L"EDIT", (AppDirectory() / L"Parselyn.exe").c_str(), ES_AUTOHSCROLL | WS_BORDER, 30, 198, 790, 30, 113); Add(h, L"BUTTON", L"Browse…", BS_PUSHBUTTON, 832, 198, 110, 30, 206);
                                                                                                                                     Label(h, L"OUTPUT DIRECTORY  (blank = application\\Apps)", 30, 248, 460); gOutput = Add(h, L"EDIT", L"", ES_AUTOHSCROLL | WS_BORDER, 30, 272, 790, 30, 103); Add(h, L"BUTTON", L"Browse…", BS_PUSHBUTTON, 832, 272, 110, 30, 203);
                                                                                                                                     Add(h, L"STATIC", L"RENAME SETTINGS", SS_LEFT, 30, 326, 260, 24); Label(h, L"Naming style", 30, 360, 110); gStyle = Add(h, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, 145, 356, 170, 220, 104); SendMessageW(gStyle, CB_ADDSTRING, 0, (LPARAM)L"O0o"); SendMessageW(gStyle, CB_ADDSTRING, 0, (LPARAM)L"vWw"); SendMessageW(gStyle, CB_ADDSTRING, 0, (LPARAM)L"I1lL"); SendMessageW(gStyle, CB_SETCURSEL, 0, 0);
                                                                                                                                     Label(h, L"Min length", 350, 360, 90); gMinLen = Add(h, L"EDIT", L"16", ES_NUMBER | ES_CENTER | WS_BORDER, 440, 356, 55, 28, 105); Label(h, L"Max length", 520, 360, 90); gMaxLen = Add(h, L"EDIT", L"32", ES_NUMBER | ES_CENTER | WS_BORDER, 610, 356, 55, 28, 106);
                                                                                                                                     gExcludeClasses = Add(h, L"BUTTON", L"Exclude class/type symbols", BS_AUTOCHECKBOX, 30, 402, 230, 26, 107); gSkipPublic = Add(h, L"BUTTON", L"Skip public / protected symbols", BS_AUTOCHECKBOX, 280, 402, 260, 26, 108); gPreserveNamespaces = Add(h, L"BUTTON", L"Preserve namespaces", BS_AUTOCHECKBOX, 560, 402, 210, 26, 109); SendMessageW(gPreserveNamespaces, BM_SETCHECK, BST_CHECKED, 0);
                                                                                                                                     Label(h, L"ADDITIONAL EXACT-NAME EXCLUSIONS  (one name per line)", 30, 444, 600); gExclusions = Add(h, L"EDIT", L"", ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | WS_BORDER, 30, 468, 912, 70, 110);
                                                                                                                                     Add(h, L"STATIC", L"ANALYSIS AND EXECUTION", SS_LEFT, 30, 558, 300, 22); Add(h, L"BUTTON", L"Analyze with Parselyn", BS_PUSHBUTTON, 30, 584, 180, 36, 207); Add(h, L"BUTTON", L"Validate generated feed", BS_PUSHBUTTON, 225, 584, 180, 36, 204); Add(h, L"BUTTON", L"Run obfuscation", BS_PUSHBUTTON, 420, 584, 180, 36, 205); gProgress = Add(h, PROGRESS_CLASSW, L"", PBS_SMOOTH, 620, 591, 322, 22, 111); SendMessageW(gProgress, PBM_SETRANGE, 0, MAKELPARAM(0, 100)); SendMessageW(gProgress, PBM_SETBARCOLOR, 0, GREEN); SendMessageW(gProgress, PBM_SETBKCOLOR, 0, PANEL);
                                                                                                                                     Label(h, L"LIVE LOG", 30, 644, 180); gLog = Add(h, L"EDIT", L"Parselyn Obfuscator ready. Select a project folder and run semantic analysis. The XML feed is generated and consumed automatically.\r\n", ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL | WS_BORDER, 30, 668, 912, 170, 112); gStatus = Add(h, L"STATIC", L"Ready — originals are never modified.", SS_LEFT, 30, 850, 850, 22);
                                                                                                                                 }
static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) { switch (m) { case WM_CREATE:gMain = h; CreateUI(h); return 0; case WM_COMMAND: { int id = LOWORD(w); if (id == 201) { auto p = BrowseFolder(h, L"Select project root"); if (!p.empty())SetText(gProject, p); } else if (id == 203) { auto p = BrowseFolder(h, L"Select output directory"); if (!p.empty())SetText(gOutput, p); } else if (id == 206) { auto p = BrowseFile(h, L"Parselyn executable (*.exe)\0*.exe\0All files (*.*)\0*.*\0\0"); if (!p.empty())SetText(gParselyn, p); } else if (id == 207) { SendMessageW(gProgress, PBM_SETPOS, 0, 0); SetText(gStatus, L"Analyzing project with Parselyn…"); RunParselynAnalysis(); } else if (id == 204) { std::wstring feed = GetText(gPlan), e; Plan p; if (!feed.empty() && ReadPlan(feed, p, e)) { Log(L"GENERATED XML FEED OK: " + std::to_wstring(p.files.size()) + L" files, " + std::to_wstring(p.symbols.size()) + L" approved symbols, " + std::to_wstring(p.occs.size()) + L" occurrences; language=" + p.language); SetText(gStatus, L"Generated Parselyn feed validated."); MessageBoxW(h, L"The XML feed generated by Parselyn passed structural and approval validation.", L"Feed validation", MB_ICONINFORMATION); } else { if (feed.empty())e = L"Run 'Analyze with Parselyn' first. Parselyn generates the XML feed automatically; you do not select it."; Log(L"GENERATED XML FEED ERROR: " + e); MessageBoxW(h, e.c_str(), L"Feed validation failed", MB_ICONERROR); } } else if (id == 205) { SetText(gStatus, L"Running — validating snapshots and preparing staged output…"); Execute(); }return 0; }case WM_CTLCOLORSTATIC:case WM_CTLCOLOREDIT:case WM_CTLCOLORLISTBOX: { HDC dc = (HDC)w; SetTextColor(dc, TEXT); SetBkColor(dc, (HWND)l == gLog ? PANEL : ((HWND)l == gStatus ? BG : PANEL2)); static HBRUSH b1 = CreateSolidBrush(PANEL2), b2 = CreateSolidBrush(PANEL); return (LRESULT)(((HWND)l == gLog) ? b2 : b1); }case WM_CTLCOLORBTN: { HDC dc = (HDC)w; SetTextColor(dc, TEXT); SetBkColor(dc, PANEL); static HBRUSH b = CreateSolidBrush(PANEL); return (LRESULT)b; }case WM_ERASEBKGND: { RECT r; GetClientRect(h, &r); static HBRUSH bg = CreateSolidBrush(BG); FillRect((HDC)w, &r, bg); return 1; }case WM_PAINT: { PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r); HBRUSH b = CreateSolidBrush(BG); FillRect(dc, &r, b); DeleteObject(b); HPEN pen = CreatePen(PS_SOLID, 1, BORDER); auto old = (HPEN)SelectObject(dc, pen); MoveToEx(dc, 28, 88, nullptr); LineTo(dc, r.right - 28, 88); SelectObject(dc, old); DeleteObject(pen); SetBkMode(dc, TRANSPARENT); SetTextColor(dc, GREEN); HFONT f = CreateFontW(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI"); auto of = (HFONT)SelectObject(dc, f); TextOutW(dc, 30, 18, L"PARSELYN  /  OBFUSCATOR", 23); SelectObject(dc, of); DeleteObject(f); SetTextColor(dc, MUTED); TextOutW(dc, 30, 53, L"Parselyn analysis → automatic XML handoff → safe project output", 64); EndPaint(h, &ps); return 0; }case WM_DESTROY:PostQuitMessage(0); return 0; }return DefWindowProcW(h, m, w, l); }
                                                                                                 int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) { gInst = inst; INITCOMMONCONTROLSEX ic{ sizeof(ic),ICC_PROGRESS_CLASS }; InitCommonControlsEx(&ic); CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); WNDCLASSEXW wc{ sizeof(wc) }; wc.lpfnWndProc = WndProc; wc.hInstance = inst; wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)); wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); wc.lpszClassName = L"ParselynObfuscatorWindow"; wc.style = CS_HREDRAW | CS_VREDRAW; if (!RegisterClassExW(&wc))return 1; HWND h = CreateWindowExW(0, wc.lpszClassName, L"Parselyn Obfuscator", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, 1000, 940, nullptr, nullptr, inst, nullptr); if (!h)return 2; gMain = h; ShowWindow(h, show ? show : SW_SHOW); UpdateWindow(h); MSG msg; while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }if (gFont)DeleteObject(gFont); if (gSmallFont)DeleteObject(gSmallFont); CoUninitialize(); return (int)msg.wParam; }
