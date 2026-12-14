# A-29 Super Tucano (Arma Reforger mod)

Embraer EMB-314 / A-29 Super Tucano light attack turboprop in **light attack / counter-insurgency (COIN)**
configuration, flying on the [Propeller Flight Core](https://codingpandaren.github.io/enfusion-pfc/) (PFC) flight model.

## Contents

| Prefab | What it is |
|---|---|
| `Prefabs/Vehicles/Planes/A29/A29_SuperTucano_base.et` | Unarmed airframe (all systems, no stores) |
| `Prefabs/Vehicles/Planes/A29/A29_SuperTucano_COIN.et` | COIN loadout, no faction |
| `Prefabs/Vehicles/Planes/A29/A29_SuperTucano_COIN_US.et` | COIN loadout, US (US heli pilot crew) |
| `Prefabs/Vehicles/Planes/A29/A29_SuperTucano_COIN_FIA.et` | COIN loadout, FIA (FIA crew) |
| `Prefabs/Vehicles/Planes/A29/VehParts/A29_Hardpoints_*.et` | Pilot-controlled weapon carrier (6 stations) |
| `Prefabs/Weapons/AircraftWeapons/A29/A29_MG_M3P.et` | Internal FN M3P .50 machine gun (1025 rpm) |
| `Prefabs/Weapons/Magazines/A29/Box_127x99_M3P_250rnd.et` | 250 rnd .50 BMG belt (4 ball / 1 tracer) |
| `Prefabs/Weapons/AircraftWeapons/A29/BombRack_Mk82(_Loaded).et` | Single-store bomb rack |
| `Prefabs/Weapons/Ammo/A29/Ammo_Bomb_Mk82.et` | Mk 82 500 lb low-drag GP bomb (free fall) |
| `Prefabs/Weapons/Warheads/A29/Warhead_Mk82.et` | Mk 82 warhead (87 kg tritonal, fragmentation) |

The US and FIA variants are added to the `Helicopters` list of the vanilla US / FIA vehicle entity catalogs
(Game Master, and Conflict vehicle spawners with slot type `VEHICLE_LARGE`).

### COIN loadout

| Station | Store |
|---|---|
| Wings, internal | 2x FN M3P 12.7 mm, 250 rounds each |
| Outer pylons | 2x M260 pods, 7x Hydra 70 M229 HE each (vanilla) |
| Inner pylons | 2x Mk 82 500 lb bombs |

Weapon groups (V cycles, the vanilla turret weapon keys):
1. **Guns** - both M3P in salvo.
2. **Rockets** - ripple 1 / 2 / 4 / 7 / 14 (R cycles ripple quantity).
3. **Bombs** - single or pair.

The pilot gets a world-projected gun/rocket pipper (CCIP for static targets, compensated for gravity and
the aircraft's velocity) and a continuously computed bomb impact cue (CCIP) when the bomb group is selected.

Rearming uses the vanilla vehicle-weapon support stations (e.g. the M923A1 / Ural ammo trucks): rocket/bomb
resupply on each pod/rack, M3P belt refill at the gun ports, attach/refund of pods and racks on each pylon.
The Mk 82, its rack and the M3P belt are added to the US and FIA item catalogs (aircraft section) so the
stations stock them; FIA also gets the M260 pod and Hydra M229 rockets.

## Flying

Uses the PFC controls (Settings > Controls > Airplane). Defaults:

| Action | Key |
|---|---|
| Throttle up / down | Shift / Ctrl (PFC) |
| Engine start / stop | R / PFC stop key (the engine also auto-starts when you advance the throttle) |
| Landing gear | N |
| Flaps (UP > TO 15 deg > LDG 35 deg) | F |
| Airbrake | B |
| Wheel brakes (hold) / parking brake (double tap) | Space |
| Fire / next weapon group / ripple | LMB / V / R |

Rudder on joysticks / rudder pedals: PFC reports the rudder axis reversed for joysticks; the A-29 corrects it
(joystick input only - keyboard and gamepad are unchanged).

A status line under the pipper shows the selected weapon group, rounds left and ripple, plus gear, flaps,
airbrake, brakes and heading.

Performance (tuned for game balance, not the real ~500 km/h): top speed about 350 km/h with the COIN load,
roll rate about 48 deg/s, pitch rate about 39 deg/s (3.3 g) at 300+ km/h, rotation from 160 km/h.

Systems:
- PT6A-68C model: 1193 kW, thrust = min(17 kN, P*eta/V), slow turbine spool-up/down, fuel from the vanilla
  fuel system (695 l internal), mass coupled to fuel load (PFC).
- Retractable gear (6 s), refuses to retract with weight on wheels. Touching down with the gear up is a
  belly landing: propeller strike destroys the engine and the hull is damaged.
- 3-position flaps with overspeed blow-up, airbrake. The canopy stays closed.
- Wheel brakes on Space; parking brake on double-tap Space. A new aircraft starts with the parking brake set (the
  next pilot finds it as the last one left it), and the brakes also hold the aircraft while the engine is off.
- Hard impacts (crash into terrain or trees) destroy the aircraft and kill the crew; they are detected on the machine
  that simulates the aircraft (the pilot's PC on a server) and applied by the server.
- Standby compasses with rotating cards for both seats (pilot: right of the up-front control panel; rear seat: top
  right of the rear panel).
- Both crew get in and out on the left, over the wing root (entry and exit on the wing).
- Stores can be swapped (refund / attach) only when empty, as in vanilla: fire or unload them first.
- Animated ailerons, elevators, rudder, flaps, stick, propeller (separate model on the `prop` bone, with a blur
  disc fading in between 15 and 45 % RPM), gear and nose-gear door, airbrake, wheels, compass card. Every moving part
  is its own model in a slot on its bone (the FBX importer merges meshes parented to bones).
- Damage: hull, engine and wing fuel tanks (fire / secondary explosions via vanilla hit zones).

## Dependencies

- Arma Reforger (`58D0FB3206B6F859`)
- Propeller Flight Core (`69A8A34027DA65C5`)

## Development notes

- `Scripts/WorkbenchGame/A29/A29_AssetImportPlugin.c` - registers/imports textures, materials and FBX models
  (run from the Workbench plugin menu or `-wbModule=ResourceManager -plugin=A29_AssetImportPlugin`).
- `Scripts/WorkbenchGame/A29/A29_ValidatePlugin.c` - loads every prefab/config of the mod and reports failures.
- `Scripts/Game/A29/A29_AutoTest.c` - automated in-game tests, only active with the `-a29test` start
  parameter: `-a29test` (air start: flight, systems, weapons), `-a29test=ground` (runway take-off),
  `-a29test=belly` (gear-down control landing vs gear-up belly landing damage), `-a29test=rearm`
  (support-station rearming of all stations, pylon refund / re-attach, parked aircraft holds still),
  `-a29test=prop` (propeller animation), `crash`, `perf` (rates, top speed), `cockpit` (seats, get in/out, compass)
  and `hinges` (fixed-pose screenshots of every moving part), `brake` (stop from 100 km/h) and `com` (centre-of-mass probe). Inactive unless the game is started with `-a29test` (kept in published builds). Verdicts are logged as
  `[A29TEST] ... PASS` / `FAIL`.
- Model space: X right, Y up, Z forward; the FBX sources face +Y in Blender.

## Credits

- 3D model: EMB-314 / A-29 "Super Tucano" by KOG_THORNS (Sketchfab @ioai25312), licensed CC Attribution (CC BY 4.0):
  https://sketchfab.com/3d-models/emb-314-a-29-super-tucano-017824164b9e40749a67b87edbbcab92
  (converted for Enfusion: rescaled 1.1x, stores removed, parts rigged for animation, colliders added).
- Flight model: Propeller Flight Core by PandaMods (APL).
- Cessna 172 by zboq0 (APL) used as a reference for a PFC-based aircraft.
- Mod: built with Arma Reforger Tools.
