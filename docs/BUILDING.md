# Building Hot Corners

This page takes you from a fresh Windows PC to a running build of Hot Corners. It explains each build step,
how to build the installer (`HotCorners-Setup-<version>.exe`), how to remove everything again, and how to make
a release. All commands are PowerShell. Run them from the folder you cloned the repository into
(`git clone https://github.com/qSbinA/hot-corners-for-windows.git`, then `cd hot-corners-for-windows`).

If something goes wrong, see [TROUBLESHOOTING.md](TROUBLESHOOTING.md).

## Quick version

1. Install the compiler (once per PC):

   ```powershell
   ./setup-toolchain.ps1
   ```

2. Run the tests and build the app:

   ```powershell
   ./build.ps1 all
   ```

3. Install your build:

   ```powershell
   ./install.ps1
   ```

   Hot Corners now runs in the tray and starts with Windows.

4. Optional: build the installer that other people download (needs Inno Setup 6, see
   [6. Installer](#6-installer-setupexe)):

   ```powershell
   ./build.ps1 installer
   ```

If PowerShell refuses to run scripts ("running scripts is disabled on this system"), allow local scripts for
your user once:

```powershell
Set-ExecutionPolicy -Scope CurrentUser RemoteSigned
```

## 1. The toolchain

Hot Corners is plain C. It needs three programs, all from one package, **LLVM-MinGW** (UCRT flavour, by Martin
Storsjö):

| Program | Job |
|---|---|
| `gcc` | Compiles the C files and links `Corners.exe`. (In LLVM-MinGW, `gcc` is a front end for `clang`.) |
| `windres` | Compiles `src/app.rc` (icons, manifest, version info) into `build/app.res`. |
| `clang` | The real compiler behind `gcc`. `setup-toolchain.ps1` prints its version. |

`setup-toolchain.ps1` does this:

1. Reloads `PATH` from the registry (Machine + User), so it also sees a compiler installed after this terminal
   was opened.
2. If `gcc` is not found, installs the package with winget:

   ```powershell
   winget install --id MartinStorsjo.LLVM-MinGW.UCRT -e --accept-source-agreements --accept-package-agreements
   ```

3. Compiles and runs a hello-world C file in a temporary folder (then deletes it) to prove the compiler works.
4. Checks that `windres` is there and prints the `clang` version.

You can run it again at any time. When the compiler is already installed, it only does the check. The package
takes about 150 MB on disk.

winget comes with Windows 11 ("App Installer"). If it is missing, install App Installer from the Microsoft Store.

## 2. Build targets

```powershell
./build.ps1 test
```

```powershell
./build.ps1 app
```

```powershell
./build.ps1 clean
```

```powershell
./build.ps1 all
```

```powershell
./build.ps1 installer
```

| Target | What it does |
|---|---|
| `app` (default, same as plain `./build.ps1`) | Draws the icons, compiles the resources, builds `build/Corners.exe`, prints its size. |
| `test` | Compiles `tests/test_logic.c` with `src/logic.c` into `build/test_logic.exe` and runs it. Prints `ALL PASS (N checks)` (2395 today; the count grows with every action added) or the failing checks. The exit code is 0 when every check passes and non-zero otherwise (1 for failed checks, or the compiler's code if it did not compile). |
| `clean` | Deletes the whole `build/` and `dist/` folders. Nothing else. |
| `all` | `test`, then `app`. If a test fails, the app is not built. |
| `installer` | `test`, then `app`, then the Setup: `dist/HotCorners-Setup-<version>.exe` with Inno Setup 6 (see [6. Installer](#6-installer-setupexe)). Stops at the first failing step. |

`build.ps1` reloads `PATH` from the registry first, so it works in a terminal opened before the compiler was
installed. If `gcc` is missing, it stops and points you to `./setup-toolchain.ps1`. It stops at the first
failing step.

### What each flag does

App build (`./build.ps1 app`):

```
gcc -std=c11 -Wall -Wextra -Werror -Wno-missing-field-initializers -municode -Os -s -mwindows -DUNICODE -D_UNICODE
    src/main.c src/logic.c src/actions.c src/settings.c build/app.res -o build/Corners.exe
    -luser32 -lgdi32 -lshell32 -ldwmapi -lole32 -luuid -luxtheme -ladvapi32 -lcomctl32 -lpsapi
```

| Flag | Meaning |
|---|---|
| `-std=c11` | Standard C11, no GNU extensions assumed. |
| `-Wall -Wextra` | Turn on nearly all useful warnings. |
| `-Werror` | Any warning fails the build. Fix the warning; do not remove the flag. |
| `-Wno-missing-field-initializers` | Allow `X x = { sizeof x };` style partial initializers (common in Win32 code). |
| `-municode` | Entry point is `wWinMain` (wide-character command line). |
| `-Os` | Optimize for size. |
| `-s` | Strip symbols from the exe (smaller file). |
| `-mwindows` | GUI app: no console window opens. |
| `-DUNICODE -D_UNICODE` | Win32 macros map to the wide (`W`) functions. |
| `build/app.res` | The compiled resources from `windres`, linked in. |

| Library | Used for |
|---|---|
| `user32` | Windows, messages, timer, cursor, menus, `SendInput`, monitors. |
| `gdi32` | Bitmaps (the settings window paints into a DIB), screenshot capture. |
| `shell32` | Tray icon (`Shell_NotifyIcon`), `SHQueryUserNotificationState`, launching apps. |
| `dwmapi` | Acrylic backdrop, dark mode, rounded corners of the settings panel. |
| `ole32`, `uuid` | COM, for the Startup shortcut (`IShellLink`). |
| `uxtheme` | Theme functions (dark menus). |
| `advapi32` | Registry reads (theme, screen saver, Startup state). |
| `comctl32` | `LoadIconMetric` (sharp tray icon at any scale), Common Controls 6. |
| `psapi` | `EmptyWorkingSet` (memory trim after the settings window closes). |

GDI+ is **not** linked. `settings.c` loads `gdiplus.dll` with `LoadLibrary` only while the settings window is
open, then unloads it.

Test build (`./build.ps1 test`):

```
gcc -std=c11 -Wall -Wextra -Werror tests/test_logic.c src/logic.c -o build/test_logic.exe
```

`logic.c` has no Windows calls, so the tests are an ordinary console program.

Resources:

```
windres src/app.rc -O coff -o build/app.res
```

`-O coff` writes an object file the linker can take. `app.rc` pulls in `app.manifest` (Per-Monitor V2 DPI,
UTF-8, Common Controls 6, `asInvoker`), the three icons from `build/`, and the version info (ProductName "Hot
Corners", CompanyName "Hot Corners for Windows", version 1.3.0).

## 3. Icons

The icons are not stored in git. `tools/make-icons.ps1` draws them fresh on every app build with
System.Drawing, which comes with Windows PowerShell. It writes PNG-in-ICO files and three PNGs into `build/`:

| File | Sizes (px) | Look |
|---|---|---|
| `app.ico` | 16, 20, 24, 32, 40, 48, 64, 128, 256 | A grey "mirror glass" disc (#A8ACB3 to #62676F) with a white screen symbol whose top-left "hot" corner (a bracket and a dot) is highlighted. Used for the exe, Explorer and the Setup. |
| `tray_light.ico` | 16, 20, 24, 32, 40, 48, 64 | Line-only, two shades, no background: the screen outline in grey #8E8E93, the hot corner in #1C1C1E. For a light taskbar. |
| `tray_dark.ico` | 16, 20, 24, 32, 40, 48, 64 | The same with #98989D and white. For a dark taskbar. |
| `wizard-55.png`, `wizard-110.png`, `wizard-165.png` | 55, 110, 165 | The app icon for the installer's header picture (100 %, 200 %, 300 % scaling). |

The settings panel's header badge draws the same symbol in code (`badge` in `src/settings.c`). If you change
the symbol, change both. A drawing error stops the build (`$ErrorActionPreference = 'Stop'`), so stale icons are
never shipped.

To redraw only the icons:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/make-icons.ps1
```

`windres` must run after the icons exist. That is why `app.rc` refers to `../build/*.ico` and `build.ps1`
runs `make-icons.ps1` first.

## 4. Outputs

Everything generated goes in `build/` (ignored by git):

| File | About |
|---|---|
| `Corners.exe` | The app, about 150 KB (152,064 bytes for 1.3.0). |
| `test_logic.exe` | The unit tests, about 75 KB. |
| `app.res` | Compiled resources, about 45 KB. |
| `app.ico`, `tray_light.ico`, `tray_dark.ico` | Icons, about 32 KB / 5 KB / 5 KB. |
| `wizard-*.png` | Installer header pictures. |
| `corners.ini` | Only appears if you ran `build/Corners.exe` directly. The ini always lives next to the exe. |

`./build.ps1 installer` also writes `dist/HotCorners-Setup-<version>.exe` (ignored by git too).

Note: if Microsoft Defender's "Use advanced protection against ransomware" rule is on, Defender may block a new
unsigned build such as `build/Corners.exe` from running ("Access is denied"). Running the installed copy at
`%USERPROFILE%\Apps\Corners\Corners.exe` and allowing that one file is the simplest fix. See
[TROUBLESHOOTING.md](TROUBLESHOOTING.md#access-is-denied-when-starting-hot-corners-or-a-new-build).

## 5. Install (developer, from a source build)

`install.ps1` is the developer install: it copies your own build into place. Everyone else uses the Setup
from [6. Installer](#6-installer-setupexe).

```powershell
./install.ps1
```

```powershell
./install.ps1 -NoStart
```

What `install.ps1` does, in order:

1. Stops with "build\Corners.exe was not found. Build it first: ./build.ps1 all" if there is no build.
2. Asks the installed Corners to quit cleanly (`Corners.exe --quit`, which removes its tray icon), then
   force-stops only a `Corners` that is still running from `%USERPROFILE%\Apps\Corners`, never another program
   with the same name.
3. Copies `build\Corners.exe` to `%USERPROFILE%\Apps\Corners\` (always this path, the same one the Setup uses).
4. Creates `corners.ini` there **only if it does not exist**, with all four corners None, delay 0, not paused.
   Your existing settings are never overwritten.
5. Creates the Startup shortcut `Corners.lnk` pointing at the installed exe (this is "Start with Windows").
6. Starts Corners (skipped with `-NoStart`), then prints the installed path, the shortcut target, whether
   Corners is running, and the ini contents.

To update after a code change: `./build.ps1 all`, then `./install.ps1` again. Your settings are kept.

`install.ps1` does not create the Start menu shortcut or the Installed apps entry. Only the Setup does.

## 6. Installer (Setup.exe)

The file people download is `HotCorners-Setup-<version>.exe`, built with **Inno Setup 6** from
`installer/HotCorners.iss`.

### Install Inno Setup (once per PC)

```powershell
winget install --id JRSoftware.InnoSetup --exact --scope user
```

`build.ps1` looks for `ISCC.exe` in `%LOCALAPPDATA%\Programs\Inno Setup 6` (the per-user install above) and in
`Program Files`. If it is missing, it prints the winget command above and stops.

### Build it

```powershell
./build.ps1 installer
```

This runs the tests, builds the app (icons included), then compiles the Setup. The output is
`dist\HotCorners-Setup-1.3.0.exe` (the version comes from the built exe). Its name and size are printed at
the end.

### What the Setup does

- Installs for the current user only: no administrator prompt, nothing outside the user's profile
  (`PrivilegesRequired=lowest`).
- Installs `Corners.exe` and `LICENSE.txt` to `%USERPROFILE%\Apps\Corners` (no folder page; only the
  `/DIR=` command-line switch can change it). Shows the MIT license page.
- Adds a Start menu shortcut **Hot Corners**.
- Offers **Start Hot Corners when I sign in to Windows** (ticked by default), on a fresh install only. It creates
  the same `Startup\Corners.lnk` that the app's own switch uses, so the two stay in step. On an upgrade the
  option is not shown and the user's choice is kept.
- Adds **Hot Corners** to Settings > Apps > Installed apps, with an uninstaller (`unins000.exe`).
- Before copying files it closes a running Corners: first `Corners.exe --quit`, then `taskkill` for this user
  only if it is still running, so no dead tray icon is left.
- At the end, **Open Hot Corners now** starts the app with `--settings`, so the settings panel opens.
- Keeps `corners.ini` on upgrade. The uninstaller closes the app (only after the user confirms), then removes
  the program, both shortcuts and `corners.ini`.
- Needs Windows 11 22H2 or later (`MinVersion=10.0.22621`) on x64.
- Never change `AppId` in the `.iss` file. Windows uses it to recognise upgrades and the uninstaller.

### Silent install

For scripts or a quiet install:

```powershell
.\HotCorners-Setup-1.3.0.exe /VERYSILENT
```

A silent install still starts the app (without opening the panel). Other switches: `/DIR="path"` for another
folder, and `/TASKS="startup"` (or `/TASKS=""`) to choose Start with Windows. Note that `install.ps1`,
`uninstall.ps1` and the Defender exclusion example in [TROUBLESHOOTING.md](TROUBLESHOOTING.md) assume the
default folder, `%USERPROFILE%\Apps\Corners`. Silent uninstall:

```powershell
& "$env:USERPROFILE\Apps\Corners\unins000.exe" /VERYSILENT
```

### Test it

Use a test account or a spare PC if you can, because the Setup replaces any installed copy:

1. Run `dist\HotCorners-Setup-<version>.exe`. SmartScreen may warn (the file is not signed): **More info** >
   **Run anyway**.
2. Check: the panel opens above the tray; **Hot Corners** is in the Start menu and in Settings > Apps >
   Installed apps; `%USERPROFILE%\Apps\Corners\Corners.exe` is there; the Startup shortcut exists if you ticked
   the option.
3. Pick an action for a corner and fire it. Use a harmless one: Desktop, File Explorer, Screenshot.
4. With Corners running, run the same Setup again (upgrade). It must close the app, keep `corners.ini` and
   start again.
5. Run `Corners.exe --quit` and check the tray icon disappears.
6. With Corners running, uninstall from Installed apps. The app closes, and the folder and both shortcuts are
   gone.

### Change the version

The version lives in two files. Change both together:

- `src/app.rc`: `FILEVERSION` and `PRODUCTVERSION` (`1,3,0,0`) and the `"FileVersion"` and `"ProductVersion"`
  strings (`"1.3.0"`).
- `src/app.manifest`: the `version` of `assemblyIdentity` (`1.3.0.0`).

The installer reads the version from the built `build\Corners.exe` (`GetVersionNumbersString`), so the Setup's
version and file name follow automatically. Add a matching section to `CHANGELOG.md`.

### Code signing (recommended)

The exe and the Setup are not signed. Windows SmartScreen therefore shows "Windows protected your PC" when
people download and run them, until the files build up reputation. Signing both files (for example with Azure
Trusted Signing or a code-signing certificate, using `signtool`) removes most of that warning. Sign
`build\Corners.exe` before the Setup is compiled, then sign the Setup itself.

## 7. Rebuild from zero

On a new PC, or if you want to be sure nothing old is left over:

```powershell
./setup-toolchain.ps1
```

```powershell
./build.ps1 clean
```

```powershell
./build.ps1 all
```

```powershell
./install.ps1
```

If the installed copy is blocked by Defender, or Monitors Off locks the PC, see
[TROUBLESHOOTING.md](TROUBLESHOOTING.md).

## 8. Unbuild (take it all away)

Each step is separate. Do only the ones you want.

**Delete the build output** (the source stays):

```powershell
./build.ps1 clean
```

**Uninstall Corners.** If you installed it with the Setup, the easiest way is Settings > Apps > Installed apps >
**Hot Corners** > **Uninstall**. Or use the script. First preview what would happen (changes nothing):

```powershell
./uninstall.ps1 -WhatIf
```

Then:

```powershell
./uninstall.ps1
```

If the Setup's uninstaller (`unins000.exe`) is in the install folder, the script runs it first, which also
removes the Installed apps entry. Then it asks Corners to quit (`--quit`), stops what is left of the installed
copy, deletes `Startup\Corners.lnk` and deletes `%USERPROFILE%\Apps\Corners` (the exe and your `corners.ini`),
then prints a summary. Options:

| Option | Effect |
|---|---|
| `-KeepSettings` | Keep `corners.ini` (your corner choices) so a later install picks them up. After a Setup install it still runs the Setup's uninstaller (so the Installed apps entry goes away) and puts `corners.ini` back afterwards. |
| `-WhatIf` | Show every step without doing it. Works with `-KeepSettings` too. |

`uninstall.ps1` does not change any Windows setting. If you added a Defender exclusion for `Corners.exe` or
changed the "require sign-in on wakeup" setting yourself, undo those by hand (see
[TROUBLESHOOTING.md](TROUBLESHOOTING.md)). It also does not uninstall the compiler and does not touch the
project folder.

**Remove the compiler** (only if nothing else on the PC needs it):

```powershell
winget uninstall --id MartinStorsjo.LLVM-MinGW.UCRT -e
```

**Remove the project itself:** delete the folder you cloned. Its git history goes with it.

## 9. Release checklist

The full release checklist is in
[CHANGING-FEATURES.md, section 7](CHANGING-FEATURES.md#7-release-checklist). In short:

1. `./build.ps1 all` passes with no warnings (`-Werror` makes any warning a failure).
2. Bump the version in `src/app.rc` and `src/app.manifest` (see [Change the version](#change-the-version)) and
   add the `CHANGELOG.md` section.
3. Build the installer: `./build.ps1 installer`.
4. Run `dist\HotCorners-Setup-<version>.exe` and test it as in [Test it](#test-it): install, fire a harmless
   corner (File Explorer, Desktop, Screenshot), upgrade while running, uninstall. Prefer harmless actions;
   Monitors Off, Lock and Screen Saver interrupt your session.
5. Check memory and CPU against the baselines (idle about 1.6 MB private, 1 thread, CPU well under 100 ms
   per 30 s).
6. Recommended: sign `Corners.exe` and the Setup (see [Code signing](#code-signing-recommended)).
7. Commit code and docs together, tag the release (for example `v1.3.0`), push the tag, and upload
   both `dist\HotCorners-Setup-<version>.exe` and `dist\HotCorners-Setup.exe` to a new release on the
   GitHub Releases page. The README's "Click here to install the latest version" link downloads
   `HotCorners-Setup.exe` from the latest release, so that fixed-name copy must be on every release.
