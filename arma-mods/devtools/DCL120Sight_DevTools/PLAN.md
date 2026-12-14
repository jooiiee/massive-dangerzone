# DCL-120 Sight - plan and status

## Status 2026-10-14 (end of day)
Nothing built in Workbench yet, nothing tested in game. All source files are written:

| Done | Where |
|---|---|
| Source model (SketchUp Collada) | `source/DCL120.dae` (+ `source/model/`), credits in `CREDITS.md` |
| Cleanup/export: leftovers removed, 0.96 x inch scale, +Y forward, dial skinned to `sk_dial`, helper bones, collimator quad, 3 UCX | `blender/prep_dcl120.py` -> `blender/out/DCL120.fbx` (copied to the addon) |
| Review renders (rest + dial 25/400/800/1200) | `review/` |
| Reticle (3 MOA dot, 40 MOA circle, `_A`) | `tools/make_reticle.py` -> addon `Data/DCL120_Reticle_A.png` |
| Addon `addons\DCL120Sight` (GUID 24BE1B10039B74E3, deps Reforger + Nested Attachments Core) | `addon.gproj`, `Scripts/WorkbenchGame/DCL/` import + validate plugins |
| Materials | `gen/templates_mat/` (body, white/yellow print, collimator; glass = vanilla AP2k glass) |
| Prefab `Optic_DCL120.et` (GUID AD19DE381257B85B), US arsenal entry | `gen/templates/` |
| Range dial script | `drafts/DCL_RangeDialComponent.c` (copied into the addon by build_all step 3) |
| Test project `addons\DCL120SightTest` (GUID 9A9C2516F1801EEA, dev only, flag `-dcltest`) | `Scripts/Game/DCLT/DCLT_AutoTest.c` |

## Game test 1 (2026-10-14 16:21, 17/17 PASS, screenshots testprofile/profile/DCLT_*.png, ads_sheet.png, dial_zoom.png)
- Attaches to Desert Eagle, VZ61, SCAR-H; becomes the active sight; NSTD host attribute swap accepted; bones OK;
  SetSightsRange 0-3 works; dial turns exactly like the Blender preview (m_fDialSign -1 correct).
- Reticle: `SetVerticalAngularCorrection(+)` moves it UP -> sign flipped to -1; 1 unit ~ 1 mrad; drawn as a 1.7:1
  ellipse (UV area = window rectangle) -> square ref_tl/ref_br area; VZ61 800/1200 m wanted 239/555 mils (bullet out
  of range, dot left the window) -> clamp 90 mils. AP2k glass darkened the window -> UH-1H glass.
- Seen: the dial hangs down beside the Deagle's trigger finger (sight base sits 15 mm below the rail top).

## Game tests 2-8 (2026-10-14 afternoon) - all features working single-player
- Test 2: reticle round (square ref area), moves DOWN with range, VZ61 800/1200 clamped at 90 mils, UH-1H glass.
- Calibration (`-dcltest=calib`, SCAR): 0/30/60/90 units -> 449.5/477.5/505.2/532.8 px, vFOV 51 deg at 900 px
  -> 1 unit = 0.98 mrad = NATO mil (6400/circle): m_fMilsPerRadian 1018.592. Reticle 40 MOA measured 11 px = correct.
