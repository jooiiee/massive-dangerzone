# Bunkern Combat-Ops Fixes

Three new scenarios, built as copies of the vanilla Combat Ops scenarios (the vanilla ones stay unchanged):

- **Bunkern Combat Ops: Arland**
- **Bunkern Combat Ops: Everon**
- **Bunkern Combat Ops: Kolguyev**

All three now work the same way:

- **Players are US.** No other faction can be picked.
- **Enemy AI is USSR**, as in vanilla.
- **All four factions (US, USSR, FIA, civilians) are loaded**, so the Game Master can spawn vehicles, units and
  props of every faction. That includes vehicles that other mods add to the factions' vehicle lists.
- **Full US arsenal at every player spawn:**
  - Arland: the insertion camp's small preset supply cache is replaced by the full US arsenal. The hidden spawn
    points you unlock during the mission get no arsenal (as in vanilla).
  - Everon: you now start as US instead of FIA. Every hideout (the three start hideouts and all the hideouts you can
    unlock) has a US arsenal crate next to its spawn point. The loose gear in the hideouts is still there.
    Deployable respawn tents found in the world work for US.
  - Kolguyev: the patrol bases already had full US arsenals. FIA and civilians are now loaded for the Game Master.
- **Time and weather:** each mission starts at a random time between 06:00 and 18:00 with random weather, and the
  weather keeps changing during the mission (all three maps now use Kolguyev's vanilla setting).

## Notes

- Requires only the base game.
- Tested in single-player and on a dedicated server.
- The mod contains a development test script. It only runs when the game is started with the `-bcotest` launch
  option and never on a dedicated server, so it has no effect in normal play.

## Credits

Scenarios, worlds and assets: Bohemia Interactive (Arma Reforger Combat Ops). Changes: Bunkern.
