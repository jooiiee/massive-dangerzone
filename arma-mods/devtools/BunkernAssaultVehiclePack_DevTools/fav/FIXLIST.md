# Chenowth FAV - fix list (from the user's walk-around, 2026-10-12)

Collecting only - do not start fixing until the user says the list is complete.

1. Jerrycans on the rear ladder legs: use the game's own vanilla jerrycan model instead of the fal-generated one
   (user screenshot: the generated can looks yellow and lumpy). Vanilla: `Assets/Items/Fuel/Jerrycan_01/Jerrycan_01.xob`
   (prop prefab `Prefabs/Props/Civilian/Jerrycan_01_slot.et` - a slot prop on the vehicle).
2. Bag on the engine deck (fal duffel bag): use a bag from the game instead - the largest US one, i.e. the vanilla
   ALICE pack (`Backpack_ALICE_Medium_frame.et` / `_assembled`, the only US backpack in vanilla). Same for the second
   fal rucksack leaning on the gunner seat back.
3. Engine: replace the fal engine with one already in the game if one fits. Checked 2026-10-12: neither vanilla nor
   any installed mod has a standalone engine model (vanilla engines are part of each vehicle's body mesh; only an
   engine crane and an engine armour plate exist). Options when fixing: (a) model a simple VW flat-four in the Blender
   script (crankcase, 4 finned cylinders, fan shroud, carbs) with vanilla metal textures, (b) keep the fal engine and
   clean/retexture it with vanilla metal, (c) cover it with an engine-deck panel/guard so little of it shows.
4. Coil-over springs, front and rear (user screenshots: rear right from above, front right from the driver side):
   - Rear: the top end attaches to nothing - give it a mount on the frame (shock tower tube / bracket on the rear
     cage upright) so the top eye sits on steel.
   - Front: the coil-over collides with the bodywork (hood side panel). Fix by angling the rounded tower hoop (the
     tube loop rising above the hood edge) outwards, and re-aiming the coil-over between the lower A-arm and that hoop
     so it clears the panel.
   - Seen in the same shots: the shock shafts render bright white (they use the lamp-lens material) - give them a
     metal finish.
5. Steering wheel: DECIDED (user 2026-10-12): our own wheel, option (a) - NOT the Bakkie one. Use one from the game if possible. Checked 2026-10-12: vanilla has no standalone steering wheel
   model (each vehicle's wheel is part of its body mesh). The only separate ones are in the BUSHWAR Bakkie Pickup mod
   (`Assets/SteeringWheel.xob`, `SteeringWheel_BW.et`) - using it means a dependency + its reuse permission. Options
   when fixing: (a) a better procedural wheel (thicker rim, 3 spokes, hub, grip texture) as its own model on a steering
   bone so it turns with the steering (the M151A2 animation graph we already use animates its steering-wheel bone by
   name - check the bone name), (b) the Bakkie wheel if you want that dependency.
6. Fire extinguisher (behind the driver seat, user screenshot: the fal one looks torn): use the vanilla one,
   `Assets/Props/Civilian/FireExtinguisher_01/FireExtinguisher_01.xob`.
7. "Get in: Mk19" prompt sits low at the rear side of the cage (the side contexts door_l02/door_r02 at 1.20 m beside
   the old seat position). Move it up to the top-gunner seat where the user marked it (red marks, two screenshots):
   at the front edge of the raised seat, about cushion height + 0.3 m - roughly (±0.3, 1.40, -0.75) in vehicle space.
   Check the prompt in game from both sides.
8. Mk19 pintle: make the post (the pipe between plate and gun, red circle in the user's screenshot) shorter, as a
   COPY of the pintle model (own FAV_PintleMk19 model; the M249 keeps the current one). The mounting plate stays ON
   the gun bar (blue line = top of the gun bar crossbars) - i.e. undo the "plate hung 0.12 below the gun bar" change.
   In the copy, lower v_mount_jaw / v_mount_pitch (and with them the hand/weapon snap bones) by the amount the post
   is shortened (~0.12 m, pivot ~0.06 above the plate), so the hands still match the Mk19 grips.
9. Mk19 ammo can on the gun shows 7.62 / .50-style rounds sticking out (the belt box inherits the vanilla M2 box
   visual). Workaround (user: good enough for now): give FAV_Box_40x53_Mk19_32rnd a closed ammo box model instead.
   Candidate: vanilla closed can `Assets/Props/Military/AmmoBox/AmmoBox_762x51_200rnd/AmmoBox_762x51_200rnd.xob`
   (check size/position on the gun's magazine slot in a screenshot). Tell the Jackal session via the orchestrator -
   its Mk19 box has the same visual.
10. Top gunner: seating position is OK (user), but he does not hold the Mk19 - hands rest in his lap (user screenshot,
    left side). Likely causes, check in this order: (a) the M151A2 player animation set has no turret hand-IK state -
    the Rally Rebel's seated gunner uses the S105 graph (`S105.agr` + `S105_player.asi`, SeatType 1) and holds his
    M249: switch both FAV turrets to exactly that; (b) the grips are out of reach (~0.5 m above and ahead of his hips) -
    bring the gun/grips closer (item 8 lowers it) or move him forward. Also check the front M249 gunner holds his gun.
    Verify with a side close-up of each gunner.
11. Driver's feet stick out through the floor (user side screenshot: boot below the tub). Test 19 bone log: driver and
    M249 gunner ankles at 0.38 m (soles ~0.30), floor 0.44, skid plate 0.40; top gunner feet at 0.86 m in the air.
    SUGGESTED (not raising the seats: heads are at 1.36 m and the gun bar at 1.48 m is right above them):
    - footwells: floor sunk ~0.16 m (to ~0.28) under both front seats' feet, from the seat front to the pedals; the
      rest of the tub keeps 0.41 m clearance (footwells ~0.26 m); move the colliders / pedals with it;
    - top gunner: move the footrest to his feet - cross bar at ~0.80 m between the front seat backs;
    - test assertion: soles (foot bone - 0.08) above the floor; low side screenshot.
    Do item 10 (S105 animation set) first - its low-car pose may put the legs further forward; size the footwells after.
    USER (2026-10-12): try first - front seats (driver + passenger) back to the original backwards angle (12 deg
    recline), top gunner seat stays level. Note: the seat model's angle does not move the character's legs (the pose
    comes from the animation and the seat point), so check the feet in the bone log after; footwells remain the fallback.
12. Wheels/tyres from the base game instead of our own. Checked 2026-10-12, vanilla wheel radii: S105 0.295, S1203
    0.32, UAZ452 0.36, **M151A2 0.40**, **UAZ469 0.40**, M998 0.44, LAV-25 0.46 (FAV now 0.388). Best fit: the
    M151A2 wheel (US, same size): the FAV wheel prefab already inherits `M151A2_wheel_left_01.et` - drop our mesh
    override (vanilla tyre + rim + its own collider), use the left/right prefabs like the M151, sim Radius 0.40.
    Trade-off: the M151 tyre is narrower than the real FAV's wide off-road tyres. (Wider off-road/UTV wheels exist
    only in mods - WCS MRZR, Cougar MRAP - not used.)
13. M249 mount: front gunner position OK (user), but move the gun inwards. User's red mark (screenshot from the gunner's
    first-person view): mount centre straight ahead of the gunner, at the rear edge of the hood just above the dash
    (cowl) - roughly x 0.36 (= the gunner's seat line, now 0.48), forward ~0.62 (now 0.70), height ~0.93 (hood top at
    the cowl). Move the hood mounting plate with it and re-check the traverse limits (gun now closer to the driver).

