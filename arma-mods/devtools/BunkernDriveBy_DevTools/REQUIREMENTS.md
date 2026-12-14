# Bunkern Drive-By - requirements / feature list

Draft 2026-10-14, user review 2026-10-15 (items 17, 21, 22, 24, 25, 26 decided; 23 still open). Sources: **[H]** = Holows_Drive by workshop description (its stated goals, not its code - that never
worked), **[U]** = the user, **[C]** = Claude's proposal from the recon (Holows bugs, SHS symptoms, vanilla engine).
Items marked **DECIDE** need the user's choice.

## A. Core function
1. A passenger uses their **own selected handheld weapon** without leaving the seat. [H]
2. Works from **standard passenger (CARGO) seats**; drivers, pilots and turret seats stay vanilla, so vehicle and
   turret controls never conflict. [H]
3. Works on **every vehicle with passenger seats - vanilla and Workshop - without modifying the vehicle**: no
   per-vehicle prefab overrides, patches or configs. Cars, trucks, helicopters, boats. [U][H]
4. **Never a stuck or floating player** (the SHS failure modes: stuck in seat, floating/"swimming" outside, GM move
   does nothing). Note: the prototype (2026-10-14) proved the engine cannot give a seated passenger a weapon, so the
   firing position has to be outside the compartment; the player keeps a claim on his seat and always returns to it
   (or to the ground) cleanly. [C]
4a. **Fail safe by design: the normal get-out always works.** [U] Whatever goes wrong (lost or desynced drive-by
   state, the SHS "stuck in seat" and "swimming outside but moving with the vehicle" bugs, a missed event, lag, a
   script error), the player must be able to leave the vehicle the normal way (vanilla get-out / jump-out) and then
   get back in, try again, or at worst ride as a normal passenger. Every failure path ends in that safe state:
   - Drive-by features may stop working; being unable to get out (or being left floating/attached) is never acceptable.
   - Design rule: the mod never blocks or replaces vanilla get-in/get-out; while in the firing position the player
     still has a working way out at any time (the get-out input returns him to vanilla get-out); any state the server
     cannot confirm as valid is reset to the vanilla seat or to standing on the ground beside the vehicle.
   - A server-side watchdog checks every drive-by player regularly and forces the safe state on any inconsistency
     (see item 13); clients cannot keep a player in drive-by against the server.
   - Every failure case gets an automated test that provokes it and checks that get-out works afterwards.
