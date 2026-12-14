# Bunkern Drive-By - dev tools

Own drive-by mod (passengers shoot their handheld weapons from vehicle seats), started 2026-10-14 after the recon of
Holows_Drive by (broken: 3 fatal bugs) and SHS Fly_Drive-by (EULA forbids unpacking; stuck/floating bugs).

- Project: `..\addons\BunkernDriveBy` (ID BunkernDriveBy, GUID AA9C9CE08E7895CD), class prefix `DBY_`, test flag `-dbytest`.
- Requirements: `REQUIREMENTS.md` (items marked DECIDE wait for the user).
- Prototype: `Scripts/Game/DBY/DBY_SeatedFire.c` (modded SCR_CharacterControllerComponent, feeds raise/ADS/trigger/throw
  every frame while the character stays seated) + `DBY_AutoTest.c` (rifle, RPG with a soldier in the backblast,
  release + get out, grenade).

## Prototype results (2026-10-14, single-player, Arland runway, vanilla M151A2, USSR AT soldier in the rear cargo seat)

Run 1 (`-dbytest`) and run 2 (`-dbytest=equip`): **a seated passenger cannot hold a handheld weapon.** In the vehicle
command the engine holsters it (current weapon = none, no muzzle) and refuses every equip path:
`CharacterControllerComponent.SelectWeapon`, `BaseWeaponManagerComponent.SelectWeapon`, `TryEquipRightHandItem`
(all return false, also with `SetDisableWeaponControls(false)`). Raise/ADS/trigger/throw flags are accepted but
act on nothing; `SetAimingAngles` changes the input context but not the aiming component. No rifle shot, no RPG,
no grenade. So the "stay in the seat" approach (Holows) cannot work with the vanilla engine.
What did work: release + `GetOutVehicle` -> out, standing on the ground, no parent (no stuck state).
Next candidate: a firing position OUTSIDE the compartment (on-foot character carried by the vehicle) - needs a
probe of how a standing character stays with a moving vehicle (physics vs hierarchy) and a server-owned state.

## Firing-position probe (`-dbytest=firing`), run 3 (2026-10-15)

M151A2 with no driver (scripted inputs: 8 s straight to 40 km/h, 6 s slalom at 30, brake), shooter leaves the rear
seat by vanilla `GetOutVehicle_NoDoor` to the seat's passenger point (standing on the seat):
- **Out of the seat a weapon works**: rifle selected, raised, visible, canFire 1, aim override turns the aim (on foot
  `SetAimingAngles` works). Scripted trigger did not fire: weapon safety - vanilla scripted firing calls
  `SetSafety(false, false)` first (CharacterCinematicTrack); fixed in DBY_SetFire.
- **A, standing (physics only): characters do NOT ride along.** At 20 km/h the jeep drove out from under him in
  0.75 s; he stood on the runway, 142 m behind at the end. No moving-platform support for ChimeraCharacter (the
  engine's "maintain ground velocity" is only in GameLib's CharacterMovementComponent, unused by soldiers).
- **B, attached (hierarchy child, AUTO_TRANSFORM|RECALC_LOCAL_TRANSFORM): the character controller sits in the
  FALLING state the whole time (and SWIMMING at times)**, canFireWeapon 0, and the weapon was gone by the time of the
  moving shot - i.e. attaching an on-foot character produces exactly the SHS "swimming" picture by itself.
  (Position logging was wrong in run 3: `GetOrigin()` of an attached entity is parent-relative - use GetWorldTransform.)
- **C1 swimming state** (attached, not seated): detected; recovery = RemoveChild + Teleport to the ground beside
  the vehicle -> still "falling" 2 s later, but the normal animated get-in AND the normal get-out then worked. PASS.
- **C2 stuck state** (passenger point `DetachEntity` while seated): compartment still says occupant + inVehicle, no
  parent. Normal get-out, no-door get-out, KickFromVehicle all returned "requested" but did nothing; ForceToGround
  moved him to the ground but he stayed registered in the seat; get-in refused. **Not recoverable with vanilla exits.**
- **Deleting the vehicle while a player is in that stuck state: vanilla `SCR_InteractionHandlerComponent.HandleVehicle`
  NULL-pointer VM exceptions and a ~49 s freeze.** The watchdog must never let a vehicle be deleted with a half-state
  occupant.

## Firing-position probe, run 4 (2026-10-15 01:46) - testing stopped by the user afterwards

- **Carry by `SetWorldTransform` every frame does not work**: log samples alternate between "at the spot" and "on the
  runway behind" - the character controller puts him back at his simulated position every frame. Next to try:
  `Teleport` per frame (resets the controller), or a way to keep an attached character out of the falling state.
- **Attached (B) again: FALLING all the time, canFireWeapon 0, no current weapon later** (confirmed). Note: positions
  logged for B are still wrong (offset uses the vehicle-local origin); use WorldPos for B too.
- **Scripted fire does not work on the possessed (player-controlled) shooter**, even with `SetSafety(false,false)`:
  ammo 30 -> 30 standing, raised, canFire 1. Players fire with their own input, so this only affects tests: next time
  use an AI-controlled (not possessed) shooter like the cinematics do, or inject the input.
