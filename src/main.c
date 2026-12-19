/* Corners: tray app core. One 100 ms coalescable timer, no hooks. */
#include "app.h"
#include <shellapi.h>
#include <shlobj.h>
#include <commctrl.h>
#include <psapi.h>
#include <windowsx.h>
#include <string.h>

#define TICK_MS     100
#define MARGIN_PX   2
#define WM_TRAY     (WM_APP + 1)
#define WM_SHOWSET  (WM_APP + 2)
#define WM_QUITAPP  (WM_APP + 3)
#define ID_TIMER    1
#define ID_TRAYRETRY 2
#define ID_SETTINGS 10
#define ID_PAUSE    11
#define ID_QUIT     12
static const wchar_t CLASS_NAME[] = L"CornersHotCornersHost";

Config    g_cfg;
HINSTANCE g_inst;
HWND             g_host;
static TickState g_tick = { C_NONE, 0, 0 };
static RECT      g_screen;
static UINT      g_taskbar_created;
static wchar_t   g_ini[MAX_PATH], g_ini_tmp[MAX_PATH];
static int       g_tray_tries;   /* NIM_ADD retries left after a failure at sign-in */

/* ---------- config file ---------- */
static void config_load(void) {
    config_default(&g_cfg);
    HANDLE f = CreateFileW(g_ini, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return;
    static char buf[8192];   /* the app writes ~100 bytes; room for hand-added comments */
    DWORD n = 0;
    if (ReadFile(f, buf, sizeof buf - 1, &n, NULL)) {
        buf[n] = 0;
        if (n == sizeof buf - 1) { char *cut = strrchr(buf, '\n'); if (cut) cut[1] = 0; }   /* drop a cut last line */
        config_parse(&g_cfg, buf);
    }
    CloseHandle(f);
}

/* Written to corners.ini.tmp and then moved over corners.ini, so a crash or a full disk mid-write never
   leaves an empty or half-written file. */
void config_save(void) {
    char buf[512];
    int n = config_write(&g_cfg, buf, sizeof buf);
    if (n <= 0 || !g_ini[0]) return;
    HANDLE f = CreateFileW(g_ini_tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD w = 0;
    BOOL ok = WriteFile(f, buf, (DWORD)n, &w, NULL) && w == (DWORD)n && FlushFileBuffers(f);
    CloseHandle(f);
    if (!ok || !MoveFileExW(g_ini_tmp, g_ini, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        DeleteFileW(g_ini_tmp);
}

/* corners.ini next to the exe. Returns 0 if the path does not fit (the app then runs with defaults, unsaved). */
static int ini_paths(void) {
    wchar_t exe[MAX_PATH];
    DWORD len = GetModuleFileNameW(NULL, exe, MAX_PATH);
    if (!len || len >= MAX_PATH) return 0;
    wchar_t *slash = wcsrchr(exe, L'\\');
    if (!slash) return 0;
    size_t dir = (size_t)(slash - exe) + 1;
    if (dir + 16 > MAX_PATH) return 0;   /* room for "corners.ini.tmp" */
    memcpy(g_ini, exe, dir * sizeof(wchar_t));
    lstrcpyW(g_ini + dir, L"corners.ini");
    memcpy(g_ini_tmp, exe, dir * sizeof(wchar_t));
    lstrcpyW(g_ini_tmp + dir, L"corners.ini.tmp");
    return 1;
}

/* ---------- theme ---------- */
static DWORD reg_dword(const wchar_t *key, const wchar_t *val, DWORD def) {
    DWORD v = def, sz = sizeof v;
    RegGetValueW(HKEY_CURRENT_USER, key, val, RRF_RT_REG_DWORD, NULL, &v, &sz);
    return v;
}
static const wchar_t PERSONALIZE[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
int system_light_theme(void) { return reg_dword(PERSONALIZE, L"SystemUsesLightTheme", 0) != 0; }
int apps_light_theme(void)   { return reg_dword(PERSONALIZE, L"AppsUseLightTheme", 1) != 0; }
COLORREF accent_color(void) {
    /* stored as ABGR, which matches COLORREF's 0x00BBGGRR layout */
    return reg_dword(L"Software\\Microsoft\\Windows\\DWM", L"AccentColor", 0xFFC06700) & 0x00FFFFFF;
}

/* ---------- autostart (Startup folder shortcut) ---------- */
static int startup_link(wchar_t *out) {
    PWSTR dir;
    if (FAILED(SHGetKnownFolderPath(&FOLDERID_Startup, 0, NULL, &dir))) return 0;
    int ok = lstrlenW(dir) + 13 < MAX_PATH;
    if (ok) { lstrcpyW(out, dir); lstrcatW(out, L"\\Corners.lnk"); }
    CoTaskMemFree(dir);
    return ok;
}
/* Task Manager > Startup apps and Settings > Apps > Startup can switch the shortcut off without deleting it:
   Windows keeps that choice here, by file name. An odd first byte means "disabled". */
static const wchar_t APPROVED[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\StartupFolder";
static int startup_disabled(void) {
    BYTE v[12]; DWORD sz = sizeof v;
    return RegGetValueW(HKEY_CURRENT_USER, APPROVED, L"Corners.lnk", RRF_RT_REG_BINARY, NULL, v, &sz) == ERROR_SUCCESS
           && sz >= 1 && (v[0] & 1);
}
int autostart_get(void) {
    wchar_t p[MAX_PATH];
    return startup_link(p) && GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES && !startup_disabled();
}
void autostart_set(int on) {
    wchar_t lnk[MAX_PATH], exe[MAX_PATH];
    if (!startup_link(lnk)) return;
    if (!on) { DeleteFileW(lnk); return; }
    RegDeleteKeyValueW(HKEY_CURRENT_USER, APPROVED, L"Corners.lnk");   /* clear a "disabled" left by Task Manager */
    DWORD len = GetModuleFileNameW(NULL, exe, MAX_PATH);
    if (!len || len >= MAX_PATH) return;
    if (FAILED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED))) return;
    IShellLinkW *sl;
    if (SUCCEEDED(CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, &IID_IShellLinkW, (void **)&sl))) {
        sl->lpVtbl->SetPath(sl, exe);
        sl->lpVtbl->SetDescription(sl, L"Hot Corners");
        IPersistFile *pf;
        if (SUCCEEDED(sl->lpVtbl->QueryInterface(sl, &IID_IPersistFile, (void **)&pf))) {
            pf->lpVtbl->Save(pf, lnk, TRUE);
            pf->lpVtbl->Release(pf);
        }
        sl->lpVtbl->Release(sl);
    }
    CoUninitialize();
}

/* ---------- tray ---------- */
static void tray(DWORD msg) {
    NOTIFYICONDATAW nid = { sizeof nid };
    nid.hWnd = g_host;
    nid.uID = 1;
    nid.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE | NIF_SHOWTIP;
    nid.uCallbackMessage = WM_TRAY;
    LoadIconMetric(g_inst, MAKEINTRESOURCEW(system_light_theme() ? IDI_TRAY_LIGHT : IDI_TRAY_DARK),
                   LIM_SMALL, &nid.hIcon);
    lstrcpyW(nid.szTip, g_cfg.paused ? L"Hot Corners (paused)" : L"Hot Corners");
    BOOL ok = Shell_NotifyIconW(msg, &nid);
    if (msg == NIM_ADD && !ok) ok = Shell_NotifyIconW(NIM_MODIFY, &nid);   /* already there (Explorer restart) */
    if (msg == NIM_ADD) {
        if (ok) { nid.uVersion = NOTIFYICON_VERSION_4; Shell_NotifyIconW(NIM_SETVERSION, &nid); KillTimer(g_host, ID_TRAYRETRY); }
        else if (g_tray_tries-- > 0) SetTimer(g_host, ID_TRAYRETRY, 2000, NULL);   /* Explorer still busy at sign-in */
        else KillTimer(g_host, ID_TRAYRETRY);
    }
    if (nid.hIcon) DestroyIcon(nid.hIcon);
}

/* At the tray icon's anchor (from NOTIFYICON_VERSION_4), so keyboard use and a top taskbar work too. */
static void tray_menu(int x, int y) {
    enable_dark_menus();
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, ID_SETTINGS, L"Settings…");
    AppendMenuW(m, MF_STRING | (g_cfg.paused ? MF_CHECKED : 0), ID_PAUSE, L"Pause hot corners");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, ID_QUIT, L"Quit Hot Corners");
    SetMenuDefaultItem(m, ID_SETTINGS, FALSE);
    UINT align = GetSystemMetrics(SM_MENUDROPALIGNMENT) ? TPM_RIGHTALIGN : TPM_LEFTALIGN;
    SetForegroundWindow(g_host);
    TrackPopupMenuEx(m, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | align, x, y, g_host, NULL);
    PostMessageW(g_host, WM_NULL, 0, 0);
    DestroyMenu(m);
}

void app_config_changed(void) { tray(NIM_MODIFY); }

void app_trim_memory(void) {
    HANDLE heaps[16];
    DWORD n = GetProcessHeaps(16, heaps);
    for (DWORD i = 0; i < n && i < 16; i++) HeapCompact(heaps[i], 0);   /* decommit freed heap pages */
    EmptyWorkingSet(GetCurrentProcess());
}

/* ---------- the hot path ---------- */
static Rc  g_mons[16];
static int g_nmons;
static BOOL CALLBACK collect_monitor(HMONITOR m, HDC dc, LPRECT r, LPARAM lp) {
    (void)m; (void)dc; (void)lp;
    if (g_nmons < 16) g_mons[g_nmons++] = (Rc){ r->left, r->top, r->right, r->bottom };
    return TRUE;
}

static int g_active_corners = 0xF;   /* corners not touching another monitor */
static void refresh_screen(void) {
    MONITORINFO mi = { sizeof mi };
    POINT origin = { 0, 0 };
    if (GetMonitorInfoW(MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY), &mi)) g_screen = mi.rcMonitor;
    g_nmons = 0;
    EnumDisplayMonitors(NULL, NULL, collect_monitor, 0);
    Rc p = { g_screen.left, g_screen.top, g_screen.right, g_screen.bottom };
    g_active_corners = corner_mask(p, g_mons, g_nmons);
}

