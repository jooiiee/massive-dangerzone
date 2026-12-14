# SuperTucano dev tools

Build tooling for `addons/SuperTucano` (kept outside the addon so it is never packed into the mod).

## Pipeline

1. **Model** (Blender 4.5, headless) - source: `D:\Chrome Downloads\Reforger AI Assets\emb-314-a-29-super-tucano`
   (the `.rar` contains `A29SUPERTUCANO.blend`).
   ```
   blender -b A29SUPERTUCANO.blend --factory-startup --python blender/prep_a29.py -- <addon>/Assets/Vehicles/Planes/A29/A29.fbx blender/a29_info.json a29_prepped.blend glass_4mm_979682359EDD197C
   blender -b --factory-startup --python blender/make_mk82.py -- <addon>/Assets/Weapons/Bombs/Mk82 metal_3mm_EDB153DC99889624
   blender -b --factory-startup --python blender/make_guns.py -- <addon>/Assets/Weapons/AircraftWeapons/A29 metal_3mm_EDB153DC99889624 2.53 1.48 1.42
   ```
   Then split every moving part into its own model (save the prep output blend with the 3rd argument above):
   ```
   blender -b blender/a29_prepped.blend --factory-startup --python blender/split_parts.py -- <out_dir>
   ```
   Writes A29.fbx (airframe + bone anchors), A29_Prop/PropBlur.fbx and A29_Part_<bone>.fbx. Write to a scratch
   folder and copy only the changed models into `<addon>/Assets/Vehicles/Planes/A29/`. A new part also needs: its
   name in `gen/gen_parts.py` PARTS (prefab + slot), the plugin's model list, a hinge in the base prefab template, and a
   `.xob.meta` written before the import (copy a part's meta, new GUID + MeshParam name) - otherwise Workbench asks
   "model or animation".
   **Check hinge poses offline first:** `blender/pose_preview.py` rotates the parts exactly like A29_BoneHinge does in
   game and renders coloured orthographic views (pose JSON: objects, pivot, axis, degrees, views). Used for the nose
   door / gear clearance and the control-surface directions.
   `a29_info.json` = bone pivots / hinge axes / pylon & seat points in Enfusion model space.
   Hinge axes for the prefab live in `gen/axis_*.txt`.
2. **Import** in Workbench: plugin `A-29: Import assets` (`A29_AssetImportPlugin`), or
   `workbench/wb.ps1 -Plugin A29_AssetImportPlugin -WaitFiles ... -DoneMarker "[A29] import finished"`.
3. **Prefabs/configs/materials**: edit `gen/templates/...`, then
   `python gen/gen.py gen/templates <addon> <guids.tsv>` (writes files + `.meta`; `{{ref:path}}` resolves GUIDs).
   `guids.tsv` = vanilla/PFC path->GUID table, rebuild with
   `python tools/rdb.py guids.tsv "<Arma Reforger>/addons/data/resourceDatabase.rdb" "<Arma Reforger>/addons/core/resourceDatabase.rdb" "<Mods>/addons/PropellerFlightCore_69A8A34027DA65C5/resourceDatabase.rdb"`.
   Files named `!X.conf` are overrides of vanilla resources (keep the vanilla GUID).
4. **Validate**: plugin `A-29: Validate resources` (`A29_ValidatePlugin`).
5. **In-game test**: `workbench/game_test.ps1 -Mode <air|ground|belly|rearm|prop> -World "{BEF094A5F7F3211B}worlds/GameMaster/GM_Eden.ent"`
   runs the diag game with `-a29test=<mode>` (see `Scripts/Game/A29/A29_AutoTest.c`); logs `[A29TEST]` telemetry,
   `PASS`/`FAIL` verdicts and screenshots to the `-profile` folder. `ground`, `belly` and `rearm` need a world with
   a runway (Everon). Only launch when the user is idle (the script waits for 3 min idle).
   Adjust the `$profile` path in the script (it pointed at a temporary folder).
   Check: `grep "A29TEST.*\(PASS\|FAIL\|COMPLETE\)" <profile>/logs/<latest>/console.log`.

## Gotchas learned

- Enfusion maps Blender (x, y, z) -> model (x, z, y): models must face **+Y** in Blender.
- Strip vertex colours (GTA-style paint masks tint the albedo).
- `Animation.SetBoneMatrix` is a delta relative to the bind pose, hierarchical; TNodeId is a hash (can be negative).
- Wheel sim: override the base axles `{4D8B26DF957A8E1C}` / `{4D8B26DF8CF2F3D8}` instead of adding new ones.
- Workbench asks for script authorization on `FileIO` - plugins avoid it; give textures a known postfix
  (`_BCR`, `_UI`, ...) or the vanilla import hook probes for font files.
- The FBX importer merges meshes: a mesh parented to a bone is not guaranteed to follow it (the propeller
  blades ended up static in the body mesh). Parts that must move reliably go in their own model attached
  by a slot on the pivot bone (`A29_Propeller.et` on `prop`). Use the spinner axis, not a bounding box,
  as a rotation pivot. `-a29test=prop` checks it with screenshots at fixed angles.
- Model rebuilds are asynchronous: delete the `.xob` before running the import plugin with `-WaitFiles`,
  otherwise Workbench may close before the rebuild.
- Always run the validate plugin (it compiles the scripts) before launching the game, or a compile
  error dialog blocks the game window.
- PFC removes the car brake input; the A-29 holds its wheel brakes while the engine is off
  (`A29_SystemsComponent.UpdateParkingBrake`) or it rolls away when parked.
- Vehicle-weapon support stations only resupply items their arsenal stocks (faction ITEM catalog, type
  HELICOPTER): every store / ammo prefab named in a resupply or attach action must be in the faction catalog,
  and belt-refill actions need `m_ResupplyData` naming the belt item.
- Design decisions: top speed ~300 km/h is intended (game balance); engine sound is final.
- Model: EMB-314 / A-29 "Super Tucano" by KOG_THORNS, CC BY 4.0 - keep the attribution.
