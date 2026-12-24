// PES2 Setup: picks your disc image, builds the game on this PC and makes the folder with PES2.exe. It contains nothing of the game.
// The work is done by scripts/make-game.sh; this window starts it and shows how far it is.
// For tests: "PES2 Setup.exe" --auto <image> <folder> runs without a question and ends with the script's exit code.
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <string>
#include <thread>
namespace fs = std::filesystem;

enum { kIso = 100, kIsoPick, kOut, kOutPick, kShortcut, kButtons, kNames, kBuild, kPlay };
constexpr UINT kLine = WM_APP + 1, kDone = WM_APP + 2;
HWND g_window, g_iso, g_out, g_shortcut, g_buttons, g_names, g_build, g_play, g_bar, g_status, g_log, g_iso_pick, g_out_pick;
HANDLE g_job;
std::atomic<bool> g_busy{false};
bool g_auto = false;
int g_result = 1, g_step = 0, g_scale = 96;
fs::path g_root;

int px(int v) { return MulDiv(v, g_scale, 96); }
std::wstring text_of(HWND h) { std::wstring s(GetWindowTextLengthW(h), 0); GetWindowTextW(h, s.data(), static_cast<int>(s.size()) + 1); return s; }
std::wstring wide(const std::string &s) {
    std::wstring w(MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0), 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), static_cast<int>(w.size()));
    return w;
}

// The boot program's name in the image's top folder: tells a wrong disc at once, before anything is downloaded.
bool right_disc(const std::wstring &path) {
    FILE *f = _wfopen(path.c_str(), L"rb");
    if (!f) return false;
    unsigned char head[2048]; std::string folder; bool ok = false;
    if (!_fseeki64(f, 16 * 2048, SEEK_SET) && fread(head, 1, 2048, f) == 2048 && !memcmp(head + 1, "CD001", 5)) {
        const auto le = [&](int o) { return head[o] | head[o + 1] << 8 | head[o + 2] << 16 | static_cast<unsigned>(head[o + 3]) << 24; };
        folder.resize(std::min(le(166), 1u << 20));
        _fseeki64(f, static_cast<long long>(le(158)) * 2048, SEEK_SET);
        folder.resize(fread(folder.data(), 1, folder.size(), f));
        ok = folder.find("SLES_511.14") != std::string::npos;
    }
    fclose(f);
    return ok;
}

// Runs a program without a console, hands each line of its output to the window, returns its exit code.
int run(std::wstring command, const fs::path &folder) {
    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
    HANDLE rd, wr;
    if (!CreatePipe(&rd, &wr, &sa, 0)) return 1;
    SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);
    HANDLE nul = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
    STARTUPINFOW si{}; si.cb = sizeof si; si.dwFlags = STARTF_USESTDHANDLES; si.hStdInput = nul; si.hStdOutput = si.hStdError = wr;
    PROCESS_INFORMATION pi{};
    const BOOL ok = CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED, nullptr, folder.c_str(), &si, &pi);
    CloseHandle(wr); CloseHandle(nul);
    if (!ok) { CloseHandle(rd); return 1; }
    AssignProcessToJobObject(g_job, pi.hProcess);  // closing the window ends what it started
    ResumeThread(pi.hThread);
    std::string line; char buf[4096]; DWORD got;
    while (ReadFile(rd, buf, sizeof buf, &got, nullptr) && got)
        for (DWORD i = 0; i < got; ++i) {
            if (buf[i] != '\n' && buf[i] != '\r') { line += buf[i]; continue; }
            if (!line.empty()) SendMessageW(g_window, kLine, 0, reinterpret_cast<LPARAM>(&line));
            line.clear();
        }
    if (!line.empty()) SendMessageW(g_window, kLine, 0, reinterpret_cast<LPARAM>(&line));
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1; GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess); CloseHandle(rd);
    return static_cast<int>(code);
}

