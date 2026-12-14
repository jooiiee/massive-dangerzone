# Bunkern Combat-Ops Fixes - working notes

Project: `addons\BunkernCombatOpsFixes` (ID BunkernCombatOpsFixes, GUID B307C3E311254E0E, TITLE "Bunkern Combat-Ops Fixes").
Goal: new copies of the 3 vanilla Combat Ops scenarios (Arland, Everon, Kolguyev, in that order) where:
1. all factions (US, USSR, FIA, CIV) are in the faction manager, 2. players are US only, 3. AI enemy USSR,
4. GM can spawn vanilla + modded vehicles of all 4 factions, 5. full US arsenal at each spawn / patrol base /
hideout (not at Arland's random hidden checkpoints), 6. mod name "Bunkern Combat-Ops Fixes".

## Build pipeline (re-runnable)
1. `python -I make_scenarios.py [--reset=<Map>|--reset=all]`
   - copies the vanilla CO world (binary) to `worlds/BCO/BCO_CombatOps_<Map>.ent` (new GUID) if missing / reset
   - writes `Missions/BCO_CombatOps_<Map>.conf` from the vanilla header (name, author, faction aliases)
   - writes our prefabs `Prefabs/BCO/BCO_ArsenalCrate_US.et`, `BCO_Tent_Deployable_US.et`
   - after a Workbench save: converts the old text layout to `<world>_Layers/default.layer` and adds the
     missing FIA/CIV factions to Kolguyev's faction manager (text edit)
2. `wb.ps1 -Mod BunkernCombatOpsFixes -Plugin BCO_EditWorldsPlugin -Extra "-bcoMap=<Map>" -DoneMarker "[BCOE] edit finished"`
   (Kolguyev first time: add `-bcoForceSave=1` to get a text world), then `make_scenarios.py` again.
   Re-running the plugin must report `0 changes, 0 errors`.
3. `wb.ps1 ... -Plugin BCO_ValidatePlugin -DoneMarker "validation finished"`
4. `game_test.ps1 -Mod BunkernCombatOpsFixes -Flag bcotest -World "{GUID}Missions/BCO_CombatOps_<Map>.conf"`
   (`-bcotest=hideouts` on Everon: picture of every added arsenal crate from its hideout's spawn point)
GUIDs: `guid_registry.json`. Mission headers: Arland {AB330D1BF0393847}, Everon {26B6046BF02E2B18},
Kolguyev {C80F4CD933BC679A}.

## What each scenario changes
| Map | Changes |
|---|---|
| Arland | USSR/FIA not playable; FIA loadout removed; the 4 insertion camps' `AmmoBoxCache_CP` (fixed short item list) -> `ArsenalBox_US` (same model, full US catalog). Area_A..G spawn points (hidden checkpoints) unchanged |
| Everon | US playable, FIA not; forced faction FIA -> US; header alias FIA -> US (+ SCR_FactionAliasComponent added - Everon had none) so all FIA-keyed scenario-framework layers/tasks/markers/triggers become US; loadouts -> US Rifleman + US arsenal loadout; 25 spawn slots E_SpawnPoint_FIA -> E_SpawnPoint_US (3 start hideouts in Area_28 + 22 hideouts); new slot `BCO_Arsenal_<spawn slot>` with BCO_ArsenalCrate_US 1.5 m right of each; deployable tents -> US (6 slots + 15 placed) |
| Kolguyev | faction manager (FactionManager_USxUSSR) gets FIA + CIV; everything else was already right (US players, 17 patrol bases all with full US arsenals - the 7 AmmoBoxArsenal_Weapons_US crates are set to all item types) |

Time/weather, all maps (user 2026-10-11, replaces the earlier fixed 09:00 + Clear): random start time 06:00-18:00
(game mode's SCR_TimeAndWeatherHandlerComponent: m_bRandomStartingDaytimeRange 1, range 6:00-18:00, random weather 1,
weather changes 1, no predefined start states - m_aStartingWeatherAndTime cleared). Mission headers = vanilla
Kolguyev's lines: m_bRandomStartingDaytime 1, m_bRandomStartingWeather 1, m_bRandomWeatherChanges 1, no override flag.

## Vanilla sources
| Map | Mission header | World (binary EBIN, parent terrain) |
|---|---|---|
| Arland | `{DAA03C6E6099D50F}Missions/24_CombatOps.conf` | `{337D57F78523846D}worlds/MP/Coop_CombatOps_Arland.ent` |
| Everon | `{DFAC5FABD11F2390}Missions/26_CombatOpsEveron.conf` | `{DD7AD4B9C86CFDCE}worlds/MP/Coop_CombatOps_Eden.ent` |
| Kolguyev | `{CB347F2F10065C9C}Missions/CombatOpsCain.conf` | `{DC9B04B7532FB64B}worlds/MP/Coop_CombatOps_Cain.ent` |
Extracted copies in `vanilla/`, text dumps in `dump_<Map>.txt` (`BCO_DumpWorldPlugin`; `dumppath.py` prints entity paths).
The old user attempt `addons\CombatOpsZeusFix` (2026-09-25) overrode the vanilla headers in place - reference only.

## Lessons (engine/tooling)
- Saving a copied binary world from the World Editor writes text, but in the OLD layout; reopening it gives a modal
  "File data structure of the world is obsolete..." that hangs command-line Workbench -> make_scenarios.py converts.
- `WBModuleDef.Save()` writes nothing when nothing was modified.
- `CreateEntity(...)` ignores the name argument (auto "SlotNNNN"): use `RenameEntity`.
- `CreateObjectArrayVariableMember` cannot create a member inheriting a .conf (e.g. a faction) -> text edit.
- Faction aliases from the mission header only work if the faction manager has `SCR_FactionAliasComponent`.

## Test results 2026-10-10 (single-player, diag game, -world <mission .conf>)
- Arland 19/19 PASS, Everon 19/19 PASS, Kolguyev 24/24 PASS: 4 factions (GM vehicles US 46, FIA 20, CIV 58,
  USSR 22), only US playable, PLAYERS->US, OPFOR->USSR (Everon FIA->US), all start spawn points US with a 173-item
  US arsenal within 1.3-12 m, player spawns as US. Kolguyev error set compared with vanilla Kolguyev: same classes.
- Everon `-bcotest=hideouts`: pictures of all 25 crates from their spawn points (green marker). Crates placed by the
  edit plugin's collision search (`-bcoReplace=1` re-places); fallbacks (no free spot, 1.5 m right): HO_4_Spawn3
  (Le Moule), HO7_Spawn2 (Montignac - crate end very close to a bunk bed rail).

## Test results 2026-10-11 (09:00 / clear weather)
- 09:00 + "Clear" confirmed in game on all three maps; full harness passes on Arland, Kolguyev, Everon (2 runs).
- Everon: 2 of 6 runs today froze ~30 s after start - one logged the vanilla VME
  `SCR_CallsignGroupComponent.OnAIAddedToGroup` (null agent) while tasks were generated, the other logged nothing.
  Not yet known whether vanilla Everon CO does the same: 2 vanilla runs did not show it, but the harness crashed on
  vanilla (no US spawn point -> m_SpawnPoint null in LookAtNearestArsenal), so those runs are weak evidence.

- After switching to random 06-18 (21:38-21:50): Arland 1/1, Kolguyev 1/1, Everon 3/4 passed (starts 07:00-17:00,
  Rainy/Cloudy/Clear seen). The failed Everon run froze silently right after "[BCO] scheduled", i.e. in the first
  frame where the scenario framework builds its areas/tasks - the same step as all earlier Everon freezes. So the
  09:00 setting was NOT the cause. Everon today: 3 freezes in 10 runs; 2026-10-10: 0 in 4.

## Everon batch 2026-10-12 (run_everon_batch.ps1 -Count 10, results in everon_batch_results.csv)
- Vanilla 10/10 and modded 10/10 completed: no freeze at init, no VME, no callsign exception. Modded start times
  06-17 h, all weather types seen. The 3 freezes of 2026-10-11 (3 of 10 modded runs) did not come back; they were
  not reproduced in 20 runs, so no evidence that the mod causes them. If it shows up again: run the batch again
  and compare the CSV; the freeze always sat in the first frame of scenario init (task generation).

## Open / to verify
- Nothing open (2026-10-12): crates reviewed OK, Everon batch done (no freezes), DEV server test good, public release
  item closed by the user. DEV server feedback is being collected in BUGLIST.md (no fixes until the user says so).
- The test harness `Scripts/Game/BCO/BCO_AutoTest.c` STAYS in published builds (user rule 2026-10-12): it only
  starts with -bcotest and never on a dedicated server.
