# Stance Indicator HUD Fix

Patch for **Stance Indicator HUD** by ex0_ (Workshop ID `596CF2E9A8058DBD`).

The original only shows its stance/speed panel for about 2 seconds after the stance or movement speed
changes, then fades it out. This fix keeps the panel on screen all the time, at the original spot on the right
edge of the screen, above the weapon info.

## Requirements

- Stance Indicator HUD (`596CF2E9A8058DBD`) - required dependency, load both.

## How it works

One `modded class SCR_StanceIndicator` that turns the fade off (fade speed 0) and holds the panel's opacity at
1.0 every frame. Layout, icons and the stance/speed bars are the original mod's; nothing is copied from it.
The usual vanilla HUD rules still apply (e.g. hidden in menus, when the HUD is turned off, and when the
original mod's display conditions hide it).

The `SIHF_AutoTest` harness only runs with the `-sihftest` command-line flag and is inactive for players
and servers.

## Credits

- Stance Indicator HUD: ex0_ (original mod, layout and icons).
- Fix: Bunkern.

## Version

- 1.0.0 - indicator always visible.
