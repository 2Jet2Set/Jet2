# Prepare a Windows checkout: Python venv, the checks on your own files, and the matching self-test. Needs Python 3.10+
# on PATH and, under JSRF_LOCAL (default: .local):
#   xbox\files\default.xbe   from your own disc (tools/disc.py)
#   xdk\4361\vc7, include, lib   from the XDK 4361 (XDK\xbox\bin\vc7, include and lib of an installation)
#   tools\masm\ml.exe   Macro Assembler 6.15.8803, from the Visual C++ 6.0 Processor Pack
# The XBE, CL.Exe and ml.exe are checked against the SHA-256s in config/project.json.
#
#   powershell -ExecutionPolicy Bypass -File tools\setup_windows.ps1
#   powershell -ExecutionPolicy Bypass -File tools\setup_windows.ps1 -NoSelftest
#
# Idempotent. Afterwards:
#   .local\venv-win\Scripts\python.exe tools\match.py
param([switch]$NoSelftest)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root
$local = if ($env:JSRF_LOCAL) { $env:JSRF_LOCAL } else { Join-Path $root '.local' }
$local = [System.IO.Path]::GetFullPath($local)

# Python venv with capstone
$venvPy = Join-Path $local 'venv-win\Scripts\python.exe'
if (-not (Test-Path $venvPy)) {
    if (Get-Command py -ErrorAction SilentlyContinue) { $pyExe = 'py'; $pyArgs = @('-3') }
    elseif (Get-Command python -ErrorAction SilentlyContinue) { $pyExe = 'python'; $pyArgs = @() }
    else { throw 'setup: Python 3 not found on PATH' }
    Write-Host 'setup: creating .local\venv-win'
    & $pyExe @pyArgs -m venv (Join-Path $local 'venv-win')
    if ($LASTEXITCODE -ne 0) { throw 'setup: venv creation failed' }
}
& $venvPy -m pip install -q --disable-pip-version-check capstone==5.0.6
if ($LASTEXITCODE -ne 0) { throw 'setup: pip install failed' }

# Pinned original XBE
$config = Get-Content config\project.json -Raw | ConvertFrom-Json
$xbe = Join-Path $local ($config.xbox.xbe -replace '^\.local/', '' -replace '/', '\')
if (-not (Test-Path -LiteralPath $xbe)) {
    throw "setup: $xbe is missing. Extract it from your disc: python tools\disc.py <iso> --output .local\xbox\files --extract default.xbe"
} elseif ((Get-FileHash -LiteralPath $xbe -Algorithm SHA256).Hash -ne $config.xbox.xbe_sha256.ToUpper()) {
    throw "setup: $xbe does not match config/project.json"
} else {
    Write-Host 'setup: default.xbe sha256 OK'
}

# Original compiler: the vc7 of XDK 4361 (cl 13.00.9254.1), with its headers and libraries.
$xdk = Join-Path $local 'xdk'
$cl = Join-Path $xdk '4361\vc7\CL.Exe'
foreach ($part in $cl, (Join-Path $xdk '4361\include'), (Join-Path $xdk '4361\lib')) {
    if (-not (Test-Path -LiteralPath $part)) { throw "setup: $part is missing. Copy it from your XDK 4361" }
}
if ((Get-FileHash $cl -Algorithm SHA256).Hash -ne $config.compiler.cl_sha256.ToUpper()) { throw "setup: $cl is not the pinned 13.00.9254.1 build" }
Write-Host "setup: $(cmd /c "`"$cl`" 2>&1" | Select-Object -First 1)"

# Assembler for the .asm units (the XDK has none). It lies under tools, where it may write its ml.err.
$ml = Join-Path $local 'tools\masm\ml.exe'
if (-not (Test-Path -LiteralPath $ml)) { throw "setup: $ml is missing. Copy it from your Visual C++ 6.0 Processor Pack" }
if ((Get-FileHash $ml -Algorithm SHA256).Hash -ne $config.assembler.ml_sha256.ToUpper()) { throw "setup: $ml is not the pinned Macro Assembler 6.15.8803" }

# The 2002 tools are 32-bit and carry no manifest, so Windows runs them under UAC file virtualization,
# whose driver (luafv.sys, pool tag Luaf) never frees what it allocates per compile: 7.6 million
# allocations and 2 GB of paged pool, plus 2 million NTFS file objects, after a day of permuter runs.
# An external asInvoker manifest turns virtualization off. The exe bytes are unchanged; its
# timestamp is refreshed so Windows drops the activation context it cached without the manifest.
$manifest = @'
<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0">
  <trustInfo xmlns="urn:schemas-microsoft-com:asm.v3">
    <security>
      <requestedPrivileges>
        <requestedExecutionLevel level="asInvoker" uiAccess="false"/>
      </requestedPrivileges>
    </security>
  </trustInfo>
</assembly>
'@
$exes = @(Get-ChildItem -Path (Join-Path $local 'xdk') -Recurse -Filter *.exe -ErrorAction SilentlyContinue) +
        @(Get-Item -LiteralPath $ml -ErrorAction SilentlyContinue)
foreach ($exe in $exes) {
    $path = "$($exe.FullName).manifest"
    if (-not (Test-Path -LiteralPath $path)) {
        Set-Content -LiteralPath $path -Value $manifest -Encoding UTF8
        $exe.LastWriteTime = Get-Date
    }
}

if (-not $NoSelftest) {
    & $venvPy tests\run_tests.py
    if ($LASTEXITCODE -ne 0) { throw 'setup: self-test failed' }
}
Write-Host "setup: done. Run: `"$venvPy`" tools\match.py"
