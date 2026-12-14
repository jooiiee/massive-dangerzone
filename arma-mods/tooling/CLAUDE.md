# Arma Reforger modding workspace

This folder is the game's **downloaded-mods folder** (`addons/` = Workshop mods, packed). The mods we
*make* live elsewhere, as Workbench projects (see Paths). Per-mod facts and decisions are in Claude's
auto-memory; this file holds the knowledge that applies to every mod.

Skills for this project (in `.claude/skills/`):
- `reforger-vehicle-import`: turn a 3D model (Sketchfab/.blend/.fbx) into a drivable/flyable vehicle mod.
- `reforger-vehicle-test`: validate, launch the game with a scripted test and check logs and screenshots.
  It also holds the shared runner scripts (`wb.ps1`, `game_test.ps1`).

## Paths

| What | Where |
|---|---|
| Game (+ `ArmaReforgerSteamDiag.exe`) | `E:\SteamLibrary\steamapps\common\Arma Reforger` |
| Workbench (`ArmaReforgerWorkbenchSteamDiag.exe`) | `E:\SteamLibrary\steamapps\common\Arma Reforger Tools\Workbench` |
| Vanilla data paks + `resourceDatabase.rdb` | `<Game>\addons\data`, `<Game>\addons\core` |
| Downloaded mods (packed, read-only for us) | `E:\ArmaReforger\Mods\addons\<Name>_<GUID>` |
| **Our mod projects** (Workbench addons) | `C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\addons\<ModId>` |
| Dev tooling per mod (never packed) | `C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\<ModId>_DevTools` |
| Workbench logs | `C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\logs\logs_<date>\console.log` |
| Blender 4.5 LTS | `C:\Program Files\Blender Foundation\Blender 4.5\blender.exe` |
| Python 3.11 (has Pillow), ffmpeg | on PATH |

`-addonsDir` for both Workbench and game must list all three addon roots:
`E:/SteamLibrary/steamapps/common/Arma Reforger/addons,E:/ArmaReforger/Mods/addons,C:/Users/onlin/Documents/My Games/ArmaReforgerWorkbench/addons`

Not installed: the dedicated server (Steam tool "Arma Reforger Server"). Multiplayer has only been
tested by the user on their own server ("BUNKERN Dev Server").

**Duplicate GUIDs:** once the user publishes a mod, a packed copy lands in `Mods\addons` with the same GUID
as the Workbench project (e.g. `A-29SuperTucano_79302EBF48B05BFE`, `AS365DauphinFastroping_349F039FE10FC150`).
**All development and automated testing uses the Workbench project; only the user's server tests use the published
copy.** `wb.ps1` and `game_test.ps1` check the "Loaded addons:" list in console.log and print
`addon source OK: <GUID> from <path>` (exit 4 and kill if the GUID came from anywhere else) - confirm that line in
every test report.
**Dependencies that are also our projects load from `Mods\addons` by default** (first addons root wins): the Rally Rebels'
Mk19 shots showed the user's last *published* Assault Vehicle Pack, not the pack session's fixes (2026-10-14). Pass
`game_test.ps1 -DevDepsFirst` to search the Workbench projects first, and check the dependency's `gproj:` line in console.log.

## Working with the user

- **Game launches are gated:** only launch the game when the user has been idle ~3 min (`game_test.ps1`
  waits for it), or right away when they say "run now" / "resume testing" (`-WaitIdleSec 0`) - that
  applies to that batch of tests. Game windows steal focus while they work.
