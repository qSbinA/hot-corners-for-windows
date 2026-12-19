# Changing features

Step-by-step recipes for changing Hot Corners (`Corners.exe`). Each one names the exact files, symbols and tests involved. The code is the source of truth: if a snippet here and the code disagree, trust the code and fix this file.

Before you start, read [ARCHITECTURE.md](ARCHITECTURE.md) for how the parts fit together and [BUILDING.md](BUILDING.md) for the toolchain.

Contents:

1. [Add a new corner action](#1-add-a-new-corner-action)
2. [Remove an action safely](#2-remove-an-action-safely)
3. [Rename an action label without breaking configs](#3-rename-an-action-label-without-breaking-configs)
4. [Change the delay choices, or add a setting to corners.ini](#4-change-the-delay-choices-or-add-a-setting-to-cornersini)
5. [Change the settings panel look or layout](#5-change-the-settings-panel-look-or-layout)
6. [Change polling and trigger behavior](#6-change-polling-and-trigger-behavior)
7. [Release checklist](#7-release-checklist)

## Ground rules

- **The action name is the saved value.** `corners.ini` stores the text label of each action (for example `bottomleft=Monitors Off`), not a number. The label in `NAMES` in `src/logic.c` is both what the settings window shows and what is written to disk. Changing or deleting a label changes how existing `corners.ini` files load. See recipes 2 and 3.
- **Enum order and `NAMES` order must match.** `NAMES[ACT_COUNT]` in `src/logic.c` is indexed by the `Action` enum in `src/corners.h`. Always append new values just before `ACT_COUNT`, and add the label at the same position in `NAMES`.
- **Pure logic goes in `src/logic.c`** (no Windows calls; covered by `tests/test_logic.c`). Anything that calls Windows goes in `src/actions.c`, `src/main.c` or `src/settings.c`, which have no automated tests and must be checked by hand.
- **Write the test first** for anything in `src/logic.c`: add a `CHECK(...)` to `tests/test_logic.c`, see it fail with `./build.ps1 test`, then change the code.
- **Keep it small.** Corners idles at about 1.6 MB private memory with one 100 ms timer and no hooks. Do not add raw input, mouse hooks, extra threads or always-loaded libraries without a strong reason (see [ARCHITECTURE.md](ARCHITECTURE.md)).
- **Test the installed copy at `%USERPROFILE%\Apps\Corners\Corners.exe`** (both `install.ps1` and the Setup use that path). If Microsoft Defender's "Use advanced protection against ransomware" rule is on, it may block a new unsigned build run from `build\` with "Access is denied". Allowing the one installed file is the simplest fix. See [TROUBLESHOOTING.md](TROUBLESHOOTING.md#access-is-denied-when-starting-hot-corners-or-a-new-build).
- **One copy at a time.** The named mutex `Local\CornersHotCorners.v1` allows one running copy. A second launch only asks the first one to open its settings window and then exits. If you start `build\Corners.exe` while the installed copy runs, nothing new starts.

## 1. Add a new corner action

Example used below: a "Snip Area" action that opens the Snipping Tool area capture (Win+Shift+S).

### Step 1: add the enum value (`src/corners.h`)

Append the new value at the end of the list, just before `ACT_COUNT`. Never insert it in the middle.

```c
typedef enum {
    ACT_NONE, ACT_ALLWINDOWS, ACT_DESKTOP, ACT_MONITORSOFF, ACT_LOCK,
    ACT_STARTMENU, ACT_NOTIFICATIONS, ACT_HIDEOTHERS,
    /* appended later: enum values are never stored, but keep existing ones stable anyway */
    ACT_NEXTDESKTOP, ACT_PREVDESKTOP, ACT_SCREENSAVER, ACT_QUICKSETTINGS, ACT_WIDGETS,
    ACT_SEARCH, ACT_EXPLORER, ACT_SCREENSHOT, ACT_CLIPBOARD, ACT_TASKMANAGER,
    ACT_PLAYPAUSE, ACT_MUTE, ACT_SNIPAREA, ACT_COUNT
} Action;
```

### Step 2: add the label (`src/logic.c`, `NAMES`)

Add the label at the same position (last). The label is what users see and what `corners.ini` stores, so pick it carefully: it must be unique, ASCII, shorter than 32 characters (the settings window copies it into a 32-character buffer in `action_name_w`), and you should plan never to change it.

```c
static const char *const NAMES[ACT_COUNT] = {
    "None", "All Windows", "Desktop", "Monitors Off", "Lock",
    "Start Menu", "Notifications", "Hide Others",
    "Next Desktop", "Previous Desktop", "Screen Saver", "Quick Settings", "Widgets",
    "Search", "File Explorer", "Screenshot", "Clipboard", "Task Manager",
    "Play/Pause", "Mute", "Snip Area"
};
```

### Step 3: place it in the menu (`src/logic.c`, `ACTION_MENU`)

`ACTION_MENU` is the order of the corner drop-down menu. `MENU_SEP` draws a separator line between groups. Put the new action in the group where a user would look for it:

```c
    /* Windows panels and tools */
    ACT_STARTMENU, ACT_SEARCH, ACT_NOTIFICATIONS, ACT_QUICKSETTINGS, ACT_WIDGETS,
    ACT_EXPLORER, ACT_SCREENSHOT, ACT_SNIPAREA, ACT_CLIPBOARD, ACT_TASKMANAGER, MENU_SEP,
```

Rules the tests enforce: the first item is `ACT_NONE`, the list does not end with `MENU_SEP`, there are no two `MENU_SEP` in a row, and every action appears exactly once.

### Step 4: implement it (`src/actions.c`, `run_action`)

Add a `case` to the `switch` in `run_action`. For a keyboard shortcut, use the `KEYS(...)` macro. It presses the keys in order and releases them in reverse, at most 4 keys. `ext_flag` already marks `VK_LEFT`, `VK_RIGHT`, `VK_LWIN`, `VK_MEDIA_PLAY_PAUSE` and `VK_VOLUME_MUTE` as extended keys; if your shortcut uses another extended key (for example `VK_UP`, `VK_DOWN`, `VK_HOME`, `VK_DELETE`), add it to `ext_flag`.

```c
    case ACT_SNIPAREA:      KEYS(VK_LWIN, VK_SHIFT, 'S'); break;
```

A single Win32 call can go inline in the `case` (like `case ACT_LOCK: LockWorkStation(); break;`). For anything longer, write a small `static` helper above `run_action` (like `start_screensaver` or `screenshot_to_clipboard`) and call it from the `case`. Keep it quick: `run_action` runs on the only thread, inside the timer tick, so a slow action freezes the hot corners until it returns. Free every handle you open.

If the action needs a new Windows library, add it to the `-l...` list of the app build in `build.ps1`. Check first whether it is already linked: the libraries and what each covers are in the table under [What each flag does](BUILDING.md#what-each-flag-does) (`user32`, `gdi32`, `shell32`, `dwmapi`, `ole32`, `uuid`, `uxtheme`, `advapi32`, `comctl32`, `psapi`).

### Step 5: tests

These existing tests in `tests/test_logic.c` already cover the new action with no change:

- `test_action_names`: every action's label converts back to the same action (`action_from_name(action_name(a)) == a`).
- `test_action_names_stable`: no two labels are the same, and every shipped label (all 20, listed in `OLD[]`) never changes. When you add an action, append its label to the end of `OLD[]` in the same step.
- `test_action_menu`: the new action appears in `ACTION_MENU` exactly once.

If you forget the `NAMES` entry, these tests fail or crash. If you forget the menu entry, `test_action_menu` fails.

The tests cannot tell whether the label sits at the right position (a label in the wrong slot still round-trips). Add one check that pins the new label to its enum value, and one that it loads from an ini line, inside `test_action_names_stable`:

```c
    CHECK(action_from_name("Snip Area") == ACT_SNIPAREA);
    config_parse(&c, "topleft=Snip Area\r\n");
    CHECK(c.act[C_TL] == ACT_SNIPAREA);
```

(`c` is the `Config` already declared in `test_action_names_stable`. Put these lines at the end of that function, after the existing `CHECK(c.act[C_TR] == ACT_QUICKSETTINGS && ...)` line. Do not search for `Config c; config_default(&c);` to find the place: the same line also appears in the `cfg()` helper, and lines put there would run in every tick test.)

What `run_action` does on screen cannot be unit tested. That is checked by hand in step 7.

### Step 6: build

```powershell
./build.ps1 test
```

```powershell
./build.ps1 app
```

Both must finish with no warnings (`-Werror` turns warnings into errors). `test` must print `ALL PASS`. `./build.ps1 all` runs both in that order and stops if a test fails.

The check count goes up with every action you add (the loops in `test_action_names`, `test_action_names_stable` and `test_action_menu` run once per action, and the uniqueness check compares every pair), so expect more than the 2395 quoted in [BUILDING.md](BUILDING.md). Update that number there.

### Step 7: install and check by hand

Install your build with `./install.ps1`, open Settings from the tray icon, pick the new action for a corner, and push the pointer into that corner. Check:

- the action happens once per visit, not repeatedly while you rest there;
- it does not happen while a mouse button or Ctrl/Shift/Alt/Win is held, or a full-screen app (game, video, presentation) is in front on the main screen;
- `%USERPROFILE%\Apps\Corners\corners.ini` now contains the new label, for example `topleft=Snip Area`;
- after quitting and restarting Corners the corner still shows the new action.

Then set the corner back to what you had. Add the action to [USER-GUIDE.md](USER-GUIDE.md) and an entry to `CHANGELOG.md`.

## 2. Remove an action safely

### Why you should not just delete it

Three things point at an action, and each breaks differently if you delete it:

| What you delete | What happens |
| --- | --- |
| The enum value in `src/corners.h` | Every later value shifts down by one. It still compiles, but if `NAMES` is not changed in exactly the same way, every later label is attached to the wrong action. |
| The label in `NAMES` | Any user whose `corners.ini` names that action gets that corner silently reset to None (`action_from_name` returns `ACT_NONE` for unknown text). The next time any setting is saved, `None` is written over it. `test_action_names_stable` fails, because every shipped label is pinned in `OLD[]`. |
| The `case` in `run_action` | The corner still shows the action name but does nothing when visited (`default: break;`). |

The enum number itself is never saved (only the label is), so shifting enum values does not corrupt ini files. The danger is the label table getting out of step and old configs losing their setting without warning.

### The safe way: hide it from the menu

Keep the enum value, the `NAMES` label and the `case` in `run_action`. Only take it out of `ACTION_MENU` in `src/logic.c`, so nobody can pick it any more.

Then `test_action_menu` fails, because it checks that every action is listed exactly once. Teach the test about hidden actions. In `src/corners.h`, add:

```c
/* Actions kept for old corners.ini files but no longer offered in the menu. */
int action_hidden(Action a);
```

In `src/logic.c`:

```c
int action_hidden(Action a) {
    return a == ACT_SNIPAREA;   /* list retired actions here */
}
```

In `tests/test_logic.c`, inside `test_action_menu`, change the last loop:

```c
    for (int a = 0; a < ACT_COUNT; a++)
        CHECK(seen[a] == (action_hidden((Action)a) ? 0 : 1));   /* listed once, unless retired */
```

What old configs then do: a `corners.ini` that still says `topleft=Snip Area` keeps loading and keeps working, and the corner pill in Settings still shows "Snip Area". The action just does not appear in the drop-down, so once the user picks something else it cannot be picked again.

If the action itself must stop working (for example it became harmful), also change its `case` in `run_action` to do nothing. Users see the name but nothing happens, so add a note to `CHANGELOG.md` and [USER-GUIDE.md](USER-GUIDE.md) telling them to pick another action.

If you really want it gone for good, accept that saved corners with that name turn into None, and say so in `CHANGELOG.md`. Delete the enum value and the `NAMES` entry in the same position in one change, remove the `case`, and run `./build.ps1 test`.

## 3. Rename an action label without breaking configs

### The constraint

The text in `NAMES` is used two ways: it is the label in the settings window, and it is the value written to `corners.ini`. If you just edit the text, every existing `corners.ini` that uses the old text loads that corner as None. `test_action_names_stable` also refuses changes to every shipped label (the 20 in `OLD[]`) on purpose.

All 20 shipped labels are pinned in `OLD[]`, so a rename fails `test_action_names_stable`. Do not "fix" the test: every user's saved corner with the old name would silently become None.

### Option A (recommended): separate display names

Keep `NAMES` as the stored key forever, and add a second table that is only shown on screen. In `src/logic.c`:

```c
/* Shown in the settings window. NULL means "same as the stored name". */
static const char *const LABELS[ACT_COUNT] = {
    [ACT_ALLWINDOWS] = "Task View",
};

const char *action_label(Action a) {
    if (a < 0 || a >= ACT_COUNT) a = ACT_NONE;
    return LABELS[a] ? LABELS[a] : NAMES[a];
}
```

Declare `const char *action_label(Action a);` in `src/corners.h`. In `src/settings.c`, make `action_name_w` call `action_label(a)` instead of `action_name(a)`. That one helper feeds both the corner pills (`render`) and the drop-down (`pick_action`). `config_write` keeps using `action_name`, so the ini file is unchanged.

Add a test that the stored name did not change and the display name did:

```c
    CHECK(strcmp(action_name(ACT_ALLWINDOWS), "All Windows") == 0);
    CHECK(strcmp(action_label(ACT_ALLWINDOWS), "Task View") == 0);
```

### Option B: accept the old name as an alias

If the stored text itself must change (for example it is misleading in the ini file), make `action_from_name` in `src/logic.c` accept the old spelling too:

```c
static const struct { const char *old; Action a; } ALIASES[] = {
    { "Snip Area", ACT_SNIPAREA },   /* renamed to "Snip Region" in 1.x */
};
```

and at the end of `action_from_name`, before `return ACT_NONE;` (`t` is the trimmed name there; `same_word` ignores case, like every other name comparison):

```c
    for (size_t i = 0; i < sizeof ALIASES / sizeof ALIASES[0]; i++)
        if (same_word(t, ALIASES[i].old)) return ALIASES[i].a;
```

Old files keep loading. The new name is written the next time the user changes any setting. Never remove an alias once released. Add a test that both spellings load. Keep the old label in `OLD[]` (it is still accepted when reading), and add the alias test next to it.

## 4. Change the delay choices, or add a setting to corners.ini

### Change the delay choices

The delay choices live in `src/settings.c`:

```c
static const int   DELAYS[5] = { 0, 150, 300, 500, 1000 };
static const WCHAR *SEGTXT[5] = { L"Off", L"0.15 s", L"0.3 s", L"0.5 s", L"1 s" };
```

To change the values but keep five buttons, edit both arrays together (milliseconds in `DELAYS`, button text in `SEGTXT`). Values must stay within 0 to 5000, because `apply()` in `src/logic.c` clamps the `delay` key to that range.

Delays are counted in timer ticks of `TICK_MS` (100 ms). An action fires on the first tick where `ticks * TICK_MS >= delay_ms`, counting the tick that entered the corner as 0. So 150 really waits 200 ms plus up to 50 ms of timer slack. Choose multiples of 100 if you want the label to be exact.

To change the number of buttons, the count `5` is written in several places in `src/settings.c`; change all of them:

- the sizes of `DELAYS` and `SEGTXT`;
- `seg_rect`, which divides the box width by 5;
- the `k < 5` loops in `hit_test`, `delay_index` and `render`;
- the element enum `enum { E_NONE = -1, E_PILL0 = 0, E_SEG0 = 4, E_TOGGLE = 9, E_CLOSE = 10, E_COUNT };`, where `E_TOGGLE` must equal `E_SEG0` plus the number of buttons because `activate`, `elem_rect` and the keyboard code treat `E_SEG0` up to `E_TOGGLE` as the delay buttons. Move `E_CLOSE` up with it; it is only compared by value, so it just needs its own number.

A cleaner way is to add `#define NSEG 5` and use it everywhere. Widen `SEGBOX` if the labels get crowded. A delay already saved in `corners.ini` that is not one of the choices still works; the window highlights the nearest choice (`delay_index`).

### Add a new setting to corners.ini

Example: a `sound=1` setting.

1. **`src/corners.h`, `Config`**: add the field.

   ```c
   typedef struct {
       Action act[4];   /* indexed by Corner */
       int delay_ms;
       int paused;
       int sound;
   } Config;
   ```

   `config_default` clears the whole struct with `memset`, so new fields default to 0. If the default must be something else, set it in `config_default` after the `memset`.

2. **`src/logic.c`, `apply()`**: read the key. Validate and clamp; never trust the file.

   ```c
       } else if (same_word(key, "sound")) {
           c->sound = atoi(val) != 0;
       }
   ```

   Use `same_word` (ASCII case-insensitive) for the key, as the other keys do. `config_parse` has already trimmed spaces around the key and the value, skipped a UTF-8 BOM and skipped `[`, `;` and `#` lines.

3. **`src/logic.c`, `config_write()`**: write it. Keep the `n < cap` guards.

   ```c
       if (n < cap) n += snprintf(buf + n, cap - n, "sound=%d\r\n", c->sound);
   ```

   Buffer limits to keep in mind: `config_save` in `src/main.c` writes through a 512-byte buffer (to `corners.ini.tmp`, then moves it over `corners.ini`), `config_load` reads at most 8 KB, and `config_parse` cuts lines at 255 characters. Today's file is under 150 bytes, so a few more keys are fine. If `config_write` runs out of room it returns -1 and the save is skipped.

4. **`tests/test_logic.c`**: `test_config_roundtrip` compares the whole struct with `memcmp` after write and parse, so it catches a field that is read but not written. Add explicit checks too:

   ```c
   static void test_config_sound(void) {
       Config c; config_default(&c);
       CHECK(c.sound == 0);
       config_parse(&c, "sound=1\r\n");
       CHECK(c.sound == 1);
       char buf[512];
       CHECK(config_write(&c, buf, sizeof buf) > 0);
       CHECK(strstr(buf, "sound=1\r\n") != NULL);
   }
   ```

   and call `test_config_sound();` from `main`.

5. **Use it** where it matters (`src/main.c` or `src/actions.c`, through the global `g_cfg`). After changing `g_cfg` from code, call `config_save()`.

6. **Settings window row** (optional, `src/settings.c`):
   - add an element id to the `E_...` enum (before `E_COUNT`) and a `RectF` constant for its hit area, in DIPs;
   - for the keyboard: add the id to `order[]` in `on_key` (Tab order) and its rect to `elem_rect` (focus ring);
   - grow `CARD2` and `WIN_H` to make room, roughly 50 to 60 DIPs per new row (today the delay label is at y 372 with `SEGBOX` at y 400, and the Start with Windows row is at y 455 with `TOGGLE` at y 460; see the layout table in section 5);
   - in `hit_test`, return the new id when the point is inside its rect;
   - in `render`, draw the label with `text(...)` and the control (copy the "Start with Windows" toggle code for an on/off setting);
   - in `activate`, change `g_cfg`, call `config_save()`, and let the existing `InvalidateRect` redraw.

   A tray-menu entry is the other option: see `tray_menu` and the `ID_PAUSE` handling in `src/main.c`.

7. Document the key in [USER-GUIDE.md](USER-GUIDE.md) and add a `CHANGELOG.md` entry.

Old `corners.ini` files without the key simply keep the default. Unknown keys are ignored, so an older Corners reading a newer file is also safe.

## 5. Change the settings panel look or layout

All of this is in `src/settings.c`. The panel is drawn by hand with GDI+ on an acrylic background; there are no standard Windows controls. The look follows a few fixed rules: one accent #0A84FF, green #34C759 switches, inset cards (radius 12, 1 px stroke) with small uppercase captions, round translucent pills and buttons. Keep to them so the panel stays consistent.

### Layout constants (in DIPs)

Every position is in device-independent pixels (DIPs, 1/96 inch). The code scales them at draw time.

| Constant | Value | What it is |
| --- | --- | --- |
| `WIN_W`, `WIN_H` | 360, 518 | panel size |
| `EDGE` | 12 | gap to the taskbar and the screen edge |
| `CLOSE_BTN` | 312, 16, 32 x 32 | the round X button |
| `CARD1` | 12, 92, 336 x 234 | the CORNERS card |
| `PILLS[4]` | 150 x 34 each | the four corner pills, in `Corner` order TL, TR, BL, BR |
| `SCREEN` | 82, 150, 196 x 118 | the screen picture in the middle |
| `CARD2` | 12, 362, 336 x 144 | the GENERAL card |
| `SEGBOX` | 26, 400, 308 x 32 | the delay segmented control |
| `TOGGLE` | 288, 460, 46 x 28 | the Start with Windows switch |

Fixed positions also appear inside `render` (badge at 22, 22; title at y 14; status at y 37; captions 22 above each card; delay label at y 372; divider at y 446.5; Start with Windows at y 455 and its subtitle at y 476) and `draw_screen` (corner dot inset 12, radius 4.5).

### DPI rules

- Lay out and draw only in DIPs. `paint` calls `GdipScaleWorldTransform(g, s, s, 0)` with `s = dpi_scale()` (`GetDpiForWindow / 96`), so `render` never multiplies by DPI itself.
- `hit_test` divides mouse pixels by the same scale. If you add an element, add it to `hit_test`, or it will not respond to clicks.
- Anything handed to Windows in real pixels must be multiplied by `dpi_scale()`, like the menu position in `pick_action`.
- The panel size and position come from `place_panel` (`MulDiv(WIN_W, dpi, 96)` for the taskbar's monitor), which `WM_DPICHANGED` calls again.
- Check at 100% and at 200% scaling (DPI 192). At 200%, a one-pixel line at 100% is two pixels.

### Colors (`Theme`)

`theme()` returns a `Theme` struct (`text, sub, card, stroke, divider, fill, fill_hover, fill_press, seg_thumb, switch_off, shadow, bg, pill_border`) with one set of values for light mode and one for dark, chosen by `apps_light_theme()`, plus a third set of opaque system colours (`GetSysColor`) when High Contrast is on (`g_hc`). `bg` is the opaque panel colour used when there is no acrylic (`g_solid`); `pill_border` is 0 normally and the text colour under High Contrast, where outlines replace translucent fills. A new colour must get a value in all three sets. Colors are `ARGB` written `0xAARRGGBB`; the alpha byte matters because the acrylic shows through (`card` is `0xB3FFFFFF` in light mode, 70% white). The accent (`ACCENT` #0A84FF, `ACCENT_LT` #6EBCFF) and the switch green (`SWITCH_ON` #34C759) are the same in both themes; the Windows accent colour is not used. The panel redraws itself when the user switches light or dark mode (`WM_SETTINGCHANGE` with `ImmersiveColorSet`) or High Contrast (`SPI_SETHIGHCONTRAST`).

Fonts are made in `paint`: "Segoe UI Variable Text" falling back to "Segoe UI" for body (14), small (12.5) and corner-pill (13.5, so "Previous Desktop" fits; an ellipsis otherwise) text, and "Segoe UI Variable Text Semibold" falling back to "Segoe UI Semibold" for the selected segment (14), the title (17) and the captions (11.5). Sizes are in DIPs.

### Keep GDI+ objects freed

The settings window is the only part of Corners that uses much memory, and it gives that memory back when closed. Keep it that way:

- Every `pGdipCreate...` needs a matching `pGdipDelete...` or `pGdipDisposeImage` in the same function. `fill_round`, `text` and `chevron_down` show the pattern.
- GDI+ is not linked. It is loaded with `LoadLibraryW` in `gdip_load` when the window opens and unloaded in `WM_DESTROY` (`gdip_unload`, then `app_trim_memory`). To call a GDI+ function that is not used yet, add it to the `GP_FUNCS(X)` list with its exact flat-API name and argument types, then call it as `p<Name>`. A misspelled name makes `gdip_load` fail, and then the settings window does not open at all.
- Never keep GDI+ objects in globals that outlive the window.
- Check: with Settings open Corners uses about 3.2 MB private memory; after closing it should fall back to about 2.2 to 2.4 MB. Use the measuring snippet in [7. Release checklist](#7-release-checklist).

### Window frame

`apply_window_theme` sets dark mode, acrylic (`DWMWA_SYSTEMBACKDROP_TYPE` = 3) and rounded corners, and extends the frame over the whole client area. `paint` therefore clears to fully transparent (`GdipGraphicsClear(g, 0)`) before drawing. Drawing an opaque full-window background would hide the acrylic, so `render` does that only when `g_solid` is set (High Contrast, or the backdrop attribute failed on Windows before 11 22H2). The panel is `WS_POPUP | WS_THICKFRAME` with `WM_NCCALCSIZE` returning 0: the thick frame is what keeps DWM's rounded corners, shadow and backdrop on a borderless popup. It closes with the X, Esc, or a click elsewhere (`WM_ACTIVATE`), but not while the corner menu is open (`g_in_menu`); if another app took focus while the menu was open, it closes when the menu closes. `place_panel` keeps it inside the monitor.

## 6. Change polling and trigger behavior

### Where the numbers live

In `src/main.c`:

```c
#define TICK_MS     100
#define MARGIN_PX   2
```

and in `wWinMain`:

```c
    SetCoalescableTimer(g_host, ID_TIMER, TICK_MS, NULL, 50);
```

- `TICK_MS` is how often the pointer position is checked. Each tick wakes the process once. 100 ms means about 10 cheap wake-ups a second, whatever the mouse is doing. Halving it doubles the wake-ups and also changes how delays round (see recipe 4).
- The last argument, 50, is the tolerance in ms that lets Windows group this timer with others to save power. Lowering it makes timing more exact and costs a little battery.
- `MARGIN_PX` is how close to the corner, in physical pixels, the pointer must be. 2 means the corner 2 x 2 pixel square. On a 200% screen that is 1 x 1 DIP, and Windows stops the pointer at the screen edge, so it is easy to hit. A larger margin makes corners trigger by accident.

### How a tick decides (`tick()` in `src/logic.c`)

`on_tick` in `src/main.c` finds which corner the pointer is in (`corner_at`), drops corners that touch another monitor (`g_active_corners`, from `corner_mask`), and checks mouse buttons, modifier keys (Shift, Ctrl, Alt, Win) and full-screen apps only when the pointer is at a corner. Then `tick()` decides:

1. Entering a new corner (or leaving one) resets the count and the "already fired" flag.
2. Nothing happens at no corner or after the corner already fired this visit. While paused, the visit is marked as fired, so unpausing in a corner needs a fresh entry.
3. A held mouse button or modifier key, or a full-screen app, blocks the corner until the pointer leaves it (so dragging into a corner never fires it).
4. Otherwise it fires once the delay has passed, and then not again until the pointer leaves and comes back.

### Tests

`tick()` takes `tick_ms` as an argument, so the tests do not depend on `TICK_MS`. They pass 100 and use their own 1920 x 1080 screen with margin 2. The relevant tests in `tests/test_logic.c` are `test_tick_no_delay_fires_once`, `test_tick_empty_corner`, `test_tick_delay`, `test_tick_leave_cancels`, `test_tick_buttons_block_until_leave`, `test_tick_fullscreen_blocks`, `test_tick_paused`, `test_tick_unpause_needs_reentry`, `test_tick_no_overflow`, `test_corner_hits`, `test_corner_outside_primary` and `test_corner_mask`.

- If you change only `TICK_MS` or `MARGIN_PX`, the tests still pass but no longer match the real values. Update the numbers in `test_tick_delay` and `at()` if you want them to.
- If you change the rules in `tick()`, write the new rule as a failing test first. Example: the rule "unpausing while resting in a corner does not fire" is pinned by this test, `test_tick_unpause_needs_reentry`:

  ```c
  static void test_tick_unpause_needs_reentry(void) {
      Config c = cfg(0); c.paused = 1; TickState s = { C_NONE, 0, 0 };
      CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_NONE);
      c.paused = 0;
      CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_NONE);   /* still resting: no fire */
      tick(&s, &c, C_NONE, 0, 0, 100);
      CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_MONITORSOFF);
  }
  ```

  Then change `tick()` until it passes and every other test still passes.

Keep the expensive checks (`GetAsyncKeyState`, `foreground_is_fullscreen`) inside the `hit != C_NONE && !(already fired)` branch of `on_tick`; that is why a normal tick costs almost nothing. After any change here, measure CPU (recipe 7). It should stay well under 100 ms over 30 seconds (usually below the 16 ms timer resolution).

## 7. Release checklist

This is the full release checklist. [BUILDING.md](BUILDING.md#9-release-checklist) has a short version. Run these from the project folder in PowerShell.

1. **Tests pass.**

   ```powershell
   ./build.ps1 test
   ```

   It must print `ALL PASS (N checks)`.

2. **App builds with no warnings.**

   ```powershell
   ./build.ps1 app
   ```

   It prints the size of `build\Corners.exe` (about 150 KB today, 152,064 bytes for 1.3.0). A big jump means something heavy was linked in.

3. **Bump the version** in `src/app.rc` (`FILEVERSION`, `PRODUCTVERSION` and the `"FileVersion"` and `"ProductVersion"` strings) and the `version` attribute of `assemblyIdentity` in `src/app.manifest`, if this is a release users will notice. (Both say 1.3.0 today.) The installer takes its version from the built exe, so there is nothing to change in `installer/HotCorners.iss`.

4. **Install your build.** It stops and restarts a running Corners:

   ```powershell
   ./install.ps1
   ```

   The script asks the running Corners to quit (`--quit`), copies `build\Corners.exe` to `%USERPROFILE%\Apps\Corners\`, keeps the existing `corners.ini`, refreshes the Startup shortcut and starts the new copy.

5. **Measure memory and CPU** of the installed copy. Leave the mouse still or move it normally for 30 seconds while this runs:

   ```powershell
   $p = Get-Process Corners; $cpu0 = $p.TotalProcessorTime; Start-Sleep 30; $p.Refresh(); '{0:N2} MB private, {1:N2} MB working set, {2} threads, {3:N0} ms CPU in 30 s' -f ($p.PrivateMemorySize64 / 1MB), ($p.WorkingSet64 / 1MB), $p.Threads.Count, ($p.TotalProcessorTime - $cpu0).TotalMilliseconds
   ```

   Expected when idle: about 1.6 to 1.7 MB private, about 0.5 MB working set, CPU well under 100 ms per 30 s (usually 0 or 16, because it is below the 16 ms timer resolution). One thread is normal; Windows sometimes adds a few idle thread-pool threads. Open Settings, close it, wait a few seconds and run it again: about 2.2 to 2.4 MB private is normal after closing.

6. **Verify a corner live.** Push the pointer into a corner that has an action (for example bottom-right = Desktop) and check it fires once. Visit it again (Desktop restores the windows). Then check whatever you changed. Right-click the tray icon and check Settings, Pause and Quit.

7. **Build and test the installer.** Run `./build.ps1 installer` (needs Inno Setup 6, see [BUILDING.md](BUILDING.md#6-installer-setupexe)), run `dist\HotCorners-Setup-<version>.exe`, and test it: install, fire a harmless corner, run the Setup again while Corners runs (an upgrade keeps `corners.ini`), `Corners.exe --quit`, uninstall from Settings > Apps > Installed apps. Signing `Corners.exe` and the Setup is recommended (SmartScreen).

8. **Update the docs.** Update `CHANGELOG.md` with the date, what changed for the user, and anything that changes how `corners.ini` loads (renamed or retired actions, new keys). Update [USER-GUIDE.md](USER-GUIDE.md) if the user sees something new, and the check count in [BUILDING.md](BUILDING.md) if it changed.

9. **Commit** code and docs together. `build/` and `dist/` are ignored by `.gitignore`, so only real project files are staged:

   ```powershell
   git status
   ```

   ```powershell
   git add -A
   ```

   ```powershell
   git commit -m "Short description of the change"
   ```

10. **Tag and publish.** Tag the commit with the version, push it, and upload the Setup to GitHub Releases:

    ```powershell
    git tag v1.3.0
    ```

    ```powershell
    git push origin main --tags
    ```

    On GitHub, open **Releases** > **Draft a new release**, pick the tag, paste the `CHANGELOG.md` section as the description, attach `dist\HotCorners-Setup-<version>.exe`, and publish.
