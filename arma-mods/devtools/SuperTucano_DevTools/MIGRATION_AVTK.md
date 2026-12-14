# A-29: move from Propeller Flight Core (PFC) to Aviation Toolkit (JSBSim)

User decision 2026-10-14: scrap PFC for now, rebuild the flight on Aviation Toolkit (AeroLabs, Workshop 69B307004DF5C417,
JSBSim inside Enfusion). Numbers from a similar aircraft, tune later.

Archive of the full PFC version: `archive/A29_PFC_full_2026-10-14.zip` (addon + DevTools scripts/templates/notes; the
.blend sources and test logs stay in place). Do not unpack it next to the project: same GUID.

## Steps (user's order)
1. Feature list (below)  2. Framework ties (below)  3. User approves the list  4. Strip PFC, clean every feature
5. Save the stripped state separately (base for a native-VehicleFixedWingSimulation attempt later)
6. Basic flight + gear + flaps on Aviation Toolkit  7. Automated basic-flight tests  8. Manual basic-flight tests
9. Other features back  10. Automated tests against this list  11. Manual tests

## Feature list and framework ties
Tie: NONE = keeps working as is; PART = keeps working, but one input/signal/check comes from PFC and must be re-pointed;
FULL = is PFC (or depends on it entirely) and is replaced by Aviation Toolkit / JSBSim.