- **C1 swimming recovery works (2 of 2 runs):** RemoveChild + Teleport beside the vehicle, then normal animated get-in
  and normal get-out both work (a "falling" flag lingers ~2 s after the teleport).
- **C2 stuck recovery WORKS by repair:** re-attach the character to the seat's passenger point
  (`GetPassengerPointInfo().AttachEntity(character)`), then the NORMAL get-out works (seat occupant cleared, character
  on the ground). The vanilla forced exits alone (no-door, KickFromVehicle) never worked (run 3).
  The final "get in + normal get-out again" check did not run (harness bug: step key "c2_in" used twice - fixed).

## Carry probe (`-dbytest=carry`), run 5 (2026-10-15 12:37)

- **V1 standing + per-frame `Teleport` carry: stays on the jeep** (max 0.59 m from the spot, mostly a vertical bob of
  0.1-0.4 m) at 40 km/h and through the slalom; screenshots show him standing on the rear seat with the rifle up.
  Controller reports FALLING while moving (canFireWeapon 0 then).
- **V2 attach + gravity off, V3 attach + fall->move command: the character is NOT on the jeep at all** - script and FP
  cameras showed open sea. Attaching a walking character puts him near the world origin (his world position is used as
  the local offset), which also explains runs 3-4 (B "falling/swimming", GM move "4365 m"). `EnableGravity(false)` on
  the character returned false. V3 also lost the weapon. Attach is out.
- Nothing fired in any variant: the HUD shows "Disable safety"; `SetSafety(false,false)` did not take. Run 6 logs the
  fire mode and falls back to `SetFireMode(<first non-safety>)`.
- Final normal get-out after all variants: PASS.

## Runs 6-7 (2026-10-15 12:42 / 12:45)

- Run 6 (`carry2`): Teleport carry keeps him on the jeep (max 0.27-0.54 m), but nothing fires: canFireWeapon 0 and the
  weapon falls back to Safety. Velocity matching (W2) and controller fire (W3) changed nothing.
- Run 7 (`fire`, isolation): **standing on the parked jeep WITHOUT carry, the player fire input fires (30 -> 20)**;
  with the per-frame Teleport carry canFireWeapon = 0 -> **Teleport blocks firing**. The safety/fire-mode switch is
  not instant (SetSafety/SetFireMode return true, the mode changes ~0.5-1 s later), which spoiled the runway trials.
- Run 8 (`carry3`): X1 Teleport + SetWeaponNoFireTime(0), X2 SetMovementDirWorld correction (no teleport),
  X3 Teleport only beyond 15 cm drift.

## Run 8 (`carry3`) and the engine's native character linking (2026-10-15)

- Run 8: test bug - `SetSafety(false,false)` called while the weapon was already on Auto switched it TO Safety, so no
  variant could fire (fixed: only switch when the mode is Safety). Still learned: X2 `SetMovementDirWorld` does not
  carry (left behind); X1 Teleport + `SetWeaponNoFireTime(0)` still canFireWeapon 0 (the per-frame Teleport itself
  blocks firing); X3 Teleport only beyond 15 cm carries (max 0.64 m) and parked canFireWeapon was 1.
- **Found: native character linking (riding on vehicles).** `SCR_CharacterAnimationComponent` on `Character_Base.et`
  holds `LinkingObjects` (prefab + collider name -> `LinkingConfig`; vanilla: M923A1 and Ural cargo beds, open M998),
  `LinkingDefault`, `"Forbidden linking"` and the attribute `"Automatic linking"`. `LinkingConfig`
  (`Configs/CharacterLinking/TruckCargo.conf`) = max vehicle speed / accelerations / tilt per stance before unlinking,
  with `UnlinkingAction` (eject, ragdoll, up-speed). Script reads it via `BaseAnimPhysComponent.PhysicsIsLinked()` /
  `GetLinkedEntity()`; unlinking is replicated by the engine (`RPC_Unlink_S/BC`). There is no script "link" call.
- Run 9 (`link`): test shooter `Prefabs/Test/DBY_TestShooter_AT.et` = vanilla USSR AT + `"Automatic linking" 1` +
  LinkingDefault limits 120 km/h / 15 m/s2; stands on the M151A2 rear seat with NO script carry; 3 repeats.

- **Run 9 RESULT: the soldier rides on the M151A2 with NO script carry** (3 of 3 repeats, linked = true the whole
  time, max 0.16-0.18 m from his spot, never falling, canFireWeapon 1) through 40 km/h, slalom and hard braking -
  screenshots: standing on the rear seat, rifle in hands, also off the runway onto grass. `"Automatic linking"` is
  NOT a prefab attribute ("Unknown keyword" - probably a diag-menu switch); linking happens by default and only
  `LinkingDefault` limits mattered: vanilla 30 km/h / 3 m/s2 horizontal dropped him in runs 3-4, ours (120 km/h,
  15 m/s2) kept him. -> **method found: the engine's own linking + a raised LinkingDefault on the character.**
- Run 10 (`link` again, safety helper fixed): linking again 3/3 (L3 one hop to 0.63 m at 40 km/h). Still no shot
  with mode Auto + canFireWeapon 1 -> test fire route problem (run 7 F4 fired with SetSafety right before the input).
