# Architecture

How Hot Corners (`Corners.exe`) works inside. This page is for contributors: it names the real functions and
constants in `src/`. If the code and this page disagree, the code is right. Please update this page in the
same change.

## The big picture

Corners is one process with one thread and one hidden window. A 100 ms timer asks Windows where the pointer
is. If the pointer sits in a corner of the primary screen, a small state machine decides whether to run that
corner's action. Everything else (tray icon, settings panel, config file) exists only to set those four
actions and a delay.

```
             Windows (every ~100 ms, batched, +-50 ms)
                         |
                         v  WM_TIMER
  +----------------------------------------------------------+
  | main.c  on_tick()                                        |
  |   GetCursorPos --> corner_at() --> corner_mask filter    |  logic.c (pure, tested)
  |                     | hit at an un-fired corner?         |
  |                     +--> buttons/keys held? full-screen? |  actions.c
  |                     v                                    |
  |                 tick(TickState, Config) ---> Action      |  logic.c
  |                     |                                    |
  |                     v  (not ACT_NONE)                    |
  |                 run_action()                             |  actions.c
  +----------------------------------------------------------+
        ^                    ^                       ^
        | g_cfg              | WM_TRAY / WM_SHOWSET  | WM_DISPLAYCHANGE,
        |                    |                       | WM_SETTINGCHANGE
  corners.ini  <-->  settings.c window  <--  tray icon (main.c)  --> refresh_screen()
  (next to exe)      (GDI+ only while open)
```

## Modules

