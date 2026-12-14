# Bunkern Drive-By - design v0.1 (2026-10-16)

Method (REQUIREMENTS 4b/4c, probe runs 1-12): firing position = vanilla no-door get-out to the player's own seat
cushion, crouched; the engine's native character linking carries him (riding limits = truck-bed values via the
`Character_Base.et` diff); back = vanilla get-in to his reserved seat. Nothing is attached, no vehicle is modified.

## States (kept on the SERVER per character)
| State | Meaning |
|---|---|
| NONE | not in drive-by (seated normally, or anywhere else) - vanilla |
| GOING_OUT | server approved, owner is getting out to the firing spot (timeout 3 s) |
| FIRING | out of the seat, standing/crouched on the vehicle at his seat, seat reserved for him |
| GOING_BACK | owner is getting back into his reserved seat (timeout 3 s); optional "then vanilla get-out" |

Every timeout or inconsistency ends in NONE with the reservation released (the player is then either seated or a
normal soldier on foot - both vanilla states, req 4a).

## Network flow (MP-first; in SP server == owner)
- Input on the owner (local player): context `DBY_SeatContext` (U / D-pad down = `DBY_Toggle`) active every frame
  while the local character sits in a CARGO seat; `DBY_FiringContext` (DBY_Toggle + vanilla `GetOut`) while the owner
  knows he is in the firing position. Priority 70 > the group/player menu contexts (50/60) that also use U.
- Owner -> server `RpcAsk_Toggle` / `RpcAsk_GetOut` (on the modded `SCR_CharacterControllerComponent`, which already
  carries vanilla RPCs). The server validates (cargo seat, alive, conscious, not getting in/out or switching seats,
  allowed weapon/vehicle type - config later) and answers the owner with `RpcDo_GoToSpot(seatId, mgrId, spot)` or
  `RpcDo_BackToSeat(seatId, mgrId, thenGetOut)`; the owner performs the vanilla compartment call (the same machine that
  performs vanilla get-in/out for players), crouches, and keeps a local "in firing position" flag for input/UI.
- Seat reservation (`SetReserved`) on the server; released on every exit path.

## Server watchdog (every 0.5 s, only characters in a drive-by state)
- GOING_OUT / GOING_BACK older than 3 s -> NONE (+ owner told to clear its flag).
- FIRING: dead/unconscious, vehicle gone/destroyed, back in a compartment, not linked for > 1.5 s (thrown off),
  more than 3 m from his seat -> NONE (he is a normal soldier on foot = safe state).
- Global sweep every 2 s, every character (also outside drive-by): swimming pattern (attached to a vehicle, not seated)
  -> detach + ground; stuck pattern (seat occupant but not attached to its passenger point) -> re-attach (repair) so the
  normal get-out works (both recoveries proven in SP, runs 3-4).
- Vehicle deletion: modded compartment manager OnDelete -> characters FIRING on it -> NONE first.

## Not in v0.1
Server config JSON, weapon/vehicle type rules, accuracy sway from vehicle g, closed vehicles, emergency hold-exit,
helicopters/boats checks, RPG/grenade tests, HUD hints beyond a short notification.
