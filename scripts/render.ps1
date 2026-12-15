# Renders the enclosure parts to STL in out/ and fails on any OpenSCAD warning.
# Usage: .\scripts\render.ps1
$ErrorActionPreference = 'Stop'

$openscad = @(
    'C:\Program Files\OpenSCAD (Nightly)\openscad.com',
    'C:\Program Files\OpenSCAD\openscad.com'
) | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $openscad) { throw 'OpenSCAD not found' }

$root = Split-Path $PSScriptRoot -Parent
$src = Join-Path $root 'enclosure\muteme-box.scad'
$out = Join-Path $root 'out'
New-Item -ItemType Directory -Force $out | Out-Null

# What to render, with the through-holes (genus) each should have. A different count means a cut
# has broken through somewhere it shouldn't, or a hole has closed up.
#   back:  4 ear holes, or none without the ears
#   front: 3 light pipe bores
$variants = @(
    @{ name = 'back';         part = 'back';  ears = 'true';  holes = 4 }
    @{ name = 'back-no-ears'; part = 'back';  ears = 'false'; holes = 0 }
    @{ name = 'front';        part = 'front'; ears = 'true';  holes = 3 }
)

foreach ($v in $variants) {
    $name = $v.name
    $stl = Join-Path $out "muteme-box-$name.stl"
    $log = & $openscad --hardwarnings -o $stl -D "part=""$($v.part)""" -D "ears=$($v.ears)" $src 2>&1 | Out-String
    if ($LASTEXITCODE -ne 0) { Write-Host $log; throw "Render failed: $name" }
    if ($log -notmatch 'Status:\s+NoError') { Write-Host $log; throw "Not a clean solid: $name" }
    $genus = [int][regex]::Match($log, 'Genus:\s+(-?\d+)').Groups[1].Value
    if ($genus -ne $v.holes) { throw "Unexpected hole count in ${name}: $genus, expected $($v.holes)" }
    Write-Host "OK: $name ($genus holes) -> $stl"
}

# Clash check: the halves and the PCB, assembled, must not overlap anywhere.
$clash = Join-Path $out 'clash.stl'
$log = & $openscad -o $clash -D 'part="clash"' $src 2>&1 | Out-String
if ($log -notmatch 'top level object is empty') { Write-Host $log; throw 'Parts overlap when assembled: open part="clash" in OpenSCAD to see where' }
if (Test-Path $clash) { Remove-Item $clash }
Write-Host 'OK: no overlaps between the halves and the PCB'

# Snap check: with the front half pulled off slightly, the bead must be in its way.
$pull = Join-Path $out 'pull.stl'
$log = & $openscad -o $pull -D 'part="pull"' $src 2>&1 | Out-String
if ($log -notmatch 'Status:\s+NoError') { Write-Host $log; throw 'The snap bead does not hold the halves together' }
Remove-Item $pull
Write-Host 'OK: the snap bead holds'
exit 0   # OpenSCAD exits 1 when it has nothing to export, which is the clash check's pass case
