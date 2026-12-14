# Copy the chosen 1:1 photos into the addon as GM preview images, build them (JMK import plugin, texture phase only),
# then regenerate the prefabs (m_Image) with pack\build.py. Jackal 5 m (as the approved tan icon), FAV 4 m.
$scripts = "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts"
$dev = "C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\BunkernAssaultVehiclePack_DevTools"
$prev = "C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\addons\BunkernAssaultVehiclePack\UI\Textures\EditorPreviews"
$icons = [ordered]@{
    "jackal\icons\1x1\JackalMWMIK_Green_5m.png" = "Jackal_MWMIK_Green_Preview_UI"
    "jackal\icons\1x1\JackalMWMIK_Black_5m.png" = "Jackal_MWMIK_Black_Preview_UI"
    "fav\icons\1x1\ChenowthFAV_4m.png"          = "ChenowthFAV_Preview_UI"
    "fav\icons\1x1\ChenowthFAV_Tan_4m.png"      = "ChenowthFAV_Tan_Preview_UI"
}
"=== copy"
foreach ($k in $icons.Keys) {
    if (-not (Test-Path "$dev\$k")) { "MISSING $k"; exit 1 }
    Copy-Item "$dev\$k" "$prev\$($icons[$k]).png" -Force
    Remove-Item "$prev\$($icons[$k]).edds" -ErrorAction SilentlyContinue
}
"=== build textures"
$wait = $icons.Values | ForEach-Object { "UI/Textures/EditorPreviews/$_.edds" }
& "$scripts\wb.ps1" -Mod BunkernAssaultVehiclePack -Plugin JMK_AssetImportPlugin -Extra "-jmkphase=tex" -WaitFiles $wait -TimeoutSec 1500 | Select-Object -Last 3
foreach ($n in $icons.Values) { if (-not (Test-Path "$prev\$n.edds")) { "TEXTURE MISSING $n"; exit 1 } }
"=== prefabs (pack build)"
python -I "$dev\pack\build.py" | Select-String "unresolved|error|FAILED|done"
"=== validate"
$v = & "$scripts\wb.ps1" -Mod BunkernAssaultVehiclePack -Plugin JMK_ValidatePlugin -DoneMarker "validation finished" -TimeoutSec 1500
$v | Select-String "FAIL|validation finished|SCRIPT    \(E\)|DIALOG"
"=== done"
