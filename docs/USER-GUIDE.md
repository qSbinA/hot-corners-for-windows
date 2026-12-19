# Hot Corners user guide

Hot Corners (the program file is `Corners.exe`) runs an action when you push the mouse pointer into a
corner of the screen, like Hot Corners on a Mac. It sits in the taskbar tray, can start with Windows,
and uses almost no memory or battery.

Contents:
[Install](#install) ·
[Open the settings](#open-the-settings) ·
[The settings panel](#the-settings-panel) ·
[Use the panel with the keyboard](#use-the-panel-with-the-keyboard) ·
[Every action](#every-action) ·
[Pause or quit](#pause-or-quit) ·
[When a corner does nothing on purpose](#when-a-corner-does-nothing-on-purpose) ·
[More than one screen](#more-than-one-screen) ·
[Screenshot](#screenshot) ·
[Monitors Off and signing in](#monitors-off-and-signing-in) ·
[Update or reinstall](#update-or-reinstall) ·
[Uninstall](#uninstall) ·
[FAQ](#faq)

## Install

You need Windows 11 version 22H2 or later (64-bit).

1. Download `HotCorners-Setup-<version>.exe` (for example `HotCorners-Setup-1.3.0.exe`) from the
   [latest release](https://github.com/qSbinA/hot-corners-for-windows/releases/latest) and
   double-click it.
2. If a blue box says **Windows protected your PC**, click **More info**, then **Run anyway**. This
   shows because the program is not code-signed yet; see
   [Troubleshooting](TROUBLESHOOTING.md#windows-protected-your-pc).
3. Accept the license and click through. Tick **Start Hot Corners when I sign in to Windows** if you
   want it to start by itself.
4. Leave **Open Hot Corners now** ticked and click **Finish**. The settings panel opens above the tray.

It installs for your user only (no administrator password) into `%USERPROFILE%\Apps\Corners`, adds
**Hot Corners** to the Start menu, and adds an entry to Settings > Apps > Installed apps. All four
corners start as **None** until you pick an action.

## Open the settings

Any of these works:

- Click the Hot Corners icon in the taskbar tray (bottom right of the screen). If you do not see it,
  click the small `^` arrow next to the tray to show hidden icons. You can drag the icon out of
  there onto the taskbar so it is always visible.
- Right-click the Hot Corners icon and choose **Settings…**.
- Open **Hot Corners** from the Start menu. If it is already running, the new copy just opens the
  settings panel of the running one and closes itself.

The settings open as a small panel just above the tray, like a Windows flyout. Close it with the
round **X**, with **Esc**, or by clicking anywhere else. Clicking the tray icon again also closes it.
Every change is saved the moment you make it; there is no Save button.

## The settings panel

From top to bottom:

1. **Header.** "Hot Corners" with a short status: how many corners are on, "No corners set", or
   "Paused". The round **X** on the right closes the panel.
2. **CORNERS.** Four round buttons, two above and two below the screen picture, one for each corner
   of your screen (top left, top right, bottom left, bottom right). Each shows the action for that
   corner, or **None**. Click one to open the list of actions, then click the one you want. The
   current one has a tick.
3. **The screen picture.** A small blue drawing of your screen. Each corner has a dot:
   - filled white dot: that corner has an action,
   - empty ring: that corner does nothing.

   When you hover over a corner button, its dot gets a little bigger so you can see which corner it is.
4. **GENERAL.**
   - **Delay before action:** how long the pointer has to stay in a corner before the action runs:
     **Off** (straight away), **0.15 s**, **0.3 s**, **0.5 s** or **1 s**. One delay is used for all
     four corners. A short delay stops accidental triggers when you only brush past a corner.
   - **Start with Windows:** when on (green), Hot Corners starts by itself when you sign in. It does
     this with a shortcut in your Startup folder. If it is switched off in Task Manager > Startup
     apps, the switch shows off too; turning it on here switches it back on there.

The panel follows your Windows light or dark mode: blue accent, green switches, rounded cards on a
frosted background. With High Contrast turned on (Settings > Accessibility > Contrast themes) it uses
your contrast colours on a plain background instead.

## Use the panel with the keyboard

The panel works without a mouse:

- **Tab** moves to the next item (the four corner buttons, the delay, the switch, the **X**);
  **Shift+Tab** moves back. The arrow keys move too. A blue ring shows where you are.
- On the delay, **Left** and **Right** pick a shorter or longer delay.
- **Enter** or **Space** opens the action list of a corner button (pick with the arrow keys and
  **Enter**), flips the switch, or closes the panel on the **X**.
- **Esc** closes the panel.

To open the panel from the keyboard: **Win+B** moves to the tray, then use the arrow keys to reach the
Hot Corners icon and press **Enter**.

Narrator (the Windows screen reader) does not read the panel's buttons yet.

## Every action

The action menu is grouped like this, in this order.

**Nothing**

| Action | What it does |
|---|---|
| None | The corner does nothing. |

**Windows and desktop**

| Action | What it does |
|---|---|
| All Windows | Opens Task View, showing all open windows. Same as Win+Tab. |
| Desktop | Hides all windows to show the desktop. Use the corner again to bring them back. Same as Win+D. |
| Hide Others | Minimises every window except the one you are using (its own pop-up dialogs stay too). Does nothing when no app is in front (only the desktop or the taskbar). |
| Next Desktop | Moves to the next virtual desktop. Same as Win+Ctrl+Right. Does nothing if you only have one desktop. |
| Previous Desktop | Moves to the previous virtual desktop. Same as Win+Ctrl+Left. |

**Display and power**

| Action | What it does |
|---|---|
| Monitors Off | Turns the screen off. On many laptops that also puts the PC into standby; see [Monitors Off and signing in](#monitors-off-and-signing-in). Move the mouse or press a key to wake it. |
| Screen Saver | Starts the screen saver you picked in Windows settings, through Windows itself, so if you ticked **On resume, display logon screen** the PC still locks when you come back. If no screen saver is picked (the Windows 11 default), it runs Ribbons, and nothing locks. |
| Lock | Locks the PC straight away. You need your PIN, face or password to get back in. Same as Win+L. |

**Windows panels and tools**

| Action | What it does |
|---|---|
| Start Menu | Opens the Start menu, like pressing the Windows key. |
| Search | Opens Windows Search. Same as Win+S. |
| Notifications | Opens the notifications and calendar panel. Same as Win+N. |
| Quick Settings | Opens the Wi-Fi, Bluetooth, volume and brightness panel. Same as Win+A. |
| Widgets | Opens the Widgets board (news, weather). Same as Win+W. |
| File Explorer | Opens a new File Explorer window. Same as Win+E. |
| Screenshot | Copies a picture of the whole screen to the clipboard, with a quick white flash. See [Screenshot](#screenshot). |
| Clipboard | Opens clipboard history. Same as Win+V. The first time, Windows may ask you to turn clipboard history on. |
| Task Manager | Opens Task Manager. Same as Ctrl+Shift+Esc. |

**Media**

| Action | What it does |
|---|---|
| Play/Pause | Plays or pauses whatever music or video is playing, like the media key on a keyboard. |
| Mute | Mutes the sound, or unmutes it if it was muted. |

Most actions simply press the matching Windows keyboard shortcut for you. If one does not behave,
see [Troubleshooting](TROUBLESHOOTING.md).

## Pause or quit

Right-click the Hot Corners icon in the tray:

- **Settings…** opens the settings panel.
- **Pause hot corners** turns all corners off until you click it again. A tick shows it is paused,
  and the icon's tooltip says "Hot Corners (paused)". Pause is remembered, so Hot Corners stays paused even
  after a restart until you un-pause it.
- **Quit Hot Corners** closes the program. It starts again next time you sign in (if Start with Windows
  is on), or when you open **Hot Corners** from the Start menu.

You can also close it from a command line or a script:

```powershell
& "$env:USERPROFILE\Apps\Corners\Corners.exe" --quit
```

This asks the running copy to close cleanly (its tray icon goes away) and waits up to 5 seconds. If
Hot Corners is not running, it does nothing. The installer uses the same command.

## When a corner does nothing on purpose

Hot Corners skips a corner in these cases, so it does not get in your way:

- **A full-screen app is in front on the main screen**, such as a game, a full-screen video or a
  presentation. A full-screen app on another monitor does not block the main screen's corners, and
  Task View, the Start menu and other Windows panels do not count as full-screen apps (so a corner
  still works while Task View is open).
- **You are holding a mouse button**, for example while dragging a window or selecting text into
  a corner.
- **You are holding Ctrl, Shift, Alt or the Windows key.** A shortcut pressed on top of a held key
  would turn into a different shortcut, so the corner waits.
- **You are resting in the corner.** An action runs once per visit. Move the pointer out of the
  corner and back in to run it again.
- **The delay has not passed yet.** If you set a delay, the pointer has to stay that long.
- **Hot Corners is paused** (see above). If the pointer is already resting in a corner when you
  un-pause, move out and back in.
- **An administrator window is in front**, such as Task Manager or Terminal (Admin). Windows does
  not let Hot Corners press keys into it, so most actions do nothing. Click another window first.

If you were dragging, holding a key, or a full-screen app was in front when you reached the corner,
that visit stays blocked even after you let go; move out and back in.

## More than one screen

Hot Corners only watches the corners of your main screen (the one marked as main display in
Settings > System > Display). The rules:

- A point on another monitor is never a corner, even where that monitor's corner lines up with the
  main screen's.
- If a second monitor is placed right against one of the main screen's corners, that corner is
  switched off, because the pointer would just slide across onto the other screen. A monitor that only
  touches at one point (diagonally) does not switch it off.
- A full-screen app on another monitor does not block the main screen's corners.

## Screenshot

The Screenshot action copies the whole screen that the pointer is on to the clipboard. Nothing is
saved as a file and no editor opens. Paste it with **Ctrl+V** wherever you want it (Word, OneNote,
Paint, a chat), and crop it there if needed. The mouse pointer is not in the picture.

A soft white flash shows the picture was taken. If you turned off
Settings > Accessibility > Visual effects > **Animation effects**, there is no flash, but the picture is
still copied.

For a picture of just part of the screen, use **Win+Shift+S** instead (that is the Windows version of
Cmd+Shift+4).

## Monitors Off and signing in

On many laptops (those with "Modern Standby"), turning the screen off also puts the PC into standby.
If Windows is set to ask for a sign-in after standby, Monitors Off then feels like Lock: you need your
PIN or face when you come back. That is a Windows power setting, not Hot Corners.

- **Win+L** and the **Lock** action always lock the PC on purpose.
- Hot Corners works the same either way, so you do not need to change anything. If you still want
  to change the Windows setting, [Troubleshooting](TROUBLESHOOTING.md#monitors-off-locks-the-pc)
  shows how. Read its security note first: the change applies to the whole PC.

## Update or reinstall

Download the newer `HotCorners-Setup-<version>.exe` and run it. It closes the running Hot Corners,
replaces the program, keeps your corner choices (`corners.ini`) and your Start with Windows choice, and
starts it again. To repair an install, run the same Setup again.

**If you build from source** (developers): open PowerShell in the project folder and run

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1 all
```

```powershell
powershell -ExecutionPolicy Bypass -File .\install.ps1
```

The install script closes the running Hot Corners, copies the new program to
`%USERPROFILE%\Apps\Corners`, creates the Start with Windows shortcut, and starts it again. Your corner
choices in `corners.ini` are kept. If you turned Hot Corners off in Task Manager > Startup apps, it
stays off; turn **Start with Windows** on in the panel to fix that. See [Building](BUILDING.md).

## Uninstall

1. Open **Settings > Apps > Installed apps**.
2. Find **Hot Corners**, click **...** next to it and choose **Uninstall**, then confirm.

This closes the app and removes the program, its Start menu and Start with Windows shortcuts, and your
corner choices (`corners.ini`).

**If you installed from source** with `install.ps1`, use the script in the project folder instead. You
can first see what would be removed without removing anything:

```powershell
powershell -ExecutionPolicy Bypass -File .\uninstall.ps1 -WhatIf
```

```powershell
powershell -ExecutionPolicy Bypass -File .\uninstall.ps1
```

To do it by hand instead:

1. Right-click the Hot Corners tray icon and choose **Quit Hot Corners**.
2. Press Win+R, type `shell:startup`, press Enter, and delete **Corners.lnk** if it is there.
3. Delete the folder `%USERPROFILE%\Apps\Corners` (this also deletes your corner choices).

## FAQ

**Does Hot Corners slow down my PC or drain the battery?**
No. It uses about 1.6 MB of memory and so little CPU that Windows can barely measure it. It checks
where the pointer is 10 times a second, and Windows is allowed to group those checks with other work
to save power.

**A corner did nothing. Why?**
Check the list in [When a corner does nothing on purpose](#when-a-corner-does-nothing-on-purpose)
first. Also make sure the pointer goes right into the very corner (the last 2 pixels), and that
Hot Corners is running (its icon is in the tray). If an administrator window such as Task Manager is in
front, Windows blocks most actions; click another window first. More help is in [Troubleshooting](TROUBLESHOOTING.md).

**Can each corner have its own delay?**
No. One delay is used for all corners, to keep things simple.

**Can I use the corners of my second monitor?**
No, only the main screen. See [More than one screen](#more-than-one-screen).

**Where are my settings saved?**
In `%USERPROFILE%\Apps\Corners\corners.ini`. You can edit it in Notepad while Hot Corners is closed, but
the settings window is easier. The action names must be the names in the menu; spaces around `=` and
upper or lower case do not matter, and lines starting with `#` or `;` are comments. A name it does
not know turns that corner into None.

**Windows already has a "show desktop" corner. Do I need both?**
Windows 11 has one built in: clicking the far bottom-right corner of the taskbar shows the desktop
(Settings > Personalization > Taskbar > Taskbar behaviors). The Hot Corners **Desktop** action does the same
thing by just pointing, without a click. Having both on is fine.

**Can I add my own command or app to a corner?**
Not yet. If you would like this, say so in an
[issue](https://github.com/qSbinA/hot-corners-for-windows/issues).

**Why is there no Sleep action?**
On many laptops (Modern Standby), a program asking for sleep may get hibernate or nothing at all,
and sleeping by accident is annoying.
Monitors Off or Lock are safer.

**I am new to Windows from a Mac. Is there a cheat sheet?**
Yes: [Mac to Windows](MAC-TO-WINDOWS.md).
