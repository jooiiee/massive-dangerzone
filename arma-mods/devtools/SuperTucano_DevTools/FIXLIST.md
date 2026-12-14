# A-29 fix list (complete - fixing started 2026-10-10)

1. Rocket pods float below the wing instead of being attached to the pylons (screenshot 2026-10-09:
   outer M260 pod hangs well under the wing, no visible pylon between pod and wing).
2. A handbrake warning icon "(!)" is drawn in the middle of the view, on the head-up display glass just
   below the gun pipper, i.e. right where you aim (cockpit view, parked with the engine off).
   Probably the vanilla vehicle HUD brake indicator reacting to the new parking brake.
3. On getting in, the fuel warning icon (orange fuel pump, bottom left) is shown as if the tank were low.
4. On getting in, there is no prompt to start the engine - the hint list only shows Throttle up
   (L/R Shift) and Throttle down (L/R Ctrl).
5. Handling feels sluggish and unresponsive in flight: make it more responsive (roll/pitch/yaw rates,
   control authority, damping) and especially increase lift (top speed: see item 7).
6. Crashing does not break or destroy the aircraft: after a crash into vegetation/terrain the plane is
   still intact (seen on the BUNKERN Dev Server - dedicated server). It should take impact damage and
   break up / explode in a hard crash.
7. Increase the top speed to about 350 km/h (was ~300 km/h; README performance figures to be updated).
8. Switching weapon groups (V) gives no feedback: nothing tells the pilot which weapon is now selected
   (guns / rockets / bombs, plus ripple quantity and rounds left would help).
9. Raising the landing gear does not raise it on the model (the gear stays down visually).
   Suspect the same import problem as the propeller: the gear bones animate, but the gear meshes
   were merged into a static mesh. Check every animated part (gear, doors, wheels, control
   surfaces, airbrake, canopy, stick) with fixed-pose screenshots, not just bone readouts.
10. The canopy glass is hard to see through (from the cockpit the view looks smeared/hazy, see the
    item 2 screenshot): make the glass much clearer - more transparent, less tint/reflection/dirt.
11. The head-up display combiner glass on top of the dash is opaque (dark olive panel in the item 2
    screenshot) and blocks the forward view. Make it a clear, lightly tinted glass, or remove it.
    Removing it costs nothing functionally: the gun pipper / bomb CCIP is screen UI projected into the
    world, not drawn on that glass.
12. The wheel brakes do not work: the pilot cannot brake on the ground (landing roll, taxi, holding
    before take-off). PFC clears the car brake input, and the new parking brake only acts with the
    engine off. Needs a pilot brake key that applies the wheel brakes on the ground (keep it working
    with the engine running, show it in the control hints, and make sure it replicates on a server).
13. Only one A-29 can be spawned at a time; a second one cannot be spawned. Find out where it is
    blocked (Game Master budget/entity cost, Conflict vehicle spawner limit, or a script/replication
    error when a second instance initialises) and allow several aircraft at once. Test with 2-3 spawned
    together.
14. Move the light switch actions (Landing / Navigation / Anti-collision lights, F) from the middle of
    the instrument panel to the lighting control panel on the right side console (the panel with the
    knobs just forward of the fuel gauge, circled in the 2026-10-09 screenshot).
    Note for item 2: in this screenshot the "(!)" icon sits with the light actions on the panel centre,
    so it may be an action-context icon rather than a HUD brake warning - check both.
15. The compass does not work (the round instrument on the right of the upfront control panel, circled
    in the 2026-10-09 screenshot, shows nothing / does not move). Investigate options and pick one:
    a. Make the built-in instrument work: give it a rotating compass card driven by the aircraft heading
       (as its own small model on a pivot, since parts merged into the cockpit mesh do not animate -
       see items 9 and the propeller fix).
    b. Add an existing vanilla helicopter compass prefab (e.g. the UH-1H / Mi-8 standby compass) to the
       dashboard or canopy frame, driven the way it is in that helicopter.
    c. (fallback) a heading readout in the pilot's screen overlay next to the pipper.