void work(std::wstring iso, std::wstring out) {
    const fs::path engine = g_root / L"engine", bash = engine / L"tools/portable/mingit/usr/bin/bash.exe";
    int code = 0;
    if (!fs::exists(bash)) {
        std::string first = "@step 1 Downloading the build tools (about 285 MB, once)";
        SendMessageW(g_window, kLine, 0, reinterpret_cast<LPARAM>(&first));
        // the toolkit's own script; -ExecutionPolicy Bypass holds for this one start and changes nothing on the PC
        code = run(L"powershell.exe -NoProfile -ExecutionPolicy Bypass -File \"" + (engine / L"scripts/portable.ps1").wstring() + L"\" -ForApp", engine);
    }
    if (!code) code = run(L"\"" + bash.wstring() + L"\" -c 'PATH=/usr/bin:$PATH exec bash \"$0\" \"$@\"' \"" + (g_root / L"scripts/make-game.sh").generic_wstring() +
                          L"\" \"" + fs::path(iso).generic_wstring() + L"\" \"" + fs::path(out).generic_wstring() + L"\"", g_root);
    PostMessageW(g_window, kDone, code, 0);
}

void show_line(const std::string &line) {
    int done = 0, total = 0, step = 0, at = 0;
    long long got = 0, size = 0;
    if (sscanf(line.c_str(), "@app download %lld %lld", &got, &size) == 2) {
        if (size > 0) SendMessageW(g_bar, PBM_SETPOS, 20 + static_cast<int>(80 * got / size), 0);
        return;
    }
    if (sscanf(line.c_str(), "@step %d %n", &step, &at) == 1) {
        static const int kFrom[] = {0, 20, 100, 110, 800, 960, 1000};
        g_step = step;
        SetWindowTextW(g_status, wide(line.substr(at)).c_str());
        if (step >= 1 && step <= 6) SendMessageW(g_bar, PBM_SETPOS, kFrom[step], 0);
    } else if (sscanf(line.c_str(), "[%d/%d]", &done, &total) == 2 && total > 0) {
        if (g_step == 3 && total > 20) SendMessageW(g_bar, PBM_SETPOS, 400 + 400 * done / total, 0);
        return;
    }
    if (g_auto) { printf("%s\n", line.c_str()); fflush(stdout); }
    const std::wstring w = wide(line) + L"\r\n";
    SendMessageW(g_log, EM_SETSEL, 0x7FFFFFFF, 0x7FFFFFFF);
    SendMessageW(g_log, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(w.c_str()));
}

std::wstring pick(bool folder) {
    std::wstring result; IFileOpenDialog *d = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&d)))) return result;
    const COMDLG_FILTERSPEC types[] = {{L"PS2 disc image (*.iso)", L"*.iso"}};
    if (folder) d->SetOptions(FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM); else d->SetFileTypes(1, types);
    IShellItem *item = nullptr; PWSTR path = nullptr;
    if (SUCCEEDED(d->Show(g_window)) && SUCCEEDED(d->GetResult(&item))) {
        if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) { result = path; CoTaskMemFree(path); }
        item->Release();
    }
    d->Release();
    return result;
}

void make_shortcut(const fs::path &exe) {
    PWSTR desktop = nullptr; IShellLinkW *link = nullptr; IPersistFile *file = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Desktop, 0, nullptr, &desktop)) && SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&link)))) {
        link->SetPath(exe.c_str()); link->SetWorkingDirectory(exe.parent_path().c_str());
        if (SUCCEEDED(link->QueryInterface(IID_PPV_ARGS(&file)))) { file->Save((fs::path(desktop) / L"PES2.lnk").c_str(), TRUE); file->Release(); }
        link->Release();
    }
    CoTaskMemFree(desktop);
}

// The two mod boxes show what the game in the chosen folder uses now; a new folder starts with both off.
void read_mods() {
    bool buttons = false, names = false;
    if (FILE *f = _wfopen((fs::path(text_of(g_out)) / L"data/keys.ini").c_str(), L"r")) {
        char line[512], value[32];
        while (fgets(line, sizeof line, f)) {
            if (sscanf(line, "button_icons = %31s", value) == 1) buttons = !strcmp(value, "steamdeck");
            else if (sscanf(line, "real_names = %31s", value) == 1) names = !strcmp(value, "on");
        }
        fclose(f);
    }
    SendMessageW(g_buttons, BM_SETCHECK, buttons ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_names, BM_SETCHECK, names ? BST_CHECKED : BST_UNCHECKED, 0);
}

