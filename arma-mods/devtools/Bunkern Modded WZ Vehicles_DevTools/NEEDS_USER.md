# Needs the user (Bunkern Vehicles Mods - Rally Rebels + Coyota fix)

- (done 2026-10-12: No-Tail look approved, GM icons built, rear gunner get-in/out checked in game, DEV server test passed incl. other players seeing every gunner aim and fire.)
- (decided 2026-10-12: patched copy of Coyota's `SR5.agf` ships in this mod - one line, the empty prediction name of node
  `FLCloseDoor_OutAnim` set to vanilla's `PredictionVehicleGetInEnter`. Remove it and the tyre shim once Integrity updates.)
- **READY FOR THE DEV SERVER (2026-10-18 21:16, roof prompt fixed - needs a new push): all S1203 Rally Rebels + No-Tails + No-Tail Mk19.** Changes since the last push:
  - No-Tail (all 4 vans): rear gunner lower (brown box removed, crates 1-2 cm from the rear panel, gun sunk into the top
    crate, he sits on the brown 5.56 box, rear-passenger seat pose so his legs clear the crate); new rear-facing 2-seat
    bench against the front wall (vanilla M151A2 bench on two 7.62 cans), entry via the sliding door; new GM icons.
  - No-Tail Mk19: old 6T5 cradle hidden, braces removed, swivel under the pintle, aims down to -30 (E8, 2026-10-14; was -20) / up +10
    (forced -45 probe stops at -30, no clipping: review `Mk19_down30.jpg`).
  - All six S1203 vans: dash compass (copy of the Jackal's, own files) on the dash top above the gauges, tilted 50 deg (your pick).
  - All six S1203 vans: roof seat "Roof" (2026-10-14, your request + OK): passenger sits on the front of the roof, legs
    hanging in front of the windscreen between driver and gunner; prompt "Get in: Roof" on the front edge of the roof
    (your red mark, 2026-10-14; radius 0.5, visible from 2 m - before it sat at the grille with a tiny radius and could
    not be reached), get out lands in front of the van. Fixed 2026-10-18 (you: "still does not show up" on the 18:22 push): the prompts sat on the model-less roof part and the
    look-at never found them - they are on the van now. Test: the look-at of a player at the bumper picks "Get in: Roof"
    (screenshot `Roof_prompt_view.jpg`), he uses it and sits on the roof; notail/mk19/spawn1203 0 failures, validation 31/0. Review `Roof_seat.jpg`. The front gun still swings -32/+80 next to his legs.
  - Tests single-player, 0 failures (final 2026-10-14 16:02): notail (6 seats, rear gun hits 15 m behind), mk19 (6 seats,
    fires/hits, limits -30/+10), spawn1203 (9 seats), rearshots + roofshots (crate gaps, bench, compass, roof seat), validation 31/0.
  Review: [review folder](file:///C:/Users/onlin/Documents/My%20Games/ArmaReforgerWorkbench/Bunkern%20Modded%20WZ%20Vehicles_DevTools/review/)
  (`C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\Bunkern Modded WZ Vehicles_DevTools\review\`): `NoTail_rear_bench.jpg`,
  `Compass_final.jpg`, `Mk19_limit_poses.jpg`, `NoTail_icons_new.jpg`.
  DEV server checks: get in/out of the roof seat (prompt on the roof front edge - reachable from the bumper? other players see him seated on
  the roof); get in/out of the bench through the sliding door (prompt spots, both seats) and that other players
  see the bench passengers seated facing rearwards; rear gunner get-in/out still OK at the new lower spot; compass turns
  for every player; Mk19 aims down to -30 for other players too.