- **Parallel sessions:** other Claude sessions may be testing another mod at the same time. Never start a game
  while another Arma Reforger instance runs or another session's test holds `game_test.lock`; `game_test.ps1`
  checks both, so always launch through it. Command-line Workbench pops up a window too, so `wb.ps1` also waits for
  3 min of user idle (`-WaitIdleSec`, default 180; 0 only on "run now"). `wb.ps1` waits for the same lock (one test slot for command-line Workbench
  *and* game across all sessions; never use the old lockless copies in `SuperTucano_DevTools/workbench`). A
  `game_test.priority` file next to the lock (project folder name, set by the DEV orchestrator) reserves the slot for
  that project; both scripts wait while it names another one (ignored when older than 4 h). Normal order:
  `test_priority.txt` (project folder names, highest first; set by the user) - when the slot frees, the highest-ranked
  ready waiter goes next (heartbeats in `test_queue\`). Keep runs short so lower ranks still get turns. `wb.ps1` picks the new log folder whose console.log names its own
  `addon.gproj` (it once read another session's "validation finished" and killed its Workbench early).
- **Never write into the game install** (`E:\SteamLibrary\...\Arma Reforger`): it is read-only for us. Check the
  argument order of helper scripts (`rdb.py`'s first argument is the *output* file; it once emptied the vanilla
  `resourceDatabase.rdb` - repaired with Steam "Verify integrity of game files").
- **Compile before every launch:** run the mod's validate plugin (it compiles scripts) after every script
  edit and before every game launch. A skipped compile once left a "Can't compile Game script module"
  dialog in front of the user.
- **Never click Workbench "Script Authorization Required" dialogs** - that is the user's security decision.
  `wb.ps1` kills its own Workbench instance and reports the dialog text. Avoid the cause instead (no
  `FileIO` in plugins; see Assets).
- **Fix/bug lists:** when the user says "make a list, don't start yet", collect items in
  `<ModId>_DevTools/FIXLIST.md` (or `BUGLIST.md`), re-show the numbered list after each addition, and
  only start fixing when they say the list is complete. If they say an item is not a mod bug, remove it.
- **Placement is decided visually:** for positions (rope anchors, action prompts, seats, pylons) take
  side + front close-ups with coloured markers and let the user mark the spot in red on the screenshot.
  The user checks screenshots for visual problems (static propeller, floating pods, stray ammo box) - so
  verify with screenshots too, not only with logged numbers/bone readouts.
  Exception: **get-in/get-out and other interaction prompt spots** are reviewed by the user *in game* (walking around
  the vehicle) - marker screenshots of action contexts did not help (Jackal, 2026-10-11). Put them on NEEDS_USER as
  an in-game check and offer a `manual` test session.
- **Publishing** to the Workshop is done by the user under their Bohemia account (Workbench Publish).
  **"Prepare for Workshop / server push" means (user, 2026-10-14): the Workbench project is complete and compiles** -
  all progress so far is in it, validate shows 0 failures and no `SCRIPT (E)`, and the last game test passed. Do NOT
  track or write version numbers (the Workbench publish tool handles them), Workshop descriptions or thumbnails/screenshots
  (the user writes descriptions and asks for screenshots when needed).
- Never claim something was tested in multiplayer: all automated tests run single-player (one machine is
  server and client). List what a real server still needs to prove.

## Enfusion resource basics

- Resources are referenced as `"{GUID}path/file.ext"`. Each file has a `.meta` holding its GUID. Paths
  are relative to the addon root and never start with `/` (a doubled slash once produced `{GUID}/...`).
- `.et` = entity prefab (inherits from a parent `.et`), `.conf` = config, `.ct` = component template,
  `.emat` = material, `.xob` = built model (from `.fbx` + `.txo`), `.edds` = built texture,
  `.acp` = audio project, `.ent` = world, `addon.gproj` = project (ID, GUID, dependencies).
- **Override a resource of another mod / vanilla** by creating a file at the *same path with the same
  GUID* in our addon: `.conf` overrides act as diffs (used for entity catalogs); `.et` overrides replace
  the prefab for everything that references it (that is how "replace the helicopter in the spawn menu"
  works without new catalog entries).
- When overriding or inheriting, **component and container IDs must match the parent's** (`{ID}` after
  the class name) or you get a second component instead of a change. Pin your own component IDs with a
  readable pattern (e.g. `{A29A000000000001}`).
- Look at other mods' content by extracting their `data.pak` (`pakx.py`) and map path -> GUID from any
  `resourceDatabase.rdb` (`rdb.py`); both scripts are in the `reforger-vehicle-import` skill.
- Text resources can be generated: keep templates in `<ModId>_DevTools/gen/templates` and render them
  with `gen.py` (resolves `{{ref:path}}` to `{GUID}path`, writes `.meta`, keeps GUIDs stable in
  `guid_registry.json`; files named `!X.conf` keep the vanilla GUID = override).
- **`{{id}}` must be unique across mods:** gen.py hashed only the output path, so two mods overriding the same
  catalog (`!Vehicles_EntityCatalog_US.conf`) got identical `SCR_EntityCatalogEntry` ids and, loaded together, one
  mod's entry replaced the other's (FAV vs Jackal, 2026-10-11). Hash the mod name in too (`SEED`, as in
  `ChenowthFAV_DevTools/gen/gen.py`); check a shared catalog with `grep SCR_EntityCatalogEntry` across our addons.

## Workbench and game from the command line

- Workbench headless-ish: `ArmaReforgerWorkbenchSteamDiag.exe -gproj <addon.gproj> -addonsDir <...>
  -wbModule=ResourceManager -plugin=<PluginClass>`; the plugin's `RunCommandline()` runs. Use `wb.ps1`.
- Resource builds (`RebuildResourceFile`) are **asynchronous**: the plugin must not exit; the wrapper waits
  for output files (`-WaitFiles`, delete the old `.xob` first) or a log marker (`-DoneMarker`), then kills
  Workbench.
- Prefer plugins that end with `Workbench.Exit(0)`; `wb.ps1` waits 60 s for a clean exit before killing.
- **The game's `<Game>\addons\data\resourceDatabase.rdb` is shared by every Workbench and session.** If it is
  empty/invalid, each Workbench start logs "ResourceDB: invalid cache file format" + hundreds of "Wrong GUID/name"
  errors and worlds will not open (2026-10-10: one session emptied it while another was working). Do not modify it
  without telling the user; Steam "Verify integrity" (game closed) restores it.
- Binary worlds (`EBIN` header, e.g. the vanilla Combat Ops worlds) can be read through the World Editor API:
  a ResourceManager plugin does `Workbench.OpenModule(WorldEditor)`, `SetOpenedResource(world)`, then walks
  `GetApi().GetEntity(subScene, i)` (subscene 0 = terrain world). See `BunkernCombatOpsFixes` `BCO_DumpWorldPlugin`.
- **Editing a world from a plugin** (`BCO_EditWorldsPlugin`): `BeginEntityAction` / `SetVariableValue(src,
  {ContainerIdPathEntry("components", i)}, key, value)` (bools as "1"/"0") / `EndEntityAction`, then
  `WorldEditor.Save()`. Gotchas: Save() writes nothing if nothing changed; `CreateEntity` ignores the name (use
  `RenameEntity`); `CreateObjectArrayVariableMember` cannot create a member inheriting a `.conf` (edit the saved
  text instead); a copied binary world is saved as text in an OLD layout whose reopening shows a modal
  "File data structure of the world is obsolete..." that hangs command-line Workbench - convert it to
  `<world>.ent` (SubScene only) + `<world>_Layers/default.layer`. The editor world has physics (traces work) and
  scenario-framework slots show previews of their objects (they count as obstacles).
- A **scenario** (mission header `.conf`) can be passed to the diag game as `-world "{GUID}Missions/X.conf"` - needed
  when the header carries data (faction aliases); a bare `.ent` runs without the header.
- Spawning the player from a test script: `SCR_PlayerLoadoutComponent.RequestLoadout(loadout)` first, then
  `SCR_RespawnComponent.RequestSpawn(new SCR_SpawnPointSpawnData(res, spawnPoint.GetRplId()))` 2 s later (without the
  loadout request `CanPlayerSpawn_S` throws when supplies are on). Until the player spawns the deploy menu covers screenshots.
- Picture-taking tours must not teleport the player around the map (dynamic spawn/despawn of scenario AI hit a
  vanilla VM exception in `SCR_CallsignGroupComponent`); use a script camera: `GetGame().SpawnEntity(CameraBase, ...)`
  + `GetGame().GetCameraManager().SetCamera(cam)`.
- Command-line paths with spaces break plugin arguments; inside plugins use `Workbench.GetAbsolutePath("$<ModId>:", ...)`.
- Compile/validate result: `console.log` must contain the plugin's `validation finished: N resources,
  0 failures` and **no** `SCRIPT    (E)` lines. If scripts fail to compile the plugin never runs, so a
  missing "validation finished" line also means failure.
- Diag game: `ArmaReforgerSteamDiag.exe -gproj ... -addonsDir ... -world "<{GUID}worlds/...ent>"
  -profile <dir> -window -screenwidth 1600 -screenheight 900 -noBackend -maxFPS 60 -<flag>[=mode]`.
  Logs: `<profile>\logs\logs_<date>\console.log`; `System.MakeScreenshot("$profile:Name")` writes
  `<profile>\profile\Name.bmp`.
- Worlds: `{77C41EA429B6AC35}worlds/GameMaster/GM_Arland.ent` (small, fast) and
  `{BEF094A5F7F3211B}worlds/GameMaster/GM_Eden.ent` (Everon - has a long runway; needed for take-off,
  landing, rearm and hover tests). Supplies are off in the Game Master worlds.
- **Never edit a mod's `.c` scripts while its command-line Workbench is running** (queued waiting is fine): Workbench
  hot-reloads changed scripts ("Reloading game scripts") under the running plugin and stops on a modal "Assertion failed
  ... GameApp.cpp ... Resources are leaking!" dialog that blocks the shared test slot (SdKfz222 import, 2026-10-11). Kill
  that instance by PID (don't click the dialog) and rerun.
- **Never rebuild or delete resources (`.xob`, imports) while a test game is running** - the game froze when
  Workbench rebuilt `A29.xob` under it. Do model/import work between runs, scripts are fine (the queue re-validates).
- **GM spawn icons / showcase photos:** follow `reforger-vehicle-test` SKILL.md section 5b (template
  `PFX_IconPhoto.c`, `make_icons.py`): Everon, villa behind the car, 4 m, 45 deg front-left, eye height, clear noon,
  1:1 icons + 16:9 shots - the user's settings, reuse them for every vehicle.
  Pictures and icons go into the photographed mod's own `<ModId>_DevTools\icons\` and addon, never into the Rally Rebel folders.
- Test screenshots: spawn on runway markings (`Markings/Runway/Runway_Line`, flat and treeless; Arland has an
  airfield) instead of in front of the start camera, and aim the GM camera above the subject so the hover tooltip
  at the screen centre does not cover it.
- **Move the mouse pointer to the very edge of the game window before GM screenshots** (user, 2026-10-12): in the Game
  Master view the pointer starts in the middle and hovering over a spawned vehicle opens its info card (name, picture,
  armor/fuel/crew), which covers the subject. Park the pointer at the window edge for every screenshot run. Verified
  (pack GM icon photos, no info card): from the test script call
  `GetGame().GetInputManager().GetMouseDeviceHandler().SetCursorPosition(workspace.GetWidth() - 2, workspace.GetHeight() * 0.3)`
  every 500 ms from the harness start (and right before each shot); skip it in manual mode.
  The hover traces the *world* under the pointer even over the GM toolbars, so the spot must show ground in every shot:
  the right edge (above) and the top bar still opened the card in the A-29 nose close-ups, where the aircraft fills the
  frame; the bottom-left corner `SetCursorPosition(2, workspace.GetHeight() - 2)` was clean in all 14 shots (2026-10-12).
  **Suspected freeze (unconfirmed, small sample):** with the user active at the PC ("run now"), 2 of 2 pack launches froze
  0.5 s after the harness started, right at the first repeating `SetCursorPosition` on a 500 ms loop. So park only once
  right before each screenshot (and after each camera move), never on a loop - and then park on "run now" launches too:
  `-noparkcursor` left the info card in the FAV D17 shots (2026-10-13), which the user does not accept. Keep the opt-out
  only for runs without screenshots.
  **Pick the corner per shot:** in close or eye-level shots (gunner seat) the bottom-left corner can show the vehicle and
  the card opens anyway (FAV D13). Before each shot trace the candidate corners from the camera and park on one whose
  ray hits nothing or only terrain/sky; if none is clear, reframe. Check every shot for the card before reporting.
  Working implementation (pack `JMK_AutoTest.ParkCursor`, FAV 0 cards in 30 shots, 2026-10-13): native pixels throughout
  (`GetWidth/GetHeight`, `ProjScreenToWorldNative`, `SetCursorPosition`); "clear" = the GM hover's own test (no hit,
  terrain, or no `SCR_EditableEntityComponent` up the parent chain - a plain entity test failed on runway pieces); and
  park ~300 ms AFTER each camera move (`CallLater`) - parking before the move picked a spot for the old view and the
  card stayed open into the shot.
  Counter-evidence: an A-29 cockpit launch froze the same way (log ends right after "scheduled") with no loop and its
  first park call 12 s later (2026-10-13, idle launch) - the ordinary start-up freeze below may explain both.
- The test game sometimes freezes at start-up (seen ~3 in 12 launches); kill it after the timeout and rerun.
  The user does not count this as a mod bug.
- **Close menus before the harness quits the game:** quitting (`RequestClose`) with the vanilla inventory still open
  detaches the boots during shutdown, a damage effect hits the open inventory's hit-zone UI and a modal "Virtual Machine
  Exception" (`SCR_InventoryHitZonePointUI.GetHitZoneInfo` NULL) pops up in front of the user - even though the test
  already logged TEST COMPLETE (US tent, 2026-10-14).

## Enforce script gotchas

- **Never write `.c` files with Windows PowerShell 5.1 `Get-Content`/`Set-Content`**: it adds a UTF-8 BOM
  and the compiler fails with "quoted string not closed on line 1", which pops an error in the user's
  Workbench. Use the Edit/Write tools or Python (UTF-8, no BOM, LF).
- Bash heredocs with Enforce code break on quoting - write files with the Write tool or Python.
- Workbench plugins go in `Scripts/WorkbenchGame/...` inside `#ifdef WORKBENCH`; game code in `Scripts/Game/...`.
- Test harnesses hook in with `modded class SCR_BaseGameMode { override protected void OnGameStart() }`,
  gated by `System.IsCLIParam("<flag>") && !System.IsConsoleApp()`. They may stay in published builds (user decision
  2026-10-12: the gate keeps them inactive on servers and for players) - do not remove them before publishing.
- Method names can clash with engine class names ("Method 'Material' is private", also `Shape`) - rename; the clash
  breaks the whole Game module, and the log then also shows unrelated vanilla "Can't find class" errors.
- `out`, `inout`, `ref`, `reference`, `notnull`, `owned` are keywords: `ChimeraCharacter out = ...` fails with "Broken expression (missing ';'?)".
- Variable/parameter names can clash with built-in type names too: `set` (and `map`, `array`, `string`, ...) as a
  parameter name fails with "Variable name 'set' is already used as type name". There is no `Math.Sign`.
- **The user's open Workbench reloads our scripts as soon as a file is saved** - a broken edit pops a compile error in
  their World Editor even if we fix it a minute later. Make each script edit complete and compile-clean in one step
  (one Write/Edit per file, no half-finished intermediate states), avoid reserved names, and validate right away.
- No `WriteBool/ReadBool` in RplSave/RplLoad: pack state into an int.
- **A seated character cannot hold a handheld weapon** (drive-by prototype, 2026-10-14): in any compartment the vehicle
  command holsters it (`GetCurrentWeapon()` null, no muzzle) and `CharacterControllerComponent.SelectWeapon`,
  `BaseWeaponManagerComponent.SelectWeapon` and `TryEquipRightHandItem` all return false; raise/fire/ADS/throw inputs
  act on nothing. Passenger shooting needs the character out of the compartment (or a turret).
- **On-foot characters and moving vehicles** (drive-by probe, 2026-10-15): a character standing on a vehicle does NOT
  ride along (the jeep drove out from under him at 20 km/h); `SetWorldTransform` every frame is undone by the
  character controller, but **`Teleport()` every frame works** (he stays on the seat within ~0.6 m at 40 km/h and in a
  slalom, rifle up - run 5). **Attaching an on-foot character (`AddChild`) puts him near the map origin**: the controller
  keeps writing its world position, the hierarchy reads it as local (cameras showed open sea, logs said falling/
  swimming, the GM-style move did nothing) - never attach a walking character. `GetOrigin()` of an attached entity is
  parent-relative.
- **Native character linking (riding on vehicles):** soldiers standing on a vehicle are physically linked to it by the
  engine (replicated, `RPC_Unlink_S/BC`) - configured on `Character_Base.et` `SCR_CharacterAnimationComponent`:
  `LinkingObjects` (prefab + collider -> `LinkingConfig`, vanilla: M923A1/Ural cargo beds, open M998), `LinkingDefault`
  (everything else: 30 km/h, 3 m/s2 horizontal - that is why a soldier on an M151 seat falls off), `"Forbidden linking"`.
  `LinkingConfig` = max speed/accel/tilt per stance + `UnlinkingAction` (eject/ragdoll). With raised LinkingDefault
  limits (120 km/h, 15 m/s2) a soldier stood on a driving M151A2 (40 km/h, slalom, braking) within 0.2 m and could fire
  (drive-by run 9-11). Script: `BaseAnimPhysComponent.PhysicsIsLinked()/GetLinkedEntity()`; no script "link" call;
  `"Automatic linking"` is not a prefab attribute.
- **Weapon safety from script:** `SetSafety(false, false)` on a weapon already on Auto switches it TO Safety; an automatic
  safety stays on until `SetSafety(false, true)` (then the player's injected fire input and `SetFireWeaponWanted` fire).
  `SetSafety`/`SetFireMode` changes are not instant. Fire injection: `GetInputManager().SetActionValue("CharacterFire", 1)`
  every frame. Call `SetSafety(false, true)` only ONCE - a second call toggles the automatic safety back on.
- **Injected player inputs need the player's own camera:** with a script camera active (`CameraManager.SetCamera`) the
  injected `CharacterFire` never fired (drive-by runs 13-16); the same burst fired as soon as the player camera was back.
  Take external shots between input steps, not during them.
- **Closed cars have SOLID collision hulls** (S105 sedan, drive-by runs 20-22): a character placed at a rear-seat
  point inside the cabin is pushed out - up onto the roof - because the hull has no hollow interior. The character's
  movement collision is `SCR_CharacterAnimationComponent` `DefaultShapeLayer 0x80000` (CharCollide); changing the
  character's `Physics.SetInteractionLayer` does not change it; forcing `PhysicsSetStance(i)` on a standing soldier
  every frame made him go limp (ragdoll) - don't. Stance colliders: stand capsule 1.8 m, crouch 1.4 m, prone box
  0.6x0.4x1.8, vehicle box 0.4x0.85x0.4.
- **Seat half-state repair:** a seated character detached from the seat's passenger point (`GetPassengerPointInfo()`)
  is stuck (no get-out works, get-in refused); re-attach him with `AttachEntity` and the normal get-out works again.
  Deleting a vehicle while it has such an occupant froze the game ~50 s (vanilla interaction-handler NULL errors).
- Scripted firing (`SetFireWeaponWanted`, input-context trigger) does nothing on a player-possessed character even
  with the safety off; use an AI-controlled character in tests (vanilla cinematics do that).
- **Custom key bindings** (from the Holows Drive-by recon, 2026-10-14): (1) the input override `Configs/System/chimeraInputCommon.conf`
  must keep the vanilla GUID `795184CF9AD764DB` (plain `ActionManager { ... }` diff, as PFC does) - with its own GUID the
  actions silently never exist; (2) `SCR_PlayerController.m_bIsLocalPlayerController` is still false in `OnInit` (vanilla sets
  it in `OnUpdate`), so register listeners later; (3) `InputManager.ActivateContext(name, durationMs = 0)` lasts one frame -
  call it every frame (vanilla does it in update loops).
  (4) `InputBinding.GetPresets(action, ...)` crashes the game (access violation) - pass known preset names to
  `GetBindings` instead; (5) a gamepad button can serve two actions: put the extra one (e.g. `InputFilterSingleClick`)
  in its own context with `Flags 0x2` (shares the button) - vanilla double-tap/hold actions on it keep working;
  (6) real key presses in tests: WScript `SendKeys` never reaches the game input, `keybd_event` with
  `KEYEVENTF_SCANCODE` after `AppActivate` does (`BunkernDriveBy_DevTools/tools/send_keys_on_marker.ps1`).
- **A script camera pauses the possessed character's input processing:** `OnPrepareControls` stops running (drive-by
  sway froze) and injected inputs do nothing - measure/inject with the player camera, take external shots in between.
- **Traces:** a ray that STARTS inside a convex collider does not hit it (trace down from above to find a roof); seated
  characters are children of the vehicle, so `GetRootParent() == vehicle` also matches crew helmets/bodies - filter
  `ChimeraCharacter` up the parent chain; `LayerMask = -1` + an entity check is the reliable "anything of this vehicle".
- **Damage filters:** `HijackDamageHandling(BaseDamageContext)` returning true discards a hit; mod both
  `SCR_DamageManagerComponent` (vehicles, parts) and `SCR_CharacterDamageManagerComponent` (its override skips super).
  Instigator: `ctx.instigator.GetInstigatorEntity()`.
- **Custom keys in Settings > Controls:** override `Configs/System/keyBindingMenu.conf` with the vanilla GUID
  `4EE7794C9A3F11EF` as a diff (`SCR_KeyBindingMenuConfig { m_KeyBindingCategories { SCR_KeyBindingCategory ... } }`,
  like AVTK/C182/PFC); `m_sActionNameGamepadOptional` puts a separate gamepad action on the same line.
- **Extra replicated state on characters:** add your own `ScriptComponent` to `Character_Base.et` (override diff) and use
  `RplSave/RplLoad` (protected override) - clients that receive the character later (join in progress, streaming) get
  it in RplLoad; live changes still need an RPC. The native character controller is not the place for it.
  `GetCompartmentMgrID()` (seat ids) is per vehicle INSTANCE - two cars of the same prefab have different ids.
- **Colliders merged into a moving vehicle:** a STATIC prop merged with `AddChild(..MERGE_PHYSICS)` logs "Trying to merge
  non-dynamic physics" but works (characters ride on it); the same prop made dynamic (Mass 0.1) stopped carrying them.
- **Scripted vehicle motion in tests:** drive aircraft/vehicles by ramping `Physics.SetVelocity` (a few m/s2) - an
  instant velocity step is a huge acceleration spike that unlinks every riding soldier.
- **Per-surface riding limits:** `Character_Base.et` `LinkingObjects` entry = prefab (matches through inheritance, so
  `Vehicle_Base.et` covers every vehicle) + the collider NAME of what the soldier stands on + `LinkingConfig` as a
  `.conf` RESOURCE (an inline object logs "Unknown resource type" on every character spawn). Read collider names from
  the prop's own `GetPhysics().GetGeomName(i)` before merging it into a vehicle (merged geoms do not show up).
- **Runtime catalog changes must run on every machine**, not behind `Replication.IsServer()`: arsenal lists are
  built on the player's machine (`SCR_ArsenalComponent.GetAvailablePrefabs`) but a take is checked on the server
  (`RpcAsk_ArsenalRequestItem_` vs the arsenal faction's ITEM catalog). Single-player cannot show a mismatch
  (one machine is both) - All Items To Arsenal broke this way on dedicated servers.
- Animation: `Animation.SetBoneMatrix` is a *delta relative to the bind pose* and hierarchical; `TNodeId` is
  a hash (can be negative) - validate bones by name (`GetBoneNames`), not by `id >= 0`. Guard against a null
  `GetAnimation()` after destruction.
- Possessing a spawned character in tests: `SCR_PlayerController.SetPossessedEntity(char)` then close the
  Game Master editor (`SCR_EditorManagerCore` -> `GetEditorManager(playerId).Close()`).

## Models and assets

- Coordinates: Enfusion is X right, Y up, Z forward. Blender (x, y, z) maps to Enfusion (x, z, y);
  **the model must face +Y in Blender** (verified in game - a 180° rotation made the A-29 face backwards).
- Strip vertex colours (game-rip/GTA-style models tint the albedo yellow-green); export with
  `colors_type='NONE'`, one UV map named `UVMap`, flattened hierarchy except for the bones you need.
- Scale check: game-ripped models can be too small for Reforger characters (A-29 needed ×1.1).
- **The FBX importer merges meshes.** A mesh parented to a bone is *not* guaranteed to follow it (A-29
  propeller blades and landing gear stayed static). Every part that must move reliably (propeller, gear
  legs, doors, compass card) goes into its **own model** attached by a slot on the pivot bone. A bone needs
  a child mesh to survive import.
  **Why, and the one-model alternative (SilvaCompass, 2026-10-12):** meshes parented to EMPTYs/bones are imported
  with every vertex bound to nothing (txo vertex line ends in `0`), so the bone turns in game but the mesh stays -
  `MergeMeshes 0` alone does not help. Moving parts in ONE model work like vanilla (the SY183 is one skinned mesh):
  a Blender **Armature** (bones pointing +Y, roll 0 = identity frames like EMPTYs), meshes parented to it with an
  Armature modifier and a full-weight vertex group per bone, FBX `object_types` incl. `ARMATURE`, and in the import
  meta `ExportSkinning 1` (FBXResourceClass, off by default; set it in the import plugin). Check the txo: a `$bones`
  list and vertex lines `x y z <n> <bone> <weight>` (`SilvaCompass_DevTools/tools/check_txo_skin.py`).
- Rotation pivots: measure the real axis (e.g. spinner centre), not a bounding-box centre.
- **Check hinge poses offline before a game run:** the skill's `blender/pose_preview.py` applies the same rotation maths
  as the game (rows = rotated basis, p' = pivot + (p - pivot) * M) and renders coloured views. With PFC's signal signs
  (ElevatorAngle = -pitch*max, AileronAngle = roll*max, RudderAngle = -yaw*max) it settles directions on paper. A-29: it
  showed the retracted nose wheel sticking out below the closed door (fixed by retracting 115 instead of 100 deg).
- Modelled-open doors (gear doors hanging down) need their own hinge bone on the edge that stays attached; closing
  angle = hanging angle to the skin (+ lean), and the retracted gear must fit inside (check with renders).
- **Do not trust part names in game-ripped models**: the A-29's "gear_door_rl2/rr2" were the inboard flaps.
  Measure each part's bounding box (span, position along the chord) before deciding what it is.
- Colliders: `UCX_<name>` convex meshes with custom property `usage` (layer preset, e.g.
  `VehicleFireView`, `FireGeo`) and a material named `<gamemat>_<GUID>` (e.g. `metal_3mm_EDB153DC99889624`,
  `glass_4mm_979682359EDD197C`). Hulls must be truly convex (snap to a grid, reject slivers).
  **Keep each convex hull at <= 32 vertices:** a 62-vertex hull piece built and loaded without any warning, but in game
  it covered only its lower ~60 % (Sd.Kfz. 222, 2026-10-14: an in-game ray scan found nothing above 1.22 m of a 1.53 m
  piece; capped at 32 vertices it covered fully). Verify armour with in-game traces (`-skztest=armor`, `LogScan`), not
  only offline. Simplify by dropping single vertices of sliver faces (least volume lost) rather than a growing snap grid,
  which cut whole corners off (`SdKfz222_DevTools/blender/prep_222.py` `hull()`). A convex piece cannot have a hole: to
  leave an opening (driver's visor slot) cut the piece into boxes around it, and add the box-edge points that lie inside
  the piece - cross-sections alone miss the corners of interior cut faces.
- **Seat lean:** `PassengerPositionInfo` `Angles <pitch> 0 0` with a positive pitch leans the seated character back
  (head lower and back, feet up) - lowers a driver's head under a roof without the feet going through the floor. The
  in-vehicle first-person camera tilts up with it (13 deg lean: default view ~14 deg up).
- Textures need a known suffix (`_BCR` base colour + roughness, `_NMO`, `_A`, `_UI`, ...). An unknown
  suffix makes the vanilla import hook probe for font textures with FileIO -> authorization dialog.
  `_BCR` goes with `MatPBRBasic` (`BCRMap`). Glass can inherit `{40760F2E59863081}Assets/Vehicles/Helicopters/UH1H/Data/UH1_Glass.emat`.
- Texture width and height must be multiples of 4 (DXT compression): a 95x95 `_UI` icon failed to build ("Texture
  width/height for DXT compression must be divisible by 4"), and a `wb.ps1 -WaitFiles` run then holds the shared
  test slot until its timeout. Generate icons at 128/256 px.
- Write `.emat` files from templates (gen.py), not from plugin code (no FileIO in plugins).
- **Live text on a 3D surface (cockpit screens):** give the surface its own slot model whose material has
  `BCRMap "$rendertarget"` (+ `EmissiveMap "$rendertarget"`, `Emissive 1 1 1 1` to glow), create a frame + `RTTextureWidget`
  (`WidgetType.RTTextureWidgetTypeID`) with Text/Image children from script, then `SetRenderTarget(slotEntity)`,
  `SetMaxFPS(10)`; `RemoveRenderTarget` + `RemoveFromHierarchy` when done (pattern of the vanilla ballistic table,
  `SCR_DataDisplayGadget`). A-29 up-front LCD (weapon/ammo) works this way; hide the slot entity while no target is set.
- **Texture sides must be divisible by 4** (DXT/BC compression): a 95x95 `_UI` icon failed with "Texture width/height
  for DXT compression must be divisible by 4 ... Build failed" and the import waited for its output until the timeout,
  holding the shared slot (SilvaCompass, 2026-10-12). Vanilla 95x95 icons are uncompressed RGBA; ours use 96x96.
  `wb.ps1` now stops with exit 5 when a build failed and `-WaitFiles` outputs are still missing after 20 s.
- **"Deleted materials" dialog** (blocks command-line Workbench): the import plugin assigned a source material the FBX
  does not contain - including empty material slots left on a mesh copy. Strip unused slots before export and assign
  each model only the materials it really uses (`JackalMWMIK_DevTools/blender/prep_jackal.py` logs them).
- **Read a built model's bones without the game:** `JackalMWMIK_DevTools/tools/xob_bones.py <model.xob>` prints every
  bone's parent, model-space position and axes (XOB9 HEAD chunk: 36-byte entries name/pos/quat/sibling/child). Works on
  vanilla and other mods' `.xob` extracted with `pakx.py`; matched the in-game bone dumps.
- Bone orientation: Blender EMPTY rotation -> `.txo` frame works with Blender columns = (B(X), B(Z), B(Y)) for Enfusion
  axes X/Y/Z, B(v) = (v.x, v.z, v.y) (`e_frame()` in prep_jackal.py; verified in the generated `.txo`).

## Vehicles

- **Tracked vehicles:** vanilla 1.8 ships a hidden native track simulation (`{0608D8FA71FD3433}Prefabs/Vehicles/Core/TrackedVehicle_Base.et`,
  `VehicleTrackedSimulation`, `SCR_TrackedControllerComponent`, input context `TrackedContext`) that no vanilla vehicle or
  published mod uses; exactly 2 tracks, native reverse broken in 1.8.0.13. Guide: github.com/Kiichiuwu/arma-reforger-tracked-vehicle-guide.
  The tank frameworks (CIE Tracked Core, WCS_SpaceCore) fake tracks on the *wheeled* sim with front/rear steering axles.
  Find hidden engine features by searching `ArmaReforgerSteamDiag.exe` strings and all `addons/data/data0NN.pak` (pakx.py
  lists only one pak at a time; the vanilla scripts are in `data007.pak`).
- Wheeled vehicles (and PFC aircraft, which are built on `Wheeled_Base`): override the base axles
  `{4D8B26DF957A8E1C}` / `{4D8B26DF8CF2F3D8}` (+ their suspension/wheel IDs) instead of adding new ones,
  or you get "Tyre configuration missing".
- Propeller aircraft use **Propeller Flight Core** (`PropellerFlightCore_69A8A34027DA65C5`, components
  `PFC_FlightModel`, `PFC_FlightController`, `PFC_AeroSurfaceDef`, ...); the Cessna 172 mod
  (`Cessna172_69BAEE0D439966FE`) is the reference implementation. PFC removes the car brake input -
  add your own wheel brakes (parking brake when engine off, plus a pilot brake key) and set
  `HasHandbrake 0` or take-off acceleration suffers.
- **PFC wheel brakes:** at standstill with no car throttle input (PFC always sends 0) vanilla holds the wheel brakes at
  1.0. Keep the main-wheel `BrakeTorque` low enough that full thrust beats that hold (A-29: 4000 Nm held 17 kN of thrust
  forever, 1500 Nm works and still stops at ~2.4 m/s2). The test log shows it as `VehicleWheeledSimulation.GetBrake()` = 1.
- `RigidBody` `CenterOfMass` is an absolute model-space position (checked with impulse probes). For a tricycle gear keep it
  ~0.2-0.3 m ahead of the main wheels, or the aircraft sits on its tail and pitch goes unstable.
- Test autopilots must damp with the physics angular velocity (`VectorToLocal(GetAngularVelocity())`; nose-up = negative
  local X), not with 4 Hz pitch differences - those drove a pitch oscillation that looked like aircraft porpoising.
- Scripted head turns (`CharacterHeadAimingComponent.SetAimingRotation[Wanted]`) do not move the in-vehicle camera - free-look
  screenshots need a script camera at the eye point instead.
- Aircraft weapons: a Turret entity derived from `Aircraft_hardpoint_base` in a SlotManager slot
  (`SCR_WeaponRackSlotInfo`); pilot compartment `AutoConnectToTurret` + `AutoConnectContextIndices 0x8`;
  weapon groups in `SCR_FireModeManagerComponent`. Find the hardpoint entity through
  `SlotManagerComponent.GetSlotInfos`, not through children.
- Rearming at vanilla support stations (e.g. M923A1 ammo truck) only works for items in the **faction's
  entity catalog** (ITEM catalog, type HELICOPTER = aircraft-only); belt refill actions need
  `m_ResupplyData` naming the belt item. Add catalog entries via `!InventoryItems_EntityCatalog_<F>.conf` overrides.
- **Mods built for an older game version can break on vanilla files that moved:** game 1.8 moved
  `S1203/VehicleSimulationTire_S1203.conf` to `S1203/Configs/` with a new GUID, so Integrity - Coyota Offroad (1.6) logs
  "Wrong GUID/name ... inherited-name" and its trucks fail to spawn from GM on a server. Fix without touching the other mod:
  a shim resource at the OLD path with the OLD GUID that inherits the new file (`Bunkern Modded WZ Vehicles`). Check that no
  other addon provides that GUID (search every `resourceDatabase.rdb` for the GUID bytes, little-endian).
- **Static props in vehicle slots** (`EntitySlotInfo` + a prefab on `Vehicle_Part_Base` with only a MeshObject): the entity
  fails to build and stays invisible ("HitZoneContainers require at least one hitzone") - give its `SCR_DamageManagerComponent`
  one hit zone (`SCR_DestructibleHitzone : VehiclePart_HZ.conf`, like the WCS S105 wing). The base already has `Hierarchy`;
  adding a second one errors ("cannot be combined"). Ignore the misleading "should have a HierarchyComponent" warning.
- Spawn menu / Game Master: add the vehicle to `Vehicles_EntityCatalog_<Faction>.conf` overrides with
  EditorData + SpawnerData, and give it `SCR_EditableVehicleComponent` (name, icon, preview `_UI` image).
- **GM Vehicle tab needs `ENTITYTYPE_VEHICLE`:** the GM browser's Vehicle tab is the state with that label (vanilla
  `EditorModeEdit.et`). Writing `m_aAuthoredLabels { ... }` in `SCR_EditableVehicleUIInfo` *replaces* the inherited list
  and drops it - the vehicle is then only in "All" (Sd.Kfz. 222, 2026-10-12). Use `m_aAuthoredLabels + { ... }` (like
  vanilla) or list it explicitly. GM search is unreliable (user); check the tab. `-skztest=gmbrowser` in
  `SdKfz222\Scripts\Game\SKZ\SKZ_AutoTest.c` logs catalog -> placing list -> labels -> Vehicle-tab page and screenshots it.
- **Pre-filled vehicle inventory:** `InitialInventoryItems` on `SCR_VehicleInventoryStorageManagerComponent` spawns
  nothing, even with `TargetPurpose` (tested on the S105). Use `MultiSlots` on the trunk's
  `SCR_UniversalInventoryStorageComponent`: one `MultiSlotConfiguration` per item type (`SlotTemplate
  InventoryStorageSlot <Name> { Prefab ... }`, `NumSlots N`), the way the vanilla S105 gets its 2 bandages.
- **Another mod's override of a vanilla BASE prefab can cut its children off the chain above it:** Rayzis Optics
  overrides `WeaponOptic_Base.et` and every optic inheriting it (FAMAS Scrome J4, vanilla PGO-7/UK59) spawned without
  InventoryItemComponent/RplComponent/Hierarchy - still in the weapon slot (blocking it), but no item, no weight, gone on a
  server (FAMAS probe, 2026-10-18). Signs: "should have a HierarchyComponent" / "VALIDATION FAILED ... does not have
  InventoryItemComponent" for that prefab. Find who overrides a base GUID by grepping every mod's `resourceDatabase.rdb`
  (`rdb.py`), and reproduce with a probe project whose dependencies are the server's mod list (read from the client log).
- **Hide another mod's vehicle** from GM and game spawns: override the catalog `.conf` (same path + GUID) and set
  `m_bEnabled 0` on its `SCR_EntityCatalogEntry` ID. Disabled entries are dropped when the catalog loads.
  Ambient spawn points remember the prefab they picked (and persistence restores it), so a catalog change alone does
  not stop an old pick: patch `SCR_AmbientVehicleSpawnPointComponent` (see BVM_AmbientVehicleBlock.c in
  `Bunkern Modded WZ Vehicles`).
- **Seated gunner on a car seat:** inherit the vanilla UAZ 6T5 pintle (`UAZ469_weapon_mount_6T5_base.et`), set the
  turret compartment's `SeatType` to the car's seat type and point its `CompartmentAnimationComponent` at the car's
  own `.agr` + `_player.asi`; `PassengerPositionInfo` `PivotID ""` + offset = seat bone minus slot offset. The car's
  old seat in that spot can be moved elsewhere (S105: co-driver seat -> rear middle).
  **But the car graphs (M151A2, S105) never put the hands on the grips** - they stay in the lap even while firing and
  with a player in the seat (FAV, 2026-10-12: hand vs `snap_hand_*` bone log + side shots). For a seated gunner who
  holds the gun use the UH-1H M60D door-gunner pose (`tripods.agr` + `M60D_UH1_Left/Right` injection, see the Jackal /
  FAV pintles): it places the body from the gun (eye at the sight, `UH1_EYE_FROM_ROOT` 0.003 0.928 -0.377), so lower
  the gun until the hips land on the seat (FAV: pintle copy without the post, pitch 0.061 above the plate) - hands
  then match the grips to 1 mm. Log hands vs grips in the test (`LogCrewBones` in FAV_AutoTest.c) instead of guessing.
- **Measure the first-person eye in game before cutting view ports:** a seated BRDM-2 driver's camera sits ~0.79 m
  above the seat position (Sd.Kfz. 222: our 0.68 m guess put the eye at the top of the visor slot, the driver saw only
  ground). Log `GetCameraManager().CurrentCamera()` after possessing the seated character, preview level views from
  candidate heights with a script camera, let the user pick; then shift the seat position (`PassengerPositionInfo`
  offset) or the opening. The vanilla in-vehicle FP camera has default pitch -12 deg.
- **Inherited vehicle graphs drive bones by name with THEIR pose:** a vehicle on `BRDM2_base` that has its own bone
  `v_steering_wheel` gets the BRDM-2 pose for it (Sd.Kfz. 222: flipped 180 deg at rest, turned about a tilted axis when
  steering). Give custom moving parts bone names the inherited graph does not know (`sk_steering_wheel`) and drive them
  with a proc anim: vanilla `{84561BB9FB6B180F}anims/proc/steering_wheel_placeholder.pap` turns its bone about local Y
  (rim normal) by steer x 6, as the M998 (frame x(1,0,0) y(0,.5,-.87) z(0,.87,.5)). Same pattern as the `sk_*` wheels.
  The M151A2 graph does the same (Chenowth FAV, 2026-10-13): our `v_steering_wheel` was MOVED to the M151's own spot
  (-0.401 0.852 0.120, its v_body-local position), 15 cm off our column - fixed with `sk_steering_wheel` + that proc anim.
- **Iron sight + scope on a turret** (Sd.Kfz. 222, like the Integrity SPG-9): a plain `SightsComponent` (camera
  behind a front sight modelled on the gun) next to the `SCR_2DSightsComponent` scope; "change sights" =
  `TurretComponent.SwitchNextSights()`. The engine opens the turret on the 2D scope even when the plain sight is listed
  first (and with the inherited scope disabled) - a small script component on the turret steps to the first non-2D
  sight once `TurretControllerComponent.GetCurrentSights()` is set (`SKZ_TurretIronSightDefault.c`). The weapon HUD keeps
  showing the scope's zoom value. Keep the iron sight line below the scope's view cone (front post ~6 deg below the
  scope camera at 2.6x).
- **Two-level sight zoom:** `SCR_SightsZoomFOVInfo` counts `int((m_fZoomMax - m_fBaseZoom) / m_fStepZoomSize)`; with
  1 / 2.6 / 1.6 float rounding gives 0 = a single level, and turrets enable the zoom keys only with more than one level.
  Use a max a hair above the last level (2.61).
- **One sight, two guns (parallax):** turret weapons fire along their own bore; vanilla sights (BTR-70/BRDM-2: 0.2 m
  left of the gun) have no zeroing, so a coax far from the sight misses by its full offset at every range. Put the sight
  close above the main gun and zero each `WeaponSlotComponent` with `AttachType ... Angles "pitch yaw 0"`: POSITIVE
  pitch = muzzle up, negative yaw = muzzle left; angle = atan((offset + drop(R)) / R), drop from the vanilla AI
  ballistic table (Sd.Kfz. 222: R 150 m; `-skztest=sight` logs bore-vs-sight offsets).
- **Turret sights for a swapped weapon:** the turret's `SightsComponent` `SightsPosition` is tuned to the original
  weapon (6T5 = PKM: `0 0.132 -0.4175` from `v_mount_pitch`). M249 on the 6T5: `0 0.1285 -0.479` (front hood
  concentric in the rear aperture, user-confirmed). The weapon's `eye` bone is a close start, but a turret skips
  the weapon's per-range `WeaponPosition`, so pick the height in game: free-standing test copies of the turret
  with different heights, frozen (`ChangeSimulationState(COLLISION)`), ADS via `TurretControllerComponent.SetWeaponADS`
  (the character's `SetWeaponADS` is ignored in a turret). Front post at the top of the ring = camera too HIGH.
- **Vanilla turret mounts animate bones about their local axes**: the UAZ 6T5 `turret_uaz.pap` turns `v_mount_jaw`
  and `v_mount_pitch` about local X, and the vanilla yaw bone is turned (local X = model up). A custom mount model
  needs the same bone frames or the gun pitches instead of yawing. Copy offsets *and* orientations from vanilla with
  an in-game bone dump (`-jmktest=probe` in JackalMWMIK: `Animation.GetBoneNames/GetBoneMatrix` of spawned vanilla
  vehicles and their slot children).
- **Box-fed weapons must not use `MuzzleType UGLMuzzle`**: that is the underbarrel type where the 1-round magazine is
  the grenade; the Mk19 mod set it on a 32-round box and the gun never fired. Leave the muzzle type of the M2 parent.
  Their projectile must not be replicated either: UGL grenades (`Ammo_GrenadeLauncher_Base`, inventory items with an
  RplComponent) log "Can't spawn the projectile ... because it is replicated" when a box-fed gun fires them. Build
  explosive belt ammo like the vanilla 25 mm HEIT: `Ammo_Bullet_Base` + `CollisionTriggerComponent` with the warhead.
- **A weapon re-parented on a vanilla weapon keeps the parent's `WeaponAnimationComponent` graph**, which animates
  bones *by name*. The Mk19 mod's model reuses the M2's `w_sight` / `w_sight_slider`; the M2 graph flipped them, and
  the ADS camera hung on them ended inside the gun pointing up (black ADS view). Hang sight points on bones the graph
  does not move (e.g. the pitch bone `w_turret_vertical`), and check with an ADS screenshot
  (`TurretControllerComponent.SetWeaponADSInput(true)` + `SetWeaponADS(true)` on the possessed gunner).
  The same graph also poses those bones only while it runs (a gunner in the seat): the Mk19's leaf sight showed its
  bind pose (UP) on idle guns and the folded pose on manned ones ("sometimes a ranging sight", 2026-10-14). To hold a bone
  in one pose on every gun, use a proc anim (always simulated): copy a vanilla `.pap` + `.siga` (e.g.
  `anims/proc/turret.pap`), rename the `.siga` input signals to names nothing sets, and put the wanted angles in the
  `.pap` signal's `inputvalues` - unset signals keep those defaults, so they act as constants (pack
  `JMK_Mk19_LeafFold.pap`; meta classes `ProcAnimProjectResourceClass` / `ProcAnimSignalResourceClass`). Unbind the
  graph's own variable (`AnimationVariable` with an unused `SignalName`) so the two don't add up.
- **Remove-casualty prompts:** the vanilla seat configs (`PilotCompartment_Base.conf`, `CargoCompartment_Base.conf`,
  `TurretCompartment_Base.conf`) carry an interior and an exterior `SCR_RemoveCasualtyUserAction` WITHOUT contexts; a
  custom vehicle shows them only if each seat overrides those IDs with `ParentContextList` = its get-in contexts (like the
  UAZ: pilot `{5D528254D8CE5491}` "driver" + `{61089D5E93B44D65}` door + "driver"; turret `{5D56867A46DBE769}` +
  `{61089D59F48D7BD2}`). The Jackal driver had none (DEV 2026-10-13).
- **Seat action contexts belong at seat level, never at head height:** a context whose sphere contains the occupant's
  eye (FAV: seat + 0.75, radius 0.35 -> 6-7 cm from the eye) is always the one the view picks, so from inside the vehicle
  no other seat's "Switch seat" prompt ever appears - although `SCR_SwitchSeatAction.CanBeShownScript/CanBePerformedScript`
  are true (FAV `-favtest=seats` logs both + distance/angle of every seat context). Vanilla: UAZ driver context 0.99 m,
  r 0.3 (near the cushion). Put seat contexts ~0.25 above the seat point and use separate side contexts for get-in.
- **Prompts on a model-less slot part are never found by the player's look-at:** a cargo part with only a compartment
  (Rally Rebel roof seat, no MeshObject/collider) had its get-in context (radius 0.5) on its own ActionsManager - the
  action was shown/performable when called from script, but no player ever saw the prompt (DEV 2026-10-18). Put the
  contexts on the VEHICLE's ActionsManager (override its component ID, contexts merge by ID) and keep `AllowCrossHierarchy 1`
  on the part - its actions attach by `ParentContextList` name, like vanilla seats use the van's door contexts. Test with
  what the look-at really picks: `InteractionHandlerComponent.GetCurrentContext()` on the player controller, not
  `CanBeShownScript`. `SCR_GetInUserAction` also takes its door from that current context (`GetRelevantDoorIndex`):
  from script, call `SetCompartmentDoorInfoIndex(i)` first or it reports "obstructed".
- **Turret depression = the turret controller's `LimitsVert`, nothing else:** a forced -45 deg aim stopped every Mk19
  exactly at its mount's limit (Jackal -25, FAV -10, S1203 -20); the weapon and `turret_uaz.pap` do not clamp
  (`JMK_AutoTest.Mk19AimStep/Mk19AimLog`).
- **AI ballistic tables** (`Configs/Weapons/AIBallisticTables/*.conf`): one table per `InitSpeedCoefficient`, rows =
  range, aim height above the target, flight time. A projectile with a borrowed table makes AI aim wrong. The flight
  model is drag acceleration = `AirDrag / Mass * v^2` (fits the vanilla M433 table within ~3 %);
  `JackalMWMIK_DevTools/tools/gen_aibt.py <out> <speed> <AirDrag> <Mass>` writes a table for new ammo.
- `Humr_base.et` still names wheel sounds under `Sounds/Vehicles/Wheeled/M998/...Wheel_*.acp`; they now live (same GUIDs)
  in `Sounds/Vehicles/_SharedData/Wheels/Vehicles_MilitaryCar_Wheel_*.acp`.
- Custom cars on `Wheeled_Car_Base` get generic seat poses for free (`Vehicles_Wheeled_Graph.agr` + `Player_Wheeled_UAZ.asi`
  from `Wheeled_Base`), no own animation graph needed.
- **Vanilla weapon on a custom gun model - where the magazine box hangs:** KPVT/PKT place their box through
  `MuzzleComponent > MagazinePosition` (KPVT: no pivot, offset 0.25 -0.14 -0.1 from the weapon root), not through a
  `slot_magazine` bone. On an open turret the box then sits on the gun in the gunner's view (Sd.Kfz. 222): override
  `MagazinePosition` with your own pivot bone placed out of sight, or mount the weapon root lower (PKT has no pivot).
- Turret sight reticles: `SCR_2DSightsComponent m_sReticleTexture` swaps the reticle; vanilla text-free option is
  `UI/Textures/Sights/4x20/4x201024_UI.edds` (duplex crosshair). View vanilla reticles with the skill's `edds2png.py`.
- Do not use the vanilla BTR-70 periscope (`PeriscopeDummy_base.et`, `TPKU_periscope_base.et`) for crew vision -
  it does not work (user). Give crews real openings/sights to look through instead.
- **Get-out onto a wing:** the animated get-out ignores the door's ExitPositionInfo (the helicopter animation ends at
  ground level), and so does the door TELEPORT exit (it uses the door's entry point). Lifting the character onto the wing
  from script afterwards made players bounce with their feet in the wing in MP (A-29, DEV 0.0.5). Working: a get-out action
  subclass that calls `CompartmentAccessComponent.GetOutVehicle_NoDoor(transform, false, false)` to a point on the wing
  (A-29 `A29_GetOutAction`, per-seat `m_vWingExit`). And check that the walkable surface really has a collider: the A-29's
  wing hull covered only part of the visible wing root and sat 4-8 cm under the skin - sample the visible top by ray cast
  and compare with the UCX hulls in Blender, add a walkway hull if needed (`split_parts.py` UCX_wingwalk_l/r).
- **Propeller Flight Core handling gaps** (read from its scripts): the surface airflow ignores the aircraft's rotation
  (`GetSurfaceAirVelocityLS` returns the body velocity; no aerodynamic damping, no yaw-roll coupling) and there are no
  sideslip effects (no dihedral effect, no fuselage side force), so rudder only crabs the aircraft "like a car". Both are
  fixable in a PFC_FlightModel subclass: override `GetSurfaceAirVelocityLS` (+ omega x r about the centre of mass) and add
  forces in `OnAeroSimulate` - use the AIR velocity (`velocity - m_vWindWS`), PFC has wind. Control surfaces are flat
  panels whose flap angle adds to their angle of attack, so full deflection stalls them at the stall angle: raise their
  stall angles (A-29: +-26) or lower the flap fraction. Hands-off pitch: an automatic trim against the nose pitch rate +
  climb angle (A-29 `A29_FlightModel.UpdateAutoTrim`). Measure with a scripted handling test (A-29 `-a29test=handling`).
- **Aviation Toolkit** (AeroLabs, 69B307004DF5C417, JSBSim port; A-29 since 2026-10-14, details
  `SuperTucano_DevTools/MIGRATION_AVTK.md`): build aircraft like the AeroLabs C-47 (66A2A0B8531C9D2A, verified flying):
  `Aeroplane : Vehicle_Base.et` + an `FGFDMExec` component (not the toolkit's AircraftBase_Entity.et - it references a
  C-47-only class). The flying seat needs CompartmentUniqueName "pilot". Only piston engines exist (turboprop = scaled
  piston stand-in). The FDM simulates on the server and on the owner (pilot's client gets GiveExt).
  Engine traps: `SetRunning(true)` alone is undone every frame. A start needs `propulsion/ignition-master` = 1
  (AL_PistonEngine), magnetos, fuel selector `propulsion/engine<i>/engine-fuel-tank-id` set to a fuel node with fuel
  (default -1 = OFF = starved), and RPM > 0.8 x idle: `FGEngine.InitRunning()` does magnetos 3 + 2 x idle RPM.
  `FGPropertyTree.Insert` ignores existing keys and `SetProperty` ignores missing ones - call both.
  JSBSim XML -> configs: `SuperTucano_DevTools/tools/jsb2enf.py` (Python port of EnfusionJSBTools). Its two fixed bugs
  matter for any converter: a `clip 1` without ClipMin/ClipMax clips to [0, 1] AFTER the gain (flaps stuck at 1 deg,
  every negative surface deflection lost), and FCS inputs are plain property names (`-prop` reads 0) - use a mirrored
  range with a negative gain. Nose-wheel steering follows the rudder command with the C-47's TAIL-wheel sign: give a
  nose leg a negative `maxSteerAngle` and fade it with speed. Signs: elevator command +1 = nose down, aileron +1 =
  roll right, rudder +1 = yaw left. `FGFCS.GetDePos/GetDaLPos/GetDrPos` stay 0 (only the flap position is copied
  back) - read `fcs/elevator-pos-rad` etc. from the property tree; the toolkit forces `fcs/speedbrake-cmd-norm` to 0,
  so an airbrake needs its own drag. Scripted take-off tests need near-full back stick to rotate (half stick
  delayed lift-off by ~60 km/h on the A-29).
- Eye clearance can be measured offline: swing the eye around a neck pivot (0.10 m below, 0.09 m behind) in Blender and
  take the nearest-surface distance (BVH) for yaw 90/120 and down-left/right; aim for >= 10 cm.
- Aircraft impact detection by velocity change: a swerve (velocity vector turning) and a gear touchdown/bounce both
  look like impacts. Fade nose-wheel steering with speed, and with the gear down count horizontal change in full but
  allow ~6 m/s of vertical arrest; use a separate speed-loss-over-1.5 s check for ploughing through trees.
- In single-player, vanilla collision damage hits the aircraft too, which hides whether the client-side impact detection
  (the only path on a server) works - make tests assert the mod's own decision (A-29 `WasImpactDestroyDecided`).
- **Passenger seats: keep `ForcedFreeLook 1`** (the default from `CargoCompartment_Base.conf`). Passengers cannot aim,
  so free look is how they look around; a `ForcedFreeLook 0` override left the Jackal's rear passengers unable to
  look around at all (2026-10-12).
- Check seats: eye point must clear the headrest when free-looking; get-in and get-out on the same side;
  character must not face backwards while getting in.
- **Seat poses need the car's own animation set:** a vehicle on `Wheeled_Car_Base` keeps the generic
  `VehicleAnimationComponent` (Vehicles_Wheeled_Graph + Player_Wheeled_UAZ.asi) and the crew **stands** in its seats.
  Override `{50B803EAA459B0AF}` with a vanilla car's `.agr`, `_vehicle.asi`, `StartNode "VehicleMasterControl"` and
  `AnimInjection` `_player.asi` (Chenowth FAV: M151A2; SeatType 0 driver, 1 co-driver). Seated, the Hips bone sits
  ~0.08 m above the passenger position: put the position just above the cushion top (log bones in the test to check).
- Wheel slot entities with `MergePhysics 1`: keep the wheel's `UCX_` (FireGeo) collider inside the tyre radius - a
  collider that reaches the ground drags like a brake. Large `MaxTravelDown` (0.2) left the body on full droop.
- `MatPBRBasic` `Color` does **not** tint a `BCRMap` (a "black" tint over a vanilla paint BCR stayed light grey). For a
  painted colour use `Color` + a vanilla `NMOMap` only; `GlobalMapsUVTransform` tiles it (box UVs in metres + `_1m` maps).
- **Brake torque is per wheel, in Nm:** reusing another car's wheel configs (`VehicleSimulationWheel*.conf`
  `BrakeTorque`) on bigger wheels gives less stopping force (force = torque / radius). The FAV on the S105's 1180/790 Nm
  with r 0.40 instead of 0.295 braked at 1.06 g against the S105 rally's 1.55 g; 1700/1150 Nm gave 1.63 g. Measure it:
  `favtest:spawn` logs mean deceleration from top speed and full-lock lateral g against vanilla references. Empty test
  cars stop their engine after a full stop - `CarControllerComponent.ForceStartEngine()` + `SetPersistentHandBrake(false)`
  before driving them again.
- **Downloaded high-poly props:** collapse decimation to ~15 % tore holes into thin sheet-metal shells (FAV engine,
  105k -> 16k tris); 36k was clean. Freeze rotation/scale once approved - loose-part filters change the bounding box.
  Check first whether the download is already square to its own axes (symmetric parts about x 0, render it from 4 sides):
  the FAV engine was, and our PCA "forward" turn + a footprint-squaring turn skewed it by ~12 deg while bbox centring
  shifted it (cables stick out on one side). Turn only by multiples of 90 deg and centre on the model's symmetry plane.
- Scripted drive tests: a properly seated AI driver brakes against `SetThrottle` - `DeactivateAI()` it, then hold the
  clutch (`sim.SetClutch(1)`) yourself. Spawn on dry, flat, clear ground (the GM start camera can be over the sea).
- **Ground traces for test spawns must start just above the terrain** (`GetSurfaceY + 2`): a trace from 30 m up with
  `TraceFlags.ENTS` hit a tree crown and spawned the test soldier 10 m up; he died, the GM editor reopened and took the
  camera from the script camera (US tent, 2026-10-14). Close the editor again before each scripted shot.
- **Re-texturing a vanilla model without re-importing it:** `MeshObject { Materials { MaterialAssignClass { SourceMaterial
  "<slot name in the .xob>" AssignedMaterial "<our .emat>" } } }` in the prefab (slot names: printable strings next to
  the `.emat` paths in the .xob). Remap the destruction debris prefab too. User-supplied camo pictures are rarely tileable:
  `BunkernUSDeployableTent_DevTools/tools/make_camo.py` makes flat-colour camo seamless (SDF-morph overlap blend).
  Start camo tiling well above the vanilla value - the user wanted 3x denser than the FIA tent's 1.4.

## Weapon attachments and optics (DCL-120 recon, 2026-10-14)

- All installed weapon/attachment mods use the **vanilla attachment types** (`scripts/Game/Weapon/Attachments/
  Attachments_optics.c`: `AttachmentOpticsRIS1913` <- `Medium` <- `Short` <- `VeryShort`, Dovetail AK/SVD/RPG7/UK59,
  CarryHandle, M21). An item fits a slot when its type **inherits** the slot type (VeryShort optic fits every rail).
  RIS Laser Attachments, Attachment Framework and Nested Attachments only add behaviour on top (all mod
  `SCR_WeaponAttachmentsStorageComponent` with super calls, they stack).
- Vanilla red dots (AP2k): the reticle is a separate quad (UV 0..1 between bones `ref_tl`/`ref_br`) whose material
  shifts/scales its UVs from `SCR_CollimatorControllerComponent` (TCModShift/TCModScale Refs) with a `_A` reticle map;
  `ReticleDefaultAngularSize` (deg) covers `ReticleDefaultTexturePortion` of the texture. `SightRangeInfo Range x y` =
  animation value + distance; the zeroing pitch is `WeaponPosition Angles`. Per-weapon zeroing that works (DCL-120, game
  tests 2026-10-14): `BallisticTable.GetAimHeightOfNextProjectile(dist, time, muzzle)` + sight height above the bore ->
  `BaseCollimatorSightsComponent.SetVerticalAngularCorrection(-mils)`: unit = **NATO mil** (6400/circle, calibrated
  0/30/60/90 at vFOV 51), **positive moves the reticle UP**. The engine maps ref_tl..ref_br with ONE scale - make that
  area square or the reticle is stretched by the window's aspect. `CharacterControllerComponent.SetSightsRange(i)`
  selects a range from script. An inherited `WeaponAttachmentAttributes` can be swapped for a subclass with the same id.
- Nested Attachments (6A3CCEC67529CE12): host items carry `NSTD_NestedHostAttributes` (sockets = SlotManager slots +
  `NSTD_AttachToSocketAction`); nested items live in hidden parking slots that its `Weapon_Base.et` override adds - only
  4, all `AttachmentOptics`, so rail lasers/lights (`AttachmentRIS1913*` = underbarrel family) need extra parking slots:
  a second `!Weapon_Base.et` override (diff) in our mod stacks with NSTD's (6 slots in game). **Rotated sockets are
  placed wrong** (1.0.1 multiplies socket x host in the wrong order; side-rail lasers floated 13.5 cm out) - fixed by
  `DCL120Sight` `DCL_NestedSocketFix.c` (modded `GetSocketTransformInWeaponSpace`, same result for unrotated sockets).
  An item dropped onto the weapon from the inventory goes to the **first free socket that accepts it, in the host's
  `m_aSockets` declaration order** (only the rail's own "Attach" action in weapon inspect targets one socket): declare
  narrow sockets (mini-dot rail, VeryShort) before wide ones, or the top rail swallows every mini dot (DCL-120 DEV 2026-10-14).
- **Test the player's real route, not a script shortcut:** `CharacterControllerComponent.SetSightsRange` and direct
  `TryInsertItemInStorage` into a chosen slot passed every test while the DEV server showed a frozen range dial and a
  "broken" rail. Press the real input (`GetGame().GetInputManager().SetActionValue("WeaponZeroing", 1)`; in ADS
  `WeaponZeroingADS`; PgUp/PgDn) and attach via the inventory (`EquipAny(storage, item, -1)` after `TryInsertItem` into
  the character). Read the selected zeroing from `BaseWeaponComponent.GetCurrentSightsZeroing()` (what the HUD shows).
- **SketchUp Collada** in Blender 4.5: the 0.0254 scale sits on the root "SketchUp" empty and children's matrix_world
  ignores it (set it to 1, work in inches); every face is exported twice (front/back); `recalc_face_normals` and
  ray-parity both failed on the open shells - dedupe, recalc closed islands, make open islands double-sided
  (`DCL120Sight_DevTools/blender/prep_dcl120.py`). Glyph labels are cut into the surface: recolour, never delete.

## Add-ons that build on other mods (pattern from the fastrope mods)

- Find out what the base vehicle inherits: e.g. the Tartan Dauphin derives from vanilla `UH1H_base.et`,
  and Fastroping overrides `UH1H_base`, so the Dauphin silently inherits the UH-1H's ropes at UH-1H positions.
  The NH-90 derives from `Helicopter_Base`, so it inherits nothing and needs the rope slot entities added.
- Fix by overriding the target vehicle prefab (same GUID) and only moving/adding what is needed; do not
  copy the other mods' files (credit them and check their reuse rules).
- Fastroping specifics: the rope is a separate slot prop that also carries the passengers' "Fastrope"
  action; its action contexts can be moved independently of the rope; the 2.5 cm rope is sub-pixel beyond
  ~20 m (add a thicker visual copy).

## Keeping this knowledge current

At the end of a piece of mod work (or when the user says "save what you learned"):
- General engine/tooling lessons -> this file. Repeatable procedures -> the matching skill
  (`.claude/skills/*/SKILL.md`, scripts and templates). Per-mod facts and user decisions -> auto-memory.
- Keep dev tooling in `<ModId>_DevTools`, never only in a session scratchpad (Temp folders get cleaned).

## Our mods (details in memory and each mod's README)

| Mod | Project folder | Status |
|---|---|---|
| A-29 Super Tucano (Aviation Toolkit aircraft since 2026-10-14, own model; PFC version archived) | `addons\SuperTucano` + `SuperTucano_DevTools` (`MIGRATION_AVTK.md`) | QUEUE (user, 2026-10-14): mid step 7 (take-off test), touch nothing until the user says go |
| AS365 Dauphin Fastroping (override) | `addons\DauphinFastrope` + `DauphinFastrope_DevTools` | Working single-player |
| ReaperNH-90-Fastroping (fixed) | `addons\ReaperNH90FastropingFixed` | Working single-player |
| Bunkern Combat-Ops Fixes (3 scenario copies) | `addons\BunkernCombatOpsFixes` + `BunkernCombatOpsFixes_DevTools` | Working single-player; crate placement review pending |
| Bunkern Vehicles Mods: S105/S1203 Rally Rebels (+ No-Tail, No-Tail Mk19) + WCS M134 rally hide + Integrity Coyota 1.8 fix | `addons\Bunkern Modded WZ Vehicles` + `..._DevTools` | No-Tail + Coyota fix passed the DEV server test; 2026-10-14: No-Tail rear rework + rear bench, No-Tail Mk19 fixes (aims -30), dash compass + roof seat in all S1203 vans - tested single-player, ready for the DEV server (see NEEDS_USER.md) |
| **Bunkern Assault Vehicle Pack**: Jackal MWMIK (Mayess model, M249 + Mk19 ring) + Chenowth FAV/DPV (own model) | `addons\BunkernAssaultVehiclePack` + `BunkernAssaultVehiclePack_DevTools` (`jackal/`, `fav/`, `pack/build.py`) | Merged 2026-10-12 from JackalMWMIK + ChenowthFAV (old projects = fallback only, never load with the pack: same GUIDs). Jackal working on the DEV server; FAV fix list pending |
| All Items To Arsenal - Client Sync Patch (patch for 69AAE2C23EA0B699) | `addons\AITAClientSyncPatch` (tests: `AITATest*`, dev only) | SP OK; user testing on DEV server |
| Stance Indicator HUD Fix (patch for 596CF2E9A8058DBD: panel always visible) | `addons\StanceIndicatorHUDFix` + `StanceIndicatorHUDFix_DevTools` | Made 2026-10-12, flag `-sihftest` |
| Bunkern Auto Join (local only: desktop shortcut -> skip splash, direct-join BUNKERN prod/dev with password + downloads) | `addons\BunkernAutoJoin` + `BunkernAutoJoin_DevTools` | Working 2026-10-14 (Dev shortcut -> team selection in 45 s; `-addons FF838D3E5E10342B` in Steam options) |
| DCL-120 Sight (DI Optical HMG holo sight, RIS Short, Nested Attachments host, range dial 25/400/800/1200) | `addons\DCL120Sight` + `DCL120Sight_DevTools` (`build_all.ps1`); test project `addons\DCL120SightTest` (dev only, loads Deagle/VZ61/SCAR, flag `-dcltest`) | 2026-10-15: beta 2 ready for the DEV push (dial/dot now follow the HUD zeroing, mini dots go to the rear rail); DEV checks in NEEDS_USER.md |
| Bunkern Drive-By (passengers kneel at their seat with their own weapon, any vehicle; roofed cars = cabin mode; server JSON settings) | `addons\BunkernDriveBy` + `BunkernDriveBy_DevTools` (flag `-dbytest`, NEEDS_USER.md) | 2026-10-17: v0.2 built, single-player tests 0 failures (M151, S105 sedan, rules, keys, bind); waiting for the user's "ready to server test" |
| Bunkern US Deployable Tent (FIA-style spawn tent in the US arsenal next to the radio backpack, user's brushstroke camo) | `addons\BunkernUSDeployableTent` + `BunkernUSDeployableTent_DevTools` (`build_all.ps1`, flag `-buttest`) | 2026-10-14: ready for the DEV push (SP test 0 failures, camo approved); DEV checks in NEEDS_USER.md |
