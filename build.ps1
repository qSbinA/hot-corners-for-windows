# Builds Corners. See docs/BUILDING.md.
# Tool output goes to Out-Host so the functions return only their exit code.
#   ./build.ps1          same as ./build.ps1 app
#   ./build.ps1 test     compile and run the logic unit tests (build/test_logic.exe)
#   ./build.ps1 app      draw the icons, compile resources, build build/Corners.exe
#   ./build.ps1 clean    delete the build/ and dist/ folders
#   ./build.ps1 all      test, then app (stops if a test fails)
#   ./build.ps1 installer  test, app, then dist/HotCorners-Setup-<version>.exe with Inno Setup 6
param([ValidateSet('app','test','clean','all','installer')][string]$Target = 'app')
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot

if ($Target -eq 'clean') {
    foreach ($d in 'build', 'dist') { if (Test-Path $d) { Remove-Item $d -Recurse -Force } }
    'Removed build/ and dist/'
    exit 0
}

# Pick up a freshly installed compiler even in terminals opened before the install.
$env:Path = [Environment]::GetEnvironmentVariable('Path', 'Machine') + ';' + [Environment]::GetEnvironmentVariable('Path', 'User')
if (-not (Get-Command gcc -ErrorAction SilentlyContinue)) {
    Write-Error 'gcc was not found. Run ./setup-toolchain.ps1 first (installs LLVM-MinGW with winget).'
    exit 1
}
New-Item -ItemType Directory -Force build | Out-Null
$common = @('-std=c11', '-Wall', '-Wextra', '-Werror', '-Wno-missing-field-initializers', '-municode')

function Invoke-Test {
    gcc -std=c11 -Wall -Wextra -Werror tests/test_logic.c src/logic.c -o build/test_logic.exe | Out-Host
    if ($LASTEXITCODE) { return $LASTEXITCODE }
    & ./build/test_logic.exe | Out-Host
    return $LASTEXITCODE
}

function Invoke-App {
    powershell -NoProfile -ExecutionPolicy Bypass -File tools/make-icons.ps1 | Out-Host
    if ($LASTEXITCODE) { return $LASTEXITCODE }
    windres src/app.rc -O coff -o build/app.res | Out-Host
    if ($LASTEXITCODE) { return $LASTEXITCODE }
    gcc @common -Os -s -mwindows -DUNICODE -D_UNICODE `
        src/main.c src/logic.c src/actions.c src/settings.c build/app.res `
        -o build/Corners.exe `
        -luser32 -lgdi32 -lshell32 -ldwmapi -lole32 -luuid -luxtheme -ladvapi32 -lcomctl32 -lpsapi | Out-Host
    if ($LASTEXITCODE) { return $LASTEXITCODE }
    Get-Item build/Corners.exe | Select-Object Name, Length | Out-Host
    return 0
}

function Invoke-Installer {
    $iscc = @("$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe", "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe",
              "$env:ProgramFiles\Inno Setup 6\ISCC.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
    if (-not $iscc) {
        Write-Host 'Inno Setup 6 was not found. Install it with:  winget install --id JRSoftware.InnoSetup --exact --scope user' -ForegroundColor Red
        return 1
    }
    & $iscc /Q installer/HotCorners.iss | Out-Host
    if ($LASTEXITCODE) { return $LASTEXITCODE }
    # Also keep a copy with a fixed name, so the README's "latest version" link always works:
    # https://github.com/qSbinA/hot-corners-for-windows/releases/latest/download/HotCorners-Setup.exe
    $setup = Get-ChildItem dist/HotCorners-Setup-*.exe | Sort-Object LastWriteTime | Select-Object -Last 1
    Copy-Item $setup.FullName dist/HotCorners-Setup.exe -Force
    Get-ChildItem dist/*.exe | Select-Object Name, Length | Out-Host
    return 0
}

switch ($Target) {
    'test' { exit (Invoke-Test) }
    'app'  { exit (Invoke-App) }
    'all'  {
        $rc = Invoke-Test
        if ($rc) { Write-Host "Tests failed (exit $rc); app not built." -ForegroundColor Red; exit $rc }
        exit (Invoke-App)
    }
    'installer' {
        $rc = Invoke-Test
        if ($rc) { Write-Host "Tests failed (exit $rc); nothing built." -ForegroundColor Red; exit $rc }
        $rc = Invoke-App
        if ($rc) { exit $rc }
        exit (Invoke-Installer)
    }
}
