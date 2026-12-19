# Mac to Windows cheat sheet

A short guide for using Windows 11 with Mac habits. Hot corners are covered by Hot Corners (this
project); the touchpad and keyboard are covered below.

## Touchpad gestures

Open the touchpad settings: Settings > Bluetooth & devices > Touchpad. Or run this in PowerShell (or type `ms-settings:devices-touchpad` into Win+R):

```powershell
start ms-settings:devices-touchpad
```

Set these to feel like a Mac:

| On a Mac | In Windows touchpad settings |
|---|---|
| Two-finger scroll | Scroll and zoom > **Drag two fingers to scroll** on |
| Natural scrolling | Scroll and zoom > Scrolling direction: **Down motion scrolls up** |
| Pinch to zoom | Scroll and zoom > **Pinch to zoom** on |
| Two-finger click for right-click | Taps > **Tap with two fingers to right-click** on |
| Tap to click | Taps > **Tap with a single finger to single-click** on |
| Swipe up with three fingers (Mission Control) | Three-finger gestures > Swipe up: **Task View** |
| Spread to show desktop | Three-finger gestures > Swipe down: **Show desktop** |
| Swipe between full-screen spaces | Four-finger gestures > Swipe left/right: **Switch desktops** |

These options need a Precision touchpad driver. If the gesture sections are missing, the touchpad driver is not a Precision one.

## Keyboard shortcuts

The rule of thumb: where a Mac uses **Cmd**, Windows usually uses **Ctrl**.

| What you want | Mac | Windows |
|---|---|---|
| Copy, paste, cut, undo | Cmd+C, Cmd+V, Cmd+X, Cmd+Z | Ctrl+C, Ctrl+V, Ctrl+X, Ctrl+Z |
| Search (Spotlight) | Cmd+Space | Win, or Win+S |
| Switch apps | Cmd+Tab | Alt+Tab |
| Quit an app | Cmd+Q | Alt+F4 |
| Close a tab or window | Cmd+W | Ctrl+W |
| Screenshot of part of the screen | Cmd+Shift+4 | Win+Shift+S |
| See all windows (Mission Control) | Ctrl+Up or F3 | Win+Tab |
| Show the desktop | F11 or spread gesture | Win+D |
| Lock the screen | Ctrl+Cmd+Q | Win+L |
| Open Finder / File Explorer | Cmd+Option+Space | Win+E |
| Emoji picker | Ctrl+Cmd+Space | Win+. (Win and full stop) |
| Snap a window to half the screen | (drag to the edge) | Win+Left / Win+Right, or Win+Z for layouts |
| Clipboard history | (none built in) | Win+V |

## Hot corners

macOS hot corners are replaced by **Hot Corners**, this project. See the [User guide](USER-GUIDE.md) for how
to set each corner.

Windows also has one built-in hot corner: clicking the far bottom-right end of the taskbar shows the
desktop. It is turned on or off in Settings > Personalization > Taskbar > Taskbar behaviors >
"Select the far corner of the taskbar to show the desktop". To open that page:

```powershell
start ms-settings:taskbar
```

## Optional: remap keys with PowerToys

If you want Cmd-style keys to work exactly like on a Mac (for example making the Alt key next to the
space bar act as Ctrl), Microsoft PowerToys has a free **Keyboard Manager** that can remap keys and
shortcuts. It is optional; most people get used to Ctrl within a week or two.
