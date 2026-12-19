#include "app.h"
#include <shellapi.h>
#include <dwmapi.h>

/* Arrows, Win and the media/volume keys are extended keys; without the flag Left/Right read as numpad. */
static DWORD ext_flag(WORD vk) {
    switch (vk) {
    case VK_LEFT: case VK_RIGHT: case VK_LWIN:
    case VK_MEDIA_PLAY_PAUSE: case VK_VOLUME_MUTE:
        return KEYEVENTF_EXTENDEDKEY;
    }
    return 0;
}

static void send_keys(const WORD *vks, int n) {
    INPUT in[8] = {0};
    int k = 0;
    if (n > 4) n = 4;
    for (int i = 0; i < n; i++) {
        in[k].type = INPUT_KEYBOARD; in[k].ki.wVk = vks[i]; in[k].ki.dwFlags = ext_flag(vks[i]); k++;
    }
    for (int i = n - 1; i >= 0; i--) {
        in[k].type = INPUT_KEYBOARD; in[k].ki.wVk = vks[i]; in[k].ki.dwFlags = ext_flag(vks[i]) | KEYEVENTF_KEYUP; k++;
    }
    SendInput(k, in, sizeof(INPUT));
}

#define KEYS(...) do { WORD k_[] = { __VA_ARGS__ }; send_keys(k_, (int)(sizeof k_ / sizeof k_[0])); } while (0)

/* The screen saver chosen in Settings, started by Windows itself so "On resume, display logon screen" still
   locks the PC. When none is chosen (the Windows 11 default), Ribbons runs directly: no lock setting applies. */
static void start_screensaver(void) {
    wchar_t path[MAX_PATH] = L"", active[8] = L"0";
    DWORD sz = sizeof path, asz = sizeof active;
    static const wchar_t DESK[] = L"Control Panel\\Desktop";
    int chosen = RegGetValueW(HKEY_CURRENT_USER, DESK, L"SCRNSAVE.EXE", RRF_RT_REG_SZ, NULL, path, &sz) == ERROR_SUCCESS
                 && path[0];
    RegGetValueW(HKEY_CURRENT_USER, DESK, L"ScreenSaveActive", RRF_RT_REG_SZ, NULL, active, &asz);
    if (chosen && active[0] == L'1') { DefWindowProcW(g_host, WM_SYSCOMMAND, SC_SCREENSAVE, 0); return; }
    if (!chosen || GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) {
        UINT n = GetSystemDirectoryW(path, MAX_PATH - 16);
        if (!n || n >= MAX_PATH - 16) return;
        lstrcatW(path, L"\\Ribbons.scr");
    }
    SHELLEXECUTEINFOW se = { sizeof se };
    se.fMask = SEE_MASK_FLAG_NO_UI;
    se.lpFile = path;
    se.lpParameters = L"/s";
    se.nShow = SW_SHOWNORMAL;
    ShellExecuteExW(&se);
}

/* The taskbar, the desktop, Task View, Start, flyouts: windows of Explorer's shell, not apps. With any_explorer,
   every window of the Explorer process counts (fine for the full-screen test, wrong for Hide Others). */
static int is_shell_window(HWND w, int any_explorer) {
    if (!w || w == GetShellWindow() || w == GetDesktopWindow()) return 1;
    wchar_t cls[64];
    if (GetClassNameW(w, cls, 64) &&
        (!lstrcmpW(cls, L"Progman") || !lstrcmpW(cls, L"WorkerW") || !lstrcmpW(cls, L"Shell_TrayWnd") ||
         !lstrcmpW(cls, L"Shell_SecondaryTrayWnd") || !lstrcmpW(cls, L"XamlExplorerHostIslandWindow") ||
         !lstrcmpW(cls, L"MultitaskingViewFrame") || !lstrcmpW(cls, L"Windows.UI.Core.CoreWindow")))
        return 1;
    if (!any_explorer) return 0;   /* File Explorer folder windows share Explorer's process */
    DWORD pid = 0, shell = 0;
    GetWindowThreadProcessId(w, &pid);
    GetWindowThreadProcessId(GetShellWindow(), &shell);
    return shell && pid == shell;
}

static HWND g_keep;
static BOOL CALLBACK minimize_others(HWND w, LPARAM lp) {
    (void)lp;
    if (w == g_keep || !IsWindowVisible(w) || IsIconic(w)) return TRUE;
    if (GetWindow(w, GW_OWNER)) return TRUE;
    LONG ex = GetWindowLongW(w, GWL_EXSTYLE), st = GetWindowLongW(w, GWL_STYLE);
    if ((ex & WS_EX_TOOLWINDOW) || !(st & WS_MINIMIZEBOX)) return TRUE;
    int cloaked = 0;
    if (SUCCEEDED(DwmGetWindowAttribute(w, DWMWA_CLOAKED, &cloaked, sizeof cloaked)) && cloaked) return TRUE;
    ShowWindowAsync(w, SW_MINIMIZE);
    return TRUE;
}

/* A brief white flash over one monitor that fades out, so a screenshot feels taken.
   Click-through, never takes focus, and destroys itself after ~0.13 s (alpha 150, -20 every 16 ms tick). */
