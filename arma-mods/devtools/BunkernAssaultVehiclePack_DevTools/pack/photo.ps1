# GM icon / 16:9 photos for the pack (JMK_IconPhoto.c, approved Everon villa spot): validate, photo run, make_icons,
# then sort the pictures into jackal\icons and fav\icons. Old screenshots/icons go to old_pictures\<date>\ first.
param([int]$WaitIdleSec = -1)
$scripts = "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts"
$dev = "C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\BunkernAssaultVehiclePack_DevTools"
$eden = "{BEF094A5F7F3211B}worlds/GameMaster/GM_Eden.ent"
$old = "$dev\old_pictures\$(Get-Date -Format yyyy-MM-dd_HHmm)"

"=== move old icon screenshots"
New-Item -ItemType Directory -Force $old | Out-Null
Get-ChildItem "$dev\testprofile\profile\*_icon_*.bmp" -ErrorAction SilentlyContinue | Move-Item -Destination $old
if (Test-Path "$dev\icons") { Move-Item "$dev\icons" "$old\icons_pack" }

"=== validate"
$v = & "$scripts\wb.ps1" -Mod BunkernAssaultVehiclePack -Plugin JMK_ValidatePlugin -DoneMarker "validation finished" -TimeoutSec 1500
$v | Select-String "FAIL|validation finished|SCRIPT    \(E\)|DIALOG|addon source"
if (-not ($v | Select-String "validation finished: \d+ resources, 0 failures")) { "VALIDATION FAILED"; exit 1 }
$log = ($v | Select-String "^log: (.*)$").Matches.Groups[1].Value
if ($log -and (Select-String -Path $log -Pattern "SCRIPT    \(E\)" -Quiet)) { "SCRIPT ERRORS"; exit 1 }

"=== photo"
$extra = @{}
if ($WaitIdleSec -ge 0) { $extra["WaitIdleSec"] = $WaitIdleSec }
& "$scripts\game_test.ps1" -Mod BunkernAssaultVehiclePack -Flag jmkphoto -World $eden -TimeoutSec 600 @extra | Select-Object -Last 4

"=== make_icons"
python -I "$scripts\make_icons.py" $dev

"=== sort into jackal\icons and fav\icons"
foreach ($sub in "16x9", "1x1") {
    foreach ($veh in @(@("JackalMWMIK_*", "jackal"), @("ChenowthFAV*", "fav"))) {
        $dst = "$dev\$($veh[1])\icons\$sub"
        New-Item -ItemType Directory -Force $dst | Out-Null
        Get-ChildItem "$dev\icons\$sub\$($veh[0])" -ErrorAction SilentlyContinue | Copy-Item -Destination $dst -Force
    }
}
Get-ChildItem "$dev\icons" -Recurse -File | Select-Object -ExpandProperty Name
"=== done"
