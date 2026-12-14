# "run now" variant of tests.ps1: no idle wait for Workbench or game. Cursor parking stays ON (orchestrator rule
# 2026-10-13: park once right before every shot, run-now included). Test slot + priority order still apply.
param([string[]]$Tests = @("favtest:details"))
$scripts = "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts"
"=== validate"
$v = & "$scripts\wb.ps1" -Mod BunkernAssaultVehiclePack -Plugin JMK_ValidatePlugin -DoneMarker "validation finished" -TimeoutSec 1500 -WaitIdleSec 0
$v | Select-String "FAIL|validation finished|SCRIPT    \(E\)|DIALOG|addon source"
if (-not ($v | Select-String "validation finished: \d+ resources, 0 failures")) { "VALIDATION FAILED - no game tests"; exit 1 }
$log = ($v | Select-String "^log: (.*)$").Matches.Groups[1].Value
if ($log -and (Select-String -Path $log -Pattern "SCRIPT    \(E\)" -Quiet)) { "SCRIPT ERRORS - no game tests"; exit 1 }
foreach ($t in $Tests) {
    $flag, $mode = $t.Split(":")
    "=== test $flag $mode"
    & "$scripts\game_test.ps1" -Mod BunkernAssaultVehiclePack -Flag $flag -Mode $mode -TimeoutSec 420 -WaitIdleSec 0 | Select-String "addon source|TEST COMPLETE|failures|log:|elapsed|FROZE|timeout|kill" | Select-Object -Last 6
}
"=== done"
