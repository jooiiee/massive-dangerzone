# Sd.Kfz. 222 - fix list (DEV server test, collecting; do not fix until the user says the list is complete)

Workshop: 0.0.2 (20:21) = item 1 only; 0.0.3 (user, 2026-10-12) = items 1-5, on the DEV server: user tested riders
(Climb On), driver view and live fire at 50/150/300 m - all OK, optical sight spot on.
List declared COMPLETE by the user 2026-10-12 -> fixing items 6-9.

1. ~~**Not in the Game Master entity browser**~~ FIXED (single-player) (DEV server, 2026-10-12; all factions, search "222" = nothing, manual
   scroll = nothing). Only the 222 is missing - Jackal, Fennek, FAV etc. show. Investigated, fix later.
   **Cause (found in game, `-skztest=gmbrowser`, 2026-10-12 20:05):** the 222 has no `ENTITYTYPE_VEHICLE` label.
   - It is in all three vehicle catalogs, in the GM placing list (3 of 3) and passes the browser's blacklist filter.
   - Its labels: `FACTION_US SIZE_M TRAIT_ARMOR TRAIT_ARMED VEHICLE_APC`. The BRDM-2 has
     `... ENTITYTYPE_VEHICLE TRAIT_ARMOR TRAIT_ARMED TRAIT_PASSENGERS_SMALL TRAIT_SUPPLYSTORAGE_SMALL TRAIT_AMPHIBIOUS VEHICLE_APC`.
   - The GM **Vehicle** tab is the browser state with label `ENTITYTYPE_VEHICLE` (vanilla `EditorModeEdit.et`), so the
     222 never appears there; it is only in the "All" tab (~1500 entries). The search is unreliable (user), and the
     test's "222" search also found nothing in the All tab (screenshot `SKZ_gmbrowser_1_gm_browser_search_222.png`).
   - Why: `SdKfz222_base.et` writes `m_aAuthoredLabels { TRAIT_ARMOR TRAIT_ARMED VEHICLE_APC }`, which REPLACES the
     inherited list (ENTITYTYPE_VEHICLE comes from the parent prefabs); the BRDM-2 uses `m_aAuthoredLabels + { ... }`.
   - **FIXED 2026-10-12 (user: "run the fix and test")**, needs republish + DEV server check. Labels now
     `ENTITYTYPE_VEHICLE TRAIT_ARMOR TRAIT_ARMED TRAIT_PASSENGERS_SMALL VEHICLE_APC` (gen_prefabs_222.py -> SdKfz222_base.et,
     the only changed line). `-skztest=gmbrowser`: 0 failures, ENTITYTYPE_VEHICLE on all 3 variants, all 3 in the
     Vehicle tab (US page 3, USSR page 4, FIA page 6 of 10 locally); screenshot `SKZ_gmbrowser_1_gm_browser_vehicle_tab.png`.
   - Original plan: list the labels completely - `ENTITYTYPE_VEHICLE TRAIT_ARMOR TRAIT_ARMED TRAIT_PASSENGERS_SMALL
     VEHICLE_APC` (not amphibious: buoyancy is off) - in `gen_prefabs_222.py` / the template, regenerate, validate, rerun
     `-skztest=gmbrowser` (check the label + a screenshot of the Vehicle tab), then the user republishes.

2. **Exterior rider seats like the Ferret** (user request 2026-10-12, no Ferret dependency). Built; seating approved by
   the user from screenshots (`-skztest=riders`, 0 failures, hips 11.5 cm above the fenders). Prompts: user checks in game.
   - How the Ferret (BUSHWAR, 6A6A0D519E902C03) does it: 4 `CargoCompartmentSlot`s with `SeatType 4` (BRDM-2 graph
     "UniqueSeat"), `ForcedFreeLook 1`, teleport doors at the hull sides, "Climb On" contexts; its own copy of the BRDM-2
     player anim set with the UniqueSeat idle swapped to the vanilla UH-1H passenger idle 02 (+ arm IK/lean in its graph).
   - 222: same mechanism from vanilla files only: `Assets/.../Anims/SK222_player.asi` (vanilla BRDM2_player.asi, idle
     swapped), riders on the four fenders (front top 1.08 m, rear 1.00 m, from `blender/riders_heightmap.py`), facing
     outward, one get-off spot per rider beside its wheel. The inherited hidden BRDM-2 passenger seat is the front-left
     rider, so GM shows 4 passengers. Test: `-skztest=riders` (hips/head positions + screenshots) and `getin` (prompts).
