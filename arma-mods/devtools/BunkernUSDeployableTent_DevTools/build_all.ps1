# Full rebuild of the BunkernUSDeployableTent addon through the shared test slot (wb.ps1 waits for it and for 3 min of user idle).
# usage: build_all.ps1 [-SkipCamo] [-SkipTextures] [-WaitIdleSec 180]
#  0 make_camo.py (user's brushstroke picture -> seamless BUT_TentCamo_BCR.png)   1 texture import (.png -> .edds)
#  2 gen.py templates (materials, prefabs, US catalog override)                  3 validate (compiles scripts)
param([switch]$SkipCamo, [switch]$SkipTextures, [int]$WaitIdleSec = 180)
$ErrorActionPreference = "Stop"
$dev = $PSScriptRoot
$addon = Join-Path (Split-Path $dev) "addons\BunkernUSDeployableTent"
$wb = "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts\wb.ps1"
$gen = "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-import\scripts\gen.py"
$tsv = Join-Path $dev "ref\vanilla_guids.tsv"
$texRel = "Assets/Structures/Military/Camps/BUT_TentSmallUS/Data/BUT_TentCamo_BCR"

function Step($name) { "=== $name ===" }
# wb.ps1 only sets an exit code on failure (an empty $LASTEXITCODE = success), so reset it before each wb.ps1 step
function Check($what) { if ($LASTEXITCODE -and $LASTEXITCODE -ne 0) { "FAILED: $what (exit $LASTEXITCODE)"; exit 1 }; $global:LASTEXITCODE = 0 }
$global:LASTEXITCODE = 0

if (-not $SkipCamo) {
    Step "make camo"
    python -I (Join-Path $dev "tools\make_camo.py") (Join-Path $dev "source\camo_brush_user.webp") (Join-Path $addon "$texRel.png") --preview (Join-Path $dev "review\camo_tiled_2x2.png")
    Check "make_camo"
}

if (-not $SkipTextures) {
    Step "texture import"
    $edds = Join-Path $addon "$texRel.edds"
    if (Test-Path $edds) { Remove-Item $edds -Force }
    & $wb -Mod BunkernUSDeployableTent -Plugin BUT_TextureImportPlugin -WaitFiles @("$texRel.edds") -DoneMarker "[BUT] textures finished" -TimeoutSec 900 -WaitIdleSec $WaitIdleSec
    Check "texture import"
}

Step "gen"
python -I $gen (Join-Path $dev "gen\templates") $addon $tsv
Check "gen templates"

Step "validate"
& $wb -Mod BunkernUSDeployableTent -Plugin BUT_ValidatePlugin -DoneMarker "[BUT] validation finished" -WaitIdleSec $WaitIdleSec
Check "validate"
"BUILD OK"