static void on_tick(void) {
    POINT p;
    Corner hit = C_NONE;
    if (GetCursorPos(&p))
        hit = corner_at(p.x, p.y, g_screen.left, g_screen.top, g_screen.right, g_screen.bottom, MARGIN_PX);
    if (hit != C_NONE && !(g_active_corners & (1 << hit))) hit = C_NONE;   /* seam with another monitor */
    int buttons = 0, full = 0;
    if (hit != C_NONE && !(hit == g_tick.cur && g_tick.fired)) {  /* extra checks only at a corner */
        /* a held mouse button or modifier key blocks the corner until the pointer leaves: a key combo sent
           on top of a held Ctrl or Shift would turn into a different shortcut */
        buttons = (GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_RBUTTON) | GetAsyncKeyState(VK_MBUTTON) |
                   GetAsyncKeyState(VK_SHIFT) | GetAsyncKeyState(VK_CONTROL) | GetAsyncKeyState(VK_MENU) |
                   GetAsyncKeyState(VK_LWIN) | GetAsyncKeyState(VK_RWIN)) & 0x8000;
        full = g_cfg.act[hit] != ACT_NONE && foreground_is_fullscreen();
    }
    Action a = tick(&g_tick, &g_cfg, hit, buttons != 0, full, TICK_MS);
    if (a != ACT_NONE) run_action(a);
}