3. ~~**Door "Open" prompts do nothing - remove**~~ FIXED (single-player) (user 2026-10-12). The inherited BRDM-2 hatch open/close actions sat on
   our get-in/get-out contexts; now on `sk_no_context`. `-skztest=getin` lists every context's actions: no
   SCR_Open/CloseVehicleDoorUserAction left (0 failures).
4. ~~**Gun does not hit where the sight points**~~ FIXED (single-player) (user 2026-10-12, screenshot): the KwK hits near the centre, the coax MG
   lands well to the right of the crosshair at short range. Cause to check: the sight sits left of both barrels
   (SIGHT -0.18 m) with parallel lines, the MG is further right. Not started.
   Geometry (sk222_info.json, relative to v_gun_01): sight camera (-0.18, +0.11), KwK bore (0, 0), coax bore
   (+0.32, ~0). Parallel lines -> MG always ~0.50 m right / 0.11 m low of the crosshair at every range (huge angle at
   30-50 m), KwK 0.18 m right / 0.11 m low. One sight serves both weapons (turret SCR_2DSightsComponent).
   Fix idea: sight camera on the KwK axis (x 0, just above the bore - check the breech does not block the view; it was
   moved left because the barrel showed in the reticle) + converge (toe-in) the coax slot so its line crosses the sight
   line at ~150 m (yaw ~0.12 deg, pitch to match). Verify in game: fire both at targets at 50/150/300 m, log impact vs
   aim point (new test mode).
   **Fixed 2026-10-12:** `-skztest=sight` measured MG 0.50 m right / 0.11 m low, KwK 0.18 m right / 0.11 m low (parallel).
   Candidate views: sight straight above the KwK bore at +0.20 m has a clear view (barrel/MG not in sight). Now:
   SIGHT 0 0.20 -0.30, both guns zeroed to cross the sight line at 150 m incl. drop (KPVT 0.12 m, PKT 0.20 m from the
   vanilla AI ballistic tables): KwK slot Angles 0.1215 0 0, coax 0.1532 -0.1226 0 (positive pitch = muzzle up,
   negative yaw = left). Re-measured: both lines 0.000 m sideways at 150 m and 0.117 / 0.196 m above the crosshair =
   the drop. Expected misses: KwK ~0.1 m low at 50 m; MG ~0.2 m right at 50 m, ~0.3 m left at 300 m (by design of a
   single sight for two guns). Live-fire check on the server.
5. ~~**Driver view slot too high**~~ FIXED (single-player) (user 2026-10-12, screenshot): the driver has to look up to see out; lower the visor
   opening. Model change (prep_222.py visor cut: VISOR_OPEN_H / DRIVER_EYE vs VISOR_C) -> Blender export + reimport of
   SK222.xob (no test game may run during the import). Raising the driver instead is not possible: the head is already
   close to the roof. Not started.
   **Fixed 2026-10-12:** `-skztest=drivereye` measured the real first-person camera at 1.48 m (Blender estimate 1.37 m:
   EYE_OFS was a guess; real eye = seat root + (0.02, 0.79, -0.02)), level with the top of the opening (1.34-1.49 m).
   User picked the view from 8 cm lower. Hull floor (0.608) sits on the hull bottom plate (0.59), so the floor cannot
   move; instead the driver seat position drops 8 cm in the prefab (`DRIVER_DROP`, PilotCompartment
   PassengerPositionInfo offset). Result: eye 1.40 m, horizon + road in the slot at the default -12 deg pitch, feet stay
   on the floor (0.60-0.61), hands now on the wheel. No model rebuild needed.
6. **Steering wheel tilts the wrong way when turning** (DEV server 0.0.3, user screenshot 2026-10-12). Investigated,
   not fixed. Our v_steering_wheel bone (SK222.xob): x(0 .50 -.87) y(0 .87 .50) z(1 0 0) - rim normal = local X (by
   design in prep_222.py). Vanilla BRDM2_base.xob: x(0 -.29 -.96) y(0 .96 -.29) z(1 0 0) - the column there is ~local Y.
   A drive-test log (15:00, t=18) showed our bone rotated about local Z (= vehicle X), i.e. the wheel pitches instead
   of spinning. To confirm: in-game bone log at steering -1/0/+1 for the 222 and the vanilla BRDM-2 (new test mode),
   then give the bone the vanilla axis convention (spin axis = the one the BRDM-2 graph turns) - model rebuild
   (prep_222.py STEER_FRAME + reimport SK222.xob; no test game during the import).
