<p align="center">
  <img src="docs/images/icon.png" width="112" alt="Hot Corners icon">
</p>

<h1 align="center">Hot Corners for Windows</h1>

<p align="center">
  Mac-style hot corners for Windows 11. Push the mouse pointer into a corner of the screen and an action runs.
</p>

<p align="center">
  <a href="https://github.com/qSbinA/hot-corners-for-windows/releases/latest/download/HotCorners-Setup.exe"><b>&#11015;&#65039; Click here to install the latest version</b></a>
</p>

<p align="center">
  <a href="https://github.com/qSbinA/hot-corners-for-windows/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/qSbinA/hot-corners-for-windows?label=version"></a>
  <img alt="Windows 11" src="https://img.shields.io/badge/Windows-11-0A84FF">
  <a href="LICENSE"><img alt="Free to use, not for sale" src="https://img.shields.io/badge/license-free%20to%20use%2C%20not%20for%20sale-34C759"></a>
</p>

<p align="center">
  <img src="docs/images/panel-light.png" width="380" alt="The Hot Corners settings panel in light mode">
  &nbsp;
  <img src="docs/images/panel-dark.png" width="380" alt="The Hot Corners settings panel in dark mode">
</p>

Hot Corners is a tiny tray app (the program file is `Corners.exe`), written in plain C against the
Windows API. It uses about 1.6 MB of memory when idle, runs on one thread and checks the pointer
10 times a second, so it costs almost nothing in CPU or battery. The settings open as a small panel
above the tray, in light or dark mode, and stay sharp at any display scaling.

## Features

- Four hot corners on your main screen. Each one can run one of 19 actions (or **None**).
- An optional delay before the action runs: Off, 0.15 s, 0.3 s, 0.5 s or 1 s.
- An action runs once per visit to a corner. It never runs while you hold a mouse button or a
  Ctrl, Shift, Alt or Win key, or while a full-screen app (a game or a video) is in front.
- Pause hot corners from the tray menu at any time.
- Optional start when you sign in to Windows.
- Works with the keyboard: Tab, the arrow keys, Enter and Esc.

## Every corner option

Click a corner's button in the settings panel and pick one of these. Each corner can have its own
action, and every corner starts as **None**.

<p align="center">
  <img src="docs/images/menu-light.png" width="380" alt="The corner menu with every action">
  &nbsp;
  <img src="docs/images/menu-dark.png" width="380" alt="The corner menu in dark mode">
</p>

| Group | Action | What it does |
|---|---|---|
| | **None** | The corner does nothing. |
| Windows and desktop | **All Windows** | Shows all your open windows (Task View). Same as Win+Tab. |
| | **Desktop** | Hides all windows to show the desktop. Use the corner again to bring them back. Same as Win+D. |
| | **Hide Others** | Minimises every window except the one you are using. Does nothing when no app is in front. |
| | **Next Desktop** | Moves to the next virtual desktop. Same as Win+Ctrl+Right. |
| | **Previous Desktop** | Moves to the previous virtual desktop. Same as Win+Ctrl+Left. |
| Display and power | **Monitors Off** | Turns the screen off. Move the mouse or press a key to wake it. |
| | **Screen Saver** | Starts the screen saver you picked in Windows settings (Ribbons if none is picked). |
| | **Lock** | Locks the PC straight away. Same as Win+L. |
| Windows panels and tools | **Start Menu** | Opens the Start menu, like pressing the Windows key. |
| | **Search** | Opens Windows Search. Same as Win+S. |
| | **Notifications** | Opens the notifications and calendar panel. Same as Win+N. |
| | **Quick Settings** | Opens the Wi-Fi, Bluetooth, volume and brightness panel. Same as Win+A. |
| | **Widgets** | Opens the Widgets board (news, weather). Same as Win+W. |
| | **File Explorer** | Opens a new File Explorer window. Same as Win+E. |
| | **Screenshot** | Copies a picture of the whole screen to the clipboard, with a quick white flash. Paste it anywhere with Ctrl+V. |
| | **Clipboard** | Opens clipboard history. Same as Win+V. |
| | **Task Manager** | Opens Task Manager. Same as Ctrl+Shift+Esc. |
| Media | **Play/Pause** | Plays or pauses whatever music or video is playing. |
| | **Mute** | Mutes the sound, or unmutes it. |