#define FLASH_START 150   /* alpha 0..255 */
#define FLASH_STEP  20
static LRESULT CALLBACK flash_proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_TIMER) {
        int a = (int)GetWindowLongPtrW(w, GWLP_USERDATA) - FLASH_STEP;
        if (a <= 0) { KillTimer(w, 1); DestroyWindow(w); return 0; }
        SetWindowLongPtrW(w, GWLP_USERDATA, a);
        SetLayeredWindowAttributes(w, 0, (BYTE)a, LWA_ALPHA);
        return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

static void flash(const RECT *r) {
    BOOL anim = TRUE;   /* respect Settings > Accessibility > Animation effects */
    if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &anim, 0) && !anim) return;
    static ATOM cls;
    if (!cls) {
        WNDCLASSW wc = { 0 };
        wc.lpfnWndProc = flash_proc;
        wc.hInstance = g_inst;
        wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
        wc.lpszClassName = L"CornersFlash";
        cls = RegisterClassW(&wc);
        if (!cls) return;
    }
    HWND w = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                             L"CornersFlash", L"", WS_POPUP, r->left, r->top,
                             r->right - r->left, r->bottom - r->top, NULL, NULL, g_inst, NULL);
    if (!w) return;
    SetWindowLongPtrW(w, GWLP_USERDATA, FLASH_START);
    SetLayeredWindowAttributes(w, 0, FLASH_START, LWA_ALPHA);
    ShowWindow(w, SW_SHOWNOACTIVATE);
    SetTimer(w, 1, 16, NULL);
}

/* Copies the whole screen the cursor is on to the clipboard.
   No file, no editor: paste it anywhere to crop. The cursor itself is not captured. */
static void screenshot_to_clipboard(void) {
    POINT pt; GetCursorPos(&pt);
    MONITORINFO mi = { sizeof mi };
    if (!GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST), &mi)) return;
    RECT r = mi.rcMonitor;
    int w = r.right - r.left, h = r.bottom - r.top;
    HDC screen = GetDC(NULL), mem = CreateCompatibleDC(screen);
    HBITMAP bmp = CreateCompatibleBitmap(screen, w, h);
    int ok = 0;
    if (mem && bmp) {
        HGDIOBJ old = SelectObject(mem, bmp);
        ok = BitBlt(mem, 0, 0, w, h, screen, r.left, r.top, SRCCOPY | CAPTUREBLT);
        SelectObject(mem, old);
    }
    if (mem) DeleteDC(mem);
    ReleaseDC(NULL, screen);
    int open = 0;   /* clipboard managers and Office hold it for a few ms at times */
    for (int i = 0; ok && !open && i < 6; i++) { open = OpenClipboard(g_host); if (!open) Sleep(15); }
    if (open) {
        EmptyClipboard();
        if (SetClipboardData(CF_BITMAP, bmp)) { bmp = NULL; flash(&r); }   /* clipboard owns it now */
        CloseClipboard();
    }
    if (bmp) DeleteObject(bmp);
}

void run_action(Action a) {
    switch (a) {
    case ACT_ALLWINDOWS:    KEYS(VK_LWIN, VK_TAB); break;
    case ACT_DESKTOP:       KEYS(VK_LWIN, 'D'); break;
    case ACT_STARTMENU:     KEYS(VK_LWIN); break;
    case ACT_NOTIFICATIONS: KEYS(VK_LWIN, 'N'); break;
    case ACT_NEXTDESKTOP:   KEYS(VK_LWIN, VK_CONTROL, VK_RIGHT); break;
    case ACT_PREVDESKTOP:   KEYS(VK_LWIN, VK_CONTROL, VK_LEFT); break;
    case ACT_QUICKSETTINGS: KEYS(VK_LWIN, 'A'); break;
    case ACT_WIDGETS:       KEYS(VK_LWIN, 'W'); break;
    case ACT_SEARCH:        KEYS(VK_LWIN, 'S'); break;
    case ACT_EXPLORER:      KEYS(VK_LWIN, 'E'); break;
    case ACT_SCREENSHOT:    screenshot_to_clipboard(); break;
    case ACT_CLIPBOARD:     KEYS(VK_LWIN, 'V'); break;
    case ACT_TASKMANAGER:   KEYS(VK_CONTROL, VK_SHIFT, VK_ESCAPE); break;
    case ACT_PLAYPAUSE:     KEYS(VK_MEDIA_PLAY_PAUSE); break;
    case ACT_MUTE:          KEYS(VK_VOLUME_MUTE); break;
    case ACT_SCREENSAVER:   start_screensaver(); break;
    case ACT_MONITORSOFF:  PostMessageW(HWND_BROADCAST, WM_SYSCOMMAND, SC_MONITORPOWER, 2); break;
    case ACT_LOCK:         LockWorkStation(); break;
    case ACT_HIDEOTHERS:
        g_keep = GetAncestor(GetForegroundWindow(), GA_ROOTOWNER);
        if (g_keep && !is_shell_window(g_keep, 0)) EnumWindows(minimize_others, 0);   /* no app in front: do nothing */
        break;
    default: break;
    }
}

/* Is a full-screen app (game, video, slideshow) in front on the primary screen, where the corners are?
   Shell surfaces such as Task View cover the whole screen too, but they are not apps: a corner must still
   work there (for example to close Task View with the same corner). */
int foreground_is_fullscreen(void) {
    HWND w = GetForegroundWindow();
    if (is_shell_window(w, 1)) return 0;
    MONITORINFO mi = { sizeof mi };
    if (!GetMonitorInfoW(MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST), &mi) || !(mi.dwFlags & MONITORINFOF_PRIMARY))
        return 0;   /* full screen on another monitor does not block the primary screen's corners */
    QUERY_USER_NOTIFICATION_STATE st;
    if (SUCCEEDED(SHQueryUserNotificationState(&st)) &&
        (st == QUNS_BUSY || st == QUNS_RUNNING_D3D_FULL_SCREEN || st == QUNS_PRESENTATION_MODE))
        return 1;
    RECT r;
    return GetWindowRect(w, &r) && EqualRect(&r, &mi.rcMonitor);
}