void start() {
    const std::wstring iso = text_of(g_iso), out = text_of(g_out);
    const wchar_t *problem = nullptr;
    if (iso.empty() || !fs::is_regular_file(iso)) problem = L"Choose the disc image of your own copy of Pro Evolution Soccer 2 first.";
    else if (!right_disc(iso)) problem = L"This is not the European PS2 disc of Pro Evolution Soccer 2 (SLES-51114).\n\nOther releases of the game do not work.";
    else if (out.empty()) problem = L"Choose a folder for the game.";
    else if (!fs::exists(g_root / L"scripts/make-game.sh") || !fs::exists(g_root / L"engine/scripts/port.sh")) problem = L"Files are missing next to PES2 Setup.exe. Unpack the whole zip first, then start it from the unpacked folder.";
    if (problem) {
        if (g_auto) { fprintf(stderr, "%ls\n", problem); PostQuitMessage(1); }
        else MessageBoxW(g_window, problem, L"Pro Evolution Soccer 2 Setup", MB_OK | MB_ICONWARNING);
        return;
    }
    if (!g_auto) {  // make-game.sh writes them into keys.ini; --auto passes on what the caller set
        std::wstring mods;
        if (SendMessageW(g_buttons, BM_GETCHECK, 0, 0) == BST_CHECKED) mods += L" buttons";
        if (SendMessageW(g_names, BM_GETCHECK, 0, 0) == BST_CHECKED) mods += L" names";
        SetEnvironmentVariableW(L"PES2_MODS", mods.empty() ? L"none" : mods.c_str());
    }
    g_busy = true;
    for (HWND h : {g_iso, g_out, g_iso_pick, g_out_pick, g_buttons, g_names, g_build, g_play}) EnableWindow(h, FALSE);
    std::thread(work, iso, out).detach();
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case kLine: show_line(*reinterpret_cast<std::string *>(l)); return 0;
    case kDone: {
        g_busy = false; g_result = static_cast<int>(w);
        if (g_auto) { PostQuitMessage(g_result); return 0; }
        for (HWND c : {g_iso, g_out, g_iso_pick, g_out_pick, g_buttons, g_names, g_build}) EnableWindow(c, TRUE);
        const fs::path exe = fs::path(text_of(g_out)) / L"PES2.exe";
        if (w == 0) {
            if (SendMessageW(g_shortcut, BM_GETCHECK, 0, 0) == BST_CHECKED) make_shortcut(exe);
            SetWindowTextW(g_status, L"Done. Your game is ready to play."); EnableWindow(g_play, TRUE);
        } else SetWindowTextW(g_status, L"It did not work. The last lines below say why.");
        return 0;
    }
    case WM_COMMAND:
        if (HIWORD(w) != BN_CLICKED) break;
        if (LOWORD(w) == kIsoPick) { if (auto p = pick(false); !p.empty()) SetWindowTextW(g_iso, p.c_str()); }
        else if (LOWORD(w) == kOutPick) { if (auto p = pick(true); !p.empty()) { SetWindowTextW(g_out, (fs::path(p) / L"PES2").c_str()); read_mods(); } }
        else if (LOWORD(w) == kBuild) start();
        else if (LOWORD(w) == kPlay) { const fs::path f = text_of(g_out); ShellExecuteW(h, L"open", (f / L"PES2.exe").c_str(), nullptr, f.c_str(), SW_SHOW); }
        return 0;
    case WM_CTLCOLORSTATIC: SetBkMode(reinterpret_cast<HDC>(w), TRANSPARENT); return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_WINDOW));
    case WM_CLOSE:
        if (g_busy && MessageBoxW(h, L"The game is still being built. Stop and close?", L"Pro Evolution Soccer 2 Setup", MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;
        DestroyWindow(h); return 0;
    case WM_DESTROY: PostQuitMessage(g_result); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    INITCOMMONCONTROLSEX cc{sizeof cc, ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES}; InitCommonControlsEx(&cc);
    std::wstring self(32768, 0); self.resize(GetModuleFileNameW(nullptr, self.data(), 32768)); g_root = fs::path(self).parent_path();
    int argc = 0; wchar_t **argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    g_auto = argc == 4 && !wcscmp(argv[1], L"--auto");
    g_job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{}; limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(g_job, JobObjectExtendedLimitInformation, &limits, sizeof limits);
    g_scale = GetDpiForSystem();
    WNDCLASSW wc{}; wc.lpfnWndProc = proc; wc.hInstance = instance; wc.lpszClassName = L"PES2Setup"; wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1)); wc.hCursor = LoadCursor(nullptr, IDC_ARROW); RegisterClassW(&wc);
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT r{0, 0, px(620), px(574)}; AdjustWindowRect(&r, style, FALSE);
    g_window = CreateWindowW(L"PES2Setup", L"Pro Evolution Soccer 2 Setup (unofficial fan project)", style, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, nullptr, nullptr, instance, nullptr);
    const auto font = [&](int size, int weight) { return CreateFontW(-MulDiv(size, g_scale, 72), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"); };
    HFONT normal = font(9, FW_NORMAL), big = font(18, FW_SEMIBOLD), bold = font(9, FW_SEMIBOLD);
    const auto add = [&](const wchar_t *cls, const wchar_t *txt, DWORD st, int x, int y, int cx, int cy, int id = 0, DWORD ex = 0, HFONT f = nullptr) {
        HWND c = CreateWindowExW(ex, cls, txt, WS_CHILD | WS_VISIBLE | st, px(x), px(y), px(cx), px(cy), g_window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance, nullptr);
        SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(f ? f : normal), TRUE); return c;
    };
    add(L"STATIC", L"Pro Evolution Soccer 2", SS_NOPREFIX, 24, 16, 572, 36, 0, 0, big);
    add(L"STATIC", L"Builds the game on this PC from your own disc. Fan-made, not affiliated with its makers.", SS_NOPREFIX, 24, 54, 572, 20);
    add(L"STATIC", L"Disc image of your European PS2 copy (SLES-51114)", 0, 24, 88, 572, 18, 0, 0, bold);
    g_iso = add(L"EDIT", g_auto ? argv[2] : L"", WS_TABSTOP | ES_AUTOHSCROLL, 24, 108, 464, 24, kIso, WS_EX_CLIENTEDGE);
    g_iso_pick = add(L"BUTTON", L"Browse...", WS_TABSTOP, 496, 107, 100, 26, kIsoPick);
    add(L"STATIC", L"Folder for the game", 0, 24, 144, 572, 18, 0, 0, bold);
    g_out = add(L"EDIT", g_auto ? argv[3] : (g_root / L"PES2").c_str(), WS_TABSTOP | ES_AUTOHSCROLL, 24, 164, 464, 24, kOut, WS_EX_CLIENTEDGE);
    g_out_pick = add(L"BUTTON", L"Browse...", WS_TABSTOP, 496, 163, 100, 26, kOutPick);
    add(L"STATIC", L"Optional mods (you can change them later in data\\keys.ini)", 0, 24, 200, 572, 18, 0, 0, bold);
    g_buttons = add(L"BUTTON", L"Steam Deck buttons: A, B, X, Y in the help lines", WS_TABSTOP | BS_AUTOCHECKBOX, 24, 220, 572, 22, kButtons);
    g_names = add(L"BUTTON", L"Real player names: Ronaldo instead of Radolno", WS_TABSTOP | BS_AUTOCHECKBOX, 24, 242, 572, 22, kNames);
    g_shortcut = add(L"BUTTON", L"Add a desktop shortcut", WS_TABSTOP | BS_AUTOCHECKBOX, 24, 274, 260, 22, kShortcut);
    g_build = add(L"BUTTON", L"Build the game", WS_TABSTOP | BS_DEFPUSHBUTTON, 344, 274, 144, 32, kBuild);
    g_play = add(L"BUTTON", L"Play", WS_TABSTOP | WS_DISABLED, 496, 274, 100, 32, kPlay);
    g_status = add(L"STATIC", L"The first build takes a few minutes and needs about 7 GB of free space.", 0, 24, 318, 572, 20);
    g_bar = add(PROGRESS_CLASSW, L"", 0, 24, 340, 572, 16); SendMessageW(g_bar, PBM_SETRANGE32, 0, 1000);
    g_log = add(L"EDIT", L"", WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL, 24, 368, 572, 186, 0, WS_EX_CLIENTEDGE);
    SendMessageW(g_log, EM_SETLIMITTEXT, 1 << 22, 0);
    read_mods();
    EnableWindow(g_play, fs::exists(g_root / L"PES2/PES2.exe"));
    if (g_auto) { AttachConsole(ATTACH_PARENT_PROCESS); start(); } else ShowWindow(g_window, show);
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) if (!IsDialogMessageW(g_window, &msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return static_cast<int>(msg.wParam);
}
