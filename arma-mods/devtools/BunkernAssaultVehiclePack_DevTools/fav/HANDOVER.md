# Chenowth FAV - handover to the "Bunkern Assault Vehicle Pack" session (2026-10-12)

State: idle, nothing queued, no half-done edits. Last full test = run 19 (all PASS), then the user walked around it in a
manual session and dictated FIXLIST.md (13 items, NOT started - the user had not said the list is complete).
Read with: FIXLIST.md (open work), NEEDS_USER.md (open questions), README.md (pipeline commands), DETAIL_PLAN.md,
refs/REFS.md (photos + user exclusions), memory note chenowth-fav-mod.md.

## Build pipeline - things that are not obvious
- Order matters: `blender/build_fav.py` (procedural model -> work/fav_it1.blend) -> `blender/prep_fav.py` (fal parts,
  decimate, box UVs, atlas UVs, bones, UCX, LODs, export FBX into the addon + work/fav_info.json + work/tex) ->
  `tex_fav.py` (FAV_Props_BCR atlas) -> Workbench import (delete the .xob first) -> `gen/gen_prefabs.py` + `gen/gen.py`
  -> validate -> test. gen.py fails with "unresolved reference" for a new model until it has been imported once
  (metas), so new models need import -> gen -> import/validate.
- gen_prefabs.py reads work/fav_info.json: seat points (`seat_driver/passenger/gunner`), wheel points, lamps, exhaust.
  Both gunner positions are now DERIVED from those seat points (M249_SEAT = seat_passenger + (0, 0.02, 0.12);
  MK19_SEAT = seat_gunner + (0, 0.02, 0.02)) - change seats in prep_fav.py SEATS, not in gen_prefabs.
- prep_fav.py SEATS tuple = (x, y, z_base, z_scale); seat orientation from the fal seat's backrest (fixed sign bug:
  `rot = -90 - atan2`); SEAT_RECLINE = 0 now (user asked level bases, then asked to try 12 deg for the FRONT seats only
  = FIXLIST 11 -> needs a per-seat recline, gunner stays 0).
- gen.py in FAV_DevTools is modified: writes .emat metas and hashes {{id}} with the mod name (cross-mod id collision,
  also fixed in the skill copy by the orchestrator). In a merged mod with a new SEED all generated ids change once.
- Import plugin assigns materials by FBX source material names; the copied Jackal pintle FBXs use "Jackal_Metal".
- Material lesson: MatPBRBasic Color does not tint a BCRMap -> painted parts = Color + vanilla NMO only.
- LODs: mesh names body_LOD0/1/2, wheel_LOD0/1/2 -> 3 $lod blocks in the .txo (works).

## Vehicle setup (values that took tests to find)
- Seat poses: VehicleAnimationComponent {50B803EAA459B0AF} = M151A2 agr/vehicle.asi/StartNode/player.asi; SeatType 0
  driver. Seated hips = seat point + 0.08 (bone log). Crew stood up with the generic Wheeled_Base animation.
- Both gunners: 6T5-based turrets (FAV_Pintle_M249, FAV_Pintle_Mk19 inherits it) with the SEATED CAR POSE (SeatType 1,
  CompartmentAnimationComponent = M151A2 agr/vehicle.asi + player.asi injection), like the S105 Rally Rebel. The
  UH-1H door-gunner pose was tried first (Jackal style) but ties the body height to the sight height (gunner floated
  0.4-0.5 m above his seat). FIXLIST 10: the top gunner sits right but does not hold the Mk19 - try the S105 agr/asi.
- Mk19 sight: the turret SightsComponent is ignored for the Mk19, the weapon's own sights are used (same view as the
  Jackal). M249 uses the turret sight point 0 0.1285 -0.479 on v_mount_pitch (good).
- Drivetrain = WCS S105 rally copy (user: same top speed/handling as the S105 Rally Rebel): Engine_S_742.10 130 kW /
  170 Nm @7800/5800, redline 8800, max 9200; 6 gears 3.8..0.94; RWD, rear diff 4.87 (= 3.7 x 0.388/0.295 wheel
  radius); S105 suspension + wheel confs; mass 1020; inertia 1800 2000 600; aero 0.24 x 1.25; S105 controller values;
  tyre + Pacejka = WCS rally values in Configs/Vehicles/ChenowthFAV/FAV_Tire/FAV_Pacejka.conf. Run 19: FAV 176.8 km/h
  vs vanilla S105 rally 177.7 in 25 s, 0-100 6.0 s. If FIXLIST 12 swaps to the M151 wheel (r 0.40), rescale the diff.
- Wheel UCX (FireGeo) must stay inside the tyre (MergePhysics wheel slots drag otherwise).

## Test harness (Scripts/Game/FAV/FAV_AutoTest.c, flag -favtest[=mode])
- spawn (default): runway via FindRunway (fallback: ring search for dry/flat/clear ground), black + tan FAV, vanilla S105
  rally + M151 references; crew board; bone log (Hips/Head/Knee/Feet per seat); exterior shots; trunk; M249 + Mk19 fire
  checks; POV + ADS shots per turret seat; 25 s race with scripted upshifts at 0.85 x RpmMax; checks FAV >= 95 % of the
  S105 rally. The driver is DELETED before the race (a seated driver, AI on or off, makes the car controller hold the
  brakes against scripted throttle).
- manual: both FAVs on the runway, the user possessed as a US rifleman next to them, game stays open (launch with
  -WaitIdleSec 0 -TimeoutSec 7200; it holds the shared slot until closed - the user could not reach the exit button,
  I killed the game on request).
- Screenshots overwrite by name in testprofile/profile; older runs' extra files were moved to profile/old (the user was
  confused by mixed timestamps).

## Open threads / what I would have done next
- FIXLIST 1-13 (user still adding items; do not start until they say the list is complete).
- NEEDS_USER: weapons are copies of the Jackal's (FAV_ names + dep 60AABE9BEC5FD178) - with the merge into one mod
  this question disappears: use ONE set of Mk19/M249 weapon/ammo/magazine-well prefabs for both vehicles.
- Release prep (thumbnail, dedicated-server test) not started; the preview _UI image is done; FAV_AutoTest.c stays (user 2026-10-12).

## fal
- Spend so far (user's dashboard 2026-10-11): 3.82 USD, balance 6.18 USD. No fal jobs running.
- Assets: fal/concepts (seat, engine, jerrycan, bag), fal/models (Trellis 2 GLBs), fal/concepts2 + fal/models2 (seat2,
  radio, ammocans, extinguisher, rucksack), fal/pbr (patina PBR sets - generated but NOT used; vanilla tiling textures
  were used instead). Prompts/seeds in each folder's fal_manifest.jsonl. FIXLIST 1, 2, 6 replace the fal jerrycan,
  bag/rucksack and extinguisher with vanilla models; 3 (engine) recommends a procedural VW flat-four.
