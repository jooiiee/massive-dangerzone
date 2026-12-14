# Everon start-up freeze investigation: launches the vanilla Everon Combat Ops and our Bunkern copy alternately,
# N times each, through the shared skill runner (game_test.ps1: idle gate, shared test lock), and records per run
# whether the scenario got through its start-up (task generation), the player spawned and the test finished.
# "COMPLETED" = the test ran to its end (on vanilla the faction checks FAIL by design - only the freeze matters).
#
# usage: run_everon_batch.ps1 [-Count 10] [-WaitIdleSec 180] [-TimeoutSec 240] [-Only Vanilla|Modded]
#   -WaitIdleSec 0 only when the user said "run now".
# Results: appended to everon_batch_results.csv next to this script; a summary is printed at the end.
# Needs Scripts/Game/BCO/BCO_AutoTest.c in the addon (the -bcotest harness; it also runs on the vanilla scenario).
param([int]$Count = 10, [int]$WaitIdleSec = 180, [int]$TimeoutSec = 240, [string]$Only = "")

$runner = "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts\game_test.ps1"
$csv = Join-Path $PSScriptRoot "everon_batch_results.csv"
$variants = [ordered]@{
    Vanilla = "{DFAC5FABD11F2390}Missions/26_CombatOpsEveron.conf"
    Modded  = "{26B6046BF02E2B18}Missions/BCO_CombatOps_Everon.conf"
}
if ($Only -ne "") { $variants = [ordered]@{ $Only = $variants[$Only] } }
if (-not (Test-Path $csv)) {
    "date,variant,result,init_done,player_spawned,test_complete,vme,callsign_vme,start_time,weather,last_log_line,log" | Out-File $csv -Encoding ascii
}

$results = @()
for ($i = 1; $i -le $Count; $i++) {
    foreach ($v in $variants.Keys) {
        "===== run $i/$Count $v"
        $out = & $runner -Mod BunkernCombatOpsFixes -Flag bcotest -World $variants[$v] -TimeoutSec $TimeoutSec -WaitIdleSec $WaitIdleSec
        $logLine = $out | Where-Object { $_ -like "log: *" } | Select-Object -Last 1
        if (-not $logLine) { "not launched: " + ($out | Select-Object -Last 1); continue }
        $log = $logLine.Substring(5)
        $c = Get-Content $log -Raw
        $init = $c.Contains("Generation of tasks completed")
        $spawned = $c.Contains("PASS player spawned")
        $complete = $c.Contains("TEST COMPLETE")
        $vme = ([regex]::Matches($c, "Virtual Machine Exception")).Count
        $callsign = ([regex]::Matches($c, "OnAIAddedToGroup")).Count
        $tw = [regex]::Match($c, "time (\d+:\d+), weather (\w+)")
        $last = ((Get-Content $log -Tail 1) -replace '"', "'" -replace ',', ';')
        $result = if ($complete) { "COMPLETED" } elseif (-not $init) { "FREEZE_AT_INIT" } else { "FAIL_LATER" }
        $row = [pscustomobject]@{ Variant = $v; Result = $result }
        $results += $row
        "{0},{1},{2},{3},{4},{5},{6},{7},{8},{9},""{10}"",{11}" -f (Get-Date -Format s), $v, $result, $init, $spawned, $complete, $vme, $callsign, $tw.Groups[1].Value, $tw.Groups[2].Value, $last, (Split-Path (Split-Path $log) -Leaf) | Out-File $csv -Append -Encoding ascii
        "$v -> $result (init $init, spawned $spawned, VME $vme, callsign $callsign)"
    }
}

"===== summary (this batch)"
foreach ($v in $variants.Keys) {
    $r = @($results | Where-Object { $_.Variant -eq $v })
    $pass = @($r | Where-Object { $_.Result -eq "COMPLETED" }).Count
    $freeze = @($r | Where-Object { $_.Result -eq "FREEZE_AT_INIT" }).Count
    "{0}: {1} runs, {2} completed, {3} froze at init, {4} other" -f $v, $r.Count, $pass, $freeze, ($r.Count - $pass - $freeze)
}
"BATCH DONE"