16. While getting in, the pilot faces rearwards (the view looks back at the seat and harness); once
    seated the position and view are correct. Check the get-in point / door orientation of the
    compartments and the initial look direction (forced free-look) on entry. Seen on the dedicated
    server. Note for item 2: in this screenshot the "(!)" icon is drawn next to another player's name
    tag (FunkerSven), so it may belong to the character / name-tag UI.
17. Head / camera position is inside the headrest: the copilot (rear seat) cannot look to the sides -
    turning the head shows the inside of the headrest filling half the screen - and the pilot partly
    has the same problem. Move the seated character / eye point forward (and check height) in both
    compartments so free-look clears the headrest, then check the view through the canopy and the
    look limits. Current seat points: pilot (0, 1.72, 0.55), copilot (0, 1.85, -0.75).
    Note for item 2: in all screenshots so far the "(!)" icon sits at the exact screen centre,
    whatever is behind it - so it is a screen-centre (aim point) indicator.
18. Get-in and get-out sides do not match: the get-in prompts are on the LEFT side of the aircraft, but
    getting out places you on the RIGHT. Use one side for both (left, where the prompts are) for both
    seats, and make the get-in/get-out animations agree with it - fix together with item 16 (pilot
    facing rearwards while getting in).
19. "Open canopy" does nothing visible. The function is not wanted: remove the Open/Close canopy action
    and prompt (A29_ToggleCanopyAction, its action context, the canopy state in A29_SystemsComponent
    and the canopy hinge) - the canopy stays closed. Update the README.
20. The propeller blur disc (shown at speed) is not the same size as the propeller. Improve it or remove
    it. Known cause: its radius came from the blades' bounding box (1.01 m) while the measured tip
    radius is about 1.15 m, and it is a flat uniform grey disc. Options: resize it to the true tip radius
    around the spinner axis and give it a proper blur look (faint radial blade streaks, fading toward
    the hub, very low opacity), or remove it and rely on the spinning blades. Compare both in game.
21. Rudder pedal input is inverted on joysticks (left pedal yaws right and vice versa). Gamepad and
    keyboard are correct. The same happens in the Cessna 172, so it comes from Propeller Flight Core,
    but fix it on our side: reverse the yaw/pedal axis for joystick input only, leave gamepad and
    keyboard as they are. The user verifies it with a joystick in production (no automated test needed).

## New items (collected 2026-10-11, not started)

22. An unlabelled interaction ("F" prompt with no text) sits in front of the pilot, on the centre display of
    the instrument panel (screenshot 2026-10-11, parked, engine off). Using it makes the pilot get out.
    Probably the pilot's get-out action (context "pilot_in") placed at the panel without a label - check
    which action/context it is, give it the right name or move it, and make sure no other unlabelled
    prompts exist in either seat.
23. Pilot eye point still clips the headrest when looking RIGHT, and when looking LEFT and DOWN: the view
    fills with the headrest/seat structure (screenshot 2026-10-11, BUNKERN Dev Server). Straight left is fine.
    Move the pilot viewport a bit further forward (follow-up to item 17, which moved it 0.12 m) - the head
    turning down/sideways swings the eye back into the seat sides. Also check the sideways offset of the eye /
    head pivot, and re-check the rear seat in all directions (left, right, down-left, down-right).
    Update: the copilot (rear seat) has about the same problem - looking right/down-right the view goes
    into the headrest/seat side (screenshot 2026-10-11, BUNKERN Dev Server). Fix both seats.
24. Getting out as pilot: the animation is fine, but you end up standing inside the left wing (screenshot
    2026-10-11: view from inside the wing root, "Get in: Pilot" prompt on the fuselage side). User's
    suggestion: put the exit point ON TOP of the wing (wing-walk area next to the cockpit), which also matches
    the animation. Cockpit test measured exits at aircraft-local pilot (-1.26, 0.10, 0.20) and rear
    (-1.47, 0.26, -1.14) - ground level under the wing. Measure the wing upper surface there (ray cast) and
    check the rear seat exit too; the character must also be able to walk/jump off the wing.