| Module | Responsibility | Windows calls? |
|---|---|---|
| `src/corners.h` | Types shared by everything: `Action`, `Corner`, `Config`, `TickState`, `Rc`, `ACTION_MENU`. | No |
| `src/logic.c` | Action names, menu order, corner hit test, monitor seam mask, ini parse/write, the `tick` state machine. | No, so `tests/test_logic.c` can test it with plain gcc. |
| `src/main.c` | Entry point, single instance and `--quit`, config file I/O, theme reads, Startup shortcut, tray icon and menu, timer, monitor list, memory trim. | Yes |
| `src/actions.c` | What each action does; `is_shell_window`; full-screen detection. | Yes |
| `src/settings.c` | The settings window: drawing, mouse and keyboard input, DWM styling, High Contrast, dark menus. | Yes |
| `src/app.h` | Globals (`g_cfg`, `g_inst`, `g_host`) and prototypes for the Win32 modules; icon IDs. | Header |
| `src/app.rc`, `src/app.manifest` | Icons, version info, manifest. | Resources |
| `installer/HotCorners.iss` | The Inno Setup 6 script for `HotCorners-Setup-<version>.exe` (see [Installer](#installer)). | Build only |
| `LICENSE` | MIT License with the Commons Clause (no selling); shown by the Setup and installed as `LICENSE.txt`. | No |

## One tick, step by step

`main.c` creates a hidden top-level window (class `CornersHotCornersHost`, `WS_EX_TOOLWINDOW`, `WS_POPUP`,
size 0x0). It is a real top-level window, not a message-only window, so that it receives the `TaskbarCreated`
broadcast. Each `WM_TIMER` calls `on_tick()`:

1. **`GetCursorPos`** gives the pointer in physical pixels (the process is Per-Monitor V2 DPI aware).
2. **`corner_at(x, y, left, top, right, bottom, MARGIN_PX)`** with the primary monitor rectangle `g_screen`
   and `MARGIN_PX = 2`. Right and bottom are exclusive. A point outside the primary screen (on another
   monitor) is always `C_NONE`. A point is a corner when it is within 2 px of both a horizontal and a vertical
   edge. Returns `C_TL`, `C_TR`, `C_BL`, `C_BR` or `C_NONE`.
3. **Seam filter:** if the bit `1 << hit` is not set in `g_active_corners` (from `corner_mask`), the hit becomes
   `C_NONE`. This stops a corner from firing when the pointer is only passing into a neighbouring monitor.
4. **Extra checks, only when needed:** if the pointer is at a corner and that corner has not already fired on
   this visit, `on_tick` reads `GetAsyncKeyState` for the left, right and middle buttons and the modifier keys
   (`VK_SHIFT`, `VK_CONTROL`, `VK_MENU`, `VK_LWIN`, `VK_RWIN`): a key combo sent on top of a held Ctrl or Shift
   would turn into a different shortcut. If the corner has an action, it also calls `foreground_is_fullscreen()`. When the pointer is anywhere else, these calls are skipped, so a
   normal tick costs one `GetCursorPos` and some integer compares.
5. **`tick(&g_tick, &g_cfg, hit, buttons, fullscreen, TICK_MS)`** (`buttons` is true for a held button or key) returns the action to run now, or `ACT_NONE`.
6. **`run_action(a)`** runs it.

### TickState rules (`tick` in `logic.c`)

`TickState` is `{ Corner cur; int ticks; int fired; }`.

- **Entering or leaving a corner** (`hit != cur`): `cur = hit`, `ticks = 0`, `fired = 0`.
- **Staying in the same corner:** `ticks++` each tick, capped at 1,000,000 (no overflow when resting for weeks).
- **Nothing happens** when `hit == C_NONE` or when this visit already `fired`.
- **Paused:** sets `fired = 1` and returns `ACT_NONE`, so unpausing while the pointer rests in a corner does
  not fire; it needs a fresh entry (`test_tick_unpause_needs_reentry`).
- **Mouse button or modifier key held, or full-screen app in front:** sets `fired = 1` and returns `ACT_NONE`. The corner is
  blocked until the pointer leaves and comes back, so releasing the button while still in the corner does not
  fire (dragging a window into a corner never triggers).
- **Delay:** fires once `ticks * tick_ms >= delay_ms`. The entry tick has `ticks = 0`, so delay 0 fires on the
  entry tick, and other delays round up to the next 100 ms (0.15 s waits 200 ms of ticks, plus timer slack).
  Leaving before that resets the count.
- **Fires once per visit:** after firing, `fired = 1` until the pointer leaves the corner.
- An empty corner (`ACT_NONE`) still goes through the machine and "fires" `ACT_NONE`, which does nothing.

### Timer

`SetCoalescableTimer(g_host, ID_TIMER, TICK_MS = 100, NULL, 50)`. The 50 ms tolerance lets Windows batch this
wake-up with others, which matters on Modern Standby. The cost is about 10 cheap wake-ups per second no matter
how fast the mouse reports (a gaming mouse can report 1000 times per second, which is why Corners uses no hooks or raw
input). The timer runs even while paused or with all corners set to None.

## Monitors and `corner_mask`

`refresh_screen()` runs at start and on `WM_DISPLAYCHANGE` and `WM_SETTINGCHANGE`:

- `g_screen` = `rcMonitor` of the monitor at (0,0) (`MONITOR_DEFAULTTOPRIMARY`), i.e. the primary monitor.
  Only its four corners are hot corners.
- `EnumDisplayMonitors` collects up to 16 monitor rectangles into `g_mons`.
- `corner_mask(primary, monitors, n)` returns a 4-bit mask. For each corner pixel it looks one pixel outside
  the primary screen horizontally and one pixel outside vertically. If either of those points is on any
  monitor, the corner touches another screen and its bit is cleared. A monitor that touches only diagonally
  (at a single point) does not clear the bit, because the pointer still stops in that corner.

Examples (tested in `test_corner_mask`): one monitor alone = all four; a monitor to the right, top-aligned = only the
left corners; a monitor to the right but lower = top-right still works; a monitor above = only bottom corners.

## Config file (`corners.ini`)

Location: the folder of the running exe (`GetModuleFileNameW`, file name replaced by `corners.ini`). For the
installed app that is `%USERPROFILE%\Apps\Corners\corners.ini`.

Example:

```ini
[Corners]
topleft=None
topright=Screenshot
bottomleft=Monitors Off
bottomright=Desktop
delay=0
paused=0
```

A fresh install has no `corners.ini`; the app then uses the defaults (all None) and writes the file on the first
change. `install.ps1` writes an all-None file when none exists.

- Keys: `topleft`, `topright`, `bottomleft`, `bottomright` (the `KEYS[]` array, indexed by `Corner`), `delay`
  (milliseconds, clamped to 0-5000; non-numbers ignored), `paused` (0 or 1).
- Values for the corners are the display names in `NAMES[]` in `logic.c`. Unknown names, including names of
  removed actions, become `None`. This is why names must never be renamed.
- Parsing (`config_parse`), lenient for hand-edited files: a UTF-8 BOM at the start is skipped; one
  `key=value` per line, CR/LF or LF; spaces and tabs around the line, the key and the value are trimmed
  (`trim`); keys and action names are compared ignoring ASCII case (`same_word`); lines starting with `[`, `;`
  or `#` and lines without `=` are skipped; lines are cut at 255 characters. `config_load` reads at most 8 KB
  (8191 bytes); if the file is longer, the cut last line is dropped. A missing or broken file gives the
  defaults (`config_default`: all None, delay 0, not paused).
- Writing (`config_write` then `config_save`): the whole file is rewritten with CRLF line endings whenever a
  setting changes, atomically: written and flushed to `corners.ini.tmp`, then moved over `corners.ini` with
  `MoveFileExW(MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)`; on any failure the tmp file is deleted and
  the old file stays. `ini_paths` builds both paths and gives up (defaults, unsaved) if they do not fit in
  `MAX_PATH`. The Startup option is not in the ini; it is the presence of the shortcut.
- The settings window offers delays 0, 150, 300, 500, 1000 ms (`DELAYS[]`); a hand-edited value shows as the
  nearest segment.

Valid action names, in enum order: `None`, `All Windows`, `Desktop`, `Monitors Off`, `Lock`, `Start Menu`,
`Notifications`, `Hide Others`, `Next Desktop`, `Previous Desktop`, `Screen Saver`, `Quick Settings`,
`Widgets`, `Search`, `File Explorer`, `Screenshot`, `Clipboard`, `Task Manager`, `Play/Pause`, `Mute`.

## Single instance and start-up

`wWinMain`:

1. `CreateMutexW(NULL, TRUE, L"Local\\CornersHotCorners.v1")`. If it already exists, find the first instance's
   host window by class and:
   - with `--quit` on the command line: post `WM_QUITAPP` (`WM_APP + 3`) and wait up to 5 s for that process
     to end. The first instance handles `WM_QUITAPP` like Quit (`DestroyWindow`, so `WM_DESTROY` removes the
     tray icon). The installer, `install.ps1` and `uninstall.ps1` use this;
   - otherwise: `AllowSetForegroundWindow(pid)` so its settings window may come to the front, post
     `WM_SHOWSET`.

   Then exit. `--quit` with no running instance exits at once.
2. `SetProcessDpiAwarenessContext(PER_MONITOR_AWARE_V2)` (the manifest says the same).
3. Build the ini path, `config_load()`.
4. Register the host class, create the host window, register `TaskbarCreated` and allow it through UIPI with
   `ChangeWindowMessageFilterEx`.
5. `refresh_screen()`, `tray(NIM_ADD)`, start the timer.
6. If the command line contains `--settings`, open settings.
7. `app_trim_memory()`, then the message loop.

## Tray icon

`tray(msg)` in `main.c` fills a `NOTIFYICONDATAW` (uID 1, callback `WM_TRAY = WM_APP + 1`, tooltip
"Hot Corners" or "Hot Corners (paused)") and calls `Shell_NotifyIconW`. After `NIM_ADD` it sets
`NOTIFYICON_VERSION_4`, so the callback's `LOWORD(lParam)` is the event:

- `NIN_SELECT` / `NIN_KEYSELECT` (click, Enter): open settings.
- `WM_CONTEXTMENU` (right-click, or Shift+F10 / the menu key): `tray_menu(x, y)` at the icon's anchor point
  from `wParam` (so it opens at the icon, also from the keyboard and with a top taskbar), bottom-aligned, with
  left/right alignment from `SM_MENUDROPALIGNMENT`. Items: "Settings…" (default), "Pause hot corners" (checked
  when paused), separator, "Quit Hot Corners". `SetForegroundWindow` before and `WM_NULL` after `TrackPopupMenuEx`
  so the menu closes properly.

**Retry at sign-in:** if `NIM_ADD` fails (and `NIM_MODIFY` too), Explorer is usually still starting. `tray`
then sets the one-shot timer `ID_TRAYRETRY` (2 s) and tries again, up to `g_tray_tries` = 10 times; the timer
is killed once the icon is added. `TaskbarCreated` resets the count to 10.

Icon choice: `SystemUsesLightTheme` (taskbar theme) picks `IDI_TRAY_LIGHT` (dark glyph) or `IDI_TRAY_DARK` (white
glyph), loaded at the right size with `LoadIconMetric(LIM_SMALL)`. It is refreshed on `WM_SETTINGCHANGE` with
`"ImmersiveColorSet"`. When Explorer restarts, the `TaskbarCreated` message re-adds the icon.

## Settings panel (`settings.c`)

Created on demand by `settings_open()` and fully destroyed when closed, so its cost is paid only while it is open.
It is a flyout above the tray, not a normal window: acrylic background, rounded corners, one blue accent, green
switches, and inset cards with small uppercase captions.

- **Window:** class `CornersSettings`, `WS_POPUP | WS_THICKFRAME` with `WS_EX_TOOLWINDOW | WS_EX_TOPMOST` (no taskbar
  button). `WM_NCCALCSIZE` returns 0 so the whole window is client area while DWM still draws the rounded corners,
  shadow and backdrop; `WM_NCHITTEST` returns `HTCLIENT` (not movable or resizable). Size `WIN_W` x `WIN_H` =
  360 x 518 DIPs.
- **Placement** (`place_panel`): `SHAppBarMessage(ABM_GETTASKBARPOS)` gives the taskbar rectangle and edge; the
  panel sits `EDGE` (12 DIPs) from the taskbar and from the screen's right (or bottom) edge, on the taskbar's
  monitor, sized for that monitor's DPI, then clamped so it stays inside that monitor (short screens at high
  scaling, odd taskbar sizes). Also used on `WM_DPICHANGED`.
- **Closing:** the round X button, Esc, or losing focus (`WM_ACTIVATE` with `WA_INACTIVE`, except while the corner
  menu is open: `g_in_menu`). When the corner menu closes and the panel is no longer the foreground window (the
  user clicked another app while the menu was open), the panel closes too. A tray click that arrives within 300 ms of a focus-loss close is ignored
  (`g_closed_at`), so clicking the tray icon toggles the panel instead of closing and reopening it.
- **DWM look** (`apply_window_theme`): `DWMWA_USE_IMMERSIVE_DARK_MODE` (20) from `AppsUseLightTheme`,
  `DWMWA_SYSTEMBACKDROP_TYPE` (38) = 3 (acrylic), `DWMWA_WINDOW_CORNER_PREFERENCE` (33) = 2 (round),
  `DwmExtendFrameIntoClientArea` with margins -1 so the backdrop shows through. Re-applied on `ImmersiveColorSet`
  and on `SPI_SETHIGHCONTRAST`.
- **High Contrast and no acrylic:** `g_hc` is set from `SPI_GETHIGHCONTRAST` (`HCF_HIGHCONTRASTON`). Then the
  backdrop is set to 1 (none) and `theme()` returns opaque system colours (`GetSysColor`: window, window text,
  grey text, highlight) with outlines (`pill_border`) instead of translucent fills. `g_solid` is set when High
  Contrast is on or when setting the backdrop attribute fails (before Windows 11 22H2); `render` then fills the
  whole panel with the opaque `bg` colour first.
- **GDI+ flat API, loaded with `LoadLibraryW(L"gdiplus.dll")`:** the `GP_FUNCS` X-macro declares one function
  pointer per used flat-API function (`pGdipFillPath`, ...) and loads each with `GetProcAddress`. Startup with
  `nocodecs`. `gdip_unload()` shuts down and frees the DLL in `WM_DESTROY`. The exe does not link gdiplus.
- **Painting** (`paint`): each `WM_PAINT` creates a top-down 32-bit DIB section the size of the client area,
  wraps it in a GDI+ bitmap with format `0x000E200B` (32bpp PARGB), clears it to transparent, sets anti-aliasing,
  half-pixel offset and grayscale anti-aliased text (`TextRenderingHintAntiAlias` = 4), scales the world transform by `GetDpiForWindow / 96`, draws
  everything in DIPs (`render`), then `BitBlt`s to the window. Transparent pixels let the acrylic show through.
  `WM_ERASEBKGND` returns 1 (no flicker). If GDI+ cannot create the bitmap or graphics (out of resources), that
  paint is skipped and everything created so far is freed. Fonts: "Segoe UI Variable Text" (fallback "Segoe UI")
  14 and 12.5 px, 13.5 px for the corner pills (`pill`, so the longest name "Previous Desktop" fits; the left
  string format trims with an ellipsis if a future name does not), "Segoe UI Variable Text Semibold" (fallback
  "Segoe UI Semibold") 14 px for the selected segment, 17 px for the title and 11.5 px for captions; created and
  deleted per paint.
- **Theme colours** (`theme()`): a fixed palette per light/dark: text #1C1C1E / #FFFFFF,
  secondary #6E6E73 / #98989D, cards #FFFFFF / #2C2C2E at 70 %, card stroke #14000000 / #22FFFFFF, translucent grey
  pill fill #767680 at 12-40 % alpha. One accent `ACCENT` #0A84FF (screen picture gradient from `ACCENT_LT`
  #6EBCFF), switch on `SWITCH_ON` #34C759. The Windows accent colour is not used here.
- **Layout (DIPs):** header with a line-only badge (`badge`: the tray glyph, a screen outline with its
  top-left hot corner as a bracket and a dot), title "Hot Corners", a
  status line ("3 corners on", "No corners set", "Paused") and the round `CLOSE_BTN` {312, 16, 32, 32}.
  Caption CORNERS, then card `CARD1` {12, 92, 336, 234} holding the four round corner pills `PILLS[4]`
  (150 x 34 at x 26/184, y 106/278) and the screen picture `SCREEN` {82, 150, 196, 118} with mini taskbar and four
  corner dots (filled when that corner has an action, larger on hover). Caption GENERAL, then card `CARD2`
  {12, 362, 336, 144}: "Delay before action" with the iOS-style segmented control `SEGBOX` {26, 400, 308, 32}
  (grey track, white or #636366 thumb, `SEGTXT`: Off, 0.15 s, 0.3 s, 0.5 s, 1 s), a divider, and "Start with
  Windows" with its subtitle and the green switch `TOGGLE` {288, 460, 46, 28}.
- **Hit testing** (`hit_test`): mouse pixels divided by the DPI scale, then tested against the same constants.
  Elements: `E_PILL0..3`, `E_SEG0..4`, `E_TOGGLE` (toggle hit box padded by 4 DIPs), `E_CLOSE`. Hover tracked with
  `TrackMouseEvent(TME_LEAVE)`; press on `WM_LBUTTONDOWN` with capture; activate on `WM_LBUTTONUP` only if the
  same element. Arrow cursor everywhere, as in Windows flyouts. A mouse press hides the focus ring (`g_kbd = 0`).
- **Keyboard** (`on_key`, from `WM_KEYDOWN`): `g_focus` is the focused element and `g_kbd` says the ring is
  shown; the first key press only shows the ring (on the first pill). Tab / Shift+Tab and the arrow keys move
  through `order[]` = the four pills, the delay control, the toggle and X (wrapping). On the delay control,
  Left / Right change the delay and save. Enter or Space calls `activate` on the focused element. Esc closes.
  `render` draws the ring as a 2 DIP rounded outline 3 DIPs outside the element (`elem_rect`), in `ACCENT`, or
  in the text colour under High Contrast. Not done: UI Automation, so Narrator sees one window.
- **Actions** (`activate`): a corner button opens `pick_action`, a popup menu built from `ACTION_MENU`
  (`MENU_SEP` = separator, current action checked, IDs `100 + action`, placed under the button); a segment sets
  `delay_ms`; the toggle calls `autostart_set` and re-reads `autostart_get`. Every change calls `config_save()`.
- **Dark menus** (`enable_dark_menus`, also used by the tray menu): calls uxtheme ordinal 135
  (`SetPreferredAppMode(AllowDark)`) and 136 (`FlushMenuThemes`) once. Undocumented; null-checked.
- **Closing:** `WM_DESTROY` resets state, unloads GDI+ and calls `app_trim_memory()`.

## Actions (`actions.c`)

`run_action(Action)`:

| Action | How |
|---|---|
| All Windows | `Win+Tab` (Task View) |
| Desktop | `Win+D` (again restores windows) |
| Start Menu | `Win` |
| Notifications | `Win+N` |
| Next / Previous Desktop | `Win+Ctrl+Right` / `Win+Ctrl+Left` |
| Quick Settings | `Win+A` |
| Widgets | `Win+W` |
| Search | `Win+S` |
| File Explorer | `Win+E` |
| Clipboard | `Win+V` |
| Task Manager | `Ctrl+Shift+Esc` |
| Play/Pause, Mute | `VK_MEDIA_PLAY_PAUSE`, `VK_VOLUME_MUTE` |
| Monitors Off | `PostMessageW(HWND_BROADCAST, WM_SYSCOMMAND, SC_MONITORPOWER, 2)` |
| Lock | `LockWorkStation()` |
| Screen Saver | `start_screensaver`: if `HKCU\Control Panel\Desktop\SCRNSAVE.EXE` is set and `ScreenSaveActive` is `1`, `DefWindowProcW(g_host, WM_SYSCOMMAND, SC_SCREENSAVE)` so Windows starts it and "On resume, display logon screen" still locks; otherwise `ShellExecuteExW` with `/s` of that file, or of `System32\Ribbons.scr` when none is set or the file is missing |
| Hide Others | minimize every other normal window (below) |
| Screenshot | whole monitor to clipboard plus flash (below) |

- **Key combos:** the `KEYS(...)` macro builds an array and calls `send_keys`, which sends all key-downs in
  order then key-ups in reverse in one `SendInput` call (up to 4 keys). `ext_flag` adds
  `KEYEVENTF_EXTENDEDKEY` for `VK_LEFT`, `VK_RIGHT`, `VK_LWIN`, `VK_MEDIA_PLAY_PAUSE` and `VK_VOLUME_MUTE`;
  without it the arrows read as numpad keys. `SendInput` into a window of an app running as administrator is
  blocked by Windows (UIPI) and the result is not checked, so those actions silently do nothing there.
- **`is_shell_window(w, any_explorer)`:** true for no window, the shell and desktop windows, and the classes
  `Progman`, `WorkerW`, `Shell_TrayWnd`, `Shell_SecondaryTrayWnd`, `XamlExplorerHostIslandWindow`,
  `MultitaskingViewFrame` (Task View) and `Windows.UI.Core.CoreWindow` (Start, Search, flyouts). With
  `any_explorer`, every window of the Explorer process counts too (used by the full-screen test, not by Hide
  Others, because File Explorer folder windows share that process).
- **Hide Others:** keeps `GetAncestor(GetForegroundWindow(), GA_ROOTOWNER)` (so a dialog's owner is kept too);
  if that is a shell window (`is_shell_window(.., 0)`: no app in front) it does nothing. Otherwise `EnumWindows` and `ShowWindowAsync(SW_MINIMIZE)` for each window that is visible, not minimized, has no
  owner, is not a tool window, has a minimize box, and is not DWM-cloaked (windows on other virtual desktops).
- **Screenshot:** finds the monitor under the pointer, `BitBlt` with `SRCCOPY | CAPTUREBLT` from the screen DC
  into a compatible bitmap, opens the clipboard with `g_host` as owner (retried up to 6 times, 15 ms apart, because
  clipboard managers and Office hold it briefly) and puts the bitmap on it as `CF_BITMAP` (the clipboard then
  owns it). No file is
  written; the pointer is not captured. On success `flash()` shows a white, click-through, top-most,
  non-activating layered window (class `CornersFlash`) over that monitor, starting at alpha 150 and dropping by
  20 on every 16 ms `SetTimer` tick until it destroys itself on the 8th tick (a fraction of a second: about
  0.13 s at the usual ~15.6 ms timer resolution). It is skipped when
  `SPI_GETCLIENTAREAANIMATION` is off (Settings > Accessibility > Visual effects > Animation effects).
- **`foreground_is_fullscreen`:** false when the foreground window is a shell window
  (`is_shell_window(w, 1)`: Task View, Start, the desktop, the taskbar...) so a corner still works over Task View,
  and false when the foreground window is not on the primary monitor (a full-screen app on another monitor does
  not block the primary screen's corners). Otherwise true when `SHQueryUserNotificationState` reports busy, D3D
  full screen or presentation mode, or when the window exactly covers its monitor.

## Memory trimming

`app_trim_memory()` in `main.c` runs once after start-up and every time the settings window closes:
`HeapCompact` on up to 16 process heaps (gives freed heap pages back to Windows) and
`EmptyWorkingSet(GetCurrentProcess())`. Together with GDI+ being unloaded, this brings memory back near the idle
baseline (about 2.2-2.4 MB right after closing settings, about 1.6 MB at a fresh start).

## Startup shortcut

"Start with Windows" is a shortcut `Corners.lnk` in the user's Startup folder (`FOLDERID_Startup`), created
through COM `IShellLinkW` + `IPersistFile` pointing at the running exe, and deleted to turn it off. `install.ps1`
creates the same shortcut with `WScript.Shell`, and the Setup's "Start Hot Corners when I sign in" task creates
it too (same name, so the app's switch and the Setup agree).

Task Manager > Startup apps (and Settings > Apps > Startup) can disable the shortcut without deleting it. Windows
stores that under `HKCU\Software\Microsoft\Windows\CurrentVersion\Explorer\StartupApproved\StartupFolder`,
value `Corners.lnk`; an odd first byte means disabled. `autostart_get` reports off in that case
(`startup_disabled`), and `autostart_set(1)` deletes the value before writing the shortcut, so turning the switch
on really enables it again.

## Icons, resources and manifest

- `tools/make-icons.ps1` draws the icons with System.Drawing and writes
  PNG-in-ICO files to `build/`: `app.ico` (a grey mirror-glass disc, #A8ACB3 to #62676F, with the screen symbol
  in white; sizes 16-256), `tray_light.ico` and `tray_dark.ico` (line-only, two shades, no background: the screen
  outline in the secondary shade and the top-left hot corner, a bracket plus a dot, in the primary shade;
  #1C1C1E/#8E8E93 for a light taskbar, #FFFFFF/#98989D for a dark one; sizes 16-64). It also writes
  `wizard-55/110/165.png`, the app icon for the Setup's header. `build.ps1 app` runs it before `windres`; a
  drawing error fails the build.
- `src/app.rc`: manifest as resource 1, icons 1 (`IDI_APP`), 2 (`IDI_TRAY_LIGHT`), 3 (`IDI_TRAY_DARK`), version
  info 1.3.0 (ProductName and FileDescription "Hot Corners", CompanyName "Hot Corners for Windows", license
  copyright line), matching [CHANGELOG.md](../CHANGELOG.md) and the `assemblyIdentity` version 1.3.0.0 in
  `app.manifest`. The Setup reads its version from this resource.
- `src/app.manifest`: Common Controls 6, `requestedExecutionLevel asInvoker` (no admin), Windows 10/11
  `supportedOS`, `dpiAwareness PerMonitorV2`, `activeCodePage UTF-8`.

## Installer

`installer/HotCorners.iss` (Inno Setup 6) packages `build\Corners.exe` and `LICENSE` into
`dist\HotCorners-Setup-<version>.exe`; `./build.ps1 installer` runs it. Key points (full list in
[BUILDING.md](BUILDING.md#6-installer-setupexe)):

- `PrivilegesRequired=lowest`: per-user, no UAC prompt; installs to `{%USERPROFILE}\Apps\Corners`, the same folder
  as `install.ps1`.
- `AppVersion` comes from the exe's version resource (`GetVersionNumbersString`), so only `app.rc` and
  `app.manifest` hold the version. `AppId` must never change.
- `[Code]`: `StopCorners` runs `Corners.exe --quit`, then `taskkill /F` for this user only if needed, in
  `PrepareToInstall` and, for the uninstaller, at `usUninstall` (after the user confirmed). `IsFreshInstall`
  (no uninstall key for this `AppId`) hides the startup task on upgrades.
- `[UninstallDelete]` removes `corners.ini` and `Startup\Corners.lnk` (also when the app's own switch made it).
- `[Run]` starts the app with `--settings` after an interactive install, and without it after `/VERYSILENT`.

## Why it is light

- No hooks or raw input: the pointer is sampled 10 times a second instead of on every mouse report.
- No threads, no allocations on the hot path; extra checks only at an un-fired corner.
- No runtime: plain Win32, `-Os -s`, exe around 150 KB.
- The only heavy part (GDI+, fonts, DIB) exists only while the settings window is open, then is unloaded and
  the heap and working set are trimmed.

See [CHANGING-FEATURES.md](CHANGING-FEATURES.md) for how to extend it and [BUILDING.md](BUILDING.md) for how
to build it.