7. **Remove the brake lights** (user 2026-10-12). Not started. Inherited BRDM-2 light slots `Light_Brake`
   {51E210F3BEAB0401} (Light_back_L) and {51E210F3A1E9D264} (Light_back_R) in BaseLightManagerComponent
   {51E210F17D2534F7}; the 222 does not override any light slot yet. Fix: disable those two slots in SdKfz222_base.
8. **The guns can't be reloaded** (DEV server 0.0.3, user 2026-10-12). Investigating, not fixed. Turret reload (vanilla)
   takes magazines from the TURRET's own storage (`SCR_UniversalInventoryStorageComponent` {54D0CD9EA5B87957} with
   InitialStorageSlots mag1-3 KPVT, mag4-6 PKT, inherited BTR70_Turret -> BRDM2_turret -> SK222_Turret) via
   `TurretControllerComponent.GetInventoryManager()`, after moving the gun to `TurretReloadPosition 500 30`
   (ETurretReloadState BEFORE_RELOADING -> RELOADING -> AFTER_RELOADING). Our hull-trunk boxes (4 KPVT, 2 PKT) and the
   AmmoStorage box props are not the reload source. Next: `-skztest=reload` - empty the magazine, log turret storage
   contents, reload state and ammo per weapon (KwK, then coax) to see where it stops.
9. **No-zoom iron sight for close range / on the move** (user request 2026-10-12). Not started. Idea: a second sight
   mode (no magnification, wide FOV) next to the 2.6x 4x20 scope - check how vanilla turrets offer two sights
   (e.g. sights list / SightsFOVInfo zoom levels, or the M2/DShK-style open sight) before choosing.
   Option found: `SCR_SightsZoomFOVInfo` supports zoom steps (`m_fBaseZoom`, `m_fZoomMax`, `m_fStepZoomSize`): base 1x,
   max 2.6x, step 1.6 -> the same sight switches between no zoom and 2.6x with the zoom keys (reticle size to check).
   Alternative: a separate open/iron-sight view - decide with the user (screenshots).

## State 2026-10-13 ~00:15 (parked for shutdown; user paused test launches) - fixes 6-9, next session continue here

Addon files and generator are consistent (gen_prefabs_222.py -> gen.py -> addon). NOT yet done after the last edits:
**validate (wb.ps1 SKZ_ValidatePlugin) - SKZ_AutoTest.c was edited (PressReload) after the last 0-failure validation**,
then the game tests below. Order for tomorrow (each via the skill scripts, default idle wait):
`wb.ps1 -Mod SdKfz222 -Plugin SKZ_ValidatePlugin -DoneMarker "[SKZ] validation finished"`, then
`game_test.ps1 -Mod SdKfz222 -Flag skztest -Mode steer|sight|reload|reloadbrdm`.

- 6 Steering wheel - FIX APPLIED, untested. Cause: the BRDM-2 vehicle graph drives any bone named v_steering_wheel with
  its own pose (steer test 23:44: at rest our bone was flipped 180 deg about a sideways axis, BRDM-2 bone = its bind).
  Fix: new bone `sk_steering_wheel` (prep_222.py, M998 frame x(1,0,0) y(0,.5,-.87) z(0,.87,.5), rim normal = local Y,
  wheel mesh rebuilt around local Y), the wheel slot hangs on it, turned by vanilla
  `{84561BB9FB6B180F}anims/proc/steering_wheel_placeholder.pap` (CarProcAnimComponent, local Y, steer x 6). Old
  v_steering_wheel kept without mesh (horn context, driver IK). Blender export + reimport done 23:53 (0 errors, bone
  checked with xob_bones.py). Check: `-skztest=steer` shots SKZ_steer_*.bmp (wheel at 0/+1/-1). NOTE: with an EMPTY
  vehicle the BRDM-2 graph did not react to sim.SetSteering - if the proc anim does not react either, test with the
  driver seated/possessed (or ask the user to look in game).