The [User guide](docs/USER-GUIDE.md#every-action) has more detail on each one.

## Download

**[Click here to install the latest version](https://github.com/qSbinA/hot-corners-for-windows/releases/latest/download/HotCorners-Setup.exe)** (`HotCorners-Setup.exe`).
Older versions and release notes are on the [Releases page](https://github.com/qSbinA/hot-corners-for-windows/releases).

## Install

1. Double-click the Setup file you downloaded. It installs for your user only, so it does not ask
   for an administrator password.
2. Follow the steps. You can tick **Start Hot Corners when I sign in to Windows**.
3. At the end, leave **Open Hot Corners now** ticked and click **Finish**.

The program goes to `%USERPROFILE%\Apps\Corners`, and you get a **Hot Corners** entry in the Start
menu. To update, run a newer Setup over the old one. Your corner choices are kept.

### "Windows protected your PC"

The program is not code-signed yet, so Microsoft Defender SmartScreen may show a blue box when you
open the Setup file. Click **More info**, then **Run anyway**. See
[Troubleshooting](docs/TROUBLESHOOTING.md#windows-protected-your-pc) for more.

## First use

1. After you install, the settings panel opens above the tray, at the bottom right of the screen.
2. Click one of the four round buttons (one per corner of the screen) and pick an action from the
   menu. It is saved straight away. Every corner starts as **None**.
3. Push the pointer into that corner of the screen. The action runs.
4. To open the settings again, click the Hot Corners icon in the taskbar tray (you may need to open
   the `^` arrow first). Right-click the icon to pause hot corners or quit.

## The settings panel

- **Corners:** one button per corner of the screen. Click it to choose that corner's action.
- **Delay before action:** how long the pointer must rest in a corner before the action runs.
- **Start with Windows:** start Hot Corners in the tray when you sign in.
- The status line at the top tells you how many corners are set, or that hot corners are paused.

The panel closes with the X button, Esc, or a click anywhere else. Your choices are saved in
`corners.ini` next to the program. The [User guide](docs/USER-GUIDE.md#the-settings-panel) has the
details.

## Uninstall

Open **Settings > Apps > Installed apps**, find **Hot Corners**, click **...** and choose
**Uninstall**. This closes the app and removes it, its Start menu and sign-in shortcuts, and your
corner choices.

## Requirements

- Windows 11 version 22H2 or later, 64-bit.
- No administrator rights needed.

## Known limitations

- **Not code-signed yet.** SmartScreen warns you on download and first run (see above). If
  Microsoft Defender's "Use advanced protection against ransomware" rule is turned on, Defender may
  also block the unsigned program from starting. [Troubleshooting](docs/TROUBLESHOOTING.md) shows
  how to allow it.
- **Administrator windows.** When the window in front runs as administrator (Task Manager, Terminal
  (Admin), an installer), Windows does not let Hot Corners send keys to it, so most actions do
  nothing. Click another window first.
- **Screen readers.** The settings panel works with the keyboard, but Narrator sees it as one window
  and does not announce its buttons yet.
- **Main screen only.** Only the corners of your main screen are hot corners.
- **Monitors Off can feel like Lock.** On many laptops, turning the screen off also puts the PC
  into standby. If Windows asks for a sign-in after standby, you will need to sign in again. See
  [Monitors Off and signing in](docs/USER-GUIDE.md#monitors-off-and-signing-in).

## Build from source

You need Windows 11, PowerShell and Git. If you do not have Git, install it with
`winget install --id Git.Git -e`, or use **Code > Download ZIP** on the repository page and unzip it.
Get the code, then run the rest from the repository folder:

```powershell
git clone https://github.com/qSbinA/hot-corners-for-windows.git
cd hot-corners-for-windows
./setup-toolchain.ps1     # once per PC: installs the LLVM-MinGW C compiler with winget
./build.ps1 all           # runs the tests and builds build\Corners.exe
./build.ps1 installer     # builds dist\HotCorners-Setup-<version>.exe (needs Inno Setup 6)
```

If PowerShell says running scripts is disabled, use
`powershell -ExecutionPolicy Bypass -File .\build.ps1 all`. [Building](docs/BUILDING.md) has the
full steps, including how to install Inno Setup and how to install a build you made yourself.

## Documentation

- [User guide](docs/USER-GUIDE.md): install, the settings panel, every action, pausing,
  uninstalling, FAQ.
- [Troubleshooting](docs/TROUBLESHOOTING.md): SmartScreen, a corner that does nothing, a blocked
  program, and more.
- [Mac to Windows cheat sheet](docs/MAC-TO-WINDOWS.md): touchpad gestures and keyboard shortcuts
  for Mac users.
- [Building](docs/BUILDING.md): compiler, build, tests, installer.
- [Architecture](docs/ARCHITECTURE.md): how the program is put together.
- [Changing features](docs/CHANGING-FEATURES.md): how to add or remove an action or a setting.
- [Contributing](CONTRIBUTING.md): how to report a bug or send a change.
- [Security](SECURITY.md): how to report a vulnerability.
- [Changelog](CHANGELOG.md): what changed in each version.

## Contributing

Bug reports and ideas are welcome. Please
[open an issue](https://github.com/qSbinA/hot-corners-for-windows/issues). If you want to send a
change, read [CONTRIBUTING.md](CONTRIBUTING.md) first.

## License

Copyright (c) 2026 qSbinA. Hot Corners is free:

- **You may** use it at home or at work, share it, change it and customise it, and publish your own
  changed versions, all for free.
- **You may not** sell it, or sell a product or service whose value comes mainly from it (including
  paid hosting or support for it). This applies to changed versions too.
- Keep the copyright and license notice with any copy you share.

The exact terms are the MIT License with the Commons Clause condition. See [LICENSE](LICENSE).
