---
name: reforger-vehicle-test
description: Test an Arma Reforger vehicle mod (car, helicopter, plane, or an add-on such as fastroping) in the real game - compile/validate in Workbench, launch the diag game with a scripted test harness while the user is idle, read PASS/FAIL logs and check screenshots, take marker close-ups for placement. Use when asked to test, verify, "run now", "resume testing", check a vehicle in game, or build an automated test for a Reforger mod.
---

# Testing Reforger vehicle mods in game

The loop that worked on the A-29, Dauphin and NH-90 mods:
**edit -> validate (compiles scripts) -> idle-gated game launch with `-<flag>` -> read verdicts -> look at screenshots -> report.**
Read `E:\ArmaReforger\Mods\CLAUDE.md` first (paths, user rules, engine gotchas).

Scripts in this skill (`scripts/`) are shared by all mods. Run the `.ps1` files with the PowerShell tool:

```
& "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts\wb.ps1" -Mod <ModId> -Plugin <PFX>_ValidatePlugin -DoneMarker "validation finished"
& "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts\game_test.ps1" -Mod <ModId> -Flag <pfx>test [-Mode <mode>] [-World "<world>"] [-WaitIdleSec 0]
python -I "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts\test_report.py" <profile_dir> <LOGTAG> --sheet
python -I "E:\ArmaReforger\Mods\.claude\skills\reforger-vehicle-test\scripts\make_icons.py" "<ModId>_DevTools"   # GM icon photos, see 5b
```

**Always the Workbench copy.** A published mod also sits packed in `E:\ArmaReforger\Mods\addons` with the same GUID;
that copy is only for the user's server tests. Both scripts read the "Loaded addons:" list in console.log
(`addon_source.ps1`) and print `addon source OK: <GUID> from <path>`; if the GUID came from anywhere but
`ArmaReforgerWorkbench\addons\<ModId>` they kill the process and exit 4. Report that line with every result;
"NOT CHECKED" means the log never got that far - check the list by hand.

## 1. Set up once per mod (if the mod has no harness yet)