- 7 Brake lights - DONE (SP): Light_Brake slots {51E210F3BEAB0401}/{51E210F3A1E9D264} LightPrefab "" ; steer test 23:44
  logged both "no light entity", PASS no brake lights.
- 8 Reload - NOT FIXED, cause not found yet. Facts (reload tests 23:41 on the 222, 23:48 on the vanilla BRDM-2):
  turret inventory manager holds the magazines (222: 18 items incl. 4 KPVT + 2 PKT; BRDM-2: 58 items);
  `TurretControllerComponent.DoReloadWeaponWith(mag)` reloads instantly on both (0 -> 50); `CharacterController
  .ReloadWeapon()` returns false on BOTH (so it is not the R-key path); `SelectWeapon(coax)` returned false on both.
  Next: the test now presses reload through the gunner's input context (`GetInputContext().SetReloadWeapon(1)` for 30
  frames) - run `reload` and `reloadbrdm`; if the BRDM-2 reloads and the 222 does not, compare turret settings
  (TurretReloadPosition 500 30, reload duration 15 s, MagazinePosition override `slot_magazine` on the KwK, coax root
  moved inside the turret). If neither reloads in the test, ask the user to try R on a vanilla BRDM-2 vs the 222.
- 9 No-zoom sight - FIX APPLIED, untested: turret sight SCR_SightsZoomFOVInfo base 1, max 2.61, step 1.6 (levels 1x
  default + 2.6x; the zoom keys only work with more than one level, and max 2.6 rounded to one level - sight test
  23:45 "zoom steps 1"). Check: `-skztest=sight` must PASS "sight has zoom steps", shots sight_ads_zoom_first (1x) and
  sight_ads_current (2.6x); show the 1x shot to the user.
- After 6-9 pass: user republishes (0.0.4) and checks on the DEV server (steering look while driving, R reload of both
  guns, 1x/2.6x zoom keys, no brake lights).

## Progress 2026-10-13 (resumed)
- Validate 11:50: 19 resources, 0 failures, no script errors.
- 7 brake lights: PASS again (no brake light entity).
- 9 sight: PASS "sight has zoom steps" (2 levels, opens at 1x; HUD shows 1.0x / 2.6x). At 1x the KwK barrel shows in
  the lower half of the view (like an open sight). Shots SKZ_sight_1_sight_ads_zoom_first.png (1x),
  SKZ_sight_2_sight_ads_current.png (2.6x). User to judge the 1x view.
- 6 steering: at rest the wheel now sits correctly in its plane (SKZ_steer_1_steer_0.png). The 11:51 run could not
  show turning (parked empty vehicle: physics asleep, wheels do not steer) - test changed to keep the physics awake and
  to log sk_steering_wheel + sim steering; rerun queued.
- 8 reload: the gunner's reload input (input context SetReloadWeapon, 30 frames) does nothing on the 222 AND on the
  vanilla BRDM-2 in the scripted test, direct DoReloadWeaponWith works on both -> a script cannot reproduce the R key.
  Needs the user in game: R in a vanilla BRDM-2 turret vs the 222 turret (DEV server or a local `-skztest=manual` session,
  BRDM-2 placed via Game Master). If R works in the BRDM-2 and not in the 222, compare: MagazinePosition override
  (`slot_magazine`), coax root inside the turret, LimitsVert -7..80 vs TurretReloadPosition 500 30.
- 6 steering: FIXED (SP) - steer rerun (physics kept awake): sk_steering_wheel keeps its column axis y(0 .50 -.87) and
  turns ~144 deg in its plane at full lock (sim steering +1 / -1); the old v_steering_wheel (no mesh) still gets the
  BRDM-2 pose. Direction = the vanilla M998 (same pap, same bone frame); final look on the server while driving.