- Run 11 (`linkfire`): linked on the parked jeep, fire routes G1 input / G2 SetSafety(false,false)+input /
  G3 SetSafety(false,true)+input / G4 controller fire.

- **Run 11 RESULT: firing while linked works** - G3 (SetSafety(false, **true**) then the player's fire input) 30 -> 20,
  G4 (controller fire) 20 -> 9. G1 (input only, mode Auto) and G2 (SetSafety(false,false) on Auto -> switched it TO
  Safety) did not fire: an "automatic" safety stays on until SetSafety(false, true). Normal get-out afterwards: PASS.

## Run 12 (`link2`, 2026-10-15 14:31): vanilla soldier + our Character_Base riding limits (truck-bed values)

- `Prefabs/Characters/Core/Character_Base.et` (vanilla GUID 37578B1666981FCE, diff: only `LinkingDefault`) validates
  and works: a PLAIN vanilla soldier rides the M151A2 standing (P1, max 0.17 m) and crouched on the seat cushion
  (P2, max 0.19 m), never falling. Other mods' Character_Base overrides (Polar Dagor, STAR266, H-47) only add
  `LinkingObjects` for their own vehicles - no conflict.
- Parked fire works in all three (8 rounds each) with SetSafety(false, true) + fire input. Fire while driving did not
  fire - the second SetSafety(false, true) most likely toggles the automatic safety back on (test-route issue; call it
  only once).
- Poses (screenshots `old_runs/2026-10-15_run12_pose`): P1 standing on the cushion = clearly standing up; **P2 crouched
  on the cushion = kneeling on the seat, much lower**; P3 "floor in front of the seat": the 0.35 m forward trace started
  inside the front seat back, he spawned over it and was thrown off at 16 km/h (ragdoll, landed alive) - not generic.

## v0.1 - the real mod flow (2026-10-16), `-dbytest=real`

Files: `Scripts/Game/DBY/DBY_DriveBy.c` (server state + RPCs on the modded SCR_CharacterControllerComponent, watchdog
`DBY_Manager`, local input in the modded SCR_PlayerController), `Configs/System/chimeraInputCommon.conf` (DBY_Toggle =
U / D-pad down; DBY_SeatContext + DBY_FiringContext, priority 70; the firing context also references vanilla GetOut),
`Prefabs/Characters/Core/Character_Base.et` (riding limits). Design: DESIGN.md.

Run 13 (00:32): U in the rear seat -> GOING_OUT -> FIRING, crouched, seat reserved, linked, rides the drive (max 0.19 m);
U again -> back in HIS seat, NONE, reservation released; U + vanilla get-out key -> back to the seat + normal get-out,
standing beside the jeep, reservation released; GM-style move 6 m -> watchdog "too far from his seat" -> NONE, seat
released. Not passed: firing (test fire helper - weapon safety state; made adaptive), and after the GM move he was
still "falling" 2.5 s later so an immediate get-in was refused (run 14 measures how long that lasts).

Runs 14-15 (`real`): all flow checks PASS again; after the GM-style move he stands up after 3.25 s (the riding config's
ragdoll on unlink), then normal get-in + get-out PASS. Scripted shots failed - test artifacts (see below).
Runs 16-17 (`movefire`, 2026-10-16): crouched on the seat cushion, linked: **parked 30 -> 22 and WHILE DRIVING at
40 km/h 22 -> 14** (0 failures in run 17). The moving burst had failed only because the harness's follow camera (script
camera) was active - injected player inputs need the player camera. SetSafety(false, true) once.
**v0.1 status: core flow complete and passing in single-player** (toggle, crouched riding, firing parked + moving,
back to seat, get-out key, watchdog after GM move). Not in v0.1: see DESIGN.md "Not in v0.1".

## Sedan (S105) results, 2026-10-17 - runs 20-22 (`sedan`, `sedancol`, `sedanpose`)
- Run 20 (real flow): U in the rear seat -> he ends up KNEELING ON THE ROOF (0.97 m above the seat point), linked,
  fires parked (30 -> 18), rides 40 km/h + slalom, thrown off when braking hard (riding-limit ragdoll), watchdog clean.
  Screenshots `old_runs/2026-10-17_run20_sedan`.
- Run 21: layers. Character collision shape = `DefaultShapeLayer 0x80000` = CharCollide (body mask 540672 =
  CharCollide + FireGeometry); S105 geoms: VehicleComplex (2), VehicleSimple (2), FireGeometry, FireGeo+ViewGeo, bit 27.
  `Physics.SetInteractionLayer` on the character changes nothing about the controller's collisions (layer table is
  project config). Teleporting him 0.25 m into the cushion -> pushed out sideways onto the ground.
- Run 22: forcing `PhysicsSetStance(6)` every frame on a standing soldier -> ragdoll/limp across the car, fell out
  under it. Do not force collider stances.
- **Cause: the sedan's collision hull is SOLID (no hollow cabin for physics)** - any spot inside the cabin is resolved
  by pushing him out, upward onto the roof. Open vehicles (M151) have no hull over the seats.
