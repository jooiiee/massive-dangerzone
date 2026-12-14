# DCL-120 Sight - needs the user

**Ready for the DEV beta push (2026-10-15):** Workbench project `addons\DCL120Sight` has all progress, validates with
0 failures (no SCRIPT (E)), last game tests passed (keys, inv, rmr - inv run by the orchestrator, user confirmed).
Publish only `DCL120Sight` - never `DCL120SightTest` (dev-only test project).

Server mod list needs **Nested Attachments - Core** (6A3CCEC67529CE12). Lasers come from RIS Laser Attachments /
Attachment Framework, mini dots from e.g. Rayzis Optics (only if you want those items).

## Changed since the first DEV push (DEV feedback 2026-10-14)
- Dial and dot did not follow PgUp/PgDn on DEV (HUD did). They now read the weapon's zeroing (the HUD value), and each
  range change writes `[DCL] range <m> m -> index <i>` to the client console.log.
- Rear rail "did not work": an item dropped onto the weapon from the inventory took the first fitting rail = top.
  The rear rail now comes first, so mini dots (very short optics: FastFire 3, DeltaPoint Pro, Romeo 8T, ...) go to
  the rear; bigger optics still go on top.

## DEV server checks (only a real server can show these)
1. PgUp/PgDn: 25 / 400 / 800 / 1200 m - the dial turns AND the dot drops. If not, send the client console.log
   (`Documents\My Games\ArmaReforger\logs\<newest>\console.log`): no `[DCL] range` lines = the script does not run there.
2. Shoot at a known distance with the dial on that range, dot on the target.
3. Mini dot from the inventory onto the gun -> rear rail; a second optic -> top rail. Also try "Attach" on the rear
   rail while inspecting the weapon.
4. Lasers on the left/right rail (beam direction), another player sees all items in the same places.
5. Detach the sight with items on its rails: the items come off with it, nothing left floating.

## Known
- Aiming through a Rayzis Optics Burris FastFire 3 puts the camera far behind the dot - it does the same on a plain
  rail without the DCL-120 (baseline test), so it is that optic, not this sight.
- The dial position and the dot drop are worked out on each player's own machine (only your own dot matters).
- Missing string `AR-UserAction_DetachDCL-120` in the log: the vanilla detach action builds its string id from the
  item name; a log warning only (not looked into further).
