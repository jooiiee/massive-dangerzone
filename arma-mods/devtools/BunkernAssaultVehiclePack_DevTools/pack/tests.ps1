# Bunkern Assault Vehicle Pack: validate, then game tests ("jmktest:compass", "favtest:spawn", ...).
param([string[]]$Tests = @("jmktest:compass", "jmktest:mk19", "jmktest:getin", "favtest:spawn"), [int]$WaitIdle = 180)
$scripts = "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts"
"=== validate"
$v = & "$scripts\wb.ps1" -Mod BunkernAssaultVehiclePack -Plugin JMK_ValidatePlugin -DoneMarker "validation finished" -TimeoutSec 1500
$v | Select-String "FAIL|validation finished|SCRIPT    \(E\)|DIALOG"
if (-not ($v | Select-String "validation finished: \d+ resources, 0 failures")) { "VALIDATION FAILED - no game tests"; exit 1 }
$log = ($v | Select-String "^log: (.*)$").Matches.Groups[1].Value
if ($log -and (Select-String -Path $log -Pattern "SCRIPT    \(E\)" -Quiet)) { "SCRIPT ERRORS - no game tests"; exit 1 }
foreach ($t in $Tests) {
    $flag, $mode = $t.Split(":")
    "=== test $flag $mode"
    & "$scripts\game_test.ps1" -Mod BunkernAssaultVehiclePack -Flag $flag -Mode $mode -TimeoutSec 420 -WaitIdleSec $WaitIdle | Select-Object -Last 3
}
"=== done"
