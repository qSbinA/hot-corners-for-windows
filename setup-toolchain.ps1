# Installs the C compiler Corners needs (LLVM-MinGW, UCRT flavour) and proves it works.
# Safe to run again: it does nothing but the check when the compiler is already there.
# See docs/BUILDING.md.
$ErrorActionPreference = 'Stop'

function Update-SessionPath {
    $env:Path = [Environment]::GetEnvironmentVariable('Path', 'Machine') + ';' + [Environment]::GetEnvironmentVariable('Path', 'User')
}

Update-SessionPath
if (Get-Command gcc -ErrorAction SilentlyContinue) {
    "Compiler found: $((Get-Command gcc).Source)"
} else {
    if (-not (Get-Command winget -ErrorAction SilentlyContinue)) {
        throw 'winget was not found. Install "App Installer" from the Microsoft Store, then run this script again.'
    }
    'Installing LLVM-MinGW (about 150 MB) with winget...'
    winget install --id MartinStorsjo.LLVM-MinGW.UCRT -e --accept-source-agreements --accept-package-agreements
    if ($LASTEXITCODE) { throw "winget failed with exit code $LASTEXITCODE." }
    Update-SessionPath
    if (-not (Get-Command gcc -ErrorAction SilentlyContinue)) {
        throw 'LLVM-MinGW was installed but gcc is still not on PATH. Close this terminal, open a new one and run this script again.'
    }
    "Compiler installed: $((Get-Command gcc).Source)"
}

# Prove it: compile and run a hello-world in a temporary folder.
$tmp = Join-Path ([IO.Path]::GetTempPath()) ("corners-toolchain-" + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force $tmp | Out-Null
try {
    $c = Join-Path $tmp 'hello.c'
    $exe = Join-Path $tmp 'hello.exe'
    Set-Content $c -Encoding ascii "#include <stdio.h>`nint main(void) { puts(""hello from gcc""); return 0; }`n"
    gcc -std=c11 -Wall $c -o $exe
    if ($LASTEXITCODE) { throw "gcc could not compile a hello-world (exit $LASTEXITCODE)." }
    $out = & $exe
    if ($LASTEXITCODE -or $out -ne 'hello from gcc') { throw "The hello-world did not run correctly (got: $out)." }
    "Test program ran: $out"
} finally {
    Remove-Item $tmp -Recurse -Force -ErrorAction SilentlyContinue
}

if (-not (Get-Command windres -ErrorAction SilentlyContinue)) { throw 'windres (resource compiler) was not found next to gcc.' }
(clang --version | Select-Object -First 1)
'Toolchain ready. Next: ./build.ps1 all'
