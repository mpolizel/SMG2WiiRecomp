// SMG2WiiRecomp.exe: the first start builds the game from the player's own
// disc (data/setup.py, in a console); every start after that just plays.
//
// A newer version is the game's menu's to find, download and unpack
// (wiikit/runtime/update.h), to update\new; here it is put in place, when the
// game ends with exit code 76: the saves and settings are copied to
// save-backups, and everything of the package but the game folder is swapped
// with the new one's. What was there waits in update\old until the new
// version is built, and comes back if it cannot be. Started by RecompLauncher
// (RECOMPLAUNCHER=1), which keeps the game up to date itself, none of it runs.
//
//     SMG2WiiRecomp.exe [DISC] [--setup-only] [wiiboot options...]
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <cwchar>
#include <string>
#include <utility>
#include <vector>

static const wchar_t* TITLE = L"SMG2WiiRecomp";

static std::wstring quote(const std::wstring& s) {
    std::wstring r = L"\"";
    size_t slashes = 0;
    for (wchar_t ch : s) {
        if (ch == L'\\') { ++slashes; continue; }
        r.append(ch == L'"' ? slashes * 2 + 1 : slashes, L'\\');
        slashes = 0;
        r += ch;
    }
    r.append(slashes * 2, L'\\');
    return r + L"\"";
}

static bool exists(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }

static std::string read_small(const std::wstring& p) {
    HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return "";
    char b[64]; DWORD n = 0;
    ReadFile(h, b, sizeof b, &n, nullptr);
    CloseHandle(h);
    while (n && (b[n - 1] == '\n' || b[n - 1] == '\r' || b[n - 1] == ' ')) --n;
    return std::string(b, n);
}

// Runs a program to its end. It dies with the launcher (a job object).
static int run(std::wstring cmd, const std::wstring& dir, HANDLE log, DWORD flags) {
    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION li{};
    li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(job, JobObjectExtendedLimitInformation, &li, sizeof li);
    STARTUPINFOW si{}; si.cb = sizeof si;
    if (log) { si.dwFlags = STARTF_USESTDHANDLES; si.hStdOutput = si.hStdError = log; }
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, log != nullptr, flags | CREATE_SUSPENDED,
                        nullptr, dir.c_str(), &si, &pi)) return -1;
    AssignProcessToJobObject(job, pi.hProcess);
    ResumeThread(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    return (int)code;
}

static const wchar_t* REPO = L"mpolizel/SMG2WiiRecomp";

// A command without a window, to its end.
static int quiet(const std::wstring& cmd, const std::wstring& dir) { return run(cmd, dir, nullptr, CREATE_NO_WINDOW); }

static std::vector<std::wstring> names(const std::wstring& dir) {
    std::vector<std::wstring> r;
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &f);
    if (h == INVALID_HANDLE_VALUE) return r;
    do if (std::wcscmp(f.cFileName, L".") && std::wcscmp(f.cFileName, L"..")) r.push_back(f.cFileName);
    while (FindNextFileW(h, &f));
    FindClose(h);
    return r;
}

// A file just used may be held for a moment (a virus scanner, say).
static bool rename(const std::wstring& a, const std::wstring& b) {
    for (int i = 0; i < 20; ++i, Sleep(250)) if (MoveFileW(a.c_str(), b.c_str())) return true;
    return false;
}

// Puts what is in `from` into root, and what was there under the same names
// into `to`. All of it or nothing. The player's folders are never touched.
static bool swap(const std::wstring& root, const std::wstring& from, const std::wstring& to) {
    std::vector<std::pair<std::wstring, std::wstring>> done;
    auto step = [&](const std::wstring& a, const std::wstring& b) {
        if (!rename(a, b)) return false;
        done.push_back({a, b});
        return true;
    };
    CreateDirectoryW(to.c_str(), nullptr);
    bool ok = true;
    for (auto& n : names(from)) {
        if (!_wcsicmp(n.c_str(), L"game") || !_wcsicmp(n.c_str(), L"update") || !_wcsicmp(n.c_str(), L"save-backups")) continue;
        const std::wstring here = root + L"\\" + n;
        ok = (!exists(here) || step(here, to + L"\\" + n)) && step(from + L"\\" + n, here);
        if (!ok) break;
    }
    if (!ok) while (!done.empty()) { rename(done.back().second, done.back().first); done.pop_back(); }
    return ok;
}