- Ready for republish (0.0.4) with 6, 7, 9; 8 (reload) waits for the user's in-game R check (NEEDS_USER 1).
- 9 changed (user 2026-10-13): no 1x zoom step - an IRON SIGHT on top of the KwK instead, like the Integrity SPG-9
  (Tripod_6T2_SPG9: plain `SightsComponent` first, `SCR_2DSightsComponent` scopes after it; "change sights" =
  TurretComponent.SwitchNextSights). 222: rear aperture ring (R 1.1 cm) on a post over the breech (gun-local z -0.30)
  + front blade on the barrel (z +0.60), sight line 0.10 above the bore (front blade stays below the 2.6x scope view,
  scope camera 0.20 above the bore). Built in prep_222.py (`iron_sight_parts`, joined into SK222_Gun), preview renders
  `renders/iron_sight/` (blender/render_iron_sight.py). Turret: SightsComponent {534B000000000A01} camera 12 cm behind
  the ring, then the 4x20 scope fixed 2.6x. Iron zero ~100 m by geometry (bore zeroed to the scope at 150 m): ~4 cm low
  at 50 m, ~11 cm low at 300 m. Import + validate + `-skztest=sight` queued.
- 9 iron sight redesigned after the user's reference photos (2026-10-13): rear = M2-style AA ring (7 cm) with a cross on a
  post over the breech, front = post with protective ears (AR style) on a barrel clamp; post tip at the cross centre,
  line 0.10 above the bore. Iron sight camera 20 cm behind the ring. Scope camera raised to 0.22 (ears stay out of the
  2.6x view) -> zeroing recomputed: KwK 0.1291 0 0, coax 0.1608 -0.1226 0 (both still cross the scope line at 150 m).
  Iron sight: dead on at ~50 m, <= ~12 cm high out to 300 m (by geometry).
10. **More ammo in both guns** (user 2026-10-13, "max fun and chaos"): `SKZ_Box_KwK30_150rnd.et` (vanilla KPVT 50-rnd
   box, MaxAmmo 150) and `SKZ_Box_MG34_750rnd.et` (PKT 250-rnd box, MaxAmmo 750); both guns' MagazineTemplate and the
   trunk MultiSlots (4 + 2) use them -> 600 + 1500 spare rounds. Same magazine wells: vanilla boxes from resupply fit.
   Not in the faction ITEM catalogs (arsenals/ammo trucks hand out vanilla boxes). Test: `-skztest=sight` checks the
   loaded rounds (150 / 750).
- 9 in game 2026-10-13 19:59: iron sight works (camera behind the ring, FOV 51), boxes 150/750 PASS. Engine opens the
  scope first even with the inherited scope disabled and the iron sight listed first -> new script component
  `SKZ_TurretIronSightDefaultComponent` (Scripts/Game/SKZ/SKZ_TurretIronSightDefault.c, turret {534B000000000A20}) steps
  to the first non-2D sight once the turret's sights exist. User changes: rear cross removed (plain ring), sight 1 cm
  lower (line 0.09), front clamp on the measured barrel (r 0.025, a 3 mm gap before). Re-import + validate + sight test
  queued; check: "first turret sight is the iron sight" PASS, "change sights switches to the 4x20 scope" PASS.
- 9 DONE (SP) 2026-10-13 20:11: front sight only (user: rear ring removed), line 0.09 above the bore, clamp on the
  barrel. `-skztest=sight` 0 failures: first aim mode = iron sight (SightsComponent, FOV 51, camera 1.79 m), "change
  sights" -> 4x20 scope (FOV 10.96 = 2.6x), boxes 750 / 150. Cosmetic: the weapon HUD shows "2.6x" on the iron sight too.
- 10 DONE (SP): big boxes loaded (750 / 150). Ready for republish with 6, 7, 9, 10; 8 (reload) waits for the user.
11. **Steering wheel clips the hull at the top** (user screenshot 2026-10-13). `blender/steer_clearance.py`: rim top was
   1.0 cm INSIDE the glacis at 12 o'clock (the old prep log measured only the wheel centre). Fix: rim radius 0.17 ->
   0.15, wheel 2 cm lower (STEER_FROM_DRIVER z 0.44) -> +2.1 cm gap all round (checked on the exported model). Hull +
   wheel reimport queued; check: steer shots.
12. **Guns must aim lower** (user screenshot 2026-10-13, red line = hull roof edge in front of the turret). Elevation
   limit -7 -> -12 deg (barrel clears the 1.53 m roof 0.6 m ahead of the trunnion to ~-13 deg). Test: `-skztest=sight`
   now aims fully down and logs pitch + muzzle height, shots gun_lowest_side / gun_lowest_gunner_view.