1. Copy `templates/PFX_ValidatePlugin.c` to `Scripts/WorkbenchGame/<PFX>/` and `templates/PFX_AutoTest.c` to
   `Scripts/Game/<PFX>/` of the addon. Replace `PFX`, `MODID`, `pfxtest`, `VEHICLE` (resolve the GUID from the
   prefab's `.meta` or with `rdb.py`), and fill in `Tick()` with the vehicle's checks. Write files with
   the Write tool or Python - never PowerShell `Set-Content` (BOM breaks the compiler).
2. Pick a short unique class prefix and flag per mod (used so far: `A29_`/`-a29test`, `TDPFR_`/`-tdpfrtest`,
   `NHFR_`/`-nhfrtest`). Existing harnesses to copy from, all in `...\ArmaReforgerWorkbench\addons\`:
   - `SuperTucano/Scripts/Game/A29/A29_AutoTest.c`: aircraft - air start held still while boarding, simple
     autopilot, runway finder (runway marking decals in Everon), take-off, gear/flaps, firing each weapon
     group, belly landing damage, rearm from an M923A1 ammo truck, propeller check from a ground observer.
   - `DauphinFastrope/Scripts/Game/TDPFR/TDPFR_AutoTest.c`: helicopter hover hold, troopers in cargo seats,
     performing user actions from script, Game Master camera close-ups with coloured markers (`measure`).
   - `ReaperNH90FastropingFixed/Scripts/Game/NHFR/NHFR_AutoTest.c`: same for one rope, closer observer.
3. Add a `<ModId>_DevTools` folder next to the addon for notes, generators and the test profile
   (`game_test.ps1` defaults to `<ModId>_DevTools\testprofile`).

## 2. Validate (every time, before any launch)

Run `wb.ps1 ... -DoneMarker "validation finished"`. Pass = `validation finished: N resources, 0 failures`
and no `SCRIPT    (E)` lines. `wb.ps1` exits 3 on a compile failure and stops at once on an authorization
dialog (never click it - remove the FileIO cause). Fix and re-run until clean. Skipping this once left a
compile-error dialog in front of the user.

## 3. Launch (respect the idle gate)

- Default: `game_test.ps1` waits until the user has been idle 180 s. Run it with `run_in_background` and tell
  the user it is queued ("say *run now* to start immediately").
- "run now" / "resume testing" -> `-WaitIdleSec 0` for that batch.
- World: GM_Arland (default, quick) for spawn/visual checks; Everon
  `{BEF094A5F7F3211B}worlds/GameMaster/GM_Eden.ent` for anything needing a runway or space to fly.
- A run takes ~1.5 min plus 10 s settle time; `-TimeoutSec` kills a frozen game (start-up freezes happen
  ~1 in 4-10 launches - rerun once before suspecting the mod).
- Only one game instance at a time; the window steals focus. Parallel Claude sessions test other mods on
  the same PC: before launching, check for running `ArmaReforgerSteam`/`ArmaReforgerSteamDiag`/`ArmaReforger_BE`
  processes. `game_test.ps1` does this and also holds the exclusive lock
  `...\ArmaReforgerWorkbench\game_test.lock` for the whole run (waits while another session holds it).
  Never launch the game any other way.

## 4. Read the results

1. `test_report.py <profile> <TAG> --sheet` prints PASS/FAIL/COMPLETE lines, script errors and VM exceptions,
   converts the run's `.bmp` screenshots to `.jpg` in `<profile>\shots` and builds `sheet.jpg`.
2. **Look at the screenshots** with the Read tool. The user judges visuals: a passing log is not enough.
   Things logs missed before: static propeller blades and landing gear (bones moved, mesh merged and
   static), rocket pods floating under the wing, a vanilla ammo-box model on the wing, a rope invisible at
   distance, the eye point inside the headrest.
3. No `TEST COMPLETE` line -> read the end of `console.log` for the crash/exception.
4. To show the user, send the relevant `.jpg` (SendUserFile) - for placement questions use side + front views.

## 5. Placement work (seats, prompts, slots, anchors)

- Use `-<flag>=measure`: the Game Master camera (`SCR_CameraEditorComponent.GetCameraInstance()`) looks from
  an eye point to a target in vehicle space, with `Shape.CreateSphere` markers. Keep the colour legend:
  red = anchors/slots, green = player prompts, blue = secondary prompts, yellow = panels/switches.
- Take a side and a front view; ask the user to mark the wanted spot in red on them. Estimate from known
  points (rotor hub, existing rope, ground) while waiting, then confirm with new close-ups.
- Keep all positions in one generator script (e.g. `DauphinFastrope_DevTools/gen_prefabs.py`) so a tweak is
  one edit + regenerate + validate + measure run.

## 5b. GM spawn-icon photos (and 16:9 showcase shots)

**The approved shot (Rally Rebels, 2026-10-12) - use exactly this unless the user asks for another place:**
- World `{BEF094A5F7F3211B}worlds/GameMaster/GM_Eden.ent` (Everon). Car origin at world
  **(9642.49, 18.34, 1607.88)**, car forward **(0.642788, 0, 0.766044)** = heading **40 deg** (clockwise from +Z/north).
  Villa with a dormer roof behind the car across a village crossroads.
- Camera: in car space at **(-4 * 0.7071, -, +4 * 0.7071)** (45 deg front-left, 4 m), eye **1.7 m above the ground
  under the camera**, looking at the car point (0, 0.7 car / 0.9 van, 0), then **turned left 8.84 deg** about the
  up axis (YAW_FRAC 0.125 with the GM camera's vfov 70 / hfov 102.4). Clear weather, 12:00, GM UI hidden.
- In `PFX_IconPhoto.c` this is `FIXED_SPOT` (default on); the villa scout below only runs for a new location.
  Reference images: `Bunkern Modded WZ Vehicles_DevTools\icons\16x9\*_4m.jpg` and
  `old_pictures\2026-10-12\testprofile_profile\BVM_2_icon_preview_spot2_4m.bmp` (the user's pick).

The user's settings (approved on the Rally Rebels, 2026-10-12) - reuse them for every vehicle:
- **Where:** Everon (`{BEF094A5F7F3211B}worlds/GameMaster/GM_Eden.ent`), the vehicle on an asphalt road with a
  **villa** behind it (vanilla `Assets/Structures/Houses/Villa/`; garages were "boring"). The scout finds
  candidate spots itself: road points (`RoadEntity` under a downward trace) within 40 m of each villa, both
  driving directions, level ground under the camera (within 0.6 m of the car's ground - a hillside spot gave
  steep top-down shots), clear line of sight, villa in the background corridor of the view.
- **Camera:** 45 deg front-left, **4 m** (6 m too far, 3 m cuts the car off), eye **1.7 m above the ground under
  the camera**, then turned left so the point 100 px left of the centre (of 1600) becomes the centre
  (`YAW_FRAC 0.125`, computed from the camera's real FOV: vfov 70 -> 8.8 deg). GM interface hidden with
  `SCR_MenuEditorComponent.SetVisible(false, true)`.
- **Light:** clear weather at 12:00: `TimeAndWeatherManagerEntity.SetIsDayAutoAdvanced(false)`,
  `SetTimeOfTheDay(12, true)`, `ForceWeatherTo(true, "Clear")`, wait ~3 s before the first shot.
- **Output:** icons are **1:1** (centre square of the 1600x900 shot, 800x800 PNG) plus the 16:9 shot.

**Warm-up shot:** the first photo after the world loads can come out low and blurry (terrain under the spot not
streamed in yet, so the eye-height ground trace misses). Shoot the first car twice and keep the newer file
(Bunkern No-Tail icons, 2026-10-12).

**Each mod keeps its own pictures.** Run the photo harness from the mod you are photographing
(`game_test.ps1 -Mod <that ModId>` - its own test profile `<ModId>_DevTools\testprofile`), run
`make_icons.py "<that ModId>_DevTools"`, and put the icons into THAT mod's addon
(`addons\<ModId>\UI\Textures\EditorPreviews\...`). Never write another mod's photos or icons into
`Bunkern Modded WZ Vehicles_DevTools` or its addon - that folder only holds the Rally Rebel pictures (it is
just the reference for the approved look). Old pictures go to `<that ModId>_DevTools\old_pictures\<date>\`,
and folder links for the user point at `<that ModId>_DevTools\icons\`.

Procedure:
1. Copy `templates/PFX_IconPhoto.c` to the photographed mod's `Scripts/Game/<PFX>/`, replace PFX/pfxphoto, fill CARS, NAMES,
   TARGET_Y (aim height: car ~0.7, van ~0.9), PREVIEW_CAR. Validate.
2. Move old pictures away (`<DevTools>/old_pictures/<date>/`). Normal case (approved fixed spot):
   `game_test.ps1 -Mod <ModId> -Flag pfxphoto -World "<GM_Eden>"`, `make_icons.py`, show the results, go to 4.
   Only for a NEW location (USE_FIXED_SPOT false) - preview spots with the biggest car:
   `game_test.ps1 -Mod <ModId> -Flag pfxphoto -Mode preview -World "<GM_Eden>"` and
   `python -I scripts/make_icons.py <DevTools>`; show `icons/16x9/preview_spot1..3_4m.jpg` (folder link!).
3. After the user picks spot N: `game_test.ps1 ... -Flag pfxphoto -Extra "-pfxphotospot=N" -World "<GM_Eden>"`,
   `make_icons.py` again; show `icons/contact_sheet.jpg`, `icons/1x1/`, `icons/16x9/`.
4. Make them GM icons: copy the chosen `1x1/<name>_4m.png` into the addon as
   `UI/Textures/EditorPreviews/.../<Name>_UI.png` (suffix `_UI` = UI texture conversion), build them with the
   import plugin (`Texture(...)` in `PFX_AssetImportPlugin`, `wb.ps1 ... -WaitFiles <..._UI.edds>`), then set
   `m_Image "{GUID}..._UI.edds"` in the prefab's `SCR_EditableVehicleComponent` `m_UIInfo`.
   (Bunkern Modded WZ Vehicles: `ICON_DIST` in `gen/gen_prefabs.py` does copy + plugin list + m_Image.)
5. The spot scan is deterministic, so spot N stays the same between runs of the same world/game version.

## 6. Report honestly

State what passed, with numbers; what was only checked by script (actions performed from code, not by a
player looking at the prompt); and what still needs a real server: other clients seeing animations/ropes,
a remote pilot, rearm from a client, supply costs (supplies are off in GM worlds), faction variants.
All local tests are single-player. The AutoTest (and the modded `SCR_BaseGameMode`) stays in the published build
as long as it only runs behind its `-<flag>` CLI gate (user decision 2026-10-12: nothing secret in it, keeps later
versions easy to test) - do not list "remove test code" as a release step.

## Engine snippets that are proven to work

- Spawn: `GetGame().SpawnEntityPrefab(Resource.Load(res), world, params)` with `ETransformMode.WORLD` and
  `Math3D.DirectionAndUpMatrix(fwd, vector.Up, params.Transform)`.
- Ground height on runways/roads: `world.TraceMove` with `TraceFlags.WORLD | TraceFlags.ENTS` from 60 m up.
- Board: `ChimeraCharacter.GetCompartmentAccessComponent().GetInVehicle(veh, slot, true, -1, ECloseDoorAfterActions.INVALID, false)`;
  retry every 500 ms up to 10 times; an aircraft must be held at zero velocity while boarding.
- Engine: `BaseVehicleControllerComponent.ForceStartEngine()`. Third person: `CameraHandlerComponent.SetThirdPerson(true)`.
- Hold in the air: every 50 ms `SetWorldTransform(spawn)` + `physics.SetVelocity(vector.Zero)` + `SetAngularVelocity(vector.Zero)`.
- Turret aim from script: `TurretControllerComponent.SetAimingAngles(yaw, pitch)` takes **radians** (degrees just
  hit the limit); read the real yaw from the mount's yaw bone. ADS in a turret: `TurretControllerComponent.SetWeaponADS`.
  Swing limits to the windshield pillars: sweep yaw in 2 deg steps with ADS screenshots (Bunkern `-bvmtest=yaw`).
- Weapons: hardpoint entity via `SlotManagerComponent.GetSlotInfos` -> `GetAttachedEntity()`;
  `FireModeManagerComponent.RequestSetWeaponsGroup(group, 0)`; fire with `TurretControllerComponent.SetFireWeaponWanted`.
- Damage: `SCR_DamageManagerComponent.GetHitZoneByName("Engine_01")`, `GetDefaultHitZone()`, `GetHealthScaled()`.
- Screenshot: `System.MakeScreenshot("$profile:Name")` -> `<profile>\profile\Name.bmp`. In the Game Master view,
  park the mouse pointer at the very edge of the game window first: from the middle it hovers over a spawned vehicle
  and its info card covers the subject (user rule, see CLAUDE.md). The hover traces the *world* under the pointer even
  over GM UI bars, so pick a spot that shows ground in every shot: the bottom-left corner (`SetCursorPosition(2,
  workspace.GetHeight() - 2)` via `GetGame().GetInputManager().GetMouseDeviceHandler()`, right before each shot). The
  right edge and the top toolbar still hit the A-29 in nose close-ups (2026-10-12). Prefer one call per shot over a
  0.5 s loop and add a `-noparkcursor` opt-out: a looping park froze 2 of 2 "run now" launches with the user active
  (suspected, see CLAUDE.md).
- Close: `GetGame().RequestClose()` (keep the game open with `-<flag>keep` for manual inspection).
