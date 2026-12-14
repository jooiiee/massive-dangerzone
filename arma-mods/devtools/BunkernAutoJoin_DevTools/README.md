# Bunkern Auto Join

Desktop shortcut -> Arma Reforger starts, skips the splash screen and joins BUNKERN Reforged (or the Dev server)
with password and mod downloads, ending on the server's first screen (team selection). Local only, never published.

## Parts

| What | Where |
|---|---|
| Mod project (Workbench) | `ArmaReforgerWorkbench\addons\BunkernAutoJoin` (GUID `FF838D3E5E10342B`) |
| Deployed copy the game loads | `Documents\My Games\ArmaReforger\addons\BunkernAutoJoin` (`deploy.ps1`) |
| Servers + password | `Documents\My Games\ArmaReforger\profile\BunkernAutoJoin\servers.txt` |
| One-time request (written by the shortcut) | same folder, `request.txt` (deleted by the mod when read) |
| Shortcuts | Desktop: `Arma Reforger - BUNKERN Reforged`, `Arma Reforger - BUNKERN Dev` (`make_shortcuts.ps1`) |
| Launcher | `launch.ps1 -Target prod|dev [-Direct]` |

## How it starts the mod

- Default: Steam launch options get `-addons FF838D3E5E10342B` added; the shortcut starts `steam://rungameid/1874880`
  (no Steam "custom arguments" prompt). Without a fresh `request.txt` the mod does nothing.
- `-Direct` (fallback, `make_shortcuts.ps1 -Direct`): starts `ArmaReforger_BE.exe -exe ArmaReforgerSteam.exe <Steam options>
  -addons FF838D3E5E10342B` the way Steam does, so the mod is only loaded for shortcut launches.

## Flow (vanilla code it hooks, game 1.8.0)

1. `SCR_IntroSplashScreen2Component.HandlerAttached` -> `OnInput()` after 0.5 s (splash closed).
2. `MainMenuUI.OnMenuOpened` -> opens `ServerBrowserMenu` after 1 s.
3. `ServerBrowserMenuUI.OnMenuOpened` -> waits for online services -> `JoinActions_DirectJoin(ip:port, IP_PORT)` with quick join.
4. High-ping question skipped; `JoinProcess_PasswordDialogOpen` -> password typed in once and confirmed.
5. Required mod downloads: vanilla continues by itself when done; unrelated downloads are cancelled without asking.
6. `JoinProcess_OnJoinSuccess` -> the game loads the server's mod set (the helper is not on the server, so it drops out).

Any error (server not found, wrong password, version mismatch, join failed) stops the automation and leaves the normal
game dialog on screen. Log lines start with `[BAJ]` in `Documents\My Games\ArmaReforger\logs\...\console.log`.

## Develop

Edit scripts in the Workbench project, compile with
`wb.ps1 -Mod BunkernAutoJoin -Plugin BAJ_ValidatePlugin -DoneMarker "validation finished"`, then run `deploy.ps1`.
