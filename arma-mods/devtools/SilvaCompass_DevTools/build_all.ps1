# Full rebuild of the SilvaCompass addon (Natureza Lawn compass) through the shared test slot (wb.ps1 waits for it).
# usage: build_all.ps1 [-SkipTextures]
#  1 texture import (new PNGs -> .edds)        2 gen.py templates_mat (materials + SLV_NaturezaRes.c)
#  3 copy drafts/*.c into Scripts/Game/SLV     4 model import (FBX -> .xob; the old .xob is deleted first)
#  5 gen.py templates (prefab overrides)       6 validate (compiles all scripts)
# Run make_textures.py and build_compass.py (blender -b) before this, and copy their outputs into the addon.
param([switch]$SkipTextures)
$ErrorActionPreference = "Stop"
$dev = $PSScriptRoot
$addon = Join-Path (Split-Path $dev) "addons\SilvaCompass"
$wb = "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts\wb.ps1"
$gen = "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-import\scripts\gen.py"
$tsv = Join-Path $dev "ref\vanilla_guids.tsv"
$model = "Assets/Items/Equipment/Compass/Compass_Natureza/"

function Step($name) { "=== $name ===" }
# wb.ps1 only sets an exit code on failure (an empty $LASTEXITCODE = success), so reset it before each wb.ps1 step
function Check($what) { if ($LASTEXITCODE -and $LASTEXITCODE -ne 0) { "FAILED: $what (exit $LASTEXITCODE)"; exit 1 }; $global:LASTEXITCODE = 0 }
$global:LASTEXITCODE = 0

if (-not $SkipTextures) {
    Step "texture import"
    $tex = @("Natureza_Body_BCR", "Natureza_Body_EM", "Natureza_Print_BCR", "Natureza_Print_A", "Natureza_Print_EM") | ForEach-Object { "${model}Data/$_.edds" }
    $tex += @("UI/Textures/Map/NaturezaCompass/Natureza_Map_Plate_UI.edds", "UI/Textures/Map/NaturezaCompass/Natureza_Map_Dial_UI.edds", "UI/Textures/Icons/Natureza_Lawn_Icon_UI.edds")
    & $wb -Mod SilvaCompass -Plugin SLV_TextureImportPlugin -WaitFiles $tex -DoneMarker "[SLV] textures finished" -TimeoutSec 900
    Check "texture import"
}

Step "gen materials + resource names"
python -I $gen (Join-Path $dev "gen\templates_mat") $addon $tsv
Check "gen templates_mat"

Step "copy scripts"
Copy-Item (Join-Path $dev "drafts\*.c") (Join-Path $addon "Scripts\Game\SLV\") -Force

Step "model import"
$xob = Join-Path $addon "${model}Natureza_Lawn.xob"
if (Test-Path $xob) { Remove-Item $xob -Force }
& $wb -Mod SilvaCompass -Plugin SLV_ModelImportPlugin -WaitFiles @("${model}Natureza_Lawn.xob") -DoneMarker "[SLV] models finished" -TimeoutSec 900
Check "model import"

Step "gen prefabs"
python -I $gen (Join-Path $dev "gen\templates") $addon $tsv
Check "gen templates"

Step "validate"
& $wb -Mod SilvaCompass -Plugin SLV_ValidatePlugin -DoneMarker "validation finished" -TimeoutSec 900
Check "validate"
"build_all done"
