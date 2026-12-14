# A-29 bug list - Aviation Toolkit build, step 8 manual tests (started 2026-10-16)

Collected while the user flies (gamepad). List declared complete by the user 2026-10-16 ~22:05 - fixing.

1. Key hint at the bottom left says "start engine" although the engine is already running.
2. No engine sound.
3. Tail strike when rotating for take-off.
4. The aircraft does not sit on its wheels: it rests too low, with the main wheels sunk into the runway (user screenshot
   2026-10-16). The user sees this as the cause of #3. Likely the flight model's gear legs: contact height / spring
   stiffness in the FGFDMExec gear block do not match the modelled wheels.
5. The wheels need more grip on the ground.
6. Full throttle down the runway does not reach take-off speed before the runway ends (Everon main runway, ~870 m
   between the end markings). Note: the automated test only left the ground at ~229 km/h after ~21 s of roll with
   15 deg flaps - lift-off speed is far too high (real A-29 ~160-170 km/h); #4 (sitting low / belly drag) may add to it.
7. NEW: throttle indicator. For now a simple one on screen (user's exception to the "no mod text on screen" rule
   from #38); it moves to the instrument cluster later.
8. (added 2026-10-16 after the list) Acceleration on the take-off roll is weak.
9. (request 2026-10-16) GEAR DOWN light flashes while the gear is not locked up or down. Done in
   A29_VisualsComponent (2 Hz while 0.01 <= gear < 0.99), compiles with the next run.
10. (request 2026-10-16) Gamepad flaps: D-pad right is the inventory -> flaps on D-pad down (vanilla: binoculars/compass
   gadgets only; D-pad up = vehicle lights). Airbrake stays on D-pad left.
11. (2026-10-16) Very sensitive on the runway (ran off on the take-off run) and to small left/right stick inputs in the
   air; big inputs act as usual (gamepad). Done in A29_FlightComponent: analog inputs get a 5 % deadzone + expo 0.6
   (y = x(1 - e + e x^2): 20 % stick -> 8 %), pitch/roll/rudder; keyboard unchanged. Nose-wheel steering fades from
   3 m/s over 17 m/s to 8 % (was from 5 m/s over 25 m/s to 15 %). Open: the small uncommanded drift to the right on the
   take-off roll (test pilot holds it with ~0.07 rudder).

## Confirmed working (user, manual test)
- Gamepad: right stick flies the aircraft, R1 + right stick free look (2026-10-16, pilot seat ForcedFreeLook 0).

## Fixes (2026-10-16, not yet game-tested)
1. New hint conditions A29_EngineOnCondition / A29_OnGroundCondition (A29_IsInA29Condition.c) replace the vanilla
   engine-on / ground-contact conditions, which ask a car/helicopter controller the aircraft no longer has (start hint
   always shown; gear/flaps/airbrake hints never).
2. A29_VisualsComponent.UpdateEngineSound plays SOUND_SWITCH_ENGINE_ON/ON + loops SOUND_TURBINE_LP, SOUND_MAINROTOR_LP,
   SOUND_TAILROTOR_LP with the engine switch, SOUND_ENGINE_OFF on stop, loops end when the spool reaches 0.02
   (vanilla starts engine sound from a vehicle controller - none on the toolkit aircraft; same approach as the C-47).
3./4. Gear legs placed from measured tyres (blender/measure_wheels.py): the static compression was added on the wrong
   side, so the aircraft sat 0.32 m low on its belly. Mains y 0.624 (r 0.294), nose y 0.785 (r 0.209). Sits ~2.6 deg
   nose-down on all three tyres; tail strike at +11.7 deg (blender/measure_tail_clearance.py).
5. Grip: staticFCoeff (= side-force peak) 1.0 -> 1.3 mains, 0.85 -> 1.2 nose; dynamic 0.6 -> 0.8. Most lost grip was
   the weight on the belly instead of the tyres (#4).
6. Expected to follow from #4: with rotation to ~10 deg + take-off flaps, CL ~1.4 -> lift-off ~176 km/h. Aero data
   unchanged; check in the next tests.
7. Temporary on-screen "THROTTLE nn %" line for the pilot (A29_VisualsComponent m_bShowThrottle, bottom centre).
6. Test 22:53/22:59 (firm rotation, +20 % lift via tools/make_a29_xml.py LIFT_SCALE): tyres unload at ~175-190 km/h
   at 6-7 deg; the "lift-off" logged at 15 m height was 253 km/h because the climb is slow (thrust, #8).
8. Cause: the propeller config was scaled from the C-47's 139 in HS139V; the A-29's 94 in prop absorbs ~D^5 = 14 % of the
   power, so the engine over-revved (~4000 rpm vs max 2700) and made little thrust. Needed Cp ~0.34 at 2000 prop rpm for
   1600 hp -> CpFactor 1.05 -> 3.0, CtFactor 1.6 -> 4.5 (same Ct/Cp ratio): ~17 kN static thrust.
   Test 23:03 (resized prop): engine governs at 2700 rpm (was ~4000), top speed 343 km/h (was 383; target ~350),
   0-100 km/h ~8.5 s, 0-150 ~13 s (~270 m), 0-190 ~17 s; 0 failures. All 8 items fixed, waiting for the user's manual check.

## Ground handling investigation (2026-10-17) - user: "can't turn left on runway" (gamepad stick, take-off roll)
- New test mode `-a29test=taxi` (A29_AutoTest.TickTaxi): full throttle, above 70 km/h full LEFT rudder 2 s, straight
  2 s, full RIGHT rudder 2 s; brake; then 30 % taxi with full left 6 s / right 6 s. Logs speed, turn rate, nose steer.
- Run 20:30 (nose tyre grip 1.2): no input -> straight (drift -0.2..-1.3 deg/s to the LEFT, prop). Full left 2 s ->
  -40 deg, after release the turn ACCELERATED to -75 deg/s (ground loop), full right could not stop it (FAIL).
  Slow taxi: left and right both fine (+-30..40 deg/s).
- Cause found: on three wheels nose load x lever = mains load x lever (static balance), so equal tyre side-force
  coefficients cancel -> no directional stability; the grip raise of #5 made the nose tyre nearly as grippy as the mains.
- Fix: nose tyre staticFCoeff 1.2 -> 0.45, dynamic 0.8 -> 0.4 (step6/a29_fdm_block_draft.txt, rendered + compiled).
- Run 20:34 (nose 0.45): full left 2 s -> -19 deg (was -40); after release the turn holds at ~-22..-26 deg/s
  (no longer accelerating, but does NOT straighten); full right reduces it -27 -> -10 deg/s in 2 s (still FAIL by the
  test's +3 deg criterion). So: neutral, not yet self-straightening.
- NEXT (not started, user stopped testing 2026-10-17): by the numbers the mains (1.3) should now dominate clearly, so
  suspect the toolkit's moment arms: FGForce moments use MassBalance.StructuralToBody = location -
  physics.GetCenterOfMass() (ft). If GetCenterOfMass() is not our CoM (0 1.35 0.18), the mains' lever is ~0.07 m instead
  of 0.25 m. Plan: log GetPhysics().GetCenterOfMass() and each FGGear's GetBodyX/Y/ZForce() + GetMoments() in TickTaxi,
  then fix (CoM / gear positions / nose castering at speed). Also consider: steering fade minimum 8 % may be too low for
  gamepad users; real A-29 pulls left on the roll (prop) - realistic, keep moderate.