13. **Driver shot through the armour plate** (user 2026-10-13). Cause: the hull collision pieces (UCX_VS_Body_front/
   mid/rear) and the turret walls used `metal_5mm` - generic thin metal, rifle rounds go through; the vanilla BRDM-2
   uses `Armor/armor_7mm`/`armor_10mm` game materials. Fix (prep_222.py GM): front block `armor_14mm_clamp`
   {436E9BE1E8BD1D53}, mid/rear blocks + turret walls `armor_9mm` {B056B5F091DBF687} (real 222: 14.5 mm front, 8 mm
   sides/turret). Also: turret wall sector 2 (rear right) had NO collider (5 coplanar vertices) - every sector now gets
   a 3 cm slab (inward copies of its points). Test `-skztest=armor`: rays from 10 m in 8 directions to the driver's head/
   chest and the gunner's head log the first collider + material and FAIL if a crew body is hit first. Final check:
   user fire test on the server (penetration also depends on the round).
   **Armour level (user 2026-10-13: better than real, AK must not get through, not stop everything):** vanilla bullet
   PenetrationDepth (mm armour steel at PenetrationSpeed): 7.62x39 2-5.4, 5.45x39 3.6 / AP 5 / AP 7N39 9, 5.56 3-4 /
   AP M995 12, 7.62x51 2.8-9.5 / AP M61 10, 7.62x54R 2.4-3.7 / AP 10, 12.7x99 8 / AP 19, 12.7x108 15-21, 14.5x114 20.
   -> front `armor_20mm` {33CE4B76B338E44F}, sides/rear/turret `armor_14mm_clamp` {436E9BE1E8BD1D53}. Re-export +
   reimport after the running test batch.
- 11-13 DONE (SP) 2026-10-13 23:30: hull + turret reimported (cross-section UCX pieces, 8 turret slabs), validate 0
  errors. `-skztest=armor` 0 failures: every ray from 8 directions (+ 2 steep ones) to driver head/chest and gunner
  chest hits UCX_VS_Body_front/mid/rear (or a wheel) first; gunner head exposed over the open top by design. Wheel gap
  +2.1 cm (offline, exported model); depression -11.87 deg on both guns (`-skztest=sight`). Ready for republish 0.0.4.
14. **Interior green** (user 2026-10-14: German WW2 green instead of the cream). `SK222_Interior.emat` (template + addon):
   RAL 6003 Olivgruen, Color 0.085 0.095 0.055 (linear) + vanilla MetalPaint_Mate NMO, no BCR (Color does not tint a BCR).
   Material only, no reimport. DONE (SP): drivereye shots (shots/interior_green_*.png).
15. **Driver's helmet sticks out of the roof** (DEV screenshot 2026-10-14). Measured in game (`-skztest=drivereye` logs
   the top of each piece of the driver's gear): PASGT helmet top 1.614 m, roof underside 1.523. Seat leaned back 13 deg
   (`Angles 13 0 0`, positive = lean back), 9 cm lower, 13 cm forward (gen `DRIVER_LEAN/DROP2/FWD`): helmet top 1.520,
   feet above the floor, eye 1.285. Visor opening 0.15 -> 0.24 m tall (extended down), wheel 2 cm lower. DONE (SP).
   Note: the default view now looks ~14 deg up (the in-vehicle camera follows the lean); the road shows in the lower
   part of the slot - look down with the mouse. User 2026-10-15: OK to drive with.
16. **Driver's visor slot stopped bullets** (user 2026-10-14). The convex hull pieces filled the opening; the front/mid
   pieces are now cut into below/above/left/right of the slot from the opening back to behind the driver's face.
   `-skztest=armor`: driver's head reachable straight from the front (level and from above) through the slot, covered
   from every other direction; 0 failures. Side effects fixed on the way: hull pieces lost corners at the cuts and were
   over-simplified (prep `hull()` now drops single sliver vertices instead of growing a grid), turret wall slabs had a
   gap low on the left/right (sector overlap 0.15 -> 0.35 rad), and in game a 62-vertex hull piece lost its top half
   (gunner open from the side) - max 32 vertices per hull. DONE (SP).
- 8 reload: RESOLVED - user 2026-10-13: "both guns now reload when I test in game" (after the turret/sight/ammo-box
  changes; no separate reload fix was made, so the exact cause stays unknown).
