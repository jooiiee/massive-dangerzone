# Copies the BunkernAutoJoin mod (unpacked, scripts only) into the game's profile addons folder, which the game
# always searches. Run after every compile-checked change. Never published; never copied into the game install.
$src = "C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\addons\BunkernAutoJoin"
$dst = "C:\Users\onlin\Documents\My Games\ArmaReforger\addons\BunkernAutoJoin"
if (Test-Path $dst) { Remove-Item -Recurse -Force $dst }
New-Item -ItemType Directory -Force "$dst\Scripts" | Out-Null
Copy-Item "$src\addon.gproj" $dst
Copy-Item -Recurse "$src\Scripts\Game" "$dst\Scripts\Game"
Get-ChildItem -Recurse $dst | Select-Object -ExpandProperty FullName
