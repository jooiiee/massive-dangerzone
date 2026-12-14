# Sd.Kfz. 222 - import plan

ModId `SdKfz222` (addon `addons\SdKfz222`, tooling here). Started 2026-10-10.

## Source model
- `D:\Chrome Downloads\Reforger AI Assets\sdkfz-222 (1)` - Arbuzz747, Sketchfab
  `e44b183694e042a6b78ff8b57f8701f4`, **CC BY** (credit in README + Workshop text).
- One FBX mesh, 156 clean loose parts, 24.3k tris, one 4K PBR set (albedo, AO, metallic, roughness, normal).
- File is 15.1 m long: scale **x0.318** (real 4.80 m; wheels become 0.89 m). Gun points -Y: **rotate 180°**.
- FBX expects `low1_03 - Default_BaseColor.png`; files are `03_-_Default_*` -> relink.
- No interior (hollow hull). Side cross painted green -> repaint in the albedo.

## Decisions (user, 2026-10-10)
| Topic | Decision |
|---|---|
| Factions | All: US, USSR, FIA spawn catalogs + Game Master. **Game Master is the priority.** |
| Weapons | Vanilla stand-ins: KPVT 14.5 mm (for the 2 cm KwK 30) + PKT coax (for the MG 34), our models, vanilla ammo/resupply. |
| Interior | Functional. **Priority: driver and gunner can see out well.** Rest only plausible and working. Reuse stock/existing prefabs and parts wherever possible. |
| Paint | Panzer grey only for v1 - **dark Panzergrau** (RAL 7021-like): the model's light grey is darkened in tex_222.py (user 2026-10-12, option B). |
| Driving | ~130 % of the BRDM-2 top speed + more manoeuvrable (user 2026-10-12): 190 kW / 560 Nm, axle ratio 4.5, 36 deg steering -> 135.9 km/h vs 102.9, 0-40 4.0 s vs 5.2. |
| Gunner sight | Vanilla **4x20 duplex crosshair** (no text; user 2026-10-12 "looks great") instead of the PP-61 with Cyrillic labels. |
| Crew | **2: driver (hull) + gunner (turret, both weapons)** (user 2026-10-11: no commander). No passengers. |
| Turret grille | **Removed** (user 2026-10-11): open-top turret without the anti-grenade frame. |

## Base: vanilla BRDM-2
`Prefabs/Vehicles/Wheeled/BRDM2/BRDM2_base.et` (4x4 scout car, one-man turret with KPVT + PKT, driver,
commander turret, hit zones, sights). Already extracted in
`JackalMWMIK_DevTools\recon\x_vanilla\Prefabs\Vehicles\Wheeled\BRDM2`.
- Inherit: wheeled simulation (override base axle IDs), driver compartment, damage manager, fuel, sounds,
  lights manager, AI control, editable vehicle component.
- Turret: derive from `BRDM2_turret.et` (KPVT + PKT coax, gunner sight) with our turret/gun models and bones.
- Remove: buoyancy (`SCR_VehicleBuoyancyComponent`), cargo compartment, BRDM-specific lights/parts, commander
  cupola model (keep a commander seat in our turret).
- Mass ~4.8 t (BRDM 5.54 t), top speed ~80 km/h. Check whether the rear axle can steer (the real 222 had
  four-wheel steering) - nice to have, not required.

## Interior plan (the main modelling job)
Goal: first-person views that work, built from existing assets where possible.

**Driver - see out (priority)**
- The real driver looked through a front visor flap. Seat the driver so the eye point sits behind the visor
  opening, with the visor modelled **open** (static in v1) for a wide forward view.
- **Do not use the BTR-70 periscope** (`PeriscopeDummy_base.et`, `TPKU_periscope_base.et`,
  `VehiclePeriscope_DummyWeapon_Base.et`): it does not work (user, 2026-10-10). The driver sees out through
  the open visor only.
- Check eye height against the hull roof (~1.54 m above ground) with a 1.8 m character; floor/seat height are ours.

