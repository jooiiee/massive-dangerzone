# Bunkern Assault Vehicle Pack - dev tooling (never packed)

Addon: `addons\BunkernAssaultVehiclePack` (ID BunkernAssaultVehiclePack, GUID 56E9F72098FEB393, deps Reforger +
60AABE9BEC5FD178). Created 2026-10-12 by merging JackalMWMIK and ChenowthFAV; every resource kept its GUID.
Open work: `FIXLIST.md` (P/J/F items), user items: `NEEDS_USER.md`.

| Folder | Content |
|---|---|
| `jackal/` | the former JackalMWMIK_DevTools: blender (prep_jackal.py, make_compass.py, find_parts.py, view_marker.py), gen (gen_prefabs.py + gen.py + registry), tools (xob_bones.py, gen_aibt.py, make_compass_texture.py), review, icons, recon |
| `fav/` | the former ChenowthFAV_DevTools: blender (build_fav.py, prep_fav.py ...), gen, fal assets, refs (REFS.md), work, renders, old test profile, HANDOVER.md, DETAIL_PLAN.md |
| `pack/` | `build.py` (all text resources) + `gen/` (merged catalog overrides) |
| `testprofile/` | game test profile of the pack (created by game_test.ps1) |

## Commands (S = E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts)

| Step | Command |
|---|---|
| prefabs + configs (both vehicles, merged catalogs) | `python -I pack\build.py` (or `pack\build.py jackal` / `fav`) |
| Jackal models/textures | Blender as in `jackal/` (prep_jackal.py, make_compass.py) -> `S\wb.ps1 -Mod BunkernAssaultVehiclePack -Plugin JMK_AssetImportPlugin [-Extra -jmkphase=tex] -WaitFiles ...` (move the old .xob away first) |
| FAV models/textures | Blender as in `fav/README.md` (build_fav.py, prep_fav.py, tex_fav.py) with the addon dir `addons\BunkernAssaultVehiclePack\Assets\Vehicles\Wheeled\ChenowthFAV` -> `S\wb.ps1 -Mod BunkernAssaultVehiclePack -Plugin FAV_AssetImportPlugin ...` |
| validate / compile (whole pack) | `S\wb.ps1 -Mod BunkernAssaultVehiclePack -Plugin JMK_ValidatePlugin -DoneMarker "validation finished"` |
| Jackal game tests | `S\game_test.ps1 -Mod BunkernAssaultVehiclePack -Flag jmktest -Mode spawn|mk19|pintle|compass|getin|manual` |
| FAV game tests | `S\game_test.ps1 -Mod BunkernAssaultVehiclePack -Flag favtest -Mode spawn|manual` |
| GM icon photos | `S\game_test.ps1 -Mod BunkernAssaultVehiclePack -Flag jmkphoto -World "{BEF094A5F7F3211B}worlds/GameMaster/GM_Eden.ent"`, then `python -I S\make_icons.py <this folder>` |

Notes
- Both vehicle generators write their catalog overrides to `<vehicle>/gen/templates_catalog/`; `pack/build.py` merges
  them per list into ONE `Vehicles_EntityCatalog_US.conf` / `InventoryItems_EntityCatalog_US.conf` override.
- gen.py hashes `{{id}}` with the addon name - the move to the pack changed all generated component ids once.
- Never edit the mod's files while a wb.ps1 run of this mod is active (script hot-reload froze Workbench once).
- The old projects JackalMWMIK / ChenowthFAV stay on disk only as a fallback (MOVED.md) - do not build them.
