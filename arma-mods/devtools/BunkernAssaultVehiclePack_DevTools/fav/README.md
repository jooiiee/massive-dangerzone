# ChenowthFAV dev tooling (never packed)

Gulf War Chenowth FAV/DPV, self-built model. Reference photos + the user's exclusions: `refs/REFS.md`.
Pipeline mirrors JackalMWMIK_DevTools.

| Step | Command (from this folder; B = Blender 4.5) |
|---|---|
| 1. procedural model | `B -b --factory-startup --python blender/build_fav.py -- <abs>/work/fav_it1.blend` |
| 2. review renders | `B -b work/fav_it1.blend --factory-startup --python blender/render_views.py -- <abs>/renders/itN`, `python -I blender/overlay_ref.py refs/17.jpg renders/itN`, `python -I blender/sheet_fit.py ...` |
| 3. fal parts | `fal/concepts` (um fal image) -> `fal/models` (um fal model3d, Trellis 2, min 5000 faces); prompts in `fal_manifest.jsonl` |
| 4. prep + export | `B -b work/fav_it1.blend --factory-startup --python blender/prep_fav.py -- <abs>/fal/models <addon>/Assets/Vehicles/Wheeled/ChenowthFAV <abs>/work/fav_info.json <abs>/work/tex <abs>/work/fav_prepped.blend` |
| 5. textures | `python -I tex_fav.py work/tex <addon>/Assets/Vehicles/Wheeled/ChenowthFAV/Data` (one 4096x2048 `FAV_Props_BCR` atlas for all textured fal parts; procedural parts use vanilla 1 m tiling textures via box UVs in metres, see the materials block in gen_prefabs.py) |
| 6. Workbench import | `wb.ps1 -Mod ChenowthFAV -Plugin FAV_AssetImportPlugin [-Extra -favphase=tex]` (delete old .xob first) |
| 7. prefabs | `cd gen; python -I gen_prefabs.py; python -I gen.py templates ../../addons/ChenowthFAV guids.tsv` |
| 8. validate / compile | `wb.ps1 -Mod ChenowthFAV -Plugin FAV_ValidatePlugin -DoneMarker "validation finished"` |
| 9. game test | `game_test.ps1 -Mod ChenowthFAV -Flag favtest -Mode spawn` (idle-gated) |

Physics: vanilla M151A2 configs (suspension, tyre, Pacejka, L142 engine at 110 kW, M151 4-speed), RWD-biased 20/80.
Weapons (Mk19 on the gun bar, M249 pintle front right) are not placed yet: they come from the Jackal's finished setup.
The test harness `Scripts/Game/FAV/FAV_AutoTest.c` runs only with -favtest and stays in published builds (user 2026-10-12).
