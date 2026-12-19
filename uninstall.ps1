# Removes Corners from this user. See docs/BUILDING.md ("Unbuild").
#   ./uninstall.ps1                               stop Corners, remove the Startup shortcut and %USERPROFILE%\Apps\Corners
#   ./uninstall.ps1 -KeepSettings                 same, but keep corners.ini (your corner choices)
#   ./uninstall.ps1 -WhatIf                       show what would happen, change nothing
# It does NOT uninstall the compiler (see docs/BUILDING.md) and does not touch this project folder.
# If you added a Defender exclusion for Corners.exe, remove it yourself (see docs/TROUBLESHOOTING.md).
[CmdletBinding(SupportsShouldProcess)]
param(
    [switch]$KeepSettings
)
$ErrorActionPreference = 'Stop'
$dest    = Join-Path $env:USERPROFILE 'Apps\Corners'
$exe     = Join-Path $dest 'Corners.exe'
$ini     = Join-Path $dest 'corners.ini'
$lnk     = Join-Path ([Environment]::GetFolderPath('Startup')) 'Corners.lnk'
$done    = New-Object System.Collections.Generic.List[string]

# Installed with Setup.exe? Then its own uninstaller removes everything, including the Installed apps entry.
$unins = Join-Path $dest 'unins000.exe'
if ((Test-Path $unins) -and $PSCmdlet.ShouldProcess($unins, 'Run the Hot Corners uninstaller')) {
    $saved = $null
    if ($KeepSettings -and (Test-Path $ini)) { $saved = Get-Content $ini -Raw }   # the uninstaller deletes it
    $u = Start-Process $unins -ArgumentList '/SILENT' -PassThru
    $u.WaitForExit()
    # it re-launches itself from %TEMP%: wait until the entry and the program are gone
    $key = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\{47B315FA-0C91-4B46-BFF8-E5B97D96432C}_is1'
    for ($i = 0; $i -lt 40 -and ((Test-Path $key) -or (Test-Path $exe)); $i++) { Start-Sleep -Milliseconds 500 }
    $done.Add('Ran the Hot Corners uninstaller (Settings > Apps entry removed)')
    if ($null -ne $saved) {
        New-Item -ItemType Directory -Force $dest | Out-Null
        Set-Content $ini -Value $saved -NoNewline -Encoding ascii
        $done.Add("Kept $ini")
    }
}

# 1. Stop Corners: ask it to quit cleanly (removes the tray icon), then force what is left of this install
if ((Test-Path $exe) -and -not $WhatIfPreference) { Start-Process $exe -ArgumentList '--quit' -Wait -ErrorAction SilentlyContinue }
$procs = @(Get-Process Corners -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $exe })
if ($procs.Count -and $PSCmdlet.ShouldProcess("Corners ($($procs.Count) process)", 'Stop')) {
    $procs | Stop-Process -Force
    Start-Sleep -Milliseconds 500
    $done.Add('Stopped Corners')
}

# 2. Start with Windows shortcut
if ((Test-Path $lnk) -and $PSCmdlet.ShouldProcess($lnk, 'Delete Startup shortcut')) {
    Remove-Item $lnk -Force
    $done.Add("Deleted $lnk")
}

# 3. Installed files
if (Test-Path $dest) {
    if ($KeepSettings) {
        $items = @(Get-ChildItem $dest -Force | Where-Object { $_.Name -ne 'corners.ini' })
        foreach ($i in $items) {
            if ($PSCmdlet.ShouldProcess($i.FullName, 'Delete')) { Remove-Item $i.FullName -Recurse -Force; $done.Add("Deleted $($i.FullName)") }
        }
        if ((Test-Path $ini) -and -not $WhatIfPreference) { $done.Add("Kept $ini") }
    } elseif ($PSCmdlet.ShouldProcess($dest, 'Delete folder (Corners.exe and corners.ini)')) {
        Remove-Item $dest -Recurse -Force
        $done.Add("Deleted $dest")
    }
}

if ($done.Count) { 'Uninstall summary:'; $done | ForEach-Object { "  - $_" } }
else { 'Nothing was changed.' }
'Not touched: the compiler (LLVM-MinGW) and this project folder.'
