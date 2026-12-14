# Sends REAL keyboard presses to the game window when the drive-by test harness asks for them.
# The harness (-dbytest=keys) logs "DBY_SENDKEY <key>" lines; this script tails the newest console.log of the test
# profile and sends each requested key once with WScript.Shell.SendKeys (the game window has focus during the test).
# Usage: run in parallel with game_test.ps1:  powershell -File send_keys_on_marker.ps1 [-TimeoutSec 300]
param([int]$TimeoutSec = 300,
      [string]$Profile = "C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\BunkernDriveBy_DevTools\testprofile")

Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class DbyKeys {
    [DllImport("user32.dll")] static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
    [DllImport("user32.dll")] static extern uint MapVirtualKey(uint code, uint mapType);
    [DllImport("user32.dll")] static extern void mouse_event(uint flags, uint dx, uint dy, uint data, UIntPtr extra);
    // left button: 0x2 = down, 0x4 = up (markers "mousedown" / "mouseup" - grenade throw tests)
    public static void Mouse(uint flags) { mouse_event(flags, 0, 0, 0, UIntPtr.Zero); }
    // letters only: virtual key = upper-case ASCII; 0x8 = KEYEVENTF_SCANCODE, 0x2 = KEYEVENTF_KEYUP
    public static void Tap(byte vk) {
        byte sc = (byte)MapVirtualKey(vk, 0);
        keybd_event(vk, sc, 0x8, UIntPtr.Zero);
        System.Threading.Thread.Sleep(80);
        keybd_event(vk, sc, 0x8 | 0x2, UIntPtr.Zero);
    }
}
"@
$start = Get-Date
$wsh = New-Object -ComObject WScript.Shell
$sent = 0
$logPath = $null
while (((Get-Date) - $start).TotalSeconds -lt $TimeoutSec) {
    Start-Sleep -Milliseconds 200
    if (-not $logPath) {
        $dir = Get-ChildItem (Join-Path $Profile "logs") -Directory -ErrorAction SilentlyContinue |
            Where-Object { $_.LastWriteTime -gt $start.AddSeconds(-5) } | Sort-Object LastWriteTime -Descending | Select-Object -First 1
        if ($dir -and (Test-Path (Join-Path $dir.FullName "console.log"))) { $logPath = Join-Path $dir.FullName "console.log"; "log: $logPath" }
        continue
    }
    $lines = @(Select-String -Path $logPath -Pattern "DBY_SENDKEY (\S+)" -ErrorAction SilentlyContinue)
    while ($sent -lt $lines.Count) {
        $key = $lines[$sent].Matches[0].Groups[1].Value
        # runs 42-43: SendKeys (window messages) never reached the game's input, even with the window in front -
        # bring it to the front and send a hardware-style scan-code key tap (keybd_event + KEYEVENTF_SCANCODE)
        $game = Get-Process -Name "ArmaReforgerSteamDiag" -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($game) { [void]$wsh.AppActivate($game.Id); Start-Sleep -Milliseconds 150 }
        if ($key -eq "mousedown") { [DbyKeys]::Mouse(0x2) }
        elseif ($key -eq "mouseup") { [DbyKeys]::Mouse(0x4) }
        else { [DbyKeys]::Tap([byte][char]$key.ToUpper()) }
        "sent key '$key' at $((Get-Date).ToString('HH:mm:ss.fff'))"
        $sent++
    }
    if (Select-String -Path $logPath -Pattern "TEST COMPLETE" -Quiet -ErrorAction SilentlyContinue) { "test complete, $sent keys sent"; break }
}