4b. **Method (decided 2026-10-15 after probe runs 1-11):** firing position = vanilla no-door get-out to a spot at the
   player's own seat; the engine's native character linking carries him; back = vanilla get-in to his reserved seat.
   **Riding limits for ALL soldiers = vanilla truck-bed values** (user decision 2026-10-15): 80/90/100 km/h
   (stand/crouch/prone), 10/12.5/15 m/s2 sideways, crashes throw people off (ragdoll/eject) - via a
   `Character_Base.et` diff in the mod (no vehicle changes; other mods' riding entries for their own vehicles stay).
4c. **Pose** (user, 2026-10-15: "keep the pose so he does not look like he's standing up"): a real seated pose with a
   weapon does not exist outside a seat (and in a seat the engine allows no weapon); building one = new animations +
   graph work. **Decided (user, 2026-10-16): crouched/kneeling on the seat cushion** (run 12 "P2": rides within
   0.19 m, fires). The floor-in-front-of-the-seat spot is not generic (inside the front seat on the M151A2).
5. Toggle in and out of the firing position; back in the seat everything is exactly vanilla again. [H]
6. **Shoot** (all fire modes), **aim down sights** (incl. optics/zoom), **reload**, **switch weapons** (primary,
   secondary, pistol, launcher) from the seat. [H][C]
7. **Throw grenades** from the seat with the normal vanilla grenade throw (frag, smoke, etc.): real physics, the
   grenade can bounce off the vehicle's own roof/frame and land inside - wrong throw = your problem. [U]
8. **Fire RPGs / launchers** from the seat with the normal launcher behaviour: the vanilla backblast hurts whoever is
   behind it - other passengers, the driver, people outside - and the vehicle; vanilla reload and sights.
   "Win stupid prizes" is intended. [U]
9. Weapon fire is fully vanilla: ammunition, damage, ballistics, recoil, sounds, muzzle flash, hit registration,
   friendly fire. Bullets that hit your own vehicle damage it. [H][C]

## B. Multiplayer-first
10. Designed and written for a **dedicated server** first; single-player and hosted games are the special case. [U]
11. The server decides who may be in drive-by (seat type, weapon, rules); clients only request it. [C]
12. Other players **see** the passenger raise and aim the weapon (replicated pose and weapon, not just a local
    effect), including players who join later (JIP). [C]
13. **Always recovers to a valid vanilla state**, never a stuck player: on get-out, seat switch, jump-out/eject,
    death, unconsciousness, vehicle destroyed/deleted/flipped, GM teleport or move, disconnect/reconnect, player
    switching side or respawning, mod settings changed mid-game. A server-side watchdog resets anything inconsistent. [C]
14. Get-out and eject work instantly while in drive-by. [C]
15. No per-frame network traffic or server cost while nobody uses it. [C]
16. Must be loaded on server and clients (normal: clients download server mods automatically). [H]

## C. Controls
17. **Toggle = U on keyboard, D-pad down on controller** (both other drive-by mods use U). Inside a vehicle seat (and
    in the firing position) the toggle takes priority over vanilla *Group Accept Invite* (also U): players get out of
    the vehicle to accept group invites. Outside vehicles U stays Group Accept Invite. The toggle can be rebound in
    Settings > Controls to any key the player likes. [U]
17a. **Passengers sitting normally keep the vanilla D-pad gadget controls** (user, 2026-10-16): double-tap D-pad down =
    compass, hold = binoculars must work in a passenger seat with the mod enabled; the drive-by toggle there is a single
    short tap. While kneeling in the firing position the D-pad may belong to drive-by (no compass while shooting is OK).
18. Re-use the vanilla actions where possible (fire, ADS, reload, weapon switch, throw grenade) so players' own
    bindings apply; the toggle is the **only new action**. [C]
19. Console players (Xbox/PlayStation) have the same functions on the controller. [H]
    (Script-only mod, so it can be published for consoles; we can only test on PC.)
20. Short on-screen hints: entered/left drive-by, why it is not allowed right now. [H][C]

## D. Rules and server settings
21. Server-admin config (JSON in the server profile, written with defaults on first start) with these settings: [C][U]
    - **Weapon types allowed**: Pistols / Rifles & equivalent (rifles, MGs, sniper rifles, shotguns, underbarrel
      launchers) / Launchers (RPG, LAW, ...) / Throwables (grenades, smokes). Default: **all on**. [U]
    - **Vehicle types allowed**: Land vehicles / Helicopters / Boats (+ planes if any have passenger seats).
      Default: all on. [U]
    - **Allow damaging own vehicle**: Y/N. Default Y. [U]
    - **Allow friendly fire in own vehicle** (hitting the other crew with bullets, backblast or grenades): Y/N.
      Default Y. [U]
    - Accuracy penalty strength (multiplier for item 25, default 1.0; 0 = off). [C]
22. Default weapon types: **all allowed**. [U]
23. **Closed / roofed / armoured vehicles (user, 2026-10-16, corrected):**
    - **Roofed cars MUST work** (e.g. a sedan with a roof): the passenger can fire out of it. **No lean-out-of-the-window
      animation**; the same crouched firing position at his seat, and **clipping (head/rifle through the roof or
      window) is acceptable** at this stage. No "does it fit" check.
    - **Tests use the sedan** (vanilla S105) instead of the open M151A2 - if it works there it works everywhere.
    - **Armoured vehicles (APCs etc.) are less relevant:** if armoured vehicles are a recognisable category, disable
      drive-by for them by default in the server config; an admin can enable it (e.g. for an odd mod vehicle) - then
      no fit checks either: heads stick out, rifles shoot inside the APC. **Answered 2026-10-17: yes, detectable** -
      vanilla GM labels on `SCR_EditableVehicleComponent` UI info: `VEHICLE_APC` + `TRAIT_ARMOR` on BRDM-2, BTR-70 (+FIA),
      LAV-25 (mods inheriting those prefabs, e.g. our Sd.Kfz. 222 on BRDM2_base, inherit them; the armoured Humvee is
      NOT tagged - and the user wants it INCLUDED in drive-by, nothing special needed). **Rule (user 2026-10-17: "respect
      the existing TRAIT_ARMOR tags until you hear something else"):** armoured = `HasEntityLabel(TRAIT_ARMOR)`; config
      `AllowArmoured` default false. Vehicles without labels (some mods) count as not armoured. Other type labels for
      the config: VEHICLE_CAR, VEHICLE_TRUCK, VEHICLE_HELICOPTER, VEHICLE_AIRPLANE (boats: no vanilla label - detect by
      simulation component later).
24. **Free aim, no firing arcs** (simple): aim through your own vehicle or a friend and you hit them - unless the
    server turns that off with the two settings in item 21. [U]
25. **Accuracy depends on how much the vehicle moves** - measured, not guessed: [U][C]
    - Every frame, from the vehicle's physics: acceleration = change of velocity / time, in the vehicle's own frame
      (sideways g, braking/accelerating g, vertical g minus gravity = bumps), plus rotation rates (yaw, pitch, roll).
    - **Instability** = sideways g x 1.0 + fore/aft g x 0.5 + bumps (vertical g) x 1.5 + rotation rate x k + a
      small speed term (vibration). Straight and fast = low (velocity alone costs almost nothing); slow but turning or
      on rough ground = high; braking and jumps = spikes. Smoothed: rises fast (~0.1 s), settles slowly (~0.5 s).
    - Applied as extra **weapon sway** on top of the vanilla standing sway: 0 = vanilla, full = about 3-4x vanilla
      (~1.5-2 deg wander) + short aim kicks on bumps. Same for every weapon; launchers and ADS get it too.
      Grenade throws get a little extra scatter.
    - Starting numbers are tuned in game with a scripted test (straight runway run, slalom, rough field) and logged
      g values, then by feel on the DEV server; the server multiplier (item 21) scales it.
26. **No bipod deploy in a vehicle, ever.** [U]

## E. Quality
27. No dependencies besides the game. [C]
28. Compatible with other mods that mod the character or vehicles (super calls, own class names, no overriding
    vanilla files wholesale; input config as a diff with the vanilla GUID). [C]
29. Gated automated test harness (`-dbytest`) for single-player tests; a DEV server checklist for what only a real
    server can prove (other clients seeing the pose, JIP, a remote passenger firing, server rules). [C]

## Open technical question
- ~~Can a seated character raise, aim and fire a handheld weapon?~~ **No** (prototype runs 1-2, 2026-10-14: every
  equip path refused in a compartment).
- Next: how does an on-foot character in a firing position next to the seat stay with a moving vehicle - standing on
  it (physics) or attached to it (hierarchy) - and can that be made server-owned and always recoverable?
