# Baut devkitMOTO und die Beispiele mit dem SDCC aus C:\projekte\sdcc:
#   .\build.ps1                    alles bauen
#   .\build.ps1 C:/pfad/spiel      zusaetzlich spiel.c uebersetzen
#   .\build.ps1 -Model to770       fuer den TO7/70 statt fuer den MO5
#   .\build.ps1 -Test              danach im Simulator testen
#   .\build.ps1 -Emu               Beispiele auf allen Rechnern im Emulator Theodore pruefen (vorher beide Modelle bauen)
# Ergebnis: build\<model>\<name>.k7 und <name>.bin, beim TO auch das Steckmodul <name>.rom
param([string]$Prog = '', [ValidateSet('mo5', 'to770')][string]$Model = 'mo5', [switch]$Test, [switch]$Emu)
$root = (Split-Path $PSScriptRoot).Replace('\', '/')
$oldPath = $env:Path
$env:Path = "$root/msys64/ucrt64/bin;$root/msys64/usr/bin;$env:Path"
Push-Location $PSScriptRoot
try {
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