- User 2026-10-17: **roof is NOT acceptable** - find a better solution.
- Run 23 (`sedanhull`): S105 geoms: 4 = VehicleComplex lower body (y 0.29-0.99), 10 = VehicleComplex cabin + roof
  (0.92-1.50), 11/12 = VehicleSimple upper/lower, the rest FireGeometry / FireGeo+ViewGeo / bit 27 (wheels area).
  **Characters collide only with the VehicleComplex pieces** (with them removed he fell through the whole car to the
  ground; VehicleSimple did not stop him). `AddGeom` box at the seat did NOT hold him (returned 24 = an existing index,
  geom count stayed 25 - probably failed / needs UpdateGeometries) - and HullRestore then zeroed the ORIGINAL geom 24
  of that test car (test-only damage; fix: check GetNumGeoms before/after AddGeom).
- Run 24 (`sedanbox`): `Physics.AddGeom` on the car: returned 24, count stayed 25, `GetGeom` found the name at 27 -
  the box exists by name but never collides (he fell through to the ground). `Physics.CreateStatic` on a bare
  GenericEntity failed. Do not use runtime AddGeom for character floors.
- **Run 25 (`sedanplate`) - WORKS IN PRINCIPLE:** a vanilla prop with a real collider (`StablePlate_01`, static
  rigid body, layer 10519296) spawned under the seat (top at vehicle-local 0.30) and attached with
  `AddChild(.., AUTO_TRANSFORM | RECALC_LOCAL_TRANSFORM | MERGE_PHYSICS)` + the car's VehicleComplex pieces off ->
  he kneels INSIDE the cabin (feet at 0.21), crouched, linked, FIRING, rides 40 km/h + slalom within 0.33 m; head at
  the window line (helmet just at the roof). Screenshots `old_runs/2026-10-17_run25_sedanplate`. Not yet: firing
  (canFireWeapon flickers 0 - rifle at the window sill inside the door geometry -> kneel ~0.15-0.2 m higher), thrown
  out on hard braking (truck-bed limits), outer rough walls (car body passable for others), an invisible collider
  asset, generic sizing for any car, MP sync of the hull change.
- Suggested next (to the user 2026-10-17): kneel IN the footwell (legs clipping into the seat, head inside the cabin,
  rifle at window height) = temporarily remove VehicleComplex from that car's hull pieces + a separate invisible
  platform at floor height for him to kneel on (joint-welded to the car or a proper geom), only when the seat point is
  inside a VehicleComplex hull (open vehicles unchanged).
- Options for the user (asked 2026-10-17): A = accept roof kneeling for roofed cars (works now); B = engineering try:
  an invisible platform entity attached at seat height + temporarily make that car's body hull non-solid for
  characters while someone is in drive-by (other soldiers could walk into that car meanwhile; uncertain, several runs).

## Cabin mode for roofed cars - BUILT 2026-10-17 (runs 26-40), `Scripts/Game/DBY/DBY_Cabin.c`
User: "approach sounds good, build it out". Final runs: **sedan 0 failures (run 41), M151 0 failures (run 40)**.
Review sheet: `review/2026-10-17_sedan_cabin_kneel.jpg`.
- **Roof check** (server, at U): trace DOWN from seat point + 2.2 m to + 0.75 m, all layers, crew filtered out.
  Lessons: a ray starting inside a convex hull piece does not hit it (upward trace from inside the cabin = no hit);
  `CharCollide` / vehicle-layer masks missed the S105 roof, `LayerMask = -1` hits; seated soldiers are children of
  the vehicle, so their helmets counted as "roof" (open M151 went into cabin mode, run 36) -> `NotCrew` filter; the
  M151 seat back sits ~0.5 m above the seat point -> only hits 0.75 m and higher count (S105 roof: 0.96 m).
- **Cabin ON** (server + broadcast `DBY_RpcDo_Cabin` to every client): VehicleComplex bits off on the car's hull
  pieces, hidden `DBY_ColliderTile` (StablePlate_01 collider, merged into the car physics) as a kneel floor per
  passenger at seat - 0.40 m (`FLOOR_BELOW_SEAT`; 0.15 put his eye above the roof line, run 26) and 0.15 m forward
  (`KNEEL_FORWARD`, user 2026-10-17: "too far back"), plus low walls around the cabin. Last passenger out restores it.
- **Weapon obstruction off** while in cabin mode (`DBY_Obstruction.c`, modded `SCR_CharacterCommandHandlerComponent.
  HandleWeaponObstruction`): the engine test saw the car interior and kept `GetCanFireWeapon()` false (run 27).
  Run 28+: fires parked AND at 40 km/h out of the right window (muzzle 0.81 m out to the side, trace clear).
