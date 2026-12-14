# Bunkern Drive-By - things only the user / a real server can check

v0.2 (2026-10-17). Everything below passed in single-player; multiplayer is unproven. Project folder:
`C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\addons\BunkernDriveBy` (publish from Workbench).

## DEV server checks (2 players: A passenger, B driver; a third player watching helps)
1. A sits in a passenger seat of an open car (M151A2 / UAZ / Humvee), presses **U** (keyboard) or **taps D-pad down**
   (controller) -> A kneels on his seat with his own weapon. Hint text appears for refusals (driver/turret seat).
2. B drives (straight, curves, braking). A stays on the car, can aim, ADS, reload and **fire**; the watcher sees A
   kneeling and firing (other clients see the pose + shots). The aim wanders more in curves / on bumps / when
   braking than on a straight road (movement sway) - say if it feels too strong or too weak.
3. A presses **U** again -> back in his own seat. Try with another player taking A's seat meanwhile -> A should be told
   the seat is not available and stay standing on the car / get off normally (never stuck).
4. A presses the normal **get-out key (X / B)** while kneeling -> back in the seat, then the normal get-out beside the car.
5. Hard crash / roll while A kneels -> A is thrown off (ragdoll) and can get up, walk, and get in again.
6. GM moves A (or the car) while A kneels -> A ends on the ground, can get in again.
7. A joins late (JIP) / B sees A kneeling after B joins late.
8. Toggle spam: A hammers U while getting in, getting out and switching seats -> never stuck, never floating
   (the SHS bugs). If anything sticks: note the time and send the server's console log.
8b. **Controller:** in a passenger seat **tap D-pad down once** -> drive-by starts (no compass / binoculars popping
   up); tap again -> back in the seat; **B** while kneeling -> back to the seat + normal get-out.
8c. **Controller, sitting normally in a passenger seat with the mod enabled:** **double-tap D-pad down -> compass**,
   **hold D-pad down -> binoculars** - exactly as without the mod, and neither starts drive-by. Also check K (compass)
   / B (binoculars) on keyboard. (Real gamepad presses cannot be simulated here; the single-tap toggle now has its own
   action `DBY_TogglePad` that shares D-pad down with the vanilla compass/binoculars instead of taking it over.)
9. Other soldiers can now stand on any vehicle and ride along up to 80 km/h (vanilla truck-bed limits, user decision) -
   check this feels OK and does not break anything else on the server.

## Roofed cars (sedan, S105 / Volga etc.) - new in v0.2
10. A in a rear seat of a sedan presses U -> A **kneels inside the car** (not on the roof), aims out of a window and
    fires while B drives; hard braking does not throw A around (cabin passengers get their own riding limits, 2.5 g).
11. While A kneels inside, **C walks up to the car** - C must not be able to walk into the cabin (low invisible walls),
    and other clients must not see glitches on that car. Then A presses U (back to the seat) -> the car is normal again.
12. Two passengers in the same sedan both in drive-by, then one leaves -> the other still kneels inside correctly.
13. A player who **joins while A kneels inside a sedan** (or comes into range later): his game must know the cabin too -
    he cannot walk into the car through the invisible walls, and nothing looks odd. (Built 2026-10-17: the state is now
    sent with the character to late clients; single-player can only simulate this.)

## Helicopter (UH-1H) - DISABLED BY DEFAULT (user 2026-10-17)
The vanilla helicopters' collision (hitbox) does not match the visual model, so `AllowHelicopters` is **false** by
default and the settings file carries a `Note_Helicopters` line saying so. Items 19 only apply if an admin enables
helicopters for a tested mod helicopter. Helicopter tests are skipped for now (user).
19. A in a UH-1H cargo seat presses U -> kneels inside (the vanilla UH-1H has its doors closed: he shoots through the
    door windows like in a sedan, grenades are blocked). B flies: lift-off, fast forward flight, turns, landing - A stays
    put and can fire the whole time. Then U back to the seat, normal get-out after landing.
20. Settings > Controls: a "Drive-By" category with "Drive-by on/off" (U / D-pad down); rebind it and check it works.

## RPG and grenades
17. Open car: A fires an RPG from the kneeling spot - another player standing behind A gets the vanilla backblast;
    A throws a grenade out of the car (select grenade, hold fire, release) - it lands outside.
18. Sedan: A fires an RPG out of the window (works in single-player; the backblast hits the car behind him).
    Grenades inside roofed vehicles: he can hold one, but the throw only happens when his aim points out of an
    opening (no part of his own vehicle within 2 m) - otherwise the throw button does nothing and a hint says
    "No room to throw here - aim out of an open door or window." Check that this feels clear, in a sedan (always held
    back) and in a UH-1H with the doors open (aim level out of the door; the door-gun mount bars can still knock the
    grenade back onto the sill - see README "Grenades in roofed vehicles").

## Server settings - new in v0.2
Written on the first start to the **server profile**: `<profile>/BunkernDriveBy.json`:
`AllowPistols`, `AllowRiflesAndEquivalent`, `AllowLaunchers`, `AllowThrowables` (all true), `AllowLandVehicles`,
`AllowBoats`, `AllowPlanes` (true), `AllowHelicopters` (**false** - vanilla helicopter hitboxes do not match the model,
see `Note_Helicopters` in the file), `AllowArmoured` (**false** - GM label TRAIT_ARMOR: BRDM-2,
BTR-70, LAV-25 and mods built on them), `AllowOwnVehicleDamage`, `AllowFriendlyFireInVehicle` (true = vanilla),
`AccuracyPenalty` (1.0; 0 = no movement sway, 2 = double). Read at the first drive-by after a server start.
14. Check the file appears on the DEV server and a change (e.g. `AllowLaunchers false`) takes effect after a restart.
15. In a BTR-70 / BRDM-2 passenger seat U is refused with a hint (armoured off by default).
16. `AllowOwnVehicleDamage false` / `AllowFriendlyFireInVehicle false`: shooting into your own car / its crew does
    nothing; with the defaults it behaves like vanilla.

## Not yet
Boats (detected, never tested - no vanilla boats); the Mi-8 and other fully enclosed helicopters untested.
