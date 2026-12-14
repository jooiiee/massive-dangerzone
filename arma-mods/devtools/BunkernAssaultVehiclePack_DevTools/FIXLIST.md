# Bunkern Assault Vehicle Pack - issue list

The pack (addon `BunkernAssaultVehiclePack`, created 2026-10-12) merges the Jackal MWMIK and the Chenowth FAV/DPV.
Numbers: **P** = pack items, **J** = Jackal (old JackalMWMIK FIXLIST numbers), **F** = FAV (old ChenowthFAV FIXLIST
numbers). Old per-vehicle lists are kept read-only in `jackal/FIXLIST.md` and `fav/FIXLIST.md`; edit only this file.
User order 2026-10-12: finish what the Jackal needs first, then the FAV.

## Pack

P1. **One Mk19 / M249 set for both vehicles** (user 2026-10-12: "feel free to reference the MK19 from the Jackal"). The
    FAV still uses its own copies (FAV_HGL_Mk19, FAV_Box_40x53_Mk19_32rnd, FAV_Ammo..., FAV_MagazineWellMk19,
    FAV_MG_M249_Mounted) -> switch the FAV turrets/trunk to the Jackal's JMK_ prefabs, delete the FAV_ copies and the
    second Mk19 box entry in the US ammunition catalog (now two boxes in the arsenal).
    *Built 2026-10-12 (templates + pack build, NOT yet validated - Workbench paused by the user):* FAV pintles use
    JMK_MG_M249_Mounted / JMK_HGL_Mk19_Pintle, FAV trunk uses JMK_Box_40x53_Mk19_32rnd (closed can); FAV_ weapon/ammo/box/
    AIBT/ammo-conf/magazine-well copies moved to fav/removed_P1/; one Mk19 box in the US arsenal. The copies were identical
    to the Jackal's except the box model, so FAV behaviour stays the same apart from the closed can.
    **Verified 2026-10-12 (validate 36 resources, 0 failures; -favtest=spawn 0 failures):** FAV M249 fired (200 -> 184),
    Mk19 fired (32 -> 26), trunk holds 6 x JMK_Box_40x53_Mk19_32rnd, race 176.7 vs S105 rally 177.7 km/h. **DONE.**
P2. **Server switch** (user): remove the old Jackal MWMIK mod from the server once the pack is published. The pack keeps
    every resource GUID of both old mods, so the pack must never be loaded together with JackalMWMIK or ChenowthFAV.
P4. GM spawn icons for the Jackal green/black and the FAV black/tan (approved photo setup, skill 5b; pointer parked at the
    window edge). **Done 2026-10-12:** photos in jackal/icons + fav/icons (Jackal 5 m, FAV 4 m), built as
    *_Preview_UI.edds, m_Image set on all four prefabs, validated (36 resources, 0 failures).

## Jackal

Collected 2026-10-10 after the first dev-server beta. Work on these outside gaming time.
"Prepared" = written in `gen/gen_prefabs.py` templates, NOT yet rendered into the addon (`gen.py`), compiled or tested.
"Built" = in the addon and compiled (2026-10-10 23:50, 16 resources, 0 failures), waiting for the game test.

### Mk19 (top gunner)

J1. **Mk19 grenades cannot be spawned** - beta log: "Can't spawn the projectile 'Ammo_Grenade_HEDP_M433NRPL.et' because
   it is replicated" (50x while firing). The mod's grenade is a UGL grenade (inventory item with replication); a
   box-fed gun may not spawn that. *Prepared:* own grenade `JMK_Ammo_Grenade_40x53_HEDP_M430.et` built like the vanilla
   25 mm HEIT (plain projectile + M433 warhead/explosion, 241 m/s), own ammo config, own box. Most likely the real
   reason the Mk19 does not fire. **Verified in the local test 2026-10-11:** 13 grenades in a 2.5 s burst,
   no "Can't spawn the projectile" errors, HUD shows M430 HEDP. (Before: **Confirmed in the beta:** aiming works, the counter drops (31/32) but no grenade
   comes out - the removed UGL muzzle type alone was not enough.) **User confirmed 2026-10-11: "it shoots ok now". DONE.**