static LRESULT CALLBACK host_proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_TIMER:
        if (wp == ID_TRAYRETRY) { KillTimer(w, ID_TRAYRETRY); tray(NIM_ADD); return 0; }
        on_tick();
        return 0;
    case WM_TRAY:
        switch (LOWORD(lp)) {
        case NIN_SELECT: case NIN_KEYSELECT: settings_open(); break;
        case WM_CONTEXTMENU: tray_menu(GET_X_LPARAM(wp), GET_Y_LPARAM(wp)); break;
        }
        return 0;
    case WM_SHOWSET: settings_open(); return 0;
    case WM_QUITAPP: case WM_CLOSE: DestroyWindow(w); return 0;   /* "Corners.exe --quit", installers */
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_SETTINGS: settings_open(); break;
        case ID_PAUSE: g_cfg.paused = !g_cfg.paused; config_save(); tray(NIM_MODIFY); break;
        case ID_QUIT: DestroyWindow(w); break;
        }
        return 0;
    case WM_DISPLAYCHANGE: refresh_screen(); return 0;
    case WM_SETTINGCHANGE:
        refresh_screen();
        if (lp && !lstrcmpW((LPCWSTR)lp, L"ImmersiveColorSet")) tray(NIM_MODIFY);
        return 0;
    case WM_DESTROY: tray(NIM_DELETE); PostQuitMessage(0); return 0;
    default:
        if (m == g_taskbar_created && m) { g_tray_tries = 10; tray(NIM_ADD); return 0; }
    }
    return DefWindowProcW(w, m, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show) {
    (void)prev; (void)show;
    g_inst = inst;
    HANDLE mutex = CreateMutexW(NULL, TRUE, L"Local\\CornersHotCorners.v1");
    int quit = cmd && wcsstr(cmd, L"--quit");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {        /* second launch: open settings in the first, or quit it */
        HWND other = FindWindowW(CLASS_NAME, NULL);
        if (other) {
            DWORD pid = 0;
            GetWindowThreadProcessId(other, &pid);
            if (quit) {   /* clean exit (tray icon removed), used by the installer; waits up to 5 s */
                HANDLE h = OpenProcess(SYNCHRONIZE, FALSE, pid);
                PostMessageW(other, WM_QUITAPP, 0, 0);
                if (h) { WaitForSingleObject(h, 5000); CloseHandle(h); }
            } else {
                AllowSetForegroundWindow(pid);   /* we were just launched by the user, so we may hand over focus */
                PostMessageW(other, WM_SHOWSET, 0, 0);
            }
        }
        if (mutex) CloseHandle(mutex);
        return 0;
    }
    if (quit) { ReleaseMutex(mutex); CloseHandle(mutex); return 0; }   /* nothing running: nothing to quit */
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    if (ini_paths()) config_load(); else config_default(&g_cfg);

    WNDCLASSW wc = { 0 };
    wc.lpfnWndProc = host_proc;
    wc.hInstance = inst;
    wc.lpszClassName = CLASS_NAME;
    RegisterClassW(&wc);
    /* hidden top-level window (not message-only) so it receives TaskbarCreated broadcasts */
    g_host = CreateWindowExW(WS_EX_TOOLWINDOW, CLASS_NAME, L"Corners", WS_POPUP, 0, 0, 0, 0, NULL, NULL, inst, NULL);
    g_taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");
    ChangeWindowMessageFilterEx(g_host, g_taskbar_created, MSGFLT_ALLOW, NULL);

    refresh_screen();
    g_tray_tries = 10;
    tray(NIM_ADD);
    SetCoalescableTimer(g_host, ID_TIMER, TICK_MS, NULL, 50);
    if (cmd && wcsstr(cmd, L"--settings")) settings_open();
    app_trim_memory();

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    ReleaseMutex(mutex);
    return 0;
}
