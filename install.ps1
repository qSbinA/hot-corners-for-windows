# Installs Corners (Hot Corners) for this user from a source build. See docs/BUILDING.md.
#   ./install.ps1           install and start Corners
#   ./install.ps1 -NoStart  install but do not start it (it still starts with Windows)
# This is the developer install from a source build. For everyone else, use the installer:
#   ./build.ps1 installer  ->  dist\HotCorners-Setup-<version>.exe
param([switch]$NoStart)
$ErrorActionPreference = 'Stop'
$src  = Join-Path $PSScriptRoot 'build\Corners.exe'
$dest = Join-Path $env:USERPROFILE 'Apps\Corners'
$startup = [Environment]::GetFolderPath('Startup')

if (-not (Test-Path $src)) {
    Write-Host "build\Corners.exe was not found. Build it first:  ./build.ps1 all" -ForegroundColor Red
    exit 1
}

# Ask a running Corners to quit cleanly (removes its tray icon), then force only what is still running
# from this install folder, never an unrelated program that happens to be called "Corners".
$installed = Join-Path $dest 'Corners.exe'
if (Test-Path $installed) { Start-Process $installed -ArgumentList '--quit' -Wait -ErrorAction SilentlyContinue }
Get-Process Corners -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $installed } | Stop-Process -Force
Start-Sleep -Milliseconds 300

# Always the same path as the Setup, so a Defender exclusion (see docs/TROUBLESHOOTING.md) keeps working.
New-Item -ItemType Directory -Force $dest | Out-Null
Copy-Item $src $dest -Force
$ini = Join-Path $dest 'corners.ini'
if (-not (Test-Path $ini)) {
    Set-Content $ini -Encoding ascii "[Corners]`r`ntopleft=None`r`ntopright=None`r`nbottomleft=None`r`nbottomright=None`r`ndelay=0`r`npaused=0`r`n"
}

# Start with Windows: one shortcut, pointing at the installed copy
$lnk = Join-Path $startup 'Corners.lnk'
$s = (New-Object -ComObject WScript.Shell).CreateShortcut($lnk)
$s.TargetPath = Join-Path $dest 'Corners.exe'
$s.WorkingDirectory = $dest
$s.Description = 'Corners hot corners'
$s.Save()

if (-not $NoStart) {
    Start-Process (Join-Path $dest 'Corners.exe')
    Start-Sleep 2
}
"Installed: $(Join-Path $dest 'Corners.exe')"
"Startup shortcut -> $((New-Object -ComObject WScript.Shell).CreateShortcut($lnk).TargetPath)"
"Running: $([bool](Get-Process Corners -ErrorAction SilentlyContinue))"
if ($NoStart) { 'Not started (-NoStart). It starts at the next sign-in, or run: Start-Process "' + (Join-Path $dest 'Corners.exe') + '"' }
Get-Content $ini
