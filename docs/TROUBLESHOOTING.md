# Troubleshooting Hot Corners

Each problem starts with a short **What to do**. The technical background follows under **Details**; you
can skip it.

Commands are PowerShell:

- **PowerShell in the project folder** (only for building from source): in File Explorer open the folder you
  cloned the repository into (for example `hot-corners-for-windows`), right-click an empty area, choose
  **Open in Terminal**.
- **Admin PowerShell:** Start menu, type `PowerShell`, right-click **Windows PowerShell**,
  **Run as administrator**, click **Yes**.
- The project scripts are run as `powershell -ExecutionPolicy Bypass -File .\name.ps1`, which works even when
  Windows blocks scripts (see [Scripts are disabled](#running-scripts-is-disabled-on-this-system)).

Contents:

- ["Windows protected your PC"](#windows-protected-your-pc)
- [Corner does not fire](#corner-does-not-fire)
- [Corner does nothing while an admin window is in front](#corner-does-nothing-while-an-admin-window-is-in-front)
- [Tray icon is missing](#tray-icon-is-missing)
- [It does not start when I sign in](#it-does-not-start-when-i-sign-in)
- [Hot Corners closes right after starting](#hot-corners-closes-right-after-starting)
- [Monitors Off locks the PC](#monitors-off-locks-the-pc)
- ["Access is denied" when starting Hot Corners or a new build](#access-is-denied-when-starting-hot-corners-or-a-new-build)
- [Controlled Folder Access events while compiling](#controlled-folder-access-events-while-compiling)
- [gcc is not found](#gcc-is-not-found)
- [Install seemed to work but the Startup shortcut is not there](#install-seemed-to-work-but-the-startup-shortcut-is-not-there)
- [Settings window text is blurry](#settings-window-text-is-blurry)
- ["Running scripts is disabled on this system"](#running-scripts-is-disabled-on-this-system)

## "Windows protected your PC"

**What you see:** a blue Microsoft Defender SmartScreen box saying "Windows protected your PC" when you open
`HotCorners-Setup-<version>.exe` (or `Corners.exe` the first time), with only a **Don't run** button.

**What to do:** click **More info**. The box now shows the file name and "Publisher: Unknown publisher". Check
the file name is `HotCorners-Setup-<version>.exe` and that you downloaded it from the project's own release page,
then click **Run anyway**. You only need to do this once per file.

**Details:** the exe and the Setup are not code-signed yet. SmartScreen warns about any new, unsigned
download until it has been downloaded by enough people (reputation). Signing the files removes most of this
warning, and it is planned. Your browser may also say the file "is not commonly
downloaded"; choose **Keep**.

## Corner does not fire

Check these in order:

1. **Is it paused?** Hover the tray icon: it says `Hot Corners (paused)` when paused. Right-click the tray icon and
   untick **Pause hot corners**.
2. **Is an action set?** Click the tray icon to open settings and check the corner is not set to None.
3. **Leave and come back.** A corner fires once per visit. After it fires, it rests until the pointer leaves
   the corner; then the next visit fires again.
4. **Mouse button or key held?** If any mouse button, or Ctrl, Shift, Alt or the Windows key, is down when you
   reach the corner (for example while dragging a window), that visit is ignored on purpose. Let go, move out,
   move back in.
5. **Full-screen app?** Hot Corners does nothing while a full-screen game, video, or presentation is in front on the
   main screen (also when Windows says "busy" or presentation mode). Exit full screen first. Task View, Start and
   other Windows panels do not count, and neither does a full-screen app on another monitor.
6. **Is it the main screen?** Hot Corners only watches the corners of the **primary** monitor; a point on another
   monitor is never a corner. A corner that touches another monitor (where the pointer can slide across to the
   other screen) is turned off, because you would hit it every time you move between screens.
7. **Delay.** With a delay set, you have to hold the pointer in the corner that long. The timer checks about 10
   times a second, so the real wait is a little longer than the number shown.
8. **Push all the way.** The corner is the last 2 pixels of the screen. Push the pointer firmly into the corner.
9. **Is it running?** If there is no tray icon at all, see the next two sections.
10. **Is an admin window in front?** See the next section.
11. **Just un-paused?** If the pointer was already resting in the corner when you un-paused, move out and back in.

## Corner does nothing while an admin window is in front

**What you see:** a corner works most of the time, but does nothing while Task Manager, Terminal (Admin),
Registry Editor, an installer or another program running as administrator is the window in front. There is no
message.

**What to do:** click another (normal) window or the desktop first, then use the corner. Task Manager is one of
the corner actions, so this happens right after using it.

**Details:** Windows' User Interface Privilege Isolation (UIPI) blocks `SendInput` from a normal program into a
window of a program running as administrator. Most actions are key combos sent with `SendInput` (Task View,
Desktop, Start, Search, Next Desktop, and others), so they are dropped, and Hide Others cannot minimise admin
windows either. Monitors Off, Lock, Screen Saver and Screenshot still work. Hot Corners runs as a normal user on
purpose and does not report the failure.

## Tray icon is missing

1. Click the **^** (Show hidden icons) arrow at the right end of the taskbar. Windows 11 hides new tray icons
   there. Drag the Hot Corners icon onto the taskbar to keep it visible, or turn it on in
   Settings > Personalization > Taskbar > Other system tray icons.
2. If Explorer (the taskbar) crashed or restarted, Hot Corners puts its icon back by itself. At sign-in, if the
   taskbar is not ready yet, it tries again every 2 seconds (up to 10 times). If the icon is still gone, check
   whether Hot Corners is running:

   ```powershell
   Get-Process Corners -ErrorAction SilentlyContinue | Select-Object Id, Path
   ```

3. If nothing is listed, start it: open **Hot Corners** from the Start menu, or run

   ```powershell
   Start-Process "$env:USERPROFILE\Apps\Corners\Corners.exe"
   ```

## It does not start when I sign in

**What to do:**

1. Open the settings panel and check **Start with Windows** is on (green). Turn it on if not.
2. Open Task Manager (Ctrl+Shift+Esc) > **Startup apps** and check **Hot Corners** (it may be listed as **Corners**) says **Enabled**. If you or
   another tool set it to **Disabled**, Windows skips it at sign-in. Hot Corners respects that: the switch in its
   panel then shows off. Turning the switch on in the panel enables it again (or right-click it in Task
   Manager > **Enable**).

**Details:** Start with Windows is a shortcut `Corners.lnk` in your Startup folder. Task Manager and
Settings > Apps > Startup can switch it off without deleting it; Windows records that under
`HKCU\Software\Microsoft\Windows\CurrentVersion\Explorer\StartupApproved\StartupFolder`. Hot Corners reads that
value, and clears it when you turn the switch on.

## Hot Corners closes right after starting

**What to do:** check which copy of `Corners.exe` is running:

```powershell
Get-Process Corners | Select-Object Id, Path
```

- If the Path is `...\Apps\Corners\Corners.exe`, all is well: the installed copy is running.
- If the Path is anything else (for example `...\build\Corners.exe`), quit that copy (its tray icon >
  right-click > **Quit Hot Corners**), then start the installed one: press **Win+R**, paste
  `%USERPROFILE%\Apps\Corners\Corners.exe`, press **Enter**.

**Details:** only one copy of Hot Corners can run at a time (named lock `Local\CornersHotCorners.v1`). A second launch
always opens the settings window of **whichever copy is already running** and then exits. So a settings
window popping up does not prove it is the installed copy; only the Path above tells you.

## Monitors Off locks the PC

**What you see:** the Monitors Off corner turns the screen off, and when you come back you have to sign in again.

**What to do:** nothing is broken. Hot Corners only turns the screen off; the sign-in comes from a Windows
setting. To lock the PC on purpose, use the Lock action or Win+L. You can change the Windows setting as shown
below, but this is optional. Hot Corners does not need it.

**Details:** many laptops use Modern Standby (S0 low-power idle; there is no classic S3 sleep). On Modern
Standby, turning the screen off puts the PC into standby, and Windows' "Require sign-in on wakeup" setting then
locks it. That setting is stored by `powercfg` as `CONSOLELOCK`. The normal Settings app may not let you change
it: when Windows Hello (face or fingerprint sign-in) is set up, Settings hides the "Never" choice. A normal
(non-admin) `powercfg` fails too, so use an **admin PowerShell**.

To check the current value (look for "Current AC/DC Power Setting Index": `0x00000000` = no sign-in,
`0x00000001` = sign-in required):

```powershell
powercfg /query SCHEME_CURRENT SUB_NONE CONSOLELOCK
```

**Before you change it:** this turns off the sign-in after the screen goes off for the whole PC, not only for
Hot Corners. Anyone who wakes the PC gets in without your PIN, face or password. Only do it on a PC that you
alone use, in a place you trust.

To stop asking for a sign-in after the screen turns off (plugged in and on battery), in an **admin
PowerShell**:

```powershell
powercfg /setacvalueindex SCHEME_CURRENT SUB_NONE CONSOLELOCK 0
```

```powershell
powercfg /setdcvalueindex SCHEME_CURRENT SUB_NONE CONSOLELOCK 0
```

```powershell
powercfg /setactive SCHEME_CURRENT
```

To ask for a sign-in again, run the same three commands with `1` instead of `0`.

Note: the setting belongs to the current power plan (`SCHEME_CURRENT`). If you switch power plans, check it again.

## "Access is denied" when starting Hot Corners or a new build

**What you see:** starting `Corners.exe` (or `build\Corners.exe`, or a freshly copied exe) fails with "Access
is denied", or nothing happens. Windows Security may show a "Unauthorized changes blocked" or "Action blocked"
notice.

**What to do:** this only happens on PCs where Microsoft Defender's "Use advanced protection against
ransomware" rule is turned on (many home PCs have it off). Either allow this one file for that rule (below, as
administrator), or ask whoever manages the PC. When building from source, always run Hot Corners from its
installed place, `%USERPROFILE%\Apps\Corners\Corners.exe`, so one exclusion covers every new build.

**Details:** Microsoft Defender's Attack Surface Reduction rule **"Use advanced protection against ransomware"**
(rule ID `c1db55ab-c21a-4637-bb3f-a12568109d35`) blocks new, unsigned programs that are not yet widely known.
`Corners.exe` is not signed yet, and every new build looks new. Defender logs it as event **1121**. Code signing would
help, and it is planned.

The fix below adds an exclusion **for this one rule and this one file only**,
`%USERPROFILE%\Apps\Corners\Corners.exe`. `install.ps1` and the Setup install to exactly that path, so the
exclusion keeps working after updates. (If you ran the Setup with `/DIR=` to pick another folder, use that
folder's `Corners.exe` in the commands below.) A copy anywhere else (for example in `build\`) may still be blocked, so
if you build from source, test through the installed copy.

To see the block events:

```powershell
Get-WinEvent -LogName 'Microsoft-Windows-Windows Defender/Operational' -MaxEvents 200 | Where-Object Id -eq 1121 | Select-Object TimeCreated, Message -First 5 | Format-List
```

To list the current exclusions for this rule:

```powershell
(Get-MpPreference).AttackSurfaceReductionRules_RuleSpecificExclusions
```

To add the exclusion, in an **admin PowerShell**:

```powershell
Add-MpPreference -AttackSurfaceReductionRules_RuleSpecificExclusions_Id c1db55ab-c21a-4637-bb3f-a12568109d35 -AttackSurfaceReductionRules_RuleSpecificExclusions "$env:USERPROFILE\Apps\Corners\Corners.exe"
```

To remove it, in an **admin PowerShell**:

```powershell
Remove-MpPreference -AttackSurfaceReductionRules_RuleSpecificExclusions_Id c1db55ab-c21a-4637-bb3f-a12568109d35 -AttackSurfaceReductionRules_RuleSpecificExclusions "$env:USERPROFILE\Apps\Corners\Corners.exe"
```

Run these in an admin PowerShell **opened by the same user** who uses Hot Corners: `$env:USERPROFILE` must be that
user's folder. If the admin window runs as a different account, type the full path instead. Do not exclude whole
folders: the exclusion should cover only this one file.

## Controlled Folder Access events while compiling

This only applies if your clone is inside a protected folder such as `Documents` and Controlled Folder Access
is turned on in **audit mode**. Most PCs never see it.

**What you see:** Defender event **1124** entries mentioning the compiler (`clang`, `ld`, `windres`) writing
files under `Documents`.

**What to do:** nothing. These are records only; nothing is blocked.

**Details:** in audit mode, Controlled Folder Access only records that a program wrote to a protected folder;
it does not block anything. The build works normally.

If you ever switch Controlled Folder Access to "block", the build would fail to write `build\`. Then either move
the project out of Documents or allow the LLVM-MinGW programs in Windows Security > Virus & threat protection >
Ransomware protection > Allow an app through Controlled folder access.

## gcc is not found

**What you see:** `gcc : The term 'gcc' is not recognized`, or `./build.ps1` says to run `./setup-toolchain.ps1`.

**What to do:** run the toolchain setup; it installs the compiler if needed and checks it works:

```powershell
powershell -ExecutionPolicy Bypass -File .\setup-toolchain.ps1
```

**Details:** the compiler was installed after this terminal was opened, so this terminal's `PATH` is out of date, or
it is not installed yet.

`build.ps1` and `setup-toolchain.ps1` reload `PATH` themselves. To fix `PATH` in the current terminal for typing `gcc` by hand:

```powershell
$env:Path = [Environment]::GetEnvironmentVariable('Path','Machine') + ';' + [Environment]::GetEnvironmentVariable('Path','User')
```

Or simply close the terminal and open a new one.

## Install seemed to work but the Startup shortcut is not there

This is about `install.ps1` (building from source). If you used the Setup, turn on **Start with Windows** in the
settings panel instead.

**What to do:** run the install again in a normal Windows Terminal or PowerShell window, signed in as the user
who uses Hot Corners (PowerShell in this folder, see the top of this page):

```powershell
powershell -ExecutionPolicy Bypass -File .\install.ps1
```

**Details:** the Startup shortcut goes into the Startup folder of the user who runs the script, under
`%APPDATA%`. If the script ran as a different user (for example from an admin window signed in as another
account), the shortcut lands in that user's Startup folder, not yours.

Check the shortcut really exists:

```powershell
Test-Path "$([Environment]::GetFolderPath('Startup'))\Corners.lnk"
```

## Settings window text is blurry

This should not happen. Hot Corners tells Windows it handles scaling itself on every monitor (Per-Monitor V2, set in
`src/app.manifest` and in code), and redraws when you move it to a screen with different scaling. At 200%
scaling the text should be as sharp as Windows' own Settings app.

If it is blurry anyway:

1. Right-click `%USERPROFILE%\Apps\Corners\Corners.exe` > **Properties** > **Compatibility** >
   **Change high DPI settings**. Make sure **both** boxes are unticked (no "Override high DPI scaling
   behavior"). Click OK, quit Hot Corners from the tray, start it again.
2. If you changed display scaling while it was open, close and reopen the settings window.
3. Still blurry: it is a bug. Note your scaling (Settings > System > Display > Scale) and which monitor, and
   [open an issue](https://github.com/qSbinA/hot-corners-for-windows/issues).

## "Running scripts is disabled on this system"

**What you see:** running `./build.ps1` (or another `.ps1`) prints "cannot be loaded because running scripts is
disabled on this system".

**What to do:** start the script this way instead, which allows it for that one run:

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1 all
```

**Details:** Windows' PowerShell execution policy blocks `.ps1` files by default on some PCs. To allow your own
scripts permanently for your user only (this is what [BUILDING.md](BUILDING.md) describes):

```powershell
Set-ExecutionPolicy -Scope CurrentUser RemoteSigned
```
