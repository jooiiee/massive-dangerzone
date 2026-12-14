# Full rebuild of the DCL120Sight addon through the shared test slot (wb.ps1 waits for it and for 3 min of user idle).
# usage: build_all.ps1 [-SkipBlender] [-SkipTextures] [-SkipModel] [-ModelOnly] [-WithTestProject] [-WaitIdleSec 180]
#  0 blender prep (Collada -> FBX)                1 texture import (reticle _A -> .edds)
#  2 gen.py templates_mat (materials)             3 copy drafts/*.c into Scripts/Game/DCL
#  4 model import (FBX -> .xob; old .xob deleted)  5 gen.py templates (prefabs, configs)   6 validate (compiles scripts)
# -ModelOnly stops after step 4 (no scripts/prefabs yet). -WithTestProject also validates (= compiles) addons\DCL120SightTest. Never edit addon .c files while this runs (Workbench
# hot-reloads them under the plugin): edit drafts/ and let step 3 copy them.
param([switch]$SkipBlender, [switch]$SkipTextures, [switch]$SkipModel, [switch]$ModelOnly, [switch]$WithTestProject, [int]$WaitIdleSec = 180)
$ErrorActionPreference = "Stop"
$dev = $PSScriptRoot
$addon = Join-Path (Split-Path $dev) "addons\DCL120Sight"
$wb = "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts\wb.ps1"
$gen = "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-import\scripts\gen.py"
$blender = "C:\Program Files\Blender Foundation\Blender 4.5\blender.exe"
$tsv = Join-Path $dev "ref\vanilla_guids.tsv"
$model = "Assets/Weapons/Attachments/Optics/DCL120/"

function Step($name) { "=== $name ===" }
# wb.ps1 only sets an exit code on failure (an empty $LASTEXITCODE = success), so reset it before each wb.ps1 step
function Check($what) { if ($LASTEXITCODE -and $LASTEXITCODE -ne 0) { "FAILED: $what (exit $LASTEXITCODE)"; exit 1 }; $global:LASTEXITCODE = 0 }
$global:LASTEXITCODE = 0

if (-not $SkipBlender) {
    Step "blender prep"
    # PowerShell 5.1 turns native stderr lines into terminating errors under "Stop" - Blender writes to stderr
    $info = Join-Path $dev "blender\out\DCL120_info.json"
    if (Test-Path $info) { Remove-Item $info -Force }
    $ErrorActionPreference = "Continue"
    & $blender -b --factory-startup -P (Join-Path $dev "blender\prep_dcl120.py") -- (Join-Path $dev "source\DCL120.dae") (Join-Path $dev "blender\out") --render (Join-Path $dev "review") 2>&1 | ForEach-Object { "$_" } | Select-String -Pattern '^\[prep\]|Error|Traceback'
    $ErrorActionPreference = "Stop"
    Check "blender prep"
    if (-not (Select-String -Path (Join-Path $dev "blender\out\DCL120_info.json") -Pattern "size_mm" -Quiet)) { "FAILED: blender prep wrote no info json"; exit 1 }
    python -I (Join-Path $dev "tools\make_reticle.py") (Join-Path $addon "${model}Data\DCL120_Reticle_A.png")
    Copy-Item (Join-Path $dev "blender\out\DCL120.fbx") (Join-Path $addon $model) -Force
}

if (-not $SkipTextures) {
    Step "texture import"
    $edds = Join-Path $addon "${model}Data\DCL120_Reticle_A.edds"
    if (Test-Path $edds) { Remove-Item $edds -Force }
    & $wb -Mod DCL120Sight -Plugin DCL_TextureImportPlugin -WaitFiles @("${model}Data/DCL120_Reticle_A.edds") -DoneMarker "[DCL] textures finished" -TimeoutSec 900 -WaitIdleSec $WaitIdleSec
    Check "texture import"
}

Step "gen materials"
python -I $gen (Join-Path $dev "gen\templates_mat") $addon $tsv
Check "gen templates_mat"

if (-not $ModelOnly) {
    Step "copy scripts"
    Copy-Item (Join-Path $dev "drafts\*.c") (Join-Path $addon "Scripts\Game\DCL\") -Force
}

if (-not $SkipModel) {
    Step "model import"
    $xob = Join-Path $addon "${model}DCL120.xob"
    if (Test-Path $xob) { Remove-Item $xob -Force }
    & $wb -Mod DCL120Sight -Plugin DCL_ModelImportPlugin -WaitFiles @("${model}DCL120.xob") -DoneMarker "[DCL] models finished" -TimeoutSec 900 -WaitIdleSec $WaitIdleSec
    Check "model import"
}
if ($ModelOnly) { "build_all done (model only)"; exit 0 }

Step "gen prefabs"
python -I $gen (Join-Path $dev "gen\templates") $addon $tsv
Check "gen templates"

Step "validate"
& $wb -Mod DCL120Sight -Plugin DCL_ValidatePlugin -DoneMarker "validation finished" -TimeoutSec 900 -WaitIdleSec $WaitIdleSec
Check "validate"
if ($WithTestProject) {
    Step "validate test project"
    & $wb -Mod DCL120SightTest -Plugin DCL_ValidatePlugin -DoneMarker "validation finished" -TimeoutSec 900 -WaitIdleSec $WaitIdleSec
    Check "validate test project"
}
"build_all done"
