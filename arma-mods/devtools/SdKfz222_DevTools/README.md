# Sd.Kfz. 222 - dev tooling (never packed)

Addon: `..\addons\SdKfz222` (GUID 5E912D014A759B8C). Plan and decisions: `PLAN.md`; open user questions: `NEEDS_USER.md`;
recon notes: `recon/NOTES.md`.

## Pipeline (run in this order after a change)
1. **Model** - `blender -b --factory-startup --python blender/prep_222.py -- <addon>/Assets/Vehicles/Wheeled/SdKfz222 blender/sk222_info.json --blend blender/sk222_prep.blend`
   (source `src/sdkfz222.fbx`; `--no-export` + another out dir for checks only). It scales/turns the model, splits
   turret/gun/wheels, opens the driver visor, cuts the turret-ring opening, removes the grille, builds the interior
   (inner skin, floor, bulkhead, seats, steering wheel auto-fitted under the glacis, gauge panel, pedals, levers),
   bones, UCX colliders and exports 9 FBX files.
2. **Textures** - `python -I tex_222.py src <addon>/.../Data` (BCR/NMO, OpenGL->DirectX normal, cross repaint) and
   `python -I gauges_222.py <addon>/.../Data` (instrument panel).
3. **Review renders** - `blender -b blender/sk222_prep.blend --python blender/render_crew.py -- blender/sk222_info.json renders/<dir>`
   (cutaways, first-person views from the eye points), `render_preview.py` (Game Master preview / thumbnail).
4. **Import** (delete the changed `.xob` first) - `wb.ps1 -Mod SdKfz222 -Plugin SKZ_AssetImportPlugin -WaitFiles <xobs>`
   (`-Extra "-skzphase=tex"` for new textures). Do not edit addon scripts while Workbench runs.
5. **Prefabs** - `python -I gen/gen_prefabs_222.py`, then the skill's `gen.py gen/templates <addon> <guids.tsv>`
   (`tools/check_refs.py` lists unresolved refs first).
6. **Validate** - `wb.ps1 -Mod SdKfz222 -Plugin SKZ_ValidatePlugin -DoneMarker "validation finished"`.
7. **Game test** - `game_test.ps1 -Mod SdKfz222 -Flag skztest -Mode spawn|getin|multi|brdm|manual`, then
   `test_report.py testprofile SKZ --sheet`. Screenshots: `testprofile/shots`.

## Debug helpers (blender/)
`debug_pov.py` (what blocks an eye view), `debug_pixel.py` (object under a preview pixel), `debug_hull_front.py`
(hull alone with backface culling, magenta = holes), `list_parts.py`, `render_groups.py`.

## Test results so far (single-player, GM_Arland)
- Spawn, driver + gunner boarding inside the vehicle, main gun fires, turret traverses and elevates to +80 deg, ADS sight,
  get-in prompts left (driver) / right (gunner): PASS.
- Scripted drive needs the clutch held (BRDM-2 controller); with the same input the 222 reaches 5.1 km/h, the vanilla
  BRDM-2 4.4 km/h - driving matches vanilla.
