// SMG2WiiRecomp.exe: the first start builds the game from the player's own
// disc (data/setup.py, in a console); every start after that just plays.
//
//     SMG2WiiRecomp.exe [DISC] [--setup-only] [wiiboot options...]
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <cwchar>
#include <string>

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
        if (code) return code;                                // the console has told why
    }
    if (only) return 0;

    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
    HANDLE log = CreateFileW((game + L"\\game.log").c_str(), GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, 0, nullptr);
    if (log == INVALID_HANDLE_VALUE) {
        MessageBoxW(nullptr, L"Cannot write to the game folder. Is the game already open, or the folder read-only?", TITLE, MB_ICONERROR);
        return 1;
    }
    wchar_t mode[32] = L"";
    GetEnvironmentVariableW(L"RECOMPLAUNCHER_MODE", mode, 32);       // the RecompLauncher's couch mode fills the screen
    if (!std::wcscmp(mode, L"bigpicture")) options += L" --fullscreen";
    SetEnvironmentVariableW(L"WIIKIT_LAUNCHER", L"1");               // the menu's Restart: exit code 75, and the game starts again here
    int code;
    do code = run(quote(game + L"\\wiiboot.exe") + L" extract --symbols symbols.tsv --nand nand" + options,
                  game, log, CREATE_NO_WINDOW);
    while (code == 75);
    CloseHandle(log);
    if (code)
        MessageBoxW(nullptr, L"The game stopped with an error. The details are in game\\game.log.", TITLE, MB_ICONERROR);
    return code;
}
