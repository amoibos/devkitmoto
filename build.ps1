# Baut devkitMOTO und die Beispiele. Braucht ein installiertes SDCC mit mc6809, dazu MSYS2 mit make, gcc und python.
#   .\build.ps1                    alles bauen
#   .\build.ps1 C:/pfad/spiel      zusaetzlich spiel.c uebersetzen
#   .\build.ps1 -Model to770       fuer den TO7/70 statt fuer den MO5
#   .\build.ps1 -Model to8         fuer TO8, TO8D und TO9+, mit deren Videomodi
#   .\build.ps1 -Test              danach im Simulator testen
#   .\build.ps1 -Emu               Beispiele auf allen Rechnern im Emulator Theodore pruefen (vorher alle Modelle bauen)
# Ergebnis: build\<model>\<name>.k7 und <name>.bin, beim TO auch das Steckmodul <name>.rom
#
# Pfade: als Parameter oder dauerhaft in local.ps1 (wird nicht eingecheckt), zum Beispiel
#   $Sdcc = 'D:\sdcc'      Ordner, der bin\sdcc.exe enthaelt; ohne Angabe wird sdcc im PATH benutzt
#   $Msys = 'C:\msys64'    MSYS2
param([string]$Prog = '', [ValidateSet('mo5', 'to770', 'to8')][string]$Model = 'mo5', [switch]$Test, [switch]$Emu, [string]$Sdcc, [string]$Msys)
$given = $PSBoundParameters
if (Test-Path "$PSScriptRoot\local.ps1") { . "$PSScriptRoot\local.ps1" }
if ($given.Sdcc) { $Sdcc = $given.Sdcc }
if ($given.Msys) { $Msys = $given.Msys }
if (-not $Msys) { $Msys = 'C:\msys64' }
if (-not $Sdcc) {
    $found = Get-Command sdcc.exe -ErrorAction SilentlyContinue
    if ($found) { $bin = Split-Path $found.Source }
} else { $bin = Join-Path $Sdcc 'bin' }
if (-not $bin -or -not (Test-Path "$bin\sdcc.exe")) { throw 'SDCC nicht gefunden: -Sdcc angeben oder $Sdcc in local.ps1 setzen' }
if (-not (Test-Path "$bin\sdas6809.exe")) { throw "Das SDCC in $bin kennt den mc6809 nicht" }
if (-not (Test-Path "$Msys\usr\bin\make.exe")) { throw "MSYS2 mit make nicht gefunden in ${Msys}: -Msys angeben oder `$Msys in local.ps1 setzen" }
$bin = $bin.Replace('\', '/')
$oldPath = $env:Path
$env:Path = "$Msys\ucrt64\bin;$Msys\usr\bin;$env:Path"
Push-Location $PSScriptRoot
try {
    if ($Emu -and -not $env:THEODORE) {
        $core = Get-ChildItem emulators -Recurse -Filter theodore_libretro.dll -ErrorAction SilentlyContinue | Select-Object -First 1
        if (-not $core) { throw 'theodore_libretro.dll nicht gefunden in emulators' }
        $env:THEODORE = & cygpath -u $core.FullName
    }
    $target = if ($Emu) { 'emutest' } elseif ($Test) { 'test' } elseif ($Model -like 'to*') { 'rom' } else { 'all' }
    & "$Msys\usr\bin\make.exe" $target "MODEL=$Model" CC=gcc "SDCC=$bin/" "PROG=$($Prog.Replace('\', '/') -replace '\.c$', '')"
    exit $LASTEXITCODE
} finally { Pop-Location; $env:Path = $oldPath }
