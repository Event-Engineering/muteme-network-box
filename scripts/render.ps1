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
#   inlay: separate letters and icons, so the count means nothing and isn't checked
#   spacer: none, as its screw holes are open on the inner side
#   front: 3 light pipe bores (the USB slot is open at the split, so it isn't a hole), plus one
#          for each button flexure, whose breakaway tie closes a loop until it's cut. 3 without them
$variants = @(
    @{ name = 'back';         part = 'back';  ears = 'true';  holes = 4 }
    @{ name = 'back-no-ears'; part = 'back';  ears = 'false'; holes = 0 }
    @{ name = 'front';        part = 'front'; ears = 'true';  holes = 5 }
    @{ name = 'front-plain';  part = 'front'; ears = 'true';  holes = 5; labels = 'false' }
    @{ name = 'front-no-flex'; part = 'front'; ears = 'true'; holes = 3; flex = 'false' }
    @{ name = 'inlay';        part = 'inlay'; ears = 'true';  holes = $null }
    @{ name = 'spacer';       part = 'spacer'; ears = 'true'; holes = 0 }
)

foreach ($v in $variants) {
    $name = $v.name
    $stl = Join-Path $out "muteme-box-$name.stl"
    $log = & $openscad --hardwarnings -o $stl -D "part=""$($v.part)""" -D "ears=$($v.ears)" -D "face_labels=$($v.labels ?? 'true')" -D "btn_flex=$($v.flex ?? 'true')" $src 2>&1 | Out-String
    if ($LASTEXITCODE -ne 0) { Write-Host $log; throw "Render failed: $name" }
    if ($log -notmatch 'Status:\s+NoError') { Write-Host $log; throw "Not a clean solid: $name" }
    $genus = [int][regex]::Match($log, 'Genus:\s+(-?\d+)').Groups[1].Value
    if ($null -ne $v.holes -and $genus -ne $v.holes) { throw "Unexpected hole count in ${name}: $genus, expected $($v.holes)" }
    Write-Host "OK: $name ($genus holes) -> $stl"

    # 3MF too: it keeps the mesh's shared vertices, so a slicer doesn't have to weld the STL's
    # loose triangles back together (which can turn float noise into "non-manifold edges")
    $3mf = [IO.Path]::ChangeExtension($stl, '.3mf')
    $log = & $openscad -o $3mf -D "part=""$($v.part)""" -D "ears=$($v.ears)" -D "face_labels=$($v.labels ?? 'true')" -D "btn_flex=$($v.flex ?? 'true')" $src 2>&1 | Out-String
    if ($LASTEXITCODE -ne 0) { Write-Host $log; throw "3MF export failed: $name" }
}

# Clash check: the halves, the PCB and its parts, assembled, must not overlap anywhere. With the
# flexures this also proves the nubs are clear of the buttons at rest.
foreach ($f in 'true', 'false') {
    $clash = Join-Path $out 'clash.stl'
    $log = & $openscad -o $clash -D 'part="clash"' -D "btn_flex=$f" $src 2>&1 | Out-String
    if ($log -notmatch 'top level object is empty') { Write-Host $log; throw "Parts overlap when assembled (btn_flex=$f): open part=""clash"" in OpenSCAD to see where" }
    if (Test-Path $clash) { Remove-Item $clash }
}
Write-Host 'OK: no overlaps between the halves, the PCB and its parts'

# Snap check: with the front half pulled off slightly, the bead must be in its way.
$pull = Join-Path $out 'pull.stl'
$log = & $openscad -o $pull -D 'part="pull"' $src 2>&1 | Out-String
if ($log -notmatch 'Status:\s+NoError') { Write-Host $log; throw 'The snap bead does not hold the halves together' }
Remove-Item $pull
Write-Host 'OK: the snap bead holds'
# Slide check: the halves must not be able to slide past each other lengthways, either way.
foreach ($d in '0.3', '-0.3') {
    $slide = Join-Path $out 'slide.stl'
    $log = & $openscad -o $slide -D 'part="slide"' -D "slide=$d" $src 2>&1 | Out-String
    if ($log -notmatch 'Status:\s+NoError') { Write-Host $log; throw "The halves can slide lengthways: $d mm" }
    Remove-Item $slide
}
Write-Host 'OK: the halves are located lengthways'
exit 0   # OpenSCAD exits 1 when it has nothing to export, which is the clash check's pass case
