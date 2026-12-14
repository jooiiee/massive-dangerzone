# Chenowth FAV - needs the user's input or action

- Speed: you asked for the S105 rally's top speed and handling (2026-10-12). Done in the files: the FAV now copies the
  WCS rally S105's engine, gear-shift controller, air drag, weight, inertia, suspension and wheels (only the wheel size
  stays FAV). Test 17 (queued) races it against the vanilla S105 rally and fails if the FAV gets less than 95 % of its
  speed. Results: [FAV test logs](file:///C:/Users/onlin/Documents/My%20Games/ArmaReforgerWorkbench/ChenowthFAV_DevTools/testprofile/logs/)
  (`C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\ChenowthFAV_DevTools\testprofile\logs\`), newest folder,
  `console.log`, lines with `race t=` and `top speed`. Then drive it yourself to judge the handling.
- Top gunner: built as option A (seated UH-1H door-gunner pose behind the Mk19 on the gun bar; the other options were
  B = Jackal's standing ring gunner, C = standing on the raised seat). That pose sits high, so the gunner seat is raised
  onto the gun bar rear and the roof's front crossbar was removed. Please judge it on the screenshots:
  [FAV test screenshots](file:///C:/Users/onlin/Documents/My%20Games/ArmaReforgerWorkbench/ChenowthFAV_DevTools/testprofile/profile/)
  (`C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\ChenowthFAV_DevTools\testprofile\profile\`), files
  `FAV_5_gunner_side.bmp`, `FAV_9_mk19_firing.bmp`, `FAV_12_ads_seat1.bmp` (Mk19 sight view) and
  `FAV_14_ads_seat2.bmp` (M249 sight view). Contact sheet of all of them: `sheet_test16.jpg` in
  [FAV testprofile](file:///C:/Users/onlin/Documents/My%20Games/ArmaReforgerWorkbench/ChenowthFAV_DevTools/testprofile/)
  (`C:\Users\onlin\Documents\My Games\ArmaReforgerWorkbench\ChenowthFAV_DevTools\testprofile\`).
  The Mk19 sight view is the same as the Jackal's (looking over the top cover; the leaf sight is folded by the M2
  animation graph) - say if it needs a real sight picture.
- Mk19/M249 are copies of the Jackal's (own FAV_ names) and the FAV now depends on the "Mk19 Vehicle Mounted on M1025"
  mod (60AABE9BEC5FD178) like the Jackal. With both mods loaded there are two separate Mk19 belt boxes in the US arsenal.
  Alternative: the FAV depends on the Jackal mod and shares its weapons/ammo - your call.
- Before publishing: preview image (_UI) for the Game Master card, thumbnail, dedicated-server test (test scripts stay - user 2026-10-12).
