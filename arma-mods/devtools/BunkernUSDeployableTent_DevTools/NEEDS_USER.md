# Bunkern US Deployable Tent - needs the user

State 2026-10-14 23:50: validate 7 resources / 0 failures (no SCRIPT (E)); game test 4 (`-buttest`, Arland runway, no dialogs)
TEST COMPLETE failures=0. Ready for the DEV push (new: arsenal name "US Spawn Tent" + camo folded tent / preview).

Test screenshots: [file:///C:/Users/onlin/Documents/My%20Games/ArmaReforgerWorkbench/BunkernUSDeployableTent_DevTools/review/](file:///C:/Users/onlin/Documents/My%20Games/ArmaReforgerWorkbench/BunkernUSDeployableTent_DevTools/review/)
`C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\BunkernUSDeployableTent_DevTools\review`
- `BUT_1_us_frontleft.png`, `BUT_2_us_backright.png`, `BUT_3_us_side.png` - deployed tent, camo at 1/3 size (tiling 4.2)
- `BUT_4_us_vs_vanilla_fia.png` - ours next to the vanilla FIA tent
- `BUT_7_us_destroyed.png` - debris after destruction (same camo)
- `BUT_8_packed_item.png`, `BUT_9_inventory_vicinity.png` - packed tent in camo, on the ground and as inventory preview

## DEV server checks (automated tests are single-player only)
1. The arsenal lists it as **"US Spawn Tent"** with a camo picture (your server's arsenal menu is a mod I can't open in
   tests - the vanilla inventory preview shows the camo, so it should too). Take it - it fits in a backpack (2x2).
2. Deploy it while in a group; other US players (other groups too) can respawn on it; dismantle it again.
3. With Unlimited Deploy Points (6A1634DF949650EA) loaded: radio backpack and tent deployed by the same group at once.
   (Camo look + 1/3 size approved by the user 2026-10-14.)

## Decisions only the user can make
5. **Camo picture permission** - source known (relayed 2026-10-14): u/YankeeTwoKilo,
   https://www.reddit.com/r/camouflage/comments/1bb01t9/what_if_everything_was_alpenflage/ - credited in the addon's
   README.md. Permission to publish: confirmed by you in the tracked-vehicles session (relayed by the DEV orchestrator,
   2026-10-14) - nothing left to do here; publishing itself stays with you.
6. ~~Placed Everon tents~~ - decided 2026-10-14: leave the 21 placed BCO tents as they are; the new camo is only for
   the tent players take from arsenals (this mod already does exactly that).

Notes: spawn budget follows the game mode, like the radio (SUPPLIES in the GM test world). Destroying the deployed tent
removes the spawn point; the packed tent item stays on the ground (same as the vanilla FIA tent).