25. Getting in as copilot (rear seat): the get-in animation runs too low - the camera passes through the
    inside of the seat / cockpit side wall during the animation (screenshot 2026-10-11, BUNKERN Dev Server).
    The animation (UH-1H left-seat set) starts from the helicopter's floor height; the A-29 rear cockpit
    sits much higher. Raise the get-in start point (door / entry position of the rear seat, AnimDoorIndex 1)
    or its offset so the climb-in path stays above the seat and the cockpit rim; check the pilot's get-in
    path the same way (first-person and third-person screenshots during the animation).
26. Add a compass for the copilot (rear seat) too, like the pilot's standby compass (item 15). Place:
    top right of the rear instrument panel (screenshot 2026-10-11, rear-seat view). Candidates there: the
    round instrument right of the yellow/black striped box, or the empty dark rectangle at the far top right -
    confirm the exact spot with a marker close-up before building. Same rotating card + lubber mark, its own
    small model on its own bone, driven by the aircraft heading.
27. The parking brake should be SET when you get in for the first time (freshly spawned aircraft), so the
    aircraft stays put after engine start until the pilot releases it (double-tap Space). Today the parking
    brake flag starts off (brakes are only held while the engine is off). Keep the state per aircraft and
    replicated (a later pilot gets the state the previous one left), show PARK on the status line, and make
    sure the release works on a server.
28. The plane does not rotate on take-off: pulling back does not lift the nose off the runway (user,
    2026-10-11, BUNKERN Dev Server). Matches the last single-player take-off test: rotation needed ~0.9 of full
    back stick from 160 km/h and lift-off only came at ~240 km/h (nose-heavy after moving the centre of mass
    forward to stop the tail-sitting). Fix: more nose-up authority at low speed without bringing back the
    tail-sitting - e.g. stronger elevator at low speed / more tail incidence / CoM a little further aft
    (keep >= ~0.15 m ahead of the mains), and re-check trim, hands-off stability and top speed. Target: nose
    comes up with moderate back stick at ~160-180 km/h with take-off flaps. Check which build the server ran.
29. The gun sight (green pipper circle) should sit in the middle of the head-up display glass, not in the
    middle of the screen (screenshot 2026-10-11: user's red X marks the HUD combiner centre, just above the
    up-front panel, below the pipper). The pipper is the guns' boresight projected into the world, which from
    the current eye point lands above the combiner. Options: make the pilot's view line up with the HUD
    (eye height / forward camera pitch, together with item 23), and/or give the guns and the pipper a small
    downward boresight angle so the aim point shows through the HUD glass - the bullets must still hit the
    pipper. Measure the combiner centre from the eye point (ray cast) and check guns, rockets and the bomb cue.
30. Crash into trees on the server did not destroy the aircraft (follow-up to item 6, screenshots 2026-10-11,
    BUNKERN Dev Server): the plane ran into a birch wood (after the failed rotation, item 28), ended up
    intact among the trees, did not explode. Smoke came from the engine area while the engine ran and
    stopped when the pilot got out - possibly just exhaust, possibly engine damage. Find out:
    - whether an impact was detected at all (pilot's PC) and the RPC reached the server ([A29] log lines on
      client and server); the single-player test only covered a 430 km/h dive into terrain.
    - how fast it was going: running into trees at take-off speed is a gradual slow-down (trees break),
      which may stay under the thresholds (damage 10 / destroy 25 m/s speed loss within 0.25 s) - add
      accumulated damage for repeated/sustained hits, and treat tree/obstacle hits like terrain.
    - what the smoke was (exhaust effect vs. damaged-engine effect) and whether the hull/engine took damage.
    Expected: a hard crash into trees at take-off/flying speed wrecks the aircraft (and explodes at high speed).
31. Model alignment (user, 2026-10-11): at spawn the nose lines up with a runway line but the tail does not,
    and the gun sight is not quite centred - is the model rotated 1-5 deg? Measured: NOT rotated (fuselage
    centre x = +0.011 m at every station nose to tail, yaw 0.00 deg; wings/elevators/ailerons symmetric). The
    model sits 1.1 cm right of the axis and the pilot eye 1.1 cm left of it (head offset), so the eye was
    2.2 cm off the HUD/fuselage centreline (~2 deg at the HUD). Fix: both seats shifted 2.2 cm right.
    Follow-up (user screenshot: sight left of the HUD centre): HUD frame centre measured at x +0.012; with the fix
    the eye is at +0.011, so the sight lines up (the screenshot was taken before the fix).
