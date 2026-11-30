# Build Jet Set Radio Future from source and check the XBE against the retail game's SHA-256. Needs Python 3.10+ on
# PATH and three things of your own:
#   -Iso    an image of your disc; default.xbe is copied off it
#   -Xdk    the XDK 4361: an installation (holding xbox\bin\vc7) or a folder holding vc7, include and lib
#   -Masm   ml.exe of Macro Assembler 6.15.8803, from the Visual C++ 6.0 Processor Pack
# Each is copied under JSRF_LOCAL (default: .local) and checked against the SHA-256s in config/project.json, so later
# runs need none of them.
#
#   powershell -ExecutionPolicy Bypass -File tools\build.ps1 -Iso JSRF.iso -Xdk "C:\Program Files\Microsoft Xbox SDK" -Masm C:\ml\ml.exe
#   powershell -ExecutionPolicy Bypass -File tools\build.ps1
#   powershell -ExecutionPolicy Bypass -File tools\build.ps1 -SetupOnly
#
# The XBE is written to <LOCAL>\build\default.xbe.
param([string]$Iso, [string]$Xdk, [string]$Masm, [switch]$SetupOnly)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root
$local = if ($env:JSRF_LOCAL) { $env:JSRF_LOCAL } else { Join-Path $root '.local' }
$local = [System.IO.Path]::GetFullPath($local)
$config = Get-Content config\project.json -Raw | ConvertFrom-Json

# Python venv with capstone
$venvPy = Join-Path $local 'venv-win\Scripts\python.exe'
if (-not (Test-Path $venvPy)) {
    if (Get-Command py -ErrorAction SilentlyContinue) { $pyExe = 'py'; $pyArgs = @('-3') }
    elseif (Get-Command python -ErrorAction SilentlyContinue) { $pyExe = 'python'; $pyArgs = @() }
    else { throw 'build: Python 3 not found on PATH' }
    Write-Host 'build: creating .local\venv-win'
    & $pyExe @pyArgs -m venv (Join-Path $local 'venv-win')
    if ($LASTEXITCODE -ne 0) { throw 'build: venv creation failed' }
}
& $venvPy -m pip install -q --disable-pip-version-check capstone==5.0.6
if ($LASTEXITCODE -ne 0) { throw 'build: pip install failed' }

# The retail XBE, off the user's disc
$xbe = Join-Path $local ($config.xbox.xbe -replace '^\.local/', '' -replace '/', '\')
if ($Iso) {
    & $venvPy tools\disc.py $Iso --output (Split-Path -Parent $xbe) --extract default.xbe
    if ($LASTEXITCODE -ne 0) { throw "build: could not read default.xbe off $Iso" }
}
if (-not (Test-Path -LiteralPath $xbe)) { throw "build: $xbe is missing. Pass your disc image with -Iso" }
if ((Get-FileHash -LiteralPath $xbe -Algorithm SHA256).Hash -ne $config.xbox.xbe_sha256.ToUpper()) {
    throw "build: $xbe is not the USA retail XBE"
}
Write-Host 'build: default.xbe OK'

# Original compiler: the vc7 of XDK 4361 (cl 13.00.9254.1), with its headers and libraries.
$xdkDir = Join-Path $local 'xdk\4361'
if ($Xdk) {
    $from = if (Test-Path -LiteralPath (Join-Path $Xdk 'xbox\bin\vc7')) {
        @{ vc7 = 'xbox\bin\vc7'; include = 'xbox\include'; lib = 'xbox\lib' }
    } else { @{ vc7 = 'vc7'; include = 'include'; lib = 'lib' } }
    foreach ($part in 'vc7', 'include', 'lib') {
        $src = Join-Path $Xdk $from[$part]
        $dst = Join-Path $xdkDir $part
        if (-not (Test-Path -LiteralPath $src)) { throw "build: $src is missing. -Xdk is the XDK 4361 installation" }
        if ([System.IO.Path]::GetFullPath($src) -ne [System.IO.Path]::GetFullPath($dst)) {
            New-Item -ItemType Directory -Force $dst | Out-Null
            Copy-Item -Recurse -Force (Join-Path $src '*') $dst
        }
    }
}
$cl = Join-Path $xdkDir 'vc7\CL.Exe'
foreach ($part in $cl, (Join-Path $xdkDir 'include'), (Join-Path $xdkDir 'lib')) {
    if (-not (Test-Path -LiteralPath $part)) { throw "build: $part is missing. Pass your XDK 4361 with -Xdk" }
}
if ((Get-FileHash $cl -Algorithm SHA256).Hash -ne $config.compiler.cl_sha256.ToUpper()) { throw "build: $cl is not the pinned 13.00.9254.1 build" }
Write-Host "build: $(cmd /c "`"$cl`" 2>&1" | Select-Object -First 1)"

# Assembler for the .asm units (the XDK has none). It lies under tools, where it may write its ml.err.
$ml = Join-Path $local 'tools\masm\ml.exe'
if ($Masm -and [System.IO.Path]::GetFullPath($Masm) -ne $ml) {
    New-Item -ItemType Directory -Force (Split-Path -Parent $ml) | Out-Null
    Copy-Item -Force $Masm $ml
}
if (-not (Test-Path -LiteralPath $ml)) { throw "build: $ml is missing. Pass ml.exe of the Visual C++ 6.0 Processor Pack with -Masm" }
if ((Get-FileHash $ml -Algorithm SHA256).Hash -ne $config.assembler.ml_sha256.ToUpper()) { throw "build: $ml is not the pinned Macro Assembler 6.15.8803" }

# The 2002 tools are 32-bit and carry no manifest, so Windows runs them under UAC file virtualization,
# whose driver (luafv.sys, pool tag Luaf) never frees what it allocates per compile: 7.6 million
# allocations and 2 GB of paged pool, plus 2 million NTFS file objects, after a day of compiles.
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
if ($SetupOnly) { Write-Host 'build: set up'; exit 0 }

# Compile and link the whole tree, then write the XBE from the linked image.
Write-Host 'build: compiling and linking'
$log = Join-Path $local 'build\match.log'
New-Item -ItemType Directory -Force (Split-Path -Parent $log) | Out-Null
& $venvPy tools\match.py *> $log
if ($LASTEXITCODE -ne 0) { throw "build: match.py failed, see $log" }
Write-Host "build: $(Get-Content $log -Tail 1)"
$out = Join-Path $local 'build\default.xbe'
& $venvPy tools\xbewrite.py --from (Join-Path $local 'build\truth\t.exe') --out $out
if ($LASTEXITCODE -ne 0) { throw 'build: xbewrite.py failed' }
$hash = (Get-FileHash -LiteralPath $out -Algorithm SHA256).Hash.ToLower()
Write-Host ''
Write-Host "  $out"
Write-Host "  SHA-256 $hash"
if ($hash -eq $config.xbox.xbe_sha256.ToLower()) {
    Write-Host '  Identical to the retail Jet Set Radio Future.' -ForegroundColor Green
} else {
    Write-Host '  Differs from the retail XBE.' -ForegroundColor Red
    exit 1
}
