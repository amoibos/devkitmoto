# Baut devkitMOTO und die Beispiele mit dem SDCC aus dem Nachbarordner sdcc:
#   .\build.ps1                    alles bauen
#   .\build.ps1 C:/pfad/spiel      zusaetzlich spiel.c uebersetzen
#   .\build.ps1 -Model to770       fuer den TO7/70 statt fuer den MO5
#   .\build.ps1 -Sdcc D:\sdcc     SDCC-Arbeitsordner an anderer Stelle
#   .\build.ps1 -Test              danach im Simulator testen
#   .\build.ps1 -Emu               Beispiele auf allen Rechnern im Emulator Theodore pruefen (vorher beide Modelle bauen)
# Ergebnis: build\<model>\<name>.k7 und <name>.bin, beim TO auch das Steckmodul <name>.rom
param([string]$Prog = '', [ValidateSet('mo5', 'to770')][string]$Model = 'mo5', [switch]$Test, [switch]$Emu, [string]$Sdcc = (Join-Path (Split-Path $PSScriptRoot) 'sdcc'))
$root = $Sdcc.Replace('\', '/')
$oldPath = $env:Path
$env:Path = "$root/msys64/ucrt64/bin;$root/msys64/usr/bin;$env:Path"
if (-not (Test-Path "$root/build/bin/sdcc.exe")) { throw "SDCC nicht gefunden in $root (Parameter -Sdcc)" }
Push-Location $PSScriptRoot
try {
    if ($Test) {
        $env:SDCC_BIN = & cygpath -u "$root/build/bin"
        $env:UCSIM_M6809 = & cygpath -u "$root/build/sim/ucsim/src/sims/m6809.src/ucsim_m6809"
    }
    if ($Emu) {
        $core = Get-ChildItem "$root/theodore" -Recurse -Filter theodore_libretro.dll | Select-Object -First 1
        if (-not $core) { throw "theodore_libretro.dll nicht gefunden in $root/theodore" }
        $env:THEODORE = & cygpath -u $core.FullName
    }
    $target = if ($Emu) { 'emutest' } elseif ($Test) { 'test' } elseif ($Model -like 'to*') { 'rom' } else { 'all' }
    & "$root/msys64/usr/bin/make.exe" $target "MODEL=$Model" CC=gcc "SDCC=$root/build/bin/" "PROG=$($Prog.Replace('\', '/') -replace '\.c$', '')" `
        "SDCCFLAGS=--nostdinc -I$root/sdcc-src/device/include" "SDLDFLAGS=-L$root/build/device/lib/build/mc6809 --nostdlib mc6809.lib"
    exit $LASTEXITCODE
} finally { Pop-Location; $env:Path = $oldPath }
