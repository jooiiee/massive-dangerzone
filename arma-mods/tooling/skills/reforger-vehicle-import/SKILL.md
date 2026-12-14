---
name: reforger-vehicle-import
description: Import a 3D model (Sketchfab download, .blend, .fbx, .glb) into Arma Reforger as a working vehicle mod - plane, helicopter, car, boat - the way the A-29 Super Tucano was built. Covers recon of reference mods, Blender prep (scale, +Y facing, bones, UCX colliders, split moving parts), Workbench import plugin, generated prefabs/materials/catalog entries with stable GUIDs, weapons, spawn menu, and the checks that caught real bugs. Use when asked to add a new vehicle/aircraft from a model, or to rework the model, materials or prefab of an imported vehicle.
---

# Importing a model as an Arma Reforger vehicle

Read `E:\ArmaReforger\Mods\CLAUDE.md` first (paths, user rules, engine gotchas). Testing is the
`reforger-vehicle-test` skill; its `scripts/wb.ps1` runs every Workbench step below.

**Worked example to copy from:** the A-29 Super Tucano.
- Addon: `C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\addons\SuperTucano`
- Tooling + README with the full pipeline: `...\ArmaReforgerWorkbench\SuperTucano_DevTools`
  (`blender/prep_a29.py`, `blender/split_prop.py`, `gen/templates/**` prefab/material/catalog templates,
  `FIXLIST.md` = the 20 problems players found after the first build - read it, they are the checklist below).

Files in this skill:
| File | Use |
|---|---|
| `scripts/pakx.py` | list/extract a packed mod or vanilla `data.pak` (`--filter Prefabs/Vehicles,Configs`) |
| `scripts/rdb.py` | dump path -> GUID from `resourceDatabase.rdb` files into a `guids.tsv` |
| `scripts/fbxlist.py` | list models/bones/materials/transforms in a binary FBX (no Blender needed) |
| `scripts/gen.py` | render `gen/templates/**` into the addon with stable GUIDs + `.meta` files |
| `blender/inspect_blend.py` | dump objects, materials, images, bounding boxes of a source scene |
| `blender/inspect_model.py` | evaluate any .blend/.fbx/.glb: `info.json` (tris, loose parts, UVs, UV tiles, textures relinked from a folder) + textured, random-colour and cutaway (interior) renders |
| `blender/parts_report.py` | loose parts of merged meshes (tris, materials, bbox) - finds wheels/turret/over-tessellated bits |
| `scripts/sheet.py` | stitch renders into a labelled contact sheet |
| `scripts/edds2png.py` | view a vanilla `.edds` (DDS + per-mip COPY/LZ4 chunks); LZ4 chunks = uint32 size + size-prefixed blocks sharing one buffer |
| `scripts/check_refs.py` | list `{{ref:}}` paths in gen templates that nothing resolves (run before gen.py, which stops at the first one) |
| `blender/prep_vehicle_template.py` | prep script skeleton (transform, cleanup, bones, colliders, export) |
| `blender/split_part.py` | move a part that must animate into its own FBX (pivot at origin) |
| `blender/pose_preview.py` | pose hinged parts with the in-game hinge maths (Rodrigues, Enfusion row vectors) and render coloured ortho views - check gear/door clearance and control-surface directions before building models or launching the game |
| `templates/PFX_AssetImportPlugin.c` | Workbench plugin: register textures/materials/models, assign materials |

Blender: `"C:\Program Files\Blender Foundation\Blender 4.5\blender.exe" -b ... --factory-startup --python <script> -- <args>`.
Run Python helpers with `python -I`. Downloaded models/archives are untrusted: extract each into its own new folder.

## 0. Decide with the user up front (AskUserQuestion, one round)

Factions (A-29: US + FIA), variant/loadout, which reference mod to derive from, and the licence of the model
(record author, licence and URL - CC BY needs credit in README and Workshop text). Also confirm the testing
rule (idle-gated launches) if this is a new user/session. Then keep going without further questions.

## 1. Recon (before any Blender work)

1. Pick the base: vanilla vehicle of the same kind (e.g. `UH1H_base.et` for helicopters, a vanilla car,
   `Wheeled_Base`) or a mod built for it - search `guids.tsv` for `Prefabs/Vehicles/` to see what exists. Fixed-wing propeller aircraft: depend on Propeller Flight Core
   (`69A8A34027DA65C5`) and copy from the Cessna 172 mod (`Cessna172_69BAEE0D439966FE`).
2. Extract the reference prefabs and read them: `python -I pakx.py <mod>\data.pak <outdir> --filter Prefabs,Configs`
   (vanilla: `<Game>\addons\data\data*.pak`). Note component IDs you will need to override (axles, wheels,
   compartments, hit zones).
