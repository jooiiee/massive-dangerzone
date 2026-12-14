# Jackal MWMIK - issue list

Collected 2026-10-10 after the first dev-server beta. Work on these outside gaming time.
"Prepared" = written in `gen/gen_prefabs.py` templates, NOT yet rendered into the addon (`gen.py`), compiled or tested.
"Built" = in the addon and compiled (2026-10-10 23:50, 16 resources, 0 failures), waiting for the game test.

## Mk19 (top gunner)

1. **Mk19 grenades cannot be spawned** - beta log: "Can't spawn the projectile 'Ammo_Grenade_HEDP_M433NRPL.et' because
   it is replicated" (50x while firing). The mod's grenade is a UGL grenade (inventory item with replication); a
   box-fed gun may not spawn that. *Prepared:* own grenade `JMK_Ammo_Grenade_40x53_HEDP_M430.et` built like the vanilla
   25 mm HEIT (plain projectile + M433 warhead/explosion, 241 m/s), own ammo config, own box. Most likely the real
   reason the Mk19 does not fire. **Verified in the local test 2026-10-11:** 13 grenades in a 2.5 s burst,
   no "Can't spawn the projectile" errors, HUD shows M430 HEDP. (Before: **Confirmed in the beta:** aiming works, the counter drops (31/32) but no grenade
   comes out - the removed UGL muzzle type alone was not enough.) **User confirmed 2026-10-11: "it shoots ok now". DONE.**