- **Cabin riding limits**: Character_Base `LinkingObjects` entry for prefab `Vehicle_Base.et` + collider
  `UBX_StablePlate_01` (the tile's character collider, run 31) -> `Configs/VehicleLinking/DBY_CabinLink.conf`
  (200 km/h, 1.8 g horizontal, 50 deg; raised to 2.5 g / up 40 / down 30 / 60 deg after sedan run 49 was unlinked at
  the hard brake once - runs 50-51 sedan 0 failures). Truck-bed limits threw him around the cabin at the test's hard brake (~1.5 g);
  with the cabin conf he stays linked (run 33). Prefab match works through inheritance (S105 matched Vehicle_Base).
  `LinkingConfig` in a LinkingColliderConfig must be a .conf resource - inline gave "Unknown resource type" per spawn.
- Fail-safe: unlinked > 1.5 s inside the cabin -> back to his seat (not "end", which would restore the solid hull
  around him); if the seat get-in fails it ends on foot as before.
- Seen in the slalom shot: bullet holes in the car's own pillar - the test holds a world-fixed aim while the car
  turns. Own-vehicle damage happens naturally (config switch still to do).
- Not yet: MP/JIP sync of cabin state for players who stream in later; walls only roughly sized from seat points;
  helicopters/boats with roofs untested.

## v0.2 build-out 2026-10-17 (after the cabin mode) - runs 42-49
- **D-pad split (req 17a):** `DBY_Toggle` = U only (consuming contexts, beats GroupAcceptInvite); `DBY_TogglePad` =
  D-pad down `InputFilterSingleClick` (ClickDuration 200) in `DBY_PadContext` (Flags 0x2 = shares the button) -
  vanilla double tap = compass and hold = binoculars stay bound (`-dbytest=bind`: all 3 on pad_down, 0 failures).
  `InputBinding.GetPresets` crashes the game (access violation) - the test uses known preset names.
- **Real keys (`-dbytest=keys`): 0 failures** once `tools/send_keys_on_marker.ps1` sends scan-code taps
  (`keybd_event` + KEYEVENTF_SCANCODE after AppActivate). WScript `SendKeys` never reached the game's input.
  U -> FIRING, U -> seat, U -> FIRING, X -> seat + normal get-out; GroupAcceptInvite never fired.
- **Server settings** `DBY_Settings.c`: `$profile:BunkernDriveBy.json` (written with defaults/new keys on every load,
  server only). Weapon categories (pistol / rifle & equivalent / launcher / throwable, `WeaponBit` from EWeaponType),
  vehicle types (GM labels TRAIT_ARMOR / VEHICLE_HELICOPTER / VEHICLE_AIRPLANE, HelicopterControllerComponent,
  boats = any component class named *Boat*), `AllowArmoured` false, damage rules, `AccuracyPenalty`. The server
  refuses U with a hint (vehicle type off, no allowed weapon carried) and sends the owner the rules
  (`DBY_RpcDo_Rules`); the owner holsters a disallowed weapon type while kneeling.
- **Damage rules** `DBY_Damage.c`: `HijackDamageHandling` on SCR_DamageManagerComponent + SCR_CharacterDamageManager
  (the character override does not call super). `-dbytest=rules` 0 failures: refusals work; with both rules OFF a
  burst into the front passenger/car had 24 hit events discarded, with them ON 0. Finding: the 5.45 hits from the rear
  seat arrive as KINETIC events on the CAR (~7-10 each, under its threshold) - neither car nor seated passenger lost
  health even in vanilla; friendly fire on crew is therefore only proven through the filter's count, not by health.
- **Movement sway** `DBY_Sway.c` (owner, `OnPrepareControls`, through `SetAimChange` = the player can fight it):
  `-dbytest=sway` (player camera all the time - a script camera pauses the character's input processing, which froze
  the value in the camera runs): straight 40 km/h ~0.1, accelerating ~0.5, hard slalom up to 2.0, brake ~1.4;
  capped at 1.5 x 1.2 deg x AccuracyPenalty. Tuning by feel on the DEV server.
- **No bipod in vehicles (req 26):** `HandleWeaponDeployment` skipped while in drive-by (`DBY_Obstruction.c`).
- Cabin fail-safe extended (run 49: unlinked at the brake, the back-to-seat get-in was refused while ragdolling and
  timed out): GOING_BACK in cabin mode re-sends the get-in every 1 s for up to 8 s, then `DBY_RpcDo_Teleport` puts
  him on the ground beside the car BEFORE the solid hull returns. Not exercised yet (runs 50-52 had no unlink).
- Final regression 2026-10-17 07:04: sedan x2 + M151 0 failures; bind, keys, rules, sway 0 failures earlier.
- Still open: Settings > Controls entry, RPG backblast / grenades, helicopters/boats in game, JIP cabin sync.

## RPG + grenades (requirements 7 + 8), 2026-10-17 - `-dbytest=rpg` (M151) / `rpgsedan` (S105) / `gren2`, `gren3`
- **Open car (M151): 0 failures.** U -> kneel, RPG-7 selected (loaded), raised, fired out of the right side
  (rockets 1 -> 0); a soldier 4 m behind the launcher took vanilla backblast damage (7155 -> 7133, small); still
  FIRING afterwards; RGD-5 in hand, thrown with the real input (hold `CharacterThrowGrenade`, release) - it flew
  24 m out of the car and nobody in the car was hurt; U back to the seat, normal get-out.
- **Sedan (cabin mode):** RPG fires out of the window (rocket clear, muzzle trace clear); the backblast hits the car's
  own body behind him (car 6580 -> 6480) instead of the soldier behind the car. **The grenade never leaves the car:**
  released at vehicle-local x 0.30 (inside the cabin; M151 release x 1.14) it stops at once and drops onto the cabin
  floor - the shooter dies, the front passenger is hurt. Grenade layer 20480 = FireGeometry | CharNoCollide: the car's
  fire geometry (doors incl. glass `UTM_FW_Door_*`, body trimeshes `UTM_FW_Body_02/03`) is a wall for it. Bullets and
  rockets get through, a grenade does not. Switching off the door's FireGeometry (gren2) and also the upper
  VehicleSimple hull (`UCX_VS_Hull`, gren2/gren3) changed nothing - the body trimeshes remain.
- S105 colliders (with cabin mode on): `UCX_VC_Hull1/2` layer 0 (VehicleComplex removed = characters only), car-vs-world
  stays on `UCX_VS_Hull` (upper) + `UCX_VS_hull_slipp` (lower), VehicleSimple 16777216; fire geometry `UTM_FW_*`
  49152; wheels 134217728; mechanical parts `UBX/UCX/UCL_FG_*` 16384.
- **User 2026-10-17: "Block it for now, might change in the future"** -> `DBY_Sway.c` `DBY_BlockCabinThrow` (owner,
  every frame while kneeling in a roofed car with a grenade in hand): throw input suppressed (`SetThrow(false)`), switch
  to another allowed weapon (else holster) retried every 0.25 s - a switch is refused while the grenade is still being
  drawn (~1.3 s), accepted ~2.1 s, out of the hand ~3 s after the select; hint at most every 3 s. Tests 2026-10-17
  09:13: `rpgsedan` 0 failures (a real throw attempt during the draw threw nothing, nobody hurt), `rpg` (M151) 0
  failures (grenade still thrown 24 m). Possible later: (c) let the thrown grenade pass through its own car briefly.

## Late joiners, UH-1H, controls menu - 2026-10-17 afternoon (all single-player, 0 failures)
- **Cabin state for late joiners / streaming** (`DBY_CabinSync.c`): own `DBY_CabinStateComponent` (ScriptComponent)
  added to every character through the `Character_Base.et` override; the server records the cabin vehicle + seat on
  the passenger, `RplSave/RplLoad` hand it to clients that receive the character later (join in progress, streamed
  in). Clients keep a list of wanted cabins (also fed by the live broadcast) and a 1 s tick applies them when the
  vehicle is there and removes them when the passenger is gone - also covers a vehicle that streams out and in.
  `-dbytest=sync` 0 failures (the late-client path simulated on a second sedan: applied, removed, hull restored;
  server record set and cleared). Not provable in SP: the real RplLoad on a joining client (DEV check 13).
  Seat ids (`GetCompartmentMgrID`) are per vehicle instance.
- Tile physics: a static tile merged into the car logs "Trying to merge non-dynamic physics" once per tile at every
  cabin start (11 lines) but WORKS. Making the tile dynamic (Mass 0.1, Static 0) removed the errors and BROKE riding
  (sedan passenger unlinked at 35 km/h and died, heli passenger fell at lift-off) - reverted, errors accepted.
- **UH-1H (`-dbytest=heli`, vanilla UH1H.et): 0 failures.** The cargo seat is roofed (doors closed in the vanilla
  prefab) -> cabin mode: kneels inside, fires parked and while flying (130 km/h, turning, 19 -> 1 rounds), rides a
  scripted flight (lift-off, 134 km/h, 86 deg turn, slow down, descent, landing; ramped 4 m/s2 / 3 m/s2) within
  1.8 cm, U back to the seat, normal get-out. Sway in flight ~0.3, turn/braking 0.7-1.0. An instant velocity step in
  the test (0 -> 6 m/s in one frame) unlinked him - real flying never does that. Cabin speed limit raised to 400 km/h.
- **Settings > Controls**: `Configs/System/keyBindingMenu.conf` override (vanilla GUID 4EE7794C9A3F11EF, diff like
  AVTK/C182/PFC): category "Drive-By", entry "Drive-by on/off" = `DBY_Toggle` (keyboard) / `DBY_TogglePad` (gamepad).
  `-dbytest=menu`: loads after the 9 vanilla categories, 0 failures.

## PAUSED 2026-10-18 ("Stop work for now") - resume here
Two user reports, both FIXED IN CODE BUT NOT YET COMPILED OR TESTED:
1. "Jumping off a vehicle now makes you trip and fall over, seems like it's all vehicles" - cause: our
   `Character_Base.et` LinkingDefault copied the truck-bed unlink reactions (ragdoll on every limit); vanilla's default
   has no ragdoll (UpSpeed 1 only; extracted to `vanilla_linking/`). Fix: vertical acceleration (jump/land) reactions
   back to vanilla (UpSpeed 1, RagdollWhenUnlinking 0); horizontal acceleration, speed and tilt keep the truck-bed
   ragdoll (crashes still throw people off, user 2026-10-16).
2. "Moving/walking while being in drive by mode causes issues" - fix: `Scripts/Game/DBY/DBY_MoveLock.c` drops walking,
   jumping and stance changes on the owner while in the firing position (OnPrepareControls + OnApplyControls) and keeps
   him crouched.
Next: compile (wb.ps1), then `-dbytest=walkfire` (hold forward/strafe/jump/stand/prone while kneeling -> stays at his
spot, FIRING, crouched), `-dbytest=jumpoff` (soldier standing on the parked/moving M151, NOT drive-by, jumps off -> no
ragdoll parked), then `real` + `sedan` regression. Also open: the scripted friendly-fire aim in `rules` (2 failures).

## Friendly fire, proven by hand (2026-10-17 evening)
The scripted rules test never hit the seated front passenger: aimed "forward 25 deg down" the bullets passed ~1 cm
past him (user watched), aimed at his chest they hit the M151 seat back, and the user saw the scripted aim go to the
ground on both sides. `-dbytest=manual` (M151) / `manualsedan` (S105): the user plays (U, aim, shoot), the harness only
logs damage events and health. **Manual run: 43 KINETIC hits on the front passenger by the drive-by shooter, none
filtered (default rules), passenger 7155 -> 6855.** So friendly fire works; only the scripted aim at a close target
was wrong (open: why `AimAt` mis-aims - the rules test still shows 2 failures for the friendly-fire hit).

## Helicopters disabled by default (user 2026-10-17 evening)
"Helicopter hitbox does not match the visual model, disable helicopters by default in the config. Make a comment in
the config file that vanilla helicopters don't work." -> `DBY_Settings.AllowHelicopters = false`; the JSON gets a
`Note_Helicopters` string (JSON has no comments; the key is never read). The heli test checks the default and the
refusal, then enables helicopters for itself. User: skip the helicopter tests for now (heli/helidoor not rerun).
Note: an existing settings file keeps its old value - admins who already have the file must set it themselves.

## Grenades in roofed vehicles, final rule so far (2026-10-17 afternoon)
- User: "Block it for now" (sedan), then "Vanilla, but the players can open the doors" (UH-1H). Built: a throw only
  happens when, from his eye along his aim, nothing of his own vehicle is within 2 m (`DBY_ThrowPathClear`). Blocked =
  input context `DBY_NoThrowContext` swallows mouse button 0 / right trigger (owner input, never reaches the server) +
  `HandleThrowing` skipped. He may keep the grenade in his hand; hint "No room to throw here - aim out of an open door
  or window." Earlier variants: weapon switch-away (works, ~3 s), cancelling a pressed throw (BAD: pin already pulled,
  the grenade went off in his hand - heli run 6). Tests use the REAL left mouse button (`send_keys_on_marker.ps1`
  markers `mousedown`/`mouseup`; injected actions bypass input contexts).
