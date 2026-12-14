# AS365 Dauphin Fastroping - bug list

All four fixed 2026-10-10 (single-player test: 0 failures; placement checked with close-up screenshots).
Positions are set in `gen_prefabs.py` (run it to regenerate the prefabs).

1. DONE - The "Extend Fastrope System" prompt (FRIES: prepare / cut ropes / retract) floated on the bare cabin
   ceiling. Now on the cockpit overhead switch panel, at (-0.105, 0.165, 3.95).
2. DONE - The fast ropes hang from the roof-edge pylons (white fitting under each pylon's cap) instead of the
   rescue hoist hook: right (1.25, 0.22, 2.08), left (-1.26, 0.22, 2.09).
3. DONE - The left rope is back (own rope prefab TDPFR_Fastrope_Dauphin_L.et); Deploy Ropes works at both
   front cabin doors again.
4. DONE - Rear passenger row: each rope has a second Fastrope prompt in the middle of the rear cabin door
   (z 1.9), next to the one in the middle of the front door (z 3.0).
5. Spawning/placing the Dauphin puts it partly below the ground (original Tartan mod problem: Game Master builds the
   placement preview with the prefab root at ground height, and the Dauphin's landing gear rays start only 0.5 m
   above each wheel, so it cannot climb out). Fix: `TDPFR_GroundFixComponent` on the override - while the
   helicopter stands still (server), checks how far each landing-gear wheel is below the ground and lifts it onto
   its wheels (at most 3 lifts a minute). Test: `-tdpfrtest=sunk` (spawns it 0.5 m too low). Status: built and
   compiled, game test pending.
6. No Fastrope prompt at the rear doors (user, from a rear seat: only Get out / Close). Cause: the Fastrope point
   (1.0, -0.4, 1.9) sat ~0.2 m from the door's own Close / Get out points, which win. Fix: Fastrope prompts moved
   to the upper middle of each door opening (front (±1.0, -0.1, 2.95), rear (±1.0, -0.1, 1.85)), ~0.45 m from the
   door points; Deploy Ropes moved to the front door's forward top corner (±0.85, 0.05, 3.4). Needs a player check
   in game (the automated test triggers actions directly and cannot see which prompt wins).
7. Ropes not under the pylons' silver cylinders (user screenshots from the cabin). The user marked the attach point
   in red on two views per pylon; solved with a camera model (fit 1.7 px): rope tops now right (1.342, 0.224, 2.05),
   left (-1.344, 0.223, 2.053) - ~8 cm further out than before. Close-ups confirm each rope hangs from the bottom
   of its silver cylinder (sent to the user for a final check).