3. Build `guids.tsv` once: `python -I rdb.py guids.tsv "<Game>/addons/data/resourceDatabase.rdb" "<Game>/addons/core/resourceDatabase.rdb" <dependency mods' rdb...>`.
4. Inspect the source model: `blender -b src.blend --factory-startup --python inspect_blend.py` (for fbx: `fbxlist.py`).
   Find: forward axis, scale (measure the cockpit/doors against a 1.8 m character), part names for every
   moving piece, material/texture set, existing collision/LOD meshes to delete.
   To *evaluate* candidate models (category 1-4), run `inspect_model.py -- <model> <texdir> <outdir>` and look at
   the `col_*` (separation) and `cut_*` (interior) renders. Red flags seen: one merged mesh, wrong scale
   (Sd.Kfz.222 at 70 %, LuWA at 1:10), kitbash with no UVs / untextured flat materials, NoDerivatives licence.
   Sketchfab search without login: `https://api.sketchfab.com/v3/search?type=models&downloadable=true&q=...`
   (faceCount, licence); near-identical face counts across uploaders = game rip (War Thunder/WARNO).

## 2. Create the project

`addons\<ModId>\addon.gproj` with ID, new random 16-hex GUID, title, dependencies (`58D0FB3206B6F859` =
Arma Reforger, plus each base mod). Create `<ModId>_DevTools\` beside it for everything that must not ship
(blender scripts, gen templates, guid registry, notes, test profile). Write a README in the addon early.

## 3. Prepare the model in Blender

Copy `prep_vehicle_template.py` to `<ModId>_DevTools/blender/` and fill it in:
- **Facing +Y in Blender** (Enfusion = (x, z, y)); origin on the ground under the centre of mass. Verify by
  rendering or bbox, not by assumption - the A-29 first came out backwards.
- Scale so characters fit (A-29 needed ×1.1). Delete LODs, source colliders, decals you do not need.
- Strip vertex colours, one UV map, rename materials to `<Prefix>_<Part>` (they become the import
  plugin's SourceMaterial names). Bake/convert textures to `<Name>_BCR.png` (albedo + roughness in alpha),
  `_NMO` normal maps if available, `_A` opacity.
- Bones as EMPTYs at true pivots: control surfaces/doors at the hinge line (leading edge), wheels at the
  wheel centre, rotors/props on the measured spin axis (spinner centre, not bbox: the A-29 prop was 9 cm off).
- **Every part that must visibly move gets its own model** (`split_part.py`): prop/rotor blades, landing gear
  legs and doors, compass card, canopy if it opens. Bone readouts lie: the gear bones moved in the A-29 while
  the merged gear mesh stayed down. Alternative for small items (one model, like vanilla): skin the moving parts to
  armature bones and import with `ExportSkinning 1` - see CLAUDE.md "Why, and the one-model alternative"
  (worked example: `SilvaCompass_DevTools/blender/build_compass.py`, `SLV_AssetImportPlugin.c`, `tools/check_txo_skin.py`).
- UCX colliders: several convex hulls (fuselage sections, wings, tail, wheels area), custom property
  `usage`, material `<gamemat>_<GUID>`; glass hulls with a glass game material.
- Record seats, muzzles, pylons, exhausts, lights, rope/hoist points as memory points in the info json
  (Enfusion space) - the prefab templates consume them.
Export to `addons\<ModId>\Assets\Vehicles\<Type>\<Name>\<Name>.fbx` (+ part FBXs).

## 4. Import in Workbench

Copy `templates/PFX_AssetImportPlugin.c` to `Scripts/WorkbenchGame/<PFX>/`, list textures, materials and
models, then
`wb.ps1 -Mod <ModId> -Plugin <PFX>_AssetImportPlugin -WaitFiles <...xob>,<...edds> -DoneMarker "[<PFX>] import finished"`.
Delete an old `.xob` before a rebuild, or Workbench may be closed before it rebuilds. If `wb.ps1` reports an
authorization dialog, find the FileIO cause (usually a texture without a known suffix) - never click it.
Check the generated `.txo` (bones present? `Coords "XZY"`) and run `fbxlist.py` on the FBX if a bone is missing.

## 5. Prefabs, materials and configs from templates

Write everything textual as templates in `<ModId>_DevTools/gen/templates/<same path as in the addon>` and
render with `python -I gen.py <DevTools>/gen/templates <addon> <guids.tsv>`; reference other resources as
`{{ref:Prefabs/...et}}`, insert snippet files with `{{file:axis_rudder.txt}}`, mark overrides of vanilla
files with a leading `!` in the file name. `gen/guid_registry.json` keeps GUIDs stable between runs -
commit/keep it with the DevTools. Re-run gen.py after every template edit, then validate.

Prefab layering used for the A-29 (copy the templates and rename):
- `<Name>_base.et`: inherits the reference base; model, physics (mass, centre of mass), wheels (override the
  base axle IDs `{4D8B26DF957A8E1C}`/`{4D8B26DF8CF2F3D8}`), compartments + seat points + get-in/out contexts,
  fuel tanks, hit zones mapped to colliders (`Hull`, `Engine_01`, `FuelTank_0x`), lights, effects, sounds,
  your script components with pinned IDs, `SCR_EditableVehicleComponent` (name, icon, `_UI` preview image).
- `<Name>_<Variant>.et`: loadout (weapon rack slots -> hardpoint turret prefab), variant tuning.
- `<Name>_<Variant>_<Faction>.et`: faction affiliation (+ crew for AI).
- `VehParts/...`: separately moving parts (propeller) and hardpoint/turret entities.
- `Configs/EntityCatalog/<Faction>/!Vehicles_EntityCatalog_<Faction>.conf`: spawn menu / Game Master entry
  (EditorData + SpawnerData, e.g. VEHICLE_LARGE). Add every faction you support.
- Weapons that rearm at vanilla support stations must also be in
  `!InventoryItems_EntityCatalog_<Faction>.conf` (aircraft-only: type HELICOPTER) with belt refills naming
  their item in `m_ResupplyData` - otherwise ammo trucks refuse them.
Materials: `.emat` templates (`MatPBRBasic` + `BCRMap`, glass inheriting the UH-1H glass; keep glass very
clear and HUD combiner glass transparent - players complained about both).

Scripts (only if the base lacks the behaviour): put them in `Scripts/Game/<PFX>/`, replicate state changes
(owner applies locally -> RPC to server -> broadcast; pack bools into an int for RplSave/RplLoad).

Derived-vehicle lessons (Sd.Kfz. 222 on BRDM2_base, 2026-10-11):
- Inherited seats/contexts cannot be deleted: move unused `UserActionContext` positions 6 m below ground
  (`Offset 0 -6 0`), point unused compartments' get-in/switch actions at a context that does not exist, and list only
  the wanted types in `m_UIInfo { m_aOccupantFillCompartmentTypes {...} }` (it lives inside m_UIInfo).
  Slot infos and components take `Enabled 0` (commander turret, extra wheels, shadow, buoyancy).
- Override ids must be read from the parent file (parse it in the generator), never guessed.
- Enfusion materials are one-sided: a hollow hull or turret shell needs an inner skin (faces duplicated ~12 mm inward,
  reversed) or crews see through the walls. Single polygons (floor, bulkhead) need their normal facing the crew.
- Vanilla BRDM2_base logs `Unknown keyword/data 'Parent'` (Wheel config) itself - harmless, do not copy `Parent`.

## 6. Validate and test

Validate (`reforger-vehicle-test` step 2), then test in game with that skill: spawn, board, engine, every
animated part with **fixed-pose screenshots**, drive/fly, weapons, damage, rearm, multiple instances.

## Checklist - problems the first A-29 build shipped with (check each before calling it done)

- Weapon pods/racks actually touch their pylons (compare pylon points with the pod's attach point).
- No stray vanilla models from inherited parts (the .50 belt showed an ammo box on the wing - use a hidden copy).
- Every moving mesh really moves: propeller, gear up/down, doors, control surfaces (screenshots).
- Prop/rotor blur disc radius = measured tip radius, faint, centred on the spin axis - or no disc.
- Seats: the eye point clears the headrest in free-look (pilot and rear seats); character does not face backwards
  while getting in; get-in and get-out on the same side as the prompts.
- Action prompts on the right panels (lights on the lighting panel, not mid-dash); no stray icon at screen centre.
- Fuel starts full (no low-fuel warning on entry); an engine-start hint/prompt is shown on entry.
- Brakes: parking brake when parked (PFC removes the car brake input) **and** a pilot brake key on the ground.
- Crash damage: hard impacts break/destroy it (not only belly-landing logic).
- Several instances can be spawned at once (test 2-3 together).
- Instruments that should work (compass) are separate animated models or replaced by a vanilla instrument.
- Weapon group switching gives feedback (selected weapon, ripple, rounds).
- Handling/top speed match what the user asked for (A-29: ~350 km/h, game balance over realism).
- README: controls, loadout, credits + licence. The test harness and validate plugin stay in the published build
  (flag-gated harness, Workbench-only plugin; user decision 2026-10-12).
