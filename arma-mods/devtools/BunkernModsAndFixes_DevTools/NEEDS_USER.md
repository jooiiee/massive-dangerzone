# Bunkern Mods and Fixes - checks for the DEV server

## Bipod compatibility (AFW Leapers UTG 360 on FN SCAR-L/H and FN ARKA) - 2026-10-18

Single-player test 4 (`game_test4.log`): 0 failures except the prone bipod-key check, which is a test flaw (the rifleman
still held his own M16, so the key acted on that). Freeze in test 3 was the occasional random game freeze (test 4 ran the
same steps cleanly).

Please check on DEV:
1. Take the UTG bipod and a SCAR-L, SCAR-H and FN ARKA (full + CQC). Variants with a fitted foregrip: take the foregrip off
   first, then attach the bipod (inventory drag or the weapon's attach action).
2. With a foregrip on, the bipod must be refused, and the other way round.
3. Prone with the bipod on: press the bipod key (default B) - legs unfold, and the rifle rests on them. Press again to fold.
   **Not proven by the automated test yet.**
4. Other players see the unfolded bipod (multiplayer is untested - all tests were single-player).
5. Height on the rail looks right in first person too (set from your marks: SCAR -2 cm, ARKA -3 cm).

Dependencies (2026-10-19): Attachment Framework, FN SCAR -HEAVY and LIGHT-, FN_ARKA - all load automatically with this mod.
