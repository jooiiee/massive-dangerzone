# FAV model rebuild in the pack (after blender/build_fav.py + prep_fav.py + make_pintle_mk19.py wrote the FBX files):
# new materials first (gen.py on just those templates), then the Workbench import (registers them, rebuilds the models),
# then all prefabs (pack\build.py), then validate. Old .xob files are moved to a backup and restored if a build fails.
param([string[]]$NewMaterials = @("FAV_Steel", "FAV_Extinguisher", "FAV_EngineMetal", "FAV_SeatFrame"), [string[]]$NewTextures = @(), [int]$WaitIdle = 180)
$ErrorActionPreference = "Stop"
$scripts = "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts"
$mod = "C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\addons\BunkernAssaultVehiclePack"
$dev = "C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\BunkernAssaultVehiclePack_DevTools"
$models = "$mod\Assets\Vehicles\Wheeled\ChenowthFAV"
$tmp = "$dev\fav\work\emat_only"

if ($NewTextures.Count -gt 0) {
    "=== 0 new textures"
    $waitT = $NewTextures | ForEach-Object { "Assets/Vehicles/Wheeled/ChenowthFAV/Data/$_.edds" }
    foreach ($t in $NewTextures) { Remove-Item "$models\Data\$t.edds" -ErrorAction SilentlyContinue }
    & "$scripts\wb.ps1" -WaitIdleSec $WaitIdle -Mod BunkernAssaultVehiclePack -Plugin FAV_AssetImportPlugin -Extra "-favphase=tex" -WaitFiles $waitT -TimeoutSec 1500 | Select-Object -Last 3
    foreach ($t in $NewTextures) { if (-not (Test-Path "$models\Data\$t.edds")) { "TEXTURE MISSING $t"; exit 1 } }
}
"=== 1 new materials"
python -I "$dev\fav\gen\gen_prefabs.py" | Out-Null
if (Test-Path $tmp) { Remove-Item -Recurse -Force $tmp }
New-Item -ItemType Directory -Force "$tmp\Assets\Vehicles\Wheeled\ChenowthFAV\Data" | Out-Null
foreach ($m in $NewMaterials) { Copy-Item "$dev\fav\gen\templates\Assets\Vehicles\Wheeled\ChenowthFAV\Data\$m.emat" "$tmp\Assets\Vehicles\Wheeled\ChenowthFAV\Data\" }
Push-Location "$dev\fav\gen"
python -I gen.py $tmp $mod guids.tsv | Select-String "emat|unresolved|error"
Pop-Location

"=== 2 import (models rebuilt)"
$backup = "$dev\fav\work\xob_backup_F"
New-Item -ItemType Directory -Force $backup | Out-Null
$names = @("ChenowthFAV", "FAV_SteeringWheel", "FAV_PintleMk19", "FAV_Extinguisher")
foreach ($n in $names) { if (Test-Path "$models\$n.xob") { Move-Item -Force "$models\$n.xob" "$backup\$n.xob" } }
$wait = $names | ForEach-Object { "Assets/Vehicles/Wheeled/ChenowthFAV/$_.xob" }
# E12: the shared Mk19 front sight lives under Assets/Weapons/JMK (imported by the same plugin)
$fsXob = "$mod\Assets\Weapons\JMK\JMK_Mk19_FrontSight.xob"
if (Test-Path $fsXob) { Move-Item -Force $fsXob "$backup\JMK_Mk19_FrontSight.xob" }
$wait += "Assets/Weapons/JMK/JMK_Mk19_FrontSight.xob"
& "$scripts\wb.ps1" -WaitIdleSec $WaitIdle -Mod BunkernAssaultVehiclePack -Plugin FAV_AssetImportPlugin -WaitFiles $wait -TimeoutSec 1500 | Select-Object -Last 4
$missing = $names | Where-Object { -not (Test-Path "$models\$_.xob") }
if (-not (Test-Path $fsXob)) { "MISSING model: JMK_Mk19_FrontSight"; exit 1 }
if ($missing) {
    "MISSING models: $missing - restoring backups"
    foreach ($n in $missing) { if (Test-Path "$backup\$n.xob") { Copy-Item "$backup\$n.xob" "$models\$n.xob" } }
    exit 1
}

"=== 3 prefabs (pack build)"
python -I "$dev\pack\build.py" | Select-String "unresolved|error|FAILED|done"

"=== 4 validate"
$v = & "$scripts\wb.ps1" -WaitIdleSec $WaitIdle -Mod BunkernAssaultVehiclePack -Plugin JMK_ValidatePlugin -DoneMarker "validation finished" -TimeoutSec 1500
$v | Select-String "FAIL|validation finished|SCRIPT    \(E\)|DIALOG|addon source"
"=== done"
