# AS365 Dauphin Fastroping (Arma Reforger mod)

Adds working fastroping (FRIES) to the **Tartan AS365 Dauphin** using the **Fastroping** mod's system.

## Requirements

| Mod | ID |
|---|---|
| Arma Reforger | `58D0FB3206B6F859` |
| Tartan AS365 Dauphin | `6A8954E518255852` |
| Fastroping | `668D4E5839894782` |

## What it does

The Dauphin is built on the vanilla UH-1H prefab, and Fastroping adds its system to that prefab, so with both
mods loaded the Dauphin already inherits fastroping - but with the UH-1H's positions: the ropes hung aft of the
cabin from about 1.7 m above the roof, and the "Deploy Ropes" and FRIES action points were above the roof,
out of reach.

This mod overrides `TDP_Dauphin_base.et` (same resource, so every Dauphin variant in the spawn menu,
Game Master and Conflict - base, CASEVAC, Hungarian SF - is the fastrope version; no duplicate entries) and
changes:

| Part | Position (helicopter space, m) |
|---|---|
| Ropes, one per side, from the bottom of the silver cylinder at each roof-edge pylon's tip | right (1.342, 0.224, 2.05), left (-1.344, 0.223, 2.053) |
| "Fastrope" prompts, two per side | upper middle of the front cabin door (±1.0, -0.1, 2.95) and of the rear cabin door (±1.0, -0.1, 1.85), clear of the doors' own Close / Get out points |
| "Deploy Ropes" action points | forward top corner inside each front cabin door (±0.85, 0.05, 3.4) |
| FRIES (Extend Fastrope System / Cut Ropes / Retract) | on the cockpit overhead switch panel (-0.105, 0.165, 3.95) |

The ropes are `Prefabs/Props/TDPFR/TDPFR_Fastrope_Dauphin_R.et` / `_L.et`, children of Fastroping's rope with
the Fastrope prompt moved from the rope top to the doors and a second prompt for the rear door, so both
passenger rows can rope down on their side. All positions come from `DauphinFastrope_DevTools/gen_prefabs.py`.

It also fixes the original mod's spawn height: placed from Game Master or a vehicle spawner, the Dauphin sank
partly into the ground (its landing gear is ray-cast from only 0.5 m above each wheel, so it could not climb
out). `TDPFR_GroundFixComponent` checks, while the helicopter stands still, how far each wheel is below the
ground and lifts it onto its wheels (server side; never in flight; at most 3 lifts a minute).

## How to use (Fastroping's actions)

1. Hover over the drop point (fastroping works from up to ~50 m; the rope is 50 m long).
2. Overhead switch panel: **Extend Fastrope System**.
3. At a front cabin door: **Deploy Ropes** (deploys both ropes).
4. Passengers look at the middle of their cabin door (front or rear row): **Fastrope**. Move away from the foot
   of the rope after landing, or the next person on that rope lands on you.
5. Overhead switch panel: **Cut Ropes**, then retract the system.

Behaviour of the descent itself (teleport to the hook below the door, ~6 m/s slide, release 1.5 m above the
ground) is Fastroping's and unchanged.

## Testing

`Scripts/Game/TDPFR/TDPFR_AutoTest.c` is an automated test, active only with the `-tdpfrtest` start parameter
(`=measure` close-ups of the pylons and the overhead panel with markers, using the Game Master camera; `=uh1` the
vanilla UH-1H for reference). It hovers a Dauphin at 10 m over Everon's
runway with two riflemen in the cabin, prepares FRIES, deploys the ropes, ropes one rifleman down each side,
then cuts the ropes and retracts FRIES, logging `[TDPFR] PASS/FAIL`. Remove it from release builds.

## Credits

- Tartan AS365 Dauphin by its authors (Tartan) - helicopter.
- Fastroping by its authors (ICR) - fastroping system, ropes and actions.
- This mod only repositions their parts for the Dauphin.
