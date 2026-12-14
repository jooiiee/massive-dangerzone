# Arma Reforger mods

Workbench projects for the Arma Reforger mods made for the BUNKERN servers, plus the tooling used to build and test them.
The published versions are on the Steam Workshop; these are the sources.

## Layout

| Folder | What |
|---|---|
| `addons/<ModId>/` | The Workbench project (open `addon.gproj` in Arma Reforger Tools). |
| `devtools/<ModId>_DevTools/` | Our build/test scripts, gen.py templates and notes (FIXLIST, NEEDS_USER, README). |
| `tooling/skills/` | Shared tooling: `wb.ps1` / `game_test.ps1` (command-line Workbench and test runs), `gen.py`, Blender helpers, test-harness templates. |
| `tooling/CLAUDE.md` | Engine and tooling notes collected while building these mods. |
| `sync_from_workbench.py` | Copies the projects from the local Workbench folder into this repo (rerun after changes). |

Binary assets (`.png`, `.edds`, `.xob`, `.fbx`, `.txo`, ...) are stored with Git LFS - install it (`git lfs install`)
before cloning.

## Mods

| Mod | Project |
|---|---|
| Bunkern Vehicles Mods - S105/S1203 Rally Rebels (+ No-Tail, No-Tail Mk19), WCS M134 rally hide, Integrity Coyota 1.8 fix | `Bunkern Modded WZ Vehicles` |
| Bunkern Assault Vehicle Pack - Jackal MWMIK + Chenowth FAV/DPV | `BunkernAssaultVehiclePack` |
| Sd.Kfz. 222 | `SdKfz222` |
| A-29 Super Tucano (Aviation Toolkit) | `SuperTucano` |
| Bunkern Drive-By | `BunkernDriveBy` |
| Bunkern US Deployable Tent | `BunkernUSDeployableTent` |
| DCL-120 Sight | `DCL120Sight` |
| Bunkern Combat-Ops Fixes | `BunkernCombatOpsFixes` |
| AS365 Dauphin Fastroping | `DauphinFastrope` |
| ReaperNH-90-Fastroping (fixed) | `ReaperNH90FastropingFixed` |
| Natureza Lawn compass | `SilvaCompass` |
| Stance Indicator HUD Fix | `StanceIndicatorHUDFix` |
| All Items To Arsenal - Client Sync Patch | `AITAClientSyncPatch` |
| Bunkern Auto Join (local client helper) | `BunkernAutoJoin` |
| Bunkern Mods and Fixes | `BunkernModsAndFixes` |

## Licences

The repository licence covers our own code and configs. Third-party assets used in these mods (3D models, textures,
patched files from other mods) keep their own licences - see the credits in each mod's `README.md`. Several mods
depend on other Workshop mods, which are not included here.