- Lasers (`-dcltest=laser`, SCAR): `!Weapon_Base.et` adds 2 parking slots (6 total, stacks with NSTD's override);
  PEQ-9 (RIS Laser) left, PEQ-15 (AFW) right; NSTD bug with rotated sockets fixed by `DCL_NestedSocketFix.c`
  (lasers were 13.5 cm outboard) -> both on the rail points (< 1 mm), pointing forward. 0 failures.
- Not tested: laser beams switched on (needs the mods' own toggle actions - in-game check), multiplayer, dial seen by
  other players (dial + reticle correction are local, not replicated - only the shooter's own matters).

## 2026-10-14 evening (user decisions: all arsenals, rear rail for mini dots, Deagle look kept, glass + reticle)
- US/USSR/FIA catalogs; rear socket (VeryShort optics) + reserved parking slot `dcl_parking_rail_rear` (a generic
  slot put the mini dot on the top rail - NSTD picks the first compatible socket for unreserved slots).
- Glass: only the rear pane, own `DCL120_Glass.emat` (AlphaMul 0.12, Cull none) - was up to 8 tinted layers.
- Reticle `ReticleDefaultAngularSize` 1.6667 (2.5x real) - user found 40 MOA too small.
- Tests 13 (rmr, laser: 0 failures; minibase = baseline, the Burris FF3's far ADS camera happens on a plain rail too).
- Ready for the DEV push; checks in NEEDS_USER.md.

## DEV feedback 1 (2026-10-14 night) -> beta 2 ready 2026-10-15
- Dial + dot did not follow PgUp/PgDn on DEV (HUD did; no DCL errors in the client log). Single-player with the real
  input (`-dcltest=keys`, InputManager.SetActionValue("WeaponZeroing"/"WeaponZeroingADS")) worked even before the fix,
  so the cause is server-only and unproven. Change: range from `BaseWeaponComponent.GetCurrentSightsZeroing()` (HUD
  value) while the DCL is the active sight + `[DCL] range` log line. `-dcltest=inv` (arsenal-like route: inventory ->
  attach -> keys, checks the dial angle) passed. If DEV still fails: drive the update from a callqueue instead of
  EOnFrame (entity activation) and read the client log for `[DCL] range`.
- Rear rail: inventory drops take the first fitting socket (NSTD resolver walks sockets in declaration order) = top.
  socket_rear is now declared first; `-dcltest=rmr` now drops via EquipAny(-1): lands on the rear rail (0 failures).

Note (DEV orchestrator, 2026-10-14): once DCL120Sight is published, a packed copy in Mods\addons wins over the Workbench
project as a dependency of DCL120SightTest - then run game_test.ps1 with `-DevDepsFirst`.

## Next steps
1. `build_all.ps1 -SkipBlender -ModelOnly` (texture import, materials, model import) - was queued, stopped at end of day.
   Check the `.txo`: `$bones` list, dial mesh weighted to `sk_dial` (`SilvaCompass_DevTools/tools/check_txo_skin.py`).
2. `build_all.ps1 -SkipBlender -SkipTextures -SkipModel -WithTestProject` (scripts, prefabs, validate both projects).
3. Game test: `game_test.ps1 -Mod DCL120SightTest -Flag dcltest` (Arland). Check screenshots:
   dot/circle visible and centred at 25 m, dot lower at longer ranges, dial spoke facing the shooter.
4. Settle from the test: correction units/sign (`m_fMilsPerRadian`, `m_fCorrectionSign`), dial sign (`m_fDialSign`),
   whether `NSTD_NestedHostAttributes` replacing the inherited `WeaponAttachmentAttributes` (same id) is accepted,
   SightsPosition/eye distance, placement on Deagle / VZ61 / SCAR (clipping, rail position).
5. LAST step (user decision): side-laser parking slots - override vanilla `Weapon_Base.et` (diff, like Nested
   Attachments does) with 2 `NSTD_NestedAttachmentSlotComponent` of type `AttachmentUnderBarrel`, preferred sockets
   `socket_left` / `socket_right`; test with RIS Laser PEQ-9 and AFW PEQ-15 (beam direction on the side rail).
6. Publishing prep: README, Workshop text with DI Optical credit, thumbnail, icon.

## Decisions (user, 2026-10-14)
Short rail type (Desert Eagle + VZ61 too); real reticle; dial 25/400/800/1200 with 25 = empty gap, no label, start at
25 m; spoke facing the shooter = selected range; only the range dial moves (other knobs decoration); front plate =
SketchUp leftover, removed; model credit DI Optical (no licence stated); project name DCL120Sight.
Open questions: see `NEEDS_USER.md`.
