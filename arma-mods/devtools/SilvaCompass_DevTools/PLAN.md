# Silva compass - plan (2026-10-12)

Goal: replace the vanilla US compass (SY183 lensatic) in the **hand view** and the **map view** with a baseplate
compass modelled on the Silva Field (8.5 x 5.4 x 1.1 cm, scales mm / 1:25 000 / 1:50 000, rotating housing,
declination scale inside the capsule, detachable lanyard). No 3D model of the Field exists -> we build it.

## How vanilla works (ref/ = extracted vanilla files)

- Hand: `Prefabs/Items/Equipment/Compass/Compass_SY183.et` (SCR_CompassComponent, ProcAnim `.pap`/`.siga`,
  anim graph `Compass_SY183.agr` + `SY183_player.asi`, binding "Gadget").
- Map: `SCR_MapCompassUI` (on `SCR_MapRTWBaseUI`) spawns `m_sMapResource` (`Compass_SY183_Map.et`) in a preview
  world, renders it top-down into a render-target widget (`UI/layouts/Map/MapCompass.layout`, sizes 400/600/800 px
  from `MapCompassUIDef.conf`), camera height `m_vMapCameraPos` (SY183 0.27 m). Yaw = player heading.
- Signals: Needle (-180..180), Shake (-3..3), InHand, InMap, Close. Script: `SCR_CompassComponent.c`.
- Bones (xob_bones.py): SY183 i_root, i_cover, i_holder, i_magnifying_tool, i_needle (y 0.019), i_graduation_ring;
  Adrianov i_root, i_dial, i_graduation_ring, i_needle, i_strap*. Origin = grip point.

## Phases

0. **Map transparency spike**: clear baseplate in the map render target - does the map show through?
   Yes -> 3D in the map. No -> 2D layered widget (plate / rotating housing / needle images) from the same textures.
1. **Model** (offline): `tools/make_textures.py` (Pillow: bezel 2 deg ticks, numbers every 20, NESW, capsule floor
   with orienting arrow + meridian lines + declination scale, baseplate print with mm / 1:25k / 1:50k scales,
   direction-of-travel arrow, luminous points as _EM), `blender/build_compass.py` (parametric model, bones
   i_root / i_housing (bezel + capsule floor) / i_needle, lanyard, UCX collider, LOD1). Review renders in `review/`.
2. **Replace**: addon `SilvaCompass` overriding `Compass_SY183.et` + `Compass_SY183_Map.et` (same path + GUID):
   mesh, pap/siga (Needle, Shake, InHand, InMap, new Housing signal), icon, preview attributes, name.
3. **Usability**: `SCR_SilvaCompassComponent` (or modded SCR_CompassComponent) - housing rotation key in hand;
   map mode: needle to map north, baseplate rotatable, housing rotatable, toggle "follow heading" (vanilla);
   pick hand pose set (SY183 vs Adrianov) by screenshots. Optional: lock map compass size to map zoom so the
   1:25k scale is true.
4. **Tests** (reforger-vehicle-test skill, through game_test.ps1): needle at N/E/S/W vs heading, map at 3 sizes,
   night (luminous), dropped on ground, inventory icon. Server check by the user.

## User decisions (2026-10-12)

- Plan OK. Replace BOTH vanilla compasses (US SY183 + Soviet Adrianov) with the same compass.
- Name "Natureza Lawn", stylized "Natureza" logo instead of the maker's logo. No lanyard.
- No bezel key: the housing FLOATS with the needle (housing mesh on bone i_needle), so the index mark reads the
  bearing. In hand the player turns himself; on the map the player turns the compass with the map rotate tool.
- Map: the user picked the flat 2D look (plate image turned under a north-up dial image); 3D look removed.
  Earlier: build both a 3D and a 2D look and show both. Test priority: last in test_priority.txt.
- Grip: the model sits 30 mm back from the vanilla SY183 grip point (fingers clipped through the plate at 0;
  user picked 30 from in-game shots). build_compass.py GRIP_BACK = SLV_NaturezaMap.GRIP_BACK_M.
- Map size: fixed sizes like the vanilla compass (400/600/800 px, MapCompassUIDef.conf), no zoom scaling; the
  built-in scales will not match the map - accepted by the user.

## Status (2026-10-12 11:40)

- Built + validated (4/0); game test -slvtest 15/15 PASS, screenshots checked: dial turns in hand at N/E/S/W, map compass
  turns with the rotate tool in the 3D and 2D look with the dial north-up, US + Soviet compass use the Natureza model.
- Fixed on the way: rifleman spawned in a tree crown and died (now runway markings), all parts merged/unbound
  (now armature skinning + ExportSkinning 1 + MergeMeshes 0, check with tools/check_txo_skin.py), 95x95 icon (now 96).
- Open: manual look checks (inventory preview, night, feel), DEV server test.

Rebuild: tools/make_textures.py -> blender -b blender/build_compass.py (--render review --map2d tex/map2d
--icon tex/icon_big.png) -> tools/make_icon.py tex/icon_big.png tex/Natureza_Lawn_Icon_UI.png -> copy PNGs/FBX into the
addon (icon to UI/Textures/Icons) -> build_all.ps1 (texture import, gen, scripts, model import, gen, validate).
Icon: 95x95 3/4 view like the vanilla compass icons; user approved it as is (2026-10-12).

Open questions: see NEEDS_USER.md.