**Gunner - see out (priority)**
- Gunner sight: inherit the BRDM-2 turret optic (vanilla reticle as stand-in).
- Open-top turret, grille frame removed: gunner eye just above the turret rim. Verify with screenshots in every direction.

**Plausible, working rest**
- Inner hull skin: duplicate hull walls inward, flip, assign an interior paint material (inherit a vanilla
  BRDM-2 interior `.emat`, e.g. `BRDM2_body_interior_1.emat`, instead of new textures).
- Floor, turret basket floor, gun breech + recoil guard (from the existing gun part), 20 mm magazine racks.
- Dashboard: simple low-poly panel UV-mapped onto the gauges/switches area of a vanilla BRDM-2 interior texture
  (reuse its painted dials and buttons - no new texture work). Steering wheel + column modelled low-poly,
  driven by the vanilla steering animation bone.
- Props attached as entities from vanilla: radio (`Radio_R107M_01.xob` or the BRDM R-123M material),
  ammo boxes, seats (candidates: `Mi8MT_seat_gunner.et` / UH-1H gunner seats; else simple modelled seats),
  interior light `VehPart_INT_BRDM2_Light.et`, dashboard lights `VehicleLight_Dashboard_*`.
- Other mods' interior parts (Dagor dials, Bakkie steering wheel, M3A1 seats) only if vanilla falls short:
  they add a dependency and need the authors' reuse permission.
- Placement of seats, eye points, sight and dashboard is decided with the user on marker screenshots.

## Phases
1. **Recon** - BRDM-2 base/turret component and container IDs (axles, compartments, turret, hit zones,
   sights), vanilla interior textures for the dashboard, seat candidates, rear-axle steering.
2. **Project** - `addon.gproj` (deps: Arma Reforger `58D0FB3206B6F859` only), README with credits, DevTools layout.
3. **Blender prep** (`blender/prep_222.py`) - import, scale, rotate, relink; split turret (traverse pivot),
   gun + coax (elevation pivot), 4 wheels (centres), steering hubs; muzzle points (KwK, MG), eye points, seats,
   lights, exhaust as memory points; textures -> `_BCR` (albedo + roughness), `_NMO` (normal + metallic + AO);
   repaint the green cross.
4. **Interior** - as above; first a block-out with seats and eye points for the user's approval, then detail.
5. **Colliders** - UCX hulls for hull sections, turret, gun, wheels; armour game materials (front ~14.5 mm,
   sides ~8 mm), glass-free (vision slits).
6. **Import + prefabs** - import plugin, gen templates: `SdKfz222_base.et` (from BRDM2_base),
   `SdKfz222_turret.et` (from BRDM2_turret), faction prefabs, `!Vehicles_EntityCatalog_US/USSR/FIA.conf`,
   `SCR_EditableVehicleComponent` + `_UI` preview image (Game Master first).
7. **Validate + test** - spawn from Game Master and spawn menu, drive, turret traverse/elevation, both weapons,
   reload/resupply, **first-person screenshots for driver, gunner, commander in all directions**, damage,
   2-3 instances at once.
8. **Release prep** - README/Workshop text with credits, thumbnail, version; recommend
   private/unlisted until tested on a dedicated server.

## Generated assets (fal)
Not needed for v1: the model, textures, interior materials and props all come from the source model or vanilla.
Optional fallbacks only, each to be confirmed with the user first:
- Period German dashboard gauge texture, if the vanilla BRDM-2 interior dials do not fit the panel.
- A single small interior prop (e.g. a seat) if no vanilla prop fits and modelling one by hand looks worse.
Done locally instead: cross repaint (Python/Pillow), `_UI` preview and Workshop thumbnail (Blender render or
in-game screenshot).

## Risks
- Cramped hull: driver eye point vs. roof height and the visor slit position.
- Open-top turret: characters' heads may clip the grille screens; may need eye-point tweaks or a turned-out pose.
- Vanilla dashboard texture regions may not fit our panel shapes -> fallback: simple modelled gauges.