| # | Feature | Where | Tie |
|---|---|---|---|
| A1 | 3D model (CC-BY KOG_THORNS, x1.1), materials, glass | Assets/Vehicles/Planes/A29, blender pipeline | NONE |
| A2 | Colliders incl. wing walkways (UCX_wingwalk_l/r) | A29.fbx | NONE |
| A3 | Moving parts as slot models: propeller (+4 blur layers), ailerons, elevators, rudder, flaps, airbrake, gear legs + nose door, wheels, stick | VehParts, A29_VisualsComponent | PART: surface/RPM signals (AileronAngle, ElevatorAngle, RudderAngle, FlapAngle, RPM) come from PFC |
| B1 | Aerodynamics (lift/drag/stall, damping, dihedral, side force, auto trim, tail/aileron stall tuning) | A29_FlightModel | FULL |
| B2 | Engine: power-limited thrust, start/stop, turbine spool-up/down, fuel use | A29_FlightModel + vanilla fuel | FULL (thrust/RPM) / NONE (fuel tank) |
| B3 | Flight controls: pitch/roll/yaw/throttle input, slew, joystick rudder reversal, test input override | A29_FlightController (PFC_FlightController) | FULL |
| B4 | Free look in the cockpit | PFC_FreeLookController | FULL |
| B5 | Network movement / replication of the flying aircraft | PFC_NwkMovementComponent + NwkCarMovementComponent | FULL |
| B6 | Ground handling: nose-wheel steering faded with speed, wheel brakes key, parking brake (double tap, auto when engine off / new aircraft), brake torque | A29_FlightController + Wheeled_Base car simulation | FULL (JSBSim has its own gear/ground model) |
| B7 | Third-person flight gauges (speed, climb, altitude, RPM dials, bottom left) | PFC HUD | FULL |
| C1 | Landing gear up/down, transit time, no retract on the ground / low, replicated | A29_SystemsComponent | PART: input action PFC_GearToggle, AGL signal from PFC; JSBSim must also get the gear state |
| C2 | Flaps UP / T/O / LDG cycle | A29_SystemsComponent | PART: input PFC_Flaps; aero effect moves to JSBSim |
| C3 | Airbrake | A29_SystemsComponent | PART: input PFC_Airbrake; drag moves to JSBSim |
| C4 | Engine start / stop actions | A29_SystemsComponent | PART: inputs PFC_EngineStart/Stop |
| C5 | Weight on wheels (gear warnings, belly landing, no retract on ground) | A29_SystemsComponent (car wheel contact) | PART |
| C6 | Front seat made the pilot compartment | A29_SystemsComponent.AssignFrontPilotSlot | PART (vehicle controller type) |
| C7 | Crash / impact detection (gear-aware, speed-loss through trees), destruction, crew killed, belly landing damage | A29_SystemsComponent | NONE (physics based) - re-check thresholds with JSBSim ground physics |
| C8 | Wing-exit lift for AI animated exits | A29_SystemsComponent | NONE |
| D1 | Two seats (pilot + WSO), both left side, eye points, free look, default crews per faction | compartment manager | NONE (seat types are vanilla helicopter ones) |
| D2 | Get-in straight into the seat / get-out onto the wing (A29_GetInAction / A29_GetOutAction) | scripts | NONE |
| D3 | Control hints list + "in A-29" condition | Configs/ControlHints, A29_IsInA29Condition | PART: lists the PFC_* actions |
| E1 | Standby compass (front + rear) | A29_VisualsComponent | NONE |
| E2 | Attitude indicator ball | A29_VisualsComponent | NONE |
| E3 | Airspeed dial | A29_VisualsComponent | NONE |
| E4 | 10 annunciator lamps (flaps, gear, airbrake, park brake, low fuel, engine, gear warning, stall) | A29_VisualsComponent | PART: park brake + stall/AoA sources |
| E5 | Up-front LCD: selected weapon + ammo (render target) | A29_VisualsComponent | NONE |
| E6 | Aim cues: gun/rocket pipper, bomb CCIP | A29_VisualsComponent | PART: "is local pilot" check is PFC_PilotUtil |
| E7 | Optional flight text line + pitch ladder (both off) | A29_VisualsComponent | PART (AGL signal) |
| F1 | Hardpoints: 2x M3P 12.7 mm (250 rnd each), 2x M260 Hydra 70 pods, 2x Mk 82 on racks; weapon groups, ripple; pilot fires | Hardpoints prefabs, weapons | NONE |
| F2 | Rearm / refund pylons at vanilla ammo trucks (catalog entries US + FIA) | Configs/EntityCatalog | NONE |
| G1 | Engine sound (UH-1H turbine re-sample) + signal relay | SCR_HelicopterSoundComponent + A29_VisualsComponent | PART: RPM / airspeed signals from PFC |
| G2 | Lights (nav, landing) | BaseLightManagerComponent | NONE |
| H1 | Damage zones (engine etc.), fuel tank, buoyancy, camera data | vanilla components on Wheeled_Base | PART: depend on the Wheeled_Base vehicle type; Aviation Toolkit's base may differ |
| I1 | Game Master / spawn catalogs: A-29 (COIN, US) + FIA variant, name, icon, preview, budget | Configs, SCR_EditableVehicleComponent | NONE |
| J1 | Test harness: ground, belly, cockpit, perf, handling, crash, hinges, prop, rearm, com, brake, trees, manual | A29_AutoTest.c | PART: flight/ground modes drive PFC inputs and read PFC signals |
| J2 | Workbench tooling: import + validate plugins, gen templates, Blender split/prep scripts | WorkbenchGame, DevTools | NONE |

Project dependency: addon.gproj lists PFC (69A8A34027DA65C5) -> replaced by Aviation Toolkit (69B307004DF5C417).

## Open points before step 6
- Aviation Toolkit must be downloaded (Workshop) so Workbench and the game can load it.
- Aircraft data: JSBSim aircraft XML -> Enfusion .conf with the author's converter (EnfusionJSBTools, C++ on GitHub) or by
  hand/own script after reading the format from the toolkit's own example files.
- Similar aircraft for the numbers: a single-turboprop trainer/attack aircraft in the JSBSim / FlightGear fleet
  (candidates to check: Pilatus PC-9/PC-21, T-6 Texan II, EMB-312 Tucano).

## Progress
- 2026-10-14 step 3: list approved by the user.
- User 2026-10-14: the joystick rudder reversal (B3, A29_FlightController) was a workaround for a PFC bug - do NOT carry it
  over to Aviation Toolkit (only revisit if the same bug shows up there).
- User 2026-10-14: aircraft data from JSBSim `t6texan2` (T-6A Texan II, PT6A-68), scaled to the A-29; converter = our Python
  port of EnfusionJSBTools/XMLParser (source + T-6A files in `thirdparty/`, read only). Aviation Toolkit download: user.