- Results (real mouse): sedan - held back (side glass 0.26-0.38 m), nobody hurt, 0 failures; UH-1H doors closed -
  held back (door glass 0.8 m), nobody hurt, 0 failures; M151 - thrown 24 m, 0 failures.
- **UH-1H door open (`helidoor`, doors 2+3 opened through the vanilla `SCR_OpenVehicleDoorUserAction`; script
  `CompartmentAccessComponent.OpenDoor` returned false in every mode):** the throw is released, but the grenade leaves
  the hand right at the door-gun mount bars (`UTM_FG_MountingBars`, 0.1-0.2 m) and drops straight onto the door sill
  (1.9 m -> 0.9 m high) - shooter hurt (7155 -> 6205), alive. Looks like the vanilla "obstructed throw drops the
  grenade" behaviour at that door. **User 2026-10-17: "Leave it as it is: throws out of an open door are allowed, and
  if the grenade hits the mount bars that's a stupid prize."** The helidoor test only checks that the throw is released.
- Test lessons: the UH-1H roof is ~1 m above the kneeling eye - aiming 15-20 deg up hits the doorway top; after a
  scripted 86 deg turn the passenger's body did not turn with the helicopter and the scripted aim got clamped (aim into
  the cabin) - `AimSide` now builds the aim from the vehicle axes; the open-door throw is tested on the ground.

