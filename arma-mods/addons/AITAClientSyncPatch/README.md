# All Items To Arsenal - Client Sync Patch

Version 1.0.0 - patch for **All Items To Arsenal** (`69AAE2C23EA0B699`), which this mod requires.

## The problem

All Items To Arsenal (AITA) puts every faction's items into every faction's arsenal. It does this when the
mission starts, but **only on the server**. On a dedicated server, each player's game keeps the normal
per-faction item lists. The arsenal screen is built on the player's machine, but taking an item is checked
on the server against the arsenal faction's item list, so the two can disagree and taking items of
another faction fails.

## The fix

This patch runs AITA's own merge on every machine (server and every player), once per mission:

- server: AITA already merged in `OnGameStart`, so the patch only marks it as done;
- players: the patch merges in `OnGameStart`, and also the first time any arsenal is read
  (`SCR_ArsenalComponent.GetFilteredArsenalItems`), in case the player's `OnGameStart` runs before the
  faction catalogs are ready.

It contains no code or data from AITA; it only calls AITA's `AITA_MergeAllCatalogs()`.

## Loadout saving at every arsenal

Arsenals have a loadout save type (vanilla arsenal boxes use "faction items only"), and save actions
only work for the arsenal's own or a friendly faction. With this patch, every arsenal whose saving is not
switched off behaves as "no restrictions", and loadout-save actions work at any faction's arsenal: any
player can save any mix of items at any arsenal. This covers the vanilla "Save loadout" action and other
mods' save actions built on the same base (e.g. Integrity Loadout System's), matched by class name.
Other actions on arsenals (resupply etc.) keep their faction rules.

- Arsenals with saving disabled stay disabled.
- A server's loadout save blacklist still applies.
- A saved loadout still only loads for the faction it was saved with (vanilla rule).
- Game Master's arsenal save setting shows "No restrictions" for these arsenals.

## Install

Add it to the server's mod list together with All Items To Arsenal (players download it automatically).
Load order does not matter: it declares AITA as a dependency.

## Testing on a server

1. Join as a US player, open a USSR arsenal, take a US item and a USSR item.
2. Client log (`Documents\My Games\ArmaReforger\logs\<date>\console.log`) should contain
   `[AITAP] merging catalogs on this machine (server=0)` followed by
   `[AITA] All Items To Arsenal merge complete.`
3. Server log should contain `[AITA] All Items To Arsenal merge complete.` once, and **no**
   `RpcAsk_ArsenalRequestItem: Player ... tried to buy an item which is not avialable in the arsenal`.
4. With US and USSR items on you, use "Save loadout" at the USSR arsenal, then respawn with that loadout.

## Known limits

- Tested in single-player only (one machine is server and client). The fix targets the dedicated-server case.

## Credits

All Items To Arsenal by its Workshop author - this patch only fixes multiplayer sync and needs the original mod.