32. Remove the belly (centreline) fuel tank: it collides with the airbrake and is not needed (user 2026-10-11).
33. The wheels float above the runway - front gear clearly, main gear too (user screenshot 2026-10-12). Cause: the
    physics wheels hang at nearly full suspension droop (15 cm below the modelled wheel), so the body rests ~0.14 m
    higher than the drawn wheels reach.
34. More lift (user, 2026-10-12, watching the take-off test): the nose comes up at ~160 km/h but lift-off only
    at ~237 km/h and the climb afterwards is weak. Target lift-off ~170-190 km/h with take-off flaps, clear climb.
35. Speed indicator for the pilot (first-person view has none; the PFC gauges only show in third person).
    User 2026-10-12: in the instrument cluster, not as screen text - a round airspeed dial on the right-hand
    display where the TQ % gauge is.
36. Artificial horizon, if possible (attitude reference in the pilot's view). User 2026-10-12: not in the HUD -
    in the instrument cluster, using the (static) attitude display that is already modelled: the centre display
    of the main panel (user marked it in a screenshot).
37. Annunciator lights (user 2026-10-12): on the right-hand display where the T C gauge is, a column of
    rectangular lamps stacked on top of each other (like the warning-light strip of a GA cockpit), room for 8:
    FLAPS T/O (amber), FLAPS LDG (amber), GEAR UP (green), GEAR DOWN (green), PARK BRAKE (red), 3 spare.
    Suggested for the spares: AIRBRAKE (amber), LOW FUEL (amber), ENGINE (red). User: implement all suggestions,
    incl. GEAR warning and STALL (simple, or speed based); decide one or two columns.
38. No text on the game screen; selected weapon + ammo on the green LCD under the HUD glass instead (user 2026-10-12).

## DEV server feedback (collected 2026-10-12, list declared complete by the user - fixes in progress)

39. Getting out as pilot: you end up with your feet in the wing, stuck on it, bouncing up and down (user, DEV
    server 2026-10-12). Check which build the server ran (0.0.4 has no #24 lift). Note: the #24 lift re-teleports
    the character every 0.2 s for 8 s while it is below the wing top - the 16:06 cockpit test log shows the pilot
    moved 4 times in 0.6 s, so the get-out animation pulling down against the lift may be the bouncing.
    Update: the copilot (rear seat) does the same - feet in the wing, bouncing (user, DEV server 2026-10-12).
    Build: the server ran 0.0.5 (published 18:52); its A29_SystemsComponent.c / A29_VisualsComponent.c are identical to
    the local project, so this is the current #24 wing lift misbehaving in multiplayer (single-player tests pass at 1.5 m).
40. Pitch trim is wrong (user, DEV server 0.0.5, 2026-10-12): after take-off, in level flight with the flaps up
    (normal), the aircraft keeps climbing unless you hold forward stick. Wanted: with no stick input it flies
    straight and level instead of climbing. Likely linked to #34 (more lift / zero-lift angle) - check the
    hands-off pitch balance at cruise speed (tail incidence, centre of mass, lift curve) with flaps up.
41. Roll and yaw are unstable in flight (user, DEV server 0.0.5, 2026-10-12): the aircraft wanders in roll and yaw,
    which makes aiming the rockets and guns difficult. Make it clearly more stable (steady weapons platform):
    e.g. more roll/yaw damping, stronger directional (fin) and dihedral stability; keep it responsive to input.
42. Rudder pedals do not act like a real aircraft (user, DEV server 0.0.5, 2026-10-12): pedal input only swings the
    nose a little to one side and it comes straight back, "more like a car than a plane". Wanted: the pedals yaw
    the aircraft like a real rudder (sustained yaw/sideslip while held, with roll coupling). User suspects a
    Propeller Flight Core limitation - investigate first.
    Investigation (2026-10-12, PFC scripts read from its data.pak, copy in tools/pfc_src): PFC models each surface as a
    flat lifting panel. (a) GetSurfaceAirVelocityLS returns the body velocity only - rotation never changes the
    airflow at a surface, so there is no aerodynamic yaw/roll/pitch damping and no yaw-roll coupling; the only damping
    is one uniform m_fAngularDamping (A-29: 1.0). (b) There is no fuselage side force and our wings have no dihedral
    (m_vRotation 0 0 0), so holding rudder only crabs the aircraft (equilibrium sideslip ~11 deg, where the fin force
    returns to zero) - nothing banks it or curves the flight path, hence "car-like". Fixable on our side, no PFC
    change: GetSurfaceAirVelocityLS is a protected hook - override it in A29_FlightModel to add the rotation term
    (omega x r) = real damping + yaw-roll coupling; give the wings a few degrees dihedral (m_vRotation roll; PFC
    mirrors the normal) so sideslip rolls the aircraft into a turn; optionally a small fuselage side force in
    OnAeroSimulate. The same changes should also fix #41 (wandering roll/yaw).
43. Full forward stick does not give a proper response (user, DEV server 0.0.5, 2026-10-12). Related to #40 (the
    tail is trimmed nose-up: elevator surface m_fZeroLiftAoA 5 - check how much of the 28 deg elevator travel is
    left for nose-down). After the #40 fix, verify that the aircraft reacts properly to stick input, mainly pitch
    (both directions, full and partial stick), and feels manoeuvrable - measure pitch rates in a flight test.
44. Getting in (DEV server 0.0.6, user 2026-10-13, screenshot): during the get-in animation the player sits on top of
    the cockpit / nose in front of the windscreen; once the animation has finished it is fine.

## Progress (updated 2026-10-11 01:20)

Legend: VERIFIED = checked in a game test (single-player; logs and/or screenshots), DONE = changed but not
yet seen in game, OPEN = still to do.

| # | Status | What was done |
|---|---|---|
| 1 | DONE (seen) | Outer stations had no pylon at all. First copy of the inner strut was too thin (looked like floating pods); replaced by a streamlined pylon fairing (1.0 m x 7.5 cm, wing paint) from inside the wing to the pod lugs. Pods/racks re-attach and rearm (rearm test PASS). 11:46/11:58 screenshots: pods hang directly from the new pylons - waiting for your look. |
| 2 | VERIFIED | "(!)" = vanilla handbrake HUD icon without a slot in the PFC layout -> hidden. Gone in the cockpit screenshots. |
| 3 | VERIFIED | Initial fuel is in litres: tanks started with 100 L + 100 L = 20 % -> low-fuel warning. Now full (695 + 300 L); Game Master tooltip shows Fuel 100 %. |
| 4 | VERIFIED | A-29 control hints (start engine, gear, flaps, airbrake, brakes, ...) - gear/flaps/airbrake hints seen in screenshots. |
| 5 | VERIFIED (SP) | perf test 2026-10-11: roll 48 deg/s (was 25), pitch 39 deg/s / 3.3 g (was 24), trim at full power ~0 stick, hands-off stable (no porpoising). Fixed on the way: centre of mass was only 7 cm ahead of the main wheels (plane sat on its tail, pitch unstable) -> z 0.18; elevator effectiveness 0.45 -> 0.6, tail incidence 5 -> 7. Earlier "porpoising" readings came from the test autopilot (now damped with the physics pitch rate). |
| 6 | VERIFIED (user, server 0.0.4) | Impact detection where the aircraft is simulated + server-side damage - crash confirmed on the dedicated server by the user 2026-10-12. |
| 7 | VERIFIED (SP) | 340 km/h after 70 s at full power and still accelerating; estimated top speed ~350 km/h. |
| 8 | VERIFIED | Status line: weapon group + rounds + ripple; gear/flaps/airbrake/brakes; heading. |
| 9 | VERIFIED | Gear, nose-gear door (closes flush, blister visible), flaps, airbrake, control surfaces: hinges test close-ups + offline pose_preview checks. Nose gear retracts 115 deg so the wheel fits behind the closed door. |
| 10 | VERIFIED | Clear glass material (was the UH-1H's dirty glass). |
| 11 | VERIFIED | HUD glass is see-through now. |
| 12 | VERIFIED (user, server 0.0.4) | Wheel brakes (hold Space) stop the aircraft while rolling - confirmed on the dedicated server by the user 2026-10-12; SP brake test 100 km/h -> stop in 176 m. |
| 13 | VERIFIED (user) | Game Master budget: the plane cost 2500 / 3500 (COIN) PROPS points by mistake. Now 1250 / 1500 like the UH-1H; several aircraft can be spawned (confirmed by the user 2026-10-11). |
| 14 | VERIFIED (user) | Light switches on the right console lighting panel - confirmed by the user 2026-10-11. |
| 15 | VERIFIED | Compass: N under the lubber mark at 0 deg, E at 90 deg (card turns the right way); real heading 178 shows S. |
| 16 | VERIFIED (SP) | Animated get-in completes for both seats, from the left. |
| 17 | DONE - please check | Seats moved forward (pilot 0.12 m, rear 0.18 m) so the eye clears the headrest. Head turns could not be scripted for screenshots - quick look in game needed. |
| 18 | VERIFIED (SP) | Both seats get in and out on the LEFT (cockpit test PASS). Pilot uses the left-seat animation set (SeatType 1); A29_SystemsComponent also names the front seat the pilot compartment explicitly. Take-off works (pilot is the active pilot). |
| 19 | DONE | Canopy action and animation removed. |
| 20 | VERIFIED | Blur disc at true size, faint, fades in; the red/white ring is the painted blade tips. |
| 21 | VERIFIED (user, DEV server 0.0.5, 2026-10-12: joystick works as intended) | A29_FlightController reverses PFC_Yaw when it comes from a joystick: device = last used device when gamepad/joystick, else analog (fractional) values = joystick, a jump to +-1 = key; kept while the value does not change (mouse freelook does not flip a held pedal). Gamepad and keyboard untouched; also flips nose-wheel steering for joysticks; the server gets the corrected value. Switch: m_bReverseJoystickYaw. |
| 22 | VERIFIED (user) | The bare "F" was the pilot's get-out action (no name, context on the up-front display); both get-out actions now say "Get out" on the left canopy sill. Rear seat: no prompt in the middle, only the left get-out (user 2026-10-12) - the F in the test shot was test-only. |
| 23 | VERIFIED (user) | Seats moved forward (pilot +15 cm, rear +10 cm, measured >= 10 cm eye clearance in every head pose) - free-look confirmed OK for both seats by the user 2026-10-12. |
| 24 | VERIFIED (SP) | Exit lift catches anyone below the wing top (1.45 m) up to the leading edge, and keeps watching for 8 s after the exit (re-lifts if the get-out animation drops them back): cockpit test 2026-10-12 07:32 pilot 1.54 m, rear 1.46 m (rear also confirmed by the user on 0.0.4). Needs the next publish. |
| 25 | DONE (SP) | Entry points on the wing top for both seats; animated get-in completes for both (cockpit test PASS). |
| 26 | VERIFIED (user) | Rear compass card in the round instrument top right of the rear panel, turns with the heading - confirmed by the user 2026-10-11. |
| 27 | VERIFIED (user, server 0.0.4) | Parking brake set and shown on getting in, holds under thrust, released by double-tap Space - confirmed by the user 2026-10-12. |
| 28 | VERIFIED (user, server 0.0.4) | Rotation fixed: full back stick lifts the nose at ~160 km/h, lift-off ~210 km/h, flap trim - take-off confirmed OK on the dedicated server by the user 2026-10-12. |
| 29 | VERIFIED (user) | Design eye point: pilot seat lowered (now 1.68) so the pipper falls in the HUD glass - confirmed by the user 2026-10-11. |
| 30 | VERIFIED (user, server 0.0.4) | Crash detection on the simulating machine incl. trees (speed loss over 1.5 s, accumulated damage, own destroy decision) - crash test confirmed OK on the dedicated server by the user 2026-10-12. |
| 31 | VERIFIED (user) | Model not rotated (yaw 0.00 deg); eye moved 2.2 cm right onto the HUD/fuselage centreline - sight centred, confirmed by the user 2026-10-11. |
| 32 | VERIFIED (SP) | Belly tank gone (hinges underside shot), airbrake opens clear; perf: ~355 km/h, roll 52 deg/s, pitch 49 deg/s at 3.5 g with the lighter aircraft; take-off lift-off ~209 km/h. |
| 33 | VERIFIED (SP) | Droop 0.15 -> 0.02: model origin now 0.02 m below ground (tyres slightly loaded) instead of 0.14 m above; hinges side/front shots show all wheels on the runway. Test pilot spawn moved beyond the wing tip (the lowered wing killed it). Needs the next publish. |
| 34 | DONE (SP) - user to judge | Wing zero-lift -3.5 -> -5.5, flap chord 0.55 -> 0.75, tail incidence 7 -> 5, flap trim 25 deg. Take-off test (holds ~8 deg pitch): lift-off 237 -> 219 km/h, clear climb now; perf unchanged (top ~350-360, trim -0.1, roll 51, pitch 47 deg/s). A pilot rotating to 10-12 deg lifts off earlier. |
| 35 | VERIFIED (SP) | Airspeed dial on the right display: needle at 0 on the ground, ~250 km/h in the climb shot. Screen text line off. Old "TQ %" label above the dial covered by a dark strip (cockpit test 2026-10-12 11:29: label gone, strip clear of the dial and the lamps). |
| 36 | VERIFIED (SP) | Attitude indicator ball in the centre display: 20 deg nose-up shows mostly sky, 30 deg right bank tilts the horizon anticlockwise (right end up), climb shot shows the horizon below the symbol. |
| 37 | VERIFIED (SP) | 10 lamps, two columns: all-on test shot shows every lamp lit in its colour; on the ground FLAPS T/O + GEAR DOWN lit, in the climb all dark (correct). Flashing GEAR/STALL logic not yet seen lit in flight. |
| 38 | VERIFIED (SP) | No mod text on the game screen any more (weapon/ammo and gear/flaps lines removed; gear/flaps/airbrake/park brake are on the lamps). Selected weapon + ammo on the green LCD under the HUD glass, drawn live through a render target: cockpit test 2026-10-12 16:06 showed 12,7 MM MG / 499 RDS, 70 MM RKT / 14 RKT RIPPLE 1, MK 82 BOMB / 2 BOMB RIPPLE 1 (log + screenshots). Printed nav screen shows when nobody flies. Lamps now also work when the viewer is not the pilot. Key bind hints (bottom left) stay on screen (user 2026-10-12). Next publish. |
| 39 | VERIFIED (SP, cockpit test 2026-10-13 13:11: rear 1.50 m, pilot 1.56 m on the wing, 0 script lifts) - MP check on DEV after publish | Both seats use A29_GetOutAction: an engine teleport exit onto the wing root (the doors' ExitTeleportPositionInfo, local -1.3 1.58 0.5 / -0.3) instead of the animated get-out + script lift that fought the animation/network in MP. No climb-out animation any more. Cockpit test performs the seat's own action. MP needs the DEV server. |
| 40 | VERIFIED (SP, handling test 2026-10-13 12:30) - flight feel to be judged by the user on DEV | Automatic pitch trim in A29_FlightModel: with the stick centred (airborne, clean, > 180 km/h, bank < 45) the elevator trim follows the nose pitch rate until the nose holds still; kept while the pilot flies, fades out with flaps / on the ground. Offline model of PFC's equations (tools/pfc_trim.py) showed neutral stick = +2 g at 300 km/h. |
| 41 | VERIFIED (SP, handling test 2026-10-13 12:30) - flight feel to be judged by the user on DEV | Rotational airflow (omega x r) at every surface (PFC ignored rotation): aerodynamic roll/pitch/yaw damping and yaw-roll coupling; uniform angular damping 1.0 -> 0.5; dihedral effect + fuselage side force. Handling test kicks yaw+roll and checks the damping. |
| 42 | VERIFIED (SP, handling test 2026-10-13 12:30) - flight feel to be judged by the user on DEV | Dihedral effect (5 deg: the upwind wing lifts more) + fuselage side force: held rudder now slips, banks and turns the aircraft. Handling test holds full rudder 5 s, expects > 10 deg heading change. |
| 43 | VERIFIED (SP, handling test 2026-10-13 12:30) - flight feel to be judged by the user on DEV | Tail stall angles 18 -> 26 deg (full push + trim stalled the elevator surface), and the auto trim removes the built-in nose-up so the whole forward range is usable. Handling test: full forward > 15 deg/s and < 0.3 g, full back > 25 deg/s and > 3 g. |



Test round 1 (2026-10-13 12:15/12:24, single-player): cockpit 0 failures (both seats A29_GetOutAction, wing 1.56/1.53 m) but
the old wing lift still re-teleported each character every 0.2 s for 5 s (they settle ~1.4 on the low wing root at x -1.05):
that is the #39 bounce. Handling: full push -40 deg/s / -2.2 g, full pull 44 deg/s / 4.6 g, 5 s rudder = 23 deg turn +
35 deg bank, yaw/roll kick damps out - PASS; FAILS: hands-off climbed 94 m (trim held the 7 deg climb it reached), bank crept
to 23 deg (dihedral/side force used ground velocity -> crosswind looked like a permanent slip), roll rate 35 deg/s (was 51).
Round 2 changes: exit points to x -1.4/-1.45 on the flat wing, lift only from ground level (< 1.0 m); air-relative sideslip;
auto trim also pulls towards level flight (gain 2, level gain 0.4, max 5 deg/s); ailerons stall +-26 and flap fraction 0.6
(full deflection stalled the panel, like the elevator).

Round 2 (2026-10-13 12:30-12:57): handling 0 failures (hands-off 15 s: vs 0.3 m/s, +15 m, bank -8; push -54 deg/s -2.0 g;
pull 41 deg/s 3.2 g; roll 49 deg/s and stops; rudder 20 deg turn; settles; kick damps). #40-#43 VERIFIED (SP).
#39 cause found: the door teleport exit ignores ExitPositionInfo and put the pilot at the wing leading edge, where the wing
collider is missing - UCX_wing_l_inner covers only z -0.6..0.0 next to the cockpit and sits 4-8 cm below the visible skin
(visible wing root z -1.0..0.9, top 1.47-1.53). Characters stood with their feet in the wing and fell through when they
moved forward; the old lift then bounced them. Fix: A29_GetOutAction uses GetOutVehicle_NoDoor to m_vWingExit (pilot
-1.4 1.6 0.35, rear -1.45 1.6 -0.4); lift only from ground level; new walkway colliders UCX_wingwalk_l/r (hull of the
visible top surface + 12 cm, split_parts.py) - A29.xob rebuild + cockpit test pending.
Round 3 (2026-10-13 13:03-13:12): A29.xob rebuilt with UCX_wingwalk_l/r (the right hull had sliver faces and was rejected
by the importer - it is now a mirror of the left). Cockpit: 0 failures, 0 lifts. The spawned test pilot's AI walks off the
wing a few seconds after getting out, so the test checks 1.5 s after the exit.
## Next session (updated 2026-10-13 13:15)
- #39-#43 done and verified single-player (cockpit + handling tests). Waiting for the user's next publish and DEV server
  check: two players getting out (no bouncing, standing on the wing, walking forward on the wing root), flight feel.
- Tuning knobs if the user wants changes: A29_FlightModel "A29 Handling" / "A29 Trim" attributes in the prefab template
  (rotational-flow scales, dihedral 5, side force 9, auto-trim gain 2 / level gain 0.4), m_fAngularDamping 0.5.
| 44 | VERIFIED (SP, cockpit test 2026-10-13 23:54: both seats seated at once via A29_GetInAction, 0 failures) - DEV check after publish | Both seats use A29_GetInAction: engine teleport get-in straight into the seat (GetInVehicle forceTeleport) instead of the UH-1H animation, matching the teleport get-out (#39). No get-in animation any more. |

## Questions for you
- (none open)
