# Bunkern Assault Vehicle Pack (Arma Reforger)

Light assault and patrol vehicles for the US faction, in one mod:

| Vehicle | Prefab | Crew | Weapons |
|---|---|---|---|
| Supacat **Jackal MWMIK** | `Prefabs/Vehicles/Wheeled/Jackal/Jackal_MK19_M249.et` | 5: driver (right-hand drive), front-left M249 gunner, Mk19 top gunner on the roof ring, 2 rear passengers | M249 + Mk19 |
| **Chenowth FAV / DPV** (Gulf War), black | `Prefabs/Vehicles/Wheeled/ChenowthFAV/ChenowthFAV_base.et` | 3: driver, front passenger with M249, top gunner with Mk19 | M249 + Mk19 |
| Chenowth FAV / DPV, desert tan | `Prefabs/Vehicles/Wheeled/ChenowthFAV/ChenowthFAV_Tan.et` | as above | as above |

All are in the US vehicle catalog (spawn menu and Game Master). Trunks carry ammunition for both guns, wrenches and
field dressings; Mk19 boxes can be rearmed at US supply points (US ammunition catalog).

## Dependencies
- Arma Reforger
- **Mk19 Vehicle Mounted on M1025** (`60AABE9BEC5FD178`) - the Mk19 model, the ammunition box model and the ring-mount
  logic. The pack brings its own working Mk19 weapon prefab, 40 mm M430 HEDP grenade, belt box, magazine well and AI
  aiming table (the mod's launcher has a duplicate sound component, an underbarrel muzzle type, a replicated grenade,
  and sight points on bones the M2 animation moves - all fixed in our copies).

## Notes
- This pack replaces the separate Jackal MWMIK mod (and the unreleased Chenowth FAV mod). It keeps their resource IDs,
  so **do not load it together with the old Jackal MWMIK mod**.
- Jackal: dash compass (card turns with the heading), rear passengers can look around, get-out prompts just inside the
  doors, Mk19 aim-down-sights over the receiver.
- FAV: drivetrain and handling copied from the S105 rally car (~177 km/h, 0-100 km/h ~6 s), both gunners in seated car
  poses, LODs.

## Credits and licences
- Jackal 3D model and textures: **"Jackal "MWMIK"" by Mayess** on Sketchfab
  (https://sketchfab.com/3d-models/none-a3a24c3cf3254467a365a568e6c3252f), licensed **CC BY 4.0**. Changes: turned to
  Enfusion axes, wheels/ring split into separate parts, colliders, bones, Enfusion texture packing, generated pintle
  post/swivel/yoke and dash compass.
- Chenowth FAV model built for this mod (procedural tube frame, suspension, steering wheel, cargo rack in Blender).
- FAV seats: **"Bride low max racing seat" by DarkAir3D** on Sketchfab
  (https://sketchfab.com/3d-models/9e3c2ff61888440087836b6093751907), **CC BY 4.0**. Changes: recoloured black,
  decimated, scaled and placed three times.
- FAV engine: **"Animated Engine V8" by meeww** on Sketchfab
  (https://sketchfab.com/3d-models/b0dbf778b81e4afba4edf11336e2a099), **CC BY 4.0**. Changes: one frame of the animation
  frozen into a static model, decimated, recoloured with our materials, scaled into the engine bay, exhaust caps and
  tail pipes added.
- FAV fire extinguisher: **"Fire Extinguisher - Game ready" by Risen** on Sketchfab
  (https://sketchfab.com/3d-models/13d663dcb3114c4493dc50fa51d15433), **CC BY 4.0**. Changes: materials baked into
  one texture, scaled.
- FAV jerrycans, IIFS field pack, ALICE packs and shovels, .50 ammo cans and wheels: vanilla Arma Reforger (Bohemia Interactive).
- Dash compass: card and turning logic from our A-29 Super Tucano mod.
- Mk19: "Mk19 Vehicle Mounted on M1025" Workshop mod (dependency, not copied).
- M249, pintle mount logic (UAZ 6T5), UH-1H door-gunner and M151A2 seat animations, M2 ammo can, sounds, shared
  textures and simulation configs: Bohemia Interactive (vanilla Arma Reforger).

## Development
Tooling: `BunkernAssaultVehiclePack_DevTools` (outside the addon; see its README.md). Test/development scripts
`Scripts/Game/JMK/JMK_AutoTest.c`, `JMK_IconPhoto.c` and `Scripts/Game/FAV/FAV_AutoTest.c` run only with their
command-line flags (-jmktest, -jmkphoto, -favtest) and stay in published builds (user decision 2026-10-12: inactive
without the flag, nothing secret, helps later versions).
Status: tested single-player (automated tests) and by the user on the dev server; no dedicated-server test of the pack yet.