J2. **Mk19 box problems** (mod's `Box_40x46.et`): replaces the vanilla inventory-magazine component with a plain item
   component, keeps the M2 box's belt animation on its own mesh, inherits through a file its rdb does not list.
   *Prepared:* own box `JMK_Box_40x53_Mk19_32rnd.et` on the vanilla M2 box base (mod's box model, no belt animation);
   trunk (12) and the ring's 5 reload boxes switched to it. **Built.**
J3. **Rearm at ammo trucks / support stations** - Mk19 box not in the US item catalog. *Prepared:* US "Ammunition"
   catalog entry (MACHINE_GUN / AMMUNITION, supply cost 40 - tune). **Built.**
J4. ~~**Mk19 sights**~~ - **works in the beta** (user: "Aiming now works"; eye 0.2 m behind the rear sight, the leaf
   sight with its range scale is in view). Only fine-tune if the user asks.
J5. **AI aiming with the Mk19** - the grenade uses the M433 ballistic table (77 m/s hand-held launcher); AI gunners
   will likely aim wrong at 241 m/s. **Built:** own table from `tools/gen_aibt.py` (drag model fitted to the vanilla
   M433 table); grenade drag 0.00016 -> ~2200 m max range like the real M430.
J6. **Mk19 box falls through the ground when dropped** - the mod's box model has no collision geometry. Options: own
   collider, or the vanilla M2 ammo can model.
   **User decision 2026-10-11: vanilla ammo box** -> the box now inherits the vanilla M2 ammo can model (collision).
   **Done (local test):** the can sits on the Mk19's left feed side. (Correction 2026-10-12: the scripted "drop" never
   dropped - a box spawned by script does not simulate; collision is confirmed by the missing "without geometry" warning.)
   2026-10-12 user: the open M2 can showed 12.7 mm cartridges -> now the CLOSED vanilla can (Magazine_100rnd_M2_Item.xob).
   **User approved 2026-10-11 ("looks alright for now"). DONE.**
J7. **Old mod boxes still fit our Mk19** (same magazine well) and would fire the broken grenade. Option: own magazine
   well class so only our boxes fit. **Built:** `JMK_MagazineWellMk19`.
J8. Log noise from the Mk19 mod's packaging ("Wrong GUID/name" for its textures, box model, picture) - harmless,
   the mod's own problem. Fallback if the mod keeps causing trouble: look at the "Deployable MK19" mod
   (`LLRgt13-DeployableMK19_69F7466AEB774CAE`, already downloaded) as an alternative source.

J24. **Mk19 aim-down-sights goes black** (user video 2026-10-11, 1st and 3rd person): the view tilts up under the leaf
    sight and ends inside the gun. Cause: the mod's zeroing generator (range marks 0.30 / 0.39 m above the rear-sight
    slider) tilts the ADS camera ~60 deg. Zeroing generator removed - still black in the local test. A/B: gunner
    attachment (gunner_idle vs. fixed) is not the cause. Next suspect *(testing)*: the mod's disabled SightsComponent
    on the weapon's TurretComponent - the vehicle ADS camera uses the turret's sights first; removed, so the Mk19 now
    follows the vanilla M1025 M2 path (weapon sights + empty CameraAdsAttachment).
    **Root cause found 2026-10-11:** the M2 parent's weapon animation graph moves the Mk19's sight bones (same names
    as the M2's). All sight points now hang on `w_turret_vertical` (+0.03 m to clear the top cover) - the local ADS
    test shows a level view along the gun, front post centred (testprofile/profile/JMK_mk19_9_mk19_ads.bmp).
    Proven with a reference ADS test on the M249 (works with the same method). **User confirmed on the server 2026-10-12: aiming works. DONE.**
J25. **Mk19 range zeroing** (follow-up to 24): with a plain sight line the gunner must hold over at long range. Add a
    working zeroing (ranges from the grenade's flight model, `tools/gen_aibt.py`) once 24 is confirmed.
    Prepared numbers (241 m/s, AirDrag 0.00016, Mass 0.34, eye 0.2 m behind the rear sight): elevation / zeroing mark
    above the sight line - 300 m 1.60 deg / 0.0056 m, 500 m 2.85 / 0.0100, 800 m 5.08 / 0.0178, 1000 m 6.87 / 0.0241,
    1500 m 12.83 / 0.0455. The mod's marks (0.30 / 0.39 m) are ~20x too high - that tilted the camera.
    Open question: the S105 session found that turrets ignore the weapon's per-range WeaponPosition; check whether
    FrontSightGLZeroingGenerator marks work on a turret before relying on them.
J20. **Top gunner does not turn with the ring** (beta screenshot). *Prepared:* gunner attached to `gunner_idle`, which the
    vanilla Humvee turret animation turns with the ring (was a fixed point on the mount). **Built;** gunner sits in
    the ring at the right spot (test log). **User confirmed on the server 2026-10-12: ring + gunner rotate. DONE.**
J21. **Mk19 fire mode shows "Single"** (beta HUD). *Prepared:* fire mode now inherits the vanilla full-auto config
    (325 rounds/min). **Verified:** fire mode Auto, 13 rounds in 2.5 s.

J26. **Catalog list** - the US catalog patch put the Jackal in the vanilla "Helicopters" list {60569780DC27DDBC}
    instead of "Vehicles" {60569780DE4EE17A} (spotted by the Sd.Kfz. 222 session, 2026-10-11). *Fixed* (validated).

J27. **Catalog entry ids shared with other mods** (found by the FAV session, 2026-10-11): gen.py hashed `{{id}}` from the
    output path only, so the Jackal, Sd.Kfz. 222 and A-29 catalog overrides got the same entry ids - one mod's entry
    replaced another's when loaded together. *Fixed:* gen.py now includes the mod name in the hash (skill copy);
    regenerated, the 3 shared ids are gone. **Published to the dev server 2026-10-12 (user). DONE.**

J28. **Rear passengers cannot look around** (user, server 2026-10-12). Cause: the rear seats set `ForcedFreeLook 0`;
    `CargoCompartment_Base.conf` has `ForcedFreeLook 1`, which is how passengers look around with the mouse.
    *Fixed (validated, not yet on the server):* override removed.

J29. **Dash compass** (user 2026-10-12: compass on the bracket plate on the windscreen frame; "use the Tucano compass",
    no dependency, new IDs). *Building:* copy of the A-29 standby compass - card texture (tools/make_compass_texture.py),
    card + black cup + lubber mark (blender/make_compass.py), JMK_CompassComponent turns the card with the vehicle
    heading (A-29 maths); slot "Compass" at (0.004 1.89 2.209), turned 24 deg towards the driver. Test: -jmktest=compass
    (real heading, forced 0 = N and 90 = E under the mark). A Silva-style ball compass stays an option for later.

J30. **Paint variants green + black** (user 2026-10-12). The tan is baked into the albedo (Color does not tint a BCRMap),
    so: `tools/recolor.py` repaints the tan of Jackal_A/B_BCR (hue 20-60, sat 0.15-0.6 - lamps and black parts
    untouched, shading kept) -> Jackal_A/B_Green/Black_BCR + materials; prefabs Jackal_MK19_M249_Green/_Black swap the
    body materials and use coloured wheel / roof ring / ring mount copies; in the US vehicle catalog. Green = olive NATO
    (66 77 54), black = dark grey-black (34 34 34). **Built + local test 2026-10-12** (-jmktest=paint, 0 failures):
    tan / green / black side by side (review/paint/JMK_paint_*.jpg). **User approved the colours 2026-10-12. DONE.**
    Follow-up: own GM icons for the two variants (they show the tan photo until then) -> P4.

### Front-left M249 gunner

J9. **UH-1H door-gunner pose (beta)** - check: body on the seat (expected slightly outboard / front edge), feet ~0.2 m
   above the footwell floor, hands on the grips. Tune the position; try the right-side UH-1H graph if the legs point
   the wrong way.
   2026-10-11: gunner lowered 0.13 m (pivot height was mis-added); left graph let the outboard boot poke through the
   left door panel -> switched to `M60D_UH1_Right` (boot now mostly inside).
   User review 2026-10-11 (leg still outside in one view): moved 0.23 m inboard and turned 20 deg toward the centre
   (PINTLE_GUNNER_YAW / PINTLE_GUNNER_IN) - legs inside in the test. Review: review/front_gunner_v2_*.jpg.
   **User approved 2026-10-11 ("looks OK in screenshot") and confirmed on the server 2026-10-12. DONE.**
J10. **M249 sight** - 0.1285 (value from the S105 on the same mount); confirm in game. **Verified in the local test 2026-10-11:**
    front post centred in the rear aperture (testprofile/profile/JMK_mk19_10_m249_ads_reference.bmp).
J11. Get-in / get-out for the M249 gunner from the left door: prompt position, exit position.
    User 2026-10-11: will review the get-in/out interaction spots in game - the marker screenshots did not help.
    User 2026-10-12 (server): get-in spots OK. Get-out was in the driver's lap (and the rear ones at the seats) -> new
    `exit_<door>` contexts = door spot moved 0.15 m (EXIT_IN) toward the centre, just inside the door; driver exit_r01,
    M249 gunner exit_l01, Mk19 gunner exit_l02/exit_r02, rear passengers exit_l03/exit_r03. *Built, not yet on the server.*
J23. **M249 floats above its mount** (user screenshot 2026-10-11, view from the front seats): the pintle post on the dash
    ends well below the gun and no cradle/yoke connects them - a part of the mount is missing, the MG looks like it
    is flying. Check the post height vs. `snap_weapon` / `v_mount_pitch` (`prep_jackal.py`) and whether the yoke
    slot model shows at all; the vanilla 6T5 has a cradle the gun sits in.
    Analysis: the black block around the gun front in the screenshot IS the yoke (on the pitch pivot, 0.181 above the
    plate); the post stopped at 0.105 and the yaw joint between them (v_mount_jaw, 0.1345) had no model.
    *Fix (building):* new `Jackal_PintleSwivel` sleeve on v_mount_jaw (turns with the gun) from the post top into
    the yoke base. Also found: the front gunner was placed 0.13 m too high (pitch height mis-added) - lowered.
    **FIXED locally:** close-ups show plate - post - swivel - yoke - gun as one mount (JMK_pintle_1..4).

### Vehicle

J12. **Sound warning spam while driving** - "Bone is not present" for `v_handbrake` and `v_starter_switch` (309
    warnings in ~1 min of driving, from the vanilla car sounds). Add both bones to the model (`prep_jackal.py`,
    needs a model rebuild) at the handbrake and ignition switch. **Verified:** 0 warnings in the drive test (was 309).
J13. Top gunner (ring) get-in / get-out and action prompt positions - check visually.
J16. Handling and speed - **user tested OK 2026-10-12. DONE.**

J22. Test harness: the scripted drive in `-jmktest=spawn` reports 0 km/h at 2660 rpm in gear 2, while the user drives
    the car fine by hand (dev server, 2026-10-10). Harness problem (AI driver / scripted throttle), not a car bug -
    fix the script if a scripted drive check is needed again. Switching the AI driver off did not help (still 0 km/h, rpm 2185) - left as a known harness limitation.

### Release (before going public)

J18. Multiplayer on the dedicated server: gunner poses seen by other players, both guns fire for everyone, rearm,
    trunk contents, enter/exit for all 5 seats.
    **DEV server 2026-10-12 (user's checklist via the orchestrator): other players see the gunner poses, both guns
    fire for everyone, get-in/out of every seat - OK. DONE.** (J3 rearm still untested.)
### Afterwards

J19. Chenowth FAV/DPV reuses this M249 + Mk19 setup -> now pack item P1.

## FAV / DPV

From the FAV session's handover (`fav/HANDOVER.md`, 2026-10-12). **User 2026-10-12: "The fav list is complete for now" -
fixing started.**

F1. Jerrycans on the rear ladder legs: use the game's own vanilla jerrycan model instead of the fal-generated one
   (user screenshot: the generated can looks yellow and lumpy). Vanilla: `Assets/Items/Fuel/Jerrycan_01/Jerrycan_01.xob`
   (prop prefab `Prefabs/Props/Civilian/Jerrycan_01_slot.et` - a slot prop on the vehicle).
   *Built 2026-10-12 (not yet tested in game):* vanilla Jerrycan_01.xob as model-only slot props (FAV_Prop_Jerrycan, slots JerrycanL/R), fal can removed.
F2. Bag on the engine deck (fal duffel bag): use a bag from the game instead - the largest US one, i.e. the vanilla
   ALICE pack (`Backpack_ALICE_Medium_frame.et` / `_assembled`, the only US backpack in vanilla). Same for the second
   fal rucksack leaning on the gunner seat back.
   *Built 2026-10-12 (not yet tested in game):* vanilla ALICE pack (Backpack_ALICE_Medium_item.xob) x2: one on a new see-through expanded-metal engine-deck rack, one against the gunner seat back; fal bag + rucksack removed.
F3. Engine: replace the fal engine with one already in the game if one fits. Checked 2026-10-12: neither vanilla nor
   any installed mod has a standalone engine model (vanilla engines are part of each vehicle's body mesh; only an
   engine crane and an engine armour plate exist). Options when fixing: (a) model a simple VW flat-four in the Blender
   script (crankcase, 4 finned cylinders, fan shroud, carbs) with vanilla metal textures, (b) keep the fal engine and
   clean/retexture it with vanilla metal, (c) cover it with an engine-deck panel/guard so little of it shows.
   *Built 2026-10-12 (not yet tested in game):* option (a): procedural VW flat-four (crankcase, finned cylinders, heads, valve covers, fan shroud + upright fan housing, generator + belt, carb, intake, exhaust) + transaxle, bare-steel material FAV_Steel; fal engine removed.
   User 2026-10-12: free online models are OK (CC BY fine) -> user's pick: Sketchfab 'Car Engine - Detailed - Low Poly' by Mikesmax_3 (CC BY, air-cooled Porsche flat-six, 269 k faces, 8 materials; strip wires/turbo, decimate to ~8-10k, scale ~0.75 into the bay), waiting for the user's download. The procedural engine stays until then.
   *Built 2026-10-12:* the user's download is in (fav/downloads/engine_mikesmax): blender/prep_downloads.py drops the transmission, wires (thickness < 1.2 cm), small and unattached parts, decimates to 16 k tris, turns it fan/muffler to the rear, scales it into the bay (0.68 x 0.67 m) and prep_fav.py joins it into the body; procedural VW engine, muffler, air cleaner, oil cooler off (build_fav.py DL_ENGINE). Credits in the addon README.
F4. Coil-over springs, front and rear (user screenshots: rear right from above, front right from the driver side):
   - Rear: the top end attaches to nothing - give it a mount on the frame (shock tower tube / bracket on the rear
     cage upright) so the top eye sits on steel.
   - Front: the coil-over collides with the bodywork (hood side panel). Fix by angling the rounded tower hoop (the
     tube loop rising above the hood edge) outwards, and re-aiming the coil-over between the lower A-arm and that hoop
     so it clears the panel.
   - Seen in the same shots: the shock shafts render bright white (they use the lamp-lens material) - give them a
     metal finish.
   *Built 2026-10-12 (not yet tested in game):* front hoops lean out to x 0.58, coil-overs stand outside the hood (lower eye on the lower A-arm, spring starts above the upper arm); rear top eyes on welded tabs at the mid vertical; shafts = FAV_Steel.
F5. Steering wheel: DECIDED (user 2026-10-12): our own wheel, option (a) - NOT the Bakkie one. Use one from the game if possible. Checked 2026-10-12: vanilla has no standalone steering wheel
   model (each vehicle's wheel is part of its body mesh). The only separate ones are in the BUSHWAR Bakkie Pickup mod
   (`Assets/SteeringWheel.xob`, `SteeringWheel_BW.et`) - using it means a dependency + its reuse permission. Options
   when fixing: (a) a better procedural wheel (thicker rim, 3 spokes, hub, grip texture) as its own model on a steering
   bone so it turns with the steering (the M151A2 animation graph we already use animates its steering-wheel bone by
   name - check the bone name), (b) the Bakkie wheel if you want that dependency.
   *Built 2026-10-12 (not yet tested in game):* own 3-spoke wheel (thick black rim, hub) as model FAV_SteeringWheel in a slot on bone v_steering_wheel with the vanilla M151A2 bone frame, placed at the M151 offset from the driver seat (0.005 0.374 0.352) so the M151 animation turns it and the hands reach it.
   *Tested 2026-10-12:* the driver's hands are on the rim (side shot review/fav_F2/FAV_7_detail_steering_side.jpg).
F6. Fire extinguisher (behind the driver seat, user screenshot: the fal one looks torn): use the vanilla one,
   `Assets/Props/Civilian/FireExtinguisher_01/FireExtinguisher_01.xob`.
   *Built 2026-10-12 (not yet tested in game):* vanilla FireExtinguisher_01.xob slot prop behind the driver seat; fal one removed.
   *Tested 2026-10-12:* the vanilla extinguisher is big (~0.6 m) - now standing on the floor behind the driver's seat instead of on the tub rail.
   User 2026-10-12: the vanilla extinguisher is a Russian model and the only hand-held one in vanilla/installed mods -> CC BY Sketchfab model by azzajess (US-style squeeze-lever, 1,775 faces), waiting for the user's download (NEEDS_USER).
   *Built 2026-10-12:* the user downloaded 'Fire Extinguisher - Game ready' by Risen (CC BY) instead: textures relinked, baked into one BCR texture, 0.45 m tall, own model FAV_Extinguisher in the floor slot behind the driver seat.
F7. "Get in: Mk19" prompt sits low at the rear side of the cage (the side contexts door_l02/door_r02 at 1.20 m beside
   the old seat position). Move it up to the top-gunner seat where the user marked it (red marks, two screenshots):
   at the front edge of the raised seat, about cushion height + 0.3 m - roughly (±0.3, 1.40, -0.75) in vehicle space.
   Check the prompt in game from both sides.
   *Built 2026-10-12 (not yet tested in game):* door_l02/door_r02 contexts at (+-0.30, 1.40, -0.75), radius 0.45 - check in game.
F8. Mk19 pintle: make the post (the pipe between plate and gun, red circle in the user's screenshot) shorter, as a
   COPY of the pintle model (own FAV_PintleMk19 model; the M249 keeps the current one). The mounting plate stays ON
   the gun bar (blue line = top of the gun bar crossbars) - i.e. undo the "plate hung 0.12 below the gun bar" change.
   In the copy, lower v_mount_jaw / v_mount_pitch (and with them the hand/weapon snap bones) by the amount the post
   is shortened (~0.12 m, pivot ~0.06 above the plate), so the hands still match the Mk19 grips.
   *Built 2026-10-12 (not yet tested in game):* plate back on the gun bar; FAV_PintleMk19.fbx (blender/make_pintle_mk19.py: no post, jaw/pitch/snap bones 0.12 lower, round trip verified) -> gun height unchanged (pitch 1.570).
F9. *(Solved by P1: the FAV now uses the Jackal's closed-can box; user 2026-10-12: "both vehicles use the ammo box with no rounds sticking out".)* Mk19 ammo can on the gun shows 7.62 / .50-style rounds sticking out (the belt box inherits the vanilla M2 box
   visual). Workaround (user: good enough for now): give FAV_Box_40x53_Mk19_32rnd a closed ammo box model instead.
   Candidate: vanilla closed can `Assets/Props/Military/AmmoBox/AmmoBox_762x51_200rnd/AmmoBox_762x51_200rnd.xob`
   (check size/position on the gun's magazine slot in a screenshot). Tell the Jackal session via the orchestrator -
   its Mk19 box has the same visual.
F10. Top gunner: seating position is OK (user), but he does not hold the Mk19 - hands rest in his lap (user screenshot,
    left side). Likely causes, check in this order: (a) the M151A2 player animation set has no turret hand-IK state -
    the Rally Rebel's seated gunner uses the S105 graph (`S105.agr` + `S105_player.asi`, SeatType 1) and holds his
    M249: switch both FAV turrets to exactly that; (b) the grips are out of reach (~0.5 m above and ahead of his hips) -
    bring the gun/grips closer (item 8 lowers it) or move him forward. Also check the front M249 gunner holds his gun.
    Verify with a side close-up of each gunner.
   *Built 2026-10-12 (not yet tested in game):* both turrets use the S105 agr/vehicle.asi + S105_player.asi (Rally Rebel setup), SeatType 1 kept.
   *Tested 2026-10-12:* the S105 pose (like the M151 one) never holds the gun - hands in the lap while idle, firing and with the player in the seat (bone log + side shots, review/fav_F1/gunners_sheet.jpg). M249 gunner -> UH-1H M60D door-gunner pose (Left graph) on the short pintle: both hands on the grips (bone log within 1 mm, review/fav_F1/m249_uh1_sheet.jpg). **User 2026-10-12: keep the Mk19 gunner seated without holding the gun (option A) - revisit later.** Option B (UH-1H pose + Mk19 ~0.39 m lower, below the gun bar) stays on record.
F11. Driver's feet stick out through the floor (user side screenshot: boot below the tub). Test 19 bone log: driver and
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
   *Built 2026-10-12 (not yet tested in game):* front seats reclined 12 deg (prep_fav SEATS 5th value); top gunner level. Feet to be checked in the bone log; footwells / footrest move remain the fallback.
   *Tested 2026-10-12:* the recline did not move the legs (as expected). Added footwells (floor sunk to 0.27) under the driver's and the M249 gunner's feet, pedals lowered into the driver's well, gear lever moved between the wells; top gunner footrest on a post at his feet (0.94). Bone log: all soles above their surface; no boots below the floor in the low side shots (review/fav_F2/).
F12. Wheels/tyres from the base game instead of our own. Checked 2026-10-12, vanilla wheel radii: S105 0.295, S1203
    0.32, UAZ452 0.36, **M151A2 0.40**, **UAZ469 0.40**, M998 0.44, LAV-25 0.46 (FAV now 0.388). Best fit: the
    M151A2 wheel (US, same size): the FAV wheel prefab already inherits `M151A2_wheel_left_01.et` - drop our mesh
    override (vanilla tyre + rim + its own collider), use the left/right prefabs like the M151, sim Radius 0.40.
    Trade-off: the M151 tyre is narrower than the real FAV's wide off-road tyres. (Wider off-road/UTV wheels exist
    only in mods - WCS MRZR, Cougar MRAP - not used.)
   *Built 2026-10-12 (not yet tested in game):* vanilla M151A2_wheel_left_01 / _right_01 prefabs in the slots, sim radius 0.40, final drive rescaled (3.7 x 0.40 / 0.295 = 5.02); own wheel prefab dropped.
   *Tested 2026-10-12:* race FAV 176.6 vs S105 rally 177.5 km/h, 0-100 6.0 s - unchanged with the M151 wheels.
F13. M249 mount: front gunner position OK (user), but move the gun inwards. User's red mark (screenshot from the gunner's
    first-person view): mount centre straight ahead of the gunner, at the rear edge of the hood just above the dash
    (cowl) - roughly x 0.36 (= the gunner's seat line, now 0.48), forward ~0.62 (now 0.70), height ~0.93 (hood top at
    the cowl). Move the hood mounting plate with it and re-check the traverse limits (gun now closer to the driver).
   *Built 2026-10-12 (not yet tested in game):* pintle at (0.36, 0.927, 0.665) on a plate just ahead of the cowl tube; traverse -60..100.
   *Tested 2026-10-12:* mount in place; the M249 now sits on the short pintle (UH-1H pose, see F10) - gun ~0.12 lower than with the old post.

## DEV server test round 2026-10-12 (user testing on the DEV server)

**User 2026-10-12: "The list is completed for now, start working" - fixing D1-D11 (D7 waits for the user's choice).**
Numbering D1, D2, ... (D = DEV round).

D1. **Get-out prompts too low** (user screenshot, seated view looking down at the door panel: "Get out" shows at knee
    height; wanted roughly at the red mark, well up on the inside of the door panel). Screenshot:
    review/dev_round/D1_getout_height.webp. Looks like the Jackal (door panel), applies to the get-out prompts in
    general (user: "prompts", plural) - the exit_<door> contexts sit at door-spot height; raise them.
D2. **FAV engine very small and misaligned** (user screenshot from behind: review/dev_round/D2_engine_small.webp). Notes:
    prep_downloads.py scales it to ENGINE_WIDTH 0.68 m (scale 0.626 of the real flat-six) - the bay between the frame
    rails is ~1.2 m wide, so it can be much bigger (real engine ~1.0-1.2 m wide); it is also turned ~8 deg (the drive
    axis from the transmission's principal axis gave 172 deg, not a clean 180) -> square it to the frame. The exhaust /
    heat exchangers under it render near-white (FAV_Steel too bright) - the same material makes the rear coil-over shafts
    white again in D3's screenshot (F4 asked for a metal finish, not white).
D3. **FAV jerrycans face the wrong way** (user screenshot, rear left: review/dev_round/D3_jerrycans.webp). They hang with
    the narrow side outward; turn them 90 deg so the wide face lies against the ladder legs / faces outward (slots
    JerrycanL/R in gen_prefabs.py PROPS, now Angles 0 +-90 0).
D4. **Replace the ALICE packs with the large field pack** (user: "IIFS Large Combat Field Pack" item picture +
    current rack shot: review/dev_round/D4_iifs_pack.png, D4_packs_now.webp). Vanilla: prefab
    Prefabs/Items/Equipment/Backpacks/Backpack_IIFS_FieldPack.et, model for the slot prop
    Assets/Items/Equipment/Backpacks/Backpack_IIFS_FieldPack/Backpack_IIFS_FieldPack_item.xob (FAV_Prop_ALICE ->
    swap the model in gen_prefabs.py PROP_MODELS; both slots PackDeck/PackSeat; recheck placement/angles).
D5. **Seat frames should be black, not the upholstery colour** (user screenshot, red outline on the top-gunner seat's
    back frame: review/dev_round/D5_seat_frame.webp; same seat model on all 3 seats). The fal seat ('seat2') is one mesh
    with one material (FAV_Seat, olive fabric) in prep_fav.py -> split its tubular frame from the cushions (loose
    parts / thin tube pieces, or the dark texels of the fal texture) and give the frame FAV_Frame. Note: FAV_Frame is
    repainted tan on the tan variant. **User: black on the tan FAV too** -> a separate unpainted black material for
    the seat frames (like FAV_EngineMetal), not FAV_Frame.
D6. **Steering wheel not lined up with its column ("rack")** (user screenshot, driver side: review/dev_round/
    D6_steering_column.webp). The column (body mesh, from the dash along STEER_COL) runs past the side of the rim
    instead of into the hub; the wheel (FAV_SteeringWheel on bone v_steering_wheel) sits at a different angle /
    position in game than in the Blender renders. Suspects: the bone frame (e_frame) as imported, or the M151A2
    graph's steering pose turning the bone about another axis. Check the bone in game (bone dump) and make column and
    hub meet (the column could also hang on the wheel bone).
D7. **Strange "shelf" between the front seats** (user screenshot: review/dev_round/D7_footrest_shelf.webp). It is the top
    gunner's footrest from F11 (flat plate 0.28 x 0.12 at 0.925 m on a post from the floor, build_fav.py
    'gunner_footrest'), placed under his feet in the S105 seated pose (soles ~0.94). Reads as a shelf. Options: a
    tubular foot bar welded to the cage / the gun-bar uprights instead of a plate on a post, or drop it (his feet then
    hang in the air). **User 2026-10-12: drop it entirely** -> removed from build_fav.py.
D8. **Use game ammo boxes instead of the fal-generated ones** (user screenshot, left shelf behind the driver seat:
    review/dev_round/D8_ammocans.webp). The fal 'ammocans' prop (prep_fav.py prop('ammocans' ...) at (-0.45, -1.10,
    0.81) Blender) -> vanilla US cans as model-only slot props, e.g. the closed M2 .50 can
    (Assets/Weapons/Ammo/.../Magazine_100rnd_M2_Item.xob, already used for the Mk19 box) x2, or
    Assets/Props/Military/AmmoBox/AmmoBox_762x51_200rnd/AmmoBox_762x51_200rnd.xob / AmmoBox_556x45_840rnd. (Same
    screenshot: the extinguisher is in place, red, behind the driver seat; coil-over shaft white again -> D2 note.)
D9. **FAV Mk19 aim-down-sights view far too high** (user comparison: Jackal OK review/dev_round/D9_ads_jackal_ok.webp,
    FAV high review/dev_round/D9_ads_fav_high.webp - the camera sits well above the receiver, looking over the gun).
    Both use JMK_HGL_Mk19_Pintle. Jackal: plain turret SightsComponent + sight points on the weapon's
    w_turret_vertical (J24). FAV_Pintle_Mk19.et sets its own turret SightsComponent on v_mount_pitch + MK19_EYE
    (0 0.356 -0.328), computed for the old pintle - make the FAV turret's sights match the Jackal ring's setup (or
    recompute the offset from the gun's real sight line). Side note seen in the Jackal shot: HUD fire mode reads
    "Single" (J21 set full auto) - check.
D10. **FAV needs to be faster** (user, DEV server). Now: S105 Rally Rebel drivetrain copy (130 kW / 170 Nm, 6 gears,
    final drive rescaled for the M151 wheels): 176.6 km/h after 25 s on the runway, 0-100 km/h 6.0 s (test 2026-10-12,
    same as before the wheel swap; earlier the user called the S105-rally speed "the expected speed"). Open: how much
    faster, and top speed and/or acceleration / off-road pull (gearing vs. power vs. tyre grip).
    **User: mainly the acceleration.** (Options: more torque/power, shorter lower gears, lighter mass, grip; keep the
    top speed roughly where it is unless the user asks. Target to agree: e.g. 0-100 km/h well under 6 s.)
    **User 2026-10-12: keep the sped-up version (150 kW / 235 Nm, gears 4.2 2.4 1.7 1.3 1.08 0.94), skip the race -
    the user tests it in game.**
D11. **Jackal Mk19 ammo box does not move with the gun** (user screenshot, ring gunner aiming: review/dev_round/
    D11_jackal_mk19_box.webp - the closed can stays put while the gun turns/pitches). The box is the weapon's
    magazine (JMK_Box_40x53_Mk19_32rnd, closed M2 can model); where it hangs comes from the weapon's magazine
    position / the M2 parent's bones (the inherited M2 animation graph moves bones by name, cf. J24) - hang it on a bone
    that follows the gun's pitch and yaw (e.g. w_turret_vertical, like the J24 sight fix). Check the FAV's Mk19 (same
    weapon) too.

D12. **Radio: vanilla AN/PRC-77** (user 2026-10-12: "yes, good idea") instead of the fal radio - model-only slot prop
    Assets/Items/Equipment/Radios/Radio_ANPRC77/Radio_ANPRC77_01_item.xob on the right shelf behind the passenger seat
    (fal one at Blender (0.47, -1.10, 0.81)); remove prop('radio') from prep_fav.py.
D13. **Seats: search free bucket seats online** (user: CC BY and also CC BY-NC are OK) for the user to download; replaces
    the fal seats (keep the seat points / poses; black frame like D5).
    Shortlist 2026-10-12 (Sketchfab, downloadable, game-sized; shown to the user to pick):
    Thrash Racing Seat (svzvx, CC BY, 13.8 k) 5b67b73caf994a798c2f2c6efed7c596;
    Bride low max racing seat (DarkAir3D, CC BY, 13.4 k, PBR textures) 9e3c2ff61888440087836b6093751907;
    5Star Sport Seat (KingMuffinGF, CC BY, 22.8 k) 7129d7637a0847eebe21691f7768b34e;
    Dubina Evo seat (anton.dubina, CC BY, 1.6 k, bucket on skids) f1bfaf34ed9b4a1c998f680de54ed87b;
    heavier: Recaro Speed Seat (sukimoto, CC BY, 71 k), Recaro Seat (kkkatochii, CC BY, 63 k).
    **User 2026-10-12: the Bride low max seat, recoloured BLACK** (red -> black via the texture, keep shading; frames black
    as D5); decimate to ~4 k tris per seat. Waiting for the user's download (glTF -> fav/downloads/seat_bride/).
D14. **Suggestion to show the user: vanilla M151A2 spare wheel + ALICE shovel** (user: "add these as a suggestion and show
    me"): spare = Prefabs/Vehicles/Wheeled/M151A2/VehParts/Wheels/M151A2_wheel_spare_01.et (RegisteringComponentSlotInfo,
    MergePhysics, like the M151A2), shovel = Assets/Items/Equipment/Accessories/ETool_ALICE/ETool_ALICE.xob as a model
    prop; screenshots, then the user decides.

**STATE AT SHUTDOWN 2026-10-13 (user paused testing for the night):**
- In the addon, BUILT + VALIDATED (42 resources, 0 failures, 23:46/23:52), NOT yet game-tested: D1 (Jackal get-out
  prompts +0.30 m, EXIT_UP), D2 (engine 0.85 m wide, squared 11.75 deg, rear -1.985, slimmer fuel tank, no procedural
  gearbox/diff, darker FAV_Steel), D3 (jerrycans 0/180), D4 (IIFS field packs, FAV_Prop_FieldPack), D5 (seat frames
  FAV_SeatFrame black, both paints), D7 (footrest removed), D8 (2 vanilla closed .50 cans), D10 (150 kW / 235 Nm, gears
  4.2 2.4 1.7 1.3 1.08 0.94 - user tests it in game, no race), D11 (Jackal Mk19 box on w_turret_vertical; jmktest mk19
  now also elevates the ring 0.35 rad for the "ring_turned" shot).
- Prepared in DevTools only (templates/scripts), NOT in the addon yet: D12 (vanilla AN/PRC-77 radio prop; fal radio
  removed from prep_fav.py - needs a Blender re-export of ChenowthFAV.fbx), D14 suggestion (M151A2 spare wheel flat on
  the hood, ALICE e-tool on the left tub side - show the user, they decide).
- NEXT: (1) jmktest:mk19 -> check D11 in ring_turned shot; (2) Blender build_fav + prep_fav (D12), pack/fav_build.ps1,
  add FAV_AutoTest details shots for radio / ammo cans / spare wheel / shovel / seat frames / jerrycans / packs (one
  complete .c edit, validate right after), favtest:details -> send the user close-ups incl. D14; (3) D6 steering column
  (in-game bone dump of v_steering_wheel vs its bind pose) and D9 FAV Mk19 ADS (try the Jackal-style turret sights)
  need probes; (4) D13 seat: waiting for the user's download (Bride low max, recolour BLACK, ~4 k tris each).
- Harness: game_test with -Extra "-noparkcursor" when the user is active ("run now"): cursor parking froze 2 launches.

**Test 2026-10-13 12:03 (favtest:details + jmktest:mk19, 0 failures, validate 44 resources / 0 failures, addon source
OK; pictures review/dev_round_fix1/):** D3 jerrycans wide face out OK; D4 IIFS packs on the rack OK; D5 seat frames
black, fabric olive OK; D8 two closed .50 cans OK; D12 vanilla AN/PRC-77 on the right shelf OK; D14 spare wheel flat
on the hood + ALICE shovel along the left tub side shown (user to decide); D2 engine bigger/squared (dark, behind the
jerrycans). D11: Jackal ADS view shows the closed can on the gun; the turned+elevated shot hid the gun behind the
gunner -> camera moved front-left, rerun. Cursor parking now only at camera moves + right before each shot (no 500 ms
loop). FAV_Props removed from the import plugin's body list (no fal parts on the body any more).
D11 rerun 12:07 (0 failures): front-left shot of the ring turned 1.2 rad + elevated 0.35 rad - the closed can sits on the
gun's left side and turns/tilts with it (review/dev_round_fix1/D11_ring_turned_front.jpg). **D11 fixed (local).**
D6 + D9 test 2026-10-13 12:22 (favtest:details 0 failures, validate 44/0, addon source OK):
- D6: the M151A2 graph had MOVED the bone named v_steering_wheel to the M151's own spot (-0.401 0.852 0.120); renamed
  sk_steering_wheel + vanilla steering_wheel_placeholder.pap proc anim -> bone and wheel now at the column end
  (-0.355 0.998 0.038), hands on the rim (review/dev_round_fix1/D69_steering_side.jpg). **Fixed (local); turning while
  driving still to see in game.**
- D9: sight camera in Mk19 weapon space now (0 0.4005 -0.607) = the Jackal's; ADS view matches the Jackal's
  (D69_player_mk19_ads.jpg). **Fixed (local).**


**D13/D14 work 2026-10-13 ~13:00:** D14 user decision: spare wheel stays (for now; wants an M249-gunner eye-level picture
-> favtest:details shot `spare_wheel_m249_gunner_eye` from the tan FAV), shovel on BOTH tub sides (`EToolR` slot,
0.70 0.70 -0.10, roll -90; shot `shovel_right`). D13: Bride seat downloaded (FBX + 4096 texture, no licence file; CC BY
per the Sketchfab page) -> fav/downloads/seat_bride; tools/recolor_seat.py (red -> dark grey keeping the shading, BCR
with roughness alpha, 1024 copy in the addon Data/FAV_SeatBride_BCR.png); blender/prep_seat.py (join, stand/rails/knob
-> FAV_SeatFrame black, 13.4 k -> 4 k tris, work/seat_dl.blend); prep_fav.py loads it instead of the fal seat2 (old
version prep_fav_before_D13.py). Seat points moved by <= 4 mm (crew poses unchanged). New material FAV_SeatBride
replaces FAV_Seat in the import plugin's body list. Renders: renders/seat_bride/ (sheet.jpg, in_fav_sheet.jpg).
Credits added (addon README + downloads/README).
Test 2026-10-13 12:55 (favtest:details, 0 failures, addon source OK, validate 44 / 0): black Bride seats in all three
spots, crew seated as before (no clipping seen in the side/player shots); EToolR on the right tub side mirrors the left;
M249-gunner eye view: the spare wheel lies low on the hood under the gun line (review/dev_round_D13/). D13 + D14 done
locally; spare wheel kept pending the user's look at the gunner view.
D14 final (user 2026-10-13): spare wheel DROPPED (blocks the M249 gunner) - Wheel_Spare_01 slot removed from
gen_prefabs.py; shovels stay on both sides.
D15. (user 2026-10-13, after the D13 pictures: "seat looks good") Rear packs: ONE field pack on the engine-deck rack,
    turned 90 deg to the vehicle - PackSeat (against the gunner seat back) removed, PackDeck at 0 1.10 -1.62, Angles 0 90 0.
D16. (user 2026-10-13, photo of a real FAV) Two smaller bags hung on the cage sides at the rear upper corner: vanilla ALICE
    medium item packs PackLeft/PackRight at -+0.55 1.72 -1.35, Angles 90 +-90 0 (stood up, back panel to the cage; item
    model orientation read from the xob bounds, not yet seen in game). Rack pack (D15) kept.
D17. (user 2026-10-13) Jerrycans OK (prop + orientation) but mounting off: moved forward + inward (+-0.595, z -1.80).
    Ammo cans rotated 90 deg (model long axis is X: at yaw 0 the two overlapped) -> side by side on the left shelf.
Test 2026-10-13 19:36 ("run now", -noparkcursor; favtest:details 0 failures, validate 45 / 0, addon source OK;
review/dev_round_D17/): D14 hood clear; D15 one pack on the rack; D16 ALICE packs stand upright outside the cage behind
the Mk19 gunner, fronts out (the xob-bounds orientation guess was right); D17 jerrycans closer to the ladder legs, ammo
cans side by side fore-aft on the shelf. Awaiting the user's look.
D16 fix (user 2026-10-13: side packs hung upside down): the ALICE item top is its -Z -> Angles -90 -+90 0.
D18. (user 2026-10-13) Ammo cans clip ("double width?"): no - two single .50 cans (30x16x19 cm) side by side, the outer one
    through the rear coil-over that crosses the shelf. Now stacked on the free inner half (x 0.40, y 0.808 / 1.000).
D19. (user 2026-10-13) Radio mounted strangely + clips: the PRC-77 item model lies on its back with a 0.9 m antenna (bounds
    0.41 x 0.48 x 1.2 m); upright it needs 0.41 x 0.45 m floor - does not fit the 0.20 m free shelf. Asked the user for a spot.
D20. (user 2026-10-13) Raise the M249 5-10 cm? - answered: the UH-1H pose hangs the gunner from the gun, so the passenger
    seat must rise by the same amount (Blender re-export) and the head clearance under the gun platform checked.
Cursor parking (orchestrator rule 2026-10-13): ParkCursor now traces the 4 corners + 4 edge midpoints from the current
    camera and parks on the first one over terrain/sky/nothing; always on for screenshot runs incl. run now.
    -> D19 user decision: radio REMOVED for now (may be added back later); slot commented out in gen_prefabs.py.
    -> D20 user 2026-10-13: "try 5 cm" - M249 plate on a 5 cm riser (build_fav.py M249_RISE), PINTLE y 0.977, passenger
       seat base 0.49 on two 5 cm seat-rail risers; seat point 0.60 -> 0.65 (old build_fav_before_D20.py).
Test 2026-10-13 20:05 + 20:11 (run now, parking ON; favtest:details 0 failures, validate 45 / 0, addon source OK;
review/dev_round_D20 + D20c): D20 M249 gunner + gun 5 cm higher, hands on the grips, helmet up between the gun-platform
tubes (user to judge in game); side packs upright; ammo cans stacked; radio gone. Pointer: per-shot spot + park after the
camera move -> 0 info cards in 30 shots (D20c). User 20:13: "prepare a good enough push to dev now".
D21. (user DEV test 2026-10-13, rear-view screenshot) Right jerrycan the wrong way (spout end to the rear) -> yaw 0 like the left.

**DEV round 2 (user testing on the DEV server 2026-10-13 evening; collect mode - "don't start working on bugs yet, just log them"):**
E1. (= D21, changed before the collect-mode order, NOT tested) right jerrycan the wrong way -> yaw 0 like the left.
E2. Side bags hang too high: lower edge should be at about the user's red line (just above the rack, est. y ~1.25;
    now ~1.46 -> bag origin 1.72 -> ~1.50).
E3. Mk19 ammo can (Jackal + FAV, shared JMK box/weapon) not aligned with the gun's can rack (cradle): the closed .50 can sits
    tilted/offset inside the frame - seen from the gunner's view (user screenshot 2026-10-13). MagazinePosition is
    PivotID w_turret_vertical, Offset -0.3017 -0.2119 0.1355, Angles 0 0 17.9 (D11) - align the can to the cradle.
   (verified by the user on DEV 2026-10-13: D1 Jackal get-out prompts OK - closed)
E4. FAV M249 gunner: new pose + seat (user 2026-10-13, gunner first-person screenshot: the view sits right behind the
    gun-platform tube, "very bad when not aiming down sight"). Use the pose the Mk19 gunner uses (seated S105 car pose,
    SeatType 1 - its hands do not hold the gun, accepted for the Mk19 until revisited), adjust the seat and seat position,
    and lower the head / first-person viewport SIGNIFICANTLY so the non-ADS view passes under the gun platform. Verify
    with an eye-height log + gunner first-person screenshot (not ADS). Likely undoes D20 (gunner + gun 5 cm higher).
E5. FAV top (Mk19) gunner seat: recline it backwards so its angle matches the front seats (prep_fav.py SEATS gunner
    recline 0 -> 12 like driver/passenger); re-check the Mk19 gunner's seated pose/position on it afterwards.
E6. FAV engine (downloaded flat-six) has missing pieces in the middle, seen from the rear (user screenshot 2026-10-13):
    holes/see-through gaps between fan housing and cylinders. Suspects: prep_downloads.py loose-part filters (THIN /
    THICK / MIN_PART / cluster) dropping real parts, collapse-decimation (269 k -> 16 k) shredding thin sheets, or
    one-sided faces culled from behind. Compare renders before/after each filter step; maybe raise ENGINE_TRIS.
E7. Jerrycans need a visible mounting bracket (user 2026-10-13): a holder/cage inspired by the ammo-can cradle on the Mk19
    (open sheet-metal frame with cut-outs, straps around the can), welded to the ladder legs; build it in build_fav.py
    (both sides), sized to the vanilla Jerrycan_01 (0.16 x 0.52 x 0.37 m) at its new spot (E1/D17 positions).
E8. FAV Mk19 must be able to aim further down (user 2026-10-13): now LimitsVert -10 35 (gen_prefabs.py Mk19 turret);
    lower the depression limit (e.g. -20..-25) and check the barrel/ammo can/gunner don't clip the gun bar or roof tubes,
    and how far down it can go over the hood and to the sides.
E9. Mk19 occasionally opens some kind of RANGING SIGHT (user, DEV server 2026-10-13); when it happens it happens on BOTH cars
    (Jackal + FAV) at the same time; trigger unknown. Investigate: source mod (Mk19 Vehicle Mounted on M1025) sight
    components vs our JMK_HGL_Mk19_Pintle (SightsComponent / SCR_2DSightsComponent / 2D optic with a range table, zeroing or
    zoom input, ADS toggle vs hold), shared static state or a shared prefab/config instance (both cars at once -> one
    shared object, e.g. a sight/zoom config or a replicated weapon state), and what input could switch it (zeroing keys,
    zoom, optic mode toggle). Reproduce with a test, then decide whether it is the source mod or our implementation.
   (D10 verified by the user on DEV 2026-10-13: FAV speed / acceleration good - closed)
E10. FAV needs a LOT more grip when braking and turning (user, DEV 2026-10-13); keep speed/acceleration as they are.
    Look at: tyre config (vanilla M151A2 VehicleSimulationTire / Pacejka friction, lateral + longitudinal grip),
    wheel/tyre widths, centre of mass height, brake torque + brake balance, anti-roll, mass. Test with a scripted
    braking distance + steady-turn (skidpad) run before/after.
E11. Jackal (and check the FAV): no interaction point to REMOVE A CASUALTY (unconscious/dead crew, user screenshot of the
    Jackal driver, DEV 2026-10-13). It should sit at the same spot as that seat's get-in prompt. Check the vanilla
    remove-casualty user action (SCR_RemoveCasualtyUserAction or similar) on each compartment / in ActionsManager and
    give it the get-in context of every seat (driver, passengers, gunners), on both vehicles.
    E8 addendum (user 2026-10-14): the same "can't aim far enough down" also on the S1203 Rally Rebel Mk19 (Bunkern Modded
    WZ Vehicles, other session). Investigate whether the limit comes from each vehicle's turret config (LimitsVert on
    our JMK/Rally turrets) or from the Mk19 itself (source mod weapon/turret prefab, its own LimitsVert or the inherited
    M2/6T5 base, animation .pap range, sight). Compare Jackal ring, FAV pintle, Rally S1203 mount; report to the Rally session.
    E8 RESULT (probe -jmktest=mk19aim / -favtest=mk19aim, 2026-10-14 02:36, 0 failures): the Mk19 itself does NOT clamp
    depression - each turret stops exactly at its own SCR_/TurretControllerComponent LimitsVert: Jackal ring -25 (inherited
    vanilla M1025_gun_mount via the Mk19 mod's mount; H -20..20 relative to the ring), FAV -10 (our FAV_Pintle_Mk19),
    Rally S1203 -20 (Bunkern Modded WZ Vehicles BVM_S1203_MG_Mount_Mk19.et, LimitsVert -20 10). Fix = per-vehicle
    LimitsVert; FAV: check the barrel clears the gun-platform front crossbar (Z_GUN 1.48, y 0.12) before going deeper.
    E9: sight bones (w_sight / w_sight_slider, M2 graph "SightElevation" unfolds the leaf at >= 0.1) stayed folded in
    idle / forced aim / firing / player ADS - not reproduced yet; need the user's screenshot of the "ranging sight".
    E3 FIXED (2026-10-14 02:47, -favtest=mk19can, user watched the run: "looks good"): JMK_HGL_Mk19_Pintle MagazinePosition
    Offset -0.3017 -0.2119 0.1355 -> -0.2817 -0.1469 0.1155 (6.5 cm up, 2 cm back, 2 cm in); shared -> Jackal, FAV, Rally S1203.
    E9 FOUND + FIXED: the "ranging sight" = the Mk19 model's own leaf sight (300-1500 m scale) on the M2 bones w_sight /
    w_sight_slider; bind pose = UP, the inherited M2 graph folded it (SightElevation) only while it ran -> up on some guns
    (unmanned / not animating), folded on others. SightElevation now bound to an unused signal -> consistently UP in every
    state (Jackal probe 03:10: follows the gun pitch, up in idle/aim/firing/ADS; ADS view looks through the leaf window).
    User 2026-10-14: "keep it up if it's consistently up"; asked whether the leaf can give range settings (zeroing) -
    proposed as a new item (ranges + ADS eye behind the leaf aperture + slider bound to zeroing), awaiting go.
    E9 user decision 2026-10-14: "fold the sight down for now (very far from correctly zeroed; ranges maybe later)".
    Fold = new proc anim Assets/Weapons/JMK/JMK_Mk19_LeafFold.pap/.siga (exact copy of vanilla anims/proc/turret.pap
    + .siga, inputs renamed to never-set signals -> defaults Traverse 0 / Elevation +90 act as constants) on the weapon's
    ProcAnimComponent, BoneNames {"w_sight_slider" "w_sight"}; generated by jackal/gen/gen_prefabs.py (sources in
    jackal/proc/), gen.py META_CLASS got .pap/.siga. Built + validated 03:16; game check (favtest:mk19can rear shot
    + jmktest:mk19aim) was running at shutdown.
E11 DONE (prefabs, not yet seen in game): remove-casualty actions with contexts = the seat's get-in contexts, IDs of the
    vanilla seat configs (pilot interior {5D528254D8CE5491} "driver", exterior {61089D5E93B44D65} door+"driver"; turret
    interior {5D56867A46DBE769}): Jackal driver + M249 gunner (rear seats + Mk19 ring already had them), FAV driver +
    M249 + Mk19 gunner (only exterior before). Check in game: walk to a seat with a dead/unconscious occupant.

**STATE AT SHUTDOWN 2026-10-14 ~03:25:** E3 + E9-fold + E11 in the addon, validated 45/0 (03:16). Remaining list (user:
"wait with the rest"): E1 (jerrycan yaw done, untested), E2 side bags lower, E4 M249 gunner pose/view, E5 top seat
recline, E6 engine holes, E7 jerrycan brackets, E8 FAV LimitsVert -10 (needs gun-platform clearance), E10 FAV grip.
Possible new item: Mk19 leaf-sight ranges (user: maybe later). Rally session owns the S1203 -30 depression + roof seat.
E12. (user 2026-10-14, for tomorrow) Look into REMOVING the Mk19 leaf sight entirely ("I don't really like it"). Ideas:
    (a) proc anim that also TRANSLATES w_sight (+ slider) down into the receiver so it is hidden (vanilla paps have
    TranslateMake/TranslateSet; same constant-signal trick as JMK_Mk19_LeafFold), (b) check whether the Mk19 mod's other
    model Mk19_no_Pantle.xob lacks it or whether the leaf is a separate mesh/material that could be hidden (material swap
    to Default_Transparent.emat via MeshObject Materials, like the Rally S1203 mount does) - (b) is the cleanest if the
    leaf has its own material. Applies to the shared JMK_HGL_Mk19_Pintle (Jackal, FAV, Rally S1203).
    E12 recon (2026-10-14): Mk19.xob has a separate material "Mk_19_Sight" (Assets/Models/data/Mk_19_Sight.emat, own BCR/NMO
    textures) next to Mk19_base -> route (b) looks possible: MeshObject {CFBAA4B701F95D69} Materials { MaterialAssignClass
    SourceMaterial "Mk_19_Sight" AssignedMaterial Default_Transparent.emat } on JMK_HGL_Mk19_Pintle. Check in game what else
    uses that material (front post / sight base?) before deciding; if only the leaf, also drop the fold proc anim.
    E12 user idea (2026-10-14): replace it with the sight used on the Sd.Kfz. 222 / "My little tank" (other sessions' mods):
    look at how their turret sights are built (SdKfz222: iron sight + SCR_2DSightsComponent scope, SKZ_TurretIronSightDefault.c;
    tank session: ask) and whether one fits the Mk19 (2D scope reticle vs a modelled sight), then propose.
E12 IN PROGRESS 2026-10-14 16:10 (user: "use the 222 iron sight, single sight mode, borrow its sight model (copy), hide the leaf"):
    leaf material Mk_19_Sight -> Default_Transparent; front sight = copy of the 222 post with ears (x1.3) on the receiver
    front (jackal/blender/build_mk19_frontsight.py -> Assets/Weapons/JMK/JMK_Mk19_FrontSight.fbx, FAV import plugin,
    slot FrontSight on w_turret_vertical); sight line eye 0 0.150 -0.539 -> post tip 0 0.1407 0.1185, zero 150 m.
E12 DONE (SP) 2026-10-14 16:08: build (import incl. JMK_Mk19_FrontSight.xob, validate 46 resources / 0 failures) +
    favtest:mk19can + jmktest:mk19aim (both 0 failures, addon source = Workbench project): leaf sight invisible, 222-style
    post with ears on the receiver front, Jackal player ADS looks over the post (post tip at the view centre). The leaf-fold
    proc anim + SightElevation unbinding stay in (harmless, hidden leaf). Also covers E3 + E11 (prefabs loaded, no errors).

**DEV round 2 work started 2026-10-14 ~16:30 (user via orchestrator: "start working on the FAV problem list"):**
- E2 side bags origin 1.72 -> 1.50 (lower edge ~1.25).
- E4 M249 gunner: seated S105 pose (SeatType 1, S105 graph) anchored to the passenger seat (offset seat+0.02 from the
  pintle, like the Mk19 gunner); passenger seat base 0.49 -> 0.39 (point 0.55, expected eye ~1.38 < crossbar 1.48);
  D20 seat risers removed (gun keeps its riser).
- E5 top gunner seat recline 0 -> 12 deg (seat point now 0 1.076 -0.983).
- E6 engine: ENGINE_TRIS 16000 -> 36000 (collapse decimation tore the sheet shells), rotation (11.75) + scale (0.701)
  frozen to the approved D2 values; tried keeping long thin parts (BIG_PART) - only added stray bits, off.
- E7 jerrycan cradles in build_fav.py (tray + lips, corner posts, top rails, X brace + strap on the outer face).
- E8 FAV Mk19 LimitsVert -10 -> -25 (clearance to the gun-platform crossbar to check in the side shot).
- E10 tyre friction 1.05/0.88 -> 1.4/1.25; favtest:spawn now logs braking (mean decel) + full-lock turn (lateral g)
  vs the S105 rally / M151.
RESULTS 2026-10-14 17:20-17:35 (validate 46/0; favtest:details, mk19aim, spawn - all 0 failures, addon source OK;
review/dev_round_E/): E1 both jerrycans same orientation in their new cradles (E7); E2 bags lower edge at the rack;
E4 M249 gunner seated car pose, head bone 1.41 -> 1.23, first-person view passes under the gun-platform crossbar
(pov_seat2), hands in the lap (accepted); E5 top seat reclined, Mk19 gunner head 1.76 (roof 2.02); E6 engine 36k tris,
no torn shells; E8 Mk19 reaches -25 deg, no clipping seen in the side shot; E10 brakes: FAV 1.06 g -> 1.63 g (S105 rally
1.55-1.68, M151 0.88-0.98) after BrakeTorque 1700/1150 (the S105 wheel configs on the bigger r 0.40 wheels gave 30 %
less force); full-lock turn at 50 km/h: FAV ~1.4 g steady (max 1.88) vs S105 rally ~1.25 g (max 1.37); top speed
187 km/h, 0-100 5.2 s unchanged. ALL E items done (SP); in-game feel to be checked by the user on DEV.

## DEV round 3 (user in game on DEV, 2026-10-14 evening)
- **G1** FAV Mk19 has two pintles - keep the forward one (green post = part of the source mod's `Mk19.xob`; the mod's
  `Mk19_no_Pantle.xob` lacks it), remove the rear one (= OUR F8 `FAV_PintleSwivel` + `FAV_PintleYoke`, the Jackal's 6T5-style
  M249 pintle copy) and move the mounting plate under the green post.
  IN PROGRESS: swivel/yoke slots removed from `FAV_Pintle_Mk19`; turret yaw axis moved onto the green post, pitch pivot to
  its top (gun stays where it was); plate now under the crossbars, below the post foot. Note: the post is part of the gun
  model, so it still pitches with the gun (foot swings at full elevation/depression, as on the Jackal / source mod).
- **G2** FAV front seats have double get-in points - keep only the lower (side) ones. IN PROGRESS: the seat contexts
  `driver` / `pintle_gunner` (0.75 above the seats) removed from the get-in and exterior remove-casualty actions; still
  used for get-out / switch seat / interior remove-casualty.
- **G3** FAV side ALICE packs hang freely - two crossbars per side across their backs (user's red lines), mid vertical
  tube -> ladder outer rail at ~1.35 and ~1.57. IN PROGRESS (build_fav.py).
- **G4** No interact point for switching seat to the driver when already in the FAV. INVESTIGATING: new `-favtest=seats`
  (driver seat empty, player in the M249 / Mk19 seat, vanilla UAZ PKM gunner as reference) logs the driver switch-seat
  action (shown/performable), seat contexts (distance, view angle, line of sight) and the interaction handler's lists.
  CAUSE (favtest:seats 2026-10-14 23:27): the driver's switch-seat action is shown + performable from both gun seats (like
  the vanilla UAZ PKM gunner), but our seat contexts sat at head height (seat + 0.75, radius 0.35): each occupant's eye
  was 6-7 cm from his OWN seat's context, so the view never reached another seat's. FIX: driver / pintle_gunner / gunner
  contexts at seat level (seat + 0.25, 0.10 forward, radius 0.3; vanilla UAZ driver context 0.99, r 0.3). In-game check.
- **G5** FAV engine still missing many parts and misaligned (blue = chassis, red = engine on the user's rear shot). The
  downloaded model is square to its own axes (fan + muffler at -Y = rear, exhaust symmetric about x 0): the PCA turn +
  the 11.75 deg "squaring" turn skewed it and the bbox centring shifted it. Plan: keep every part except the
  transmission, no turn, centre on the model's symmetry plane, decimate less.
  DONE in the model (prep_downloads.py): 7 of 8 source meshes (all but 'Tnsms'), 206 k -> 70 k tris, no turn, x centred
  on the symmetry plane; Blender check: level and centred between the frame verticals. The cables that ran to the car
  body now hang forward to y -0.81 (under the top-gunner seat) - user to judge.
- **G6** FAV high beams should light all four front lamps. DONE (gen): HiBeam slots added on the two inner lamps.
- **G7** Jackal needs more torque for climbing steep hills. DONE (gen): 150 kW / 600 Nm -> 220 kW / 1100 Nm (real Jackal
  2 Cummins), clutch 650 -> 1200 Nm. Feel on hills to be checked in game.
Build + tests 2026-10-14 23:19-23:30: import + validate 46 resources / 0 failures, favtest:seats / mk19aim / details all
0 failures, addon source = Workbench project. Mk19 limits still -25/+35, ADS ok. Note: in the first mk19aim shot (t 6 s)
the FAV body was not drawn yet (wheels/crew/props only), 2.5 s later it was - watch for streaming of the heavier body.
RESULTS 2026-10-14 23:35-23:40 (validate 46/0; favtest:seats + favtest:g13 0 failures, addon source OK;
review/dev_round_G/): G1 rear post gone, the Mk19 stands on the green post, its foot on the plate between the crossbars
(right side + top view); the post tilts with the gun at -25/+35 (foot swings, expected). G3 bars across both pack backs.
G4 own seat context now 0.53 m from each gunner's eye (outside r 0.3), driver context in the clear from the Mk19 seat.
G5 engine square + centred from the rear. G6 10 light slots, presence + hi beams on. All G items done (SP); in-game
checks on DEV: switch-seat prompt, hi beams at night, Jackal hill climb, engine cables, Mk19 post at full depression.
- **G5b** (user 2026-10-15, red marks on review/dev_round_G/G5_render_engine_rear.png): remove the flying coil bracket
  (left), canister (upper right), cable connector (lower right) + their cables; "find the missing cylinder block".
  CAUSE of the hollow middle: the source object 'Tnsms' holds the crankcase + both cylinder banks, not only the gearbox.
  DONE in prep_downloads.py (not yet imported/tested in game): every source object split into loose parts and classified -
  gearbox (Tnsms parts forward of the crankcase flange y -1.415), marked (projected into the user's ellipses), cables
  touching them, forward car parts (cables to the body, pedal/shifter, transmission mount bar), wires hanging past the
  sides; colour-coded check copy work/engine_dl_classified.blend. 8320 of 11935 parts kept, 70 k tris, x +-0.376.
  Comparison with the V8 candidate the user likes ("Animated Engine V8", Sketchfab b0dbf778..., CC BY, frame 1 frozen by
  blender/prep_v8.py): review/engine_compare/compare_*.jpg (blender/compare_engines.py). User to choose.
- **G5c** (user 2026-10-15: "I like the looks of the V8, feel free to lower it a little bit" + muffler idea): FAV engine =
  "Animated Engine V8" (Sketchfab b0dbf778b81e4afba4edf11336e2a099, CC BY; credit in downloads/README.md still to add)
  via blender/prep_v8.py: frame 1 frozen, crank fore-aft, belt/fan end to the rear, 0.78 m wide, bottom 0.402 (4 cm below
  the Porsche's), top 1.014 (rack tube underside 1.074); each forward-facing exhaust cone capped with a plate + 18 mm pipe
  (3 cm straight, then 45 deg down); 70 k tris, box UVs. prep_fav.py ENGINE_CHOICE = 'v8' (Porsche still selectable).
  Blender renders: review/engine_compare/v8_*.png, v8_exhaust_sheet.jpg. Awaiting the user's OK before the Workbench
  import + game test.
**Paused 2026-10-15 (user: "stop work for now, save everything").** State: all G5b/G5c work is in the DevTools scripts +
work/*.blend and the addon's FBX sources (ChenowthFAV.fbx now holds the V8); the addon's built ChenowthFAV.xob is still
the 2026-10-14 23:19 build (Porsche with all parts, = the tested DEV-ready state). Next: user OK on the V8 exhaust ->
pack/fav_build.ps1 (import + validate) -> favtest:g13 close-ups -> add the V8 credit (author from the Sketchfab page) to
fav/downloads/README.md and the addon README.
G5c RESULTS 2026-10-15 12:39-12:52 (resumed by the user): V8 imported (ChenowthFAV.xob rebuilt), validate 46 resources /
0 failures, favtest:g13 + details 0 failures, addon source = Workbench project. Rear views show the V8 under the rack
(review/dev_round_G5c/). The two new low exhaust close-ups failed (camera behind the trailing arm / rear wheel, GM info
card open) - the capped cones sit inboard of the rear wheels and are hardly visible in game; Blender renders show them.
Credits: addon README + downloads/README.md now name "Animated Engine V8" by meeww (CC BY 4.0).
