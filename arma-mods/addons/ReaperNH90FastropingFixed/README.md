# ReaperNH-90-Fastroping (fixed)

Working fastroping for the **Reaper NH-90** using the **Fastroping** mod's system. Replaces
`ReaperNH-90-Fastroping` (68E7221B7166D713) - do not load both.

## Requirements

| Mod | ID |
|---|---|
| Arma Reforger | `58D0FB3206B6F859` |
| REAPER_NH-90 | `68746C2DCDABB93D` |
| Fastroping | `668D4E5839894782` |

## What was wrong with the original add-on

It gave the NH-90 the fastrope system, its action points and its four actions, but no rope props. Fastroping's
ropes are slot entities on the helicopter that also carry the passengers' **Fastrope** action (the UH-1H gets
them from Fastroping itself; the NH-90 is built on the generic helicopter base, so it never did). So "Deploy
Ropes" only set a flag, "Cut Ropes" then appeared for ropes that did not exist, and nobody could rope down.

## What this mod does

It overrides `REAPER_NH90_base.et` (same resource, so every NH-90 variant in the spawn menu gets it):

| Part | Position (helicopter space, m) |
|---|---|
| One rope, hanging from the rescue hoist hook (right side - the NH-90's only attachment point) | x 1.49, y 2.60, z 2.67 (centred under the hook) |
| "Fastrope" prompt | middle of the right sliding door, x 1.40, y 1.9, z 2.85 |
| "Deploy Ropes" | on the hoist hook (top of the rope), x 1.49, y 2.60, z 2.67 |
| FRIES (Prepare / Cut Ropes / Retract) | cockpit, unchanged from the original add-on |

Fastroping's rope is 2.5 cm thick - under one pixel at ~30 m, so it flickered in and out of view. The NH-90
also carries a 2.5x thicker copy of the rope mesh (`NHFR_FastropeVisual.et`, shown and hidden by Fastroping
together with the real rope; `NHFR_RopeScaleComponent` applies the scale, because entity slots reset it).

## How to use (Fastroping's actions)

1. Hover over the drop point. 2. Cockpit: **Prepare FRIES**. 3. Look at the hoist hook above the right door: **Deploy Ropes**.
4. Passengers look at the middle of the right door: **Fastrope**. Move away from the foot of the rope after
landing - one rope, the next person lands on you. 5. Cockpit: **Cut Ropes**, then **Retract FRIES**.

## Testing

`Scripts/Game/NHFR/NHFR_AutoTest.c` - automated test, active only with `-nhfrtest`
(`=survey`, `=measure` close-ups, `=ropeonly` rope visibility). Remove it from release builds.

## Credits

- REAPER_NH-90 by Reaper - helicopter. Fastroping by ICR - fastroping system, rope and actions.
- ReaperNH-90-Fastroping (original add-on) - action points and actions, kept as they were.
