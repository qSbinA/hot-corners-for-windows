# Changelog

All notable changes to Hot Corners for Windows are recorded here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow
[Semantic Versioning](https://semver.org/).

Version 1.3.0 is the first public release. Versions 1.0.0 to 1.2.0 were never published; they are listed
here so the history is complete.

## [Unreleased]

## [1.3.0] - 2026-12-20

First public release, with a Setup.exe installer.

### Added
- **Installer.** `./build.ps1 installer` builds `dist\HotCorners-Setup-1.3.0.exe` with Inno Setup 6
  (`installer/HotCorners.iss`). It installs for the current user only (no admin prompt) to
  `%USERPROFILE%\Apps\Corners`, adds a Start menu shortcut "Hot Corners", offers "Start Hot Corners when I
  sign in to Windows" (on a fresh install only, so an upgrade keeps your choice), adds an entry with an
  uninstaller to Settings > Apps > Installed apps, keeps `corners.ini` on upgrade and removes it on
  uninstall. Needs Windows 11 22H2 or later, x64. Shows the license page. Silent install with
  `/VERYSILENT` (also `/DIR=` and `/TASKS=`; the scripts and docs assume the default folder).
- `Corners.exe --quit` closes a running copy cleanly (tray icon removed), waiting up to 5 s. The
  installer and the scripts use it.
- Keyboard use of the settings panel: Tab / Shift+Tab and the arrow keys move between the corners, the
  delay, the switch and X, with a blue focus ring; the arrows change the delay when it has focus; Enter or
  Space opens a corner's menu or flips the switch; Esc closes.
- `LICENSE`: MIT with the Commons Clause (free to use, change and share; not for sale). Full version info in the exe: ProductName "Hot Corners", CompanyName
  "Hot Corners for Windows", version 1.3.0.
- `setup-toolchain.ps1`: installs the LLVM-MinGW compiler with winget.
- `uninstall.ps1`: removes Hot Corners and its Startup shortcut (supports `-WhatIf`).
- `./build.ps1 all` (tests, then app) and `./build.ps1 clean`. `build.ps1` stops with a clear message
  when `gcc` is not found.
- `install.ps1 -NoStart` (install a source build without starting it).
- `tools/make-icons.ps1` also draws the installer header pictures and fails the build on a drawing error.
- Documentation: user guide, troubleshooting, Mac to Windows cheat sheet, building, architecture and
  changing features guides, and this changelog.
- More unit tests, including a test that pins all 20 action names so a rename fails the build.

### Changed
- New icons. App icon: a grey glass disc with a white screen symbol. Tray icon: line-only, two shades, a
  screen outline with its top-left "hot" corner highlighted. The panel header badge matches, and the
  installer header shows the app icon.
- The settings window is now a panel above the tray: acrylic background, a header with a badge, a status
  line and a round X, CORNERS and GENERAL cards with uppercase captions, round corner buttons, a segmented
  delay control and a green switch, with one blue accent (#0A84FF). It closes with X, Esc or a click
  elsewhere, and a tray click opens or closes it. Idle cost is unchanged: the panel's drawing library is
  still loaded only while it is open.
- In the panel, long action names fit (with an ellipsis if a name is still too long); the background is
  opaque when acrylic is not available or High Contrast is on (High Contrast uses the system colours); the
  panel is kept on screen; it closes if you click another app while the corner menu is open.
- `corners.ini` is read leniently: spaces around keys and values are trimmed, letter case is ignored, a
  UTF-8 BOM is skipped, and `#` lines are comments (as `;` and `[` lines already were). Up to 8 KB is read.
- `corners.ini` is saved safely: written to `corners.ini.tmp`, then moved over `corners.ini`.
- The tray menu opens at the icon (also from the keyboard and with a taskbar at the top).
- `install.ps1` is now the developer install of a source build: it quits the app cleanly, stops only the
  installed copy, never overwrites an existing `corners.ini`, and writes all-None corners when there is
  none. `uninstall.ps1` runs the Setup uninstaller when one is there.
- `./build.ps1 clean` also deletes `dist/`.

### Fixed
- A point on another monitor is never treated as a corner of the main screen.
- Unpausing while the pointer rests in a corner no longer fires at once; it needs a fresh visit.
- A held Ctrl, Shift, Alt or Win key blocks a corner, like a held mouse button (a key combo sent on top
  of it would become a different shortcut).
- Task View and other Windows shell surfaces no longer count as a full-screen app, so a corner works
  while Task View is open.
- A full-screen app on another monitor no longer blocks the main screen's corners.
- Hide Others does nothing when no app is in front (only the desktop or the taskbar).
- The Screen Saver corner starts the chosen screen saver through Windows, so "On resume, display logon
  screen" still locks the PC. Ribbons runs only when no screen saver is chosen.
- Screenshot retries opening the clipboard when another app holds it for a moment.
- Play/Pause and Mute are sent as extended keys.
- The tray icon is retried at sign-in if the taskbar is not ready yet.
- Start with Windows respects "Disabled" in Task Manager > Startup apps (the switch shows off, and turning
  it on clears that).
- A counter overflow after resting in a corner for weeks; a drawing failure now skips a paint instead of
  crashing; the settings file and Startup paths are length-checked.
- The exe and manifest version stamps now match the release version.

## 1.2.0 - 2026-12-19

### Changed
- Screenshot now copies the whole monitor under the pointer straight to the clipboard instead of
  opening the Snipping Tool overlay (Win+Shift+S). Nothing is saved to a file; paste it anywhere.

### Added
- A short white flash (a fraction of a second) over that monitor after a screenshot. It never takes
  focus and is skipped when Settings > Accessibility > Visual effects > Animation effects is off.

## 1.1.0 - 2026-12-19

### Added
- 12 corner actions: Next Desktop, Previous Desktop, Screen Saver (the chosen saver, or Ribbons when none
  is set), Quick Settings (Win+A), Widgets (Win+W), Search (Win+S), File Explorer (Win+E), Screenshot,
  Clipboard (Win+V), Task Manager (Ctrl+Shift+Esc), Play/Pause and Mute.
- The corner menu is grouped: Windows and desktop, display and power, Windows panels and tools, media.

### Fixed
- The settings window opened behind other windows when the app was started a second time.
- Hide Others minimized the owner of a dialog that was in front.
- A corner that touches a second monitor fired while the pointer was only crossing to the other screen.
- The Win, Left and Right keys are sent as extended keys (Left and Right would otherwise read as
  numpad keys).

## 1.0.0 - 2026-12-19

First version.

### Added
- Tray app in native C11 and Win32 with four hot corners on the main screen and 8 actions: None,
  All Windows, Desktop, Monitors Off, Lock, Start Menu, Notifications, Hide Others.
- One 100 ms timer, no hooks or raw input. An action fires once per visit, never while a mouse button
  is held or a full-screen app is in front.
- Delay choices: Off, 0.15 s, 0.3 s, 0.5 s, 1 s.
- Settings in `corners.ini` next to the exe; only one copy runs (starting it again opens the settings).
- Tray icon that follows light and dark mode; menu with Settings, Pause hot corners and Quit.
- Settings window with rounded corners, light and dark mode, sharp at 200% scaling, and a Start with
  Windows switch.
- Unit tests for the corner logic, and `build.ps1` (`app` and `test`).
- `install.ps1`: installs to `%USERPROFILE%\Apps\Corners` and adds a Startup shortcut.

[Unreleased]: https://github.com/qSbinA/hot-corners-for-windows/compare/v1.3.0...HEAD
[1.3.0]: https://github.com/qSbinA/hot-corners-for-windows/releases/tag/v1.3.0
