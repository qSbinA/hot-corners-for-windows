; Hot Corners for Windows: the installer (Setup.exe), built with Inno Setup 6.
; Build it with:   ./build.ps1 installer      (or: ISCC.exe installer\HotCorners.iss after ./build.ps1 all)
; Output:          dist\HotCorners-Setup-<version>.exe
;
; Per-user install, no admin prompt. It installs to %USERPROFILE%\Apps\Corners (the same folder install.ps1 uses),
; adds a Start menu shortcut, optionally starts with Windows, and registers an uninstaller in
; Settings > Apps > Installed apps. Running it again over an older version upgrades in place and keeps the
; user's corners.ini.

#define AppName      "Hot Corners"
#define AppExe       "Corners.exe"
#define AppPublisher "Hot Corners for Windows"
#define AppURL       "https://github.com/qSbinA/hot-corners-for-windows"
; Version comes from the built exe's version resource (src/app.rc), e.g. 1.3.0.0 -> 1.3.0
#define AppVersion   RemoveFileExt(GetVersionNumbersString(SourcePath + "..\build\" + AppExe))

[Setup]
; AppId identifies this app for upgrades and uninstall. Never change it.
AppId={{47B315FA-0C91-4B46-BFF8-E5B97D96432C}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#AppPublisher}
AppCopyright=Copyright (c) 2026 qSbinA
AppPublisherURL={#AppURL}
AppSupportURL={#AppURL}/issues
AppUpdatesURL={#AppURL}/releases
VersionInfoVersion={#AppVersion}
VersionInfoProductName={#AppName}
VersionInfoDescription={#AppName} Setup
; per-user: no UAC prompt, nothing outside the user's profile
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=
DefaultDirName={%USERPROFILE}\Apps\Corners
DisableDirPage=yes
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
UsePreviousAppDir=yes
; Windows 11 22H2 or later (the settings panel uses the Windows 11 acrylic backdrop)
MinVersion=10.0.22621
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\dist
OutputBaseFilename=HotCorners-Setup-{#AppVersion}
SetupIconFile=..\build\app.ico
WizardSmallImageFile=..\build\wizard-55.png,..\build\wizard-110.png,..\build\wizard-165.png
UninstallDisplayIcon={app}\{#AppExe}
UninstallDisplayName={#AppName}
WizardStyle=modern
WizardSizePercent=100
Compression=lzma2/ultra
SolidCompression=yes
LicenseFile=..\LICENSE
; the app is closed by [Code] below; Restart Manager cannot ask a tray app to quit
CloseApplications=no
RestartApplications=no
SetupLogging=yes

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
; Offered on a fresh install only: an upgrade keeps whatever the user chose with the app's own switch.
Name: "startup"; Description: "Start {#AppName} when I sign in to Windows"; GroupDescription: "Options:"; Check: IsFreshInstall

[Files]
Source: "..\build\{#AppExe}"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion

[Icons]
Name: "{userprograms}\{#AppName}"; Filename: "{app}\{#AppExe}"; WorkingDir: "{app}"; Comment: "Mac-style hot corners for Windows"
; Same name the app itself uses for its "Start with Windows" switch, so the switch and this task stay in sync.
Name: "{userstartup}\Corners"; Filename: "{app}\{#AppExe}"; WorkingDir: "{app}"; Comment: "Corners hot corners"; Tasks: startup

[Run]
Filename: "{app}\{#AppExe}"; Parameters: "--settings"; Description: "Open {#AppName} now"; Flags: nowait postinstall skipifsilent
; a silent install (/VERYSILENT) still starts the app, without showing the panel
Filename: "{app}\{#AppExe}"; Flags: nowait skipifnotsilent

[UninstallDelete]
; the user's corner choices, and the Startup shortcut if the app's own switch created it
Type: files; Name: "{app}\corners.ini"
Type: files; Name: "{userstartup}\Corners.lnk"
Type: dirifempty; Name: "{app}"

[Code]
// True when Hot Corners is not installed yet (no uninstall entry for this AppId).
function IsFreshInstall(): Boolean;
begin
  Result := not RegKeyExists(HKCU, 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{47B315FA-0C91-4B46-BFF8-E5B97D96432C}_is1');
end;

// Corners is a tray app with no window to close. Ask it to quit cleanly first ("Corners.exe --quit" removes the
// tray icon and waits up to 5 s), and only then force it, so no dead icon is left in the tray.
procedure StopCorners(Dir: String);
var
  Code: Integer;
begin
  if FileExists(Dir + '\{#AppExe}') then
    Exec(Dir + '\{#AppExe}', '--quit', Dir, SW_HIDE, ewWaitUntilTerminated, Code);
  Exec(ExpandConstant('{sys}\taskkill.exe'), '/F /IM {#AppExe} /FI "USERNAME eq ' + GetUserNameString + '"', '', SW_HIDE,
       ewWaitUntilTerminated, Code);
  Sleep(300);
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  StopCorners(ExpandConstant('{app}'));
  Result := '';
end;

// Stop the app only once the user has confirmed the uninstall, not when the dialog first opens.
procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usUninstall then
    StopCorners(ExpandConstant('{app}'));
end;
