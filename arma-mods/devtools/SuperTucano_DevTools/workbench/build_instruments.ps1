# Build the A-29 instrument additions (attitude indicator ball, airspeed dial + needle, annunciator lamps):
# pass 1 imports the new textures (their .edds GUIDs), gen.py renders the materials/prefabs that reference them,
# pass 2 rebuilds the models with the materials, then validate. Uses the shared skill scripts (test-slot lock).
$ErrorActionPreference = "Stop"
$skill = "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts"
$dev = "C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\SuperTucano_DevTools"
$a = "C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\addons\SuperTucano\Assets\Vehicles\Planes\A29"
$new = @("A29_Part_adi", "A29_Part_asi") + (1..10 | ForEach-Object { "A29_Lamp_$_" })

"pass 1: textures"
Remove-Item "$a\A29.xob" -ErrorAction SilentlyContinue
$v = & "$skill\wb.ps1" -Mod SuperTucano -Plugin A29_AssetImportPlugin -WaitFiles "Assets/Vehicles/Planes/A29/A29.xob","Assets/Vehicles/Planes/A29/Data/A29_ADI_BCR.edds","Assets/Vehicles/Planes/A29/Data/A29_ASI_BCR.edds","Assets/Vehicles/Planes/A29/Data/A29_Annunciator_BCR.edds","Assets/Vehicles/Planes/A29/Data/A29_AnnunciatorLit_BCR.edds" -DoneMarker "[A29] import finished" -TimeoutSec 1500 | Out-String
$v -split "`n" | Select-String "import finished|SCRIPT\s+\(E\)|dialog|True|False"

"gen"
python "$dev\gen\gen_parts.py" "$dev\gen\templates"
python "$dev\gen\gen.py" "$dev\gen\templates" "$dev\..\addons\SuperTucano" "$dev\gen\guids.tsv" | Select-Object -Last 1

"pass 2: models"
Remove-Item "$a\A29.xob" -ErrorAction SilentlyContinue
foreach ($n in $new) { Remove-Item "$a\$n.xob" -ErrorAction SilentlyContinue }
$wait = @("Assets/Vehicles/Planes/A29/A29.xob") + ($new | ForEach-Object { "Assets/Vehicles/Planes/A29/$_.xob" })
$v = & "$skill\wb.ps1" -Mod SuperTucano -Plugin A29_AssetImportPlugin -WaitFiles $wait -DoneMarker "[A29] import finished" -TimeoutSec 1500 | Out-String
$v -split "`n" | Select-String "import finished|SCRIPT\s+\(E\)|dialog|True|False"

"validate"
$v = & "$skill\wb.ps1" -Mod SuperTucano -Plugin A29_ValidatePlugin -DoneMarker "validation finished" -TimeoutSec 1500 | Out-String
$v -split "`n" | Select-String "validation finished|SCRIPT\s+\(E\)|dialog"