2. **Mk19 box problems** (mod's `Box_40x46.et`): replaces the vanilla inventory-magazine component with a plain item
   component, keeps the M2 box's belt animation on its own mesh, inherits through a file its rdb does not list.
   *Prepared:* own box `JMK_Box_40x53_Mk19_32rnd.et` on the vanilla M2 box base (mod's box model, no belt animation);
   trunk (12) and the ring's 5 reload boxes switched to it. **Built.**
3. **Rearm at ammo trucks / support stations** - Mk19 box not in the US item catalog. *Prepared:* US "Ammunition"
   catalog entry (MACHINE_GUN / AMMUNITION, supply cost 40 - tune). **Built.**
4. ~~**Mk19 sights**~~ - **works in the beta** (user: "Aiming now works"; eye 0.2 m behind the rear sight, the leaf
   sight with its range scale is in view). Only fine-tune if the user asks.
5. **AI aiming with the Mk19** - the grenade uses the M433 ballistic table (77 m/s hand-held launcher); AI gunners
   will likely aim wrong at 241 m/s. **Built:** own table from `tools/gen_aibt.py` (drag model fitted to the vanilla
   M433 table); grenade drag 0.00016 -> ~2200 m max range like the real M430.
6. **Mk19 box falls through the ground when dropped** - the mod's box model has no collision geometry. Options: own
   collider, or the vanilla M2 ammo can model.
   **User decision 2026-10-11: vanilla ammo box** -> the box now inherits the vanilla M2 ammo can model (collision).
   **Done (local test):** the can sits on the Mk19's left feed side; a dropped box lands on the runway.
   **User approved 2026-10-11 ("looks alright for now"). DONE.**
7. **Old mod boxes still fit our Mk19** (same magazine well) and would fire the broken grenade. Option: own magazine
   well class so only our boxes fit. **Built:** `JMK_MagazineWellMk19`.
8. Log noise from the Mk19 mod's packaging ("Wrong GUID/name" for its textures, box model, picture) - harmless,
   the mod's own problem. Fallback if the mod keeps causing trouble: look at the "Deployable MK19" mod
   (`LLRgt13-DeployableMK19_69F7466AEB774CAE`, already downloaded) as an alternative source.

24. **Mk19 aim-down-sights goes black** (user video 2026-10-11, 1st and 3rd person): the view tilts up under the leaf
    sight and ends inside the gun. Cause: the mod's zeroing generator (range marks 0.30 / 0.39 m above the rear-sight
    slider) tilts the ADS camera ~60 deg. Zeroing generator removed - still black in the local test. A/B: gunner
    attachment (gunner_idle vs. fixed) is not the cause. Next suspect *(testing)*: the mod's disabled SightsComponent
    on the weapon's TurretComponent - the vehicle ADS camera uses the turret's sights first; removed, so the Mk19 now
    follows the vanilla M1025 M2 path (weapon sights + empty CameraAdsAttachment).
    **Root cause found 2026-10-11:** the M2 parent's weapon animation graph moves the Mk19's sight bones (same names
    as the M2's). All sight points now hang on `w_turret_vertical` (+0.03 m to clear the top cover) - the local ADS
    test shows a level view along the gun, front post centred (testprofile/profile/JMK_mk19_9_mk19_ads.bmp).
    Proven with a reference ADS test on the M249 (works with the same method). **User confirmed on the server 2026-10-12: aiming works. DONE.**
25. **Mk19 range zeroing** (follow-up to 24): with a plain sight line the gunner must hold over at long range. Add a
    working zeroing (ranges from the grenade's flight model, `tools/gen_aibt.py`) once 24 is confirmed.
    Prepared numbers (241 m/s, AirDrag 0.00016, Mass 0.34, eye 0.2 m behind the rear sight): elevation / zeroing mark
    above the sight line - 300 m 1.60 deg / 0.0056 m, 500 m 2.85 / 0.0100, 800 m 5.08 / 0.0178, 1000 m 6.87 / 0.0241,
    1500 m 12.83 / 0.0455. The mod's marks (0.30 / 0.39 m) are ~20x too high - that tilted the camera.
    Open question: the S105 session found that turrets ignore the weapon's per-range WeaponPosition; check whether
    FrontSightGLZeroingGenerator marks work on a turret before relying on them.
20. **Top gunner does not turn with the ring** (beta screenshot). *Prepared:* gunner attached to `gunner_idle`, which the
    vanilla Humvee turret animation turns with the ring (was a fixed point on the mount). **Built;** gunner sits in
    the ring at the right spot (test log). **User confirmed on the server 2026-10-12: ring + gunner rotate. DONE.**
21. **Mk19 fire mode shows "Single"** (beta HUD). *Prepared:* fire mode now inherits the vanilla full-auto config
    (325 rounds/min). **Verified:** fire mode Auto, 13 rounds in 2.5 s.

26. **Catalog list** - the US catalog patch put the Jackal in the vanilla "Helicopters" list {60569780DC27DDBC}
    instead of "Vehicles" {60569780DE4EE17A} (spotted by the Sd.Kfz. 222 session, 2026-10-11). *Fixed* (validated).

27. **Catalog entry ids shared with other mods** (found by the FAV session, 2026-10-11): gen.py hashed `{{id}}` from the
    output path only, so the Jackal, Sd.Kfz. 222 and A-29 catalog overrides got the same entry ids - one mod's entry
    replaced another's when loaded together. *Fixed:* gen.py now includes the mod name in the hash (skill copy);
    regenerated, the 3 shared ids are gone. **Published to the dev server 2026-10-12 (user). DONE.**

28. **Rear passengers cannot look around** (user, server 2026-10-12). Cause: the rear seats set `ForcedFreeLook 0`;
    `CargoCompartment_Base.conf` has `ForcedFreeLook 1`, which is how passengers look around with the mouse.
    *Fixed (validated, not yet on the server):* override removed.

29. **Dash compass** (user 2026-10-12: compass on the bracket plate on the windscreen frame; "use the Tucano compass",
    no dependency, new IDs). *Building:* copy of the A-29 standby compass - card texture (tools/make_compass_texture.py),
    card + black cup + lubber mark (blender/make_compass.py), JMK_CompassComponent turns the card with the vehicle
    heading (A-29 maths); slot "Compass" at (0.004 1.89 2.209), turned 24 deg towards the driver. Test: -jmktest=compass
    (real heading, forced 0 = N and 90 = E under the mark). A Silva-style ball compass stays an option for later.

## Front-left M249 gunner

9. **UH-1H door-gunner pose (beta)** - check: body on the seat (expected slightly outboard / front edge), feet ~0.2 m
   above the footwell floor, hands on the grips. Tune the position; try the right-side UH-1H graph if the legs point
   the wrong way.
   2026-10-11: gunner lowered 0.13 m (pivot height was mis-added); left graph let the outboard boot poke through the
   left door panel -> switched to `M60D_UH1_Right` (boot now mostly inside).
   User review 2026-10-11 (leg still outside in one view): moved 0.23 m inboard and turned 20 deg toward the centre
   (PINTLE_GUNNER_YAW / PINTLE_GUNNER_IN) - legs inside in the test. Review: review/front_gunner_v2_*.jpg.
   **User approved 2026-10-11 ("looks OK in screenshot") and confirmed on the server 2026-10-12. DONE.**
10. **M249 sight** - 0.1285 (value from the S105 on the same mount); confirm in game. **Verified in the local test 2026-10-11:**
    front post centred in the rear aperture (testprofile/profile/JMK_mk19_10_m249_ads_reference.bmp).
11. Get-in / get-out for the M249 gunner from the left door: prompt position, exit position.
    User 2026-10-11: will review the get-in/out interaction spots in game - the marker screenshots did not help.
    User 2026-10-12 (server): get-in spots OK. Get-out was in the driver's lap (and the rear ones at the seats) -> new
    `exit_<door>` contexts = door spot moved 0.15 m (EXIT_IN) toward the centre, just inside the door; driver exit_r01,
    M249 gunner exit_l01, Mk19 gunner exit_l02/exit_r02, rear passengers exit_l03/exit_r03. *Built, not yet on the server.*
23. **M249 floats above its mount** (user screenshot 2026-10-11, view from the front seats): the pintle post on the dash
    ends well below the gun and no cradle/yoke connects them - a part of the mount is missing, the MG looks like it
    is flying. Check the post height vs. `snap_weapon` / `v_mount_pitch` (`prep_jackal.py`) and whether the yoke
    slot model shows at all; the vanilla 6T5 has a cradle the gun sits in.
    Analysis: the black block around the gun front in the screenshot IS the yoke (on the pitch pivot, 0.181 above the
    plate); the post stopped at 0.105 and the yaw joint between them (v_mount_jaw, 0.1345) had no model.
    *Fix (building):* new `Jackal_PintleSwivel` sleeve on v_mount_jaw (turns with the gun) from the post top into
    the yoke base. Also found: the front gunner was placed 0.13 m too high (pitch height mis-added) - lowered.
    **FIXED locally:** close-ups show plate - post - swivel - yoke - gun as one mount (JMK_pintle_1..4).

## Vehicle

12. **Sound warning spam while driving** - "Bone is not present" for `v_handbrake` and `v_starter_switch` (309
    warnings in ~1 min of driving, from the vanilla car sounds). Add both bones to the model (`prep_jackal.py`,
    needs a model rebuild) at the handbrake and ignition switch. **Verified:** 0 warnings in the drive test (was 309).
13. Top gunner (ring) get-in / get-out and action prompt positions - check visually.
16. Handling and speed - nothing reported yet; tune after beta feedback if needed.

22. Test harness: the scripted drive in `-jmktest=spawn` reports 0 km/h at 2660 rpm in gear 2, while the user drives
    the car fine by hand (dev server, 2026-10-10). Harness problem (AI driver / scripted throttle), not a car bug -
    fix the script if a scripted drive check is needed again. Switching the AI driver off did not help (still 0 km/h, rpm 2185) - left as a known harness limitation.

## Release (before going public)

17. (Old list - see the pack FIXLIST.md. Test scripts stay in published builds, user 2026-10-12.) Workshop description, 16:9 thumbnail, version, credits
    (Mayess CC BY 4.0, Mk19 mod, Bohemia); publish private/unlisted first.
18. Multiplayer on the dedicated server: gunner poses seen by other players, both guns fire for everyone, rearm,
    trunk contents, enter/exit for all 5 seats.

## Afterwards

19. Chenowth FAV/DPV reuses this M249 + Mk19 setup - start once the Jackal's weapons work.