## PAUSED 2026-10-16 ~01:05 ("wrap it up for today") - resume here
**TOP PRIORITY on 2026-10-17 (user): the sedan question first** - does the crouched firing spot work in a roofed
vanilla S105 sedan, or is the character pushed out / thrown off because his body overlaps the roof? Run the sedan test
before anything else; if he is pushed out, try in order: (1) lowest crouch (`SetDynamicStance`), (2) a slightly lower
spot on the seat, (3) ignore collision between the shooter and his own vehicle only (restored on every exit).
**User preference (2026-10-16): option 3 if it works technically**, and look into combining it with a LOWER position
so the body clips into the seat rather than the roof: with the shooter-vs-own-vehicle collision off, place him lower
(spot below the cushion top / deeper crouch) so the legs sink into the seat and the head + rifle sit at window height.
Check: still linked/riding (linking needs his feet on the vehicle - does it still link with collision off?), can fire
out of the window, and every exit path restores the collision. Screenshots from the side for the user.
Then the D-pad fix + key checks, then the armoured-category question.
User asked (2026-10-16): D-pad down must trigger the toggle too, and U / D-pad down must take priority over the vanilla
keybindings (other mods' bindings not needed yet). Done but NOT yet run:
- `chimeraInputCommon.conf`: both drive-by contexts now `Flags 0xa 0` (0x8 = "this context takes its bound buttons
  first", as vanilla aim/gadget/radial contexts use when they share buttons with lower contexts). Expected effect: in a
  passenger seat / the firing position, U and D-pad down go only to drive-by (D-pad double-tap compass / hold binoculars
  are then not available there; keyboard K/B still are). X / B (get-out) in the firing position goes to drive-by.
- New harness modes (compile not yet run after these edits!): `-dbytest=bind` (lists the running game's bindings of
  DBY_Toggle for keyboard + gamepad and their conflicts, checks both contexts exist, then a toggle press);
  `-dbytest=keys` (REAL key presses: start `tools/send_keys_on_marker.ps1` in parallel with game_test.ps1 - it sends a
  key for every "DBY_SENDKEY" log line - and checks U -> FIRING / back, X -> get-out, and that GroupAcceptInvite,
  GadgetCompass, GadgetBinoculars, SelectAction never fire). Then rerun `-dbytest=real` to confirm the flags broke nothing.
- A real gamepad press cannot be simulated without installing a virtual-gamepad driver (not done) -> controller check
  is on NEEDS_USER.md for the DEV server.
- **User requirement added 2026-10-16 (late): passengers sitting NORMALLY must keep D-pad double-tap = compass and
  hold = binoculars with the mod enabled** (compass/binoculars not available while kneeling/shooting is acceptable).
  The Flags 0xa seat context would block them -> DESIGN CHANGE to do FIRST tomorrow:
  - split the toggle: `DBY_Toggle` = keyboard U only (InputFilterDown), `DBY_TogglePad` = gamepad pad_down with
    `InputFilterSingleClick` (fires only on a single short tap, not on a double tap or a hold - vanilla puts
    BindQuickslot6 single-click and BindQuickslot9 double-click on the same pad_down this way);
  - seat state: `DBY_SeatContext` (U, Flags 0xa = takes U first) + `DBY_SeatPadContext` (DBY_TogglePad, Flags 0x2 =
    does NOT take the D-pad from CharacterGeneralContext, so GadgetCompass double-click / GadgetBinoculars hold work);
  - firing state: `DBY_FiringContext` keeps Flags 0xa with DBY_Toggle + DBY_TogglePad + GetOut;
  - listener for DBY_TogglePad in the modded SCR_PlayerController (same handler as DBY_Toggle).
  **Verify step:** `-dbytest=bind` must show pad_down on DBY_TogglePad with the SingleClick filter, the seat pad context
  without 0x8, and GadgetCompass (double click) + GadgetBinoculars (hold) still bound to pad_down; plus the user's
  controller check (NEEDS_USER 8b/8c) - a D-pad double tap / hold cannot be simulated here. Offer a local manual session
  (game with the mod, seated in a car) if the user wants to check before the DEV push.
Next steps after that: **keep building without asking** (user 2026-10-16); the user says when they are ready for the
server test. Build order: server config JSON, Settings > Controls keybind entry, RPG/grenade checks, accuracy sway,
helicopters/boats. REQUIREMENTS 23 (corrected 2026-10-16): roofed cars must work (no lean-out pose, clipping OK);
**switch the test vehicle to the vanilla S105 sedan** (look up its prefab GUID). Expected risk in the sedan: the crouched
character (~1.1 m above the cushion) overlaps the roof collider - in run 12 P3 an overlapping spot threw him off. If that
happens try: lowest dynamic stance (`SetDynamicStance`), a spot a little lower/forward on the seat, or ignoring the
collision between the shooter and his own vehicle (one pair only, restored on every exit - RESEARCH_SHS rule 7).
Armoured vehicles: answer "is it a detectable category?" first thing 2026-10-17 (REQUIREMENTS 23).

## Method status (2026-10-15, after run 11) - RECOMMENDED METHOD
**Firing position = vanilla no-door get-out to a spot on the vehicle at the player's seat; the engine's own character
linking carries him; back = vanilla get-in to his reserved seat.** Proven in SP on the M151A2: rides 40 km/h, slalom,
braking (max 0.2 m off the spot), never falling, fires with his own weapon. Linking is native and replicated
(`RPC_Unlink_S/BC`), needs no vehicle changes, and while in the firing position the player is a normal on-foot
soldier (walk/jump off = out). Only change: raise `LinkingDefault` limits on the character (Character_Base diff).
Rejected: staying seated (no weapon), plain standing (left behind), AddChild (character lands at the map origin),
per-frame SetWorldTransform (undone), per-frame Teleport (carries but blocks firing), SetMovementDirWorld (no carry).
Safety layer: SP-proven recovery for both SHS bug states (swimming: detach + ground; stuck: re-attach to the passenger
point + normal get-out); never delete a vehicle while an occupant is in a half state (run 3 freeze).
Still to test: RPG backblast + grenade from the firing spot, friendly fire/own-vehicle damage, helicopters/boats,
closed vehicles (spot selection), unlink at the limits (crash), then multiplayer on the DEV server.

Commands:
```
& "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts\wb.ps1" -Mod BunkernDriveBy -Plugin DBY_ValidatePlugin -DoneMarker "validation finished"
& "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts\game_test.ps1" -Mod BunkernDriveBy -Flag dbytest
python -I "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts\test_report.py" "<DevTools>\testprofile" DBY --sheet
```