static bool start_again(const std::wstring& root, const std::wstring& options) {
    std::wstring cmd = quote(root + L"\\SMG2WiiRecomp.exe") + options;
    STARTUPINFOW si{}; si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    return CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, root.c_str(), &si, &pi);
}

// The downloaded version, put in place. Empty, or what went wrong.
static const wchar_t* install(const std::wstring& root, const std::wstring& game) {
    const std::wstring update = root + L"\\update";
    auto top = names(update + L"\\new");
    const std::wstring fresh = top.size() == 1 ? update + L"\\new\\" + top[0] : L"";
    if (fresh.empty() || read_small(fresh + L"\\VERSION").empty() || !exists(fresh + L"\\SMG2WiiRecomp.exe") || !exists(fresh + L"\\data\\setup.py"))
        return L"The downloaded version is not complete.";
    SYSTEMTIME t;
    GetLocalTime(&t);
    wchar_t when[64];
    swprintf(when, 64, L"\\save-backups\\%04d-%02d-%02d_%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    const std::wstring backup = root + when, flags = L" /R:2 /W:1 /NFL /NDL /NJH /NJS /NP";
    if ((exists(game + L"\\nand") && quiet(L"robocopy.exe " + quote(game + L"\\nand") + L" " + quote(backup + L"\\nand") + L" /E" + flags, root) >= 8) ||
        quiet(L"robocopy.exe " + quote(game) + L" " + quote(backup) + L" settings.ini keys.txt" + flags, root) >= 8)
        return L"Your saves could not be copied to the save-backups folder.";
    if (exists(update + L"\\old") && quiet(L"cmd.exe /d /c rmdir /s /q old", update)) return L"An earlier update is still in the way. Restart Windows and try again.";
    if (!swap(root, fresh, update + L"\\old")) return L"The files could not be replaced. Is another program using the folder?";
    return nullptr;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    wchar_t self[32768];
    GetModuleFileNameW(nullptr, self, 32768);
    std::wstring root = self;
    root.resize(root.find_last_of(L'\\'));
    const std::wstring game = root + L"\\game", data = root + L"\\data";

    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::wstring disc, options;
    bool only = false, prepare = false;
    for (int i = 1; i < argc; ++i) {
        if (i == 1 && argv[i][0] != L'-') {
            wchar_t full[32768];
            GetFullPathNameW(argv[i], 32768, full, nullptr);
            disc = full;
        } else if (!std::wcscmp(argv[i], L"--setup-only")) only = true;
        else if (!std::wcscmp(argv[i], L"--prepare")) only = prepare = true;
        else if (!std::wcsncmp(argv[i], L"--game=", 7)) disc = argv[i] + 7;
        else options += L" " + quote(argv[i]);
    }

    if (prepare) {                                           // for a launcher: no window, progress lines on its pipe
        std::wstring cmd = quote(data + L"\\python\\python.exe") + L" -I -u " + quote(data + L"\\setup.py") + L" --prepare";
        if (!disc.empty()) cmd += L" " + quote(disc);
        HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
        if (out) SetHandleInformation(out, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
        return run(cmd, data, out, CREATE_NO_WINDOW);
    }

    const std::string version = read_small(root + L"\\VERSION");
    if (version.empty() || !exists(data + L"\\setup.py")) {
        MessageBoxW(nullptr, L"Files are missing. Extract the whole zip to a folder and start it from there.", TITLE, MB_ICONERROR);
        return 1;
    }
    if (read_small(game + L"\\built.txt") != version || !exists(game + L"\\wiiboot.exe")) {
        if (disc.empty() && !exists(game + L"\\extract")) {
            if (MessageBoxW(nullptr,
                    L"First start: the game is built from your own copy of Super Mario Galaxy 2 "
                    L"(USA, SB4E01). It takes a few minutes and about 2.5 GB, and happens only once.\n\n"
                    L"Choose your disc image (.iso, .wbfs, .rvz or .wia) next.",
                    TITLE, MB_OKCANCEL | MB_ICONINFORMATION) != IDOK) return 0;
            wchar_t file[32768] = L"";
            OPENFILENAMEW o{}; o.lStructSize = sizeof o;
            o.lpstrFilter = L"Wii disc images\0*.iso;*.wbfs;*.rvz;*.wia\0All files\0*.*\0";
            o.lpstrFile = file; o.nMaxFile = 32768;
            o.lpstrTitle = L"Your Super Mario Galaxy 2 (USA) disc image";
            o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
            if (!GetOpenFileNameW(&o)) return 0;
            disc = file;
        }
        std::wstring cmd = quote(data + L"\\python\\python.exe") + L" -I " + quote(data + L"\\setup.py");
        if (!disc.empty()) cmd += L" " + quote(disc);
        if (only) cmd += L" --no-pause";
        int code = run(cmd, data, nullptr, only ? CREATE_NO_WINDOW : CREATE_NEW_CONSOLE);
        const std::wstring old = root + L"\\update\\old";
        const std::string before = read_small(old + L"\\VERSION");
        if (code && !only && !before.empty() && exists(game + L"\\wiiboot.exe") &&
            MessageBoxW(nullptr, (L"The new version could not be built. Go back to version " + std::wstring(before.begin(), before.end()) +
                                  L"?\n\nYour saves and settings are as they were.").c_str(), TITLE, MB_YESNO | MB_ICONWARNING) == IDYES) {
            if (exists(root + L"\\update\\failed")) quiet(L"cmd.exe /d /c rmdir /s /q failed", root + L"\\update");
            if (swap(root, old, root + L"\\update\\failed")) {
                HANDLE h = CreateFileW((game + L"\\built.txt").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
                DWORD n;
                if (h != INVALID_HANDLE_VALUE) { WriteFile(h, before.data(), (DWORD)before.size(), &n, nullptr); CloseHandle(h); }
                return start_again(root, options) ? 0 : 1;
            }
            MessageBoxW(nullptr, L"The files could not be put back. Download the version you had and extract it over this folder.", TITLE, MB_ICONERROR);
        }
        if (code) return code;                                // the console has told why
    }
    if (only) return 0;

    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
    HANDLE log = CreateFileW((game + L"\\game.log").c_str(), GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, 0, nullptr);
    if (log == INVALID_HANDLE_VALUE) {
        MessageBoxW(nullptr, L"Cannot write to the game folder. Is the game already open, or the folder read-only?", TITLE, MB_ICONERROR);
        return 1;
    }
    if (exists(root + L"\\update")) quiet(L"cmd.exe /d /c rmdir /s /q update", root);   // this version is built: the old one can go
    const std::wstring wanted = options;
    wchar_t theirs[8] = L"";
    GetEnvironmentVariableW(L"RECOMPLAUNCHER", theirs, 8);
    const bool ours = std::wcscmp(theirs, L"1") != 0;
    SetEnvironmentVariableW(L"WIIKIT_UPDATE", ours ? (std::wstring(REPO) + L"|" + std::wstring(version.begin(), version.end()) + L"|" + root).c_str() : nullptr);
    wchar_t mode[32] = L"";
    GetEnvironmentVariableW(L"RECOMPLAUNCHER_MODE", mode, 32);       // the RecompLauncher's couch mode fills the screen
    if (!std::wcscmp(mode, L"bigpicture")) options += L" --fullscreen";
    SetEnvironmentVariableW(L"WIIKIT_LAUNCHER", L"1");               // the menu's Restart: exit code 75, and the game starts again here
    int code;
    do code = run(quote(game + L"\\wiiboot.exe") + L" extract --symbols symbols.tsv --nand nand" + options,
                  game, log, CREATE_NO_WINDOW);
    while (code == 75);
    CloseHandle(log);
    if (code == 76 && ours) {
        const wchar_t* wrong = install(root, game);
        if (wrong) MessageBoxW(nullptr, (std::wstring(L"The update was not installed. ") + wrong + L"\n\nThe version you had opens again.").c_str(), TITLE, MB_ICONWARNING);
        return start_again(root, wanted) ? 0 : 1;
    }
    if (code)
        MessageBoxW(nullptr, L"The game stopped with an error. The details are in game\\game.log.", TITLE, MB_ICONERROR);
    return code;
}
