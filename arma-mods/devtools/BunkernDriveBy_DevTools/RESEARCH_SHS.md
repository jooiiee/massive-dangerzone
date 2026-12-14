# SHS Fly_Drive-by: how it (probably) works, why it breaks, how we avoid it

2026-10-15. Sources: SHS public Workshop page + changelog (v1.0.0-1.0.37), the user's bug reports, the vanilla
engine API, and our own prototype runs. **SHS files were not downloaded, unpacked or run** - the Workshop copy of
their EULA (section 5) forbids reverse engineering their systems. Everything about SHS below is inferred from public
text and observed symptoms; our implementation is independent.

## 1. What the public information says

| Source | What it tells us |
|---|---|
| Description | "Press U as a passenger to take a firing position on the vehicle - your own weapon, free to aim, while the driver keeps moving. Press U again to sit back down." "H to strap in so a rolling helicopter doesn't throw you out." |
| 1.0.32 changelog | Quotes their own code: `m_ReleasePoint = compartment.GetPassengerPointInfo(); m_ReleasePoint.GetDetachedEntityInvoker().Insert(...)`. In vanilla, a seat's passenger point is an `EntitySlotInfo` that the seated character is **attached to** (hierarchy child of the vehicle). So they work with the seat attachment and watch for the character being detached. |
| 1.0.27 | "Bullet physics enabled, Vehicle damage enabled" - collisions/hits were switched off around the firing position before. |
| 1.0.29 | "If players were in a vehicle that was on fire or destroyed they could die" (they could not before) and "Recovery system for exiting Vehicle while in Drive by system to reset players that are 'waist deep'". |
| 1.0.30 | "No more invisible God mode." |
| 1.0.21 / 1.0.36 | "Fixed possible replication bug"; "Fixed two race conditions that could end with player stuck and unable to move at all until either killed or respawned" (22.08.2026 - the user's "stuck" bug; we don't know which version the user's server ran). |
| 1.0.35 | "Emote exploit". |

Our prototype (2026-10-14) adds the key engine fact: **a character inside a compartment can never hold a weapon**
(every equip path is refused). So any working drive-by - SHS's too - must take the character out of the seat's
vehicle state, and then keep an on-foot character with the moving vehicle: by physics (standing on it) or by
attaching it to the vehicle (hierarchy child). SHS's symptoms fit the attachment route.

## 2. Why the two bugs happen (engine-level explanation)

A passenger is owned by two systems that must agree: the **vanilla compartment** (seat occupant, passenger-point
attachment, vehicle animation command, get-out actions) and the **drive-by state**. Every step happens on the server
and on the player's machine, in network order.

- **Stuck in the seat, can't move / get out / shoot** = a half state. Example: the character is still the seat's
  occupant or still attached to the passenger point, but no longer in the vehicle command (so there is no get-out
  action and no on-foot movement); or the reverse. Toggling during get-in/out, a seat switch, or server and client
  doing the steps in a different order (race) leaves it there. SHS's own 1.0.36 note confirms races.
- **"Swimming" outside but moving with the vehicle** = the compartment says "not in a vehicle", so the character runs
  the on-foot controller - but it is still a hierarchy child of the vehicle. No floor under it -> fall/swim animation;
  its position comes from the parent -> it moves with the vehicle; GM move sets a world position that the parent
  overrides at once -> "GM move does nothing".
- Related SHS fixes point to more of the same family: exit position computed from the firing spot ("waist deep"),
  damage/visibility switched off and not restored ("invisible god mode", "could not die in a burning vehicle").

## 3. Our design: three server-owned states, one safe exit

Every drive-by player is always in exactly one state, kept by the **server** (clients only send requests):

| State | What it is | Safe? |
|---|---|---|
| **SEATED** | plain vanilla seat, the mod touches nothing | yes |
| **FIRING** | out of the compartment (vanilla get-out to the firing spot of his seat), on-foot character with his own weapon, carried by the vehicle; his seat stays reserved for him | no - watched |
| **GROUND** | plain vanilla on-foot character standing next to the vehicle | yes |

Rules that make it fail-safe (requirement 4a):
1. **Only vanilla calls move a character in or out of a seat** (`GetOutVehicle_NoDoor` to the firing spot,
   `GetInVehicle` back). We never detach the passenger point, change compartment internals, or block vanilla
   get-in/get-out.
2. **One transition at a time per player, on the server, with a timeout.** A request while getting in/out, switching
   seats, unconscious or already in a transition is refused. A transition that has not finished after ~3 s is
   abandoned and the player is put in GROUND (or SEATED if that is clean).
3. **The get-out key always works in FIRING:** it sends the player back to his seat and then does the vanilla get-out
   from that seat's door (vanilla exit point - no "waist deep"). Jump-out works the same way. **Holding get-out for
   2 s = emergency exit:** the server puts him in GROUND no matter what state it believes he is in.
4. **Server watchdog, every 0.5 s**, for each player in FIRING: alive and conscious, vehicle exists and not destroyed,
   still at his firing spot (within ~0.5 m), attached the way we expect, not falling/swimming, seat still reserved.
   Any failure -> SEATED if the seat is free and the vehicle fine, otherwise GROUND.
5. **Global sweep, every 2 s, for everyone:** a character that is a hierarchy child of a vehicle but neither its
   seated occupant nor in our FIRING list = the swimming bug -> detach and place on the ground beside the vehicle.
   A character marked "in vehicle" that has had no working get-out for 5 s while pressing get-out = the stuck bug ->
   vanilla `KickFromVehicle` / no-door get-out to the ground.
6. **Events handled before they can break things:** vehicle deleted (all vehicles have a compartment manager, so a
   modded class covers them without touching vehicle prefabs) -> FIRING players to GROUND first; vehicle destroyed ->
   to GROUND (they are physically there, so the explosion hurts them like everyone else); GM moves the character ->
   to GROUND first; death, disconnect, respawn -> registry cleared, seat reservation released.
7. **Never switch off damage, hit zones, collisions or visibility.** If the shooter must not collide with his own
   vehicle, only that one pair is changed, and every exit path restores it.
8. Server state is replicated (late joiners see who is in FIRING); the client's own view follows the server, never
   the other way round.
9. Every failure path gets an automated test that provokes it (toggle spam, toggle during get-out, vehicle deleted,
   vehicle destroyed, GM teleport, death, flip) and then checks: vanilla get-out works and the player can get back in.

## 4. Open engine question - how FIRING stays with the vehicle

| Option | Pro | Con / risk |
|---|---|---|
| **A. Stand on the vehicle (physics only, no parent)** | no hierarchy -> the swimming bug cannot exist; damage/collisions all vanilla | the character may slide or fall off at speed or in turns; on a server the character's movement is client-predicted, so it may jitter |
| **B. Attach to the vehicle (hierarchy child, like a seated character)** | rigid, works at any speed, smooth on all clients | this is the swimming-bug family - needs rules 4-6 above; on-foot controller with a parent is not a vanilla case |

The engine has a "maintain ground velocity" (moving platform) feature, but only in the GameLib
`CharacterMovementComponent`, which vanilla soldiers do not use - not available to us.

**Next probe (single-player, one run):** M151A2 driven by script in a straight line and a slalom; a passenger leaves
his seat to the firing spot by vanilla get-out; test A, then B: log the offset to the vehicle over time, fire the
rifle/RPG/grenade (weapons should work out of the seat), then provoke the failure cases (vehicle deleted, GM-style
teleport, get-out key) and check that the player always ends SEATED or GROUND and can get back in.

## 5. Useful vanilla pieces found on the way
- `BaseCompartmentSlot.SetReserved(entity)` / `IsReservedBy` - keep the seat for the FIRING player.
- `SetCharacterIsStrappedIn(bool)`, `ShouldCharactersFallOutWhenFlipped()` on the compartment - SHS's helicopter
  harness probably builds on this (possible extra feature for us).
- `CompartmentAccessComponent.FindSuitableTeleportLocation`, `KickFromVehicle`, `GetOutVehicle_NoDoor` - safe exits.
- `ScriptedWeaponAimModifier.OnCalculate(...)` (per-frame aim offset, in degrees) - the place for requirement 25
  (sway from measured vehicle g).