- Step 4 (strip PFC), done in the project, compile pending:
  - deleted A29_FlightModel.c, A29_FlightController.c (archived); prefab: A29_FlightController, A29_FlightModel (+ surface defs),
    PFC_FreeLookController, PFC_NwkMovementComponent, PFC HUD layout + its 4 gauges removed; COIN override of the flight
    model removed; addon.gproj no longer depends on PFC.
  - new A29_PilotUtil (IsLocalPilot, GetAltitudeAGL) replaces PFC_PilotUtil and the PFC AGL / airspeed signals.
  - own input actions A29_GearToggle (N), A29_Flaps (F), A29_Airbrake (B), A29_ParkBrake (double Space),
    A29_EngineStart (hold R), A29_EngineStop (Ctrl+R) in CarContext (Configs/System/chimeraInputCommon.conf override);
    control hints re-pointed, the wheel-brake hint dropped (the vehicle's own brake key applies).
  - A29_SystemsComponent: parking-brake toggle moved here; publishes A29_EngineRPM (turbine spool 8 s up / 15 s down) -
    propeller, exhaust smoke and engine sound read it; a flight framework can publish its RPM into it instead.
  - control-surface signals (AileronAngle, ElevatorAngle, RudderAngle, FlapAngle) have no source now: surfaces stay neutral
    until the flight framework publishes them.
  - harness: lean A29_AutoTest (cockpit, hinges, rearm, manual); flight modes come back in steps 7/10.
  - Without a flight framework the A-29 is a Wheeled_Base vehicle: it taxis like a car (vanilla car controller).

## 2026-10-14 evening: Aviation Toolkit 0.1.21 downloaded, A-29 0.0.7 (stripped, ground-only) published by the user
- Toolkit extracted for reading: `thirdparty/avtk/` (scripts, configs, prefabs). Findings:
  - Aircraft base `Prefabs/Vehicles/Aircrafts/AircraftBase_Entity.et`: entity class `Aeroplane : Vehicle_Base`, component
    `FGFDMExec` with Atmosphere, FCS (FGFCSConfig), Auxiliary, Aerodynamics (AerodynamicsConfig), Propulsion (engines =
    FGEngine entries: piston only - SCR_PistonEngine + propeller configs; no turbine class), GroundReactions (FGGear
    list: PointInfo location, ray length, wheel radius, spring/damper, brake group, steer type), Aircraft
    (FGAircraftConfig), MassBalance (mass/CG from RigidBody, inertialTensors vector), Accelerations;
    AircraftInputComponent (PitchControl/RollControl/YawControl, levers, brakes, gear, flaps, magnetos, starter),
    FDMRpl (client-owned sim: the pilot's client gets ownership, inputs replicated), SCR_AircraftDamageManagerComponent.
  - The pilot seat must have CompartmentUniqueName "pilot" (lowercase) or the toolkit never activates AeroSimContext.
  - Its Workbench parser plugin only RunCmd's the author's exe -> we use tools/jsb2enf.py (our port).
  - Parameter classes: Value, Property, Table, Add, Substract (negates ALL args), Mul - no divide; 2-D rows r1..r4.
- tools/jsb2enf.py written and tested on t6texan2 (22 functions / 6 axes, 5 FCS channels, geometry);
  tools/make_a29_xml.py: jsbsim/a29.xml = T-6A aero + A-29 geometry (wing 208.8 ft2, span 36.55 ft, chord 5.71 ft,
  tail areas x1.186, tail arms x1.12) -> templates in gen/templates/Configs/JSBSim/Aircrafts/A29/ (not rendered yet).
- USER DECISION (2026-10-14): simple A-29 keys on the toolkit, not its sim procedure: hold R starts (we set battery /
  magnetos / mixture / prop / starter ourselves), Ctrl+R stops, Shift/Ctrl throttle, N gear, F flaps cycle, B airbrake,
  double Space parking brake; stick/rudder/brakes stay W/S A/D Q/E Space. Our actions move from CarContext to the
  toolkit's AeroSimContext; check overlaps with the toolkit's own bindings (Shift+F flaps, Shift+G gear ...).
- Toolkit API for our controls: FGFCS SetThrottleCmd(i), SetPropAdvanceCmd(i), SetMixtureCmd(i), SetDfCmd(flaps 0..1),
  GetParkingBrakeCmd; FDMRpl RequestNewThrottle/RequestNewPropAdvance/RequestNewMixture/RequestGearCmd/
  ToggleParkingBrake/RequestNewMagneto/RequestBrake; FGPropulsion SetActiveEngine + SetStarter.

### Steps 4 + 5 done (2026-10-14 16:18)
- Stripped build (= published 0.0.7) validated and tested single-player: cockpit 0 failures (seats, LCD, wing exits
  1.51 / 1.56 m), hinges 0 failures (gear up, airbrake, surfaces, no GM info card), rearm 0 failures. Addon source OK.
- Step 5: `archive/A29_framework_free_2026-10-14.zip` (addon + DevTools scripts/templates, 496 files) - base for a
  native VehicleFixedWingSimulation attempt later. Never unpack it next to the project (same GUID).
- Asked the user (2026-10-14) to download the Cessna 182 Skylane (Brian Blair, A8271BFC92D446E3, 73.6 MB, built on
  Aviation Toolkit) as a READ-ONLY reference for the FGFDMExec prefab layout (engine/propeller/gear entries) - no
  example aircraft prefab ships with the toolkit.

### References (2026-10-14 evening)
- Cessna 182 Skylane (A8271BFC92D446E3): a RENAMED FORK of an older toolkit (classes C182AT_*, embedded, no dependency);
  flies on C182AT_FGFDMExec (its Cessna182Physics native-sim script is unused). Backup reference only
  (`thirdparty/c182/`).
- AeroLabs C47 Dakota (66A2A0B8531C9D2A, by the toolkit author, depends on the real toolkit 0.1.21) = MAIN reference
  (`thirdparty/c47/`, FGFDMExec block saved as `thirdparty/c47/c47_fdm_block.txt`). Built as
  `Aeroplane : Vehicle_Base.et` (NOT on the toolkit's AircraftBase_Entity, which references C47RplStateManager - a class
  that only exists in the C-47 mod). Engines: ALPistonEngine + FGPropeller (PointInfo location, Sense -1 for the other
  side), toolkit R-1820-97 + propHS139V confs, maxRatedThrust; gears FGGear (kSpring/bDamp/friction/rayLenght/
  wheel_radius/eBrakeGrp/eSteerType/isRetractable); FCS = toolkit FlightControls_Base.conf + ScriptsHook systems
  (AeroPistonInertiaStartup, autopilot); MassBalance inertialTensors in slug*ft2 (C-47 150000 100000 220000);
  pilot seat unique name "pilot". The C-47 also has its own scripts (visual state replication C47RplStateManager,
  pilot animation driver, viewpoints, sounds) - the A-29 needs its own replication of visual state.
- A-29 inertia estimate: T-6A 4216 / 7608 / 10355 slug*ft2 x ~1.75 (mass x length^2) = ~7400 / 13300 / 18100.
- Verification (user asked to verify a reference works before using it): dev-only project `addons/AvtkRefTest`
  (GUID 60A7D3D00B576EF0, depends on the C-47; never publish), flag -arttest: scripted C-47 take-off on Everon, logs
  [ARTTEST], screenshots ART_* (engines running on the ground, climbing).
- Engine start (first C-47 run failed: rpm 0, running 0): `SetRunning(true)` is undone every frame. FGPistonEngine
  `doEngineStartup` keeps an engine running only with spark (Magnetos != 0; AL_PistonEngine also needs the property
  `propulsion/ignition-master` = 1), fuel (FuelFlowRate > 0, i.e. turning + not Starved; Starved = selected fuel node
  empty) and RPM > 0.8 x IdleRPM; a stopped engine starts only when cranking/windmilling lifts RPM above that.
  Cranking on the C-47 = AeroPistonInertiaStartup (ScriptsHook): properties `controls/starter/engine[i]/energize`
  (needs `systems/electrical/bus-voltage` >= 18 V from AeroElectricalSystemComponent) then `.../mesh` -> starter torque.
  Warm start for tests (and possibly the A-29's own simple start): ignition-master property 1 + `FGEngine.InitRunning()`
  (magnetos 3, prop RPM 2 x idle, Running true). For the A-29's "hold R" start: either a simple starter-torque system
  of our own (SetStarterTorque/SetStarter while R is held) or InitRunning after an 8 s spool (decide in step 6).
- Two more traps: the fuel selector property `propulsion/engine<i>/engine-fuel-tank-id` defaults to -1 = OFF (engine
  Starved, fuel flow 0) - set it to a SCR_FuelManagerComponent node index with fuel; and `FGPropertyTree.Insert` does
  nothing for an existing key while `SetProperty` does nothing for a missing one - call both.
- **C-47 VERIFIED 2026-10-14 17:36** (AvtkRefTest -arttest=takeoff, Everon, 0 failures, addon source OK): ignition-master
  + fuel tank ids + InitRunning -> 2618 rpm (prop 1700), 120 km/h at ~11 s, rotate ~145 km/h, 178 m after 20 s,
  237 km/h; prop disc visibly spinning in ART_1, airborne in ART_2 (`AvtkRefTest_DevTools/testprofile/profile`).
  Elevator sign: de -0.6 = nose UP (FCS convention: negative elevator command pitches up).
  Its pitch on the ground is 13.2 deg (tail-dragger) and AGL 4.2 m = origin height, not a fault.

### Step 6 plan
1. Prefab: base A29_SuperTucano_base on the toolkit's AircraftBase_Entity (not Wheeled_Base): drop
   VehicleWheeledSimulation + axles + NwkCarMovementComponent; FGFDMExec with A29 aero/FCS/geometry confs, one engine
   (PistonEngineConfig scaled to ~1600 hp as a PT6A-68C stand-in + a constant-speed propeller config), 3 FGGear at our
   wheel positions, inertia; pilot seat unique name "pilot"; addon dependency 69B307004DF5C417.
2. A29 controls component on the toolkit API (simple keys above); A29_SystemsComponent reads gear/flap/brake/engine state
   from the FDM (animations, lamps, hints) instead of keeping its own; wheel spin from ground speed.
3. Publish A29_EngineRPM and surface signals from FDM properties (fcs/elevator-pos-rad etc.).
4. Automated basic-flight test (step 7): spawn on the runway, start, take-off, climb, gear/flaps, land attempt.

### Step 6 implementation (2026-10-14 evening)
- Prefab: `step6/make_prefab.py` converts the PFC-era template (kept as `step6/A29_SuperTucano_base.wheeled.et`) into
  `Aeroplane : Vehicle_Base.et`: drops VehicleWheeledSimulation, BaseVehicleNodeComponent (wheeled HUD), fuel
  consumption, buoyancy; SCR_AircraftDamageManagerComponent + NwkMovementComponent (disabled) on the same IDs; pilot
  seats inherit PilotCompartment_Base.conf, unique names "pilot"/"copilot"; FGFDMExec block from
  `step6/a29_fdm_block_draft.txt` (gear legs at the wheel bones, AeroRp = CoM, inertia 7400/13300/18100, engine
  `Configs/JSBSim/Engines/A29_PT6A68C_Standin.conf` 1600 hp on the R-1820 piston model, prop `A29_Prop_HC4.conf`).
  COIN/FIA/US variants: class header Vehicle -> Aeroplane. addon.gproj depends on 69B307004DF5C417.
- Scripts: new `A29_FlightComponent` (replaces the toolkit's AircraftInputComponent: GiveExt to the pilot, context
  A29FlightContext, stick/rudder/throttle/brake -> FCS + FDMRpl; Systems state -> gear/flap/speedbrake commands;
  engine warm start when the A29_EngineRPM spool passes 0.3, magnetos off on stop; Aileron/Elevator/Rudder/FlapAngle
  signals). A29_SystemsComponent: own replicated engine switch (no vehicle controller), weight on wheels from the FDM
  gear, gear 5 s, landing flaps 30 deg (JSBSim detents 0/15/30). Visuals: wheels roll from ground speed. PilotUtil:
  pilot = unique name "pilot". AutoTest: engine via the systems switch, new mode `takeoff`.
- Input: `!chimeraInputCommon.conf` context A29FlightContext (Priority 10) with all A29_* actions + A29_Pitch/Roll/Yaw
  (W=nose down, D=roll right, Q=yaw left; joystick axis1/axis0/axis5, gamepad as PFC), A29_ThrottleUp/Down
  (Shift/Ctrl), A29_ThrottleAxis (joystick axis2, PFC rule: -1 = full), A29_Brake (Space, gamepad LT).
  Joystick rudder: axis5- = LEFT. The PFC binding had axis5+ = left and the user's pedals came out reversed
  (FIXLIST 21), so this is the corrected direction without any script reversal - user to confirm with pedals.
- Not yet: airbrake drag (t6texan2 has no speedbrake aero - add a drag term), nose-wheel steering fade with speed,
  sound signals from the FDM, RplComponent settings of the C-47 (SpatialRelevancy 0, Streamable Disabled) - check in MP.

### PAUSED 2026-10-14 19:27 (user via DEV orchestrator: "Pause the tucano for now") - RESUME HERE
- Step 7 test runs (`-a29test=takeoff`, Everon, profile `SuperTucano_DevTools/testprofile`):
  - Run 1 (18:56): engine start PASS, accelerates (122 km/h after 13 s). FAIL flaps stuck at 1 deg; ground loop
    to the right from ~70 km/h (nose 4 deg down, no rudder from the test pilot).
  - Fix 1: jsb2enf.py wrote `clip 1` without limits on kinematics and aerosurface_scale; the toolkit's Clip()
    defaults to [0, 1] AFTER the gain. That held the flaps at 1 deg and cut every negative deflection to 0
    (nose-up elevator, one aileron direction). Fixed: kinematics clip to their detent range, surfaces to +-range.
  - Fix 2: the right aileron's input was "-fcs/roll-trim-sum". Toolkit FCS inputs are plain properties
    (4468 "does NOT exist" errors), so it is now a mirrored range with a negative gain.
  - Run 2 (19:12): flaps PASS (15 deg), no property errors. Ground loops with the test's rudder heading-hold:
    full LEFT rudder command turned the aircraft RIGHT. Cause: the toolkit steers the nose wheel with the rudder
    command, a sign meant for the C-47's tail wheel.
  - Fix 3 (compiled clean 19:14, NOT yet game-tested): nose leg `maxSteerAngle -30`, and
    A29_FlightComponent.UpdateSteering fades nose-wheel steering with speed (full below 5 m/s, 15 % from 30 m/s).
  - Test pilot now: back stick -0.3 from 90 km/h, rotate/pitch-hold 8 deg at 140 km/h, rudder heading hold
    while AGL < 3 m.
- Next on resume: run 3 of `takeoff` (render gen -> wb.ps1 validate -> game_test.ps1), then read the remaining
  checks: gear up, climb, aileron/rudder/elevator response directions. Open: why the aircraft yaws right on its
  own on the take-off roll (prop Sense / P-factor?). Then steps 8 (manual test by the user), 9-11.
- RESUMED 2026-10-16 (user: "Tucano is back in but last in the queue"; test_priority.txt rank 3).
  - Run 3 (00:34): take-off, gear up (FDM + animation), flaps up, climb to 167 m, aileron right -> roll right
    (70 deg in 1.5 s at 0.5), rudder left -> yaw left: all PASS. Lift-off only at 281 km/h: the test pilot's
    pitch hold gave de -0.45, and full stick is needed to rotate early. Numbers: CmDe -1.2, elevator +-0.51 rad;
    at 140 km/h full stick gives ~20 kNm against ~10 kNm weight moment about the mains. Without rotation, CL 0.47
    needs ~300 km/h.
    Rudder 0.6 for 2 s at 360 km/h -> 36 deg heading and 34 deg bank. With the test pilot pulling in the bank
    that became a spiral dive and crash. Surface signals read 0.
  - Fix 4: the toolkit's FGFCS never fills DePos/DaLPos/DrPos (only flaps), so A29_FlightComponent reads
    `fcs/elevator-pos-rad`, `fcs/left-aileron-pos-rad`, `fcs/rudder-pos-rad` from the property tree.
  - The toolkit forces `fcs/speedbrake-cmd-norm` to 0: the airbrake needs our own drag (step 9).
  - Test pilot: pitch hold -0.1 x error (+-1), wings level -0.05 x bank (+-0.7); order roll -> pitch (stick
    forward 0.3) -> rudder 0.3 for 1.5 s with the wings held level; final check "still flying".
  - Tuning notes for later: yaw/roll response to rudder looks strong at high speed; top speed ~368 km/h at full
    power in the climb (user target ~350).
  - **Run 4 (2026-10-16 00:50): STEP 7 PASSED, 0 failures** (addon source OK). Checks: engine, flaps 15, wheels
    on the ground, lift-off, gear up (FDM + animation), flaps up, climb 167 m, roll right, nose down, yaw left
    (0.3 rudder -> 14.5 deg), surface signals (aileron 13.6 deg), still flying.
    Screenshots `testprofile/profile/A29_1_takeoff_roll.bmp`, `A29_2_climb_gear_up.bmp` (gear fully in).
    Seen: wheels leave the ground at ~229 km/h because the test pilot pulls only ~half stick (real A-29 ~160-170;
    full stick should rotate ~145). Top speed 387 km/h at full power (target ~350 -> tune thrust/drag). The test's
    pitch hold oscillates above 350 km/h (test gain, not the aircraft).
  - Step 8 session 1 (2026-10-16 21:29, user on a GAMEPAD): no pitch/roll - the right stick did free look. Cause:
    pilot seat `ForcedFreeLook 1` (PFC-era); vanilla CharacterFreelookGamepadContext (priority 40) takes the right
    stick while free look is on. Fix: pilot seat ForcedFreeLook 0 (free look = hold R1, vanilla), rear seat keeps 1.
    Two impacts in that session (dv 10.3 / 11.7 m/s) - the user had no stick. A29_ValidatePlugin now calls
    Workbench.Exit(0). Validated 21:33, 0 failures; session 2 pending the user's "run now".
  - NEXT = step 8: the user's manual flight test (`-a29test=manual`, Everon, needs the user at the PC -> "run now").
    Then step 9: airbrake drag, sound signals from the FDM, MP settings (RplComponent as the C-47), tuning
    (rotation/lift-off speed, top speed ~350, rudder strength, the right yaw on the take-off roll).
- Nothing is published from this work. The local build depends on Aviation Toolkit and is NOT the user's 0.0.7.

## State at end of day 2026-10-14 (next session starts here)
- Step 4 is done in the files but NOT yet compiled by us: the wb.ps1 validate was queued behind another mod and stopped
  for the shutdown. The user may publish the ground-only build from their own Workbench (to get Aviation Toolkit onto
  the server) - their compile is then the first one; if it showed errors, fix those first.
- Next, in order:
  1. Validate (wb.ps1 A29_ValidatePlugin), then run_queue cockpit,hinges,rearm on the stripped build; fix what breaks.
  2. Step 5: save the stripped state separately (zip into archive/, e.g. A29_framework_free_<date>.zip - never unpacked
     next to the project: same GUID).
  3. When Aviation Toolkit (69B307004DF5C417) is in E:\ArmaReforger\Mods\addons: extract its pak (pakx.py), read its
     components, example aircraft and .conf classes (FGAircraftConfig, FGFCSConfig, AerodynamicsConfig, FGFunction,
     SCR_LookupTable ...), then write tools/jsb2enf.py - a port of thirdparty/EnfusionJSBTools/XMLParser (geometry,
     FCS, aero). Keep its quirks (2-D tables max 4 value columns, JSBSim units); stable ids/GUIDs via gen.py instead of
     random ones.
  4. A-29 aircraft XML: t6texan2.xml scaled (mass ~5200 kg, wing 19.4 m2, inertia, PT6A-68C ~1600 shp), convert, add
     Aviation Toolkit as the addon dependency, then step 6: basic flight + gear + flaps; publish A29_EngineRPM and the
     surface signals (AileronAngle, ElevatorAngle, RudderAngle, FlapAngle) from the toolkit's state.
