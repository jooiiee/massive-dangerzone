# Bunkern Auto Join - state and next steps (saved 2026-10-13 before shutdown)

## Folders

- Tooling + README: [file:///C:/Users/onlin/Documents/My%20Games/ArmaReforgerWorkbench/BunkernAutoJoin_DevTools/](file:///C:/Users/onlin/Documents/My%20Games/ArmaReforgerWorkbench/BunkernAutoJoin_DevTools/)
  (`C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\BunkernAutoJoin_DevTools`: `launch.ps1`, `deploy.ps1`, `make_shortcuts.ps1`, `README.md`)
- Mod project: [file:///C:/Users/onlin/Documents/My%20Games/ArmaReforgerWorkbench/addons/BunkernAutoJoin/](file:///C:/Users/onlin/Documents/My%20Games/ArmaReforgerWorkbench/addons/BunkernAutoJoin/)
- Servers + password: [file:///C:/Users/onlin/Documents/My%20Games/ArmaReforger/profile/BunkernAutoJoin/](file:///C:/Users/onlin/Documents/My%20Games/ArmaReforger/profile/BunkernAutoJoin/) (`servers.txt`)
- Deployed copy (after `deploy.ps1`): [file:///C:/Users/onlin/Documents/My%20Games/ArmaReforger/addons/](file:///C:/Users/onlin/Documents/My%20Games/ArmaReforger/addons/) (`BunkernAutoJoin`)
- Game logs (`[BAJ]` lines): [file:///C:/Users/onlin/Documents/My%20Games/ArmaReforger/logs/](file:///C:/Users/onlin/Documents/My%20Games/ArmaReforger/logs/)
- Shortcuts: [file:///C:/Users/onlin/Desktop/](file:///C:/Users/onlin/Desktop/) (`Arma Reforger - BUNKERN Reforged.lnk`, `Arma Reforger - BUNKERN Dev.lnk`)

## Live test PASSED (2026-10-14 18:10, user ran the Dev shortcut, Steam mode)

User added `-addons FF838D3E5E10342B` to the Steam launch options. Log `logs_2026-10-14_18-10-12`: helper loaded
(unpacked from the profile addons folder) -> request read -> splash closed -> server browser -> direct join
<server-ip>:2002 -> password accepted -> joined -> `RespawnSuperMenu` (team selection). **45 s** from launch.
After the join the helper is only "available", not "loaded" (server session unaffected); request.txt was deleted.
The `SCR_FilterCategory ... constructor is not public` errors are vanilla (present in logs from before the mod).

Still unchecked (low risk): the prod shortcut (same code, port 2001); a join that needs mod downloads first; a normal
Steam launch with the flag present (should not auto-join - no request file).

## State

- **Method confirmed by the user (2026-10-12):** launcher script + local helper mod; two shortcuts (prod = BUNKERN Reforged
  <server-ip>:2001, dev = BUNKERN Dev Server <server-ip>:2002); password from `servers.txt` (created, same password
  for both); stop at the team selection screen (= first screen after joining, nothing to do after the join).
- **Built, never run:** mod project `addons\BunkernAutoJoin` (scripts `BAJ_AutoJoin.c`, `BAJ_MenuHooks.c`,
  `BAJ_ValidatePlugin.c`), `launch.ps1`, `deploy.ps1`, `make_shortcuts.ps1`, README.
- **Done on disk:** both Desktop shortcuts (default mode = Steam launch, no `-Direct`), `servers.txt` in
  `Documents\My Games\ArmaReforger\profile\BunkernAutoJoin\`.
- **2026-10-13 12:26:** compile check passed (`[BAJ] validation finished`, no `SCRIPT (E)`, addon source OK) and
  `deploy.ps1` done (mod copied to `Documents\My Games\ArmaReforger\addons\BunkernAutoJoin`).
- **Not done:** live test (waits for the user's own go). The Steam launch options are unchanged - leave them until the
  live test passes. Clicking a shortcut now only starts the game normally (without `-addons` the mod is not loaded).

## Next (in order)

1. Compile: `wb.ps1 -Mod BunkernAutoJoin -Plugin BAJ_ValidatePlugin -DoneMarker "validation finished"` (queued, idle-gated).
   Must print `[BAJ] validation finished` and no `SCRIPT    (E)`.
2. `deploy.ps1` (copies addon.gproj + Scripts/Game to the profile addons folder).
3. Live test **only on the DEV orchestrator's go** (it asked to hold; it launches the user's retail game and takes focus):
   hold `game_test.lock` during the run, then `launch.ps1 -Target dev -Direct`. Read `[BAJ]` lines in the newest
   `Documents\My Games\ArmaReforger\logs\logs_*\console.log`; expect: request read -> splash closed -> server browser ->
   direct join -> password -> (downloads) -> joining -> join accepted, then the server world loads and `RespawnSuperMenu`
   is created. Screenshot the end screen, close the game, release the lock.
4. If it passes: user adds `-addons FF838D3E5E10342B` to the Steam launch options (full string in the README), then one
   run with the normal shortcut (Steam mode) and one normal launch to confirm it does NOT auto-join.

## Open questions the test answers

- Does the retail exe load an **unpacked** addon from `Documents\My Games\ArmaReforger\addons` via `-addons <GUID>`?
  If not: pack it (Workbench) or point `-addonsDir` at a folder with only this mod.
- Does a mod loaded in the main menu via `-addons` disturb the server join (kept in the session -> mod mismatch / kick)?
  If yes: keep `-Direct` shortcuts only (flag only on shortcut launches), never in the Steam options.
- Does `ArmaReforger_BE.exe` started outside Steam (`-Direct`) work with BattlEye on the server?
- Steam mode: is `steam://rungameid/1874880` started without any prompt?
